/*
	<:copyright-BRCM:2025:DUAL/GPL:standard

	Copyright (c) 2025 Broadcom
	All Rights Reserved

	Unless you and Broadcom execute a separate written software license
	agreement governing use of this software, this software is licensed
	to you under the terms of the GNU General Public License version 2
	(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
	with the following added to such license:

	As a special exception, the copyright holders of this software give
	you permission to link this software with independent modules, and
	to copy and distribute the resulting executable under terms of your
	choice, provided that you also meet, for each linked independent
	module, the terms and conditions of the license of that module.
	An independent module is a module which is not derived from this
	software.  The special exception does not apply to any modifications
	of the software.

	Not withstanding the above, under no circumstances may you combine
	this software in any way with any other Broadcom software provided
	under a license other than the GPL, without Broadcom's express prior
	written consent.

	:>
 */

/* Portion of this code may have been modified by generative ai */

#ifndef __PVMAP_H_INCLUDED__
#define __PVMAP_H_INCLUDED__

#include <linux/types.h>

/**
 * -----------------------------------------------------------------------------
 * PVMAP: Physical-Virtual Address Mapping
 *
 * Provides a global, read-only mapping between physical and virtual address
 * spaces for the bufmem memory region used by MPM (Memory Pool Manager).
 *
 * The mapping is initialized once during system boot and can be safely
 * accessed without locking from any context thereafter.
 * -----------------------------------------------------------------------------
 */

/**
 * da64_t: Data buffer 64-bit Address
 *
 * Represented as a pair of uint32_t with 32-bit alignment.
 * See also dma_addr64_t in bcmdefs.h, and haddr64_t in bcmpcie.h
 */
typedef struct db_dma_addr64 {
	uint32_t	lo;		/* low 32 bits of a DB 64bit dma_addr64 */
	uint32_t	hi;		/* high 32 bits of a DB 64bit dma_addr64 */
} db_dma_addr64_t, da64_t;

/* Physical and Virtual pv64_t nomenclature for use in implementation */
/*          BaseTYPE        PhysTYPE    VirtTYPE */
/*          ========        ========    ======== */
typedef	da64_t		pa64_t,		va64_t;
typedef	uint64_t	pu64_t,		vu64_t;
typedef	uintptr_t	puptr_t,	vuptr_t;
typedef	void *		pvptr_t;
typedef	void *		vvptr_t;

#if defined(CONFIG_BCM_WKB)
typedef struct wkbuff * wptr_t; /* Raw C Pointer (no lo2 enc) to wkbuff */
#endif /* CONFIG_BCM_WKB */

/**
 * pv64_t: 64-bit aligned address type storage for PhysADDR or VirtADDR
 *
 * This union provides multiple views of a 64-bit address value, supporting
 * both physical and virtual address representations.
 */
typedef union pv64 {
	pa64_t		pa64;		/* Phys Addr64  */
	pu64_t		pu64;		/* Phys Uint64  */
	puptr_t		puptr;		/* Phys UintPTR */
	pvptr_t		pvptr;		/* Phys VoidPTR */

	va64_t		va64;		/* Virt Addr64  */
	vu64_t		vu64;		/* Virt Uint64  */
	vuptr_t		vuptr;		/* Virt UintPTR */
	vvptr_t		vvptr;		/* Virt VoidPTR */

	da64_t		a64;		/* DMA  Addr64  */
	uint64_t	u64;		/*      Uint64  */
	uintptr_t	uptr;		/*      UintPTR */
	void *		vptr;		/*      VoidPTR */

#if defined(CONFIG_BCM_WKB)
	wptr_t		wptr;		/* Virt WkbPTR, aka raw C Pointer (no lo2 enc)  */
#endif /* CONFIG_BCM_WKB */
} pv64_t;

typedef pv64_t *	pv64_p_t;


/**
 * pvmap_t: Physical-Virtual Address Mapping descriptor
 *
 * Defines both the virtual and physical address windows for a memory region.
 * Hardware can use this to perform V2P (virtual-to-physical) and P2V
 * (physical-to-virtual) translations without software assistance.
 *
 * Fields:
 *   v64_base: Base virtual address of the mapped region
 *   v64_ceil: Ceiling virtual address (v64_base + win_size_bytes)
 *   p64_base: Base physical address of the mapped region
 *   p64_ceil: Ceiling physical address (p64_base + win_size_bytes)
 *   win_size: Size of the mapped window in 4-byte words
 */
typedef struct pvmap {
	pv64_t		v64_base;	/* VirtADDR Base */
	pv64_t		v64_ceil;	/* v64_base + win_size_bytes */

	pv64_t		p64_base;	/* PhysADDR MAP Base */
	pv64_t		p64_ceil;	/* p64_base + win_size_bytes */

	uint32_t	win_size;	/* PVMAP Assist Window Size */
} pvmap_t;

/**
 * pvmap_g: Global PVMAP for bufmem region
 *
 * This global instance provides the physical-to-virtual mapping for the
 * bufmem memory region allocated by bcm_rsvmem and used by MPM.
 *
 * - Initialized once during boot by pvmap_init()
 * - Read-only after initialization (no locking required)
 * - Accessible from kernel modules via EXPORT_SYMBOL
 */
extern pvmap_t *const pvmap_gp;

/**
 * pvmap_init - Initialize the global bufmem PVMAP
 * @virt_addr: Virtual base address of the bufmem region
 * @phys_addr: Physical base address of the bufmem region
 * @size: Size of the bufmem region in bytes
 *
 * Initializes the global pvmap_g with the provided address mapping.
 * This function should be called once during system initialization after
 * the bufmem region has been allocated.
 *
 * Return: 0 on success, -EINVAL if already initialized or invalid parameters
 */
extern int pvmap_init(void *virt_addr, phys_addr_t phys_addr, uint32_t size);

/**
 * __pvmap_in_v64_win - Check if virtual address is within PVMAP window
 * @pvmap_p: Pointer to pvmap_t structure
 * @pv64_p: Pointer to pv64_t containing the address to check
 *
 * Return: true if address is within the virtual address window, false otherwise
 */
static inline bool
__pvmap_in_v64_win(pvmap_t *pvmap_p, pv64_t *pv64_p)
{
	return ((pv64_p->uptr < pvmap_p->v64_ceil.uptr) &&
		(pv64_p->uptr >= pvmap_p->v64_base.uptr));
}

/**
 * __pvmap_in_p64_win - Check if physical address is within PVMAP window
 * @pvmap_p: Pointer to pvmap_t structure
 * @pv64_p: Pointer to pv64_t containing the address to check
 *
 * Return: true if address is within the physical address window, false otherwise
 */
static inline bool
__pvmap_in_p64_win(pvmap_t *pvmap_p, pv64_t *pv64_p)
{
	return ((pv64_p->u64 < pvmap_p->p64_ceil.u64) &&
		(pv64_p->u64 >= pvmap_p->p64_base.u64));
}

/**
 * __pvmap_virt_to_phys - Convert virtual address to physical using PVMAP
 * @virt_addr: Virtual address to convert
 *
 * Converts a virtual address to its corresponding physical address using
 * the global bufmem PVMAP. The caller should verify the address is within
 * the PVMAP window using __pvmap_in_v64_win() before calling this function.
 *
 * Return: Physical address corresponding to the virtual address
 */
static inline phys_addr_t
__pvmap_virt_to_phys(void *virt_addr)
{
	uintptr_t offset;

	offset = (uintptr_t)virt_addr - pvmap_gp->v64_base.uptr;
	return (phys_addr_t)(pvmap_gp->p64_base.u64 + offset);
}

#endif /* __PVMAP_H_INCLUDED__ */
