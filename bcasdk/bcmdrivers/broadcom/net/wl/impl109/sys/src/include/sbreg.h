/*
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
 * $Id: $
 */

#ifndef _bcmsecw_h_
#define _bcmsecw_h_

#include <typedefs.h>

typedef struct sbreg {
	int func;
	int offset;
	int value;
} sbreg_t;

/* Common msglevel constants */
#define SBH_ERROR_VAL		0x0001	/* Error */
#define SBH_TRACE_VAL		0x0002	/* Trace */
#define SBH_INFO_VAL		0x0004	/* Info */
#define SBH_DEBUG_VAL		0x0008	/* Debug */
#define SBH_DATA_VAL		0x0010	/* Data */
#define SBH_CTRL_VAL		0x0020	/* Control Regs */
#define SBH_LOG_VAL		0x0040	/* Enable bcmlog */
#define SBH_DMA_VAL		0x0080	/* DMA */

#endif /* _bcmsecw_h_ */
