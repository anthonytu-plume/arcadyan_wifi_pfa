/*
 * <:copyright-BRCM:2025:DUAL/GPL:standard
 *
 *    Copyright (c) 2025 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 *
 */

#ifndef __BCM_LIB_H_INCLUDED__
#define __BCM_LIB_H_INCLUDED__

#include <linux/kernel.h>
#include <linux/prefetch.h>

/**
 * -------------------------------------------------------------------------- *
 *
 *  Section Library: L1 Cache Utilities
 *
 *  AArch64 ARMv8 CortexA53, CortexA55
 *  +   All prefetches target the L1 cache level
 *  +   Implements __asm__ __volatile__("prfm <type>level<policy>, %a0\n"
 *                                       : : "p" (ptr));
 *  +   Type of Prefetch
 *      -   Prefetch for Load <pld>
 *      -   Prefetch for Instruction <pli>
 *      -   Prefetch for Store <pst>
 *  +   Target Cache Level: l1=default, l2, l3 or System Level Cache (slc)
 *  +   Cache Retention Policy: <strm> (non-temporal) or <keep=*3> (temporal)
 *
 *  __builtin_prefetch(prefetch_addr,  rw[*0=RD 1=WR], locality[0=no *3=high])
 *  __builtin_prefetch(prefetch_addr); rw=RD           locality=high
 *
 *  Note: Prefetch instructions are hints only. The CPU is not obligated to
 *  perform the prefetch and may ignore the hint. The exact behavior and
 *  cache level affected are implementation-defined. In ARMv7, 'pldw'
 *  is specifically for SMP systems to acquire cache line ownership for writes.
 *
 * -------------------------------------------------------------------------- *
 */
typedef enum l1_pref_hint /* ARM Arch allows the processor to ignore a hint */
{                                   /*  AArch64     AArch32  */
	l1_pref_ld_data_keep_c  = 0,    /* pldl1keep    pld      */
	l1_pref_ld_data_strm_c  = 1,    /* pldl1strm    pld -O3  */
	l1_pref_st_data_keep_c  = 2,    /* pstl1keep    pldw SMP */
	l1_pref_st_data_strm_c  = 3,    /* pstl1strm    pldw -O3 */
	l1_pref_ld_text_keep_c  = 4,    /* plil1keep    noop     */
	l1_pref_ld_text_strm_c  = 5,    /* plil1strm    noop     */
	l1_pref_hint_last       = 6
} l1_pref_hint_t;

/* __always_inline, compile-time constant propagation, dead-code elimination */
static inline void __attribute__((always_inline))
l1_prefetch(const void *ptr, const l1_pref_hint_t l1_pref_hint_c)
{
	switch (l1_pref_hint_c) {
#if defined(CONFIG_ARM64)
	/* --- BGN --- AArch64 ARMv8: CortexA53, CortexA55 --------------------- */

	/* Form: __asm__ __volatile__("prfm <type>l1<policy>%a0\n" :: "p" (ptr)) */

	case l1_pref_ld_data_keep_c:
		__asm__ __volatile__("prfm pldl1keep, %a0\n" : : "p" (ptr));
		return; /* __builtin_prefetch(ptr, rw=0, locality=3=l1 2=l2,1=l3 */
	case l1_pref_ld_data_strm_c:
		__asm__ __volatile__("prfm pldl1strm, %a0\n" : : "p" (ptr));
		return; /* __builtin_prefetch(ptr, rw=0, locality=0 */
	case l1_pref_st_data_keep_c:
		__asm__ __volatile__("prfm pstl1keep, %a0\n" : : "p" (ptr));
		return; /* __builtin_prefetch(ptr, rw=1, locality=3=l1 2=l2 1=l3 */
	case l1_pref_st_data_strm_c:
		__asm__ __volatile__("prfm pstl1strm, %a0\n" : : "p" (ptr));
		return; /* __builtin_prefetch(ptr, rw=1, locality=0 */
	case l1_pref_ld_text_keep_c:
		__asm__ __volatile__("prfm plil1keep, %a0\n" : : "p" (ptr));
		return; /* __builtin_prefetch(ptr, rw=0, locality=3) text sgmnt */
	case l1_pref_ld_text_strm_c:
		__asm__ __volatile__("prfm plil1strm, %a0\n" : : "p" (ptr));
		return;  /* no explicit __builtin_prefetch() for text segment */
	/* --- END --- AArch64 ARMv8: CortexA53, CortexA55 --------------------- */

#elif defined(CONFIG_CPU_V7)
	/* --- BGN --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 ------------ */

	/* Form: __asm__ __volatile__("pld\t%a0" :: "p" (ptr)); */

	/* ARMv7 pld does not distinguish keep vs strm,  No prefetch instr */

	case l1_pref_ld_data_keep_c:
	case l1_pref_ld_data_strm_c:
		__asm__ __volatile__("pld\t%a0" :: "p" (ptr));
		return;  /* __builtin_prefetch(ptr, rw=0, locality=dont-care */

	case l1_pref_st_data_keep_c:
	case l1_pref_st_data_strm_c:
#if defined(CONFIG_SMP)
		/* In SMP, acquire exclusive access to cache line from other cores,
		 * with intent to write. Use pldw. This helps reduce cache coherence
		 * overhead by initiating an RFO (Read-for-Ownership) early.
		 * Equivalent to pstl1keep/strm on AArch64.
		 */
		__asm__ __volatile__(
			".arch_extension mp\n"
		__ALT_SMP_ASM("pldw    %a0", "pld     %a0")  :: "p" (ptr));
#else  /* ! CONFIG_SMP */
		/* No need to acquire exclusive access, in Non-SMP. Use pld */
		__asm__ __volatile__("pld\t%a0" :: "p" (ptr));
#endif /* ! CONFIG_SMP */
		return;  /* __builtin_prefetch(ptr, rw=1, locality=dont-care */

	case l1_pref_ld_text_keep_c:
	case l1_pref_ld_text_strm_c:
		return;  /* noop */

	/* --- END --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 ------------ */

#else   /* Non ARM platform, no support presently */
	case l1_pref_ld_data_keep_c:
	case l1_pref_ld_data_strm_c:
	case l1_pref_st_data_keep_c:
	case l1_pref_st_data_strm_c:
	case l1_pref_ld_text_keep_c:
	case l1_pref_ld_text_strm_c:
		__builtin_prefetch(ptr);
		return;  /* noop */
#endif  /* Non-ARM unsupported CPU architecture */

	default:
		__builtin_unreachable();
	}   /* switch (l1_pref_hint_c) */

} /* l1_prefetch(ptr, l1_pref_hint_c) */


/**
 * -------------------------------------------------------------------------- *
 *
 *  Section Library: Memory Utilities with 16B copy or 16B zero operations
 *  +   memcpy16_align8(dst, src, memcpy16_bytes_c)
 *  +   memzero16_align8(dst, memzero16_bytes_c)
 *
 *  When CONFIG_KASAN is defined, these optimized functions
 *  are redirected to standard kernel memory functions to ensure proper
 *  instrumentation and error detection by the sanitizers.
 *
 *  API Note:
 *  Caller is responsible to ensure that the runtime pointers src and dst
 *  are 8Byte aligned.
 *
 * -------------------------------------------------------------------------- *
 */

/* If KASAN is enabled, use standard instrumented memory functions */
#if defined(CONFIG_KASAN)

#define memcpy16_align8(dst, src, size)  memcpy((dst), (src), (size))
#define memzero16_align8(dst, size)      memset((dst), 0, (size))

#else  /* ! CONFIG_KASAN */

/**
 * -------------------------------------------------------------------------- *
 *
 *  memcpy16_align8() Copies a specified number of Bytes,
 *  +   in units of "16Byte multiple" chunks
 *  +   from an 8Byte aligned source to a 8Byte aligned destination.
 *
 *  Leverage Post Increment ARM instructions with 16B operations
 *  +   AArch64: load store pair ldp,stp isa, with post increment of address
 *  +   AArch32: ldmia,stmia {r0, r1, r2, r3} registers, with post increment
 *
 *  When __OPTIMIZE__ is defined (i.e. -O1 -O2 -O3 builds), and memcpy16_bytes_c
 *  is <= 64 Bytes, an optimized unrolled loop implementation is used.
 *  +   Optimization leverages 16 Byte multiples: 16, 32, 48 and 64
 *  +   Optimization loop-unrolling is applied for -O1, -O2, -O3 builds.
 *
 * -------------------------------------------------------------------------- *
 */
static inline void __attribute__((always_inline))
memcpy16_align8(void * dst, const void * src, const size_t memcpy16_bytes_c)
{
    /* BCM_ASSERT_A(IS_ALIGNED((uintptr_t)src, 8)); */
    /* BCM_ASSERT_A(IS_ALIGNED((uintptr_t)dst, 8)); */

#if defined(__OPTIMIZE__)   /* [-O1 -O2 -O3]: use loop unrolling */
	if (memcpy16_bytes_c <= 64)
	{
		/* cast to appropriate pointer type for Arm Arch assembly */
#if defined (CONFIG_ARM64)
		/* --- BGN --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ------- */
		const unsigned long * s = (const unsigned long *)src; /* AArch64 ISA */
			  unsigned long * d =       (unsigned long *)dst; /* AArch64 ISA */

		/* Sequence: load 64bit pair[ldp x0 x1], store 64bit pair[stp x0 x1],
		 * modifying the x0 and x1 addresses.
		 * Switch case fallthrough, with static inline and dead code removal
		 */
		switch (memcpy16_bytes_c)
		{
		case 64: __asm__ __volatile__(          /* copy 1st 16 Bytes */
					"ldp x0, x1, [%1], #16\n"
					"stp x0, x1, [%0], #16\n"
					: "+r" (d), "+r" (s) : : "x0", "x1", "memory"
				);
				fallthrough;   /* for remaining 48 Bytes */
		case 48: __asm__ __volatile__(          /* copy 2nd 16 Bytes */
					"ldp x0, x1, [%1], #16\n"
					"stp x0, x1, [%0], #16\n"
					: "+r" (d), "+r" (s) : : "x0", "x1", "memory"
				);
				fallthrough;   /* for remaining 32 Bytes */
		case 32: __asm__ __volatile__(          /* copy 3rd 16 Bytes */
					"ldp x0, x1, [%1], #16\n"
					"stp x0, x1, [%0], #16\n"
					: "+r" (d), "+r" (s) : : "x0", "x1", "memory"
				);
				fallthrough;   /* for remaining 16 Bytes */
		case 16: __asm__ __volatile__(          /* copy 4th 16 Bytes */
					"ldp x0, x1, [%1], #16\n"
					"stp x0, x1, [%0], #16\n"
					: "+r" (d), "+r" (s) : : "x0", "x1", "memory"
				);
			return;
		default:
			__builtin_unreachable();
		}   /* switch (memcpy16_bytes_c) */
		/* --- END --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ------- */

#elif defined(CONFIG_CPU_V7)
		/* --- BGN --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 ------- */
		const unsigned int * s  = (const unsigned int *)src; /* AArch32 ISA */
			  unsigned int * d  =       (unsigned int *)dst; /* AArch32 ISA */

		switch (memcpy16_bytes_c)
		{
		case 64: __asm__ __volatile__(          /* copy 1st 16 Bytes */
					"ldmia %1!, {r0, r1, r2, r3}\n"
					"stmia %0!, {r0, r1, r2, r3}\n"
					: "+r" (d), "+r" (s)
					: :  "r0", "r1", "r2", "r3", "memory"
				);
				fallthrough;   /* for remaining 48 Bytes */
		case 48: __asm__ __volatile__(          /* copy 2nd 16 Bytes */
					"ldmia %1!, {r0, r1, r2, r3}\n"
					"stmia %0!, {r0, r1, r2, r3}\n"
					: "+r" (d), "+r" (s)
					: : "r0", "r1", "r2", "r3", "memory"
				);
				fallthrough;   /* for remaining 32 Bytes */
		case 32: __asm__ __volatile__(          /* copy 3rd 16 Bytes */
					"ldmia %1!, {r0, r1, r2, r3}\n"
					"stmia %0!, {r0, r1, r2, r3}\n"
					: "+r" (d), "+r" (s)
					: : "r0", "r1", "r2", "r3", "memory"
				);
				fallthrough;   /* for remaining 16 Bytes */
		case 16: __asm__ __volatile__(          /* copy 4th 16 bytes */
					"ldmia %1!, {r0, r1, r2, r3}\n"
					"stmia %0!, {r0, r1, r2, r3}\n"
					: "+r" (d), "+r" (s)
					: : "r0", "r1", "r2", "r3", "memory"
				);
			return;
		default:
			__builtin_unreachable();
		}   /* switch (memcpy16_bytes_c) */
		/* --- END --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 ------- */

#else   /* unknown arch */
		memcpy(dst, src, memcpy16_bytes_c);
#endif  /* unknown arch */

	}   /* if (memcpy16_bytes_c <= 64) */

#else   /* ! __OPTIMIZE__ [-Os -O0] : default loop form */

	/* cast to appropriate pointer type for Arm Arch assembly */
#if defined (CONFIG_ARM64)
	/* --- BGN --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ----------- */
	typedef unsigned long ulong_alias __attribute__((__may_alias__));
	const ulong_alias * s   = (const ulong_alias *)src;
	      ulong_alias * d   =       (ulong_alias *)dst;
	size_t memcpy16_iter    = (memcpy16_bytes_c >> 4);

	while (memcpy16_iter--)         /* 2 x 8Byte registers [x0-x0] */
	{
		__asm__ __volatile__(
			"ldp x0, x1, [%1], #16\n"   /* load  16B *src, post incr src +=16 */
			"stp x0, x1, [%0], #16\n"   /* store 16B *dst, post incr dst +=16 */
			: "+r"(d), "+r"(s)          /* Output : 'd' and 's' modified      */
			:                           /* no operands, as 'd' and 's' are +r */
			: "x0", "x1", "memory"      /* clobbered registers generic memory */
		);
	}
	/* --- END --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ----------- */

#elif defined(CONFIG_CPU_V7)
	/* --- BGN --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 ------------ */
	typedef unsigned int uint_alias __attribute__((__may_alias__));
	const uint_alias * s    = (const uint_alias *)src;
	      uint_alias * d    =       (uint_alias *)dst;
	size_t memcpy16_iter    = (memcpy16_bytes_c >> 4);

	while (memcpy16_iter--)         /* 4 x 4Byte registers [r0-r3] */
	{
		__asm__ __volatile__(
			"ldmia %1!, {r0, r1, r2, r3}\n" /* load  16B, post incr src +=16  */
			"stmia %0!, {r0, r1, r2, r3}\n" /* store 16B, post incr dst +=16  */
			: "+r"(d), "+r"(s)          /* output Input: 'd' and 's' modified */
			:                           /* no seperate input operands         */
			: "r0", "r1", "r2", "r3",   /* clobbered registers r0-r3          */
			  "memory"                  /* clobbered memory, not incld cc     */
		);
	}
	/* --- END --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 ------------ */

#else
	memcpy(dst, src, memcpy16_bytes_c);
#endif

#endif  /* ! __OPTIMIZE__ [-Os -O0] : default loop form */

} /* memcpy16_align8(dst, src, memcpy16_bytes_c) */


/**
 * -------------------------------------------------------------------------- *
 *
 *  memzero16_align8() Zeroes a specified number of Bytes,
 *  +   in units of 16B multiple sizes at a 8Byte aligned destination
 *
 *  Leverage Post Increment ARM instructions with 16B operations
 *  +   AArch64: store pair xzr xzr, with post increment of the address.
 *  +   AArch32: load 0 into r0,r1,r2,r3, stmia {r0-r3}, with post increment
 *
 *  When __OPTIMIZE__ is defined (i.e. -O1 -O2 -O3 builds), and,
 *  memzero16_bytes_c <= 64 Bytes, an optimized unrolled loop implementation
 *  is used.
 *  +   Optimization leverages four 16 Byte multiple cases: 16, 32, 48 and 64
 *  +   Optimization loop-unrolling is applied for -O1, -O2, -O3 builds.
 *
 * -------------------------------------------------------------------------- *
 */
static inline void __attribute__((always_inline))
memzero16_align8(void * dst, const size_t memzero16_bytes_c)
{
    /* BCM_ASSERT_A(IS_ALIGNED((uintptr_t)dst, 8)); */

#if defined(__OPTIMIZE__)   /* [-O1 -O2 -O3]: use loop unrolling */
	if (memzero16_bytes_c <= 64)
	{
		/* cast to appropriate pointer type for Arm Arch assembly */
#if defined (CONFIG_ARM64)
		/* --- BGN --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ------- */
		unsigned long * d       = (unsigned long *)dst;

		switch (memzero16_bytes_c)
		{
		case 64: __asm__ __volatile__(
					"stp xzr, xzr, [%0], #16\n" : "+r" (d) : : "memory"
				);
				fallthrough;   /* for remaining 48 Bytes */
		case 48: __asm__ __volatile__(
					"stp xzr, xzr, [%0], #16\n" : "+r" (d) : : "memory"
				);
				fallthrough;   /* for remaining 32 Bytes */
		case 32: __asm__ __volatile__(
					"stp xzr, xzr, [%0], #16\n" : "+r" (d) : : "memory"
				);
				fallthrough;   /* for remaining 16 Bytes */
		case 16: __asm__ __volatile__(
					"stp xzr, xzr, [%0], #16\n" : "+r" (d) : : "memory"
				);
			return;
		default:
			__builtin_unreachable();
		}   /* switch (memzero16_bytes_c) */
		/* --- END --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ------- */

#elif defined(CONFIG_CPU_V7)
		/* --- BGN --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 -------- */
		unsigned int * d        = (unsigned int *)dst;

		__asm__ __volatile__(           /* Initialize r0-r3 to zero once */
			"mov r0, #0\n"
			"mov r1, r0\n"
			"mov r2, r0\n"
			"mov r3, r0\n"
			: : : "r0", "r1", "r2", "r3", "cc"
		);

		switch (memzero16_bytes_c)
		{
		case 64: __asm__ __volatile__(
					"stmia %0!, {r0, r1, r2, r3}\n" : "+r" (d) : : "memory"
				);
				fallthrough;   /* for remaining 48 Bytes */
		case 48: __asm__ __volatile__(
					"stmia %0!, {r0, r1, r2, r3}\n" : "+r" (d) : : "memory"
				);
				fallthrough;   /* for remaining 32 Bytes */
		case 32: __asm__ __volatile__(
					"stmia %0!, {r0, r1, r2, r3}\n" : "+r" (d) : : "memory"
				);
				fallthrough;   /* for remaining 16 Bytes */
		case 16: __asm__ __volatile__(
					"stmia %0!, {r0, r1, r2, r3}\n" : "+r" (d) : : "memory"
				);
			return;
		default:
			__builtin_unreachable();
		}   /* switch (memzero16_bytes_c) */
		/* --- END --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 -------- */

#else   /* Non-ARM unsupported CPU architecture */
		memset(dst, 0, memzero16_bytes_c);
#endif  /* Non-ARM unsupported CPU architecture */
	}   /* if (memzero16_bytes_c <= 64) */

#else   /* ! __OPTIMIZE__ [-Os -O0] : default loop form */

		/* cast to appropriate pointer type for Arm Arch assembly */
#if defined (CONFIG_ARM64)
		/* --- BGN --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ------- */
		typedef unsigned long ulong_alias __attribute__((__may_alias__));
		ulong_alias * d         = (ulong_alias *)dst;
		size_t memzero16_iter   = (memzero16_bytes_c >> 4);
		while (memzero16_iter--)
		{
			__asm__ __volatile__(
				"stp xzr, xzr, [%0], #16\n"
				: "+r" (d) : : "memory"
			);
		}
		/* --- END --- AArch64 ARMv8: CortexA53, CortexA55, Brahma55 ------- */

#elif defined(CONFIG_CPU_V7)
		/* --- BGN --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 -------- */
		typedef unsigned int uint_alias __attribute__((__may_alias__));
		uint_alias * d          = (uint_alias *)dst;
		size_t memzero16_iter   = (memzero16_bytes_c >> 4);

		__asm__ __volatile__(           /* Initialize r0-r3 to zero once */
			"mov r0, #0\n"
			"mov r1, r0\n"
			"mov r2, r0\n"
			"mov r3, r0\n"
			: : : "r0", "r1", "r2", "r3"
		);

		while (memzero16_iter--)
		{
			__asm__ __volatile__(
				"stmia %0!, {r0, r1, r2, r3}\n" : "+r" (d) : : "memory"
			);
		}
		/* --- END --- AArch32 ARMv7: CortexA7, CortexA15, Brahma15 -------- */

#else   /* Non-ARM unsupported CPU architecture */
		memset(dst, 0, memzero16_bytes_c);
#endif  /* Non-ARM unsupported CPU architecture */

#endif  /* ! __OPTIMIZE__ */

} /* memzero16_align8(ptr, memzero16_bytes_c) */

#endif  /* ! CONFIG_KASAN */


#endif  /* defined(__BCM_LIB_H_INCLUDED__) */

