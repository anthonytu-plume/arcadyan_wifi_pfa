/** \file bcm_uma_internal.h
 *
 * Unified Memory Access (UMA) private definitions.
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
 * $Id: bcm_uma_internal.h$
 */

#ifndef _bcm_uma_internal_h_
#define _bcm_uma_internal_h_

#include <bcm_uma.h>

/**
 * Tracing macros
 */
#define UMA_PREFIX		"[UMA%u] "
#define UMA_PREFIX_WINDOW	"[%s] "
#define UMA_WINDOW_ID(window)	((window) ? (window)->id : "unknown")

#define UMA_ERROR_WINDOW(osh, window, fmt, ...)							\
		do {										\
			printf("\e[0;31m" UMA_PREFIX UMA_PREFIX_WINDOW "ERROR: " fmt "\e[0m",	\
				OSL_UNIT(osh), UMA_WINDOW_ID(window), ##__VA_ARGS__);		\
		 } while (0)
#define UMA_ERROR(osh, fmt, ...)								\
		do {										\
			printf("\e[0;31m" UMA_PREFIX "ERROR: " fmt "\e[0m",			\
				OSL_UNIT(osh), ##__VA_ARGS__);					\
		 } while (0);

#if defined(BCM_UMA_FEATURE_TRACING_DEBUG)
#define UMA_DEBUG_WINDOW(osh, window, fmt, ...)							\
		if (!(window) || ((window)->flags & UMA_WINDOW_FLAG_TRACE_DEBUG)) {		\
			printf(UMA_PREFIX UMA_PREFIX_WINDOW fmt,				\
				OSL_UNIT(osh), UMA_WINDOW_ID(window), ##__VA_ARGS__);		\
		 }
#define UMA_DEBUG(osh, fmt, ...)								\
		do {										\
			printf(UMA_PREFIX fmt, OSL_UNIT(osh), ##__VA_ARGS__);			\
		 } while (0);
#else /* BCM_UMA_FEATURE_TRACING_DEBUG */
#define UMA_DEBUG_WINDOW(osh, window, fmt, ...)
#define UMA_DEBUG(osh, fmt, ...)
#endif /* BCM_UMA_FEATURE_TRACING_DEBUG */

#if defined(BCM_UMA_FEATURE_TRACING_RW)
#define UMA_RW(osh, window, fmt, ...)								\
		if (!(window) || ((window)->flags & UMA_WINDOW_FLAG_TRACE_RW)) {		\
			printf(UMA_PREFIX UMA_PREFIX_WINDOW fmt,				\
				OSL_UNIT(osh), UMA_WINDOW_ID(window), ##__VA_ARGS__);		\
		 }
#else /* BCM_UMA_FEATURE_TRACING_RW */
#define UMA_RW(osh, window, fmt, ...)
#endif /* BCM_UMA_FEATURE_TRACING_RW */

/**
 * None values
 */
#define UMA_ADDR_PA_NONE		((uma_pa_t)-1)
#define UMA_ADDR_VA_NONE		((uma_va_t)-1)
#define UMA_OFFSET_NONE			((uintptr)-1)

/**
 * Format strings.
 *
 * Common macros (FORMAT_PTR, HEADER_PTR, HEADER_PTR_L) are defined in bcmdefs.h.
 * UMA-specific macros (FORMAT_VA, FORMAT_PA, HEADER_VA, HEADER_PA) are defined here.
 */
#if defined(DONGLEBUILD)
#define FORMAT_VA			"0x%p"
#define FORMAT_PA			"0x%08x"
#define HEADER_VA			"%10s"
#define HEADER_PA			"%10s"
#elif defined(__LP64__) || defined(_LP64)
#define FORMAT_VA			"0x%16px"
#define FORMAT_PA			"0x%016llx"
#define HEADER_VA			"%18s"
#define HEADER_PA			"%18s"
#else /* !(__LP64__ || _LP64) */
#define FORMAT_VA			"0x%p"
#define FORMAT_PA			"0x%08x"
#define HEADER_VA			"%10s"
#define HEADER_PA			"%10s"
#endif /* DONGLEBUILD / __LP64__ / _LP64 */

#if !defined(DONGLEBUILD)
#define NIC_ONLY(value, default)	(value)
#define FD_ONLY(value, default)		(default)
#else /* !DONGLEBUILD */
#define NIC_ONLY(value, default)	(default)
#define FD_ONLY(value, default)		(value)
#endif /* !DONGLEBUILD */

/**
 * UMA mapping page size.
 *
 * - Matches PCIE_BAR_WINDOW_4K, the granularity of a PCIe BAR window.
 * - Matches PAGE_SIZE, the granularity of a Linux ioremap() mapping used by UBUS.
 */
#define UMA_PAGE_SIZE			UMA_WINDOW_4K

/**
 * Alignment and range macros
 */
#define UMA_ISALIGNED(addr, size)	(((uintptr)(addr) & ((size) - 1)) == 0)
#define UMA_ISMULTIPLE(value, size)	(((value) & ((size) - 1)) == 0)
#define UMA_ALIGN_TO(addr, size)	((uintptr)(addr) - ((uintptr)(addr) % (size)))
#define UMA_ALIGN_UP(addr, size)	UMA_ALIGN_TO((addr) + (size) - 1, (size))
#define UMA_RANGE_WITHIN(range_start, range_size, container_start, container_size)		\
	({											\
		typeof(range_start) _end = (range_start) + (range_size);			\
		(_end >= (range_start)) &&	/* Overflow check */				\
		((range_start) >= (container_start)) &&						\
		(_end <= (container_start) + (container_size));					\
	})
#define UMA_CHANNEL_VALID(ui, channel)	(uma_channel_is_available((ui), (channel)))

#if defined(DONGLEBUILD)
#define UMA_WINDOW_VALID(window)								\
	((window) != NULL && (window)->uma_info != NULL &&					\
	UMA_CHANNEL_VALID((window)->uma_info, 0))
#define UMA_CHANNEL_INFO(ui, channel)	(&(ui)->channel_info[0])
#else /* DONGLEBUILD */
#define UMA_WINDOW_VALID(window)								\
	((window) != NULL && (window)->uma_info != NULL &&					\
	UMA_CHANNEL_VALID((window)->uma_info, (window)->channel))
#define UMA_CHANNEL_INFO(ui, channel)	(&(ui)->channel_info[(channel)])
#endif /* DONGLEBUILD */

/**
 * Mapping array indices for uma_info.mapping[2]
 */
#define UMA_MAPPING_FIXED		0	/* Fixed mappings list index */
#define UMA_MAPPING_DYNAMIC		1	/* Dynamic mappings list index */

/**
 * Address validation limits
 */
#if defined(DONGLEBUILD)
#if !defined(RAMSIZE)
#error "RAMSIZE must be defined for FD builds (check build configuration)"
#endif /* !RAMSIZE */
#define UMA_ADDR_VA_MAX			((uma_va_t)(RAMSIZE))
#define UMA_ADDR_VA_MIN			((uma_va_t)0x1000)
#else /* !DONGLEBUILD */
#define UMA_ADDR_VA_MAX			((uma_va_t)0xfffffffffffff000UL)
#define UMA_ADDR_VA_MIN			((uma_va_t)PAGE_OFFSET)
#endif /* !DONGLEBUILD */

/**
 * Address set structure
 */
typedef struct uma_addr_set {
	uma_va_t	addr_va;		/* Virtual address */
	uma_pa_t	addr_pa;		/* Physical address */
	uint32		addr_wa;		/* Window address (offset) */
} uma_addr_set_t;

/**
 * UMA per-channel state structure
 */
typedef struct uma_channel_info {
	uma_window_t	*windows;		/* All windows */
	uma_window_t	*shared_window;		/* Shared window (NIC only) */
#if !defined(DONGLEBUILD)
	uma_mapping_t	*mapping[2];		/* All mappings, fixed and moveable */
	uma_mapping_t	*shared_mapping;	/* Shared mapping (NIC only, PCIe-specific) */
#endif
} uma_channel_info_t;

/**
 * UMA info structure
 */
struct uma_info {
	si_t			*sih;
	osl_t			*osh;
	bustype_t		bustype;				/* Bus type */
	uma_channel_info_t	channel_info[UMA_CHANNEL_COUNT];	/* Per-channel state */
};

/**
 * Private function declarations
 */
bool uma_channel_is_available(uma_info_t *ui, uma_channel_t channel);
uma_access_result_t uma_prepare_and_validate_access(uma_window_t *window, uma_pa_t addr_pa,
	uint size, uma_operation_t op, uma_access_mode_t mode, btrace_id_t caller_id);
uma_access_result_t uma_prepare_access(uma_window_t *window, uma_pa_t addr_pa, uint size,
	btrace_id_t caller_id);
void uma_window_update_stats(uma_window_t *window, uma_pa_t addr_pa, uint size,
	uma_operation_t op);
bool uma_run_intercept(uma_window_t *window, uma_pa_t addr_pa, void *value, uint size,
	uma_stage_t stage);
bool uma_window_calculate_addresses(uma_window_t *window, uma_addr_type_t addr_type,
	uma_addr_set_t *addr);

/**
 * Mapping API
 */
#if !defined(DONGLEBUILD)
uint	 uma_mapping_get_size(uma_mapping_t *mapping);
uma_pa_t uma_mapping_get_pa(uma_mapping_t *mapping);
uma_va_t uma_mapping_get_va(uma_mapping_t *mapping);
bool	 uma_mapping_can_access(uma_mapping_t *mapping, uma_pa_t addr_pa, uint size);
#endif /* !DONGLEBUILD */

void uma_reset_stats(uma_info_t *ui);

#endif /* _bcm_uma_internal_h_ */
