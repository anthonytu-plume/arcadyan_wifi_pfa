/** \file bcm_dmi.h
 *
 * Direct Memory Interface (DMI) for AI-driven driver introspection.
 *
 * See https://confluence.broadcom.net/spaces/BCAWLAN/pages/1029648913/Direct+Memory+Interface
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
 * $Id: bcm_dmi.h$
 */

#ifndef _bcm_dmi_h_
#define _bcm_dmi_h_

#include <typedefs.h>
#include <siutils.h>

typedef struct dmi_info dmi_info_t;
struct bcmstrbuf;

int  dmi_init(osl_t *osh, si_t *sih);
void dmi_deinit(osl_t *osh);

int dmi_cmd(void *context, uint argc, char **argv, struct bcmstrbuf *buf);

#endif /* _bcm_dmi_h_ */
