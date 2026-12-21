/** \file bcm_globals.c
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
 *   1. Add per-driver variables to the @see globals_t data structure.
 *   2. Access the relevant instance of the @see globals_t data structure through globals(osh)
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
 * $Id: bcm_globals.c 846684 2024-10-22 08:08:20Z $
 */

#include <typedefs.h>
#include <bcm_globals.h>

#if defined(DONGLEBUILD)

/* FD per-driver storage */
globals_t g_globals_instance = { 0 };

#endif /* DONGLEBUILD */

/*
 *
 * External functions
 *
 */

/**
 * Initialize per-driver variable storage.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @return		TRUE on success.
 */

bool
BCMATTACHFN(globals_init)(osl_t *osh)
{
#if defined(DONGLEBUILD)
	/* Globals instance is stored as a global variable */
	memset(&g_globals_instance, 0, sizeof(globals_t));
	return TRUE;
#else
	ASSERT(osh != NULL);
	ASSERT(((osl_pubinfo_t*)osh)->globals == NULL);

	/* Globals instance is stored in the OSH */
	((osl_pubinfo_t*)osh)->globals = (globals_t*)MALLOCZ(osh, sizeof(globals_t));
	ASSERT(((osl_pubinfo_t*)osh)->globals != NULL);
	return ((osl_pubinfo_t*)osh)->globals != NULL;
#endif /* DONGLEBUILD */
}

/**
 * Deinitialize per-driver variable storage.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 */

void
BCMATTACHFN(globals_deinit)(osl_t *osh)
{
#if !defined(DONGLEBUILD)
	if (((osl_pubinfo_t*)osh)->globals != NULL) {
		MFREE(osh, ((osl_pubinfo_t*)osh)->globals, sizeof(globals_t));
		((osl_pubinfo_t*)osh)->globals = NULL;
	}
#endif /* !DONGLEBUILD */
}
