/*
 * D11reglist for Broadcom 802.11abgn
 * Networking Adapter Device Drivers.
 *
 * FILE-CSTYLED
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: d11reglist.c 880942 2026-10-21 18:37:33Z $
 */

#include "wlc_cfg.h"
#include <typedefs.h>
#include <bcmdefs.h>
#include "d11reglist.h"

#if !defined(WL_MACDBG) && defined(DONGLEBUILD) && defined(WLC_HOSTPMAC)
/* The selected MAC lists are only used and needed at attach time */
#define MACLISTDATA BCMATTACHDATA
#else
#define MACLISTDATA
#endif /* !WL_MACDBG && DONGLEBUILD && WLC_HOSTPMAC */

#ifndef ARRAYSIZE
	/** Number of elements in given array */
	#define ARRAYSIZE(x) (unsigned)(sizeof(x)/sizeof(x[0]))
#endif

#ifndef WLC_MINMACLIST

CONST d11regs_list_t MACLISTDATA(d11regs134)[] = {
	{D11REG_TYPE_IHR32, 0x154, 0, 0, 64},
	{D11REG_TYPE_IHR32, 0x158, 0, 0, 64},
	{D11REG_TYPE_IHR32, 0x1d0, 0, 0, 16},
	{D11REG_TYPE_SCR, 0, 0, 1, 128},
	{D11REG_TYPE_IHR16, 0x64a, 0x15, 2, 0},
	{D11REG_TYPE_IHR16, 0x64c, 0x5, 2, 0},
	{D11REG_TYPE_IHR32, 0x0, 0xff2ffff4, 4, 0},
	{D11REG_TYPE_IHR32, 0x80, 0xdfffff3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x100, 0x0cf00f03, 4, 0},
	{D11REG_TYPE_IHR32, 0x180, 0xd7ffa77f, 4, 0},
	{D11REG_TYPE_IHR32, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x280, 0x003f3c3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x300, 0x18000000, 4, 0},
	{D11REG_TYPE_IHR32, 0x380, 0x00040007, 4, 0},
	{D11REG_TYPE_IHR16, 0x400, 0xfffffffe, 2, 0},
	{D11REG_TYPE_IHR16, 0x440, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x480, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x4c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x500, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x540, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x580, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x5c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x600, 0x01f3ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x640, 0x001fffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x680, 0x87ff7fff, 2, 0},
	{D11REG_TYPE_IHR16, 0x6c0, 0x003fffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x700, 0xffbfffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x740, 0xfc219e07, 2, 0},
	{D11REG_TYPE_IHR16, 0x780, 0xff01ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x7c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x800, 0x7fffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x840, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x880, 0xfffff01f, 2, 0},
	{D11REG_TYPE_IHR16, 0x8c0, 0x0001ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x900, 0xf9ffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x940, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x980, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x9c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xac0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xbc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xcc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd80, 0xfff3fff3, 2, 0},
	{D11REG_TYPE_IHR16, 0xdc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe80, 0x00037fff, 2, 0},
	{D11REG_TYPE_IHR16, 0xec0, 0x07ffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xf00, 0x000003ff, 2, 0},
	{D11REG_TYPE_IHR16, 0xf40, 0x00000000, 2, 0},
	{D11REG_TYPE_IHR16, 0xfc0, 0x0000000c, 2, 0},
	{D11REG_TYPE_IHR16, 0x1000, 0x07fbffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1040, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1180, 0xffefffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x11c0, 0x0000fffc, 2, 0},
	{D11REG_TYPE_IHR16, 0x1200, 0xe7ffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1240, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1280, 0xffff0000, 2, 0},
	{D11REG_TYPE_IHR16, 0x12c0, 0x7fff7fff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1300, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1340, 0x0000ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1380, 0xff03ff00, 2, 0},
	{D11REG_TYPE_IHR16, 0x13C0, 0x00000f0f, 2, 0},
	{D11REG_TYPE_IHR16, 0x13e0, 0x0000000f, 2, 0},
	{D11REG_TYPE_IHR16, 0x1480, 0xe005f7df, 2, 0},
	{D11REG_TYPE_IHR16, 0x14c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1500, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1540, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1600, 0x0000ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x16a0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x16e0, 0x00000fff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1700, 0x01ffffff, 2, 0}, // gpl_
	{D11REG_TYPE_IHR16, 0x1780, 0x0000f839, 2, 0},
	{D11REG_TYPE_IHR16, 0x17b0, 0x03ffff18, 2, 0},
	{D11REG_TYPE_SHM, 0, 0, 2, 24576}
};
CONST uint BCMATTACHDATA(d11regs134sz) = ARRAYSIZE(d11regs134);

CONST d11regs_list_t MACLISTDATA(d11regs141)[] = {
	{D11REG_TYPE_IHR32, 0x154, 0, 0, 64},
	{D11REG_TYPE_IHR32, 0x158, 0, 0, 64},
	{D11REG_TYPE_IHR32, 0x1d0, 0, 0, 16},
	{D11REG_TYPE_SCR, 0, 0, 1, 128},
	{D11REG_TYPE_IHR16, 0x64a, 0x15, 2, 0},
	{D11REG_TYPE_IHR16, 0x64c, 0x5, 2, 0},
	{D11REG_TYPE_IHR32, 0x0, 0xffaffff4, 4, 0},
	{D11REG_TYPE_IHR32, 0x80, 0xdfffff3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x100, 0x7ff00f03, 4, 0},
	{D11REG_TYPE_IHR32, 0x180, 0xd7ffa77f, 4, 0},
	{D11REG_TYPE_IHR32, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x280, 0x003fff3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x300, 0x18000000, 4, 0},
	{D11REG_TYPE_IHR32, 0x380, 0x00040007, 4, 0},
	{D11REG_TYPE_IHR16, 0x400, 0xfffffffe, 2, 0},
	{D11REG_TYPE_IHR16, 0x440, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x480, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x4c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x500, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x540, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x580, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x5c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x600, 0x01f3ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x640, 0x001fffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x680, 0xf7ff7fff, 2, 0},
	{D11REG_TYPE_IHR16, 0x6c0, 0x007fffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x700, 0xffbfffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x740, 0xfc219e07, 2, 0},
	{D11REG_TYPE_IHR16, 0x780, 0xff01ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x7c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x800, 0x7fffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x840, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x880, 0xfffffc1f, 2, 0},
	{D11REG_TYPE_IHR16, 0x8c0, 0x01f1ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x900, 0xf9ffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x940, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x980, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x9c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xac0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xbc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xcc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd80, 0xfff3fff3, 2, 0},
	{D11REG_TYPE_IHR16, 0xdc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe80, 0x00037fff, 2, 0},
	{D11REG_TYPE_IHR16, 0xec0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xf00, 0x000003ff, 2, 0},
	{D11REG_TYPE_IHR16, 0xf40, 0x7f000000, 2, 0},
	{D11REG_TYPE_IHR16, 0xfc0, 0x0000000c, 2, 0},
	{D11REG_TYPE_IHR16, 0x1000, 0x07fbffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1040, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1180, 0xffefffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x11c0, 0x0000fffc, 2, 0},
	{D11REG_TYPE_IHR16, 0x1200, 0xe7ffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1240, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1280, 0xfffc0000, 2, 0},
	{D11REG_TYPE_IHR16, 0x12c0, 0x63ff7fff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1300, 0xfffbffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1340, 0x0000ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1380, 0xffafff00, 2, 0},
	{D11REG_TYPE_IHR16, 0x13C0, 0x000f8f0f, 2, 0},
	{D11REG_TYPE_IHR16, 0x1480, 0xf9f9f7df, 2, 0},
	{D11REG_TYPE_IHR16, 0x14c0, 0xbf7dffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1500, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1540, 0xffff77ff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1580, 0x80000000, 2, 0},
	{D11REG_TYPE_IHR16, 0x1600, 0x8888ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1640, 0x0000fffc, 2, 0},
	{D11REG_TYPE_IHR16, 0x16a0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x16e0, 0x00000fff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1700, 0x01ffffff, 2, 0}, // gpl_
	{D11REG_TYPE_IHR16, 0x1780, 0x1800f839, 2, 0},
	{D11REG_TYPE_IHR16, 0x17c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1800, 0xffffffff, 2, 0}, // rxe
	{D11REG_TYPE_IHR16, 0x1840, 0xffeffcff, 2, 0}, // rxe
	{D11REG_TYPE_IHR16, 0x1900, 0x7f7f7f7f, 2, 0}, // psmr_txsdma_
	{D11REG_TYPE_IHR16, 0x1940, 0x7f7f7f7f, 2, 0}, // psmr_txsdma_
	{D11REG_TYPE_IHR16, 0x1980, 0x00007fff, 2, 0}, // psmr_txsdma_
	{D11REG_TYPE_IHR16, 0x1a80, 0x000fffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1b80, 0x0000001f, 2, 0}, // rxe
	{D11REG_TYPE_IHR16, 0x1bc0, 0x007f0000, 2, 0},
	{D11REG_TYPE_IHR16, 0x1c00, 0xffffffff, 2, 0}, // wcm_
	{D11REG_TYPE_IHR16, 0x1c40, 0x000081ff, 2, 0}, // wcm_
	{D11REG_TYPE_IHR16, 0x1c80, 0xffff7777, 2, 0}, // fp_
	{D11REG_TYPE_IHR16, 0x1d00, 0x07ff07ff, 2, 0},
	{D11REG_TYPE_SHM, 0, 0, 2, 24576}
};
CONST uint BCMATTACHDATA(d11regs141sz) = ARRAYSIZE(d11regs141);

/*
 * d11regs155: IHR dump list for 6712 (rev 155/156, MAC1B, 8 users, 38 queues).
 * Based on d11regs141 (6718A0, 16 users, 70 queues) with AQM bitmaps corrected
 * for MAC1B hardware.  Hardware-verified absent registers:
 *
 * 0x1480 block (0xf9f9f7df -> 0xe000f3cf):
 *   bit  4 (0x1488)  cleared
 *   bit 10 (0x1494)  cleared
 *   bit 16 (0x14a0)  cleared
 *   bits 19-24 (0x14a6-0x14b0) cleared: 16U/70Q-only
 *   bits 27-28 (0x14b6-0x14b8) cleared: 16U/70Q-only
 *
 * 0x14c0 block (0xbf7dffff -> 0x3f3cffff):
 *   bit 16 (0x14e0)  cleared
 *   bit 22 (0x14ec)  cleared
 *   bit 31 (0x14fe)  cleared
 *
 * 0x1d00 block (0x07ff07ff -> 0x07ff0739):
 *   bit 1 (0x1d02)  cleared: returns 0xffff, absent in d11regsoffs.c
 *   bit 2 (0x1d04)  cleared: returns 0xffff, absent in d11regsoffs.c
 *   bit 6 (0x1d0c)  cleared: returns 0xffff, absent in d11regsoffs.c
 *   bit 7 (0x1d0e)  cleared: returns 0xffff, absent in d11regsoffs.c
 */
CONST d11regs_list_t MACLISTDATA(d11regs155)[] = {
	{D11REG_TYPE_IHR32, 0x154, 0, 0, 64},
	{D11REG_TYPE_IHR32, 0x158, 0, 0, 64},
	{D11REG_TYPE_IHR32, 0x1d0, 0, 0, 16},
	{D11REG_TYPE_SCR, 0, 0, 1, 128},
	{D11REG_TYPE_IHR16, 0x64a, 0x15, 2, 0},
	{D11REG_TYPE_IHR16, 0x64c, 0x5, 2, 0},
	{D11REG_TYPE_IHR32, 0x0, 0xffaffff4, 4, 0},
	{D11REG_TYPE_IHR32, 0x80, 0xdfffff3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x100, 0x7ff00f03, 4, 0},
	{D11REG_TYPE_IHR32, 0x180, 0xd7ffa77f, 4, 0},
	{D11REG_TYPE_IHR32, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x280, 0x003fff3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x300, 0x18000000, 4, 0},
	{D11REG_TYPE_IHR32, 0x380, 0x00040007, 4, 0},
	{D11REG_TYPE_IHR16, 0x400, 0xfffffffe, 2, 0},
	{D11REG_TYPE_IHR16, 0x440, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x480, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x4c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x500, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x540, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x580, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x5c0, 0xffffffff, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bit 16(0x0620) */
	{D11REG_TYPE_IHR16, 0x600, 0x01f2ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x640, 0x001fffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x680, 0xf7ff7fff, 2, 0},
	/* 0x6c0: bits 16(0x6e0), 17(0x6e2) absent from d11regsoffs.c for rev155 */
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bits 6(0x06cc), 15(0x06de), 18(0x06e4), 21(0x06ea) */
	{D11REG_TYPE_IHR16, 0x6c0, 0x00587fbf, 2, 0},
	{D11REG_TYPE_IHR16, 0x700, 0xffbfffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x740, 0xfc219e07, 2, 0},
	{D11REG_TYPE_IHR16, 0x780, 0xff01ffff, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bit 16(0x07e0) */
	{D11REG_TYPE_IHR16, 0x7c0, 0xfffeffff, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bit 28(0x0838) */
	{D11REG_TYPE_IHR16, 0x800, 0x6fffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x840, 0xffffffff, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bit 10(0x0894) */
	{D11REG_TYPE_IHR16, 0x880, 0xfffff81f, 2, 0},
	{D11REG_TYPE_IHR16, 0x8c0, 0x01f1ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x900, 0xf9ffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x940, 0xffffffff, 2, 0},
	/* 0x980 block (0x980-0x9be): all 32 addresses absent from d11regsoffs.c for rev155 */
	{D11REG_TYPE_IHR16, 0x9c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xa80, 0xffffffff, 2, 0},
	/* 0xac0: bits 4(0xac8), 5(0xaca) absent from d11regsoffs.c for rev155 */
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bits 3(0x0ac6), 6(0x0acc) */
	{D11REG_TYPE_IHR16, 0xac0, 0xffffff87, 2, 0},
	{D11REG_TYPE_IHR16, 0xb00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xb80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xbc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xc80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xcc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xd40, 0xffffffff, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bit 30(0x0dbc) */
	{D11REG_TYPE_IHR16, 0xd80, 0xbff3fff3, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bits 10(0x0dd4), 17(0x0de2) */
	{D11REG_TYPE_IHR16, 0xdc0, 0xfffdfbff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xe80, 0x00037fff, 2, 0},
	{D11REG_TYPE_IHR16, 0xec0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0xf00, 0x000003ff, 2, 0},
	{D11REG_TYPE_IHR16, 0xf40, 0x7f000000, 2, 0},
	{D11REG_TYPE_IHR16, 0xfc0, 0x0000000c, 2, 0},
	{D11REG_TYPE_IHR16, 0x1000, 0x07fbffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1040, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1180, 0xffefffff, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bits 13(0x11da), 14(0x11dc) */
	{D11REG_TYPE_IHR16, 0x11c0, 0x00009ffc, 2, 0},
	{D11REG_TYPE_IHR16, 0x1200, 0xe7ffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1240, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1280, 0xfffc0000, 2, 0},
	{D11REG_TYPE_IHR16, 0x12c0, 0x63ff7fff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1300, 0xfffbffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1340, 0x0000ffff, 2, 0},
	/* Cat3 absent (0xffff in dump, not in d11regsoffs rev155): bit 24(0x13b0) */
	{D11REG_TYPE_IHR16, 0x1380, 0xfeafff00, 2, 0},
	{D11REG_TYPE_IHR16, 0x13C0, 0x000f8f0f, 2, 0},
	{D11REG_TYPE_IHR16, 0x1480, 0xe000f3cf, 2, 0}, /* AQM: 6712 MAC1B corrections */
	{D11REG_TYPE_IHR16, 0x14c0, 0x3f3cffff, 2, 0}, /* AQM: 6712 MAC1B corrections */
	{D11REG_TYPE_IHR16, 0x1500, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1540, 0xffff77ff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1580, 0x80000000, 2, 0},
	{D11REG_TYPE_IHR16, 0x1600, 0x8888ffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1640, 0x0000fffc, 2, 0},
	{D11REG_TYPE_IHR16, 0x16a0, 0xffffffff, 2, 0},
	/* 0x16e0: bits 8(0x16f0), 9(0x16f2) absent from d11regsoffs.c for rev155 */
	{D11REG_TYPE_IHR16, 0x16e0, 0x00000cff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1700, 0x01ffffff, 2, 0}, // gpl_
	{D11REG_TYPE_IHR16, 0x1780, 0x1800f839, 2, 0},
	{D11REG_TYPE_IHR16, 0x17c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1800, 0xffffffff, 2, 0}, // rxe
	{D11REG_TYPE_IHR16, 0x1840, 0xffeffcff, 2, 0}, // rxe
	{D11REG_TYPE_IHR16, 0x1900, 0x7f7f7f7f, 2, 0}, // psmr_txsdma_
	{D11REG_TYPE_IHR16, 0x1940, 0x7f7f7f7f, 2, 0}, // psmr_txsdma_
	{D11REG_TYPE_IHR16, 0x1980, 0x00007fff, 2, 0}, // psmr_txsdma_
	{D11REG_TYPE_IHR16, 0x1a80, 0x000fffff, 2, 0},
	{D11REG_TYPE_IHR16, 0x1b80, 0x0000001f, 2, 0}, // rxe
	{D11REG_TYPE_IHR16, 0x1bc0, 0x007f0000, 2, 0},
	{D11REG_TYPE_IHR16, 0x1c00, 0xffffffff, 2, 0}, // wcm_
	{D11REG_TYPE_IHR16, 0x1c40, 0x000081ff, 2, 0}, // wcm_
	/* 0x1c80: bits 22(0x1cac), 23(0x1cae) absent from d11regsoffs.c for rev155 */
	{D11REG_TYPE_IHR16, 0x1c80, 0xff3f7777, 2, 0}, /* fp_ */
	/* 0x1d00 block: bits 1(0x1d02), 2(0x1d04), 6(0x1d0c), 7(0x1d0e) cleared;
	 * those four addresses return 0xffff on 6712 and are absent from
	 * d11regsoffs.c for all revisions in this range.
	 */
	{D11REG_TYPE_IHR16, 0x1d00, 0x07ff0739, 2, 0},
	/*
	 * SHM dump for 6712 (MAC1B, 8 users, 38 queues): split at confirmed hardware gaps.
	 *
	 * The boundaries below were originally derived (2026-08-05) against an older
	 * ucode build; usym_mu_155.tgz built 2026-09-22 shows every M_* symbol from
	 * M_TXMUBAR_BLK onward has since shifted (non-uniformly - new SHM variables
	 * were inserted between blocks), so all absolute addresses were recomputed
	 * against the current build's D11REGOFFSETS.py. Recomputing also showed
	 * "Gap 3" was never actually M_CTX_BLKS: in the current build M_CTX_BLKS
	 * sits much later (0x4938); the old 0x490C hang address now falls inside an
	 * unrelated, second scattered 802.11az ranging-trigger cluster instead. That
	 * cluster is added as its own gap below, and the real per-queue M_CTX_BLKS
	 * gap (70 queues implemented in the shared 16-user ucode template, only 38
	 * physically present on 6712 - same 8u/38q basis as the AQM bitmap fixups
	 * above) is added as a new, separately-justified gap.
	 *
	 * Gap 1 M_TXMUBAR_BLK (0x3D18) is sized for 8 users only.  The physical
	 *   SRAM ends 131 words into the block (byte 0x3E1C); bytes 0x3E1E-0x3E56
	 *   are the absent 16-user tail (29 words).
	 *
	 * Gap 2 M_AZ_BLK (802.11az ranging, 0x4648) is not implemented for 6712.
	 *   The hang appears at the HIGH word of the DWORD immediately preceding it
	 *   (0x4646, DWORD at 0x4644) because wlc_bmac_read_objmem16 compiles the
	 *   HIGH-word path as a direct 16-bit BAR0 read that causes D11 OBJADDR to
	 *   auto-advance to the NEXT DWORD (0x4648 = M_AZ_BLK).  M_AZ_BLK being
	 *   absent triggers the PCIe stall.  M_AZ_BLK spans 0x4648-0x4690 (37 words,
	 *   same length as originally found, just relocated).  Entry 2 is capped at
	 *   0x4644 (last safe LO-word of the boundary DWORD); the next safe block,
	 *   M_CMN_INFO_DATA_WD1, resumes at 0x4692.
	 *
	 * Gap 3 a second, non-contiguous 802.11az ranging-trigger cluster
	 *   (M_AZTB_BLK through M_AZMUNDP_LSIG, 0x48C8-0x490E, 36 words): AZ ranging
	 *   trigger-frame state (M_RNGTRIG_*, M_AZ_TOKEN, M_TXRNG*_CNT, M_AZ_TBSTRT,
	 *   M_AZTB0/1_INFO, M_AZ_PTSF, M_AZ_SDT, M_AZMUNDP_LSIG) is absent for the
	 *   same reason as Gap 2 (802.11az not implemented on 6712).  This is the
	 *   range the original RCU stall trace (RSI=0x490C) actually hit; at the
	 *   ucode build in use at analysis time it was mis-attributed to M_CTX_BLKS,
	 *   which in the current build starts much later (0x4938, see Gap 4).
	 *
	 * Gap 4 M_CTX_BLKS (0x4938) provides 70 per-queue context blocks
	 *   (M_CTX0_BLK..M_CTX69_BLK) in the shared 16-user/70-queue ucode template.
	 *   6712 (MAC1B) implements only 38 queues (the same 8u/38q basis already
	 *   used for the 0x1480/0x14c0 AQM bitmap fixups above), so only
	 *   M_CTX0_BLK..M_CTX37_BLK (0x4938-0x5C36) are physically present; the
	 *   M_CTX38_BLK..M_CTX69_BLK tail (0x5C38-0x6CB6, 2112 words, note the last
	 *   block is double-sized) is absent.
	 *
	 * Upper SHM (0x6CB8-0xBFFE) analyzed against ucode/BN/src/ShmDefinitions.shm
	 *   (the actual per-block size comments there, not just symbol addresses):
	 *
	 *   M_TXSTS_BLK (0x6CB8, 1280 words) and M_MLORTSTS_BLK (0x76B8, 768 words,
	 *   contiguous with TXSTS_BLK) are fixed 32-entry hardware rings
	 *   ("80B*32", "48B*32" per ShmDefinitions.shm, C_MLORTSTS_BLK_NUM==32) -
	 *   not scaled by user/queue count, so no 6712-specific gap applies; kept
	 *   as one entry, 0x6CB8-0x7CB6.
	 *
	 *   M_SPL_RXSTAT_BLK (0x7CB8, 128 words) IS per-user, "8 words per user"
	 *   for all 16 template users per ShmDefinitions.shm.  Only users 0-7 are
	 *   physically present on 6712 (same 8u basis as everywhere else in this
	 *   table), so only 64 of its 128 words (0x7CB8-0x7D36) are valid; the
	 *   users 8-15 tail (0x7D38-0x7DB6, 64 words) is absent - Gap 5.
	 *
	 *   Everything from M_MLOSTATS_BSRP (0x7DB8) onward - M_BF_BLK, M_SHM_END,
	 *   M_BFSEGCTL_BLK, M_SAS_BLK, M_SAS_RESP_AI_BLK, M_BSRP_DBW_USRTBL (fixed
	 *   "4 users" - a distinct MU-user-slot count, not the 8/16 station axis),
	 *   M_MURTS_DBW_USRTBL (fixed, single "usr0" table) - carries no per-16-user
	 *   or per-70-queue scaling note in ShmDefinitions.shm, so none of it needs
	 *   a 6712-specific gap.  The last named symbol (M_MURTS_DBW_USRTBL) ends at
	 *   0x860E; 0x8610-0xBFFE is unused reserved SHM padding, read in full on
	 *   every other chip (d11regs134/d11regs141 read 0x0000-0xBFFE unconditionally)
	 *   sharing this exact BN-core ucode template, so it is included here too.
	 *
	 * Safe ranges confirmed against usym_mu_155.tgz (2026-09-22 build) and
	 * ucode/BN/src/ShmDefinitions.shm:
	 *   Entry 1: 0x0000-0x3E1C  (7951 words)
	 *   Gap 1:   0x3E1E-0x3E56  (29 words absent, M_TXMUBAR_BLK tail)
	 *   Entry 2: 0x3E58-0x4644  (1015 words, M_TXTRIG_PAD through M_TXDMA_INFO tail)
	 *   Gap 2:   0x4646-0x4690  (38 words absent; M_AZ_BLK, auto-advance hang at 0x4646)
	 *   Entry 3: 0x4692-0x48C6  (283 words, M_CMN_INFO_DATA_WD1 through M_SCF_BTRIG_PN_BLK)
	 *   Gap 3:   0x48C8-0x490E  (36 words absent; second az ranging-trigger cluster)
	 *   Entry 4: 0x4910-0x4936  (20 words, M_RTWT_BLK through M_DUO_MSG_PEND)
	 *   Entry 5: 0x4938-0x5C36  (2432 words, M_CTX0_BLK..M_CTX37_BLK - 38 valid queues)
	 *   Gap 4:   0x5C38-0x6CB6  (2112 words absent, M_CTX38_BLK..M_CTX69_BLK tail)
	 *   Entry 6: 0x6CB8-0x7CB6  (2048 words, M_TXSTS_BLK + M_MLORTSTS_BLK rings)
	 *   Entry 7: 0x7CB8-0x7D36  (64 words, M_SPL_RXSTAT_BLK users 0-7)
	 *   Gap 5:   0x7D38-0x7DB6  (64 words absent, M_SPL_RXSTAT_BLK users 8-15)
	 *   Entry 8: 0x7DB8-0xBFFE  (8484 words, M_MLOSTATS_BSRP.. through reserved tail)
	 */
	{D11REG_TYPE_SHM, 0x0000, 0, 2, 7951},
	{D11REG_TYPE_SHM, 0x3E58, 0, 2, 1015},
	{D11REG_TYPE_SHM, 0x4692, 0, 2, 283},
	{D11REG_TYPE_SHM, 0x4910, 0, 2, 20},
	{D11REG_TYPE_SHM, 0x4938, 0, 2, 2432},
	{D11REG_TYPE_SHM, 0x6CB8, 0, 2, 2048},
	{D11REG_TYPE_SHM, 0x7CB8, 0, 2, 64},
	{D11REG_TYPE_SHM, 0x7DB8, 0, 2, 8484},
};
CONST uint BCMATTACHDATA(d11regs155sz) = ARRAYSIZE(d11regs155);

CONST d11regs_list_t MACLISTDATA(d11regsx141)[] = {
	{D11REG_TYPE_IHRX16, 0x700, 0x1f800000, 2, 0}, /* tsf */
	{D11REG_TYPE_IHRX16, 0x740, 0xffff0000, 2, 0}, /* gpt0-2 */
	{D11REG_TYPE_IHRX16, 0x940, 0x00800000, 2, 0}, /* vasip_intsts */
	{D11REG_TYPE_IHRX16, 0xd00, 0x00000f00, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0x14c0, 0xbe000000, 2, 0}, /* aqmct */
	{D11REG_TYPE_IHRX16, 0x1500, 0x0000000f, 2, 0}, /* aqmct */
	{D11REG_TYPE_IHRX16, 0x15c0, 0xbeffffff, 2, 0}, /* qremap */
	{D11REG_TYPE_IHRX16, 0x1640, 0x80ff0000, 2, 0}, /* qremap */
	{D11REG_TYPE_IHRX16, 0x1a80, 0x000fffff, 2, 0}, /* gpt5-8 */
	{D11REG_TYPE_IHRX16, 0xc00, 0, 2, 128}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xd00, 0x01ff8f00, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xd40, 0xffff000c, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xd80, 0x00f3fff3, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xdde, 0x00000001, 2, 0}, /* aqm */
	/*{D11REG_TYPE_IHRX16, 0xe00, 0, 2, 64},*/ /* tdc */
	{D11REG_TYPE_IHRX16, 0xf00, 0x0001ffff, 2, 0}, /* tdcx */
	{D11REG_TYPE_IHRX16, 0x1480, 0xf9f9f7df, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0x14c0, 0xbf7dffff, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0x1500, 0x0000388f, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0x1540, 0x0001f7c0, 2, 0}, /* aqm */
	{D11REG_TYPE_SHMX, 0, 0, 2, 24576}
};
CONST uint BCMATTACHDATA(d11regsx141sz) = ARRAYSIZE(d11regsx141);

/*
 * d11regsx155: PSMx IHR dump list for 6712 (rev 155/156, MAC1B, 8U/38Q).
 * Same AQM corrections as d11regs155.  Additional PSMx-side correction:
 *   0x1640 block (0x80ff0000 -> 0x00ff0000): bit31 (0x167e) cleared.
 * SHMX is included but capped at MX_SHM_END (see comment at the SHMX entry below).
 */
CONST d11regs_list_t MACLISTDATA(d11regsx155)[] = {
	{D11REG_TYPE_IHRX16, 0x700, 0x1f800000, 2, 0}, /* tsf */
	{D11REG_TYPE_IHRX16, 0x740, 0xffff0000, 2, 0}, /* gpt0-2 */
	{D11REG_TYPE_IHRX16, 0x940, 0x00800000, 2, 0}, /* vasip_intsts */
	{D11REG_TYPE_IHRX16, 0xd00, 0x00000f00, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0x14c0, 0xbe000000, 2, 0}, /* aqmct */
	{D11REG_TYPE_IHRX16, 0x1500, 0x0000000f, 2, 0}, /* aqmct */
	{D11REG_TYPE_IHRX16, 0x15c0, 0xbeffffff, 2, 0}, /* qremap */
	{D11REG_TYPE_IHRX16, 0x1640, 0x00ff0000, 2, 0}, /* qremap: bit31(0x167e) absent */
	{D11REG_TYPE_IHRX16, 0x1a80, 0x000fffff, 2, 0}, /* gpt5-8 */
	{D11REG_TYPE_IHRX16, 0xc00, 0, 2, 128}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xd00, 0x01ff8f00, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xd40, 0xffff000c, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xd80, 0x00f3fff3, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0xdde, 0x00000001, 2, 0}, /* aqm */
	/*{D11REG_TYPE_IHRX16, 0xe00, 0, 2, 64},*/ /* tdc */
	{D11REG_TYPE_IHRX16, 0xf00, 0x0001ffff, 2, 0}, /* tdcx */
	{D11REG_TYPE_IHRX16, 0x1480, 0xe000f3cf, 2, 0}, /* aqm: 6712 MAC1B corrections */
	{D11REG_TYPE_IHRX16, 0x14c0, 0x3f3cffff, 2, 0}, /* aqm: 6712 MAC1B corrections */
	{D11REG_TYPE_IHRX16, 0x1500, 0x0000388f, 2, 0}, /* aqm */
	{D11REG_TYPE_IHRX16, 0x1540, 0x0001f7c0, 2, 0}, /* aqm */
	/*
	 * SHMX dump for 6712 (MAC1B, 8 users): limited to MX_SHM_END.
	 *
	 * Unlike the main SHM, the PSMx SHMX block layout is the same size in
	 * rev155 (8 users) as in rev141 (16 users) — no user-count-dependent
	 * block shrinkage was found.  However, reading beyond MX_SHM_END
	 * (0x4F68 bytes) hits absent hardware and causes a PCIe stall/hang.
	 * Count = MX_SHM_END / 2 = 0x27B4 = 10164 entries (bytes 0x0000-0x4F66).
	 */
	{D11REG_TYPE_SHMX, 0, 0, 2, 10164},
};
CONST uint BCMATTACHDATA(d11regsx155sz) = ARRAYSIZE(d11regsx155);

#if defined(WL_SMAC)
CONST d11regs_list_t MACLISTDATA(d11regsx134)[] = {
	{D11REG_TYPE_IHR32, 0x154, 0, 0, 16},
	{D11REG_TYPE_IHR32, 0x1D0, 0, 0, 64},
	{D11REG_TYPE_IHR32, 0x158, 0, 0, 16},
	{D11REG_TYPE_IHR32, 0x0, 0xffeffff4, 4, 0},
	{D11REG_TYPE_IHR32, 0x80, 0xdfffff3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x100, 0x0cf00f03, 4, 0},
	{D11REG_TYPE_IHR32, 0x180, 0xd7ffa77f, 4, 0},
	{D11REG_TYPE_IHR32, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x280, 0x003f3c3f, 4, 0},
	{D11REG_TYPE_IHR32, 0x300, 0x18000000, 4, 0},
	{D11REG_TYPE_IHRX16, 0x400, 0xfffffffe, 2, 0},
	{D11REG_TYPE_IHRX16, 0x440, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x480, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x4c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x500, 0xfffffc07, 2, 0},
	{D11REG_TYPE_IHRX16, 0x540, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x580, 0xfffcfe07, 2, 0},
	{D11REG_TYPE_IHRX16, 0x5c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x700, 0xffbfffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x740, 0xfc219e07, 2, 0},
	{D11REG_TYPE_IHRX16, 0x780, 0xff01ffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x7c0, 0xfffe8fff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x800, 0x7f3fffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x840, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x880, 0xff0f1fff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x8c0, 0xfc00ffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x900, 0xf9ffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x940, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x980, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x9c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xa00, 0x1fffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xa40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xa80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xac0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xb00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xb40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xb80, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xbc0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xc00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xc40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xc80, 0xffff7fff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xcc0, 0xffff1fff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xd00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xd40, 0xffff33ff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xd80, 0x3ff3fff3, 2, 0},
	{D11REG_TYPE_IHRX16, 0xdc0, 0xce010007, 2, 0},
	{D11REG_TYPE_IHRX16, 0xe00, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xe40, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xe80, 0x00037fff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xf00, 0x01ffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0xf40, 0x00000000, 2, 0},
	{D11REG_TYPE_IHRX16, 0xfc0, 0x00000000, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1000, 0x07ffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1180, 0xffefffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x11c0, 0x00001ffc, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1200, 0xc7ffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1240, 0xf3ffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1280, 0xffff0000, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1300, 0x00000fff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1340, 0x0000ffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1480, 0xfc75f7df, 2, 0},
	{D11REG_TYPE_IHRX16, 0x14c0, 0xffffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1500, 0x0207f97f, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1540, 0x800c0000, 2, 0},
	{D11REG_TYPE_IHRX16, 0x15c0, 0x3fffffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1600, 0x0000ffff, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1640, 0x00ff0000, 2, 0},
	{D11REG_TYPE_IHRX16, 0x1700, 0x01ffffff, 2, 0},
	{D11REG_TYPE_SHMX, 0, 0, 2, 24576}
};
CONST uint BCMATTACHDATA(d11regsx134sz) = ARRAYSIZE(d11regsx134);

CONST d11regs_list_t MACLISTDATA(lmacregs134)[] = {
	{D11REG_TYPE_IPC, 0x000, 0x3f3f3f0f, 4, 0},
	{D11REG_TYPE_IPC, 0x080, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x100, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x180, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x280, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x300, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x380, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x400, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x480, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x500, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x580, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x600, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x680, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x700, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x780, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x800, 0x0000003f, 4, 0},
	{D11REG_TYPE_ICC, 0x000, 0xffc0ffde, 4, 0},
	{D11REG_TYPE_ICC, 0x080, 0xc03fffff, 4, 0},
	{D11REG_TYPE_ICC, 0x100, 0xff1fff00, 4, 0},
	{D11REG_TYPE_ICC, 0x180, 0x000000ff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x000, 0xffbff31f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x000, 0xf771f7ff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x100, 0xe7ffffff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x180, 0xff3f737f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x280, 0x000f173f, 4, 0},
	{D11REG_TYPE_DTCMCM4, 0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_DTCMCM7, 0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_SHMCM7,  0x000, 0, 4, 0x5fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_MLO_AMGR,  0x000, 0, 16, 0xffff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_ICC_OUT,   0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
};
CONST uint BCMATTACHDATA(lmacregs134sz) = ARRAYSIZE(lmacregs134);

CONST d11regs_list_t MACLISTDATA(lmacregs141)[] = {
	{D11REG_TYPE_IPC, 0x000, 0x3f3f3f0f, 4, 0},
	{D11REG_TYPE_IPC, 0x080, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x100, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x180, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x280, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x300, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x380, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x400, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x480, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x500, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x580, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x600, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x680, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x700, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x780, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x800, 0x0000003f, 4, 0},
	{D11REG_TYPE_ICC, 0x000, 0xffc0ffce, 4, 0},
	{D11REG_TYPE_ICC, 0x080, 0xc03fffff, 4, 0},
	{D11REG_TYPE_ICC, 0x100, 0xff1fff00, 4, 0},
	{D11REG_TYPE_ICC, 0x180, 0x000000ff, 4, 0},
	{D11REG_TYPE_ICC, 0x204, 0x0008ff0f, 4, 0},
	{D11REG_TYPE_ICC, 0x250, 0x7f030313, 4, 0},
	{D11REG_TYPE_ICC, 0x2D0, 0x00000001, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x000, 0xffbff39f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x080, 0xf771f7ff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x100, 0xe7ffffff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x180, 0xff3f737f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x280, 0x000f173f, 4, 0},
	{D11REG_TYPE_DTCMCM4, 0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_DTCMCM7, 0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_SHMCM7,  0x000, 0, 4, 0x5fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_MLO_AMGR,  0x000, 0, 16, 0xffff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_ICC_OUT,   0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_RMO,   0x000, 0, 4, 0x82}, /* 0x0-0x208 */
	{D11REG_TYPE_MAC2TXS,   0x000, 0xffffffff, 4, 0}, /* 0x0-0x80 */
	{D11REG_TYPE_MAC2TXS,   0x080, 0xffffffff, 4, 0}, /* 0x80-0x100 */
	{D11REG_TYPE_MAC2TXS,   0x180, 0x000007ff, 4, 0}, /* 0x180-0x1ac */
	{D11REG_TYPE_PUQ_META,   0x364, 0, 4, 0xff},
	{D11REG_TYPE_TXS,   0x000, 0, 4, 0xfff},
};
CONST uint BCMATTACHDATA(lmacregs141sz) = ARRAYSIZE(lmacregs141);

CONST d11regs_list_t MACLISTDATA(lmacregs142)[] = {
	{D11REG_TYPE_IPC, 0x000, 0x3f3f3f0f, 4, 0},
	{D11REG_TYPE_IPC, 0x080, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x100, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x180, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x280, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x300, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x380, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x400, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x480, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x500, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x580, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x600, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x680, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x700, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x780, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x800, 0x0000003f, 4, 0},
	{D11REG_TYPE_ICC, 0x000, 0xffc0ffce, 4, 0},
	{D11REG_TYPE_ICC, 0x080, 0xc03fffff, 4, 0},
	{D11REG_TYPE_ICC, 0x100, 0xff1fff00, 4, 0},
	{D11REG_TYPE_ICC, 0x180, 0x000000ff, 4, 0},
	{D11REG_TYPE_ICC, 0x200, 0xfff9ff1e, 4, 0},
	{D11REG_TYPE_ICC, 0x280, 0x0017ffff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x000, 0xffbff31f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x080, 0xf771f7ff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x100, 0xe7ffffff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x180, 0xff3f737f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x280, 0x000f173f, 4, 0},
	{D11REG_TYPE_DTCMCM4, 0x000, 0, 8, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_DTCMCM7, 0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_SHMCM7,  0x000, 0, 4, 0xbfff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_MLO_AMGR,  0x000, 0, 16, 0xffff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_ICC_OUT,   0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_RMO,   0x000, 0, 4, 0x82}, /* 0x0-0x208 */
	{D11REG_TYPE_MAC2TXS,   0x000, 0, 4, 0x6b}, /* 0x0-0x1ac */
	{D11REG_TYPE_PUQ_META,   0x364, 0, 4, 0xff},
	{D11REG_TYPE_TXS,   0x000, 0, 4, 0xfff},
};
CONST uint BCMATTACHDATA(lmacregs142sz) = ARRAYSIZE(lmacregs142);

CONST d11regs_list_t MACLISTDATA(lmacregs147)[] = {
	{D11REG_TYPE_IPC, 0x000, 0x3f3f3f0f, 4, 0},
	{D11REG_TYPE_IPC, 0x080, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x100, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x180, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x200, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x280, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x300, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x380, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x400, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x480, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x500, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x580, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x600, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x680, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x700, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x780, 0x3f3f3f3f, 4, 0},
	{D11REG_TYPE_IPC, 0x800, 0x0000003f, 4, 0},
	{D11REG_TYPE_ICC, 0x000, 0xffc0ffce, 4, 0},
	{D11REG_TYPE_ICC, 0x080, 0xc03fffff, 4, 0},
	{D11REG_TYPE_ICC, 0x100, 0xff1fff00, 4, 0},
	{D11REG_TYPE_ICC, 0x180, 0x000000ff, 4, 0},
	{D11REG_TYPE_ICC, 0x200, 0xfff9ff1e, 4, 0},
	{D11REG_TYPE_ICC, 0x280, 0x0017ffff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x000, 0xffbff31f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x080, 0xf771f7ff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x100, 0xe7ffffff, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x180, 0xff3f737f, 4, 0},
	{D11REG_TYPE_MLOAMGR, 0x280, 0x000f173f, 4, 0},
	{D11REG_TYPE_DTCMCM4, 0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_DTCMCM7, 0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_SHMCM7,  0x000, 0, 4, 0x5fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_MLO_AMGR,  0x000, 0, 16, 0xffff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_ICC_OUT,   0x000, 0, 4, 0x3fff}, /* cnt val is (total count - 1) */
	{D11REG_TYPE_RMO,   0x000, 0, 4, 0x82}, /* 0x0-0x208 */
	{D11REG_TYPE_MAC2TXS,   0x000, 0, 4, 0x1f}, /* 0x0-0x7c */
	{D11REG_TYPE_MAC2TXS,   0x080, 0, 4, 0x1f}, /* 0x80-0xfc */
	{D11REG_TYPE_MAC2TXS,   0x180, 0, 4, 0x0b}, /* 0x180-0x1ac */
	{D11REG_TYPE_PUQ_META,   0x364, 0, 4, 0xff},
	{D11REG_TYPE_TXS,   0x000, 0, 4, 0xfff},
};
CONST uint BCMATTACHDATA(lmacregs147sz) = ARRAYSIZE(lmacregs147);

CONST d11regs_list_t MACLISTDATA(phydtcms134)[] = {
	{D11REG_TYPE_DTCMPHY, 0x000, 0, 4, 0x1000}, // 16KB
};
CONST uint BCMATTACHDATA(phydtcms134sz) = ARRAYSIZE(phydtcms134);

#endif /* WL_SMAC */

#endif /* !WLC_MINMACLIST */
