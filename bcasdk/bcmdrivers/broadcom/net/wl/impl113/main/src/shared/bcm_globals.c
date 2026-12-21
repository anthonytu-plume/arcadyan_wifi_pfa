/** \file bcm_globals.c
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
 *   1. Add per-driver variables to the @ref globals_t data structure.
 *   2. Access the relevant instance of the @ref globals_t data structure through globals(osh)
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
 * $Id: bcm_globals.c 878235 2026-08-30 14:13:24Z $
 */

#include <typedefs.h>
#include <bcm_globals.h>
#include <bcm_build_manifest.h>

#if defined(DONGLEBUILD)

/* FD per-driver storage */
globals_t g_globals_instance = { 0 };

#endif /* DONGLEBUILD */

/**
 * Initialize per-driver variable storage.
 *
 * @param osh		Pointer to OS handle. This value is only used in NIC driver model.
 * @return		TRUE on success.
 */
bool
BCMATTACHFN(globals_init)(osl_t *osh)
{
	globals_t *globals_instance;

#if defined(DONGLEBUILD)
	/* Globals instance is stored as a global variable */
	globals_instance = &g_globals_instance;
	memset(globals_instance, 0, sizeof(globals_t));
#else /* DONGLEBUILD */
	ASSERT(osh != NULL);
	ASSERT(((osl_pubinfo_t*)osh)->globals == NULL);

	/* Globals instance is stored in the OSH */
	globals_instance = (globals_t*)MALLOCZ(osh, sizeof(globals_t));
	if (globals_instance == NULL) {
		ASSERT(FALSE);
		return FALSE;
	}
	((osl_pubinfo_t*)osh)->globals = globals_instance;
#endif /* DONGLEBUILD */

	/* Initialize common fields */
	globals_instance->id.magic = GLOBALS_MAGIC_VALUE;
	globals_instance->id.version = GLOBALS_HEADER_VERSION;
	globals_instance->id.size = sizeof(globals_t);
	globals_instance->id.build_manifest = bcm_build_manifest_get_full();

	return TRUE;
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
