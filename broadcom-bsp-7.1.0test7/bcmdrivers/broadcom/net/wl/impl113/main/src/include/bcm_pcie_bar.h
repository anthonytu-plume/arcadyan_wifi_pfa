/** \file bcm_pcie_bar.h
 *
 * PCIe BAR management.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/PCIe+BAR+management+services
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
 * $Id: bcm_pcie_bar.h 878482 2026-09-03 10:51:37Z $
 */

#ifndef _bcm_pcie_bar_h_
#define _bcm_pcie_bar_h_

#include <typedefs.h>
#include <siutils.h>
#include <pcie_core.h>
#include <bcm_btrace.h>

/**
 * BAR window identifiers as applicable to BAR0 in NIC and DHD builds:
 *
 * NEW IDENTIFIER    LEGACY IDENTIFIER        NOTES
 * ----------------  -----------------------  ---------------------------------------------------
 * PCIE_BAR_WINDOW0  PCI_BAR0_WIN
 * PCIE_BAR_WINDOW1  PCIE2_BAR0_WIN2
 * PCIE_BAR_WINDOW2                           Hardcoded mapping to 1st 4K Region in PCIE enum space
 * PCIE_BAR_WINDOW3                           Hardcoded mapping to CC core enum space
 * PCIE_BAR_WINDOW4  PCIE2_BAR0_CORE2_WIN
 * PCIE_BAR_WINDOW5  PCIE2_BAR0_CORE2_WIN2
 * PCIE_BAR_WINDOW6                           Hardcoded mapping to 2nd 4K Region in PCIE enum space
 * PCIE_BAR_WINDOW7                           Hardcoded mapping to OOBR core enum space
 * PCIE_BAR_WINDOW8                           Hardcoded mapping to 3rd 4K Region in PCIE enum space
 * PCIE_BAR_WINDOW9  PCIE_ENUM_BAR0_WIN_EXT0  Extended 28K BAR0 windows for PCIe core rev >= 132
 *      ...
 * PCIE_BAR_WINDOW15 PCIE_ENUM_BAR0_WIN_EXT6
 * PCIE_BAR_WINDOW16                          Extended 192K BAR0 windows for PCIe core rev >= 138
 *      ...
 * PCIE_BAR_WINDOW63
 *
 *
 * BAR window layouts for common chips:
 *
 * CHIP                                                       BAR0 SIZE   WINDOWS  WINDOW SIZE
 * ---------------------------------------------------------  ---------  --------  -----------
 * Default                                                        32 KB         8         4 KB
 * BCM6726, BCM6711                                               64 KB        16         4 KB
 * BCM6718, BCM6719                                              256 KB        64         4 KB
 * Embedded 2x2 AX (e.g. 63178, 47622, 6756, 6750, 6755)          16 MB         1        16 MB
 * Embedded 11BE / 11BN (e.g. 6765, 6766, 6764)                   12 MB         1        12 MB
 * DHD full-dongle                                                32 KB         8         4 KB
 *
 * CHIP                                                       BAR1 SIZE   WINDOWS  WINDOW SIZE
 * ---------------------------------------------------------  ---------  --------  -----------
 * Default                                                         8 MB         1         8 MB
 * BCM6726, BCM6711                                                8 MB         1         8 MB
 * BCM6718, BCM6719                                               16 MB         1        16 MB
 * Embedded 2x2 AX (e.g. 63178, 47622, 6756, 6750, 6755)          16 MB         1        16 MB
 * Embedded 11BE / 11BN (e.g. 6765, 6766, 6764)                   12 MB         1        12 MB
 * DHD full-dongle                                                32 KB         1        32 KB
 *
 * CHIP                                                       BAR2 SIZE   WINDOWS  WINDOW SIZE
 * ---------------------------------------------------------  ---------  --------  -----------
 * Default                                                        16 MB         1        16 MB
 * BCM6726, BCM6711                                               16 MB         1        16 MB
 * BCM6718, BCM6719                                               16 MB         1        16 MB
 * Embedded 2x2 AX (e.g. 63178, 47622, 6756, 6750, 6755)          16 MB         1        16 MB
 * Embedded 11BE / 11BN (e.g. 6765, 6766, 6764)                   256 B         1        256 B
 * DHD full-dongle                                                16 MB         1        16 MB
 */

#define PCIE_BAR_INVALID_ADDR		0xffffffff
#define PCIE_BAR_WINDOW_4K		0x1000
#define PCIE_BAR_PAGE_SIZE		PCIE_BAR_WINDOW_4K

/* BARs */
#define PCIE_BAR_COUNT			3
#define PCIE_BAR(index)			((pcie_bar_t)(index))
typedef uint8 pcie_bar_t;

typedef enum {
	PCIE_BAR_ATTR_NONE		= 0x0,			/* No attributes */
	PCIE_BAR_ATTR_APROT_PRIV	= PCIE_APROT_PRIV,	/* Privileged access */
	PCIE_BAR_ATTR_APROT_SECURE	= PCIE_APROT_SECURE,	/* Secure access */
	PCIE_BAR_ATTR_APROT_ENABLE	= PCIE_APROT_ENABLE	/* Enable protection attributes */
} pcie_bar_attr_t;

#define PCIE_BAR_ATTR_MASK		(PCIE_APROT_PRIV | PCIE_APROT_SECURE | PCIE_APROT_ENABLE)

/* BAR windows */
#define PCIE_BAR_WINDOW_COUNT		64

#define PCIE_BAR_WINDOW_CONFIG		0xfe	/* Use static config, see
						 * @ref pcie_bar_window_get_static_config
						 */
#define PCIE_BAR_WINDOW_ANY		0xff	/* Automatic selection */
#define PCIE_BAR_WINDOW(index)		((pcie_bar_window_t)(index))
typedef uint8 pcie_bar_window_t;

typedef struct bar_window_saved {
	pcie_bar_t		bar;
	pcie_bar_window_t	window;
	uint32			addr_pa;	/* Saved address, or 0 if no address saved */
	pcie_bar_attr_t		attrs;		/* Saved attributes */
} pcie_bar_window_saved_t;

/**
 * BAR layout information, see @ref pcie_bar_get_layout.
 *
 * An unregistered BAR is represented by all fields set to 0.
 */
typedef struct pcie_bar_layout {
	uint			bar_size;	/* BAR size in bytes */
	uint			window_size;	/* Size of each BAR window in bytes */
	uint			window_count;	/* Number of BAR windows */
} pcie_bar_layout_t;

typedef struct pcie_bar_info pcie_bar_info_t;

/**
 * Static PCIe BAR window configuration callback function prototype.
 *
 * Implement a callback function to return the window to use when PCIE_BAR_WINDOW_CONFIG is used
 * during PCIe BAR window mapping, and register it with @ref pcie_bar_set_config_provider.
 *
 * @note PCIe BAR windows assigned through this mechanism should be excluded from automatic
 *	 selection through PCIE_BAR_WINDOW_ANY, see @ref pcie_bar_set_selectable.
 *
 * @param osh		Pointer to OS handle.
 * @param sih		Pointer to SI handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param id		Pointer to window id for which to retrieve configuration data.
 * @param window_count	Requested BAR window count.
 * @param window	Pointer to BAR window index, see @ref pcie_bar_window_t.
 */
typedef void (*pcie_bar_config_fn_t)(osl_t *osh, si_t *sih, pcie_bar_t bar,
	const char *id, uint window_count, pcie_bar_window_t *window);

/* Initialization */
pcie_bar_info_t* pcie_bar_get_inst(osl_t *osh);
int    pcie_bar_init(osl_t *osh);
void   pcie_bar_deinit(osl_t *osh);
int    pcie_bar_register(osl_t *osh, pcie_bar_t bar, void *addr_va, uint64 addr_pa,
		uint bar_size, uint window_count, uint window_size);
void   pcie_bar_set_selectable(osl_t *osh, pcie_bar_t bar,
		pcie_bar_window_t start, pcie_bar_window_t end, bool selectable);
void   pcie_bar_init_fixed_window(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		uint32 addr_pa, const char *id);
void   pcie_bar_set_config_provider(osl_t *osh, pcie_bar_t bar, pcie_bar_config_fn_t fn);
void   pcie_bar_set_bus_handle(osl_t *osh, si_t *sih);
si_t*  pcie_bar_get_bus_handle(osl_t *osh);

/* Accessors */
bool   pcie_bar_is_available(osl_t *osh, pcie_bar_t bar);
void*  pcie_bar_get_vaddr(osl_t *osh, pcie_bar_t bar);
uint64 pcie_bar_get_paddr(osl_t *osh, pcie_bar_t bar);
pcie_bar_layout_t pcie_bar_get_layout(osl_t *osh, pcie_bar_t bar);
uint   pcie_bar_get_size(osl_t *osh, pcie_bar_t bar);
uint   pcie_bar_get_window_count(osl_t *osh, pcie_bar_t bar);
uint   pcie_bar_get_window_size(osl_t *osh, pcie_bar_t bar);
bool   pcie_bar_can_access(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window, void *addr_va,
		uint size);

/* Methods */
void*  pcie_bar_window_map_fixed(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		uint size, uint32 addr_pa, pcie_bar_attr_t attrs,
		pcie_bar_window_t *assigned, const char *id);
void*  pcie_bar_window_map_dynamic(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		uint size, uint32 addr_pa, pcie_bar_attr_t attrs,
		pcie_bar_window_t *assigned, const char *id);
void*  pcie_bar_window_map(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		uint size, uint32 addr_pa, bool dynamic, pcie_bar_attr_t attrs,
		pcie_bar_window_t *assigned, const char *id);
void   pcie_bar_window_unmap(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window);
int    pcie_bar_window_get_range(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		uint32 *base_pa, uint32 *size);
void*  pcie_bar_window_switch(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window, uint32 addr_pa,
		pcie_bar_attr_t attrs, pcie_bar_window_saved_t *saved);
uint32 pcie_bar_window_save(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		pcie_bar_window_saved_t *saved);
void   pcie_bar_window_restore(osl_t *osh, pcie_bar_window_saved_t *saved);
uint32 pcie_bar_window_get_offset(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window);
uint32 pcie_bar_window_get_size(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window);
pcie_bar_attr_t pcie_bar_window_get_attr(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window);
void*  pcie_bar_window_translate_to_va(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		uint32 offset);
uint32 pcie_bar_window_get(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window);
void*  pcie_bar_window_set(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
		uint32 addr_pa, pcie_bar_attr_t attrs);

/**
 * Get the start of the current core physical address space.
 *
 * @param sih		Pointer to SI handle.
 * @param spidx		Core slave port index.
 * @param baidx		Core base address index.
 * @param offset	Optional offset to add, in bytes.
 * @return		Current core physical address space.
 */
#define pcie_bar_get_current_core_pa(sih, spidx, baidx, offset)					\
	({ uint32 _addr = si_addrspace((sih), (spidx), (baidx)); _addr ? _addr + (offset) : 0; })

/**
 * Get the start of the specified core physical address space.
 *
 * @param sih		Pointer to SI handle.
 * @param coreid	Core ID.
 * @param coreunit	Core instance number.
 * @param spidx		Core slave port index.
 * @param baidx		Core base address index.
 * @param offset	Optional offset to add, in bytes.
 * @return		Specified core physical address space.
 */
#define pcie_bar_get_core_pa(sih, coreid, coreunit, spidx, baidx, offset)			\
	(si_addrspace_ex((sih), (coreid), (coreunit), (spidx), (baidx), (offset)))

#endif /* _bcm_pcie_bar_h_ */
