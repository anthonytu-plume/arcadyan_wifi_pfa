/*
 * HND Run Time Environment for standalone ARM programs.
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
 * $Id: arminc.h 877842 2026-08-24 10:32:23Z $
 */

#ifndef	_ARMINC_H
#define _ARMINC_H

/* ARM defines */

#ifdef	_LANGUAGE_ASSEMBLY

/*
 * LEAF - declare leaf routine
 */
#define LEAF(function)				\
		.section .text.function, "ax";	\
		.global	function;		\
		.func	function;		\
function:

#define THUMBLEAF(function)			\
		.section .text.function, "ax";	\
		.global	function;		\
		.func	function;		\
		.thumb;				\
		.thumb_func;			\
function:

/* Routine begin/end macro */
#if defined(__thumb__)
#define FUNC(x)		THUMBLEAF(x)
#else
#define FUNC(x)		LEAF(x)
#endif	/* __thumb__ */

/*
 * END - mark end of function
 */
#define END(function)				\
		.ltorg;				\
		.endfunc;			\
		.size	function, . - function

#define	DW(var, val)			\
	.global	var;			\
	.type	var, %object;		\
	.size	var, 4;			\
	.align	2;			\
var:	.word	val

#define _ULCAST_

#else

/*
 * The following macros are especially useful for __asm__
 * inline assembler.
 */
#ifndef __STR
#define __STR(x) #x
#endif
#ifndef STR
#define STR(x) __STR(x)
#endif

#define _ULCAST_ (unsigned long)

#endif	/* _LANGUAGE_ASSEMBLY */

/* Common definitions to CA7/CA9 */
/* CPU part number */
#define	CORTEX_ID_MASK	0x0000fff0
#define	CORTEX_ID_A9	0x0000c090
#define	CORTEX_ID_A7	0x0000c070

/* Fields in cpsr */
#define	PS_USR		0x00000010		/* Mode: User */
#define	PS_FIQ		0x00000011		/* Mode: FIQ */
#define	PS_IRQ		0x00000012		/* Mode: IRQ */
#define	PS_SVC		0x00000013		/* Mode: Supervisor */
#define	PS_ABT		0x00000017		/* Mode: Abort */
#define	PS_UND		0x0000001b		/* Mode: Undefined */
#define	PS_SYS		0x0000001f		/* Mode: System */
#define	PS_MM		0x0000001f		/* Mode bits mask */
#define	PS_T		0x00000020		/* Thumb mode */
#define	PS_F		0x00000040		/* FIQ disable */
#define	PS_I		0x00000080		/* IRQ disable */
#define	PS_A		0x00000100		/* Imprecise abort */
#define	PS_E		0x00000200		/* Endianess */
#define	PS_IT72		0x0000fc00		/* IT[7:2] */
#define	PS_GE		0x000f0000		/* IT[7:2] */
#define	PS_J		0x01000000		/* Java state */
#define	PS_IT10		0x06000000		/* IT[1:0] */
#define	PS_Q		0x08000000		/* Sticky overflow */
#define	PS_V		0x10000000		/* Overflow cc */
#define	PS_C		0x20000000		/* Carry cc */
#define	PS_Z		0x40000000		/* Zero cc */
#define	PS_N		0x80000000		/* Negative cc */

/* Trap types */
#define	TR_RST		0			/* Reset trap */
#define	TR_UND		1			/* Indefined instruction trap */
#define	TR_SWI		2			/* Software intrrupt */
#define	TR_IAB		3			/* Instruction fetch abort */
#define	TR_DAB		4			/* Data access abort */
#define	TR_BAD		5			/* Bad trap: Not used by ARM */
#define	TR_IRQ		6			/* Interrupt */
#define	TR_FIQ		7			/* Fast interrupt */

/* SDER: Secure Debug Enable register. [1]: SUNIDEN, [0]:SUIDEN */
#define SDER_SUNIDEN		0x00000002
#define SDER_SUIDEN		0x00000001

/* DBGDSCR: Debug Status and Control Register. [15]: monitor debug enable. */
#define DBGDSCR_MDBGEN		0x00008000

/* DBGWCR: Debug Watch Control register. */
#define DBGWCR_MASK_MASK	0x1f000000
#define DBGWCR_MASK_OFFSET	24
/* DBGWCR.BAS[12:5]: byte address select. */
#define DBGWCR_BAS_MASK		0x00001fe0
#define DBGWCR_BAS_OFFSET	5
#define DBGWCR_LSC_STT		0x00000010
#define DBGWCR_LSC_LDT		0x00000008
#define DBGWCR_PAC_PL1		0x00000004
#define DBGWCR_PAC_UNP		0x00000002
#define DBGWCR_E		0x00000001
/* DFSR.FAULT_STATUS[10, 3:0] */
#define DFSR_FS_MASK		0x0000040f
#define DFSR_FS_DBG_EVENT	0x00000002

#ifdef BCMDBG_ARMRST
#define	TR_ARMRST	0xF			/* Debug facility to trap Arm reset */
#endif

/* used to fill an overlay region with nop's */
#define NOP_UINT32	0x46c046c0

#define	mrc(cp, a, b, n)						\
({									\
	int __res;							\
	__asm__ __volatile__("\tmrc\tp"STR(cp)", 0, %0, c"STR(a)", c"STR(b)", "STR(n) \
				:"=r" (__res));				\
	__res;								\
})

/*
 * Memory segments (32bit kernel mode addresses)
 */
#define PHYSADDR_MASK	0xffffffff

/*
 * Map an address to a certain kernel segment
 */
#undef PHYSADDR
#define PHYSADDR(a)	(_ULCAST_(a) & PHYSADDR_MASK)

/* Pieces of a CPU Id */
#define CID_IMPL	0xff000000		/* Implementor: 0x41 for ARM Ltd. */
#define CID_VARIANT	0x00f00000
#define CID_ARCH	0x000f0000
#define CID_PART	0x0000fff0
#define CID_REV		0x0000000f
#define CID_MASK	(CID_IMPL | CID_ARCH | CID_PART)

#endif	/* _ARMINC_H */
