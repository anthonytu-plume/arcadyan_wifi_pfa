/** \file bcm_build_manifest.h
 *
 * Build Manifest - Unique identification for firmware images and traces.
 *
 * When BCM_BUILD_MANIFEST is not set (e.g. DHD_HND / Veloce hnd.ko), this header provides stub
 * implementations so callers link without requiring the manifest implementation. Builds that
 * include bcm_build_manifest.c should define BCM_BUILD_MANIFEST=1 so the real implementation
 * is used.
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

#ifndef _bcm_build_manifest_h_
#define _bcm_build_manifest_h_

#include <typedefs.h>
#include <osl.h>

struct bcmstrbuf;

typedef const char* bcm_build_manifest_t;

#if defined(BCM_BUILD_MANIFEST)

void bcm_build_manifest_init(osl_t *osh);
void bcm_build_manifest_print_raw(struct bcmstrbuf *buf, const char *manifest,
	const char *prefix);

bcm_build_manifest_t bcm_build_manifest_get_minimal(void);
bcm_build_manifest_t bcm_build_manifest_get_full(void);

int bcm_manifest_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf);

#else /* BCM_BUILD_MANIFEST */

static void __attribute__((unused))
bcm_build_manifest_init(osl_t *osh)
{
	printf("Build Manifest feature is disabled\n");
}

static void __attribute__((unused))
bcm_build_manifest_print_raw(struct bcmstrbuf *buf, const char *manifest, const char *prefix)
{
}

static bcm_build_manifest_t __attribute__((unused))
bcm_build_manifest_get_minimal(void)
{
	return NULL;
}

static bcm_build_manifest_t __attribute__((unused))
bcm_build_manifest_get_full(void)
{
	return NULL;
}

static int __attribute__((unused))
bcm_manifest_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf)
{
	return 0;
}

#endif /* BCM_BUILD_MANIFEST */

#endif /* _bcm_build_manifest_h_ */
