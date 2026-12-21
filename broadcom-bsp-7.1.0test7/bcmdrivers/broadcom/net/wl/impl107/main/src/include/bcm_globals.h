/** \file bcm_globals.h
 *
 * Helper API for storing per-driver variables.
 *
 * See https://confluence.broadcom.net/display/BCAWLAN/Per-driver+global+state
 *
 * The @see globals_t data structure provides a container for storing per-driver variables. In
 * a FD driver, a single instance of this data structure is instantiated. In a NIC driver, one
 * instance of this data structure per driver instance is instantiated, and access to the
 * relevant instance is provided through the OS handle (osh).
 *
 * Usage:
 * 1. Add per-driver variables to the @see globals_t data structure.
 * 2. Access the relevant instance of the @see globals_t data structure through globals(osh)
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
 * $Id: bcm_globals.h 859784 2025-08-15 16:55:54Z $
 */

#ifndef _bcm_globals_h_
#define _bcm_globals_h_

#include <typedefs.h>
#include <osl_decl.h>
#include <bcm_intr_control.h>
#include <bcm_intr_mgmt.h>
#include <bcm_intstats.h>
#include <bcm_scheduler_s3.h>
#include <bcm_cmd.h>
#include <bcm_timers.h>
#include <bcm_btrace.h>
#include <bcm_m2m.h>
#include <bcm_periodic.h>

/* Container data structure for storing per-driver data. */
typedef struct globals
{
	intstats_instance_t	*stats_instance;		/* Statistics module */
	intr_instance_t		*intr_instance;			/* Interrupt management module */
	timer_instance_t	*timer_instance;		/* Timer management module */
	m2m_module_instance_t	*m2m_instance;			/* M2M core management module */
	intr_core_t		*pciedev_intr_core;		/* PCIEDEV core interrupt context */
	intr_core_t		*cc_intr_core;			/* ChipCommon core interrupt ctx */
	intr_core_t		*hwa_intr_core;			/* HWA core interrupt context */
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
	intstats_t              *dpc_stats;                     /* NIC DPC stats */
#endif /* CM3390_TASKLET */
	intstats_t		*scheduler_stats;		/* NIC scheduler thread stats */
	intstats_t		*txq_stats;			/* NIC TX queue processing stats */
#endif /* BCM_INTSTATS */
#endif /* !DONGLEBUILD */

	intr_source_t		intr_posture;			/* Enabled interrupt sources */

#if defined(BCM_BTRACE)
	btrace_info_t		*btrace;			/* Binary event tracing module */
#endif /* BCM_BTRACE */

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
