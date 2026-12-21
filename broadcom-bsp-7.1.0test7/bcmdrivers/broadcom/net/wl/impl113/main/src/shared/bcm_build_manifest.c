/** \file bcm_build_manifest.c
 *
 * Build manifest infrastructure.
 *
 * See https://confluence.broadcom.net/spaces/BCAWLAN/pages/1066926874/Build+Manifest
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
 * $Id$
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <bcm_build_manifest.h>
#include <bcm_globals.h>
#include <bcm_cmd.h>

/* Include generated header for attribute defines (if available). */
#if defined __has_include
#if __has_include("bcm_build_manifest_gen.h")
#include <bcm_build_manifest_gen.h>
#endif /* __has_include */
#endif /* __has_include */

/*
 * Print function.
 *
 * When header is available, use the inline function from the generated header.
 * When header is missing, provide fallback implementation.
 *
 * Client code using attribute defines MUST use #if defined(BCM_BUILD_X) guards:
 *
 *     #if defined(BCM_BUILD_SVN_REVISION)
 *     printf("SVN: %u\n", BCM_BUILD_SVN_REVISION);
 *     #endif
 */
#ifndef BCM_BUILD_IMAGE_ID
#pragma message("INFO: Build Manifest generation failed")
static void
bcm_build_manifest_print_attributes(struct bcmstrbuf *buf)
{
	bcm_bprintf_ex(buf, "Build manifest:\n");
	bcm_bprintf_ex(buf, "  (not available)\n");
}
#endif /* !BCM_BUILD_IMAGE_ID */

/* External references to manifest data defined in bcm_build_manifest_embed.c */
extern const char g_build_manifest_full[];
extern const char g_build_manifest_minimal[];

/**
 * Get pointer to global build manifest string (MINIMAL profile).
 *
 * @return		Pointer to build manifest string.
 */
bcm_build_manifest_t
bcm_build_manifest_get_minimal(void)
{
	return g_build_manifest_minimal;
}

/**
 * Get pointer to global build manifest string (FULL profile).
 *
 * @return		Pointer to build manifest string.
 */
bcm_build_manifest_t
bcm_build_manifest_get_full(void)
{
	return g_build_manifest_full;
}

/**
 * Handle 'manifest' command.
 *
 * Displays the build manifest attributes followed by the raw manifest string.
 *
 * @param context	Pointer to context as specified when registering with @ref
 *			bcm_cmd_add_handler.
 * @param argc		Argument count passed to the command.
 * @param argv		Pointer to array of argument strings.
 * @param buf		Pointer to response buffer for command output.
 * @return		BCME_OK on success.
 */
int
bcm_manifest_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	bcm_build_manifest_print_attributes(buf);
	bcm_bprintf_ex(buf, "\nRaw manifest:\n");
	bcm_build_manifest_print_raw(buf, bcm_build_manifest_get_full(), "  ");

	return BCME_OK;
}

/**
 * Print raw build manifest in multi-line format to bcmstrbuf or console.
 *
 * Formats manifest as rectangular block with optional line prefix.
 * Each line is 60 characters wide (matching generated header format).
 *
 * @param buf		Pointer to output buffer, or NULL to print to console.
 * @param manifest	Pointer to manifest string (FULL or MINIMAL).
 * @param prefix	Pointer to string to prepend to each line (e.g., "# " for comments),
 *			or NULL.
 */
void
bcm_build_manifest_print_raw(struct bcmstrbuf *buf, const char *manifest, const char *prefix)
{
	const char *p = prefix ? prefix : "";
	size_t remaining;

	ASSERT(manifest);

	remaining = strlen(manifest);
	while (remaining > 0) {
		size_t chunk = MIN(60, remaining);
		if (buf) {
			bcm_bprintf(buf, "%s%.*s\n", p, (int)chunk, manifest);
		} else {
			printf("%s%.*s\n", p, (int)chunk, manifest);
		}
		manifest  += chunk;
		remaining -= chunk;
	}
}

/**
 * Initialize build manifest module and register command handler.
 *
 * Prints all build manifest attributes in a nicely formatted table,
 * then prints the full manifest for extraction by tools.
 *
 * @param osh		Pointer to OS handle.
 */
void
BCMATTACHFN(bcm_build_manifest_init)(osl_t *osh)
{
	bcm_cmd_add_handler(osh, "manifest", bcm_manifest_cmd, osh);

	bcm_build_manifest_print_attributes(NULL);
	bcm_build_manifest_print_raw(NULL, bcm_build_manifest_get_full(), "  ");
}
