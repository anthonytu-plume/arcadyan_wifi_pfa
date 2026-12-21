/*
 * Broadcom SiliconBackplane ARM definitions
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
 * $Id: sbhndarm.h 877842 2026-08-24 10:32:23Z $
 */

#ifndef	_sbhndarm_h_
#define	_sbhndarm_h_

#include <arminc.h>
#include <sbconfig.h>

/* register offsets */
#define	ARM7_CORECTL		0

/* bits in corecontrol */
#define	ACC_FORCED_RST		0x1
#define	ACC_SERRINT		0x2
#define	ACC_WFICLKSTOP		0x4
#define ACC_NOTSLEEPINGCLKREQ_SHIFT	24
#define ACC_FORCECLOCKRATIO	(1<<7)
#define ACC_CLOCKRATIO_SHIFT	(8)
#define ACC_CLOCKRATIO_MASK	(0xF00)
#define ACC_CLOCKMODE_SHIFT	(12)
#define ACC_CLOCKMODE_MASK	(0x7000)
#define ACC_NOTSLEEPCLKREQ0	3
#define ACC_NOTSLEEPCLKREQ1	18

#define ACC_CLOCKRATIO_1_TO_1	(0)
#define ACC_CLOCKRATIO_2_TO_1	(0x4)

#define ACC_CLOCKMODE_SAME	(0)	/**< BP and CPU clock are the same */
#define ACC_CLOCKMODE_ASYNC	(1)	/**< BP and CPU clock are asynchronous */
#define ACC_CLOCKMODE_SYNCH	(2)	/**< BP and CPU clock are synch, ratio 1:1 or 1:2 */

/* CA53 core control */
#define ARMCA53_CLOCKRATIO_SHIFT	(0)
#define ARMCA53_CLOCKRATIO_MASK		(0x3)

/* Request ALP on backplane bit 3 and 18 */
#define ACC_REQALP			((1<<ACC_NOTSLEEPCLKREQ0) | (1<<ACC_NOTSLEEPCLKREQ1))

/* arm resetlog */
#define SBRESETLOG		0x1
#define SERRORLOG		0x2

/* arm core-specific control flags */
#define	SICF_REMAP_MSK		0x001c
#define	SICF_REMAP_NONE		0
#define	SICF_REMAP_ROM		0x0004
#define	SIFC_REMAP_FLASH	0x0008

/* misc core-specific defines */
#if defined(__ARM_ARCH_7A__)

#if defined(CA7)
/* backplane related stuff */
#define ARM_CORE_ID		ARMCA7_CORE_ID
#define SI_ARM_ROM		SI_ARMCA7_ROM	/**< ROM backplane/system address */

#else
/* backplane related stuff */
#define ARM_CORE_ID		ARMCA9_CORE_ID	/* arm coreid */
#endif /* __ARM_ARCH_7A__ */

#elif defined(__ARM_ARCH_8A__)
#if defined(CA53)
/* backplane related stuff */
#define ARM_CORE_ID     ARMCA53_CORE_ID
#define SI_ARM_ROM      SI_ARMCA53_ROM   /**< ROM backplane/system address */
#else   /* !A53 */
#error "v8 but not A53"
#endif  /* !A53 */
#else	/* !__ARM_ARCH_8A__ */
#error Unrecognized ARM Architecture
#endif	/* !__ARM_ARCH_8A__ */

#ifndef _LANGUAGE_ASSEMBLY

/* cpp contortions to concatenate w/arg prescan */
#ifndef PAD
#define	_PADLINE(line)	pad ## line
#define	_XSTR(line)	_PADLINE(line)
#define	PAD		_XSTR(__LINE__)
#endif	/* PAD */

#if defined(__ARM_ARCH_7A__)
/* cortex-A7 */
typedef volatile struct {
	uint32	corecontrol;	/* 0x0 */
	uint32	corecapabilities; /* 0x4 */
	uint32	corestatus;	/* 0x8 */
	uint32	tracecontrol;	/* 0xc */
	uint32	PAD[8];
	uint32	gpioselect;	/* 0x30 */
	uint32	gpioenable;	/* 0x34 */
	uint32	PAD[106];
	uint32	clk_ctl_st;	/* 0x1e0 */
	uint32  PAD[1];
	uint32  powerctl;	/* 0x1e8 */
} ca7regs_t;
#define ARMREG(regs, reg)	(&((ca7regs_t *)regs)->reg)
#endif	/* __ARM_ARCH_7A__ */

#if defined(__ARM_ARCH_8A__) && defined(CA53)
/* cortex-A53 */
typedef volatile struct {
	uint32	corecontrol;	/* 0x0 */
	uint32	corecapabilities; /* 0x4 */
	uint32	cpuconfig;	/* 0x8 */
	uint32	corestatus;	/* 0xc */
	uint32	dapcontrol;	/* 0x10 */
	uint32	cciconfig;	/* 0x14 */
	uint32	gpioselect;	/* 0x18 */
	uint32	gpioenable;	/* 0x1c */
	uint32	PAD[56];
	uint32  workaroundreg;  /* 0x100 */
	uint32  PAD[55];
	uint32	clk_ctl_st;	/* 0x1e0 */
	uint32  PAD[1];
	uint32  powerctl;	/* 0x1e8 */
} ca53regs_t;
#define ARMREG(regs, reg)	(&((ca53regs_t *)regs)->reg)
#endif	/* __ARM_ARCH_8A__ && CA53 */

#endif	/* _LANGUAGE_ASSEMBLY */

#endif	/* _sbhndarm_h_ */
