/** \file bcm_intr_control.h
 *
 * Interrupt source control.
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
 * $Id: bcm_intr_control.h 879475 2026-09-23 17:15:14Z $
 */

#ifndef _bcm_intr_control_h_
#define _bcm_intr_control_h_

/*
 * Interrupt source categories for device-side posture management.
 *
 * When integrating a new hardware core or interrupt source into the driver:
 * 1. Assign the core's interrupts to an existing category or allocate a new bit in intr_source_t.
 * 2. Implement or update the module's [module]_intr_control() function to synchronize with
 *    globals(osh)->intr_posture and update physical intmask registers.
 * 3. Update the top-level device-side interrupt control function (@ref intr_control in wlc_intr.c)
 *    and host-side interrupt management (@ref wl_irq_request, @ref wl_irq_free, and host-side
 *    disable in wl_linux.c) to integrate the new core's interrupt posture and physical IRQ lines.
 */
typedef enum
{
	INTR_SOURCE_MAC		= 0x01,		/* MAC interrupts */
	INTR_SOURCE_MLC_DP	= 0x02,		/* MLC Datapath (DP) interrupts */
	INTR_SOURCE_MLC_IRC	= 0x04,		/* MLC Inter Radio Communication (IRC) interrupts */
	INTR_SOURCE_ALL		= 0xff
} intr_source_t;

#define intr_source_enable(osh, source, enable)				\
	if (enable) { globals(osh)->intr_posture |= (source); }		\
	else { globals(osh)->intr_posture &= ~(source); }
#define intr_source_get_enabled(osh)					\
	(globals(osh)->intr_posture)
#define intr_source_is_enabled(osh, source)				\
	((intr_source_get_enabled(osh) & (source)) == (source))

#endif /* _bcm_intr_control_h_ */
