/*
 * OOBR (OOB router) register layout: global capability/status and per-core blocks.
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
 * <<Broadcom-WL-IPTag/Dual:>>
 * $Id: $
 */

#ifndef _oobr_regs_h_
#define _oobr_regs_h_

#include <bcmutils.h>

/*
 * Number of 32-bit CoreNSourceSel / CoreNDestSel registers per core (array dimension).
 * Must precede struct definitions.
 */
#define OOBR_NUM_INTR_SEL_REGS			4

/*
 * DMP wrapper / discovery registers.
 * Full 4-word layout only exists in the OOBR per-core block (oobr_core_reg_t::dmp).
 */
typedef struct dmp_reg {
	uint32 coreinfo;				/* 0x00: core info */
	uint32 iface_cfg;				/* 0x04: interface config */
	uint32 dmpctrl;					/* 0x08: DMP wrapper control */
	uint32 dmpstatus;				/* 0x0c: DMP wrapper status */
} dmp_reg_t;

/*
 * Compact DMP wrapper / discovery registers.
 * EROM1/EROM2 core discovery entries pack just these two words per core.
 */
typedef struct dmp_reg_min {
	uint32 coreinfo;				/* 0x00: core info */
	uint32 iface_cfg;				/* 0x04: interface config */
} dmp_reg_min_t;

/*
 * One core's OOBR registers: interrupt routing, power/clock control, and DMP wrapper.
 * Each core occupies 0x80 bytes (OOBR_CORE_REG_STRIDE).
 */
typedef volatile struct oobr_core_reg {
	uint32 sourcesel[OOBR_NUM_INTR_SEL_REGS];	/* 0x00-0x0c: CoreNSourceSel[0-3] */
	uint32 destsel[OOBR_NUM_INTR_SEL_REGS];		/* 0x10-0x1c: CoreNDestSel[0-3] */
	uint32 reserved[4];				/* 0x20-0x2c */
	uint32 clkpwrreq;				/* 0x30: clock/power request */
	uint32 extrsrcreq;				/* 0x34: external resource request */
	uint32 config;					/* 0x38: core config (port routing) */
	uint32 reserved_0x3c;				/* 0x3c */
	dmp_reg_t dmp;					/* 0x40-0x4c: DMP wrapper registers */
	uint32 reserved_0x50[12];			/* 0x50-0x7c */
} oobr_core_reg_t;

/*
 * Global OOBR register layout: capability registers, interrupt status, top-level routing,
 * followed by per-core blocks starting at 0x100.
 *
 * core_reg[1] is the trailing fixed array idiom (not C99 flexible array): sizeof(oobr_reg_t)
 * includes the first per-core block at 0x100; additional cores repeat every
 * OOBR_CORE_REG_STRIDE (see OOBR_WA_CORE_REG). Do not change this to core_reg[]: a FAM would
 * exclude that storage from sizeof(oobr_reg_t) and would not match the fixed MMIO map.
 */
typedef volatile struct oobr_reg {
	uint32 capability;			/* 0x00: core count, interrupt capabilities */
	uint32 capability2;			/* 0x04: HWA presence, extended capabilities */
	uint32 reserved[2];			/* 0x08-0x0c */
	uint32 intstatus[4];			/* 0x10-0x1c: interrupt status registers */
	uint32 reserved1[4];			/* 0x20-0x2c */
	uint32 topintdestsel[4];		/* 0x30-0x3c: top-level interrupt destination */
	uint32 topextrsrcmap[4];		/* 0x40-0x4c: top external resource mapping */
	uint32 reserved2[44];			/* 0x50-0xfc */
	oobr_core_reg_t core_reg[1];		/* 0x100: first core; +N*OOBR_CORE_REG_STRIDE */
} oobr_reg_t;

/* layout and addressing: oobr_reg_t::core_reg[N], stride matches oobr_core_reg_t size */
#define OOBR_CORE_REG0_OFF			0x100
#define OOBR_CORE_REG_STRIDE			0x80

#define OOBR_WA_CORE_REG(_coreidx, _field) \
	(OOBR_CORE_REG0_OFF + (unsigned)(_coreidx) * OOBR_CORE_REG_STRIDE + \
	 OFFSETOF(oobr_core_reg_t, _field))

/* capability @ 0x00 */
#define OOBR_CAP_CORECNT_SHIFT			0
#define OOBR_CAP_CORECNT_MASK			(0x1f << OOBR_CAP_CORECNT_SHIFT)
#define OOBR_CAP_CORECNT_MAX			(OOBR_CAP_CORECNT_MASK >> OOBR_CAP_CORECNT_SHIFT)
#define OOBR_CAP_MAX_INT2CORE_3_0_SHIFT		20
#define OOBR_CAP_MAX_INT2CORE_3_0_MASK		(0xf << OOBR_CAP_MAX_INT2CORE_3_0_SHIFT)
#define OOBR_CAP_MAX_INT2CORE_3_0_BITS		4

/* capability2 @ 0x04 */
#define OOBR_CAP2_MAX_INT2CORE_4_SHIFT		11
#define OOBR_CAP2_MAX_INT2CORE_4_MASK		(0x1 << OOBR_CAP2_MAX_INT2CORE_4_SHIFT)

/* sourcesel[]/destsel[] entry fields: interrupt number in low bits; OOBR_INVALID_PORT = no route */
#define OOBR_INTR_NUM_MASK			0x7F
#define OOBR_INTR_EN				0x80
#define OOBR_INVALID_PORT			0xFF

/*
 * Bit masks/shifts for oobr_core_reg_t::config (CoreNConfig): output port (intoutputs) and
 * input port fields.
 */
#define OOBR_CONFIG_OUTPUT_MASK			0x0000FF00
#define OOBR_CONFIG_OUTPUT_SHIFT		8
#define OOBR_CONFIG_INPUT_MASK			0x00FF0000
#define OOBR_CONFIG_INPUT_SHIFT			16

#endif /* _oobr_regs_h_ */
