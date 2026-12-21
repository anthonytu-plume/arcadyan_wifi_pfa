/*
 * Definitions for standalone diagnostics.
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
 * $Id: standdiags.h 872949 2026-05-21 17:39:59Z $
 */

/* cpp contortions to concatenate w/arg prescan */
#ifndef PAD
#define	_PADLINE(line)	pad ## line
#define	_XSTR(line)	_PADLINE(line)
#define	PAD		_XSTR(__LINE__)
#endif	/* PAD */

typedef struct {
	/*
	 * The arm "status" area:
	 *
	 * 0x0000f00	cpsr		spsr		CP15:idcode	CP15:ctrl
	 * 0x0000f10	CP15:auxctrl	CP15:cpacc	watermark	clock
	 * 0x0000f20	CP15:pid	CP15:cachetype	resetlog	freetimer
	 * 0x0000f30	CP15:TCMstat	CP15:MPU/TLBtype CP15:procf0	CP15:procf1
	 * 0x0000f40	CP15:debugf0	CP15:auxf0	CP15:mmf0	CP15:mmf1
	 * 0x0000f50	CP15:mmf2	CP15:mmf3	CP15:isf0	CP15:isf1
	 * 0x0000f60	CP15:isf2	CP15:isf3	CP15:isf4	CP15:isf5
	 *
	 * The "trap" area:
	 *
	 * 0x0000f80	r0		r1		r2		r3
	 * 0x0000f90	r4		r5		r6		r7
	 * 0x0000fa0	r8		r9		r10		r11
	 * 0x0000fb0	r12		r13		r14		r15(pc)
	 * 0x0000fc0	cpsr		spsr		sr13		sr14
	 */

	uint32	cpsr;
	uint32	spsr;
	uint32	idcode;
	uint32	ctrl;
	uint32	auxctrl;
	uint32	cpacc;
	uint32	wm;
	uint32	clk;
	uint32	pid;
	uint32	cachetype;
	uint32	resetlog;
	uint32	freetimer;
	uint32	TCMstat;
	uint32	MPUtype;
	uint32	procf0;
	uint32	procf1;
	uint32	debugf0;
	uint32	auxf0;
	uint32	mmf0;
	uint32	mmf1;
	uint32	mmf2;
	uint32	mmf3;
	uint32	isf0;
	uint32	isf1;
	uint32	isf2;
	uint32	isf3;
	uint32	isf4;
	uint32	isf5;
	uint32	PAD[4];
	uint32	r0;
	uint32	r1;
	uint32	r2;
	uint32	r3;
	uint32	r4;
	uint32	r5;
	uint32	r6;
	uint32	r7;
	uint32	r8;
	uint32	r9;
	uint32	r10;
	uint32	r11;
	uint32	r12;
	uint32	r13;
	uint32	r14;
	uint32	r15;
	uint32	tr_cpsr;
	uint32	tr_spsr;
	uint32	sr13;
	uint32	sr14;
} statarea_t;

#define	stat_off	0x4000

#define	swaptest_off	0xe00
