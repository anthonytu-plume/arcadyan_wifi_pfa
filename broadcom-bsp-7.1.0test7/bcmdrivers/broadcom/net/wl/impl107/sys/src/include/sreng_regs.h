/*
 * SR engine core register definitions.
 *
 * $Id$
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 */

#ifndef	_SRENG_REGS_H
#define	_SRENG_REGS_H

#if !defined(_LANGUAGE_ASSEMBLY) && !defined(__ASSEMBLY__)

/* cpp contortions to concatenate w/arg prescan */
#ifndef PAD
#define	_PADLINE(line)	pad ## line
#define	_XSTR(line)	_PADLINE(line)
#define	PAD		_XSTR(__LINE__)
#endif	/* PAD */

typedef volatile struct {
	uint32 capability;		/* 0x0 */
	uint32 control_reg0;		/* 0x4 */
	uint32 control_reg1;		/* 0x8 */
	uint32 gpio_control_reg;	/* 0xc */
	uint32 status_reg0;		/* 0x10 */
	uint32 status_reg1;		/* 0x14 */
	uint32 PAD[2];			/* 0x18 - 0x1c */
	uint32 illegal_pgmCtr_reg;	/* 0x20 */
	uint32 illegal_cmd_reg0;	/* 0x24 */
	uint32 illegal_cmd_reg1;	/* 0x28 */
	uint32 status_reg2_add;		/* 0x2c */
	uint32 control_reg2;		/* 0x30 */
	uint32 PowerDomainInfo;		/* 0x34 */
	uint32 DataStartAddr0;		/* 0x38 */
	uint32 DataStartAddr1;		/* 0x3c */
	uint32 IntStatus;		/* 0x40 */
	uint32 IntMask;			/* 0x44 */
	uint32 ECCTableAccess;		/* 0x48 */
	uint32 SECcount;		/* 0x4c */
} srreg_t;

#endif /* !_LANGUAGE_ASSEMBLY && !__ASSEMBLY__ */

/* For control_reg0 register */
#define SR_CTRL0_SRENG_EN_MASK		0x1
#define SR_CTRL0_SRENG_EN_SHIFT		0
#define SR_CTRL0_CLK_EN			(0x1 << 1)
#define SR_CTRL0_RSRC_TRIG		(0xC << 2)
#define SR_CTRL0_WD_MEM_MIN_DIV		(0x1 << 6)
#define SR_CTRL0_INVERT_SR_CLK		(0x1 << 11)
#define SR_CTRL0_MEM_STBY_ALLOW		(0x1 << 16)
#define SR_CTRL0_ENABLE_SR_ILP		(0x1 << 17)
#define SR_CTRL0_ENABLE_SR_ALP		(0x1 << 18)
#define SR_CTRL0_ENABLE_SR_HT		(0x1 << 19)
#define SR_CTRL0_ALLOW_PIC		(0x3 << 20)
#define SR_CTRL0_EN_PMU_MEM_DISABLE	(0x1 << 30)

#endif /* _SRENG_REGS_H */
