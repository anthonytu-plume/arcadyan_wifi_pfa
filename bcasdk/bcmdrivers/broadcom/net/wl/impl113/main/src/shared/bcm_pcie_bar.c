/** \file bcm_pcie_bar.c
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
 * $Id: bcm_pcie_bar.c 879640 2026-09-26 07:42:39Z $
 */

#include <typedefs.h>
#include <bcm_pcie_bar.h>
#include <bcmutils.h>
#include <siutils.h>
#include <siutils_priv.h>
#include <osl.h>
#include <pcie_core.h>
#include <linux/pci.h>
#include <bcm_context.h>

#if !defined(BCMDONGLEHOST)
#include <bcm_cmd.h>
#endif /* BCMDONGLEHOST */

// #region Tracing

#define PCIE_BAR_PREFIX	"[PCIE_BAR%u]"
#define PCIE_BAR_ERROR(osh, fmt, ...)								\
		do {										\
			printf(PCIE_BAR_PREFIX " \e[0;31mERROR: " fmt "\e[0m",			\
				OSL_UNIT(osh), ##__VA_ARGS__);					\
		 } while (0)

#if defined(BCM_PCIE_BAR_FEATURE_TRACING)
#define PCIE_BAR_DEBUG(osh, fmt, ...)								\
		do {										\
			printf(PCIE_BAR_PREFIX " " fmt, OSL_UNIT(osh), ##__VA_ARGS__);		\
		 } while (0)

#else /* BCM_PCIE_BAR_FEATURE_TRACING */
#define PCIE_BAR_DEBUG(osh, fmt, ...)
#endif /* BCM_PCIE_BAR_FEATURE_TRACING */

// #endregion

// #region Private definitions

typedef enum {
	MAPPING_TYPE_NONE = 0,		/* Not mapped */
	MAPPING_TYPE_DYNAMIC,
	MAPPING_TYPE_FIXED
} mapping_type_t;

/* Sentinel returned by pcie_bar_window_get_config_address for hardcoded silicon windows */
#define PCIE_BAR_ADDR_HARDCODED		((uint32)(~0u))

/* Validation macro */
#define BAR_VALID(bi, bar)									\
	((bar) < PCIE_BAR_COUNT && (bi)->bars[bar] != NULL)
#define WINDOW_VALID(bi, bar, window)								\
	(BAR_VALID((bi), (bar)) && (window) < (bi)->bars[bar]->window_count)
#define WINDOW_ANY(bi, bar, window)								\
	(BAR_VALID((bi), (bar)) && ((window) == PCIE_BAR_WINDOW_ANY))
#define WINDOW_SPECIAL(bi, bar, window)								\
	(BAR_VALID((bi), (bar)) &&								\
	((window) == PCIE_BAR_WINDOW_ANY || (window) == PCIE_BAR_WINDOW_CONFIG))
#define WINDOW_VALID_OR_ANY(bi, bar, window)							\
	(WINDOW_VALID((bi), (bar), (window)) || WINDOW_ANY((bi), (bar), (window)))
#define WINDOW_VALID_OR_SPECIAL(bi, bar, window)						\
	(WINDOW_VALID((bi), (bar), (window)) || WINDOW_SPECIAL((bi), (bar), (window)))
#define WINDOW_RANGE_VALID(bi, bar, window, count)						\
	(WINDOW_VALID((bi), (bar), (window)) && WINDOW_VALID((bi), (bar), (window) + (count) - 1))
#define WINDOW_NONCHAINED(bi, bar, window)							\
	(pcie_bar_get_mapping((bi), (bar), (window))->state.chained == FALSE)
#define ADDR_IS_ALIGNED(addr, size)								\
	(((uint32)(addr) % (size)) == 0)
#define WINDOW_ALIGN_SIZE(bi, bar)								\
	MIN((bi)->bars[bar]->window_size, PCIE_BAR_WINDOW_4K)
#define WINDOW_ALIGN_DOWN(addr, bi, bar)							\
	((addr) - ((addr) % WINDOW_ALIGN_SIZE(bi, bar)))

typedef struct mapping {
	bool			selectable;	/* Selectable using @ref PCIE_BAR_WINDOW_ANY */
	struct {
		uint32			addr_pa;	/* BAR window mapped physical address */
		mapping_type_t		type;		/* None, fixed, dynamic */
		bool			chained;	/* Chained to previous window */
		int8			refcount;	/* Reference counter */
		int8			wincount;	/* Number of chained windows */
		pcie_bar_attr_t		attrs;		/* BAR window properties */
		const char		*id;		/* NULL when not owned */
	} state;
} mapping_t;

typedef struct bar {
	void			*addr_va;	/* BAR virtual (mapped) address, can be NULL */
	uint64			addr_pa;	/* BAR physical address */
	uint			bar_size;	/* BAR size in bytes */
	uint			window_count;	/* Number of windows */
	uint			window_size;	/* Window size in bytes */
	pcie_bar_config_fn_t	config_fn;	/* Window configuration provider, or NULL */
	mapping_t		mappings[];	/* Window mappings, MUST BE LAST */
} bar_t;

struct pcie_bar_info {
	si_t			*sih;
	osl_t			*osh;
	bar_t			*bars[PCIE_BAR_COUNT];
};

static uint32 pcie_bar_window_get_config_address(pcie_bar_t bar, pcie_bar_window_t window,
	uint32 corerev);
static uint32 pcie_bar_window_read_config(pcie_bar_info_t *bi, pcie_bar_t bar,
	pcie_bar_window_t window);
static uint32 pcie_bar_window_get_size_internal(pcie_bar_info_t *bi, pcie_bar_t bar,
	pcie_bar_window_t window);

// #endregion

// #region Command handlers

#if !defined(BCMDONGLEHOST)

/**
 * Handle 'pcie_bar status' sub-command.
 *
 * @note Command handler support is only available in NIC/FD builds
 * @note Assumes task context (must not be called from ISR).
 *
 * @param bi		Pointer to bar_info instance.
 * @param buf		Pointer to response buffer for command output.
 */
static void
pcie_bar_cmd_status(pcie_bar_info_t *bi, struct bcmstrbuf *buf)
{
	const char types[] = ".DF";
	int bar_index, window_index;
	bar_t *bar;

	ASSERT(bi->sih);

	bcm_bprintf(buf, "bus coretype=0x%x corerev=%u\n",
		bi->sih->buscoretype, bi->sih->buscorerev);

	bcm_bprintf(buf, "%3s %18s %18s %10s %7s %6s %4s %4s %3s %3s %6s %10s %10s %10s %s\n",
		"BAR", "ADDR_VA", "ADDR_PA", "BAR_SIZE", "WIN_CNT", "WINDOW", "TYPE", "ATTR", "REF",
		"WIN", "CONFIG", "WIN_SIZE", "ADDR_PA_SW", "ADDR_PA_HW", "ID");

	for (bar_index = 0; bar_index < PCIE_BAR_COUNT; bar_index++) {
		bar = bi->bars[bar_index];
		if (bar) {
			for (window_index = 0; window_index < bar->window_count; window_index++) {
				mapping_t *mapping = &bar->mappings[window_index];
				pcie_bar_attr_t attrs = mapping->state.attrs;
				uint32 config_addr;

				config_addr = pcie_bar_window_get_config_address(bar_index,
					window_index, bi->sih->buscorerev);
				if (config_addr == PCIE_BAR_ADDR_HARDCODED) {
					config_addr = 0;
				}

				if (window_index == 0) {
					bcm_bprintf(buf,
						"%-3u 0x%016llx 0x%016llx 0x%08x %7u ",
						bar_index,
						(uint64)(uintptr)bar->addr_va, bar->addr_pa,
						bar->bar_size, bar->window_count);
				} else {
					bcm_bfill(buf, ' ', 61);
				}

				bcm_bprintf(buf,
					"%6u  %c%c%c  %c%c%c %3d %3d 0x%04x "
					"0x%08x 0x%08x 0x%08x %s\n",
					window_index,
					mapping->selectable ? 'S' : '.',
					types[mapping->state.type],
					mapping->state.chained ? 'C' : '.',
					(attrs & PCIE_BAR_ATTR_APROT_PRIV) ? 'P' : '.',
					(attrs & PCIE_BAR_ATTR_APROT_SECURE) ? 'S' : '.',
					(attrs & PCIE_BAR_ATTR_APROT_ENABLE) ? 'E' : '.',
					mapping->state.refcount,
					mapping->state.wincount,
					config_addr,
					pcie_bar_window_get_size_internal(bi, bar_index,
						window_index),
					mapping->state.addr_pa,
					pcie_bar_window_read_config(bi, bar_index, window_index),
					mapping->state.id ? mapping->state.id : "");
			}
		}
	}
}

/**
 * Handle 'pcie_bar' command.
 *
 * @note Command handler support is only available in NIC/FD builds
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK to indicate success.
 */
static int
pcie_bar_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	pcie_bar_info_t *bi = (pcie_bar_info_t*)context;

	pcie_bar_cmd_status(bi, buf);

	return BCME_OK;
}

#endif /* !BCMDONGLEHOST */

// #endregion

// #region Internal functions

/**
 * Retrieve configured PCIe BAR window index from the static PCIe BAR window configuration.
 *
 * When PCIE_BAR_WINDOW_CONFIG is used during window mapping, the window index will
 * be retrieved by calling the configuration provider function that has been registered
 * with @ref pcie_bar_set_config_provider.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param id		Pointer to window id for which to retrieve configuration data.
 * @param window_count	Requested BAR window count.
 * @return		BAR window index, see @ref pcie_bar_window_t.
 */
static pcie_bar_window_t
pcie_bar_window_get_static_config(pcie_bar_info_t *bi, pcie_bar_t bar, const char *id,
	uint window_count)
{
	/* Start with default configuration and let callback function override */
	pcie_bar_window_t window = PCIE_BAR_WINDOW_ANY;

	ASSERT(bi);
	ASSERT(BAR_VALID(bi, bar));

	if (bi->bars[bar]->config_fn) {
		(*bi->bars[bar]->config_fn)(bi->osh, bi->sih, bar, id, window_count, &window);
		ASSERT(WINDOW_VALID_OR_ANY(bi, bar, window));
	}

	return window;
}

/**
 * Get a BAR window mapping.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @return		Pointer to BAR window mapping.
 */
static mapping_t*
pcie_bar_get_mapping(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window)
{
	ASSERT(WINDOW_VALID(bi, bar, window));

	return &bi->bars[bar]->mappings[window];
}

/**
 * Check if a window mapping can be shared for the requested physical address and attributes.
 *
 * Dynamic mappings cannot be shared. Fixed mappings can be shared if the mapping's physical
 * region fully contains the requested region and the attributes match.
 *
 * @param mapping	Pointer to BAR window mapping.
 * @param window_size	BAR window size in bytes.
 * @param addr_pa	Requested physical address.
 * @param size		Requested size in bytes.
 * @param attrs		Requested attributes.
 * @return		TRUE if the mapping is FIXED and can be shared.
 */
static bool
pcie_bar_window_can_be_shared(const mapping_t *mapping, uint window_size, uint32 addr_pa,
	uint size, pcie_bar_attr_t attrs)
{
	ASSERT(mapping != NULL);

	return  (mapping->state.type == MAPPING_TYPE_FIXED) &&
		(mapping->state.addr_pa != 0) &&
		(mapping->state.attrs == attrs) &&
		(addr_pa >= mapping->state.addr_pa) &&
		((addr_pa + size) >= addr_pa) &&
		((addr_pa + size) <=
		 (mapping->state.addr_pa + ((uint32)mapping->state.wincount * window_size)));
}

/**
 * Calculate register address for BAR0 window configuration.
 *
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param corerev	PCIe core revision to check availability, 0 if we don't know it yet.
 * @return		Register offset for window configuration, PCIE_BAR_ADDR_HARDCODED
 *			if window is hardwired in silicon, or 0x0 if invalid or unsupported.
 */
static uint32
pcie_bar_window_get_config_address(pcie_bar_t bar, pcie_bar_window_t window, uint32 corerev)
{
	if (bar == PCIE_BAR(0)) {
		switch (window) {
		/* Legacy windows */
		case PCIE_BAR_WINDOW(0):	return PCIECFGREG_PCIEBAR0_WINDOW;
		case PCIE_BAR_WINDOW(1):	return PCIECFGREG_PCIEBAR0_WIN2_WINDOW;
		case PCIE_BAR_WINDOW(2):	return PCIE_BAR_ADDR_HARDCODED;	/* Hardcoded */
		case PCIE_BAR_WINDOW(3):	return PCIE_BAR_ADDR_HARDCODED;	/* Hardcoded */
		case PCIE_BAR_WINDOW(4):	return PCIECFGREG_PCIEBAR0_CORE2_WINDOW;
		case PCIE_BAR_WINDOW(5):	return PCIECFGREG_PCIEBAR0_CORE2_WIN2_WINDOW;
		case PCIE_BAR_WINDOW(6):	return PCIE_BAR_ADDR_HARDCODED;	/* Hardcoded */
		case PCIE_BAR_WINDOW(7):	return PCIE_BAR_ADDR_HARDCODED;	/* Hardcoded */
		case PCIE_BAR_WINDOW(8):	return PCIE_BAR_ADDR_HARDCODED;	/* Hardcoded */

		default:
			/* Extended windows */
			if (window >= PCIE_BAR_WINDOW(9) && window <= PCIE_BAR_WINDOW(15)) {
				/* Windows 9-15: extended range (rev >= 132) */
				return PCIE_ENUM_BAR0_WIN_EXT0 + (window - PCIE_BAR_WINDOW(9)) * 4;
			}
			if (window >= PCIE_BAR_WINDOW(16) && window < PCIE_BAR_WINDOW_COUNT) {
				/* Windows 16-63: extended range (rev >= 138) */
				return (corerev >= 138) ?
					PCIE_ENUM_BAR0_WIN_EXT7 +
					(window - PCIE_BAR_WINDOW(16)) * 4 : 0x0;
			}
			break;
		}
	} else if (bar == PCIE_BAR(1)) {
		if (window == PCIE_BAR_WINDOW(0)) return PCIECFGREG_PCIEBAR1_WINDOW;
	} else if (bar == PCIE_BAR(2)) {
		if (window == PCIE_BAR_WINDOW(0)) return PCIECFGREG_PCIEBAR2_WINDOW;
	}

	/* Invalid window */
	return 0x0;
}

/**
 * Read a BAR window mapped physical memory address.
 *
 * @note Access to extended windows is only available after this module has received a bus
 *	 handle, see @ref pcie_bar_set_bus_handle.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @return		BAR window physical address, or PCIE_BAR_INVALID_ADDR when not available.
 */
static uint32
pcie_bar_window_read_config(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window)
{
	osl_t *osh;
	si_t  *sih;
	uint32 addr, value = PCIE_BAR_INVALID_ADDR;

	ASSERT(bi);

	osh = bi->osh;
	sih = bi->sih;

	/* Access to config space is not allowed in interrupt context. We relax this restriction
	 * in panic context to allow window repositioning during crash dumps.
	 */
	ASSERT_NOT_ISR_OR_PANIC(osh);

	/* Get configuration register address for this window */
	addr = pcie_bar_window_get_config_address(bar, window, sih ? sih->buscorerev : 0);
	if (addr == 0x0) {
		return PCIE_BAR_INVALID_ADDR;
	}

	if (addr == PCIE_BAR_ADDR_HARDCODED) {
		/* Hardcoded silicon window: physical address cannot be read from a config register.
		 * Retrieve the registered physical address from the pre-populated FIXED mapping.
		 */
		mapping_t *mapping = pcie_bar_get_mapping(bi, bar, window);
		if (mapping->state.type == MAPPING_TYPE_FIXED) {
			value = mapping->state.addr_pa;
		} else {
			value = PCIE_BAR_INVALID_ADDR;
		}
	} else {
		if (bar == PCIE_BAR(0)) {
			/* BAR0 is subdivided in 4K windows */
			if (window <= PCIE_BAR_WINDOW(5)) {
				/* Legacy windows use config space */
				value = OSL_PCI_READ_CONFIG(osh, addr, sizeof(uint32));
			} else {
				/* Extended windows use enumeration space */
				ASSERT(sih != NULL);
				value = uma_read32_wa(si_pcie_window(sih), addr);
			}
		} else {
			/* Other BARs are not subdivided */
			value = OSL_PCI_READ_CONFIG(osh, addr, sizeof(uint32));
		}
	}

	if (value != PCIE_BAR_INVALID_ADDR) {
		value &= ~PCIE_BAR_ATTR_MASK;
	}

	return value;
}

/**
 * Get a BAR window size. Internal version without assertions.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @return		BAR window size in bytes.
 */
static uint32
pcie_bar_window_get_size_internal(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window)
{
	/* For unmapped windows we assume a window count of one */
	return bi->bars[bar]->window_size *
		MAX(pcie_bar_get_mapping(bi, bar, window)->state.wincount, 1);
}

/**
 * Write a BAR window mapped physical memory address.
 *
 * @note Access to extended windows is only available after this module has received a bus
 *	 handle, see @ref pcie_bar_set_bus_handle.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param address	BAR window physical address to configure.
 * @param attrs		BAR window attributes to configure, see @ref pcie_bar_attr_t.
 */
static void
pcie_bar_window_write_config(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window,
	uint32 address, pcie_bar_attr_t attrs)
{
	osl_t *osh;
	si_t  *sih;
	uint32 addr;

	ASSERT(bi);
	ASSERT(ADDR_IS_ALIGNED(address, WINDOW_ALIGN_SIZE(bi, bar)));

	osh = bi->osh;
	sih = bi->sih;

	/* Access to config space is not allowed in interrupt context. We relax this restriction
	 * in panic context to allow window repositioning during crash dumps.
	 */
	ASSERT_NOT_ISR_OR_PANIC(osh);

	/* Get configuration register address for this window */
	addr = pcie_bar_window_get_config_address(bar, window, sih ? sih->buscorerev : 0);
	ASSERT(addr != 0x0);
	ASSERT(addr != PCIE_BAR_ADDR_HARDCODED);

	/* Make sure provided address does not have attribute bits set. Attributes are
	 * a property of the mapping.
	 */
	ASSERT((address & PCIE_BAR_ATTR_MASK) == 0);

	/* Set attributes */
	address = (address & ~PCIE_BAR_ATTR_MASK) | attrs;

	if (bar == PCIE_BAR(0)) {
		/* BAR0 is subdivided in 4K windows */
		if (window <= PCIE_BAR_WINDOW(5)) {
			/* Legacy windows use config space */
			OSL_PCI_WRITE_CONFIG(osh, addr, sizeof(uint32), address);
		} else {
			/* Extended windows use enumeration space */
			ASSERT(sih != NULL);
			uma_write32_flush_wa(si_pcie_window(sih), addr, address);
		}
	} else {
		/* Other BARs are not subdivided */
		OSL_PCI_WRITE_CONFIG(osh, addr, sizeof(uint32), address);
	}
}

/**
 * Set a single BAR window to a physical memory address.
 *
 * @note The returned virtual address will point beyond the BAR window start if the specified
 *	 physical address does not point to a BAR window boundary. For example, if the physical
 *	 address points 0x200 beyond the BAR window start, this function will return VA + 0x200.
 *	 In that case one can use @ref pcie_bar_window_translate_to_va with offset=0 to get
 *	 the virtual address of the BAR window start.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param addr_pa	BAR window physical address.
 * @param attrs		BAR window attributes.
 * @return		Virtual address of the specified physical address, or NULL for non-root
 *			(chained) windows, or if the BAR virtual address is unknown.
 */
static void*
pcie_bar_window_set_single(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window,
	uint32 addr_pa, pcie_bar_attr_t attrs)
{
	mapping_t *mapping;
	uint32 addr_pa_prev;
#if defined(BCM_BTRACE)
	time_ns_t start = OSL_SYSUPTIME_NS();
#endif /* BCM_BTRACE */

	ASSERT(bi);
	ASSERT(WINDOW_VALID(bi, bar, window));
	ASSERT(ADDR_IS_ALIGNED(addr_pa, WINDOW_ALIGN_SIZE(bi, bar)));

	mapping = pcie_bar_get_mapping(bi, bar, window);
	addr_pa_prev = mapping->state.addr_pa;

	PCIE_BAR_DEBUG(bi->osh,
		"set_single, bar=%u window=%u addr_pa=0x%08x (prev=0x%08x) attrs=0x%x\n",
		bar, window, addr_pa, addr_pa_prev, attrs);

	if (addr_pa != addr_pa_prev || attrs != mapping->state.attrs) {
		/* Fixed windows may only be set once */
		if (mapping->state.type == MAPPING_TYPE_FIXED && addr_pa_prev != 0) {
			PCIE_BAR_ERROR(bi->osh, "can't modify fixed window! "
				"bar=%u window=%u addr_pa=0x%08x (prev=0x%08x) attrs=0x%x id=%s\n",
				bar, window, addr_pa, addr_pa_prev, attrs, mapping->state.id);
			ASSERT(0);
			return NULL;
		}

		if (pcie_bar_window_get_config_address(bar, window,
			bi->sih ? bi->sih->buscorerev : 0) != PCIE_BAR_ADDR_HARDCODED)
		{
			pcie_bar_window_write_config(bi, bar, window, addr_pa, attrs);
		}
		mapping->state.addr_pa = addr_pa;
		mapping->state.attrs   = attrs;
	}

	btrace(bi->osh, BTRACE_EVT_CAT_PCIE, BTRACE_EVT_TYPE_PCIE_BAR_SET,
		(bar | (window << 8)), addr_pa, addr_pa_prev, addr_pa,
		btrace_get_caller(), OSL_SYSUPTIME_NS() - start);

	/* Chained windows cannot be translated to VA directly */
	if (!mapping->state.chained) {
		return pcie_bar_window_translate_to_va(bi->osh, bar, window, 0);
	}
	return NULL;
}

/**
 * Check if all windows in the specified range are unused.
 *
 * A window is considered unused if no fixed or dynamic mapping exists.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param window_count	Number of BAR windows to check.
 * @return		TRUE if all windows in the specified range are unused.
 */
static bool
pcie_bar_window_range_is_unused(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window,
	uint window_count)
{
	mapping_t *mapping;

	ASSERT(bi);
	ASSERT(window_count != 0);
	ASSERT(WINDOW_RANGE_VALID(bi, bar, window, window_count));

	mapping = pcie_bar_get_mapping(bi, bar, window);
	while (window_count--) {
		if (mapping->state.type != MAPPING_TYPE_NONE) {
			return FALSE;
		}
		mapping++;
	}

	return TRUE;
}

/**
 * Calculate the number of BAR windows required to cover a physical address region.
 *
 * For multi-window BARs (where window_size == PCIE_BAR_WINDOW_4K), pcie_bar
 * internally aligns start PA down to 4K boundary and end PA up to 4K boundary.
 *
 * @param bar_entry	Pointer to BAR entry.
 * @param addr_pa	Requested physical address, or 0 if unassigned.
 * @param size		Requested size in bytes.
 * @return		Number of BAR windows required, or 0 if the request exceeds available
 *			window capacity.
 */
static uint
pcie_bar_calc_window_count(bar_t *bar_entry, uint32 addr_pa, uint size)
{
	ASSERT(bar_entry != NULL);
	ASSERT(bar_entry->window_size != 0);
	ASSERT(size != 0);
	ASSERT((addr_pa + size) >= addr_pa);

	if (bar_entry->window_size == PCIE_BAR_WINDOW_4K) {
		uint32 start_page = addr_pa / PCIE_BAR_WINDOW_4K;
		uint32 end_page   = (addr_pa + size - 1) / PCIE_BAR_WINDOW_4K;

		return end_page - start_page + 1;
	}

	/* Single-window BAR (window_size != 4K): request must fit inside the single window */
	if (size > (bar_entry->window_size - (addr_pa % bar_entry->window_size))) {
		return 0;
	}

	return 1;
}

/**
 * Find a window range that can be used for a fixed mapping.
 *
 * Fixed mappings can only use unused windows, but mappings to the same physical address can
 * share the same window range.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param size		Requested size in bytes.
 * @param addr_pa	Requested BAR window physical address.
 * @param attrs		BAR window attributes.
 * @return		BAR window index, or PCIE_BAR_WINDOW_ANY if no range is found.
 */
static pcie_bar_window_t
pcie_bar_window_find_fixed_candidate(pcie_bar_info_t *bi, pcie_bar_t bar, uint size,
	uint32 addr_pa, pcie_bar_attr_t attrs)
{
	pcie_bar_window_t candidate = PCIE_BAR_WINDOW_ANY;
	pcie_bar_window_t index;
	uint match_count = 0;
	uint window_count;

	ASSERT(bi);
	ASSERT(BAR_VALID(bi, bar));
	ASSERT(size != 0);

	window_count = pcie_bar_calc_window_count(bi->bars[bar], addr_pa, size);

	for (index = 0; index < bi->bars[bar]->window_count; index++) {
		mapping_t *mapping = pcie_bar_get_mapping(bi, bar, index);

		/* Exclude non-selectable windows */
		if (mapping->selectable) {
			/* Search for 'window_count' consecutive unused windows */
			if (mapping->state.type == MAPPING_TYPE_NONE) {
				if (candidate == PCIE_BAR_WINDOW_ANY) {
					if (++match_count == window_count) {
						/* Mark as candidate but keep looking for
						 * an exact match
						 */
						candidate = index - window_count + 1;
						PCIE_BAR_DEBUG(bi->osh, "found candidate at %u\n",
							candidate);
					}
				}
				continue;
			}

			/* Search for fixed windows that can be shared */
			if (pcie_bar_window_can_be_shared(mapping,
				bi->bars[bar]->window_size, addr_pa, size, attrs))
			{
				PCIE_BAR_DEBUG(bi->osh,
					"sharing with window %u, attrs=0x%x id=%s\n",
					index, mapping->state.attrs, mapping->state.id);
				candidate = index;
				break;
			}
		}
		match_count = 0;
	}

	return candidate;
}

/**
 * Check if a window range can be used for a fixed mapping to the specified physical address.
 *
 * Fixed mappings can share the same window range if both are mapped to the same physical address.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param size		Requested size in bytes.
 * @param addr_pa	Requested BAR window physical address.
 * @param attrs		BAR window attributes.
 * @return		TRUE if the window range can be shared.
 */
static bool
pcie_bar_window_verify_fixed_shared_candidate(pcie_bar_info_t *bi, pcie_bar_t bar,
	pcie_bar_window_t window, uint size, uint32 addr_pa, pcie_bar_attr_t attrs)
{
	mapping_t *mapping;

	ASSERT(bi);
	ASSERT(WINDOW_VALID(bi, bar, window));
	ASSERT(size != 0);

	mapping = pcie_bar_get_mapping(bi, bar, window);
	return pcie_bar_window_can_be_shared(mapping, bi->bars[bar]->window_size,
		addr_pa, size, attrs);
}

/**
 * Find a window range that can be used for a dynamic mapping.
 *
 * Dynamic mappings can only use unused windows.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window_count	Number of BAR windows needed.
 * @return		BAR window index, or PCIE_BAR_WINDOW_ANY if no range is found.
 */
static pcie_bar_window_t
pcie_bar_window_find_dynamic_candidate(pcie_bar_info_t *bi, pcie_bar_t bar, uint window_count)
{
	pcie_bar_window_t candidate = PCIE_BAR_WINDOW_ANY;
	pcie_bar_window_t index;
	uint match_count = 0;

	ASSERT(bi);
	ASSERT(BAR_VALID(bi, bar));
	ASSERT(window_count != 0);

	for (index = 0; index < bi->bars[bar]->window_count; index++) {
		mapping_t *mapping = pcie_bar_get_mapping(bi, bar, index);

		/* Exclude non-selectable and temporarily mapped windows */
		if (mapping->selectable) {
			/* Check for 'window_count' consecutive unused windows */
			if (mapping->state.type == MAPPING_TYPE_NONE) {
				if (++match_count == window_count) {
					/* Found candidate */
					candidate = index - window_count + 1;
					PCIE_BAR_DEBUG(bi->osh, "found candidate at %u\n",
						candidate);
					break;
				}
				continue;
			}
		}
		match_count = 0;
	}

	return candidate;
}

/**
 * Reserve and map a window range.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param window_count	Number of BAR windows needed.
 * @param type		Mapping type, see @ref mapping_type_t.
 * @param addr_pa	BAR window physical address.
 * @param attrs		BAR window attributes.
 * @param id		Pointer to window id.
 * @return		Virtual address of the first window in the range, or NULL if the BAR
 *			virtual address is unknown.
 */
static void*
pcie_bar_window_reserve_range(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window,
	uint window_count, mapping_type_t type, uint32 addr_pa, pcie_bar_attr_t attrs,
	const char *id)
{
	mapping_t *mapping;
	uint count = window_count;
	bool chained = FALSE;
	void *addr_va = NULL, *win_va;

	ASSERT(bi);
	ASSERT(window_count != 0);
	ASSERT(WINDOW_RANGE_VALID(bi, bar, window, window_count));
	ASSERT(type != MAPPING_TYPE_NONE);
	ASSERT(id);
	ASSERT(ADDR_IS_ALIGNED(addr_pa, WINDOW_ALIGN_SIZE(bi, bar)));

	PCIE_BAR_DEBUG(bi->osh, "reserving window %u, window_count=%u\n",
		window, window_count);

	mapping = pcie_bar_get_mapping(bi, bar, window);
	while (window_count--) {
		ASSERT(mapping->state.type == MAPPING_TYPE_NONE);

		mapping->state.type     = type;
		mapping->state.wincount = count;
		mapping->state.id       = id;
		mapping->state.chained  = chained;

		win_va  = pcie_bar_window_set_single(bi, bar, window++, addr_pa, attrs);
		addr_va = addr_va ? addr_va : win_va;
		addr_pa = addr_pa ? addr_pa + bi->bars[bar]->window_size : 0;

		chained = TRUE;		/* Set chained flag on subsequent mappings */
		count   = 0;		/* Clear count on subsequent mappings */
		mapping++;
	}

	return addr_va;
}

/**
 * Release a window range.
 *
 * @param bi		Pointer to bar_info instance.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 */
static void
pcie_bar_window_release(pcie_bar_info_t *bi, pcie_bar_t bar, pcie_bar_window_t window)
{
	mapping_t *mapping;
	uint window_count;

	ASSERT(bi);

	mapping = pcie_bar_get_mapping(bi, bar, window);
	window_count = mapping->state.wincount;

	PCIE_BAR_DEBUG(bi->osh, "releasing window %u, window_count=%u id=%s\n",
		window, window_count, mapping->state.id);

	ASSERT(WINDOW_RANGE_VALID(bi, bar, window, window_count));
	ASSERT(mapping->state.refcount == 1);

	while (window_count--) {
		bzero(&mapping->state, sizeof(mapping->state));
		mapping++;
	}
}

// #endregion

// #region External functions

/**
 * Get the pcie_bar instance.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to pcie_bar instance.
 */
pcie_bar_info_t*
pcie_bar_get_inst(osl_t *osh)
{
	return osl_get_pcie_bar_info(osh);
}

/**
 * Initialize the pcie_bar module.
 *
 * @param osh		Pointer to OS handle.
 * @return		BCME_OK on success.
 */
int
pcie_bar_init(osl_t *osh)
{
	pcie_bar_info_t *bi;

	ASSERT(osh != NULL);
	ASSERT(pcie_bar_get_inst(osh) == NULL);	/* Only one instance allowed */

	PCIE_BAR_DEBUG(osh, "init\n");

	bi = (pcie_bar_info_t*)MALLOCZ(osh, sizeof(pcie_bar_info_t));
	if (bi != NULL) {
		bi->osh = osh;
		osl_set_pcie_bar_info(osh, bi);

#if !defined(BCMDONGLEHOST)
		/* Command handler support available in NIC/FD and router builds */
		return bcm_cmd_add_handler(osh, "pcie_bar", pcie_bar_cmd, bi);
#else /* BCMDONGLEHOST */
		return BCME_OK;
#endif /* BCMDONGLEHOST */
	}

	ASSERT(0);
	return BCME_NOMEM;
}

/**
 * Deinitialize the pcie_bar module.
 *
 * @param osh		Pointer to OS handle.
 */
void
pcie_bar_deinit(osl_t *osh)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	uint bar_index;

	if (bi) {
		for (bar_index = 0; bar_index < PCIE_BAR_COUNT; bar_index++) {
			bar_t *bar = bi->bars[bar_index];
			if (bar) {
				MFREE(bi->osh, bar,
					sizeof(bar_t) + bar->window_count * sizeof(mapping_t));
			}
		}

		MFREE(bi->osh, bi, sizeof(pcie_bar_info_t));
		osl_set_pcie_bar_info(osh, NULL);
	}
}

/**
 * Register a BAR and set its properties.
 *
 * A BAR can either be composed of multiple 4K BAR windows, or as one single BAR window of
 * the same size as the BAR itself.
 *
 * @note PCIe specification requirements vs driver implementation:
 * - PCIe Base Specification requires BAR sizes to be powers of two (2^N), discovered via
 *   write-all-1s masking. Minimum BAR size is 4 bytes for I/O BARs and 128 bytes for memory
 *   Endpoint BARs.
 * - This driver does NOT enforce the power-of-two rule for bar_size (e.g. 12MB = 0xC00000 BARs
 *   are registered directly), violating strict PCIe specification requirements to model exact
 *   logical aperture sizes.
 * - For BARs smaller than 4KB (e.g. 256 bytes), host MMU page tables still map a full 4KB page
 *   to cover the BAR. Accessing offsets beyond bar_size within the 4KB page will not trigger
 *   a CPU page fault, but will hit unmapped device space, causing PCIe bus errors or UR/CA TLP
 *   completions. Clients must ensure accesses remain within bar_size.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index (< PCIE_BAR_COUNT), must be unregistered, see @ref pcie_bar_t.
 * @param addr_va	BAR virtual address, or NULL if no virtual address is known.
 * @param addr_pa	BAR physical address, aligned to MIN(bar_size, 4KB).
 * @param bar_size	BAR size in bytes, >= 4, aligned to window_size and 4KB (if >= 4KB).
 * @param window_count	Number of BAR windows, > 0, window_count * window_size <= bar_size.
 * @param window_size	Size of each BAR window in bytes, must be PCIE_BAR_WINDOW_4K or bar_size.
 * @return		BCME_OK on success.
 */
int
pcie_bar_register(osl_t *osh, pcie_bar_t bar, void *addr_va, uint64 addr_pa, uint bar_size,
	uint window_count, uint window_size)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	bar_t *bar_entry;

	/* Common parameter validation */
	ASSERT(bar < PCIE_BAR_COUNT);
	ASSERT(bi->bars[bar] == NULL);
	ASSERT(bar_size >= 4);
	ASSERT(window_count != 0);
	ASSERT(window_size == PCIE_BAR_WINDOW_4K || window_size == bar_size);
	ASSERT(window_count * window_size <= bar_size);
	ASSERT(ADDR_IS_ALIGNED(addr_pa, MIN(window_size, PCIE_BAR_WINDOW_4K)));
	ASSERT(ADDR_IS_ALIGNED(bar_size, window_size));
	ASSERT(bar_size < PCIE_BAR_WINDOW_4K || ADDR_IS_ALIGNED(bar_size, PCIE_BAR_WINDOW_4K));

	PCIE_BAR_DEBUG(osh, "registering BAR%u addr_va=%p addr_pa=0x%08x%08x bar_size=%u "
		"window_count=%u window_size=%u\n",
		bar, addr_va, (uint32)(addr_pa >> 32), (uint32)addr_pa, bar_size,
		window_count, window_size);

	bar_entry = (bar_t*)MALLOCZ(osh, sizeof(bar_t) + window_count * sizeof(mapping_t));
	if (bar_entry) {
		bar_entry->addr_va      = addr_va;
		bar_entry->addr_pa      = addr_pa;
		bar_entry->bar_size     = bar_size;
		bar_entry->window_count = window_count;
		bar_entry->window_size  = window_size;

		bi->bars[bar] = bar_entry;
		return BCME_OK;
	}

	ASSERT(0);
	return BCME_NOMEM;
}

/**
 * Configure which BAR windows can be automatically selected using PCIE_BAR_WINDOW_ANY.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param start		Starting BAR window index, see @ref pcie_bar_window_t.
 * @param end		Ending BAR window index, see @ref pcie_bar_window_t.
 * @param selectable	TRUE to make selectable.
 */
void
pcie_bar_set_selectable(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t start, pcie_bar_window_t end,
	bool selectable)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);
	ASSERT(end >= start);

	while (start <= end && WINDOW_VALID(bi, bar, start)) {
		pcie_bar_get_mapping(bi, bar, start++)->selectable = selectable;
	}
}

/**
 * Initialize a hardware-fixed (non-programmable) BAR window.
 *
 * Pre-populates the BAR window state as a permanent FIXED mapping.
 * Subsequent fixed mapping requests for this region will share this window.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param addr_pa	Physical base address hardwired to this window.
 * @param id		Identifier for this mapping.
 */
void
pcie_bar_init_fixed_window(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
	uint32 addr_pa, const char *id)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	mapping_t *mapping;

	ASSERT(bi);
	ASSERT(WINDOW_VALID(bi, bar, window));
	ASSERT(addr_pa != 0);
	ASSERT(id);

	mapping = pcie_bar_get_mapping(bi, bar, window);
	ASSERT(mapping->state.type == MAPPING_TYPE_NONE);

	mapping->state.refcount = 1;
	mapping->selectable     = TRUE;
	(void)pcie_bar_window_reserve_range(bi, bar, window, 1,
		MAPPING_TYPE_FIXED, addr_pa, PCIE_BAR_ATTR_NONE, id);
}

/**
 * Configure a function that will provide static window configuration data when
 * using PCIE_BAR_WINDOW_CONFIG.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param fn		Pointer to configuration provider function, see @ref pcie_bar_config_fn_t.
 */
void
pcie_bar_set_config_provider(osl_t *osh, pcie_bar_t bar, pcie_bar_config_fn_t fn)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);

	if (BAR_VALID(bi, bar)) {
		bi->bars[bar]->config_fn = fn;
	}
}

/**
 * Unmap a window.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index or PCIE_BAR_WINDOW_ANY, see @ref pcie_bar_window_t.
 */
void
pcie_bar_window_unmap(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	mapping_t *mapping;

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));

	mapping = pcie_bar_get_mapping(bi, bar, window);

	PCIE_BAR_DEBUG(osh, "unmap, bar=%u window=%u id=%s\n", bar, window, mapping->state.id);

	if (mapping->state.type != MAPPING_TYPE_NONE) {
		if (mapping->state.refcount > 1) {
			ASSERT(mapping->state.type == MAPPING_TYPE_FIXED);
			mapping->state.refcount--;
		} else {
			pcie_bar_window_release(bi, bar, window);
		}
	}
}

/**
 * Set up a fixed BAR window mapped to a specific physical memory address.
 *
 * Fixed windows can only be mapped to a physical address once. Due to this permanent mapping,
 * the window
 * - can be shared across multiple clients
 * - can be accessed from interrupt contexts
 * - cannot be remapped using @ref pcie_bar_window_set after initial setup
 *
 * When PCIE_BAR_WINDOW_CONFIG is specified as the window parameter, the function will
 * call @ref pcie_bar_window_get_static_config to determine the window index to use from
 * static configuration.
 *
 * When PCIE_BAR_WINDOW_ANY is specified as the window parameter, the function automatically
 * selects an appropriate window from those marked as selectable via @ref pcie_bar_set_selectable.
 *
 * The selected window index can be retrieved through the optional 'assigned' parameter.
 *
 * @note When addr_pa is 0, the physical address can be set exactly once later
 *	 using @ref pcie_bar_window_set.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, PCIE_BAR_WINDOW_ANY, or PCIE_BAR_WINDOW_CONFIG.
 * @param window_count	Number of BAR windows.
 * @param addr_pa	BAR window physical address, can be 0.
 * @param attrs		BAR window attributes, see @ref pcie_bar_attr_t.
 * @param assigned	Optional pointer for storing the assigned window index, can be NULL.
 * @param id		Pointer to window id, should be unique.
 * @return		Virtual address of the assigned BAR window, or NULL if no window could
 *			be assigned.
 */
void*
pcie_bar_window_map_fixed(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
	uint size, uint32 addr_pa, pcie_bar_attr_t attrs, pcie_bar_window_t *assigned,
	const char *id)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	pcie_bar_window_t specified UNUSED_VAR = window;
	mapping_t *mapping;
	uint window_count;
	uint32 start_pa, offset;
	void *win_va;

	ASSERT(bi);
	ASSERT(WINDOW_VALID_OR_SPECIAL(bi, bar, window));
	ASSERT(size != 0);
	ASSERT(id);

	ASSERT((attrs & ~PCIE_BAR_ATTR_MASK) == 0);

	window_count = pcie_bar_calc_window_count(bi->bars[bar], addr_pa, size);
	if (window_count == 0) {
		PCIE_BAR_DEBUG(osh, "size exceeds available window capacity, "
			"bar=%u size=%u addr_pa=0x%08x id=%s\n",
			bar, size, addr_pa, id);
		return NULL;
	}
	start_pa = WINDOW_ALIGN_DOWN(addr_pa, bi, bar);
	offset   = addr_pa - start_pa;

	PCIE_BAR_DEBUG(osh, "map fixed, bar=%u window=%u size=%u window_count=%u "
		"addr_pa=0x%08x id=%s\n",
		bar, window, size, window_count, addr_pa, id);

	if (window == PCIE_BAR_WINDOW_CONFIG) {
		window = pcie_bar_window_get_static_config(bi, bar, id, window_count);
		PCIE_BAR_DEBUG(osh, "configured window is %u\n", window);
	}

	if (window == PCIE_BAR_WINDOW_ANY) {
		window = pcie_bar_window_find_fixed_candidate(bi, bar, size, addr_pa, attrs);
		PCIE_BAR_DEBUG(osh, "selected window is %u\n", window);
	}

	btrace(osh, BTRACE_EVT_CAT_PCIE, BTRACE_EVT_TYPE_PCIE_BAR_MAP_FIXED,
		(bar | (specified << 8) | (window << 16) | (window_count << 24)),
		addr_pa, btrace_get_caller());

	if (window == PCIE_BAR_WINDOW_ANY) {
		PCIE_BAR_DEBUG(osh, "no fixed window available, "
			"bar=%u window=%u size=%u window_count=%u addr_pa=0x%08x id=%s\n",
			bar, window, size, window_count, addr_pa, id);
		return NULL;
	}

	mapping = pcie_bar_get_mapping(bi, bar, window);
	if (mapping->state.type == MAPPING_TYPE_NONE) {
		if (pcie_bar_window_range_is_unused(bi, bar, window, window_count)) {
			ASSERT(mapping->state.refcount == 0);
			mapping->state.refcount++;

			if (assigned) {
				*assigned = window;
			}

			PCIE_BAR_DEBUG(osh, "reserving at window %u\n", window);
			win_va = pcie_bar_window_reserve_range(bi, bar, window, window_count,
				MAPPING_TYPE_FIXED, start_pa, attrs, id);
			return win_va ? (void*)((uintptr)win_va + offset) : NULL;
		}
	} else if (mapping->state.type == MAPPING_TYPE_FIXED) {
		if (pcie_bar_window_verify_fixed_shared_candidate(bi, bar,
			window, size, addr_pa, attrs))
		{
			mapping->state.refcount++;
			ASSERT(mapping->state.refcount != 0);

			if (assigned) {
				*assigned = window;
			}

			PCIE_BAR_DEBUG(osh,
				"sharing with window %u, refcount=%d attrs=0x%x id=%s\n",
				window, mapping->state.refcount,
				mapping->state.attrs, mapping->state.id);
			win_va = pcie_bar_window_translate_to_va(osh, bar, window, 0);
			return win_va ? (void*)((uintptr)win_va +
				(addr_pa - mapping->state.addr_pa)) : NULL;
		}
	}

	PCIE_BAR_DEBUG(osh, "window %u unavailable, bar=%u size=%u window_count=%u "
		"req_addr_pa=0x%08x curr_addr_pa=0x%08x req_attrs=0x%x curr_attrs=0x%x id=%s\n",
		window, bar, size, window_count, addr_pa, mapping->state.addr_pa,
		attrs, mapping->state.attrs, mapping->state.id);

	return NULL;
}

/**
 * Set up a dynamic BAR window mapped to a specific physical memory address.
 *
 * Dynamic windows can be remapped to different physical addresses as needed. Due to this
 * dynamic mapping, the window
 * - cannot be shared across multiple clients
 * - cannot be accessed from interrupt contexts
 * - can be remapped using @ref pcie_bar_window_set
 *
 * When PCIE_BAR_WINDOW_CONFIG is specified as the window parameter, the function will
 * call @ref pcie_bar_window_get_static_config to determine the window configuration to use.
 * When PCIE_BAR_WINDOW_ANY is specified as the window parameter, the function automatically
 * selects an appropriate window from those marked as selectable via @ref pcie_bar_set_selectable.
 * The selected window index can be retrieved through the optional 'assigned' parameter.
 *
 * @note For interrupt context access, use a fixed window instead
 * @note Prefer (one or more) fixed windows when possible for better performance (lower overhead)
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index or PCIE_BAR_WINDOW_ANY, see @ref pcie_bar_window_t.
 * @param size		Requested size in bytes.
 * @param addr_pa	BAR window physical address, can be 0.
 * @param attrs		BAR window attributes, see @ref pcie_bar_attr_t.
 * @param assigned	Optional pointer for storing the assigned window index, can be NULL.
 * @param id		Pointer to window id, should be unique.
 * @return		Virtual address of the assigned BAR window, or NULL if no window could
 *			be assigned.
 */
void*
pcie_bar_window_map_dynamic(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
	uint size, uint32 addr_pa, pcie_bar_attr_t attrs, pcie_bar_window_t *assigned,
	const char *id)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	pcie_bar_window_t specified UNUSED_VAR = window;
	mapping_t *mapping;
	uint window_count;
	uint32 start_pa, offset;
	void *win_va;

	ASSERT(bi);
	ASSERT(WINDOW_VALID_OR_SPECIAL(bi, bar, window));
	ASSERT(size != 0);
	ASSERT(id);

	ASSERT((attrs & ~PCIE_BAR_ATTR_MASK) == 0);

	window_count = pcie_bar_calc_window_count(bi->bars[bar], addr_pa, size);
	if (window_count == 0) {
		PCIE_BAR_DEBUG(osh, "size exceeds available window capacity, "
			"bar=%u size=%u addr_pa=0x%08x id=%s\n",
			bar, size, addr_pa, id);
		return NULL;
	}
	start_pa = WINDOW_ALIGN_DOWN(addr_pa, bi, bar);
	offset   = addr_pa - start_pa;

	PCIE_BAR_DEBUG(osh, "map dynamic, bar=%u window=%u size=%u window_count=%u "
		"addr_pa=0x%08x id=%s\n",
		bar, window, size, window_count, addr_pa, id);

	if (window == PCIE_BAR_WINDOW_CONFIG) {
		window = pcie_bar_window_get_static_config(bi, bar, id, window_count);
		PCIE_BAR_DEBUG(osh, "configured window is %u\n", window);
	}

	if (window == PCIE_BAR_WINDOW_ANY) {
		window = pcie_bar_window_find_dynamic_candidate(bi, bar, window_count);
		PCIE_BAR_DEBUG(osh, "selected window is %u\n", window);
	}

	btrace(osh, BTRACE_EVT_CAT_PCIE, BTRACE_EVT_TYPE_PCIE_BAR_MAP_DYNAMIC,
		(bar | (specified << 8) | (window << 16) | (window_count << 24)),
		addr_pa, btrace_get_caller());

	if (window == PCIE_BAR_WINDOW_ANY) {
		PCIE_BAR_DEBUG(osh, "no dynamic window available, "
			"bar=%u window=%u size=%u window_count=%u addr_pa=0x%08x id=%s\n",
			bar, window, size, window_count, addr_pa, id);
		return NULL;
	}

	mapping = pcie_bar_get_mapping(bi, bar, window);
	if (pcie_bar_window_range_is_unused(bi, bar, window, window_count)) {
		ASSERT(mapping->state.refcount == 0);
		mapping->state.refcount++;

		if (assigned) {
			*assigned = window;
		}

		PCIE_BAR_DEBUG(osh, "reserving at window %u, refcount=%d\n",
			window, mapping->state.refcount);
		win_va = pcie_bar_window_reserve_range(bi, bar, window, window_count,
			MAPPING_TYPE_DYNAMIC, start_pa, attrs, id);
		return win_va ? (void*)((uintptr)win_va + offset) : NULL;
	}

	PCIE_BAR_DEBUG(osh, "window %u unavailable, bar=%u size=%u window_count=%u "
		"req_addr_pa=0x%08x curr_addr_pa=0x%08x req_attrs=0x%x curr_attrs=0x%x id=%s\n",
		window, bar, size, window_count, addr_pa, mapping->state.addr_pa,
		attrs, mapping->state.attrs, mapping->state.id);

	return NULL;
}

/**
 * Set up a dynamic or fixed BAR window mapped to a specific physical memory address.
 *
 * Allows for mapping either fixed or dynamic PCIe BAR windows based on the 'dynamic' flag.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index or PCIE_BAR_WINDOW_ANY, see @ref pcie_bar_window_t.
 * @param size		Requested size in bytes.
 * @param addr_pa	BAR window physical address, can be 0.
 * @param dynamic	TRUE for dynamic mapping, FALSE for fixed mapping.
 * @param attrs		BAR window attributes, see @ref pcie_bar_attr_t.
 * @param assigned	Optional pointer for storing the assigned window index, can be NULL.
 * @param id		Pointer to window id, should be unique.
 * @return		Virtual address of the assigned BAR window, or NULL if no window could
 *			be assigned.
 */
void*
pcie_bar_window_map(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
	uint size, uint32 addr_pa, bool dynamic, pcie_bar_attr_t attrs,
	pcie_bar_window_t *assigned, const char *id)
{
	return dynamic ?
		pcie_bar_window_map_dynamic(osh, bar, window, size, addr_pa, attrs, assigned, id) :
		pcie_bar_window_map_fixed(osh, bar, window, size, addr_pa, attrs, assigned, id);
}

/**
 * Get physical range mapped by a BAR window.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param base_pa	Pointer to store mapped base physical address.
 * @param size		Pointer to store mapped total size in bytes.
 * @return		BCME_OK on success, or error code on failure.
 */
int
pcie_bar_window_get_range(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
	uint32 *base_pa, uint32 *size)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	mapping_t *mapping;

	ASSERT(bi);
	ASSERT(base_pa);
	ASSERT(size);

	if (!WINDOW_VALID(bi, bar, window)) {
		return BCME_BADARG;
	}

	ASSERT(WINDOW_NONCHAINED(bi, bar, window));

	mapping = pcie_bar_get_mapping(bi, bar, window);
	if (mapping->state.type == MAPPING_TYPE_NONE) {
		return BCME_NOTFOUND;
	}

	*base_pa = mapping->state.addr_pa;
	*size = MIN(mapping->state.wincount * bi->bars[bar]->window_size,
		bi->bars[bar]->bar_size);

	return BCME_OK;
}

/**
 * Switch a BAR window to the specified physical memory address.
 *
 * This function saves the physical memory address assigned to the specified BAR window,
 * then assigns a new address to it. The original assignment can be restored using
 * @ref pcie_bar_window_restore.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param addr_pa	BAR window physical address.
 * @param attrs		BAR window attributes, see @ref pcie_bar_attr_t.
 * @param saved		Pointer to @ref pcie_bar_window_saved_t variable.
 * @return		Virtual address of the specified BAR window.
 */
void*
pcie_bar_window_switch(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window, uint32 addr_pa,
	pcie_bar_attr_t attrs, pcie_bar_window_saved_t *saved)
{
	pcie_bar_window_save(osh, bar, window, saved);
	return pcie_bar_window_set(osh, bar, window, addr_pa, attrs);
}

/**
 * Save a BAR window assigned physical memory address.
 *
 * This function saves the physical memory address assigned to the specified BAR window.
 * The original assignment can be restored using @ref pcie_bar_window_restore.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param saved		Pointer to @ref pcie_bar_window_saved_t variable.
 * @return		Previously assigned BAR window physical address.
 */
uint32
pcie_bar_window_save(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
	pcie_bar_window_saved_t *saved)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	mapping_t *mapping;

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));
	ASSERT(saved);

	mapping = pcie_bar_get_mapping(bi, bar, window);

	saved->bar     = bar;
	saved->window  = window;
	saved->addr_pa = mapping->state.addr_pa;
	saved->attrs   = mapping->state.attrs;

	btrace(osh, BTRACE_EVT_CAT_PCIE, BTRACE_EVT_TYPE_PCIE_BAR_SAVE,
		(bar | (window << 8)), saved->addr_pa, btrace_get_caller());

	return saved->addr_pa;
}

/**
 * Restore a BAR window assigned physical memory address.
 *
 * This function restores the physical memory address and attributes assigned to the
 * specified BAR window,
 * as previously saved by @ref pcie_bar_window_switch or @ref pcie_bar_window_save.
 *
 * @param osh		Pointer to OS handle.
 * @param saved		Pointer to @ref pcie_bar_window_saved_t variable.
 */
void
pcie_bar_window_restore(osl_t *osh, pcie_bar_window_saved_t *saved)
{
	ASSERT(saved);

	btrace(osh, BTRACE_EVT_CAT_PCIE, BTRACE_EVT_TYPE_PCIE_BAR_RESTORE,
		(saved->bar | (saved->window << 8)), saved->addr_pa, btrace_get_caller());

	if (saved->addr_pa != 0) {
		pcie_bar_window_set(osh, saved->bar, saved->window, saved->addr_pa, saved->attrs);
		saved->addr_pa = 0;
	}
}

/**
 * Set bus handle.
 *
 * Setting the bus handle is a separate step after module initialization to allow this module
 * to be used for managing non-extended windows before the bus attach is complete.
 *
 * @note Access to extended windows is only available after this module has received a bus
 *	 handle.
 *
 * @param osh		Pointer to OS handle.
 * @param sih		Pointer to bus handle.
 */
void
pcie_bar_set_bus_handle(osl_t *osh, si_t *sih)
{
	pcie_bar_get_inst(osh)->sih = sih;
}

/**
 * Get bus handle.
 *
 * @param osh		Pointer to OS handle.
 * @return		Pointer to bus handle, will be NULL until @ref pcie_bar_set_bus_handle
 *			is called.
 */
si_t*
pcie_bar_get_bus_handle(osl_t *osh)
{
	return pcie_bar_get_inst(osh)->sih;
}

/**
 * Check if a BAR is available.
 *
 * A BAR is available when it has been registered using @ref pcie_bar_register.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @return		TRUE if BAR is available.
 */
bool
pcie_bar_is_available(osl_t *osh, pcie_bar_t bar)
{
	return pcie_bar_get_size(osh, bar) != 0;
}

/**
 * Get BAR virtual address.
 *
 * The virtual address is the address the driver uses to access PCIe device resources. It can
 * be NULL if no virtual address was specified during the call to @ref pcie_bar_register.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @return		BAR virtual address, or NULL if no virtual address is known or an invalid
 *			BAR index is specified.
 */
void*
pcie_bar_get_vaddr(osl_t *osh, pcie_bar_t bar)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);

	return BAR_VALID(bi, bar) ? bi->bars[bar]->addr_va : NULL;
}

/**
 * Get BAR physical address.
 *
 * The physical address is the address assigned to the PCIe device's BAR by the OS.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @return		BAR physical address, or 0 if an invalid BAR index is specified.
 */
uint64
pcie_bar_get_paddr(osl_t *osh, pcie_bar_t bar)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);

	return BAR_VALID(bi, bar) ? bi->bars[bar]->addr_pa : 0;
}

/**
 * Get BAR layout.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @return		BAR layout, see @ref pcie_bar_layout_t. All fields are 0 if the BAR is
 *			unregistered.
 */
pcie_bar_layout_t
pcie_bar_get_layout(osl_t *osh, pcie_bar_t bar)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	pcie_bar_layout_t layout = { 0, 0, 0 };

	ASSERT(bi);

	if (BAR_VALID(bi, bar)) {
		layout.bar_size     = bi->bars[bar]->bar_size;
		layout.window_size  = bi->bars[bar]->window_size;
		layout.window_count = bi->bars[bar]->window_count;
	}

	return layout;
}

/**
 * Get BAR size.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @return		BAR size in bytes.
 */
uint
pcie_bar_get_size(osl_t *osh, pcie_bar_t bar)
{
	return pcie_bar_get_layout(osh, bar).bar_size;
}

/**
 * Get number of BAR windows.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @return		Number of windows for specified BAR.
 */
uint
pcie_bar_get_window_count(osl_t *osh, pcie_bar_t bar)
{
	return pcie_bar_get_layout(osh, bar).window_count;
}

/**
 * Get BAR window size.
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @return		Window size for specified BAR in bytes, or 0 if unregistered.
 */
uint
pcie_bar_get_window_size(osl_t *osh, pcie_bar_t bar)
{
	return pcie_bar_get_layout(osh, bar).window_size;
}

/**
 * Check if a virtual address range is accessible through a BAR window.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param addr_va	Virtual address to access.
 * @param size		Access size in bytes.
 * @return		TRUE if accessible.
 */
bool
pcie_bar_can_access(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window, void *addr_va, uint size)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);

	if (WINDOW_VALID(bi, bar, window)) {
		uintptr start_va = (uintptr)pcie_bar_window_translate_to_va(osh, bar, window, 0);
		uintptr end_va   = start_va + pcie_bar_window_get_size(osh, bar, window);

		return (uintptr)addr_va >= start_va &&
			((uintptr)addr_va + size >= (uintptr)addr_va) &&
			((uintptr)addr_va + size <= end_va);
	}

	return FALSE;
}

/**
 * Get a BAR window memory offset.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @return		Memory offset relative to BAR start in bytes.
 */
uint32
pcie_bar_window_get_offset(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));

	/* Assumes uniform window sizes */
	return (uint32)window * bi->bars[bar]->window_size;
}

/**
 * Get a BAR window size.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @return		BAR window size in bytes.
 */
uint32
pcie_bar_window_get_size(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));

	return pcie_bar_window_get_size_internal(bi, bar, window);
}

/**
 * Get a BAR window mapping attributes.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @return		BAR window attributes, see @ref pcie_bar_attr_t.
 */
pcie_bar_attr_t
pcie_bar_window_get_attr(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));

	return (pcie_bar_attr_t)pcie_bar_get_mapping(bi, bar, window)->state.attrs;
}

/**
 * Translate an offset from a BAR window into a virtual address.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param offset	Offset relative to start of specified BAR window, in bytes.
 * @return		Virtual address, or NULL on error.
 */
void*
pcie_bar_window_translate_to_va(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window,
	uint32 offset)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	uintptr addr_va = 0;

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));

	if (bi->bars[bar]->addr_va && offset < pcie_bar_window_get_size(osh, bar, window)) {
		addr_va =  (uintptr)bi->bars[bar]->addr_va;		 /* Start at BAR VA */
		addr_va += pcie_bar_window_get_offset(osh, bar, window); /* Add BAR window offset */
		addr_va += offset;					 /* Add offset */
	}

	return (void*)addr_va;
}

/**
 * Get a BAR window mapped physical memory address.
 *
 * @note Access to extended windows is only available after this module has received a bus
 *	 handle, see @ref pcie_bar_set_bus_handle.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @return		BAR window physical address, or PCIE_BAR_INVALID_ADDR.
 */
uint32
pcie_bar_window_get(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));

	return pcie_bar_window_read_config(bi, bar, window);
}

/**
 * Set a BAR window mapping to a physical memory address.
 *
 * @note The returned virtual address will point beyond the BAR window start if the specified
 *	 physical address does not point to a BAR window boundary. For example, if the physical
 *	 address points 0x200 beyond the BAR window start, this function will return VA + 0x200.
 *	 In that case one can use @ref pcie_bar_window_translate_to_va with offset=0 to get
 *	 the virtual address of the BAR window start.
 *
 * @note The BAR window index should refer to the root BAR window if multiple chained BAR windows
 *	 are chained to provide a logical window larger than one BAR window (4Kb).
 *
 * @param osh		Pointer to OS handle.
 * @param bar		BAR index, see @ref pcie_bar_t.
 * @param window	BAR window index, see @ref pcie_bar_window_t.
 * @param addr_pa	BAR window physical address.
 * @param attrs		BAR window attributes, see @ref pcie_bar_attr_t.
 * @return		Virtual address of the specified physical address, or NULL if the
 *			BAR virtual address is unknown or the window is fixed.
 */
void*
pcie_bar_window_set(osl_t *osh, pcie_bar_t bar, pcie_bar_window_t window, uint32 addr_pa,
	pcie_bar_attr_t attrs)
{
	pcie_bar_info_t *bi = pcie_bar_get_inst(osh);
	mapping_t *mapping;
	uint window_count;
	uint32 start_pa, offset;
	void *addr_va = NULL, *win_va;

	ASSERT(bi);
	ASSERT(WINDOW_NONCHAINED(bi, bar, window));
	ASSERT((attrs & ~PCIE_BAR_ATTR_MASK) == 0);

	start_pa = WINDOW_ALIGN_DOWN(addr_pa, bi, bar);
	offset   = addr_pa - start_pa;

	mapping = pcie_bar_get_mapping(bi, bar, window);

	/* For unmapped windows we just configure the BAR window */
	if (mapping->state.type == MAPPING_TYPE_NONE) {
		win_va = pcie_bar_window_set_single(bi, bar, window, start_pa, attrs);
		return win_va ? (void*)((uintptr)win_va + offset) : NULL;
	}

	window_count = mapping->state.wincount;
	while (window_count--) {
		win_va = pcie_bar_window_set_single(bi, bar, window++, start_pa, attrs);

		addr_va = addr_va ? addr_va : win_va;
		start_pa = start_pa ? start_pa + bi->bars[bar]->window_size : 0;
	}

	return addr_va ? (void*)((uintptr)addr_va + offset) : NULL;
}

// #endregion
