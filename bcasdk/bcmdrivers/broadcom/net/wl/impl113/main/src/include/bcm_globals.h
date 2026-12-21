/** \file bcm_globals.h
 *
 * Helper API for storing per-driver variables.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Per-driver+global+state
 *
 * The @ref globals_t data structure provides a container for storing per-driver variables. In
 * a FD driver, a single instance of this data structure is instantiated. In a NIC driver, one
 * instance of this data structure per driver instance is instantiated, and access to the
 * relevant instance is provided through the OS handle (osh).
 *
 * Usage:
 * 1. Add per-driver variables to the @ref globals_t data structure.
 * 2. Access the relevant instance of the @ref globals_t data structure through globals(osh)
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
 * $Id: bcm_globals.h 878235 2026-08-30 14:13:24Z $
 */

#ifndef _bcm_globals_h_
#define _bcm_globals_h_

#include <typedefs.h>
#include <osl_decl.h>

#if !defined(DONGLEBUILD)
#include <osl.h>
#endif /* !DONGLEBUILD */

/* Embedded types - need actual definitions */
#include <bcm_intr_control.h>
#include <bcm_intstats.h>
#include <bcm_build_manifest.h>

/* Forward declarations for opaque pointer types */
typedef struct wlc_info wlc_info_t;
typedef struct intstats_instance intstats_instance_t;
typedef struct intr_instance intr_instance_t;
typedef struct timer_instance timer_instance_t;
typedef struct m2m_module_instance m2m_module_instance_t;
typedef struct intr_core intr_core_t;
typedef struct cmd_info cmd_info_t;
typedef struct periodic_info periodic_info_t;
typedef struct scheduler scheduler_t;
typedef struct intstats_object intstats_t;
typedef struct btrace_info btrace_info_t;
typedef struct dmi_info dmi_info_t;
typedef struct uma_info uma_info_t;

#define M2M_CORE_COUNT	2

/* Magic value for globals_t structure validation */
#define GLOBALS_MAGIC_VALUE	0x474C4F42	/* "GLOB" in hex */

/* Globals header version */
#define GLOBALS_HEADER_VERSION	1

/* Container data structure for storing per-driver data.
 * Only add fields using opaque pointers or simple types to globals_t. Avoid types requiring
 * include files with complex dependencies, as globals_t must be usable in hnd.ko which has
 * limited include availability.
 */
typedef struct globals
{
	/* Fields below are used by UMA for image identification and validation. Do not move. */
	struct {
		uint32			magic;			/* Magic value for validation */
		uint16			version;		/* Globals header version */
		uint16			size;			/* Size of globals_t structure */
		bcm_build_manifest_t	build_manifest;		/* Build manifest */
	} id;

	wlc_info_t		*wlc;				/* Common WL context */
	intstats_instance_t	*stats_instance;		/* Statistics module */
	intr_instance_t		*intr_instance;			/* Interrupt management module */
	timer_instance_t	*timer_instance;		/* Timer management module */
	m2m_module_instance_t	*m2m_instance;			/* M2M core management module */
	intr_core_t		*pciedev_intr_core;		/* PCIEDEV core interrupt context */
	intr_core_t		*cc_intr_core;			/* ChipCommon core interrupt ctx */
	intr_core_t		*hwa_intr_core;			/* HWA core interrupt context */
	intr_core_t		*hwspc_intr_core;		/* HWSPC core interrupt context */
	intr_core_t		*m2m_intr_core[M2M_CORE_COUNT];	/* M2M core interrupt contexts */
	intr_core_t		*mlc_intr_core;			/* MLC core interrupt context */
	intr_core_t		*mac_intr_core;			/* MAC core interrupt context */
	intr_core_t		*phy_intr_core;			/* PHY core interrupt context */
	cmd_info_t		*cmd_instance;			/* Command handler services */
	periodic_info_t		*periodic_info_wlan;		/* Periodic services for WLAN WD */

#if !defined(DONGLEBUILD)
	scheduler_t		*scheduler_instance;		/* NIC worklet scheduler */
	void			*scheduler_thread;		/* NIC wlN-scheduler thread */
	spinlock_t		int_lock;			/* NIC internal lock */
#if defined(BCM_INTSTATS)
	intstats_t		*isr_stats;			/* NIC ISR stats */
#ifdef CM3390_TASKLET
	intstats_t		*dpc_stats;			/* NIC DPC stats */
#endif /* CM3390_TASKLET */
	intstats_t		*scheduler_stats;		/* NIC scheduler thread stats */
	intstats_t		*txq_stats;			/* NIC TX queue processing stats */
#endif /* BCM_INTSTATS */
#endif /* !DONGLEBUILD */

	intr_source_t		intr_posture;			/* Enabled interrupt sources */

#if defined(BCMDBG)
	intstats_interval_t	mac_intr_lockout;		/* MAC interrupt lockout stats */
	struct {
		time_us_t psmwd_isr;				/* PSMWD detect timestamps */
		time_us_t psmwd_handler;			/* PSMWD detect timestamps */
		time_us_t mlo_fault_isr;			/* MLO fault detect timestamps */
		time_us_t mlo_fault_handler;			/* MLO fault detect timestamps */
	} faults;
#endif /* BCMDBG */

#if defined(BCM_BTRACE)
	btrace_info_t		*btrace;			/* Binary event tracing module */
#endif /* BCM_BTRACE */
#if defined(BCM_DMI)
	dmi_info_t		*dmi;				/* Direct memory interface */
#endif /* BCM_DMI */
	uma_info_t		*uma;				/* Unified memory access */

	/* Add additional per-driver variables here */

} globals_t;

bool globals_init(osl_t *osh);
void globals_deinit(osl_t *osh);

/**
 * Get pointer to per-driver variable storage.
 *
 * To set a per-driver variable: globals(osh)->name = value;
 * To get a per-driver variable: value = globals(osh)->name;
 *
 * @param osh		Pointer to OS handle, can be NULL when called from FD-specific code.
 * @return		Pointer to globals_t instance, or NULL if not initialized yet.
 */

#if defined(DONGLEBUILD)

/* Globals instance is stored as a global variable in FD drivers */
extern globals_t g_globals_instance;
#define globals(osh)	({ BCM_REFERENCE(osh); &g_globals_instance; })

#else /* !DONGLEBUILD */

/* Globals instance is stored in a the OSH in NIC drivers */
#define globals(osh)	((osh) ? ((globals_t*)((osl_pubinfo_t*)(osh))->globals) : NULL)

#endif /* !DONGLEBUILD */

#endif /* _bcm_globals_h_ */
