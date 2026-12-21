/*
 * Generic Broadcom PCIE DMA module.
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
 * $Id: pciedev_dma.c $
 */

/**
 * @file
 * @brief
 * Source file for PCIE DMA module. This file contains the functionality to initialize and run the
 * DMA engines in PCIe cores.
 */

#include <bcm_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmdevs.h>
#include <bcmstdlib_s.h>
#include <osl.h>
#include <bcmendian.h>
#include <hndsoc.h>
#include <bcmutils.h>
#include <siutils.h>
#include <sbhnddma.h>
#include <pciedev_dma.h>
#ifdef BCMHME
#include <sbtopcie.h> // sbtopcie_cpy32()
#endif
#ifdef OSL_CACHE_COHERENT
#error "OSL_CACHE_COHERENT must not be defined for pciedev_dma.c"
#endif
/* default dma message level (if input msg_level pointer is null in dma_attach()) */
static uint dma_msg_level =
#ifdef BCMDBG_ERR
	1;
#else
	0;
#endif /* BCMDBG_ERR */

/* Common prototypes */
static bool _pciedev_dma_isaddrext(pciedev_dma_t *di);
static void _pciedev_dma_ddtable_init(pciedev_dma_t *di, uint direction, dmaaddr_t pa);

static void *pciedev_dma_ringalloc(pciedev_dma_t *di, uint32 boundary, uint size,
	uint16 *alignbits, uint* alloced, dmaaddr_t *descpa, osldma_t **dmah);

/* Prototypes for 64-bit routines */
static bool pciedev_dma64_alloc_tx(pciedev_dma_t *di);
static bool pciedev_dma64_alloc_rx(pciedev_dma_t *di);

static bool _dma64_addrext(osl_t *osh, dma64regs_t *dma64regs);

static void pciedev_dma_attach_cond_config(pciedev_dma_t *di);

/* conditional configuration */
static void
pciedev_dma_attach_cond_config(pciedev_dma_t *di)
{
#ifdef BCM_DMA_TRANSCOHERENT
	di->trans_coherent = 1;
#else
	di->trans_coherent = 0;
#endif /* BCM_DMA_TRANSCOHERENT */
}

/* This is the legacy dma_attach() API. The interface is kept as-is for
 * legacy code ("et" driver) that does not need the pciedev_dma_common_t support
 * interface
 */
pciedev_dma_t *
BCMATTACHFN_DMA_ATTACH(pciedev_dma_attach)(osl_t *osh, const char *name, si_t *sih,
	volatile void *dmaregstx, volatile void *dmaregsrx,
	uint ntxd, uint nrxd, uint rxbufsize, int rxextheadroom, uint nrxpost,
	uint rxoffset, uint *msg_level)
{
	pciedev_dma_t *di;
	uint size;
	uint32 mask, reg_val;

	ASSERT(nrxpost <= nrxd - 1); /* because XXD macro counts up to nrxd - 1, not nrxd */

	/* allocate private info structure */
	if ((di = MALLOC(osh, sizeof (pciedev_dma_t))) == NULL) {
#if defined(BCMDBG) || defined(WLC_BCMDMA_ERRORS)
		DMA_ERROR(("%s: out of memory, malloced %d bytes\n", __FUNCTION__, MALLOCED(osh)));
		OSL_SYS_HALT();
#endif
		return (NULL);
	}

	bzero(di, sizeof(pciedev_dma_t));
	di->msg_level = msg_level ? msg_level : &dma_msg_level;

	/* old chips w/o sb is no longer supported */
	ASSERT(sih != NULL);
	ASSERT(ISPOWEROF2(ntxd));
	ASSERT(ISPOWEROF2(nrxd));

	if (nrxd == 0)
		ASSERT(dmaregsrx == NULL);
	if (ntxd == 0)
		ASSERT(dmaregstx == NULL);

	/* init dma reg pointer */
	di->d64txregs = (dma64regs_t *)dmaregstx;
	di->d64rxregs = (dma64regs_t *)dmaregsrx;

	/* Default 16 bytes dd64 size */
	di->dd64_size = sizeof(dma64dd_t);

	DMA_TRACE(("%s: %s: osh %p ntxd %d nrxd %d rxbufsize %d "
		   "rxextheadroom %d nrxpost %d rxoffset %d dmaregstx %p dmaregsrx %p\n",
		   name, __FUNCTION__,
		   OSL_OBFUSCATE_BUF(osh), ntxd, nrxd,
		   rxbufsize, rxextheadroom, nrxpost, rxoffset, OSL_OBFUSCATE_BUF(dmaregstx),
		   OSL_OBFUSCATE_BUF(dmaregsrx)));

	/* make a private copy of our callers name */
	strlcpy(di->name, name, MAXNAMEL);

	di->osh = osh;
	di->sih = sih;

	/* save tunables */
	di->ntxd = (uint16)ntxd;
	di->nrxd = (uint16)nrxd;

	di->rxbufsize = (uint16)rxbufsize;

	di->nrxpost = (uint16)nrxpost;
	di->rxoffset = (uint8)rxoffset;

	/* Get the default values (POR) of the burstlen. This can be overridden by the modules
	 * if this has to be different. Otherwise this value will be used to program the control
	 * register after the reset or during the init.
	 */
	if (dmaregsrx) {
		/* first disable the dma if not already done */
		reg_val = R_REG(di->osh, &di->d64rxregs->control);
		if (reg_val & 1) {
			reg_val &= ~1;
			W_REG(di->osh, &di->d64rxregs->control, reg_val);
			W_REG(di->osh, &di->d64rxregs->control, reg_val);
		}
		/* detect the dma descriptor address mask,
		 * should be 0x1fff before 4360B0, 0xffff start from 4360B0
		 */
		W_REG(di->osh, &di->d64rxregs->addrlow, 0xffffffff);
		mask = R_REG(di->osh, &di->d64rxregs->addrlow);

		if (mask & 0xfff)
			mask = R_REG(di->osh, &di->d64rxregs->ptr) | 0xf;
		else
			mask = 0x1fff;

		DMA_TRACE(("%s: dma_rx_mask: %08x\n", di->name, mask));
		di->d64_rs0_cd_mask = mask;
		di->d64_rs1_ad_mask = mask;

		if (mask == 0x1fff) {
			ASSERT(nrxd <= D64MAXDD);
		} else {
			ASSERT(nrxd <= D64MAXDD_LARGE_BYTE_MODE);
		}

		di->rxburstlen = (R_REG(di->osh,
			&di->d64rxregs->control) & D64_RC_BL_MASK) >> D64_RC_BL_SHIFT;
		di->rxwaitforcomplt = (R_REG(di->osh,
			&di->d64rxregs->control) & D64_RC_WAITCMP_MASK) >>
			D64_RC_WAITCMP_SHIFT;
		di->rxprefetchctl = (R_REG(di->osh,
			&di->d64rxregs->control) & D64_RC_PC_MASK) >> D64_RC_PC_SHIFT;
		di->rxprefetchthresh = (R_REG(di->osh,
			&di->d64rxregs->control) & D64_RC_PT_MASK) >> D64_RC_PT_SHIFT;
	}
	if (dmaregstx) {
		/* first disable the dma if not already done */
		reg_val = R_REG(di->osh, &di->d64txregs->control);
		if (reg_val & 1) {
			reg_val &= ~1;
			W_REG(di->osh, &di->d64txregs->control, reg_val);
			W_REG(di->osh, &di->d64txregs->control, reg_val);
		}

		/* detect the dma descriptor address mask,
		 * should be 0x1fff before 4360B0, 0xffff start from 4360B0
		 */
		W_REG(di->osh, &di->d64txregs->addrlow, 0xffffffff);

		mask = R_REG(di->osh, &di->d64txregs->addrlow);

		if (mask & 0xfff) {
			mask = R_REG(di->osh, &di->d64txregs->ptr) | 0xf;
		} else {
			mask = 0x1fff;
		}

		DMA_TRACE(("%s: dma_tx_mask: %08x\n", di->name, mask));
		di->d64_xs0_cd_mask = mask;
		di->d64_xs1_ad_mask = mask;

		if (mask == 0x1fff) {
			ASSERT(ntxd <= D64MAXDD);
		} else {
			ASSERT(ntxd <= D64MAXDD_LARGE_BYTE_MODE);
		}

		di->txburstlen = (R_REG(di->osh,
			&di->d64txregs->control) & D64_XC_BL_MASK) >> D64_XC_BL_SHIFT;
		di->txmultioutstdrd = (R_REG(di->osh,
			&di->d64txregs->control) & D64_XC_MR_MASK) >> D64_XC_MR_SHIFT;
		di->txprefetchctl = (R_REG(di->osh,
			&di->d64txregs->control) & D64_XC_PC_MASK) >> D64_XC_PC_SHIFT;
		di->txprefetchthresh = (R_REG(di->osh,
			&di->d64txregs->control) & D64_XC_PT_MASK) >> D64_XC_PT_SHIFT;
		di->txchanswitch = (R_REG(di->osh,
			&di->d64txregs->control) & D64_XC_CS_MASK) >> D64_XC_CS_SHIFT;
	}

	/*
	 * figure out the DMA physical address offset for dd and data
	 *     PCI/PCIE: they map silicon backplace address to zero based memory, need offset
	 *     Other bus: use zero
	 *     SI_BUS BIGENDIAN kludge: use sdram swapped region for data buffer, not descriptor
	 */
	di->ddoffsetlow = 0;
	di->dataoffsetlow = 0;
	di->addrext = _pciedev_dma_isaddrext(di);

	/* The start address of descriptor table should be algined to cache line size,
	 * or other structure may share a cache line with it, which can lead to memory
	 * overlapping due to cache write-back operation.
	 */
	di->dmadesc_align = 4;	/* 16 byte alignment */

	DMA_NONE(("DMA descriptor align %d\n", di->dmadesc_align));

	/* allocate tx packet pointer vector
	 * Descriptor only DMAs do not need packet pointer array
	 */
	if (ntxd) {
		size = ntxd * sizeof(void *);
		if ((di->txp = MALLOC(osh, size)) == NULL) {
			DMA_ERROR(("%s: %s: out of tx memory, malloced %d bytes\n",
				di->name, __FUNCTION__, MALLOCED(osh)));
			goto fail;
		}
		bzero(di->txp, size);
	}

	/* allocate rx packet pointer vector */
	if (nrxd) {
		size = nrxd * sizeof(void *);
		if ((di->rxp = MALLOC(osh, size)) == NULL) {
			DMA_ERROR(("%s: %s: out of rx memory, malloced %d bytes\n",
				di->name, __FUNCTION__, MALLOCED(osh)));
			goto fail;
		}
		bzero(di->rxp, size);
	}

	/* allocate transmit descriptor ring, only need ntxd descriptors but it must be aligned */
	if (ntxd) {
		if (!pciedev_dma64_alloc_tx(di))
		/* does not allocate buffers nor init descriptors */
			goto fail;
	}

	/* allocate receive descriptor ring, only need nrxd descriptors but it must be aligned */
	if (nrxd) {
		if (!pciedev_dma64_alloc_rx(di))
		/* does not allocate buffers nor init descriptors */
			goto fail;
	}

	if ((di->ddoffsetlow != 0) && !di->addrext) {
		if (PHYSADDRLO(di->txdpa) > SI_PCI_DMA_SZ) {
			DMA_ERROR(("%s: %s: txdpa 0x%x: addrext not supported\n",
			           di->name, __FUNCTION__, (uint32)PHYSADDRLO(di->txdpa)));
			goto fail;
		}
		if (PHYSADDRLO(di->rxdpa) > SI_PCI_DMA_SZ) {
			DMA_ERROR(("%s: %s: rxdpa 0x%x: addrext not supported\n",
			           di->name, __FUNCTION__, (uint32)PHYSADDRLO(di->rxdpa)));
			goto fail;
		}
	}

	DMA_TRACE(("ddoffsetlow 0x%x rxddoffsethigh 0x%x txddoffsethigh 0x%x "
	           "dataoffsetlow 0x%x dataoffsethigh 0x%x addrext %d\n",
	           di->ddoffsetlow, di->rxddoffsethigh, di->txddoffsethigh,
	           di->dataoffsetlow, di->dataoffsethigh, di->addrext));

	di->xmtptrbase = PHYSADDRLO(di->txdpa);
	di->rcvptrbase = PHYSADDRLO(di->rxdpa);
	pciedev_dma_attach_cond_config(di);

	return ((pciedev_dma_t *)di);

fail:
#ifdef WLC_BCMDMA_ERRORS
	DMA_ERROR(("%s: %s: DMA attach failed\n", di->name, __FUNCTION__));
	OSL_SYS_HALT();
#endif
	pciedev_dma_detach((pciedev_dma_t *)di);
	return (NULL);

} /* pciedev_dma_attach */

/** !! may be called with core in reset */
void
pciedev_dma_detach(pciedev_dma_t *di)
{
	DMA_TRACE(("%s: pciedev_dma_detach\n", di->name));

	/* shouldn't be here if descriptors are unreclaimed */
	ASSERT(di->txin == di->txout);
	ASSERT(di->rxin == di->rxout);

	/* free dma descriptor rings */
	if (di->txd64) {
		DMA_FREE_CONSISTENT(di->osh, ((int8 *)(uintptr)di->txd64 - di->txdalign),
				di->txdalloc, di->txdpa, di->tx_dmah);
	}

	if (di->rxd64) {
		DMA_FREE_CONSISTENT(di->osh, ((int8 *)(uintptr)di->rxd64 - di->rxdalign),
				di->rxdalloc, (di->rxdpa), di->rx_dmah);
	}

	/* free packet pointer vectors */
	if (di->txp)
		MFREE(di->osh, (void *)di->txp, (di->ntxd * sizeof(void *)));
	if (di->rxp)
		MFREE(di->osh, (void *)di->rxp, (di->nrxd * sizeof(void *)));

	/* free our private info structure */
	MFREE(di->osh, (void *)di, sizeof(pciedev_dma_t));

}

/** return TRUE if this dma engine supports DmaExtendedAddrChanges, otherwise FALSE */
static bool
BCMATTACHFN_DMA_ATTACH(_pciedev_dma_isaddrext)(pciedev_dma_t *di)
{
	/* DMA64 supports full 32- or 64-bit operation. AE is always valid */

	/* not all tx or rx channel are available */
	if (di->d64txregs != NULL) {
		if (!_dma64_addrext(di->osh, di->d64txregs)) {
			DMA_ERROR(("%s: _dma_isaddrext: DMA64 tx doesn't have AE set\n",
				di->name));
			ASSERT(0);
		}
		return TRUE;
	} else if (di->d64rxregs != NULL) {
		if (!_dma64_addrext(di->osh, di->d64rxregs)) {
			DMA_ERROR(("%s: _dma_isaddrext: DMA64 rx doesn't have AE set\n",
				di->name));
			ASSERT(0);
		}
		return TRUE;
	}
	return FALSE;
}

/** initialize descriptor table base address */
static void
_pciedev_dma_ddtable_init(pciedev_dma_t *di, uint direction, dmaaddr_t pa)
{
	uint32 addrlow, addrhi;
	osl_t *osh = di->osh;

	if (direction == DMA_TX)
		di->xmtptrbase = PHYSADDRLO(pa);
	else
		di->rcvptrbase = PHYSADDRLO(pa);

	/* BCMDMA64OSL needed for PA's above beyond low 4GB */
	ASSERT(sizeof(PHYSADDRLO(pa)) > sizeof(uint32) ?
			(PHYSADDRLO(pa) >> 32) == 0 : TRUE);

	/* Hybrid DMA descriptor table handling.
	 * In dongle 32bits system, the PHYSADDRHI macro returns zero
	 */
	if ((di->ddoffsetlow == 0) || !(PHYSADDRLO(pa) & PCI32ADDR_HIGH)) {
		addrlow = PHYSADDRLO(pa) + di->ddoffsetlow;

		if (direction == DMA_TX) {
			addrhi = PHYSADDRHI(pa) + di->txddoffsethigh;
			W_REG(di->osh, &di->d64txregs->addrlow,
				OSL_SLICE1_V2A(osh, addrhi, addrlow));
			W_REG(di->osh, &di->d64txregs->addrhigh, addrhi);
		} else {
			addrhi = PHYSADDRHI(pa) + di->rxddoffsethigh;
			W_REG(di->osh, &di->d64rxregs->addrlow,
				OSL_SLICE1_V2A(osh, addrhi, addrlow));
			W_REG(di->osh, &di->d64rxregs->addrhigh, addrhi);
		}
	} else {
		/* DMA64 32bits address extension */
		uint32 ae;
		ASSERT(di->addrext);
		ASSERT(PHYSADDRHI(pa) == 0);

		/* shift the high bit(s) from pa to ae */
		ae = (PHYSADDRLO(pa) & PCI32ADDR_HIGH) >> PCI32ADDR_HIGH_SHIFT;
		PHYSADDRLO(pa) &= ~PCI32ADDR_HIGH;

		if (direction == DMA_TX) {
			W_REG(di->osh, &di->d64txregs->addrlow, (uint32)(PHYSADDRLO(pa) +
			                                         di->ddoffsetlow));
			W_REG(di->osh, &di->d64txregs->addrhigh, di->txddoffsethigh);
			SET_REG(di->osh, &di->d64txregs->control, D64_XC_AE,
				(ae << D64_XC_AE_SHIFT));
		} else {
			W_REG(di->osh, &di->d64rxregs->addrlow, (uint32)(PHYSADDRLO(pa) +
			                                         di->ddoffsetlow));
			W_REG(di->osh, &di->d64rxregs->addrhigh, di->rxddoffsethigh);
			SET_REG(di->osh, &di->d64rxregs->control, D64_RC_AE,
				(ae << D64_RC_AE_SHIFT));
		}
	}
}

void
pciedev_dma_rxinit(pciedev_dma_t *di)
{
	DMA_TRACE(("%s: dma_rxinit\n", di->name));

	if (di->nrxd == 0)
		return;

#ifdef BCMPKTPOOL
	/* During the reset procedure, the active rxd may not be zero if pktpool is
	 * enabled, we need to reclaim active rxd to avoid rxd being leaked.
	 */
	if ((POOL_ENAB(di->pktpool)) && (NRXDACTIVE(di->rxin, di->rxout))) {
		pciedev_dma_rxreclaim(di);
	}
#endif

	ASSERT(di->rxin == di->rxout);
	di->rxin = di->rxout = di->rs0cd = 0;
	di->rxavail = di->nrxd - 1;

	/* 1 descriptor for each buffer in the normal case */
	di->nrxpost = MIN(di->nrxpost, di->rxavail);

	/* clear rx descriptor ring */
	BZERO_SM((void *)(uintptr)di->rxd64, (di->nrxd * sizeof(dma64dd_t)));

#if defined(BCM_ROUTER)
	DMA_MAP(di->osh, (void *)(uintptr)di->rxd64, (di->nrxd * sizeof(dma64dd_t)),
	        DMA_TX, NULL, NULL);
#endif

	/* DMA engine with out alignment requirement requires table to be inited
	 * before enabling the engine
	 */

	_pciedev_dma_ddtable_init(di, DMA_RX, di->rxdpa);

	pciedev_dma_rxenable(di);

}

void
pciedev_dma_rxenable(pciedev_dma_t *di)
{
	uint32 control = (R_REG(di->osh, &di->d64rxregs->control) & D64_RC_AE) | D64_RC_RE;

	DMA_TRACE(("%s: dma_rxenable\n", di->name));

	control |= D64_RC_PD;

	/* These bits 20:18 (burstLen) of control register can be written but will take
	 * effect only if these bits are valid. So this will not affect previous versions
	 * of the DMA. They will continue to have those bits set to 0.
	 */
	control &= ~D64_RC_BL_MASK;
	control |= (di->rxburstlen << D64_RC_BL_SHIFT);
#ifndef DMA_WAIT_COMPLT_ROM_COMPAT
	control &= ~D64_RC_WAITCMP_MASK;
	control |= (di->rxwaitforcomplt << D64_RC_WAITCMP_SHIFT);
#endif
	control &= ~D64_RC_PC_MASK;
	control |= (di->rxprefetchctl << D64_RC_PC_SHIFT);

	control &= ~D64_RC_PT_MASK;
	control |= (di->rxprefetchthresh << D64_RC_PT_SHIFT);

	if (DMA_TRANSCOHERENT(di)) {
		control &= ~D64_RC_CO_MASK;
		control |= (1 << D64_RC_CO_SHIFT);
	}

	control &= ~D64_RC_RO_MASK;
	control |= (di->rxoffset & D64_RC_RO_MASK) << D64_RC_RO_SHIFT;

	W_REG(di->osh, &di->d64rxregs->control, control);
}

/**
 * Allocates one rx or tx descriptor ring. Does not allocate buffers.
 * This function ensures that the DMA descriptor ring will not get allocated
 * across Page boundary. If the allocation is done across the page boundary
 * at the first time, then it is freed and the allocation is done at
 * descriptor ring size aligned location. This will ensure that the ring will
 * not cross page boundary.
 * The allocated ring is *not* guaranteed to be filled with zeroes.
 */
static void *
pciedev_dma_ringalloc(pciedev_dma_t *di, uint32 boundary, uint size, uint16 *alignbits,
	uint* alloced, dmaaddr_t *descpa, osldma_t **dmah)
{
	void * va;
	uint32 boundarybits = bcm_find_fsb(boundary) - 1;
	osl_t *osh = di->osh;

	ASSERT(ISPOWEROF2(boundary));

	if ((va = DMA_ALLOC_CONSISTENT_BOUNDARY(osh, size, alignbits, boundarybits,
		alloced, descpa, (void **)dmah)) == NULL) {
		return NULL;
	}

	return va;
}

void
pciedev_dma_txinit(pciedev_dma_t *di)
{
	uint32 control;

	DMA_TRACE(("%s: dma_txinit\n", di->name));

	if (di->ntxd == 0)
		return;

	di->txin = di->txout = di->xs0cd = 0;
	di->txavail = di->ntxd - 1;

	/* clear tx descriptor ring */
	BZERO_SM((void *)(uintptr)di->txd64, (di->ntxd * di->dd64_size));

	/* These bits 20:18 (burstLen) of control register can be written but will take
	 * effect only if these bits are valid. So this will not affect previous versions
	 * of the DMA. They will continue to have those bits set to 0.
	 */
	control = R_REG(di->osh, &di->d64txregs->control);
	control = (control & ~D64_XC_BL_MASK) | (di->txburstlen << D64_XC_BL_SHIFT);
	control = (control & ~D64_XC_MR_MASK) | (di->txmultioutstdrd << D64_XC_MR_SHIFT);
	control = (control & ~D64_XC_PC_MASK) | (di->txprefetchctl << D64_XC_PC_SHIFT);
	control = (control & ~D64_XC_PT_MASK) | (di->txprefetchthresh << D64_XC_PT_SHIFT);
	control = (control & ~D64_XC_CS_MASK) | (di->txchanswitch << D64_XC_CS_SHIFT);
	if (DMA_TRANSCOHERENT(di))
		control = (control & ~D64_XC_CO_MASK) | (1 << D64_XC_CO_SHIFT);
	W_REG(di->osh, &di->d64txregs->control, control);

	control |= D64_XC_XE;
	/* DMA engine with out alignment requirement requires table to be inited
	 * before enabling the engine
	 */
	_pciedev_dma_ddtable_init(di, DMA_TX, di->txdpa);

	control |= D64_XC_PD;
	W_REG(di->osh, &di->d64txregs->control, control);

}

/**
 * Allocates one descriptor ring. Does *not* initialize the allocated descriptors.
 */
static bool
BCMATTACHFN_DMA_ATTACH(pciedev_dma64_alloc_tx)(pciedev_dma_t *di)
{
	uint32 size;
	void *va;
	uint alloced = 0;
	uint16 align_bits;
	uint32 boundary;

	size = di->ntxd * di->dd64_size;
	align_bits = di->dmadesc_align;

	/* There is a HW limitation on index based programing of descriptor ring.
	 * 1. Cannot cross 1MB boundary.
	 * 2. Cannot hit 1MB boundary.
	 */
	if (di->d64_xs0_cd_mask == 0x1fff) {
		boundary = D64RINGBOUNDARY;
	} else {
		boundary = D64RINGBOUNDARY_LARGE;
	}

	if ((va = pciedev_dma_ringalloc(di, boundary, size, &align_bits, &alloced,
		&di->txdpa, &di->tx_dmah)) == NULL) {
		DMA_ERROR(("%s: dma64_alloc_tx: DMA_ALLOC_CONSISTENT(ntxd) failed\n", di->name));
		return FALSE;
	}

	di->txd64 = (dma64dd_t *)((uintptr)va);
	di->txdalloc = alloced;

	return TRUE;
}

/**
 * Allocates one descriptor ring. Does *not* initialize the allocated descriptors.
 */
static bool
pciedev_dma64_alloc_rx(pciedev_dma_t *di)
{
	uint32 size;
	void *va;
	uint alloced = 0;
	uint16 align_bits;
	uint32 boundary;

	size = di->nrxd * di->dd64_size;
	align_bits = di->dmadesc_align;

	if (di->d64_rs0_cd_mask == 0x1fff) {
		boundary = D64RINGBOUNDARY;
	} else {
		boundary = D64RINGBOUNDARY_LARGE;
	}

	if ((va = pciedev_dma_ringalloc(di, boundary, size, &align_bits, &alloced,
		&di->rxdpa, &di->rx_dmah)) == NULL) {
		DMA_ERROR(("%s: dma64_alloc_rx: DMA_ALLOC_CONSISTENT(nrxd) failed\n", di->name));
		return FALSE;
	}

	di->rxd64 = (dma64dd_t *)((uintptr)va);
	di->rxdalloc = alloced;

	return TRUE;
}

bool
pciedev_dma_txreset(pciedev_dma_t *di)
{
	uint32 status = D64_XS0_XS_DISABLED;

	if (di->ntxd == 0)
		return TRUE;

	/* If DMA is already in reset, do not reset. */
	if ((R_REG(di->osh, &di->d64txregs->status0) & D64_XS0_XS_MASK) ==
		D64_XS0_XS_DISABLED)
		return TRUE;

	/* suspend tx DMA first */
	W_REG(di->osh, &di->d64txregs->control, D64_XC_SE);
	SPINWAIT(((status = (R_REG(di->osh, &di->d64txregs->status0) & D64_XS0_XS_MASK)) !=
	          D64_XS0_XS_DISABLED) &&
	         (status != D64_XS0_XS_IDLE) &&
	         (status != D64_XS0_XS_STOPPED),
	         10000);

	/* For IndDMA, the channel status is ignored. */
	W_REG(di->osh, &di->d64txregs->control, 0);

	SPINWAIT(((status = (R_REG(di->osh, &di->d64txregs->status0) & D64_XS0_XS_MASK)) !=
	          D64_XS0_XS_DISABLED),
	         10000);

	/* We should be disabled at this point */
	if (status != D64_XS0_XS_DISABLED) {
		DMA_ERROR(("%s: status != D64_XS0_XS_DISABLED 0x%x\n",
			__FUNCTION__, status));
		ASSERT(status == D64_XS0_XS_DISABLED);
		OSL_DELAY(300);
	}

	return (status == D64_XS0_XS_DISABLED);
}

bool
pciedev_dma_rxreset(pciedev_dma_t *di)
{
	uint32 status;

	if (di->nrxd == 0)
		return TRUE;

	W_REG(di->osh, &di->d64rxregs->control, 0);
	SPINWAIT(((status = (R_REG(di->osh, &di->d64rxregs->status0) & D64_RS0_RS_MASK)) !=
	          D64_RS0_RS_DISABLED), 10000);

	return (status == D64_RS0_RS_DISABLED);
}

/* If using indirect DMA interface, then before calling this function the IndQSel must be
 * configured for the DMA channel for which this call is being made.
 */
static bool
BCMATTACHFN_DMA_ATTACH(_dma64_addrext)(osl_t *osh, dma64regs_t *dma64regs)
{
	uint32 w;
	OR_REG(osh, &dma64regs->control, D64_XC_AE);
	w = R_REG(osh, &dma64regs->control);
	AND_REG(osh, &dma64regs->control, ~D64_XC_AE);
	return ((w & D64_XC_AE) == D64_XC_AE);
}

void
pciedev_dma_param_set(pciedev_dma_t *di, uint16 paramid, uint16 paramval)
{
	switch (paramid) {
	case PCIEDEV_DMA_PID_TX_MULTI_OUTSTD_RD:
		di->txmultioutstdrd = (uint8)paramval;
		break;

	case PCIEDEV_DMA_PID_TX_PREFETCH_CTL:
		di->txprefetchctl = (uint8)paramval;
		break;

	case PCIEDEV_DMA_PID_TX_PREFETCH_THRESH:
		di->txprefetchthresh = (uint8)paramval;
		break;

	case PCIEDEV_DMA_PID_TX_BURSTLEN:
		di->txburstlen = (uint8)paramval;
		break;

	case PCIEDEV_DMA_PID_RX_PREFETCH_CTL:
		di->rxprefetchctl = (uint8)paramval;
		break;

	case PCIEDEV_DMA_PID_RX_PREFETCH_THRESH:
		di->rxprefetchthresh = (uint8)paramval;
		break;

	case PCIEDEV_DMA_PID_RX_BURSTLEN:
		di->rxburstlen = (uint8)paramval;
		break;

	default:
		DMA_ERROR(("%s: _dma_param_set: invalid paramid %d\n", di->name, paramid));
		ASSERT(0);
		break;
	}
}

void
pciedev_dma_rxchan_reset(pciedev_dma_t *di)
{
	uint size;

	AND_REG(di->osh, &di->d64rxregs->control, ~D64_RC_RE);
	OR_REG(di->osh, &di->d64rxregs->control, D64_RC_RE);

	size = di->nrxd * sizeof(void *);
	bzero(di->rxp, size);
}

void
pciedev_dma_txchan_reset(pciedev_dma_t *di)
{
	uint size;

	AND_REG(di->osh, &di->d64txregs->control, ~D64_XC_XE);
	OR_REG(di->osh, &di->d64txregs->control, D64_XC_XE);

	size = di->ntxd * sizeof(void *);
	bzero(di->txp, size);
}

/* Given a M2M request, configure the Rx and Tx descriptors of the M2M channels
 * in the PCIE core. Does not apply to M2MCORE
 */
int BCMFASTPATH
pcie_m2m_req_submit(pciedev_dma_t *di, pcie_m2m_req_t *m2m_req, bool implicit)
{
	uint16 rxout, txout, num_avail;
	uint32 save_rxd, save_txd;
	pcie_m2m_vec_t *vec;
	uint8 num_vec, offset;
	uint32 flags;

	/* Sanity check */
	ASSERT((m2m_req->num_rx_vec + m2m_req->num_tx_vec) <= m2m_req->vec_max);

	num_avail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;
	if (num_avail < m2m_req->num_tx_vec) {
		goto outoftxd;
	}

	num_avail = di->nrxd - NRXDACTIVE(di->rxin, di->rxout) - 1;
	if (num_avail < m2m_req->num_rx_vec) {
		goto outofrxd;
	}

	rxout = di->rxout;

	for (num_vec = 0; num_vec < m2m_req->num_rx_vec; num_vec++) {
		vec = &m2m_req->vec[num_vec];
		save_rxd = vec->addr64.loaddr;
		flags = 0;

		if (rxout == (di->nrxd - 1))
			flags = D64_CTRL1_EOT;

		if (m2m_req->flags & XFER_TO_LBUF) {
			vec->addr64.loaddr = (uint32)(uintptr)PKTDATA(di->osh,
					(void *)(uintptr)(vec->addr64.loaddr));
		}

		ASSERT(vec->len);
		pciedev_dma64_dd_upd_64_from_params(di, di->rxd64, vec->addr64,
				rxout, &flags, vec->len);

		ASSERT(di->rxp[rxout] == NULL);
		di->rxp[rxout] = (void *)(uintptr)(save_rxd);
		rxout = NEXTRXD(rxout);
	}

	di->rxout = rxout;
	di->rxavail = di->nrxd - NRXDACTIVE(di->rxin, di->rxout) - 1;
	PCIEDEV_DMA64_RX_LD_UPD(di, rxout);

	txout = di->txout;
	offset = m2m_req->num_rx_vec;

	for (num_vec = 0; num_vec < m2m_req->num_tx_vec; num_vec++) {
		vec = &m2m_req->vec[num_vec + offset];
		save_txd = vec->addr64.loaddr;
		flags = 0;

		if ((num_vec == 0) || implicit) {
			flags |= D64_CTRL1_SOF;
		}

		if ((num_vec == (m2m_req->num_tx_vec - 1)) || implicit) {
			flags |= D64_CTRL1_EOF | D64_CTRL1_IOC;
		}

		if (txout == (di->ntxd - 1)) {
			flags |= D64_CTRL1_EOT;
		}

		if (m2m_req->flags & XFER_FROM_LBUF) {
			vec->addr64.loaddr = (uint32)(uintptr)PKTDATA(di->osh,
					(void *)(uintptr)(vec->addr64.loaddr));
		}

		if (m2m_req->flags & XFER_INJ_ERR) {
			flags &= ~(D64_CTRL1_EOF | D64_CTRL1_SOF);
		}

		ASSERT(vec->len);
		pciedev_dma64_dd_upd_64_from_params(di, di->txd64, vec->addr64,
			txout, &flags, vec->len);

		ASSERT(di->txp[txout] == NULL);
		di->txp[txout] = (void *)(uintptr)(save_txd);
		txout = NEXTTXD(txout);
	}

	di->txout = txout;
	di->txavail = di->ntxd - NTXDACTIVE(di->txin, di->txout) - 1;

	if (m2m_req->commit) {
		pciedev_dma64_txcommit_local(di);
	}

	DMA_TRACE(("pcie_m2m_req_submit: di:0x%p m2m_req:0x%p\n", di, m2m_req));

	return 0;

outofrxd:
	DMA_ERROR(("%s: pcie_m2m_req_submit: out of rxds\n", di->name));
	di->rxavail = 0;
	return -1;

outoftxd:
	DMA_ERROR(("%s: pcie_m2m_req_submit: out of txds\n", di->name));
	di->txavail = 0;
	return -1;
}

/** Called when e.g. flushing packets */
void BCMFASTPATH
pciedev_dma_rxreclaim(pciedev_dma_t *di)
{
	void *p;
#ifdef BCMPKTPOOL
	bool origcb = TRUE;
#endif /* BCMPKTPOOL */
	DMA_TRACE(("%s: pciedev_dma_rxreclaim\n", di->name));

#ifdef BCMPKTPOOL
	if (POOL_ENAB(di->pktpool) &&
		((origcb = pktpool_emptycb_disabled(di->pktpool)) == FALSE))
		pktpool_emptycb_disable(di->pktpool, TRUE);
#endif /* BCMPKTPOOL */

	p = pciedev_dma_getnextrxp(di, TRUE);

	while (p != NULL) {
		PKTFREE(di->osh, p, FALSE);
		p = pciedev_dma_getnextrxp(di, TRUE);
	}

#ifdef BCMPKTPOOL
	if (POOL_ENAB(di->pktpool) && origcb == FALSE)
		pktpool_emptycb_disable(di->pktpool, FALSE);
#endif /* BCMPKTPOOL */

	return;
} /* pciedev_dma_rxreclaim */

/** returns entries on the ring, in the order in which they were placed on the ring */
void * BCMFASTPATH
pciedev_dma_getnextrxp(pciedev_dma_t *di, bool forceall)
{
	uint16 i, curr;
	void *rxp;

	if (di->nrxd == 0)
		return (NULL);

	i = di->rxin;

	/* return if no packets posted */
	if (i == di->rxout)
		return (NULL);

	if (di->rxin == di->rs0cd) {
		curr = PCIEDEV_DMA64_RX_CD(di);
		di->rs0cd = curr;
	} else {
		curr = di->rs0cd;
	}

	/* ignore curr if forceall */
	if (!forceall && (i == curr))
		return (NULL);

	/* get the packet pointer that corresponds to the rx descriptor */
	rxp = di->rxp[i];
	ASSERT(rxp);

	di->rxp[i] = NULL;

	di->rxin = NEXTRXD(i);

	di->rxavail = di->nrxd - NRXDACTIVE(di->rxin, di->rxout) - 1;

	return rxp;
}

void BCMFASTPATH
pciedev_dma64_dd_upd_64_from_params(pciedev_dma_t *di, dma64dd_t *ddring, dma64addr_t pa,
	uint outidx, uint32 *flags, uint32 bufcount)
{
	uint32 addrlow, addrhi;
	uint32 ctrl2 = bufcount & D64_CTRL2_BC_MASK;

	/* bit 63 is arleady set for host addresses by the caller */
	addrlow = pa.loaddr + di->dataoffsetlow;
	addrhi = pa.hiaddr + di->dataoffsethigh;
	W_SM(&ddring[outidx].addrlow,
		BUS_SWAP32(OSL_SLICE1_V2A(di->osh, addrhi, addrlow)));
	W_SM(&ddring[outidx].addrhigh, BUS_SWAP32(addrhi));
	W_SM(&ddring[outidx].ctrl1, BUS_SWAP32(*flags));
	W_SM(&ddring[outidx].ctrl2, BUS_SWAP32(ctrl2));

	/* memory barrier before posting the descriptor */
	DMB();
}
