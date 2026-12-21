/*
 * +--------------------------------------------------------------------------+
 *
 * Broadcom Full Dongle SiliconBackplane address Translation to a PCIE Memory
 * address space. pcie_core.h defines a set of translation windows in SB space.
 * Each window is mapped into a window of equal size over PCIE (DDR).
 * When an SB address falls into a  translation window, the upper N bits are
 * replaced by the N bits configured in the sbtopcie translation register and
 * read/write transaction is transferred to the PCIe RC.
 *
 * PCIe RC may perform additional match and translate.
 *
 * Exported Interface Namespace: sbtopcie as in sbtopcie.h, pcie_core.h
 * Implementation Namespace: s2p (system bus or silicon backplane) to pcie mem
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
 * $Id: sbtopcie.c 871796 2026-05-01 07:50:30Z $
 *
 * vim: set ts=4 noet sw=4 tw=80:
 * -*- Mode: C; tab-width: 4; indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * +--------------------------------------------------------------------------+
 */

#include <osl.h>
#include <typedefs.h>
#include <bcmdevs.h>
#include <bcmutils.h>
#include <bcmlibarm.h>
#include <pcie_core.h>
#include <sbtopcie.h>
#ifdef DONGLEBUILD
#include <rte_cons.h>               // hnd_cons_add_cmd()
#endif /* DONGLEBUILD */
#if defined(BCM_HMOSCB) || defined(HNDBHM)
#include <bcmhme.h>
#endif /* BCM_HMOSCB || HNDBHM */

#define S2P_VERSION                 "v2.0"

#define S2P_NOOP                    do { /* noop */ } while (0)

#ifdef DONGLEBUILD
#define S2P_CALL_FMT                " [@%08x]"
#else
#define S2P_CALL_FMT	            " [@%08llx]"
#endif /* DONGLEBUILD */
#define S2P_CALL_SITE               (uintptr)(__builtin_return_address(0))

// #define S2P_DEBUG_BUILD
#if defined(S2P_DEBUG_BUILD)
#define S2P_ASSERT(expr)            ASSERT(expr)
#define S2P_DEBUG(expr)             expr
#define S2P_REGOP(expr)             expr
// #define S2P_REGOP(expr)          S2P_NOOP
#else  /* ! S2P_DEBUG_BUILD */
#define S2P_ASSERT(expr)            ASSERT(expr)
// #define S2P_ASSERT(expr)         S2P_NOOP
#define S2P_DEBUG(expr)             S2P_NOOP
#define S2P_REGOP(expr)             S2P_NOOP
#endif /* ! S2P_DEBUG_BUILD */

/** A maximum of 8 translation windows are supported in current WLAN SoCs */
#define SBTOPCIE_WIN_SYS	        (0) // System owned window for shared mapping

#ifdef BCMPCIEREV
#if BCMPCIEREV >= 133
#define SBTOPCIE_WIN_MAX                (9) /* Small win (8) + Middle win (1) */
#elif BCMPCIEREV >= 131
#define SBTOPCIE_WIN_MAX                (5) /* Small win (4) + Middle win (1) */
#elif BCMPCIEREV >= 24
#define SBTOPCIE_WIN_MAX                (4) /* Small win (4) */
#else
#define SBTOPCIE_WIN_MAX                (2) /* Small win (2) */
#endif /* BCMPCIEREV */
#else
#define SBTOPCIE_WIN_MAX                (9) /* Max of all PCIE revs above */
#endif /* BCMPCIEREV */

/* Reserving 32MB for SYS user for both fixed and flexible windows. */
#define SBTOPCIE_SYS_WIN_LEN_GE24       (32 * 1024 * 1024)

/* 256MB middle window available on revs >= 131 */
#define SBTOPCIE_SYS_MIDDLE_LEN_GE131	(256 *1024 *1024)
/* Middle window is the last window in the set. valid only for PCIE core rev >= 131 */
#define SBTOPCIE_SYS_MIDDLE_WIN_GE131	(SBTOPCIE_WIN_MAX - 1)

#ifdef BCM_HMOSCB
/* HMOSCB will use the middle PCIE window. */
#define SBTOPCIE_WIN_SCB                (SBTOPCIE_SYS_MIDDLE_WIN_GE131)
#define SBTOPCIE_WIN_SCB_BASE_GE131     (SBTOPCIE_MIDDLE_WINDOW_BASE_CCI)
#define SBTOPCIE_WIN_SCB_LEN_GE131      (SBTOPCIE_SYS_MIDDLE_LEN_GE131)
#endif /* BCM_HMOSCB */

/**
 * AccessType RW=2b00, PrefetchEn=1b1, WriteBurstEn=1b1
 * SBTOPCIE Service supports AccessType Memory. No support for IO, CFG0, CFG1
 */
#define S2P_ACCESS_ATTRIBUTES \
		BCM_SBF(SBTOPCIE_ACCESS_TYPE_MEM, SBTOPCIE_ACCESS_TYPE) | \
		BCM_SBIT(SBTOPCIE_PREF_ENABLE) | \
		BCM_SBIT(SBTOPCIE_WRITE_BURST)

// +--------------------------------------------------------------------------+

typedef union s2p_ptr {
	uint8             * p8;
	uint16            * p16;
	uint32            * p32;
	uint64            * p64;
	uintptr             uptr;
	void              * vptr;
} s2p_ptr_t;

typedef struct s2p_reg {        // Registers not listed in order
	volatile uint32   * lo32;   //   Pointer to window lower register
	volatile uint32   * hi32;   //   Pointer to window upper register
} s2p_reg_t;

typedef union s2p_val {         // Values in registers
	uint64                  u64;
	struct {
		uint32          lo32;   //   Value in window lower register
		uint32          hi32;   //   Value in window upper register
	};
} s2p_val_t;

typedef struct s2p_win s2p_win_t;

typedef struct s2p_usr {        // User configuration
	uint8               uidx;   //   User id
	uint8               mode;   //   Window mode - allocation policy
	uint8               widx;   //   Window index
	uint8               enab;   //   Enabled
	uint32              stat;   //   Read/Write access statistics
	s2p_val_t           vals;   //   Values to use in registers
} s2p_usr_t;

typedef struct s2p_win {        // Translation window
	uint32              base;   //   Window base address in SB space
	uint32              len;    //   Window Length
	s2p_usr_t         * usrp;   //   Window assigned to user: private
	s2p_reg_t           regs;   //   Pointers to window registers
	s2p_val_t           vals;   //   Values currently in window register
	uint32              reg_lo_attributes;     // preconfigured attributes
	uint32              upperaddress_mask;     // Upperaddress bits of host address
	uint32              offset_mask;           // Lower address bits of backplane address
} s2p_win_t;

typedef struct s2p_sys {        // System service
	s2p_win_t           win[SBTOPCIE_WIN_MAX]; // Current window configuration
	s2p_usr_t           usr[SBTOPCIE_USR_MAX]; // User configurations
	uint32              win_base;              // SBTOPCIE Backplane base addresss
	uint32              small_win_offset_mask; // Lower address bits - small window
	uint32              middle_win_offset_mask; // Lower address bits - middle window
	uint32              winsz_alloced;         // Translation window size allocated
	uint8               wins_alloced;          // Translation windows allocated
	uint8               tot;                   // Total translation windows
	uint8               middle_window;         // Middle window in use
#if defined(S2P_FLEX_WINS) && !defined(DONGLEBUILD)
	bool                flex_wins;             // Supports Flexible window size
#endif /* S2P_FLEX_WINS && !DONGLEBUILD */
	uint8		    unit;                  // Radio unit
	uint8               rstr_coreidx;          // Coreidx preserved before switching to pcie
	osl_t             * osh;                   // OS handle
	sbpcieregs_t      * regs;                  // Pointer to pcie regs
	si_t		  * sih;                   // Si pointer
	uint32              buscoreid;	           // PCIE core id
	uint32              buscorerev;            // PCIE core rev
} s2p_sys_t;

#define S2P_RADIO_MAX           4
// +--------------------------------------------------------------------------+
//  S2P Accessor Macros
//  0th user and window is owned by the S2P System Service
// +--------------------------------------------------------------------------+
//
#if defined(S2P_FLEX_WINS)
#if !defined(DONGLEBUILD)
#define S2P_FLEX_WINS_ENAB(_sysp)		((_sysp)->flex_wins)
#else /* DONGLEBUILD */
#define S2P_FLEX_WINS_ENAB(_sysp)		TRUE
#endif /* DONGLEBUILD */
#else /* ! S2P_FLEX_WINS */
#define S2P_FLEX_WINS_ENAB(_sysp)		FALSE
#endif /* ! S2P_FLEX_WINS */

#ifdef DONGLEBUILD
#define S2P_SWITCH_CORE(sysp)   S2P_NOOP
#define S2P_RESTORE_CORE(sysp)  S2P_NOOP
#define S2P_SYS()               (&s2p_sys_g)
#else
#define _S2P_SYS(unit)          ({ASSERT((unit) < S2P_RADIO_MAX); &s2p_sys_g[(unit)];})
/* expects unit in local scope */
#define S2P_SYS()               _S2P_SYS(unit)
#define S2P_SWITCH_CORE(sysp) \
({ \
	ASSERT(sysp->sih); \
	sysp->rstr_coreidx = si_coreidx(sysp->sih); \
	si_setcore(sysp->sih, sysp->buscoreid, 0); \
})
#define S2P_RESTORE_CORE(sysp) \
({ \
	ASSERT(sysp->sih); \
	si_setcoreidx(sysp->sih, sysp->rstr_coreidx); \
})
#endif /* DONGLEBUILD */
#define S2P_USR(_sysp_, _uidx_) (&((_sysp_)->usr[_uidx_]))
#define S2P_WIN(_sysp_, _widx_) (&((_sysp_)->win[_widx_]))
#define S2P_USR_SYS(_sysp_)     S2P_USR((_sysp_), SBTOPCIE_USR_SYS)
#define S2P_WIN_SYS(_sysp_)     S2P_WIN((_sysp_), SBTOPCIE_WIN_SYS)

// +--------------------------------------------------------------------------+
//  S2P Globals
// +--------------------------------------------------------------------------+

#ifdef DONGLEBUILD
/* s2p users like hme does not maintain unit number. So continuing
 * with global in full dongle mode
 */
s2p_sys_t s2p_sys_g                           = { .tot = 0, .sih = NULL }; // Global
#else
s2p_sys_t s2p_sys_g[S2P_RADIO_MAX]            = {{ .tot = 0, .sih = NULL},
                                                 { .tot = 0, .sih = NULL},
                                                 { .tot = 0, .sih = NULL},
                                                 { .tot = 0, .sih = NULL}}; // Global
#endif /* DONGLEBUILD */

/* TODO: Need to change users for NIC mode */
static const char * const s2p_usr_name[SBTOPCIE_USR_MAX]   =
	{ "SYS", "BHM_2", "RNR", "AIP", "PQP", "CSI", "SCB",
	  "PPR", "MAC", "RU_CFG", "SCN", "RFRESH", "BHMRAC",
	  "VARS" };

static const char * const s2p_mode_name[SBTOPCIE_MODE_MAX] = { "Shared ", "Private" };

// +--------------------------------------------------------------------------+
//  S2P Internal Helper Functions
// +--------------------------------------------------------------------------+

static INLINE uintptr // Map a PCIE Memory address into a SB managed window
__s2p_map_haddr_64(s2p_sys_t * sysp, s2p_win_t * winp, uint64 haddr_u64)
{
	uint32	offset;

#if defined(S2P_FLEX_WINS)
	if (S2P_FLEX_WINS_ENAB(sysp)) {
		offset = U64_TO_LO32(haddr_u64) - winp->vals.lo32;
	} else
#endif /* S2P_FLEX_WINS */
	{
		offset = U64_TO_LO32(haddr_u64) & winp->offset_mask;
	}

	return (uintptr)(winp->base + offset);
}   // __s2p_map_haddr_64()

static INLINE void // Program registers only if value to be written is different
__s2p_wr_regs(s2p_sys_t * sysp, s2p_win_t * winp, uint64 haddr_u64)
{
	uint32 lo_v32, hi_v32;
	bool upper_change;
	bool lower_change;

	S2P_SWITCH_CORE(sysp);
	hi_v32 = U64_TO_HI32(haddr_u64);
	upper_change = winp->vals.hi32 != hi_v32;
	lo_v32 = (U64_TO_LO32(haddr_u64) & winp->upperaddress_mask);
	lower_change = winp->vals.lo32 != lo_v32;

	/* ensure previous transfers through window are finished before updating it */
#if defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7R__) || defined(__ARM_ARCH_7A__) || \
	defined(__ARM_ARCH_8A__)
	if (lower_change | upper_change) {
		__asm__ __volatile__("dsb");
		__asm__ __volatile__("isb");
	}
#endif /* __ARM_ARCH_7M__ || __ARM_ARCH_7R__ || __ARM_ARCH_7A__ || __ARM_ARCH_8A__ */

	if (lower_change) {
		winp->vals.lo32  = lo_v32;
		lo_v32 = lo_v32 | winp->reg_lo_attributes;
		W_REG(sysp->osh, winp->regs.lo32, lo_v32);
		S2P_REGOP(printf("S2P: W_REG LO<%p,%08x>\n", winp->regs.lo32, lo_v32));
	}
	if (upper_change) {
		winp->vals.hi32  = hi_v32;
		W_REG(sysp->osh, winp->regs.hi32, hi_v32);
		S2P_REGOP(printf("S2P: W_REG HI<%p,%08x>\n", winp->regs.hi32, hi_v32));
	}

	/* ensure window update is completed before initiating new transfers through it */
#if defined(__ARM_ARCH_7M__) || defined(__ARM_ARCH_7R__) || defined(__ARM_ARCH_7A__) || \
	defined(__ARM_ARCH_8A__)
	if (lower_change | upper_change) {
		__asm__ __volatile__("dsb");
		__asm__ __volatile__("isb");
	}
#endif /* __ARM_ARCH_7M__ || __ARM_ARCH_7R__ || __ARM_ARCH_7A__ || __ARM_ARCH_8A__ */

	S2P_RESTORE_CORE(sysp);

}   // __s2p_wr_regs()

static INLINE void // Configure a translation window and attach to user
__s2p_win_config(s2p_sys_t * sysp, s2p_win_t * winp, uint64 haddr_u64,
                 s2p_usr_t * usrp)
{
	S2P_ASSERT(winp->base != 0U); // S2P service has been attached
	__s2p_wr_regs(sysp, winp, haddr_u64);
	winp->usrp      = usrp;
}   // __s2p_win_config()

static INLINE void // Configure a user and attach to window
__s2p_usr_config(s2p_sys_t * sysp, s2p_usr_t * usrp, uint64 haddr_u64,
                 uint8 mode, int widx)
{
	usrp->mode      = mode;
	usrp->widx      = widx;
	usrp->stat      = 0U;
	usrp->vals.u64  = haddr_u64;
}   // __s2p_usr_config()

static INLINE int // Find a window not attached to a user
__s2p_win_allocate(s2p_sys_t * sysp, uint32 len, bool middle_window)
{
	s2p_win_t * winp;
	int         widx;

	if (sysp->wins_alloced >= sysp->tot) {
		printf("S2P: window alloc failure; alloced %u tot %u\n",
			sysp->wins_alloced, sysp->tot);
		goto alloc_failure;
	}

	if (middle_window) {
		S2P_ASSERT(len <= SBTOPCIE_MIDDLE_WINDOW_SIZE);
		S2P_ASSERT(sysp->middle_window); // HW has the capability
		len = SBTOPCIE_MIDDLE_WINDOW_SIZE;
		widx = SBTOPCIE_SYS_MIDDLE_WIN_GE131;
	} else
#if defined(S2P_FLEX_WINS)
	if (S2P_FLEX_WINS_ENAB(sysp)) {
		// Round up the requested length to S2P min window size(1MB)
		len = ROUNDUP(len, (sysp->small_win_offset_mask + 1));

		if ((sysp->winsz_alloced + len) > SBTOPCIE_SMALL_WINDOW_SIZE) {
			printf("S2P: window size alloc failure; winsz_alloced %u "
				"request len %u\n", sysp->winsz_alloced, len);
			goto alloc_failure;
		}
		widx = sysp->wins_alloced;
	} else
#endif /* S2P_FLEX_WINS */
	{
		// Fixed size windows. Set length to the Window size
		S2P_ASSERT(len <= (SBTOPCIE_SMALL_WINDOW_SIZE / sysp->tot));
		len = SBTOPCIE_SMALL_WINDOW_SIZE / sysp->tot;
		widx = sysp->wins_alloced;
	}

	winp = S2P_WIN(sysp, widx);

	// Window should not be linked to any user
	S2P_ASSERT(winp->len == 0);
	S2P_ASSERT(winp->usrp == NULL);

	if (middle_window) {
		winp->reg_lo_attributes = S2P_ACCESS_ATTRIBUTES;
	} else
#if defined(S2P_FLEX_WINS)
	if (S2P_FLEX_WINS_ENAB(sysp)) {
		uint32  v32, upper_range_mb, lower_range_mb;

		upper_range_mb = ((sysp->winsz_alloced + len) >> 20) - 1;
		lower_range_mb = sysp->winsz_alloced >> 20;

		// Configure lowerrange, upperrange and access attributes
		v32 = 0U
			| BCM_SBF(upper_range_mb, SBTOPCIE_UPPER_RANGE)
			| BCM_SBF(lower_range_mb, SBTOPCIE_LOWER_RANGE)
			| S2P_ACCESS_ATTRIBUTES
			| 0U;
		winp->reg_lo_attributes = v32;
	} else
#endif /* S2P_FLEX_WINS */
	{
		winp->reg_lo_attributes = S2P_ACCESS_ATTRIBUTES;
	}

	winp->len  = len;

	if (middle_window) {
		winp->base = SBTOPCIE_MIDDLE_WINDOW_BASE_CCI;
	} else {
		/* Does not apply to middle window */
		winp->base = sysp->win_base + sysp->winsz_alloced;

		sysp->wins_alloced++;
		sysp->winsz_alloced += len;
	}

	S2P_DEBUG(printf("%s: widx %d base %x len %d wins_alloced %d winsz_alloced %d\n",
		__FUNCTION__, widx, winp->base, winp->len,
		sysp->wins_alloced, sysp->winsz_alloced));

	return widx;

alloc_failure:
	sbtopcie_dump(sysp->unit);
	S2P_ASSERT(0);
	return BCME_NORESOURCE;

}   // __s2p_win_allocate()

static INLINE void
__s2p_win_sys_restore(s2p_sys_t * sysp)
{
	s2p_usr_t * usrp = S2P_USR_SYS(sysp);
	s2p_win_t * winp = S2P_WIN_SYS(sysp);

	__s2p_win_config(sysp, winp, usrp->vals.u64, usrp);
}   // __s2p_win_sys_restore()

static INLINE bool // Checks if requested bytes fits in the SB window range
__s2p_range(uint32 win_len, uint32 offset_mask, uint32 haddr_lo32, size_t bytes)
{
	return (((haddr_lo32 & offset_mask) + bytes) <= win_len);
}   // __s2p_range()

// +--------------------------------------------------------------------------+
//  Exported Functional Interface
// +--------------------------------------------------------------------------+

static void // Debug dump sbtopcie service
_sbtopcie_dump(s2p_sys_t *sysp)
{
	int widx, uidx;

	S2P_SWITCH_CORE(sysp);

	printf("S2P: %s tot<%u> wins_alloced<%u> winsz_alloced<%uMB> flex_wins<%s>\n",
		S2P_VERSION, sysp->tot, sysp->wins_alloced, (sysp->winsz_alloced >> 20),
		(S2P_FLEX_WINS_ENAB(sysp) ? "TRUE" : "FALSE"));

	printf("\t    win. baseaddr s2p_regl s2p_regh s2p_regv addrlo32 addrhi32 wsize ");
	if (S2P_FLEX_WINS_ENAB(sysp)) printf("lower:upper");
	printf("\n");

	for (widx = 0; widx < sysp->tot; widx++) {
		s2p_win_t * winp = S2P_WIN(sysp, widx);
		uint32      v32  = R_REG(sysp->osh, winp->regs.lo32);
		printf("\t %6u. %08x %p %p %08x %08x %08x %3uMB ", widx, (int)winp->base,
			winp->regs.lo32, winp->regs.hi32, v32,
			(int)winp->vals.lo32, (int)winp->vals.hi32,
			(winp->len >> 20));

		if (S2P_FLEX_WINS_ENAB(sysp))
			printf("%3uMB:%3uMB", BCM_GBF(v32, SBTOPCIE_LOWER_RANGE),
				BCM_GBF(v32, SBTOPCIE_UPPER_RANGE));
		printf("\n");
	}
	if (sysp->middle_window) {
		s2p_win_t * winp = S2P_WIN(sysp, SBTOPCIE_SYS_MIDDLE_WIN_GE131);
		uint32      v32  = R_REG(sysp->osh, winp->regs.lo32);
		printf("\t %6u. %08x %p %p %08x %08x %08x %3uMB\n", widx, (int)winp->base,
			winp->regs.lo32, winp->regs.hi32, v32,
			(int)winp->vals.lo32, (int)winp->vals.hi32,
			(winp->len >> 20));
	}

	printf("\t   User. mode enab widx addrlo32 addrhi32 rdwr_stats\n");
	for (uidx = 0; uidx < SBTOPCIE_USR_MAX; uidx++) {
		s2p_usr_t * usrp = S2P_USR(sysp, uidx);
		printf("\t %6s. %s %u %4u %08x %08x %-10u\n",
			s2p_usr_name[usrp->uidx], s2p_mode_name[usrp->mode], usrp->enab,
			usrp->widx, (int)usrp->vals.lo32, (int)usrp->vals.hi32,
			usrp->stat);
	}

	S2P_RESTORE_CORE(sysp);
}   // _sbtopcie_dump()

void // Debug dump sbtopcie service
sbtopcie_dump(uint8 unit)
{
	_sbtopcie_dump(S2P_SYS());
}   // sbtopcie_dump()

#ifdef DONGLEBUILD
static void // hnd_cons_add_cmd()
s2p_cmd(void * arg, int argc, char * argv[])
{
	char *p = argv[1];
	if (argc < 2)  goto cmd_help;
	if (*p != '-') goto cmd_help;

	switch (*++p) {
		case 'd': _sbtopcie_dump(S2P_SYS()); return;
		default : break;
	}

cmd_help: printf("s2p -[d|h]\n");
}   // s2p_cmd()
#endif /*  DONGLEBUILD */

/* unit is used only in NIC mode, Fd driver passes SBTOPCIE_UNIT_INV */
int // Initialize sbtopcie service
BCMATTACHFN(sbtopcie_init)(si_t *sih, uint8 unit, osl_t *osh,
	uint32 corerev, uint32 coreid, uint32 chip, volatile void * regs)
{
	uint32         win_base;
	sbpcieregs_t * sbpcieregs;
	uint8          widx, uidx;
	s2p_sys_t    * sysp   = S2P_SYS();
	s2p_usr_t    * usrp   = S2P_USR(sysp, 0);
	s2p_win_t    * winp   = S2P_WIN(sysp, 0);
	uint32         upperaddress_mask;
	bool           bhm_enabled = FALSE;

	if (sysp->tot) // singleton attach
		return sysp->tot;

	memset(sysp, 0, sizeof(s2p_sys_t));

	sbpcieregs            = (sbpcieregs_t*)regs;
	sysp->osh             = osh;
	sysp->regs            = (sbpcieregs_t*)regs;
#if defined(HNDBHM)
	bhm_enabled           = bhm_bind_sbtopcie();
#endif

	if (PCIECOREREV(corerev) >= 133) {
		sysp->tot         = 8;               //  8 windows
		// PCIE_ENUM_SBTOPCIETRANSLATION::UPPERADDRESS_MASK "bits 31:20"
		upperaddress_mask = 0xFFF00000;      //  1MB-128MB Flexible
#if defined(S2P_FLEX_WINS) && !defined(DONGLEBUILD)
		sysp->flex_wins   = TRUE;
#endif /* S2P_FLEX_WINS && !DONGLEBUILD */

		win_base      = SBTOPCIE_SMALL_WINDOW_BASE_CCI;
	} else if (PCIECOREREV(corerev) >= 24) {
		sysp->tot         = 4;               //  4 windows
		// PCIE_ENUM_SBTOPCIETRANSLATION::UPPERADDRESS_MASK "bits 31:25"
		upperaddress_mask = 0xFE000000;      //  32MB Fixed

		if (BCM43684_CHIP(chip) || BCM6715_CHIP(chip)) {
			win_base      = SBTOPCIE_SMALL_WINDOW_BASE_CCI;
		} else { // Unsupported chip
			S2P_DEBUG(printf("S2P: pcie corerev >= 24 and ! CCI backplane\n"));
			return BCME_UNSUPPORTED;
		}
	} else {
		sysp->tot         = 2;               //  2 windows
		// PCIE_ENUM_SBTOPCIETRANSLATION::UPPERADDRESS_MASK "bits 31:26"
		upperaddress_mask = 0xFC000000;      //  64MB Fixed
		win_base      = SBTOPCIE_BACKPLANE_BASE;
	}

	ASSERT(sysp->tot <= SBTOPCIE_WIN_MAX);

	sysp->sih	      = sih;
	sysp->unit	      = unit;
	sysp->buscoreid	      = coreid;
	sysp->buscorerev      = corerev;
	sysp->win_base        = win_base;
	sysp->wins_alloced    = 0;
	sysp->winsz_alloced   = 0;
	sysp->small_win_offset_mask = ((~0U) ^ upperaddress_mask);

	/* sbtopcie registers are not arranged in order */
	(winp+0)->regs.lo32   = &sbpcieregs->sbtopcie0;       // 0x100
	(winp+0)->regs.hi32   = &sbpcieregs->sbtopcie0upper;  // 0x10C
	(winp+1)->regs.lo32   = &sbpcieregs->sbtopcie1;       // 0x104
	(winp+1)->regs.hi32   = &sbpcieregs->sbtopcie1upper;  // 0x110
	(winp+2)->regs.lo32   = &sbpcieregs->sbtopcie2;       // 0x0F0
	(winp+2)->regs.hi32   = &sbpcieregs->sbtopcie2upper;  // 0x0F4
	(winp+3)->regs.lo32   = &sbpcieregs->sbtopcie3;       // 0x0F8
	(winp+3)->regs.hi32   = &sbpcieregs->sbtopcie3upper;  // 0x0FC
	if (sysp->tot > 4) {
		(winp+4)->regs.lo32   = &sbpcieregs->u.pcie2.sbtopcie5;       // 0x700
		(winp+4)->regs.hi32   = &sbpcieregs->u.pcie2.sbtopcie5upper;  // 0x704
		(winp+5)->regs.lo32   = &sbpcieregs->u.pcie2.sbtopcie6;       // 0x708
		(winp+5)->regs.hi32   = &sbpcieregs->u.pcie2.sbtopcie6upper;  // 0x70C
		(winp+6)->regs.lo32   = &sbpcieregs->u.pcie2.sbtopcie7;       // 0x710
		(winp+6)->regs.hi32   = &sbpcieregs->u.pcie2.sbtopcie7upper;  // 0x714
		(winp+7)->regs.lo32   = &sbpcieregs->u.pcie2.sbtopcie8;       // 0x718
		(winp+7)->regs.hi32   = &sbpcieregs->u.pcie2.sbtopcie8upper;  // 0x71C
	}

	/* 256MB PCIE middle address match window */
	if (PCIECOREREV(corerev) >= 131) {
		s2p_win_t    * midwinp   = S2P_WIN(sysp, SBTOPCIE_SYS_MIDDLE_WIN_GE131);
		/* setup the middle window */
		sysp->middle_window  = 1;
		midwinp->regs.lo32 = &sbpcieregs->sbtopcie4;      // 0x114
		midwinp->regs.hi32 = &sbpcieregs->sbtopcie4upper; // 0x118
		midwinp->vals.u64    = ~0ULL;
		midwinp->len         = 0;
		midwinp->upperaddress_mask = 0xF0000000;
		midwinp->offset_mask =
			sysp->middle_win_offset_mask = ((~0U) ^ midwinp->upperaddress_mask);
	}

	for (widx = 0; widx < sysp->tot; widx++) {
		winp                    = S2P_WIN(sysp, widx);
		winp->vals.u64          = ~0ULL;
		winp->len               = 0;
		winp->upperaddress_mask = upperaddress_mask;
		winp->offset_mask       = ((~0U) ^ upperaddress_mask);
#if defined(S2P_FLEX_WINS)
		if (S2P_FLEX_WINS_ENAB(sysp)) {
			uint32  v32;

			/* Disable all windows
			 * Window is disabled if upper_range < lower_range so
			 * setting lower_range to 127MB (max) and upper_range to 0MB.
			 */
			v32 = R_REG(sysp->osh, winp->regs.lo32);
			v32 = BCM_CBF(v32, SBTOPCIE_LOWER_RANGE)
				| BCM_SBF(127, SBTOPCIE_LOWER_RANGE);
			v32 = BCM_CBF(v32, SBTOPCIE_UPPER_RANGE);
			W_REG(sysp->osh, winp->regs.lo32, v32);
		}
#endif /* S2P_FLEX_WINS */
	}

	for (uidx = 0; uidx < SBTOPCIE_USR_MAX; uidx++) {
		usrp              = S2P_USR(sysp, uidx);
		usrp->uidx        = uidx;
		usrp->mode        = SBTOPCIE_MODE_SHARED;
		usrp->widx        = SBTOPCIE_WIN_SYS;
		usrp->enab        = FALSE;
		usrp->stat        = 0U;
		usrp->vals.u64    = 0ULL;
	}

	// If BHM is supported then SYS window will be setup by BHM user sbtopcie_bhm_usr_setup()
	if (bhm_enabled == FALSE)
	{ // Reserve window "0" (SBTOPCIE_WIN_SYS) for SBTOPCIE_USR_SYS user
		uint32 sys_win_len;
		if (PCIECOREREV(corerev) >= 24) {
			sys_win_len = SBTOPCIE_SYS_WIN_LEN_GE24;
		} else {
			sys_win_len = SBTOPCIE_SMALL_WINDOW_SIZE/sysp->tot;
		}

		widx = __s2p_win_allocate(sysp, sys_win_len, FALSE);
		ASSERT(widx == SBTOPCIE_WIN_SYS);
		usrp = S2P_USR(sysp, SBTOPCIE_USR_SYS);
		usrp->widx = widx;
		usrp->enab = TRUE;

		winp = S2P_WIN(sysp, widx);
		winp->usrp = usrp;
	}

#ifdef BCM_HMOSCB
	// If BHM is supported then middle window will be setup by
	// SBTOPCIE_USR_BHMRAC user at hme_bhm_alloc()
	// Otherwise setup it here.
	if (!bhm_enabled) {
		// Reserve middle PCIE window for SBTOPCIE_USR_SCB user
		int32 hmoscb_max, hmoscb_bytes;

		ASSERT(PCIECOREREV(corerev) >= 131);
		STATIC_ASSERT(HME_HMOSCB_BYTES <= SBTOPCIE_SYS_MIDDLE_LEN_GE131);

		if ((hmoscb_max = getintvar(NULL, "hmoscb_max")) > 0) {
			hmoscb_bytes = hmoscb_max * HMOSCB_IPC_HME_SCB_SIZE;
		} else {
			hmoscb_bytes = HME_HMOSCB_BYTES;
		}
		ASSERT(hmoscb_bytes <= SBTOPCIE_SYS_MIDDLE_LEN_GE131);

		widx = __s2p_win_allocate(sysp, hmoscb_bytes, TRUE);
		ASSERT(widx == SBTOPCIE_WIN_SCB);
		usrp = S2P_USR(sysp, SBTOPCIE_USR_SCB);
		usrp->widx = widx;
		usrp->enab = TRUE;
		usrp->mode = SBTOPCIE_MODE_PRIVATE;

		winp = S2P_WIN(sysp, widx);
		winp->usrp = usrp;
		ASSERT(winp->base == SBTOPCIE_WIN_SCB_BASE_GE131);
	}
#endif /* BCM_HMOSCB */

#ifdef DONGLEBUILD
	(void)hnd_cons_add_cmd("s2p", s2p_cmd, NULL);
#endif /* DONGLEBUILD */

	printf("S2P Service Initialization\n"
		   "S2P: corerev %u coreid %u sbpcieregs %p windows %u\n",
		   corerev, coreid, regs, sysp->tot);

	return sysp->tot;
}   // sbtopcie_init()

static uintptr
_sbtopcie_setup S2PFNARGS(uint32 uidx, uint64 haddr_u64, size_t size, uint32 mode,
	bool middle_window)
{
	int         widx;
	s2p_win_t * winp;
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR(sysp, uidx);
	uintptr     daddr_uptr = SBTOPCIE_ADDR_INV;
	uint32      offset_mask;

	S2P_ASSERT((uidx < SBTOPCIE_USR_MAX) && (mode < SBTOPCIE_MODE_MAX));
	printf("S2P: setup %s lo 0x%08x hi 0x%08x size %u %s " S2P_CALL_FMT "\n",
	       s2p_usr_name[uidx], U64_TO_LO32(haddr_u64), U64_TO_HI32(haddr_u64),
	       (uint32)size, s2p_mode_name[mode], S2P_CALL_SITE);

	S2P_ASSERT(sysp->tot != 0); // not yet attached
	S2P_ASSERT((usrp->enab == 0) || (usrp->mode == mode));

	if (middle_window) {
		offset_mask = sysp->middle_win_offset_mask;
	} else {
		offset_mask = sysp->small_win_offset_mask;
	}
	/* For Flexible windows, range is set to the requested size so
	 * validate the range only for fixed window.
	 * HMOSCB uses middle window, so range is not an issue.
	 */

	if ((S2P_FLEX_WINS_ENAB(sysp) == FALSE) && (!middle_window) &&
		(__s2p_range(offset_mask + 1, offset_mask,
			U64_TO_LO32(haddr_u64), size) == FALSE)) {
		printf("S2P: window overflow failure" S2P_CALL_FMT "\n",
			S2P_CALL_SITE);
		S2P_ASSERT(0);
		goto setup_failure;
	}

	/* Assign a window to a user based on requested mode */
	if (mode == SBTOPCIE_MODE_SHARED) {
		widx = SBTOPCIE_WIN_SYS;
		winp = S2P_WIN(sysp, widx);
		goto setup_win_done; // SBTOPCIE_WIN_SYS is reserved for shared mode
	}

	if (usrp->enab == TRUE) {
		widx = usrp->widx; // reuse previously allocated window
		S2P_ASSERT((widx > SBTOPCIE_WIN_SYS) && (widx < SBTOPCIE_WIN_MAX));

		winp = S2P_WIN(sysp, widx);
		S2P_ASSERT(size <= winp->len);	// Requested size should fit in window
		S2P_ASSERT(winp->usrp == usrp);

	} else {
		widx = __s2p_win_allocate(sysp, size, middle_window); // allocate a new window
		if ((usrp->uidx != SBTOPCIE_USR_BHM_1) && (widx <= SBTOPCIE_WIN_SYS)) {
			printf("S2P: window resource allocation failure\n");
			_sbtopcie_dump(sysp);
			goto setup_failure;
		}
		S2P_ASSERT(widx < SBTOPCIE_WIN_MAX);
		winp = S2P_WIN(sysp, widx);
	}

setup_win_done:

	// Configure a translation window and attach to user
	__s2p_win_config(sysp, winp, haddr_u64, usrp);

	// Configure a user and attach to window. widx could be SBTOPCIE_WIN_SYS
	__s2p_usr_config(sysp, usrp, haddr_u64, mode, widx);
	usrp->enab = TRUE;

	// Translate by adding the haddr offset to the SB window base
	daddr_uptr = __s2p_map_haddr_64(sysp, winp, haddr_u64);

	/* Restore the Shared window to SYS user */
	if (mode == SBTOPCIE_MODE_SHARED) {
		__s2p_win_sys_restore(sysp);
	}

	usrp->stat++;

setup_failure:
	return daddr_uptr;

}   // _sbtopcie_setup()

uintptr
sbtopcie_setup S2PFNARGS(uint32 uidx, uint64 haddr_u64, size_t size, uint32 mode)
{
	bool middle_window = FALSE;

#ifdef BCM_HMOSCB
	if (uidx == SBTOPCIE_USR_SCB)
		middle_window = TRUE;
#endif

	return _sbtopcie_setup(uidx, haddr_u64, size, mode, middle_window);

}   // sbtopcie_setup()

uintptr
sbtopcie_setup_middle S2PFNARGS(uint32 uidx, uint64 haddr_u64, size_t size, uint32 mode)
{
	return _sbtopcie_setup(uidx, haddr_u64, size, mode, TRUE);

}   // sbtopcie_setup_middle()

uintptr // Translate a PCIE Memory address into a SB managed window
sbtopcie_translate S2PFNARGS(uint32 uidx, uint64 haddr_u64, size_t bytes)
{
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR(sysp, uidx);
	s2p_win_t * winp;
	uintptr     daddr_uptr = SBTOPCIE_ADDR_INV;

	S2P_ASSERT(uidx < SBTOPCIE_USR_MAX);

	if (usrp->enab == FALSE) {
		S2P_ASSERT(usrp->enab == TRUE);
		goto translate_failure;
	}
#if defined(DONGLEBUILD)
	if (sbtopcie_valid(uidx, haddr_u64, bytes) == FALSE)
#else /* ! DONGLEBUILD */
	if (sbtopcie_valid(unit, uidx, haddr_u64, bytes) == FALSE)
#endif /* ! DONGLEBUILD */

	{
		printf("S2P: translate failed %s hi 0x%08x lo 0x%08x bytes %d",
			s2p_usr_name[uidx], U64_TO_HI32(haddr_u64),
			U64_TO_LO32(haddr_u64), (uint32)bytes);
		_sbtopcie_dump(sysp);
		ASSERT(0);
		goto translate_failure;
	}

	winp    = S2P_WIN(sysp, usrp->widx);

	// Translate by adding the haddr offset to the SB window base address
	daddr_uptr = __s2p_map_haddr_64(sysp, winp, haddr_u64);
	usrp->stat++;

translate_failure:

	S2P_DEBUG(printf("S2P: translate %s lo 0x%08x hi 0x%08x daddr32 0x%08x"
			         S2P_CALL_FMT "\n", s2p_usr_name[uidx],
			         U64_TO_LO32(haddr_u64), U64_TO_HI32(haddr_u64),
			         (uint32)daddr_uptr, S2P_CALL_SITE));

	return daddr_uptr;

}   // sbtopcie_translate()

bool // Test whether a host address is in user's window
sbtopcie_valid S2PFNARGS(uint32 uidx, uint64 haddr_u64, size_t bytes)
{
	bool        is_valid = FALSE;
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR(sysp, uidx);
	s2p_win_t * winp = S2P_WIN(sysp, usrp->widx);
	uint32      win_len;

	S2P_ASSERT(uidx < SBTOPCIE_USR_MAX);

	// Check whether an address falls in the configured translation window
	if (usrp->enab == 0) goto not_valid;
	if (usrp->vals.hi32 != U64_TO_HI32(haddr_u64)) goto not_valid;

	win_len = winp->len;
#if defined(HNDBHM) && !defined(S2P_FLEX_WINS)
	/* BHM memory might be covered by two fixed contiguous windows
	 * so adjust the BHM window range.
	 */
	if (uidx == SBTOPCIE_USR_BHM_1) {
		s2p_usr_t * bhm_2_usrp = S2P_USR(sysp, SBTOPCIE_USR_BHM_2);
		if (bhm_2_usrp->enab) {
			win_len += winp->len;
		}
	}
#endif /* HNDBHM && !S2P_FLEX_WINS */

	if (__s2p_range(win_len, winp->offset_mask, U64_TO_LO32(haddr_u64), bytes) == FALSE)
		goto not_valid;

#if defined(S2P_FLEX_WINS)
	if (S2P_FLEX_WINS_ENAB(sysp)) {
		/* Check whether requested Host address range fits is configured
		 * SB window host address range
		 */
		if (U64_TO_LO32(haddr_u64) < usrp->vals.lo32) goto not_valid;
		if (((U64_TO_LO32(haddr_u64) + bytes) -
			(usrp->vals.lo32 & winp->upperaddress_mask)) > winp->len) goto not_valid;
	} else
#endif /* S2P_FLEX_WINS */
	{
		/* Check whether Host base address match */
		if ((usrp->vals.lo32 & winp->upperaddress_mask) !=
			(U64_TO_LO32(haddr_u64) & winp->upperaddress_mask)) {
			goto not_valid;
		}
	}

	is_valid = TRUE;

not_valid:

	S2P_DEBUG(
		printf("S2P: valid %s lo 0x%08x hi 0x%08x %s lo 0x%08x hi 0x%08x "
			         "bytes %u" S2P_CALL_FMT "\n",
			         s2p_usr_name[uidx], usrp->vals.lo32, usrp->vals.hi32,
			         is_valid ? "~~" : "!~",
			         U64_TO_LO32(haddr_u64), U64_TO_HI32(haddr_u64),
			         (uint32)bytes, S2P_CALL_SITE));
	usrp->stat++;

	return is_valid;

}   // sbtopcie_valid()

void // Switch the system window to a specified user that was setup as shared
sbtopcie_switch S2PFNARGS(uint32 uidx)
{
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR(sysp, uidx);
	s2p_win_t * winp = S2P_WIN_SYS(sysp);

	S2P_ASSERT((uidx < SBTOPCIE_USR_MAX) && (usrp->enab == TRUE));
	S2P_DEBUG(printf("S2P: switch %s" S2P_CALL_FMT "\n",
	                 s2p_usr_name[uidx], S2P_CALL_SITE));

	ASSERT(usrp->mode == SBTOPCIE_MODE_SHARED);
	S2P_ASSERT(usrp->widx == SBTOPCIE_WIN_SYS);

	__s2p_win_config(sysp, winp, usrp->vals.u64, usrp);

	usrp->stat++;
}   // sbtopcie_switch()

void // Restore the system window
sbtopcie_restore S2PFNARGS(uint32 uidx)
{
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR(sysp, uidx);
	s2p_win_t * winp = S2P_WIN_SYS(sysp);

	S2P_ASSERT((uidx < SBTOPCIE_USR_MAX) && (usrp->enab == TRUE));
	S2P_ASSERT(usrp->mode == SBTOPCIE_MODE_SHARED);
	S2P_ASSERT(usrp->widx == SBTOPCIE_WIN_SYS);
	S2P_DEBUG(printf("S2P: restore %s" S2P_CALL_FMT "\n",
	                 s2p_usr_name[uidx], S2P_CALL_SITE));

	BCM_REFERENCE(usrp);
	BCM_REFERENCE(winp);

	__s2p_win_sys_restore(sysp);

	usrp->stat++;
}   // sbtopcie_restore()

#if defined(HNDBHM)
/**
 * Setup SBTOPCIE private window for BHM region
 *
 * The system owned window SBTOPCIE_WIN_SYS will be mapped to BHM region.
 *
 * If flexible windows are not supported (PCIECOREREV < 133) and BHM size
 * exceeds SBTOPCIE window boundary (32MB) then two contiguous SBTOPCIE
 * windows are reserved for BHM region.
 *
 * LIMITATION
 * - Max two fixed SBTOPCIE windows should cover BHM region
 *
 * CAUTION:
 * SBTOPCIE_WIN_SYS is also used by shared, unregistered users and will
 * remap the SYS window.
 * So, after the use application has to restore the SYS windown to BHM memory
 */
int
sbtopcie_bhm_usr_setup(uint64 bhm_haddr_u64, uint32 bhm_size)
{
	s2p_sys_t * sysp = S2P_SYS();
	uint32 bhm_2_offset = 0;

#if !defined(S2P_FLEX_WINS)
	uint32	small_win_len;
	uint32	haddr_lo32;
	uint32	bhm_1_size;
	uint32	bhm_2_size = 0;
	uint64	bhm_2_haddr_u64 = 0;

	small_win_len	= SBTOPCIE_SMALL_WINDOW_SIZE / sysp->tot;
	haddr_lo32	= U64_TO_LO32(bhm_haddr_u64);

	/* If requested bytes cross the S2P fixed size window boundary then break the
	 * BHM memory region and reserve two contiguous S2P windows for BHM memory
	 */
	if (((haddr_lo32 & sysp->small_win_offset_mask) + bhm_size) > small_win_len) {
		bhm_1_size	= small_win_len - (haddr_lo32 &  sysp->small_win_offset_mask);

		bhm_2_size	= bhm_size - bhm_1_size;
		bhm_2_haddr_u64 = bhm_haddr_u64 + bhm_1_size;
		bhm_2_offset	= bhm_1_size;

		bhm_size	= bhm_1_size;
	}
#else /* S2P_FLEX_WINS */

	/* In Flexible window mode, set SYS window length to min of 32MB so there is no
	 * change in behaviour of "Generic System Service for unregistered users"
	 */
	bhm_size = MAX(bhm_size, SBTOPCIE_SYS_WIN_LEN_GE24);
#endif /* S2P_FLEX_WINS */

	if (sbtopcie_setup(SBTOPCIE_USR_BHM_1, bhm_haddr_u64, bhm_size,
			SBTOPCIE_MODE_PRIVATE) == SBTOPCIE_ADDR_INV) {
		printf("%s: S2P window setup for BHM_1 region failed\n", __FUNCTION__);
		return BCME_ERROR;
	}

	{ // Validate BHM_1 window setup
		s2p_usr_t * usrp = S2P_USR(sysp, SBTOPCIE_USR_BHM_1);

		/* BHM_1 should use S2P system window */
		if ((usrp != S2P_USR(sysp, SBTOPCIE_USR_SYS)) ||
			usrp->widx != SBTOPCIE_WIN_SYS) {
			printf("%s: Invalid BHM window setup; uidx %d widx %d\n",
				__FUNCTION__, usrp->uidx, usrp->widx);
			return BCME_ERROR;
		}
	}

#if !defined(S2P_FLEX_WINS)
	/* If crossed boundary then reserve second S2P window */
	if (bhm_2_size) {

		haddr_lo32	= U64_TO_LO32(bhm_2_haddr_u64);
		/* Max two fixed SBTOPCIE windows should cover BHM region */
		if (((haddr_lo32 & sysp->small_win_offset_mask) + bhm_2_size) > small_win_len) {
			printf("%s: ERROR: BHM memory needs more than two SBTOPCIE windows\n"
				"small_win_len %d bhm_size %d bhm_1_size %d bhm_2_size %d\n",
				__FUNCTION__, small_win_len, bhm_size,
				bhm_1_size, bhm_2_size);
			printf("BHM_1 " HADDR64_FMT " BHM_2 " HADDR64_FMT "\n",
				HADDR_U64_VAL(bhm_haddr_u64), HADDR_U64_VAL(bhm_2_haddr_u64));
			return BCME_ERROR;
		}

		if (sbtopcie_setup(SBTOPCIE_USR_BHM_2, bhm_2_haddr_u64, bhm_2_size,
				SBTOPCIE_MODE_PRIVATE) == SBTOPCIE_ADDR_INV) {
			printf("%s: S2P window setup for BHM_2 region failed\n", __FUNCTION__);
			return BCME_ERROR;
		}

		{ // Validate BHM_2 window setup
			s2p_usr_t * usrp = S2P_USR(sysp, SBTOPCIE_USR_BHM_2);

			/* BHM memory should be covered by contiguous windows */
			if (usrp->widx != (SBTOPCIE_WIN_SYS + 1)) {
				printf("%s: Invalid BHM bhm_2 widx %d\n",
					__FUNCTION__, usrp->widx);
				return BCME_ERROR;
			}
		}
	}
#endif /* ! S2P_FLEX_WINS */

	return bhm_2_offset;
}

int
sbtopcie_bhmrac_usr_setup(uint64 bhmmid_haddr_u64, uint32 bhmmid_size)
{
	s2p_sys_t * sysp = S2P_SYS();

	if (PCIECOREREV(sysp->buscorerev) >= 131) {
		s2p_usr_t * usrp;

		/* Set SYS window length to min of 32MB so there is no
		 * change in behaviour of "Generic System Service for unregistered users"
		 */
		if (sbtopcie_setup_middle(SBTOPCIE_USR_BHMRAC, bhmmid_haddr_u64,
			bhmmid_size, SBTOPCIE_MODE_PRIVATE) == SBTOPCIE_ADDR_INV) {
			printf("%s: S2P window setup for BHMRAC region failed\n", __FUNCTION__);
			return BCME_ERROR;
		}

		/* Validate RAC user window setup
		 * RAC user should use S2P middle window
		 */
		usrp = S2P_USR(sysp, SBTOPCIE_USR_BHMRAC);
		if ((usrp != S2P_USR(sysp, SBTOPCIE_USR_BHMRAC)) ||
			usrp->widx != SBTOPCIE_SYS_MIDDLE_WIN_GE131) {
			printf("%s: Invalid BHMRAC window setup; uidx %d widx %d\n",
				__FUNCTION__, usrp->uidx, usrp->widx);
			return BCME_ERROR;
		}

		return BCME_OK;
	}

	return BCME_ERROR;
}
#endif /* HNDBHM */

// +--------------------------------------------------------------------------+
//  Generic System Service for unregistered users
// +--------------------------------------------------------------------------+
void // Programmed IO access 1 Byte, 2 Byte or 4 Byte using sbtopcie
sbtopcie_pio S2PFNARGS(uintptr daddr_uptr, uint64 haddr_u64, size_t pio_size, uint32 dir)
{
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR_SYS(sysp);
	s2p_win_t * winp = S2P_WIN_SYS(sysp);

	uintptr     sb_uptr;  // remap haddr_u64 into sbtopcie window
	s2p_ptr_t   src, dst; // *(dst.p##) = *(src.p##)
	size_t      rem_bytes = 0;
	uint32      haddr_lo32;

sbtopcie_pio_continue:
	haddr_lo32 = U64_TO_LO32(haddr_u64);

	/* If requested bytes cross the sbtopcie window boundary then
	 * break the request and perform sbtopcie copy in multiple iterations.
	 */
	if (((haddr_lo32 & winp->offset_mask) + pio_size) > winp->len) {
		rem_bytes = pio_size - (winp->len - (haddr_lo32 & winp->offset_mask));
		pio_size = pio_size - rem_bytes;
	}

	__s2p_win_config(sysp, winp, haddr_u64, usrp);
	sb_uptr      = __s2p_map_haddr_64(sysp, winp, haddr_u64);

	if (dir == SBTOPCIE_DIR_H2D) {
		src.uptr = sb_uptr;
		dst.uptr = daddr_uptr;
	} else {
		src.uptr = daddr_uptr;
		dst.uptr = sb_uptr;
	}

	// 6726B0 RC12 WarpCore WAR: Do the H2D write before D2H write
#if defined(BCMQT) && defined(S2P_6726B0_PIO_RB_WAR)
	if (dir == SBTOPCIE_DIR_D2H) {
		uint64 local_u64;
		s2p_ptr_t local;

		local.uptr = (uintptr)&local_u64;

		S2P_DEBUG(printf("S2P: pio *(%p) = *(%p) %u bytes" S2P_CALL_FMT "\n",
		                 local.vptr, dst.vptr, (uint32)pio_size, S2P_CALL_SITE));

		switch (pio_size) {
			case 1 : *(local.p8)  = *(dst.p8);  break;
			case 2 : *(local.p16) = *(dst.p16); break;
			case 4 : *(local.p32) = *(dst.p32); break;
			case 8 : *(local.p64) = *(dst.p64); break; // PCIE WRAP ?
			default: ASSERT(0);               break;
		}

		__asm__ __volatile__("dsb");
		__asm__ __volatile__("isb");
	}
#endif /* BCMQT && S2P_6726B0_PIO_RB_WAR */

	S2P_DEBUG(printf("S2P: pio *(%p) = *(%p) %u bytes" S2P_CALL_FMT "\n",
	                 dst.vptr, src.vptr, (uint32)pio_size, S2P_CALL_SITE));

	switch (pio_size) {
		case 1 : *(dst.p8)  = *(src.p8);  break;
		case 2 : *(dst.p16) = *(src.p16); break;
		case 4 : *(dst.p32) = *(src.p32); break;
		case 8 : *(dst.p64) = *(src.p64); break; // PCIE WRAP ?
		default: ASSERT(0);               break;
	}

	if (rem_bytes) {
		haddr_u64 += pio_size;
		daddr_uptr += pio_size;
		pio_size = rem_bytes;
		rem_bytes = 0;
		goto sbtopcie_pio_continue;
	}

	__s2p_win_sys_restore(sysp); // Restore the Shared window to SYS user

	usrp->stat++;

}   // sbtopcie_pio()

void // Copy 32bit words using sbtopcie
sbtopcie_cpy32 S2PFNARGS(uintptr daddr_uptr, uint64 haddr_u64, uint32 words, uint32 dir)
{
	uint32      idx;
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR_SYS(sysp);
	s2p_win_t * winp = S2P_WIN_SYS(sysp);

	uintptr     sb_uptr;  // remap haddr_u64 into sbtopcie window
	s2p_ptr_t   src, dst; // *(dst.p##) = *(src.p##)
	size_t      rem_bytes = 0;
	uint32      haddr_lo32;

sbtopcie_cpy32_continue:
	haddr_lo32 = U64_TO_LO32(haddr_u64);

	/* If requested bytes cross the sbtopcie window boundary then
	 * break the request and perform sbtopcie copy in multiple iterations.
	 */
	if (((haddr_lo32 & winp->offset_mask) + (words * sizeof(uint32))) > winp->len) {
		rem_bytes = (words * sizeof(uint32)) -
			(winp->len - (haddr_lo32 & winp->offset_mask));
		words = words - (rem_bytes/sizeof(uint32));
	}

	__s2p_win_config(sysp, winp, haddr_u64, usrp);

	sb_uptr      = __s2p_map_haddr_64(sysp, winp, haddr_u64);

	if (dir ==  SBTOPCIE_DIR_H2D) { // src[host] >>  dst[dngl]
		src.uptr = sb_uptr;         // src[host] via sbtopcie map of haddr_u64
		dst.uptr = daddr_uptr;      // dst[dngl]
	} else {                        // src[dngl] >> dst[host]
		src.uptr = daddr_uptr;      // src[dngl]
		dst.uptr = sb_uptr;         // dst[host] via sbtopcie map of haddr_u64
	}

	S2P_DEBUG(printf("S2P: cpy32 *(%p) = *(%p) x %u words" S2P_CALL_FMT "\n",
	                 dst.vptr, src.vptr, words, S2P_CALL_SITE));

	// if words is a multiple of 8, use ldmia, stmia with 8 registers.
	//    rte_memcpy32(dst.vptr, src.vptr, words >> 3) bcmlibarm.h
	for (idx = 0; idx < words; idx++) {
		// 4-Byte aligned copy, of 4-Byte words
		dst.p32[idx] = src.p32[idx];
	}

	if (rem_bytes) {
		haddr_u64 += (words * sizeof(uint32));
		daddr_uptr += (words * sizeof(uint32));
		words = rem_bytes/sizeof(uint32);
		rem_bytes = 0;
		goto sbtopcie_cpy32_continue;
	}

	__s2p_win_sys_restore(sysp); // Restore the Shared window to SYS user

	usrp->stat++;

}   // sbtopcie_cpy32()

void // Copy bytes using sbtopcie
sbtopcie_cpy S2PFNARGS(uintptr daddr_uptr, uint64 haddr_u64, size_t bytes, uint32 dir)
{
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR_SYS(sysp);
	s2p_win_t * winp = S2P_WIN_SYS(sysp);

	uintptr     sb_uptr;  // remap haddr_u64 into sbtopcie window
	s2p_ptr_t   src, dst; // *(dst.p##) = *(src.p##)
	size_t      rem_bytes = 0;
	uint32      haddr_lo32;

sbtopcie_cpy_continue:
	haddr_lo32 = U64_TO_LO32(haddr_u64);

	/* If requested bytes cross the sbtopcie window boundary then
	 * break the request and perform sbtopcie copy in multiple iterations.
	 */
	if (((haddr_lo32 & winp->offset_mask) + bytes) > winp->len) {
		rem_bytes = bytes - (winp->len - (haddr_lo32 & winp->offset_mask));
		bytes = bytes - rem_bytes;
	}

	__s2p_win_config(sysp, winp, haddr_u64, usrp);

	sb_uptr      = __s2p_map_haddr_64(sysp, winp, haddr_u64);

	if (dir ==  SBTOPCIE_DIR_H2D) { // src[host] >> dst[dngl]
		src.uptr = sb_uptr;         // src[host] via sbtopcie map
		dst.uptr = daddr_uptr;      // dst[dngl[
	} else {                        // src[dngl] >> dst[host]
		src.uptr = daddr_uptr;      // src[dngl]
		dst.uptr = sb_uptr;         // dst[host] via sbtopcie map
	}

	S2P_DEBUG(printf("S2P: cpy *(%p) = *(%p) x %u bytes" S2P_CALL_FMT "\n",
	                 dst.vptr, src.vptr, (uint32)bytes, S2P_CALL_SITE));

	memcpy((void *)dst.uptr, (void *)src.uptr, bytes);

	if (rem_bytes) {
		haddr_u64 += bytes;
		daddr_uptr += bytes;
		bytes = rem_bytes;
		rem_bytes = 0;
		goto sbtopcie_cpy_continue;
	}

	__s2p_win_sys_restore(sysp); // Restore the Shared window to SYS user

	usrp->stat++;

}   // sbtopcie_cpy()

void // Print Host Memory using sbtopcie
sbtopcie_print S2PFNARGS(uint64 haddr_u64, size_t bytes)
{
	s2p_sys_t * sysp = S2P_SYS();
	s2p_usr_t * usrp = S2P_USR_SYS(sysp);
	s2p_win_t * winp = S2P_WIN_SYS(sysp);

	uint32      i;
	uint8     * sb_mem; // map host memory haddr_u64 into sbtopcie window
	size_t      rem_bytes = 0;
	uint32      haddr_lo32;

sbtopcie_print_continue:
	haddr_lo32 = U64_TO_LO32(haddr_u64);

	/* If requested bytes cross the sbtopcie window boundary then
	 * break the request and perform sbtopcie print in multiple iterations.
	 */
	if (((haddr_lo32 & winp->offset_mask) + bytes) > winp->len) {
		rem_bytes = bytes - (winp->len - (haddr_lo32 & winp->offset_mask));
		bytes = bytes - rem_bytes;
	}

	__s2p_win_config(sysp, winp, haddr_u64, usrp);
	sb_mem           = (uint8*)__s2p_map_haddr_64(sysp, winp, haddr_u64);

	printf("S2P: Host Mem Dump @ lo 0x%08x hi 0x%08x sb_mem %p bytes %u :",
		U64_TO_LO32(haddr_u64), U64_TO_HI32(haddr_u64), sb_mem, (uint32)bytes);

	for (i = 0; i < bytes; ++i)
	{
		if ((i % 16) == 0)
			printf("\n\t%3u.\t", i);
		printf("%02x ", sb_mem[i]);
	}

	if (rem_bytes) {
		haddr_u64 += bytes;
		bytes = rem_bytes;
		rem_bytes = 0;
		goto sbtopcie_print_continue;
	}

	printf("\n");

	__s2p_win_sys_restore(sysp); // Restore the Shared window to SYS user

	usrp->stat++;

}   // sbtopcie_print()
