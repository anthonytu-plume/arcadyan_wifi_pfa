/** \file bcm_uma_internal.c
 *
 * Unified Memory Access (UMA) Core Infrastructure.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Unified+Memory+Access+services
 *
 * Portions from GENAI: <Claude-Sonnet-4.5>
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
 * $Id: bcm_uma_internal.c$
 */

#include <typedefs.h>
#include <bcm_uma_internal.h>
#include <bcm_globals.h>
#include <bcm_pcie_bar.h>
#include <bcm_btrace.h>
#include <bcm_context.h>
#include <bcmutils.h>
#include <bcm_cmd.h>
#include <siutils.h>
#include <siutils_priv.h>
#include <osl.h>
#include <hndsoc.h>
#include <bcmdevs.h>
#include <bcmdefs.h>
#if !defined(DONGLEBUILD)
#include <asm/io.h>
#include <linux/uaccess.h>
#include <linux/mm.h>
#include <linux/highmem.h>
#include <linux/vmalloc.h>
#endif /* !DONGLEBUILD */

/* Core-specific definitions */
#define UMA_MAX_IOREMAP_PAGES		256		/* 4K pages */

#if defined(BCM_UMA_STATS)
#define STATS_ONLY(exp)			(exp)
#else /* BCM_UMA_STATS */
#define STATS_ONLY(exp)
#endif /* BCM_UMA_STATS */

/* Forward declarations */
#if !defined(DONGLEBUILD)
static uint uma_calculate_page_count(uma_pa_t addr_start, uint size, uint page_size);
#endif /* !DONGLEBUILD */

/**
 * Validate that a channel index is available and registered.
 *
 * @param ui		Pointer to UMA info.
 * @param channel	Channel index.
 * @return		TRUE if available (or on non-PCIe buses), FALSE otherwise.
 */
bool
uma_channel_is_available(uma_info_t *ui, uma_channel_t channel)
{
#if !defined(DONGLEBUILD)
	if (ui->bustype == PCI_BUS) {
		return channel < UMA_CHANNEL_COUNT && pcie_bar_is_available(ui->osh, channel);
	}
#endif /* !DONGLEBUILD */
	return TRUE;
}

// #region Mapping operations interface (NIC only)

#if !defined(DONGLEBUILD)

#if defined(BCM_UMA_FEATURE_MEMORY_BACKED)

/* Memory mapping operations - for memory-backed windows */

/**
 * Convert physical address to virtual address (MEM mapping).
 *
 * MEM mapping uses identity mapping (VA == PA) as firmware accesses memory directly.
 * No address translation required.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to convert.
 * @return		Virtual address (same as physical address).
 */
static uma_va_t
uma_mapping_mem_pa_to_va(uma_mapping_t *mapping, uma_pa_t addr_pa)
{
	return (uma_va_t)(uintptr)addr_pa;
}

/**
 * Convert virtual address to physical address (MEM mapping).
 *
 * MEM mapping uses identity mapping (PA == VA) as firmware accesses memory directly.
 * No address translation required.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_va	Virtual address to convert.
 * @return		Physical address (same as virtual address).
 */
static uma_pa_t
uma_mapping_mem_va_to_pa(uma_mapping_t *mapping, uma_va_t addr_va)
{
	return (uma_pa_t)(uintptr)addr_va;
}

/**
 * Establish or update memory mapping for specified address range (MEM mapping).
 *
 * Initializes mapping structure for lazy-initialized memory-backed windows. Uses identity
 * mapping (VA == PA) as firmware accesses memory directly without address translation.
 * No hardware mapping resources required (no subchannels, no ioremap).
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to map.
 * @param size		Size of region to map in bytes.
 * @param flags		Window flags.
 * @return		Virtual address for accessing addr_pa (same as addr_pa).
 */
static uma_va_t
uma_mapping_mem_map(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa, uint size,
	uma_window_flag_t flags)
{
	/* Initialize mapping structure for lazy-initialized windows */
	mapping->addr_pa    = addr_pa;
	mapping->addr_va    = (uma_va_t)(uintptr)addr_pa;
	mapping->size       = size;

	return (uma_va_t)(uintptr)addr_pa;
}

/**
 * Release memory mapping resources (MEM mapping).
 *
 * No-op for memory-backed windows as no hardware resources require cleanup.
 * MEM mapping uses identity addressing without subchannels or ioremap.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 */
static void
uma_mapping_mem_unmap(uma_info_t *ui, uma_mapping_t *mapping)
{
}

/**
 * Check if MEM mapping is initialized (MEM mapping).
 *
 * Mapping is considered initialized when it has valid memory pointer.
 * MEM mapping uses identity addressing so addr_pa validity indicates initialization.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		TRUE if mapping is initialized, FALSE otherwise.
 */
static bool
uma_mapping_mem_is_initialized(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	return mapping->addr_pa != 0 && mapping->size != 0;
}

/**
 * Validate MEM mapping access constraints (MEM mapping).
 *
 * No MEM-specific validation performed. All access constraints (range, alignment,
 * ISR safety, READONLY) are validated at window layer.
 *
 * @note Requires mapping to be initialized (checked before calling).
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address for access.
 * @param size		Access size in bytes.
 * @param flags		Window flags.
 * @return		Always returns UMA_ACCESS_OK.
 */
static uma_access_error_t
uma_mapping_mem_validate_access(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa, uint size,
	uma_window_flag_t flags)
{
	ASSERT(mapping);
	ASSERT(uma_mapping_mem_is_initialized(mapping));

	/* No MEM-specific validation, all checks done at window layer */
	return UMA_ACCESS_OK;
}

/**
 * Check if MEM mapping covers specified range (MEM mapping).
 *
 * Returns FALSE if mapping uninitialized. For initialized mapping, checks if
 * requested range falls within mapped region.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to check.
 * @param size		Size of region to check in bytes.
 * @return		TRUE if mapping covers requested range, FALSE otherwise.
 */
static bool
uma_mapping_mem_can_access(uma_mapping_t *mapping, uma_pa_t addr_pa, uint size)
{
	ASSERT(mapping);

	/* If uninitialized, range not covered */
	if (!uma_mapping_mem_is_initialized(mapping)) {
		return FALSE;
	}

	return UMA_RANGE_WITHIN(addr_pa, size, mapping->addr_pa, mapping->size);
}

/**
 * Prepare MEM mapping access (MEM mapping).
 *
 * Pure PA to VA translation using identity mapping. No auto-remapping needed for MEM
 * (fully backed), so the entire requested size is always reported as available.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address for access.
 * @param size		Access size in bytes.
 * @param flags		Window flags (unused for MEM).
 * @return		Access result with VA for addr_pa (same as addr_pa) and avail_size == size.
 */
static uma_access_result_t
uma_mapping_mem_prepare_access(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa, uint size,
	uma_window_flag_t flags)
{
	uma_access_result_t result;

	ASSERT(mapping);

	result.addr_va    = uma_mapping_mem_pa_to_va(mapping, addr_pa);
	result.errors     = UMA_ACCESS_OK;
	result.avail_size = size;
	return result;
}

/**
 * Get total mapped size in bytes (MEM mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		Total mapped size in bytes.
 */
static uint
uma_mapping_mem_get_size(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	return mapping->size;
}

/**
 * Increment mapping reference count (MEM mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		New reference count.
 */
static uint
uma_mapping_mem_reference(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	mapping->refcount++;
	ASSERT(mapping->refcount != 0);
	return mapping->refcount;
}

/**
 * Decrement mapping reference count (MEM mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		New reference count.
 */
static uint
uma_mapping_mem_unreference(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	ASSERT(mapping->refcount > 0);

	mapping->refcount--;
	return mapping->refcount;
}

/**
 * Get current reference count (MEM mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		Current reference count.
 */
static uint
uma_mapping_mem_get_references(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	return mapping->refcount;
}

static const uma_mapping_ops_t uma_mapping_mem_ops = {
	.pa_to_va        = uma_mapping_mem_pa_to_va,
	.va_to_pa        = uma_mapping_mem_va_to_pa,
	.map             = uma_mapping_mem_map,
	.unmap           = uma_mapping_mem_unmap,
	.is_initialized  = uma_mapping_mem_is_initialized,
	.validate_access = uma_mapping_mem_validate_access,
	.can_access      = uma_mapping_mem_can_access,
	.prepare_access  = uma_mapping_mem_prepare_access,
	.get_size        = uma_mapping_mem_get_size,
	.reference       = uma_mapping_mem_reference,
	.unreference     = uma_mapping_mem_unreference,
	.get_references  = uma_mapping_mem_get_references
};

#endif /* BCM_UMA_FEATURE_MEMORY_BACKED */

/* PCIe mapping operations - for PCIe BAR windows */

/**
 * Convert physical address to virtual address (PCIe mapping).
 *
 * Translates PA to VA using the mapping's PCIe BAR window offset. Requires mapping to be
 * established with valid addr_va.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to convert.
 * @return		Virtual address within PCIe BAR window.
 */
static uma_va_t
uma_mapping_pcie_pa_to_va(uma_mapping_t *mapping, uma_pa_t addr_pa)
{
	ASSERT(mapping);
	ASSERT(mapping->addr_va != NULL);

	return (uma_va_t)(uintptr)(addr_pa + (uintptr)mapping->addr_va - mapping->addr_pa);
}

/**
 * Convert virtual address to physical address (PCIe mapping).
 *
 * Translates VA to PA using the mapping's PCIe BAR window offset. Requires mapping to be
 * established with valid addr_va.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_va	Virtual address to convert.
 * @return		Physical address.
 */
static uma_pa_t
uma_mapping_pcie_va_to_pa(uma_mapping_t *mapping, uma_va_t addr_va)
{
	ASSERT(mapping);
	ASSERT(mapping->addr_va != NULL);

	return (uma_pa_t)((uintptr)addr_va - (uintptr)mapping->addr_va + mapping->addr_pa);
}

/**
 * Establish or update channel hardware mapping for specified address range.
 *
 * Creates or updates a channel hardware mapping to cover requested physical address range.
 * Handles both fixed and moveable mappings. May reuse existing subchannel mapping or allocate
 * new one.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to map.
 * @param size		Size of region to map in bytes.
 * @param flags		Window flags.
 * @return		Virtual address for accessing addr_pa, or NULL on failure.
 */
static uma_va_t
uma_mapping_pcie_map(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa, uint size,
	uma_window_flag_t flags)
{
	uma_pa_t addr_pa_align;
	uint window_count, new_size, window_size;
	pcie_bar_attr_t attrs = PCIE_BAR_ATTR_NONE;

	ASSERT(mapping);
	ASSERT(addr_pa != 0);
	ASSERT(size != 0);
	ASSERT(mapping->moveable || mapping->addr_pa == 0);

	if (flags & UMA_WINDOW_FLAG_PCIE_ATTR_APROT_PRIV) {
		attrs |= PCIE_BAR_ATTR_APROT_PRIV;
	}
	if (flags & UMA_WINDOW_FLAG_PCIE_ATTR_APROT_SECURE) {
		attrs |= PCIE_BAR_ATTR_APROT_SECURE;
	}
	if (flags & UMA_WINDOW_FLAG_PCIE_ATTR_APROT_ENABLE) {
		attrs |= PCIE_BAR_ATTR_APROT_ENABLE;
	}

	window_size   = pcie_bar_get_window_size(ui->osh, mapping->channel);
	if (window_size == 0) {
		return NULL;
	}
	addr_pa_align = UMA_ALIGN_TO(addr_pa, window_size);
	window_count  = uma_calculate_page_count(addr_pa, size, window_size);
	new_size      = window_count * window_size;

	/* Update PCIe BAR window mapping */
	if (mapping->addr_va) {
		ASSERT(mapping->subchannel != UMA_SUBCHANNEL_ANY);
		if (mapping->size >= new_size) {
			/* Use current PCIe BAR window mapping */
			ASSERT(pcie_bar_window_get_size(ui->osh, mapping->channel,
				mapping->subchannel) >= mapping->size);
			mapping->addr_pa = addr_pa_align;
			mapping->addr_va = pcie_bar_window_set(ui->osh, mapping->channel,
				mapping->subchannel, mapping->addr_pa, attrs);
			UMA_DEBUG(ui->osh,
				"updated PCIe BAR window mapping, addr_pa=" FORMAT_PA " "
				"addr_va=" FORMAT_VA " size=%u\n",
				mapping->addr_pa, mapping->addr_va, mapping->size);
		} else {
			/* Current PCIe BAR window mapping is too small */
			pcie_bar_window_unmap(ui->osh, mapping->channel, mapping->subchannel);
			mapping->addr_pa = addr_pa_align;
			mapping->addr_va = NULL;
			mapping->subchannel = UMA_SUBCHANNEL_ANY;
			UMA_DEBUG(ui->osh,
				"unmapping PCIe BAR window mapping, need size=%u have size=%u\n",
				new_size, mapping->size);
			mapping->size = new_size;
		}
	} else {
		mapping->addr_pa = addr_pa_align;
		mapping->size    = new_size;
	}

	if (mapping->addr_va == NULL) {
		/* Create a new PCIe BAR window mapping */
		mapping->addr_va = pcie_bar_window_map(ui->osh,
			mapping->channel, mapping->subchannel,
			mapping->size, mapping->addr_pa,
			mapping->moveable, attrs, &mapping->subchannel, "uma");
		UMA_DEBUG(ui->osh,
			"created PCIe BAR window mapping, addr_pa=" FORMAT_PA " addr_va=" FORMAT_VA
			" size=%u\n",
			mapping->addr_pa, mapping->addr_va, mapping->size);
	}

	if (mapping->addr_va == NULL || mapping->subchannel == UMA_SUBCHANNEL_ANY) {
		return NULL;
	}

	ASSERT(addr_pa >= mapping->addr_pa);
	return uma_offset_va(mapping->addr_va, addr_pa - mapping->addr_pa);
}

/**
 * Release channel hardware mapping resources.
 *
 * Unmaps the PCIe BAR window associated with this mapping.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 */
static void
uma_mapping_pcie_unmap(uma_info_t *ui, uma_mapping_t *mapping)
{
	ASSERT(mapping);

	if (mapping->subchannel != UMA_SUBCHANNEL_ANY) {
		pcie_bar_window_unmap(ui->osh, mapping->channel, mapping->subchannel);
		mapping->addr_va = NULL;
		mapping->subchannel = UMA_SUBCHANNEL_ANY;
	}
}

/**
 * Check if PCIe mapping is initialized (PCIe mapping).
 *
 * Mapping is considered initialized when it has valid PCIe BAR window mapping
 * (addr_va != NULL indicates successful PCIe BAR window allocation).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		TRUE if mapping is initialized, FALSE otherwise.
 */
static bool
uma_mapping_pcie_is_initialized(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	return mapping->addr_va != NULL && mapping->size != 0;
}

/**
 * Validate PCIe mapping access.
 *
 * PCIe-specific validation:
 * - UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR windows require channel repositioning, not allowed from ISR
 * - Mapping must cover access range
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address for access.
 * @param size		Access size in bytes.
 * @param flags		Window flags.
 * @return		UMA_ACCESS_OK or specific error code.
 */
static uma_access_error_t
uma_mapping_pcie_validate_access(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa,
	uint size, uma_window_flag_t flags)
{
	ASSERT(mapping);
	ASSERT(uma_mapping_pcie_is_initialized(mapping));

	/* UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR windows require channel repositioning, which is not
	 * allowed from ISR. We relax this restriction in panic context to allow window
	 * repositioning during crash dumps.
	 */
	if (in_isr(ui->osh) && !in_panic(ui->osh) && (flags & UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR)) {
		return UMA_ACCESS_FAIL_CONTEXT;
	}

	if (!UMA_RANGE_WITHIN(addr_pa, size, mapping->addr_pa, mapping->size)) {
		return UMA_ACCESS_FAIL_COVERAGE;
	}

	return UMA_ACCESS_OK;
}

/**
 * Check if PCIe mapping covers specified range (PCIe mapping).
 *
 * Returns FALSE if mapping uninitialized (instead of ASSERT). Called during auto-remap
 * to check if range already covered before remapping.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to check.
 * @param size		Size of region to check in bytes.
 * @return		TRUE if mapping covers requested range, FALSE otherwise.
 */
static bool
uma_mapping_pcie_can_access(uma_mapping_t *mapping, uma_pa_t addr_pa, uint size)
{
	ASSERT(mapping);

	/* If uninitialized, range not covered */
	if (!uma_mapping_pcie_is_initialized(mapping)) {
		return FALSE;
	}

	return UMA_RANGE_WITHIN(addr_pa, size, mapping->addr_pa, mapping->size);
}

/**
 * Prepare PCIe mapping access (PCIe mapping).
 *
 * - PA to VA translation with automatic PCIe BAR window remapping.
 * - Auto-remaps the subchannel if UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR is set and the range is
 *   not covered by the current mapping; this is the only case that may report less than size
 *   as available (avail_size below).
 * - A single call remaps at most one physical BAR window, capped to whatever remains until the
 *   current window boundary, even when addr_pa is not itself window-aligned. Callers needing
 *   more than avail_size loop, advancing addr_pa by avail_size each time.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address for access.
 * @param size		Access size in bytes.
 * @param flags		Window flags.
 * @return		Access result: VA for addr_pa and how much of size is available there
 *			(avail_size) on success, or NULL addr_va with errors set to
 *			UMA_ACCESS_FAIL_MAPPING on remap failure.
 */
static uma_access_result_t
uma_mapping_pcie_prepare_access(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa, uint size,
	uma_window_flag_t flags)
{
	uma_access_result_t result = { NULL, UMA_ACCESS_OK, 0 };
	uint window_size, remap_size;

	ASSERT(mapping);

	/* Auto-remap if needed. UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR implies
	 * UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR.
	 */
	if (flags & UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR) {
		if (!uma_mapping_pcie_can_access(mapping, addr_pa, size)) {
			/* Cap to the distance remaining to the current window boundary, not a
			 * flat window_size: otherwise an unaligned addr_pa could still span
			 * two windows in one remap.
			 */
			window_size = pcie_bar_get_window_size(ui->osh, mapping->channel);
			if (window_size == 0) {
				result.errors = UMA_ACCESS_FAIL_MAPPING;
				return result;
			}
			remap_size  = window_size - (uint)(addr_pa % window_size);
			remap_size  = MIN(size, remap_size);
			if (uma_mapping_pcie_map(ui, mapping, addr_pa, remap_size, flags) == NULL) {
				result.errors = UMA_ACCESS_FAIL_MAPPING;
				return result;
			}
		}
	}

	ASSERT(mapping->addr_va != NULL);
	result.addr_va    = uma_mapping_pcie_pa_to_va(mapping, addr_pa);
	result.avail_size = MIN(size, (uint)(mapping->addr_pa + mapping->size - addr_pa));
	return result;
}

/**
 * Get total mapped size in bytes (PCIe mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		Total mapped size in bytes.
 */
static uint
uma_mapping_pcie_get_size(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	return mapping->size;
}

/**
 * Increment mapping reference count (PCIe mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		New reference count.
 */
static uint
uma_mapping_pcie_reference(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	mapping->refcount++;
	ASSERT(mapping->refcount != 0);
	return mapping->refcount;
}

/**
 * Decrement mapping reference count (PCIe mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		New reference count.
 */
static uint
uma_mapping_pcie_unreference(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	ASSERT(mapping->refcount != 0);
	mapping->refcount--;
	return mapping->refcount;
}

/**
 * Get current reference count (PCIe mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		Current reference count.
 */
static uint
uma_mapping_pcie_get_references(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	return mapping->refcount;
}

static const uma_mapping_ops_t uma_mapping_pcie_ops = {
	.pa_to_va        = uma_mapping_pcie_pa_to_va,
	.va_to_pa        = uma_mapping_pcie_va_to_pa,
	.map             = uma_mapping_pcie_map,
	.unmap           = uma_mapping_pcie_unmap,
	.is_initialized  = uma_mapping_pcie_is_initialized,
	.validate_access = uma_mapping_pcie_validate_access,
	.can_access      = uma_mapping_pcie_can_access,
	.prepare_access  = uma_mapping_pcie_prepare_access,
	.get_size        = uma_mapping_pcie_get_size,
	.reference       = uma_mapping_pcie_reference,
	.unreference     = uma_mapping_pcie_unreference,
	.get_references  = uma_mapping_pcie_get_references
};

/**
 * Convert physical address to virtual address (UBUS mapping).
 *
 * Translates PA to VA using the mapping's ioremap offset. Requires mapping to be established
 * with valid addr_va.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to convert.
 * @return		Virtual address within ioremap region.
 */
static uma_va_t
uma_mapping_ubus_pa_to_va(uma_mapping_t *mapping, uma_pa_t addr_pa)
{
	ASSERT(mapping);
	ASSERT(mapping->addr_va != NULL);

	return (uma_va_t)(uintptr)(addr_pa + (uintptr)mapping->addr_va - mapping->addr_pa);
}

/**
 * Convert virtual address to physical address (UBUS mapping).
 *
 * Translates VA to PA using the mapping's ioremap offset. Requires mapping to be established
 * with valid addr_va.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_va	Virtual address to convert.
 * @return		Physical address.
 */
static uma_pa_t
uma_mapping_ubus_va_to_pa(uma_mapping_t *mapping, uma_va_t addr_va)
{
	ASSERT(mapping);
	ASSERT(mapping->addr_va != NULL);

	return (uma_pa_t)((uintptr)addr_va - (uintptr)mapping->addr_va + mapping->addr_pa);
}

/**
 * Establish or update ioremap mapping for specified address range (UBUS mapping).
 *
 * Creates or updates ioremap mapping to cover requested physical address range. Uses adaptive
 * sizing to reduce remapping frequency for nearby accesses. Maximum size limited to
 * UMA_MAX_IOREMAP_PAGES.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to map.
 * @param size		Size of region to map in bytes.
 * @param flags		Window flags.
 * @return		Virtual address for accessing addr_pa, or NULL on failure.
 */
static uma_va_t
uma_mapping_ubus_map(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa, uint size,
	uma_window_flag_t flags)
{
	uma_pa_t addr_pa_align, delta;
	uint page_count;

	ASSERT(mapping);
	ASSERT(addr_pa != 0);
	ASSERT(size != 0);
	ASSERT(mapping->moveable || mapping->addr_pa == 0);

	addr_pa_align = UMA_ALIGN_TO(addr_pa, PAGE_SIZE);
	page_count    = uma_calculate_page_count(addr_pa, size, PAGE_SIZE);

	/* Scale up page count if moving within limited range to reduce remapping */
	delta = (addr_pa_align > mapping->addr_pa) ?
		(addr_pa_align - mapping->addr_pa) : (mapping->addr_pa - addr_pa_align);
	if (delta <= UMA_MAX_IOREMAP_PAGES * PAGE_SIZE) {
		page_count = MAX(page_count,
			MIN((mapping->size / PAGE_SIZE) * 2, UMA_MAX_IOREMAP_PAGES));
	} else {
		page_count = MAX(page_count, mapping->size / PAGE_SIZE);
	}

	mapping->addr_pa = addr_pa_align;
	mapping->size    = page_count * PAGE_SIZE;

	/* Unmap current mapping */
	if (mapping->addr_va != NULL) {
		iounmap(mapping->addr_va);
	}

	/* Configure new ioremap mapping */
	mapping->addr_va = ioremap(mapping->addr_pa, mapping->size);
	UMA_DEBUG(ui->osh,
		"created ioremap mapping, addr_pa=" FORMAT_PA " addr_va=" FORMAT_VA "size=%u\n",
		mapping->addr_pa, mapping->addr_va, mapping->size);

	if (mapping->addr_va == NULL) {
		return NULL;
	}

	ASSERT(addr_pa >= mapping->addr_pa);
	return uma_offset_va(mapping->addr_va, addr_pa - mapping->addr_pa);
}

/**
 * Release ioremap hardware mapping resources (UBUS mapping).
 *
 * Unmaps the ioremap region associated with this mapping.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 */
static void
uma_mapping_ubus_unmap(uma_info_t *ui, uma_mapping_t *mapping)
{
	ASSERT(mapping);

	if (mapping->addr_va) {
		iounmap(mapping->addr_va);
		mapping->addr_va = NULL;
	}
}

/**
 * Check if UBUS mapping is initialized (UBUS mapping).
 *
 * Mapping is considered initialized when it has valid ioremap region
 * (addr_va != NULL indicates successful ioremap allocation).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		TRUE if mapping is initialized, FALSE otherwise.
 */
static bool
uma_mapping_ubus_is_initialized(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	return mapping->addr_va != NULL && mapping->size != 0;
}

/**
 * Validate UBUS mapping access.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address for access.
 * @param size		Access size in bytes.
 * @param flags		Window flags (unused for UBUS).
 * @return		UMA_ACCESS_OK or specific error code.
 */
static uma_access_error_t
uma_mapping_ubus_validate_access(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa,
	uint size, uma_window_flag_t flags)
{
	ASSERT(mapping);
	ASSERT(uma_mapping_ubus_is_initialized(mapping));

	if (!UMA_RANGE_WITHIN(addr_pa, size, mapping->addr_pa, mapping->size)) {
		return UMA_ACCESS_FAIL_COVERAGE;
	}

	return UMA_ACCESS_OK;
}

/**
 * Check if UBUS mapping covers specified range (UBUS mapping).
 *
 * Returns FALSE if mapping uninitialized. For initialized mapping, checks if
 * requested range falls within ioremap region.
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address to check.
 * @param size		Size of region to check in bytes.
 * @return		TRUE if mapping covers requested range, FALSE otherwise.
 */
static bool
uma_mapping_ubus_can_access(uma_mapping_t *mapping, uma_pa_t addr_pa, uint size)
{
	ASSERT(mapping);

	/* If uninitialized, range not covered */
	if (!uma_mapping_ubus_is_initialized(mapping)) {
		return FALSE;
	}

	return UMA_RANGE_WITHIN(addr_pa, size, mapping->addr_pa, mapping->size);
}

/**
 * Prepare UBUS mapping access (UBUS mapping).
 *
 * Pure PA to VA translation using ioremap offset. No auto-remapping for UBUS: the mapping
 * must be moved explicitly, and is provisioned by its creator to cover the window's full
 * range up front, so the entire requested size is always reported as available in one call.
 * UBUS has no page/window concept to chunk around.
 *
 * @ref uma_mapping_ops_t
 *
 * @param ui		Pointer to UMA info (unused for UBUS).
 * @param mapping	Pointer to mapping structure.
 * @param addr_pa	Physical address for access.
 * @param size		Access size in bytes.
 * @param flags		Window flags (unused for UBUS).
 * @return		Access result with VA for addr_pa and avail_size == size.
 */
static uma_access_result_t
uma_mapping_ubus_prepare_access(uma_info_t *ui, uma_mapping_t *mapping,
	uma_pa_t addr_pa, uint size, uma_window_flag_t flags)
{
	uma_access_result_t result;

	ASSERT(mapping);
	result.addr_va    = uma_mapping_ubus_pa_to_va(mapping, addr_pa);
	result.errors     = UMA_ACCESS_OK;
	result.avail_size = size;
	return result;
}

/**
 * Get total mapped size in bytes (UBUS mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		Total mapped size in bytes.
 */
static uint
uma_mapping_ubus_get_size(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	return mapping->size;
}

/**
 * Increment mapping reference count (UBUS mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		New reference count.
 */
static uint
uma_mapping_ubus_reference(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	mapping->refcount++;
	ASSERT(mapping->refcount != 0);
	return mapping->refcount;
}

/**
 * Decrement mapping reference count (UBUS mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		New reference count.
 */
static uint
uma_mapping_ubus_unreference(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	ASSERT(mapping->refcount != 0);
	mapping->refcount--;
	return mapping->refcount;
}

/**
 * Get current reference count (UBUS mapping).
 *
 * @ref uma_mapping_ops_t
 *
 * @param mapping	Pointer to mapping structure.
 * @return		Current reference count.
 */
static uint
uma_mapping_ubus_get_references(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	return mapping->refcount;
}

static const uma_mapping_ops_t uma_mapping_ubus_ops = {
	.pa_to_va        = uma_mapping_ubus_pa_to_va,
	.va_to_pa        = uma_mapping_ubus_va_to_pa,
	.map             = uma_mapping_ubus_map,
	.unmap           = uma_mapping_ubus_unmap,
	.is_initialized  = uma_mapping_ubus_is_initialized,
	.validate_access = uma_mapping_ubus_validate_access,
	.can_access      = uma_mapping_ubus_can_access,
	.prepare_access  = uma_mapping_ubus_prepare_access,
	.get_size        = uma_mapping_ubus_get_size,
	.reference       = uma_mapping_ubus_reference,
	.unreference     = uma_mapping_ubus_unreference,
	.get_references  = uma_mapping_ubus_get_references
};

/**
 * Get appropriate mapping operations based on window flags and bus type.
 *
 * @param ui		Pointer to UMA info.
 * @param window_flags	Window flags.
 * @return		Pointer to appropriate mapping ops structure.
 */
static const uma_mapping_ops_t*
uma_get_mapping_ops(uma_info_t *ui, uma_window_flag_t window_flags)
{
	if (window_flags & UMA_WINDOW_FLAG_MEMORY_BACKED) {
#if defined(BCM_UMA_FEATURE_MEMORY_BACKED)
		return &uma_mapping_mem_ops;
#else /* BCM_UMA_FEATURE_MEMORY_BACKED */
		/* Memory-backed windows not supported in this build */
		UMA_ERROR(ui->osh, "memory-backed windows not supported in this build\n");
		ASSERT(0);
		return NULL;
#endif /* BCM_UMA_FEATURE_MEMORY_BACKED */
	}

	if (BUSTYPE(ui->bustype) == PCI_BUS) {
		return &uma_mapping_pcie_ops;
	} else {
		return &uma_mapping_ubus_ops;
	}
}

#endif /* !DONGLEBUILD */

// #endregion

// #region Mapping management

#if !defined(DONGLEBUILD)

/**
 * Calculate number of pages needed to fully cover specified address range.
 *
 * @param addr_start	Starting physical address.
 * @param size		Address range size in bytes.
 * @param page_size	Page size (PCIE_BAR_PAGE_SIZE or PAGE_SIZE).
 * @return		Number of pages required.
 */
static uint
uma_calculate_page_count(uma_pa_t addr_start, uint size, uint page_size)
{
	uint64 start_page, end_page;
	uint page_count;

	ASSERT(size != 0);
	ASSERT(page_size != 0);

	start_page = addr_start / page_size;
	end_page   = (addr_start + size + page_size - 1) / page_size;
	page_count = (uint)(end_page - start_page);

	ASSERT(page_count == (end_page - start_page)); /* Ensure no overflow */
	return page_count;
}

/**
 * Set a UMA mapping to a new physical address.
 *
 * Updates an existing mapping to point to a new physical address region. The mapping
 * implementation handles all address alignment and page boundary details internally.
 *
 * @note Only moveable mappings can be moved.
 * @note Mapping implementations may round up size and align addresses as needed.
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to UMA mapping structure.
 * @param addr_pa	New physical address (must not be 0).
 * @param size		New size in bytes.
 * @param window_flags	Window flags for tracing and debugging.
 * @return		Virtual address corresponding to addr_pa, or NULL on mapping failure.
 */
static uma_va_t
uma_mapping_set(uma_info_t *ui, uma_mapping_t *mapping, uma_pa_t addr_pa, uint size,
	uma_window_flag_t window_flags)
{
	uma_va_t addr_va;

	ASSERT(mapping);
	ASSERT(addr_pa != 0);
	ASSERT(size != 0);
	ASSERT(mapping->moveable || mapping->addr_pa == 0);
	ASSERT(mapping->ops && mapping->ops->map);
	ASSERT(!mapping->external);

	UMA_DEBUG(ui->osh,
		"setting mapping, addr_pa=" FORMAT_PA " size=0x%08x\n", addr_pa, size);

#if defined(BCM_BTRACE)
	if (window_flags & UMA_WINDOW_FLAG_BTRACE) {
		btrace(ui->osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_MAPPING_SET_START,
			btrace_get_id(mapping), addr_pa, size,
			NIC_ONLY(
				((mapping->channel & 0xFF) | ((mapping->subchannel & 0xFF) << 8)),
				0));
	}
#endif /* BCM_BTRACE */

	/* Use ops interface to perform platform-specific remapping - returns client-ready VA */
	addr_va = mapping->ops->map(ui, mapping, addr_pa, size, window_flags);
	if (addr_va == NULL) {
		/* Expected when the requested region exceeds available window capacity, e.g. a
		 * client falling back to another channel.
		 */
		UMA_DEBUG(ui->osh, "mapping remap failed\n");
		return NULL;
	}

	UMA_DEBUG(ui->osh,
		"mapping set, addr_pa=" FORMAT_PA " addr_va=" FORMAT_VA "\n",
		addr_pa, addr_va);

#if defined(BCM_BTRACE)
	if (window_flags & UMA_WINDOW_FLAG_BTRACE) {
		btrace(ui->osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_MAPPING_SET_END,
			btrace_get_id(mapping), btrace_get_id(addr_va));
	}
#endif /* BCM_BTRACE */

	return addr_va;
}

/**
 * Create a UMA mapping.
 *
 * Creates a new UMA mapping structure that maps physical memory regions into virtual address
 * space. All mappings operate on full 4K page boundaries. If addr_pa is 0, the mapping
 * structure is created but actual hardware mapping is deferred until uma_mapping_set() is
 * called.
 *
 * Moveable mappings can be moved after creation using uma_mapping_set(). Fixed mappings
 * can only be set once.
 *
 * @param ui		Pointer to UMA info.
 * @param moveable	TRUE if mapping can be moved after creation, FALSE if fixed.
 * @param channel	Channel index hint for PCIe bus, ignored on other buses.
 * @param subchannel	Subchannel hint for PCIe bus, ignored on other buses.
 * @param window_flags	Window flags for tracing and debugging.
 * @return		Pointer to mapping structure, or NULL on memory allocation error.
 */
static uma_mapping_t*
uma_mapping_create(uma_info_t *ui, bool moveable, uma_channel_t channel,
	uma_subchannel_t subchannel, uma_window_flag_t window_flags)
{
	uma_mapping_t *mapping;
	uma_channel_info_t *bi;

	UMA_DEBUG(ui->osh, "creating mapping, moveable=%u channel=%u subchannel=%u\n",
		moveable, channel, subchannel);

	mapping = (uma_mapping_t*)MALLOCZ(ui->osh, sizeof(uma_mapping_t));
	if (mapping) {
#if defined(BCM_BTRACE)
		if (window_flags & UMA_WINDOW_FLAG_BTRACE) {
			btrace(ui->osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_MAPPING_CREATE,
				btrace_get_id(mapping),
				moveable | ((channel & 0xFF) << 8) | ((subchannel & 0xFF) << 16));
		}
#endif /* BCM_BTRACE */

		mapping->moveable     = moveable;
#if !defined(DONGLEBUILD)
		mapping->channel     = channel;
		mapping->subchannel  = subchannel;
#endif /* !DONGLEBUILD */
		mapping->ops	      = uma_get_mapping_ops(ui, window_flags);

		bi = UMA_CHANNEL_INFO(ui, channel);
		mapping->next	      = bi->mapping[moveable];
		bi->mapping[moveable] = mapping;
	}

	ASSERT(mapping != NULL);
	return mapping;
}

/**
 * Destroy a UMA mapping.
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to UMA mapping structure.
 * @param window_flags	Window flags for tracing and debugging.
 */
static void
uma_mapping_destroy(uma_info_t *ui, uma_mapping_t *mapping, uma_window_flag_t window_flags)
{
	uma_channel_info_t *bi;

	if (mapping) {
		UMA_DEBUG(ui->osh,
			"destroying mapping for addr_pa=" FORMAT_PA "\n", mapping->addr_pa);

		ASSERT(mapping->ops && mapping->ops->unmap);

#if defined(BCM_BTRACE)
		if (window_flags & UMA_WINDOW_FLAG_BTRACE) {
			btrace(ui->osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_MAPPING_DESTROY,
				btrace_get_id(mapping));
		}
#endif /* BCM_BTRACE */

		/* Nobody can be referncing this mapping anymore */
		ASSERT(mapping->ops->get_references(mapping) == 0);

		mapping->ops->unmap(ui, mapping);

		bi = UMA_CHANNEL_INFO(ui, mapping->channel);

		/* Remove from mapping list */
		if (bi->mapping[mapping->moveable] == mapping) {
			bi->mapping[mapping->moveable] = mapping->next;
		} else {
			uma_mapping_t *it = bi->mapping[mapping->moveable];
			while (it) {
				if (it->next == mapping) {
					it->next = mapping->next;
					break;
				}
				it = it->next;
			}
		}

		MFREE(ui->osh, mapping, sizeof(uma_mapping_t));
	}
}

/**
 * Increment the reference count for a UMA mapping.
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to UMA mapping structure.
 * @param window_flags	Window flags for tracing and debugging.
 * @return		New reference count.
 */
static int
uma_mapping_start_use(uma_info_t *ui, uma_mapping_t *mapping, uma_window_flag_t window_flags)
{
	uint refcount;

	ASSERT(mapping);
	ASSERT(mapping->ops && mapping->ops->reference);

	refcount = mapping->ops->reference(mapping);

	UMA_DEBUG(ui->osh,
		"mapping start use, addr_pa=" FORMAT_PA " refcount=%u\n",
		mapping->addr_pa, refcount);

	return refcount;
}

/**
 * Decrement the reference count for a UMA mapping.
 *
 * If reference count reaches 0, the mapping is automatically destroyed.
 *
 * @param ui		Pointer to UMA info.
 * @param mapping	Pointer to UMA mapping structure.
 * @param window_flags	Window flags for tracing and debugging.
 * @return		New reference count, or 0 if mapping was destroyed.
 */
static int
uma_mapping_end_use(uma_info_t *ui, uma_mapping_t *mapping, uma_window_flag_t window_flags)
{
	uint refcount;

	ASSERT(mapping);
	ASSERT(mapping->ops && mapping->ops->unreference);

	refcount = mapping->ops->unreference(mapping);

	UMA_DEBUG(ui->osh,
		"mapping end use, addr_pa=" FORMAT_PA " refcount=%u\n",
		mapping->addr_pa, refcount);

	if (refcount == 0) {
		uma_mapping_destroy(ui, mapping, window_flags);
	}

	return refcount;
}

/**
 * Get the size for a UMA mapping.
 *
 * This function calculates the total mapping size in bytes from the page count. The returned size
 * represents the full 4K page-aligned region that is actually mapped in hardware, which may
 * be larger than the originally requested size due to page alignment requirements.
 *
 * @param mapping	Pointer to UMA mapping structure, may be NULL.
 * @return		Total mapped size in bytes, or 0 if mapping is NULL.
 */
uint
uma_mapping_get_size(uma_mapping_t *mapping)
{
	ASSERT(mapping);
	ASSERT(mapping->ops && mapping->ops->get_size);

	return mapping->ops->get_size(mapping);
}

/**
 * Get mapping physical address.
 *
 * @param mapping	Pointer to UMA mapping structure.
 * @return		Mapped physical address, or 0 if mapping is NULL.
 */
uma_pa_t
uma_mapping_get_pa(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	return mapping->addr_pa;
}

/**
 * Get mapping virtual address.
 *
 * @param mapping	Pointer to UMA mapping structure.
 * @return		Mapped virtual address, or NULL if mapping is NULL.
 */
uma_va_t
uma_mapping_get_va(uma_mapping_t *mapping)
{
	ASSERT(mapping);

	return mapping->addr_va;
}

/**
 * Check if a UMA mapping can provide access to the specified physical address region.
 *
 * Validates that the mapping has an active hardware mapping (addr_va != NULL) and that the
 * requested physical address region falls entirely within the mapped 4K page boundaries.
 *
 * @param mapping	Pointer to UMA mapping structure, may be NULL.
 * @param addr_pa	Starting physical address to check.
 * @param size		Region size in bytes.
 * @return		TRUE if mapping exists, has valid hardware mapping, and fully contains
 *			the requested region within 4K page boundaries, FALSE otherwise.
 */
bool
uma_mapping_can_access(uma_mapping_t *mapping, uma_pa_t addr_pa, uint size)
{
	if (mapping) {
		ASSERT(mapping->ops && mapping->ops->can_access);
		return mapping->ops->can_access(mapping, addr_pa, size);
	}
	return FALSE;
}

/**
 * Look up a UMA mapping that can provide access to the specified physical address region.
 *
 * Since this function is used to search for existing mappings that can be shared, only
 * fixed mappings are searched.
 *
 * @param ui		Pointer to UMA info.
 * @param channel	Channel to search.
 * @param addr_pa	Starting physical address.
 * @param size		Region size in bytes.
 * @return		Pointer to compatible mapping, or NULL if none found.
 */
static uma_mapping_t*
uma_mapping_lookup(uma_info_t *ui, uma_channel_t channel, uma_pa_t addr_pa, uint size)
{
	uma_mapping_t * mapping;

	ASSERT(addr_pa != 0);
	ASSERT(size != 0);

	mapping = UMA_CHANNEL_INFO(ui, channel)->mapping[UMA_MAPPING_FIXED];
	while (mapping) {
		ASSERT(!mapping->moveable);

		UMA_DEBUG(ui->osh,
			"checking mapping, addr_pa=" FORMAT_PA " size=0x%08x\n",
			mapping->addr_pa, uma_mapping_get_size(mapping));

		if (uma_mapping_can_access(mapping, addr_pa, size)) {
			UMA_DEBUG(ui->osh, "found mapping\n");
			return mapping;
		}
		mapping = mapping->next;
	}

	return NULL;
}

/**
 * Get the shared mapping, create if needed.
 *
 * @param ui		Pointer to UMA info.
 * @param channel	Channel to search.
 * @param subchannel	Subchannel index.
 * @param window_flags	Window flags for tracing and debugging.
 * @return		Pointer to shared mapping, or NULL if not available.
 */
static uma_mapping_t*
uma_mapping_get_shared(uma_info_t *ui, uma_channel_t channel, uma_subchannel_t subchannel,
	uma_window_flag_t window_flags)
{
	uma_channel_info_t *bi = UMA_CHANNEL_INFO(ui, channel);

	/* Create the shared mapping if it doesn't exist */
	if (bi->shared_mapping == NULL) {
		UMA_DEBUG(ui->osh, "creating shared mapping for channel=%u\n", channel);
		bi->shared_mapping = uma_mapping_create(ui, TRUE,
			channel, subchannel, window_flags);
		ASSERT(bi->shared_mapping);
	}

	return bi->shared_mapping;
}

/**
 * Set the mapping address for a UMA window.
 *
 * @param window	Pointer to UMA window structure.
 * @param addr_pa	Starting physical address.
 * @return		TRUE if the mapping was successfully set.
 */
static bool
uma_window_set_mapping(uma_window_t *window, uma_pa_t addr_pa)
{
	uma_va_t addr_va;

	ASSERT(window->mapping != NULL);
	ASSERT(addr_pa != 0);

	/* The bus-specific mapping layer handles alignment and page counting */
	addr_va = uma_mapping_set(window->uma_info, window->mapping,
		addr_pa, window->size, window->flags);

	STATS_ONLY(window->s.miss_count++);

	return addr_va != NULL;
}

#endif /* !DONGLEBUILD */

// #endregion

// #region Access preparation

/**
 * Prepare the bus mapping for access, without running any validation.
 *
 * - Ensures the mapping is ready, remapping lazy or automatically-repositioned windows as
 *   needed, and reports via the returned avail_size how much of size is actually accessible in
 *   this one call, which may be less than size (see uma_mapping_ops_t.prepare_access).
 * - Runs no window-level or bus-level checks; callers validate separately, via
 *   @ref uma_validate_access for a single access or its component checks per chunk for
 *   chunked bulk access (@ref uma_read_internal / @ref uma_write_internal).
 * - PCIe with AUTOMATIC_BAR or USE_SHARED_BAR: maps one physical window at a time.
 * - PCIe/UBUS without those flags: each window has its own dedicated mapping.
 * - FD: no explicit action needed.
 *
 * @param window	Pointer to UMA window structure.
 * @param addr_pa	Starting physical address.
 * @param size		Requested access size in bytes.
 * @param caller_id	Caller identifier, or 0 if unspecified.
 * @return		Virtual address, available size, and UMA_ACCESS_FAIL_MAPPING on mapping
 *			failure (UMA_ACCESS_OK otherwise).
 */
uma_access_result_t
uma_prepare_access(uma_window_t *window, uma_pa_t addr_pa, uint size, btrace_id_t caller_id)
{
	uma_access_result_t result;

#if !defined(DONGLEBUILD)
	ASSERT(window->mapping);
	ASSERT(window->mapping->ops);

	/* Prepare mapping (handles lazy init and remapping) */
	result = window->mapping->ops->prepare_access(window->uma_info, window->mapping,
		addr_pa, size, window->flags);
	ASSERT(result.addr_va != NULL || result.errors != UMA_ACCESS_OK);
#else /* DONGLEBUILD */
	result.addr_va    = (uma_va_t)(uintptr)addr_pa;
	result.errors     = UMA_ACCESS_OK;
	result.avail_size = size;
#endif /* !DONGLEBUILD */

	return result;
}

/**
 * Prepare a UMA window for access and validate access parameters.
 *
 * Composes @ref uma_prepare_access (bus mapping) with @ref uma_validate_access (window and
 * bus-level validation), for callers making exactly one access per logical operation (scalar
 * accessors). Chunked bulk access uses @ref uma_read_internal / @ref uma_write_internal instead.
 *
 * @param window	Pointer to UMA window structure.
 * @param addr_pa	Starting physical address.
 * @param size		Access size in bytes.
 * @param op		Planned memory operation, @ref uma_operation_t.
 * @param mode		Access mode, @ref uma_access_mode_t.
 * @param caller_id	Caller identifier, or 0 if unspecified.
 * @return		Structure containing virtual address and access result code.
 */
uma_access_result_t
uma_prepare_and_validate_access(uma_window_t *window, uma_pa_t addr_pa, uint size,
	uma_operation_t op, uma_access_mode_t mode, btrace_id_t caller_id)
{
	uma_access_result_t result;
	uma_access_error_t error UNUSED_VAR;

	result = uma_prepare_access(window, addr_pa, size, caller_id);

	if (result.errors != UMA_ACCESS_OK) {
		return result;
	}

#if defined(BCM_UMA_FEATURE_ACCESS_CHECK)
	error = uma_validate_access(window,
		uma_window_pa_to_wa(window, addr_pa), size, mode, op);
	if (error != UMA_ACCESS_OK) {
		result.errors = error;
		return result;
	}
#endif /* BCM_UMA_FEATURE_ACCESS_CHECK */

	uma_window_update_stats(window, addr_pa, size, op);

	return result;
}

/**
 * Run read/write intercept function if available.
 *
 * @param window	Pointer to UMA window structure.
 * @param addr_pa	Starting physical address.
 * @param value		Pointer to value storage.
 * @param size		Value size in bytes.
 * @param stage		Operation type and stage, @ref uma_stage_t.
 * @return		TRUE to proceed with regular read/write operation, FALSE to skip.
 */
bool
uma_run_intercept(uma_window_t *window, uma_pa_t addr_pa, void *value, uint size, uma_stage_t stage)
{
#if defined(BCM_UMA_FEATURE_INTERCEPT)
	return window->intercept_fn == NULL ||
		(*window->intercept_fn)(window, addr_pa, value, size, stage,
			window->intercept_cbdata);
#else /* BCM_UMA_FEATURE_INTERCEPT */
	return TRUE;
#endif /* BCM_UMA_FEATURE_INTERCEPT */
}

// #endregion

// #region Statistics

/**
 * Update window access statistics.
 *
 * Non-static so that a chunked bulk access, which loops over @ref uma_prepare_access
 * rather than the single-shot @ref uma_prepare_and_validate_access, can record stats once for
 * the whole logical access after the loop completes, instead of once per chunk.
 *
 * @param window	Pointer to UMA window structure.
 * @param addr_pa	Starting physical address of the (whole, logical) access.
 * @param size		Size of the access in bytes.
 * @param op		Operation type, @ref uma_operation_t.
 */
void
uma_window_update_stats(uma_window_t *window, uma_pa_t addr_pa, uint size, uma_operation_t op)
{
#if defined(BCM_UMA_STATS)
	window->s.addr_pa_min  = MIN(window->s.addr_pa_min, addr_pa);
	window->s.addr_pa_max  = MAX(window->s.addr_pa_max, addr_pa + size - 1);
	window->s.addr_pa_last = addr_pa;

	if (op == UMA_OP_READ) {
		window->s.read_count++;
	} else if (op == UMA_OP_WRITE) {
		window->s.write_count++;
	}
#endif /* BCM_UMA_STATS */
}

/**
 * Reset statistics.
 *
 * @param ui		Pointer to UMA info.
 */
void
uma_reset_stats(uma_info_t *ui)
{
#if defined(BCM_UMA_STATS)
	uma_window_t *window;
	uma_channel_t channel;

	ASSERT(ui);

	for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
		window = ui->channel_info[channel].windows;
		while (window != NULL) {
			bzero(&window->s, sizeof(window->s));
			window->s.addr_pa_min  = UMA_ADDR_PA_NONE;
			window->s.addr_pa_last = UMA_ADDR_PA_NONE;
			window = window->next;
		}
	}
#endif /* BCM_UMA_STATS */
}

// #endregion

// #region Window management (internal)

/**
 * Get the UMA instance.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to UMA instance.
 */
uma_info_t*
uma_get_inst(osl_t *osh)
{
#if defined(BCMDONGLEHOST)
	return (uma_info_t*)((osl_pubinfo_t*)osh)->uma;
#else
	return globals(osh)->uma;
#endif /* BCMDONGLEHOST */
}

/**
 * Set UMA instance.
 *
 * @param osh		Pointer to OS handle.
 * @param ui		Pointer to UMA info, or NULL to clear.
 */
void
uma_set_inst(osl_t *osh, uma_info_t *ui)
{
#if defined(BCMDONGLEHOST)
	((osl_pubinfo_t*)osh)->uma = ui;
#else
	globals(osh)->uma = ui;
#endif /* BCMDONGLEHOST */
}

/**
 * Get the SI handle.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to SI handle.
 */
si_t*
uma_get_bus_handle(osl_t *osh)
{
	return uma_get_inst(osh)->sih;
}

/**
 * Set bus handle for UMA.
 *
 * Provides the SI handle to UMA after si_attach() completes. This enables
 * convenience macros like uma_get_core_pa() that require SI layer access.
 *
 * @param osh		Pointer to OS handle.
 * @param sih		Pointer to SI handle.
 */
void
BCMATTACHFN(uma_set_bus_handle)(osl_t *osh, si_t *sih)
{
	uma_info_t *ui = uma_get_inst(osh);

	ASSERT(ui != NULL);
	ASSERT(sih != NULL);

	ui->sih = sih;
}

/**
 * Return TRUE when subchannel count is limited.
 *
 * See bcm_pcie_bar.h for more information on subchannel layout.
 *
 * @param osh		Pointer to OS handle.
 * @param channel	Channel to check.
 * @return		TRUE if we have limited subchannels available, or using non-PCIe bus.
 */
bool
uma_have_limited_subchannels(osl_t *osh, uma_channel_t channel)
{
#if !defined(DONGLEBUILD)
	uma_info_t *ui = uma_get_inst(osh);

	ASSERT(ui);

	if (BUSTYPE(ui->bustype) == PCI_BUS) {
		return pcie_bar_get_window_count(osh, channel) <= 16;
	}
#endif /* !DONGLEBUILD */

	return FALSE;
}

/**
 * Find a UMA window by id.
 *
 * @param osh		Pointer to OS handle.
 * @param id		Pointer to window identifier string.
 * @return		Pointer to UMA window structure, or NULL if not found.
 */
uma_window_t*
uma_window_find_by_id(osl_t *osh, const char *id)
{
	uma_info_t *ui = uma_get_inst(osh);
	uma_window_t *window;
	uma_channel_t channel;

	ASSERT(id && *id);

	for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
		window = ui->channel_info[channel].windows;
		while (window) {
			if (strncmp(window->id, id, 64) == 0) {
				return window;
			}
			window = window->next;
		}
	}
	return NULL;
}

/**
 * Calculate all three address types from one known address type.
 *
 * Given one address type (PA, VA, or WA), calculates the other two address types
 * relative to the specified window. This enables efficient address type conversion
 * without redundant calculations.
 *
 * @param window	Pointer to UMA window structure.
 * @param addr_type	Which address type is provided in addr structure.
 * @param addr		Pointer to address set structure (input/output).
 *			On input: Contains one address (PA, VA, or WA) depending on addr_type.
 *			On output: All three address fields populated.
 * @return		TRUE on success, FALSE if addr_type invalid.
 */
bool
uma_window_calculate_addresses(uma_window_t *window, uma_addr_type_t addr_type,
	uma_addr_set_t *addr)
{
	ASSERT(UMA_WINDOW_VALID(window));
	ASSERT(addr != NULL);

	switch (addr_type) {
		case UMA_ADDR_TYPE_PA:
			addr->addr_va = uma_window_pa_to_va(window, addr->addr_pa);
			addr->addr_wa = uma_window_pa_to_wa(window, addr->addr_pa);
			return TRUE;
		case UMA_ADDR_TYPE_VA:
			addr->addr_pa = uma_window_va_to_pa(window, addr->addr_va);
			addr->addr_wa = uma_window_pa_to_wa(window, addr->addr_pa);
			return TRUE;
		case UMA_ADDR_TYPE_WA:
			addr->addr_pa = uma_window_wa_to_pa(window, addr->addr_wa);
			addr->addr_va = uma_window_pa_to_va(window, addr->addr_pa);
			return TRUE;
		default:
			UMA_ERROR_WINDOW(window->uma_info->osh, window,
				"invalid address type %d\n", addr_type);
			ASSERT(FALSE);
			return FALSE;
	}
}

/**
 * Modify flags for the specified window.
 *
 * @note Not all flags can be modified.
 *
 * @param window	Pointer to UMA window structure.
 * @param flags		Flags to modify.
 * @param value		New flags value.
 */
void
uma_window_set_flag(uma_window_t *window, uint32 flags, uint32 value)
{
	ASSERT(UMA_WINDOW_VALID(window));

	flags &= (UMA_WINDOW_FLAG_TRACE_DEBUG | UMA_WINDOW_FLAG_TRACE_RW | UMA_WINDOW_FLAG_BTRACE);

	window->flags &= ~flags;
	window->flags |= (value & flags);
}

/**
 * Modify flags for all windows.
 *
 * @note Not all flags can be modified.
 *
 * @param osh		Pointer to OS handle.
 * @param flags		Flags to modify.
 * @param value		New flags value.
 */
void
uma_window_set_flag_all(osl_t *osh, uint32 flags, uint32 value)
{

	uma_info_t *ui = uma_get_inst(osh);
	uma_window_t *window;
	uma_channel_t channel;

	ASSERT(ui);

	for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
		window = ui->channel_info[channel].windows;
		while (window) {
			uma_window_set_flag(window, flags, value);
			window = window->next;
		}
	}
}

/**
 * Get the UMA shared window.
 *
 * - The shared window is intended for infrequent or short-term use.
 * - The shared window is a 4K page-aligned window.
 * - Clients can change the window mapping and then use it to access the mapped memory region.
 * - There is no obligation to restore the shared window after use.
 * - Clients need to make sure the window remains static for the duration of use.
 * - Shared windows are not thread safe.
 *
 * Also see dedicated read/write functions that use the shared window: @ref uma_shared_read16,
 * @ref uma_shared_read32, @ref uma_shared_write16, @ref uma_shared_write32
 *
 * @param osh		Pointer to OS handle.
 * @param channel	Channel to use.
 * @return		Pointer to shared window.
 */
uma_window_t*
uma_get_shared_window_ex(osl_t *osh, uma_channel_t channel)
{
	uma_info_t *ui = uma_get_inst(osh);
	uma_window_t *window;

	ASSERT(ui != NULL);
	ASSERT(UMA_CHANNEL_VALID(ui, channel));

	window = UMA_CHANNEL_INFO(ui, channel)->shared_window;
	ASSERT(window != NULL);

	return window;
}

/**
 * Get the UMA shared window and set it to the specified physical address.
 *
 * This function retrieves the shared UMA window and then configures it to access the specified
 * physical address. This is a convenience function that combines the
 * @ref uma_get_shared_window_ex and @ref uma_window_set.
 *
 * @param osh		Pointer to OS handle.
 * @param channel	Channel to use.
 * @param addr_pa	Starting physical address.
 * @return		Pointer to shared window.
 */
uma_window_t*
uma_get_shared_window_at_ex(osl_t *osh, uma_channel_t channel, uma_pa_t addr_pa)
{
	uma_window_t *window = uma_get_shared_window_ex(osh, channel);
	uma_window_set_internal(window, addr_pa, btrace_get_caller());
	return window;
}

/**
 * Common window allocation and initialization helper.
 *
 * @note This function allocates and initializes the window structure but does *not*
 *       add it to the ui->windows linked list. The caller must add it to the list
 *       after all initialization (including mapping creation) has succeeded.
 *
 * @param ui		Pointer to UMA info.
 * @param addr_pa	Physical address for the window.
 * @param size		Size of the window.
 * @param flags		Window flags.
 * @param word_size	Word size in bytes.
 * @param struct_type	Pointer to structure type as string, or NULL.
 * @param id		Pointer to window identifier.
 * @return		Pointer to new window or NULL on failure.
 */
static uma_window_t*
uma_window_alloc_and_init(uma_info_t *ui, uma_pa_t addr_pa, uint size,
	uma_window_flag_t flags, uint word_size, const char *struct_type, const char *id)
{
	uma_window_t *window;

	ASSERT(ui);
	ASSERT(size != 0);
	ASSERT(word_size != 0);
	ASSERT(id && *id);

	window = (uma_window_t*)MALLOCZ_NOPERSIST(ui->osh, sizeof(uma_window_t));
	if (window == NULL) {
		UMA_ERROR(ui->osh, "failed to allocate window, size=%u id=%s\n", size, id);
		ASSERT(FALSE);
		return NULL;
	}

#if defined(BCMDBG)
	/* Always enable btrace and text tracing for the window in internal builds */
	flags |= UMA_WINDOW_FLAG_BTRACE;
#endif /* BCMDBG */

	window->uma_info    = ui;
	window->flags       = flags;
	window->size        = size;
	window->word_size   = word_size;
	window->id          = id;
	window->struct_type = struct_type && strncmp(struct_type, "NULL", INT_MAX) ?
		/* */			struct_type : NULL;
	window->addr_pa     = addr_pa;

#if defined(BCM_UMA_STATS)
	window->s.addr_pa_min  = UMA_ADDR_PA_NONE;
	window->s.addr_pa_last = UMA_ADDR_PA_NONE;
#endif /* BCM_UMA_STATS */

	return window;
}

/**
 * Create a UMA window for accessing a specific memory range.
 *
 * This function allocates a new uma_window_t structure and configures it. It is the caller's
 * responsibility to free the allocated memory using @ref uma_window_destroy.
 *
 * Windows configured for automatic channel mapping are not fully backed by subchannels at
 * all times. The underlying physical address space is mapped on demand when using UMA accessors.
 * Direct register accessors (legacy R_REG/W_REG and UMA fast accessors) cannot trigger this
 * on-demand mapping, so the virtual address must be checked for safety before direct access.
 *
 * - Use @ref uma_window_get_va_for_direct to get the virtual address of the window when using
 * direct register accessors (legacy R_REG/W_REG or UMA fast accessors).
 * - Use @ref uma_window_get_va to get the virtual address of the window when using the
 * UMA read/write functions.
 *
 * When a bus-specific config (like PCIE_BAR_WINDOW_CONFIG) is specified as the subchannel
 * parameter, the subchannel management service will determine the window index to use from
 * static configuration.
 *
 * When UMA_SUBCHANNEL_ANY is specified as the subchannel parameter, the subchannel
 * management service will automatically select an appropriate window index to use.
 *
 * @warning Window accesses using named addressing will ASSERT in debug builds if struct_type
 *	 does not match the window's type. Type checking is disabled in release builds or when
 *	 the window is created with struct_type == NULL.
 *
 * @param osh		Pointer to OS handle.
 * @param addr		Physical address for window.
 * @param size		Window size in bytes.
 * @param word_size	Word size in bytes (1, 2, 4, or 8). Used by uma_validate_access_params to
 *			enforce that a scalar access size exactly matches word_size, and that a
 *			bulk access size is a multiple of it. word_size 1 disables both checks:
 *			any access size, at any address, passes. Use word_size 1 for windows
 *			that cover more than one register width	or for byte-addressable memory
 *			windows.
 * @param channel	Channel preference (maps to PCIe BAR index on PCIe; ignored on other buses).
 * @param subchannel	Subchannel preference, UMA_SUBCHANNEL_ANY or bus-specific config,
 *			see @ref uma_subchannel_t.
 * @param flags		Window flags, @ref uma_window_flag_t.
 * @param struct_type	Pointer to structure type for type checking, or NULL to disable.
 * @param id		Pointer to unique window id.
 * @return		Pointer to new UMA window, or NULL if an error occurs.
 */
uma_window_t*
uma_window_create_internal(osl_t *osh, uintptr addr, uint size, uint word_size,
	uma_channel_t channel, uma_subchannel_t subchannel, uma_window_flag_t flags,
	const char *struct_type, const char *id)
{
	uma_info_t *ui = uma_get_inst(osh);
	uma_channel_info_t *bi;
	uma_window_t *window;

	ASSERT(ui);
	ASSERT(size != 0);
	ASSERT(id && *id);

	ASSERT(word_size == 1 || word_size == 2 || word_size == 4 || word_size == 8);

	if (flags &
		(UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR | UMA_WINDOW_FLAG_PCIE_PREFER_DEDICATED_BAR)) {
		/* UMA_WINDOW_FLAG_PCIE_PREFER_DEDICATED_BAR must not be combined with
		 * UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR as the shared window does not support AXI
		 * protection attributes
		 */
		ASSERT(!((flags & UMA_WINDOW_FLAG_PCIE_PREFER_DEDICATED_BAR) &&
			(flags & UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR)));

		/* PCIE_PREFER_DEDICATED_BAR requires ANY (caller does not pre-select a window).
		 * PCIE_USE_SHARED_BAR allows ANY or an explicit subchannel; the explicit-subchannel
		 * path is used only internally by uma_set_shared_window() when registering the
		 * shared window itself. All other call sites must pass UMA_SUBCHANNEL_ANY.
		 */
		ASSERT(subchannel == UMA_SUBCHANNEL_ANY ||
			(flags & UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR));

		/* AXI protection attributes require a strictly dedicated window. They cannot be
		 * used with UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR nor with
		 * UMA_WINDOW_FLAG_PCIE_PREFER_DEDICATED_BAR.
		 */
		ASSERT(!(flags & (UMA_WINDOW_FLAG_PCIE_ATTR_APROT_PRIV |
			UMA_WINDOW_FLAG_PCIE_ATTR_APROT_SECURE |
			UMA_WINDOW_FLAG_PCIE_ATTR_APROT_ENABLE)));
	}

	/* Resolve UMA_WINDOW_FLAG_PCIE_PREFER_DEDICATED_BAR: use a dedicated window on chips
	 * with >16 channel windows, fall back to the shared window on chips with 16 or fewer
	 * windows.
	 */
	if (flags & UMA_WINDOW_FLAG_PCIE_PREFER_DEDICATED_BAR) {
		flags &= ~UMA_WINDOW_FLAG_PCIE_PREFER_DEDICATED_BAR;
		if (uma_have_limited_subchannels(osh, channel)) {
			flags |= UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR;
		}
	}

	window = uma_window_alloc_and_init(ui, (uma_pa_t)addr, size, flags,
		word_size, struct_type, id);
	if (window == NULL) {
		return NULL;
	}

	if (window->flags & UMA_WINDOW_FLAG_BTRACE) {
		btrace(osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_WINDOW_CREATE_START,
			btrace_get_id(window), (uint32)addr, (uint16)size | (window->flags << 16),
			btrace_get_caller());
	}

#if !defined(DONGLEBUILD)
	window->channel    = channel;
	window->subchannel = subchannel;
#endif /* !DONGLEBUILD */

	/* Handle memory-backed vs register-backed windows */
	if (flags & UMA_WINDOW_FLAG_MEMORY_BACKED) {
#if !defined(BCM_UMA_FEATURE_MEMORY_BACKED)
		/* Feature not enabled - cannot create memory-backed windows */
		UMA_ERROR(osh, "Memory-backed windows not supported "
			"(BCM_UMA_FEATURE_MEMORY_BACKED not defined)\n");

		MFREE(osh, window, sizeof(uma_window_t));
		return NULL;
#else /* BCM_UMA_FEATURE_MEMORY_BACKED */
		/* Memory-backed window: store memory pointer in addr_pa */
		window->addr_pa = (uma_pa_t)addr;
#if !defined(DONGLEBUILD)
		/* Create a MEM mapping for memory-backed windows */
		window->mapping = uma_mapping_create(window->uma_info,
			(flags & UMA_WINDOW_FLAG_MOVEABLE) ? TRUE : FALSE,
			window->channel, UMA_SUBCHANNEL_ANY, flags);
		if (window->mapping) {
			/* Initialize mapping only if addr is valid (lazy mapping support) */
			if ((uma_pa_t)addr != 0) {
				window->mapping->addr_pa = (uma_pa_t)addr;
				window->mapping->addr_va = (uma_va_t)(uintptr)addr;
				window->mapping->size    = size;
			}
			uma_mapping_start_use(window->uma_info, window->mapping, window->flags);
		}
#endif /* !DONGLEBUILD */
#endif /* !BCM_UMA_FEATURE_MEMORY_BACKED */
	} else {
		/* Register-backed window: store physical address in addr_pa */
		window->addr_pa = (uma_pa_t)addr;

#if !defined(DONGLEBUILD)
		if (BUSTYPE(window->uma_info->bustype) == PCI_BUS) {
			/* UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR implies
			 * UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR and MOVEABLE.
			 * Shared windows use a single 4KB subchannel that is repositioned
			 * before each access to cover the target address. The
			 * UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR flag serves as the indicator to
			 * check and reposition the mapping.
			 */
			if (window->flags & UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR) {
				window->flags |= UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR;
				window->flags |= UMA_WINDOW_FLAG_MOVEABLE;
				if (window->subchannel == UMA_SUBCHANNEL_ANY) {
					bi = UMA_CHANNEL_INFO(window->uma_info, window->channel);

					/* Shared window must be configured before use */
					ASSERT(bi->shared_window != NULL);
					window->subchannel = bi->shared_window->subchannel;
				}
			}

			/* UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR optimization for non-shared windows:
			 * If window size is 4K or less and not shared,
			 * UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR provides no benefit since the entire
			 * window fits in a single BAR page. Silently clear the flag and treat as
			 * a fixed window for efficiency. Keep UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR
			 * for shared windows as it triggers mapping checks.
			 */
			if ((window->flags & UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR) &&
			    !(window->flags & UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR) &&
			    size <= UMA_PAGE_SIZE) {
				window->flags &= ~UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR;
			}
		} else {
			/* Clear PCIe-specific flags for SOC builds */
			window->flags &= ~UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR;
			window->flags &= ~UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR;
			window->subchannel = UMA_SUBCHANNEL_ANY;
		}
#else /* !DONGLEBUILD */
		/* Clear PCIe-specific flags for FD builds */
		window->flags &= ~UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR;
		window->flags &= ~UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR;
#endif /* !DONGLEBUILD */

#if !defined(DONGLEBUILD)
		/* Attach mapping for register-backed windows only */
		UMA_DEBUG_WINDOW(osh, window,
			"attaching mapping to window, addr_pa=" FORMAT_PA " size=0x%08x\n",
			(uma_pa_t)addr, window->size);

		if (window->flags & UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR) {
			/* Handle windows that use the shared mapping */
			UMA_DEBUG_WINDOW(osh, window, "using shared mapping\n");
			window->mapping = uma_mapping_get_shared(window->uma_info,
				window->channel, window->subchannel, window->flags);
		} else if (window->flags & UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR) {
			/* Handle windows that use automatic channel mapping */
			UMA_DEBUG_WINDOW(osh, window, "creating new automatic mapping\n");
			window->mapping = uma_mapping_create(window->uma_info, TRUE,
				window->channel, window->subchannel, window->flags);
		} else {
			/* Check if we can share a mapping */
			if ((uma_pa_t)addr != 0 && !(window->flags & UMA_WINDOW_FLAG_MOVEABLE)) {
				window->mapping = uma_mapping_lookup(window->uma_info,
					window->channel, (uma_pa_t)addr, window->size);
				if (window->mapping != NULL) {
					UMA_DEBUG_WINDOW(osh, window,
						"sharing existing fixed mapping for "
						"addr_pa=" FORMAT_PA "\n",
						(uma_pa_t)addr);
					STATS_ONLY(window->s.sharing_count++);
				}
			}

			if (window->mapping == NULL) {
				/* Create a new mapping */
				window->mapping = uma_mapping_create(window->uma_info,
					(window->flags & UMA_WINDOW_FLAG_MOVEABLE) != 0,
					window->channel, window->subchannel, window->flags);

				/* Configure the mapping only if we have a valid physical
				 * address. A mapping obtained above via sharing is already
				 * configured, and re-configuring it here would fail the
				 * moveable check in uma_mapping_set().
				 */
				if ((uma_pa_t)addr != 0 &&
					!uma_window_set_mapping(window, (uma_pa_t)addr)) {
					/* Requested region does not fit, e.g. it exceeds the
					 * available BAR window capacity. Roll back the mapping
					 * just created above and fail cleanly.
					 */
					uma_mapping_destroy(window->uma_info, window->mapping,
						window->flags);
					MFREE(osh, window, sizeof(uma_window_t));
					return NULL;
				}
			}
		}

		ASSERT(window->mapping != NULL);
		uma_mapping_start_use(window->uma_info, window->mapping, window->flags);
#endif /* !DONGLEBUILD */
	}

	/* Insert into window list */
	bi = UMA_CHANNEL_INFO(ui, channel);
	window->next = bi->windows;
	bi->windows  = window;

	UMA_DEBUG_WINDOW(osh, window,
		"creating window, window=" FORMAT_PTR " addr_pa=" FORMAT_PA " size=0x%08x "
		"channel=%u subchannel=%u flags=0x%x struct_type=%s\n",
		window, (uma_pa_t)addr, size, channel, subchannel, window->flags,
		window->struct_type);

	if (window->flags & UMA_WINDOW_FLAG_BTRACE) {
		btrace(osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_WINDOW_CREATE_END,
			btrace_get_id(window), NIC_ONLY(btrace_get_id(window->mapping), 0),
			btrace_get_id(uma_window_get_va(window, 0)),
			NIC_ONLY(((window->mapping->channel & 0xFF) |
				((window->mapping->subchannel & 0xFF) << 8)), UMA_SUBCHANNEL_ANY));
	}

	return window;
}

/**
 * Destroy a UMA window.
 *
 * @param window	Pointer to UMA window structure.
 */
void
uma_window_destroy(uma_window_t *window)
{
	uma_channel_info_t *bi;
	uma_window_t *it;

	if (UMA_WINDOW_VALID(window)) {
		UMA_DEBUG_WINDOW(window->uma_info->osh, window,
			"destroying window, addr_pa=" FORMAT_PA "\n", window->addr_pa);

#if !defined(DONGLEBUILD)
		/* Release the mapping */
		if (window->mapping != NULL) {
			uma_mapping_end_use(window->uma_info, window->mapping, window->flags);
			window->mapping = NULL;
		}
#endif /* !DONGLEBUILD */

		/* Remove from window list */
		bi = UMA_CHANNEL_INFO(window->uma_info, window->channel);
		if (bi->windows == window) {
			bi->windows = window->next;
		} else {
			it = bi->windows;
			while (it) {
				if (it->next == window) {
					it->next = window->next;
					break;
				}
				it = it->next;
			}
		}

		MFREE(window->uma_info->osh, window, sizeof(uma_window_t));
	}
}

/**
 * Create a UMA sub-window using a physical address offset from parent window.
 *
 * This function creates a child UMA window that maps to a specific offset within a parent
 * window. The child window inherits the parent's traits but provides an independent access
 * window. In most cases, the child will share the mapping with the parent window.
 *
 * @note Fixed, Shared, and Automatic windows are safe to clone.
 *
 * @warning This function will ASSERT in debug builds if offset is outside the parent
 * window's address range. In release builds, providing an out-of-bounds offset will
 * lead to undefined behavior. Use @ref uma_window_check_addr_wa or @ref uma_window_check_range_wa
 * to validate offsets before calling.
 *
 * @param window	Pointer to parent UMA window structure.
 * @param offset	Byte offset from parent window base address.
 * @param size		Sub-window size in bytes.
 * @param struct_type	Pointer to structure type for type checking, or NULL to disable.
 * @param id		Pointer to identifier string for the new window.
 * @return		Pointer to new UMA window or NULL on failure.
 */
uma_window_t*
uma_window_clone_internal(uma_window_t *window, uint offset, uint size, const char *struct_type,
	const char *id)
{
	uma_window_t *clone;
	uma_channel_info_t *bi;

	ASSERT(UMA_WINDOW_VALID(window));
	ASSERT(size != 0);
	ASSERT(id && *id);
	ASSERT(uma_window_check_range_wa(window, offset, size));

#if !defined(DONGLEBUILD)
	/* Dynamic windows are moveable: uma_window_set updates addr_pa on the original but
	 * not on any clone, leaving the clone with a stale mapping after any window movement.
	 */
	ASSERT(!(window->flags & UMA_WINDOW_FLAG_MOVEABLE) ||
		(window->flags & UMA_WINDOW_FLAG_PCIE_AUTOMATIC_BAR));
#endif /* !DONGLEBUILD */

	/* Directly instantiate the clone using parent's properties and mapping,
	 * rather than relying on uma_window_create_internal's sharing scan.
	 */
	clone = uma_window_alloc_and_init(window->uma_info,
		uma_offset_pa(window->addr_pa, offset), size, window->flags, window->word_size,
		struct_type, id);
	if (clone == NULL) {
		return NULL;
	}

	if (clone->flags & UMA_WINDOW_FLAG_BTRACE) {
		btrace(clone->uma_info->osh,
			BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_WINDOW_CREATE_START,
			btrace_get_id(clone), (uint32)clone->addr_pa,
			(uint16)size | (clone->flags << 16),
			btrace_get_caller());
	}

#if !defined(DONGLEBUILD)
	clone->channel    = window->channel;
	clone->subchannel = window->subchannel;

	/* Inherit the exact same mapping as the parent */
	ASSERT(window->mapping != NULL);
	clone->mapping = window->mapping;
	uma_mapping_start_use(clone->uma_info, clone->mapping, clone->flags);
#endif /* !DONGLEBUILD */

	/* Insert into window list */
	bi = UMA_CHANNEL_INFO(window->uma_info, clone->channel);
	clone->next = bi->windows;
	bi->windows = clone;

	UMA_DEBUG_WINDOW(window->uma_info->osh, clone,
		"cloned window from " FORMAT_PTR " (addr_pa=" FORMAT_PA ") "
		"to " FORMAT_PTR " (addr_pa=" FORMAT_PA " size=0x%08x)\n",
		window, window->addr_pa, clone, clone->addr_pa, size);

	if (clone->flags & UMA_WINDOW_FLAG_BTRACE) {
		btrace(clone->uma_info->osh,
			BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_WINDOW_CREATE_END,
			btrace_get_id(clone), NIC_ONLY(btrace_get_id(clone->mapping), 0),
			btrace_get_id(uma_window_get_va(clone, 0)),
			NIC_ONLY(((clone->mapping->channel & 0xFF) |
				((clone->mapping->subchannel & 0xFF) << 8)), UMA_SUBCHANNEL_ANY));
	}

	return clone;
}

/**
 * Check if a UMA window references the specified structure type.
 *
 * @note Type checking is disabled in release builds or when the window was created with
 * struct_type == NULL.
 *
 * @param window	Pointer to UMA window structure.
 * @param struct_type	Pointer to structure type to validate against window (as string).
 * @return		TRUE if types match or window has no type, FALSE otherwise.
 */
bool
uma_window_check_type_internal(uma_window_t *window, const char *struct_type)
{
#if defined(BCMDBG)
	ASSERT(UMA_WINDOW_VALID(window));

	if (window->struct_type && struct_type) {
		return strncmp(window->struct_type, struct_type, INT_MAX) == 0;
	}
#endif /* !defined(BCMDBG) */

	return TRUE;
}

/**
 * Assert that a UMA window references the specified structure type.
 *
 * This function will report an error and ASSERT in debug builds if struct_type does not match
 * the window's struct type (unless the window was created with struct_type == NULL).
 *
 * @note Type checking is disabled in release builds or when the window was created with
 * struct_type == NULL.
 *
 * @param window	Pointer to UMA window structure.
 * @param struct_type	Pointer to type that was requested in accessor (as string).
 * @param id		Pointer to caller identifier string.
 * @return		TRUE if types match or window has no type, FALSE if mismatch.
 */
bool
uma_window_assert_type_internal(uma_window_t *window, const char *struct_type, const char *id)
{
#if defined(BCMDBG)
	if (!uma_window_check_type_internal(window, struct_type)) {
		UMA_ERROR_WINDOW(window->uma_info->osh, window,
			"type check failed! expected=%s requested=%s caller=%s\n",
			window->struct_type ? window->struct_type : "none",
			struct_type ? struct_type : "none",
			id ? id : "unknown");
		ASSERT(FALSE);
		return FALSE;
	}
#endif /* !defined(BCMDBG) */

	return TRUE;
}

/**
 * Set a UMA window to the specified physical address.
 *
 * Windows configured for automatic channel mapping are not fully backed by subchannels at
 * all times. The underlying physical address space is mapped on demand when using UMA accessors.
 * Direct register accessors (legacy R_REG/W_REG and UMA fast accessors) cannot trigger this
 * on-demand mapping, so the virtual address must be checked for safety before direct access.
 *
 * - Use @ref uma_window_get_va_for_direct to get the virtual address of the window when using
 * direct register accessors (legacy R_REG/W_REG or UMA fast accessors).
 * - Use @ref uma_window_get_va to get the virtual address of the window when using the
 * UMA read/write functions.
 *
 * @param window	Pointer to UMA window structure.
 * @param addr_pa	Starting physical address.
 * @param caller_id	Caller identifier, or 0 if unspecified.
 */
void
uma_window_set_internal(uma_window_t *window, uma_pa_t addr_pa, btrace_id_t caller_id)
{
	osl_t *osh;

	ASSERT(UMA_WINDOW_VALID(window));

	osh = window->uma_info->osh;

	if (addr_pa != 0 && addr_pa != window->addr_pa) {
		/* Block changes to fixed windows */
		if (window->addr_pa != 0 && !(window->flags & UMA_WINDOW_FLAG_MOVEABLE)) {
			UMA_ERROR_WINDOW(osh, window,
				"fixed window is already set! addr_pa=" FORMAT_PA "\n",
				window->addr_pa);
			ASSERT(FALSE);
			return;
		}

		if (window->flags & UMA_WINDOW_FLAG_BTRACE) {
			btrace(osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_WINDOW_SET_START,
				btrace_get_id(window), window->addr_pa,
				btrace_get_caller_ex(caller_id));
		}

#if !defined(DONGLEBUILD)
		/* Check if we need to reconfigure the hardware mapping */
		ASSERT(window->mapping != NULL);
		if (!uma_mapping_can_access(window->mapping, addr_pa, window->size)) {
			uma_window_set_mapping(window, addr_pa);
		} else {
			STATS_ONLY(window->s.hit_count++);
		}
#endif /* !DONGLEBUILD */

		window->addr_pa = addr_pa;

		STATS_ONLY(window->s.move_count++);

		if (window->flags & UMA_WINDOW_FLAG_BTRACE) {
			btrace(osh, BTRACE_EVT_CAT_UMA, BTRACE_EVT_TYPE_UMA_WINDOW_SET_END,
				btrace_get_id(window), btrace_get_id(uma_window_get_va(window, 0)),
				NIC_ONLY(((window->mapping->channel & 0xFF) |
					((window->mapping->subchannel & 0xFF) << 8)), 0));
		}

		UMA_DEBUG_WINDOW(osh, window,
			"set window, addr_pa=" FORMAT_PA " addr_va=" FORMAT_VA "\n",
			window->addr_pa, uma_window_get_va(window, 0));
	}
}

// #endregion

// #region Command handlers

/**
 * Handle 'uma trace' sub-command.
 *
 * Enables or disables trace flags for windows.
 *
 * @param ui		Pointer to UMA info.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
uma_cmd_trace(uma_info_t *ui, uint argc, char **argv, struct bcmstrbuf *buf)
{
	osl_t *osh = ui->osh;
	const char *window_id = NULL;
	uma_window_t *window = NULL; /* Apply to all windows */
	uint32 flags = UMA_WINDOW_FLAG_TRACE_DEBUG | UMA_WINDOW_FLAG_TRACE_RW;
	bool enable;

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf, "usage: %s %s [window:<id>] {enable|disable}\n", argv[0], argv[1]);
		return;
	}

	argc -= 2;
	argv += 2;

	/* Parse optional window argument */
	(void)bcm_cmd_has_option_str(argc, argv, "window", &window_id);
	if (window_id) {
		window = uma_window_find_by_id(osh, window_id);
		if (!window) {
			bcm_bprintf(buf, "window '%s' not found\n", window_id);
			return;
		}
	}

	/* Parse enable/disable using bcm_cmd helpers */
	enable = !bcm_cmd_has_option(argc, argv, "disable", NULL);

	/* Apply to specific window or all windows */
	if (window) {
		uma_window_set_flag(window, flags, enable ? flags : 0);
		bcm_bprintf(buf, "trace flags %s for window '%s'\n",
			enable ? "enabled" : "disabled", window->id);
	} else {
		uma_window_set_flag_all(osh, flags, enable ? flags : 0);
		bcm_bprintf(buf, "trace flags %s for all windows\n",
			enable ? "enabled" : "disabled");
	}
}

/**
 * Handle 'uma btrace' sub-command.
 *
 * Enables or disables the btrace flag for windows.
 *
 * @param ui		Pointer to UMA info.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
uma_cmd_btrace(uma_info_t *ui, uint argc, char **argv, struct bcmstrbuf *buf)
{
	osl_t *osh = ui->osh;
	const char *window_id = NULL;
	uma_window_t *window = NULL; /* Apply to all windows */
	uint32 flags = UMA_WINDOW_FLAG_BTRACE;
	bool enable;

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, TRUE)) {
		bcm_bprintf(buf, "usage: %s %s [window:<id>] {enable|disable}\n", argv[0], argv[1]);
		return;
	}

	argc -= 2;
	argv += 2;

	/* Parse optional window argument */
	(void)bcm_cmd_has_option_str(argc, argv, "window", &window_id);
	if (window_id) {
		window = uma_window_find_by_id(osh, window_id);
		if (!window) {
			bcm_bprintf(buf, "window '%s' not found\n", window_id);
			return;
		}
	}

	/* Parse enable/disable using bcm_cmd helpers */
	enable = !bcm_cmd_has_option(argc, argv, "disable", NULL);

	/* Apply to specific window or all windows */
	if (window) {
		uma_window_set_flag(window, flags, enable ? flags : 0);
		bcm_bprintf(buf, "btrace flag %s for window '%s'\n",
			enable ? "enabled" : "disabled", window->id);
	} else {
		uma_window_set_flag_all(osh, flags, enable ? flags : 0);
		bcm_bprintf(buf, "btrace flag %s for all windows\n",
			enable ? "enabled" : "disabled");
	}
}

/**
 * Handle 'uma status' sub-command.
 *
 * @param ui		Pointer to UMA info.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 */
static void
uma_cmd_status(uma_info_t *ui, uint argc, char **argv, struct bcmstrbuf *buf)
{
	uma_window_t *window, *current_window;
	uma_mapping_t *mapping UNUSED_VAR;
	uint max_type_len = 8, page = 0;
	uma_channel_t channel;
	bool reset;

	const uint page_count = 2;
	static const char *page_descriptions[] = {
		"unknown", "windows", "statistics"
	};

	if (bcm_cmd_is_cry_for_help(argc-1, argv+1, TRUE, FALSE)) {
		bcm_bprintf(buf, "usage: %s %s [page:<n>] [reset]\n", argv[0], argv[1]);
		return;
	}

	argc -= 2;
	argv += 2;

	/* Parse optional page argument */
	(void)  bcm_cmd_has_option(argc, argv, "page", &page);
	reset = bcm_cmd_has_option(argc, argv, "reset", NULL);

	page = MAX(1, page);
	if (page > page_count) {
		bcm_bprintf(buf, "invalid page %u\n", page);
		return;
	}

	if (page == 1) {
		for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
			current_window = ui->channel_info[channel].windows;
			while (current_window) {
				uint len = current_window->struct_type ?
					strlen(current_window->struct_type) : 0;
				max_type_len = MAX(max_type_len, len);
				current_window = current_window->next;
			}
		}

		bcm_bprintf(buf,
			HEADER_PTR_L " " HEADER_PTR " " HEADER_PTR
			" %10s %4s %8s " HEADER_PTR " %4s %7s %-*s %s\n",
			"WINDOW", "ADDR_VA", "ADDR_PA", "SIZE", "WORD", "FLAGS", "MAPPING",
			"CHAN", "SUBCHAN",
			(int)max_type_len, "TYPE", "ID");
	} else {
		bcm_bprintf(buf,
			HEADER_PTR_L " %10s %10s %10s %10s %10s %10s %10s %10s %10s %10s %s\n",
			"WINDOW", "READ_CNT", "WRITE_CNT", "MOVE_CNT", "HIT_CNT",
			"MISS_CNT", "SHARE_CNT", "PA_MIN", "PA_MAX", "PA_SPAN", "PA_LAST", "ID");
	}

	for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
		window = ui->channel_info[channel].windows;
		while (window) {
			if (page == 1) {
				bcm_bprintf(buf,
					FORMAT_PTR " " FORMAT_PTR " " FORMAT_PA " 0x%08x %4u "
					"0x%06x " FORMAT_PTR " %4u %7u %-*s %s\n",
					window,
					uma_window_get_va(window, 0),
					uma_window_get_pa(window, 0),
					uma_window_get_size(window),
					uma_window_get_word_size(window),
					(uint32)window->flags,
					NIC_ONLY(window->mapping, (void*)UMA_ADDR_PA_NONE),
					NIC_ONLY(window->channel, 0),
					NIC_ONLY(window->subchannel, 0),
					(uint)max_type_len,
					window->struct_type ? window->struct_type : "no type",
					window->id);
			} else {
#if defined(BCM_UMA_STATS)
				bcm_bprintf(buf,
					FORMAT_PTR " %10u %10u %10u %10u %10u %10u 0x%08x 0x%08x "
					"0x%08x 0x%08x %s\n",
					window,
					window->s.read_count,
					window->s.write_count,
					window->s.move_count,
					window->s.hit_count,
					window->s.miss_count,
					window->s.sharing_count,
					(uint32)window->s.addr_pa_min,
					(uint32)window->s.addr_pa_max,
					(uint32)((window->s.addr_pa_min != UMA_ADDR_PA_NONE) ?
					window->s.addr_pa_max - window->s.addr_pa_min + 1 : 0),
					(uint32)window->s.addr_pa_last,
					window->id);
#else /* BCM_UMA_STATS */
				bcm_bprintf(buf,
					FORMAT_PTR " %10u %10u %10u %10u %10u %10u 0x%08x 0x%08x "
					"0x%08x 0x%08x %s\n",
					window,
					0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
					window->id);
#endif /* BCM_UMA_STATS */
			}
			window = window->next;
		}
	}

#if !defined(DONGLEBUILD)
	if (page == 1) {
		int i;
		/* Print mapping list */
		bcm_bprintf(buf, "\n"
			HEADER_PTR_L " " HEADER_PTR " " HEADER_PTR " %10s %4s %3s %7s %7s %s\n",
			"MAPPING", "ADDR_VA", "ADDR_PA", "SIZE", "FLAG", "CHAN", "SUBCHAN",
			"REF_CNT", "USERS");

		for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
			for (i = UMA_MAPPING_FIXED; i <= UMA_MAPPING_DYNAMIC; i++) {
				mapping = ui->channel_info[channel].mapping[i];
				while (mapping) {
					bcm_bprintf(buf,
						FORMAT_PTR " " FORMAT_VA " " FORMAT_PA
						" 0x%08x   %c%c %3u %7u %7d ",
						mapping,
						mapping->addr_va,
						mapping->addr_pa,
						uma_mapping_get_size(mapping),
						mapping->moveable ? 'M' : 'F',
						mapping->external ? 'E' : '.',
						mapping->channel,
						mapping->subchannel,
						mapping->refcount);

					window = ui->channel_info[channel].windows;
					while (window) {
						if (window->mapping == mapping) {
							bcm_bprintf(buf, "%s ", window->id);
						}
						window = window->next;
					}
					bcm_bprintf(buf, "\n");

					mapping = mapping->next;
				}
			}
		}
	}
#endif /* !DONGLEBUILD */

	bcm_cmd_paging_footer(page, page_count,
		page <= page_count ? page_descriptions[page] : "unknown", buf);

	if (reset) {
		uma_reset_stats(ui);
	}
}

#if defined(BCM_BTRACE)

/**
 * Get trace metadata for UMA module.
 *
 * Outputs window ID to name mappings for btrace event correlation. The output format matches
 * the convention used by other modules: each line contains an 8-digit hex ID, type string,
 * and identifier string.
 *
 * @param ui	Pointer to UMA info.
 * @param buf	Pointer to response buffer for command output.
 */
static void
uma_tracedata_cmd(uma_info_t *ui, struct bcmstrbuf *buf)
{
	uma_window_t *window;
	uma_channel_t channel;

	ASSERT(ui != NULL);

	btrace_tracedata_header(ui->osh, "uma", buf);

	for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
		window = ui->channel_info[channel].windows;
		while (window) {
			bcm_bprintf(buf, "%08x uma_window %s\n",
				btrace_get_id(window), window->id);
			window = window->next;
		}
	}
}

#endif /* BCM_BTRACE */

/**
 * Handle 'uma' command.
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK.
 */
int
uma_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	uma_info_t *ui = (uma_info_t*)context;

	if (!bcm_cmd_is_cry_for_help(argc, argv, FALSE, TRUE)) {
		if (bcm_cmd_is_arg(argc, argv, 1, "status")) {
			uma_cmd_status(ui, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "trace")) {
			uma_cmd_trace(ui, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "btrace")) {
			uma_cmd_btrace(ui, argc, argv, buf);
		} else if (bcm_cmd_is_arg(argc, argv, 1, "reset")) {
			uma_reset_stats(ui);
#if defined(BCM_BTRACE)
		} else if (bcm_cmd_is_arg(argc, argv, 1, "tracedata")) {
			uma_tracedata_cmd(ui, buf);
#endif /* BCM_BTRACE */
		} else {
			bcm_bprintf(buf, "unknown subcommand\n");
		}
	} else {
		bcm_bprintf(buf, "usage: %s {status|trace|btrace|reset|tracedata}\n", argv[0]);
	}

	return BCME_OK;
}

// #endregion

/**
 * Allocate and register a shared window for a channel.
 *
 * - Common implementation for uma_init() (FD) and uma_set_shared_window() (NIC).
 * - UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR is passed unconditionally; on FD it is stripped inside
 *   uma_window_create_internal() before any PCIe-specific logic runs, so the resulting window
 *   is a plain moveable window with PA=VA identity mapping.
 * - word_size is 1 (byte): the shared window backs the generic uma_shared_read16/32/64 and
 *   uma_get_shared_window_ex() APIs, which callers use at whatever width their target register
 *   requires.
 *
 * @param osh		Pointer to OS handle.
 * @param channel	Channel to configure.
 * @param subchannel	Subchannel to use (ignored on FD).
 * @return		TRUE on success, FALSE if window allocation failed.
 */
static bool
uma_window_create_shared_internal(osl_t *osh, uma_channel_t channel, uma_subchannel_t subchannel)
{
	uma_channel_info_t *bi = UMA_CHANNEL_INFO(uma_get_inst(osh), channel);

	ASSERT(bi->shared_window == NULL);
	bi->shared_window = uma_window_create_internal(osh, 0x0, UMA_PAGE_SIZE, sizeof(uint8),
		channel, subchannel,
		UMA_WINDOW_FLAG_MOVEABLE |
		UMA_WINDOW_FLAG_PCIE_USE_SHARED_BAR,
		NULL, "uma_shared");
	ASSERT(bi->shared_window != NULL);
	return bi->shared_window != NULL;
}

/**
 * Initialize the UMA module.
 *
 * @param osh		Pointer to OS handle.
 * @param bustype	Bus type.
 * @return		BCME_OK on success, or error code.
 */
int
BCMATTACHFN(uma_init)(osl_t *osh, bustype_t bustype)
{
	uma_info_t *ui;

	ASSERT(osh != NULL);

	/* Only one instance allowed */
	if (uma_get_inst(osh) != NULL) {
		return BCME_OK;
	}

	UMA_DEBUG(osh, "init, bustype=%d\n", bustype);

	ui = (uma_info_t*)MALLOCZ(osh, sizeof(uma_info_t));
	if (ui == NULL) {
		UMA_ERROR(osh, "failed to allocate uma_info_t\n");
		ASSERT(FALSE);
		return BCME_NOMEM;
	}

	ui->osh     = osh;
	ui->sih     = NULL;	/* Set later via uma_set_bus_handle() */
	ui->bustype = bustype;

	/* Set instance first since it is needed for the window creation */
	uma_set_inst(osh, ui);

#if defined(DONGLEBUILD)
	/* On FD, all memory is directly addressable via PA=VA identity mapping, no BAR window
	 * machinery is needed. Create the shared window here so that cross-bus client code
	 * (e.g. code that calls uma_shared_read32 or uma_get_shared_window regardless of bus
	 * type) works transparently on FD without callers needing to know the bus type.
	 * uma_set_shared_window() is a NOP on FD and cannot be used here.
	 */
	if (!uma_window_create_shared_internal(osh, UMA_CHANNEL(0), UMA_SUBCHANNEL_ANY)) {
		UMA_ERROR(osh, "failed to create shared window\n");
		ASSERT(FALSE);
		MFREE(osh, ui, sizeof(uma_info_t));
		uma_set_inst(osh, NULL);
		return BCME_NOMEM;
	}
#endif /* DONGLEBUILD */

	/* Register status command handler */
	bcm_cmd_add_handler(osh, "uma", uma_cmd, ui);

	return BCME_OK;
}

/**
 * Create the shared window for a specific channel.
 *
 * This function serves as the registration point for a bus-specific subchannel
 * to act as the shared window for a channel. The UMA framework is bus-agnostic,
 * but uses channels and subchannels to map to bus-specific concepts.
 *
 * On PCIe:
 * - A channel maps to a PCIe BAR (e.g., UMA_CHANNEL(0) maps to PCIe BAR0).
 * - A subchannel maps to a PCIe BAR window.
 *
 * On other buses (like AXI or UBUS), channels and subchannels are typically ignored,
 * as memory can be accessed directly without windowing.
 *
 * On FD (DONGLEBUILD), this function is a NOP and always returns TRUE. The shared
 * window is created automatically during uma_init() because FD uses PA=VA identity
 * mapping and needs no BAR window machinery. Cross-bus client code can call
 * uma_set_shared_window() without needing to guard against the bus type.
 *
 * @param osh		Pointer to OS handle.
 * @param channel	Channel to configure (e.g., maps to PCIe BAR index).
 * @param subchannel	Subchannel to use for shared access (e.g., maps to PCIe BAR window index).
 * @return		TRUE on success, FALSE if window allocation failed.
 */
bool
uma_set_shared_window(osl_t *osh, uma_channel_t channel, uma_subchannel_t subchannel)
{
#if defined(DONGLEBUILD)
	/* Shared window is created automatically during uma_init() on FD. */
	return TRUE;
#else /* DONGLEBUILD */
	uma_info_t *ui UNUSED_VAR = uma_get_inst(osh);

	ASSERT(ui != NULL);
	ASSERT(UMA_CHANNEL_VALID(ui, channel));

	return uma_window_create_shared_internal(osh, channel, subchannel);
#endif /* DONGLEBUILD */
}

/**
 * Deinitialize the UMA module.
 *
 * @param osh		Pointer to OS handle.
 */
void
BCMATTACHFN(uma_deinit)(osl_t *osh)
{
	uma_info_t *ui = uma_get_inst(osh);
	if (ui) {
		uma_channel_t channel;
		UMA_DEBUG(osh, "deinit\n");

		/* Destroy all windows */
		for (channel = 0; channel < UMA_CHANNEL_COUNT; channel++) {
			while (ui->channel_info[channel].windows != NULL) {
				uma_window_t *next = ui->channel_info[channel].windows->next;
				uma_window_destroy(ui->channel_info[channel].windows);
				ui->channel_info[channel].windows = next;
			}

#if !defined(DONGLEBUILD)
			/* Make sure all mappings are destroyed */
			ASSERT(ui->channel_info[channel].mapping[UMA_MAPPING_FIXED] == NULL);
			ASSERT(ui->channel_info[channel].mapping[UMA_MAPPING_DYNAMIC] == NULL);
#endif /* !DONGLEBUILD */
		}

		MFREE(osh, ui, sizeof(uma_info_t));
		uma_set_inst(osh, NULL);
	}
}

#if defined(BCM_UMA_FEATURE_INTERCEPT)

/**
 * Configure read/write intercept function.
 *
 * @param window	Pointer to UMA window structure.
 * @param fn		Pointer to intercept function, @ref intercept_fn_t, or NULL to disable.
 * @param cbdata	Pointer to intercept function data.
 */
void
BCMATTACHFN(uma_window_set_intercept)(uma_window_t *window, intercept_fn_t fn, void *cbdata)
{
	ASSERT(UMA_WINDOW_VALID(window));

	window->intercept_fn	 = fn;
	window->intercept_cbdata = cbdata;
}

#endif /* BCM_UMA_FEATURE_INTERCEPT */

// #endregion
