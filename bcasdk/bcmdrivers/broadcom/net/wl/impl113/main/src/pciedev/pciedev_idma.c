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
 * $Id: pciedev_idma.c $
 */

/**
 * @file
 * @brief
 * Source file for PCIE IDMA module. This file contains the functionality to initialize and run the
 * IDMA engines in PCIe cores.
 */

#include <typedefs.h>
#include <osl.h>
#include <sbhnddma.h>
#include <pciedev.h>
#include <pciedev_dmaindices.h>
#include <pciedev_idma.h>
#include <pciedev_priv.h>
#include <pciedev_dbg.h>

#ifdef BCMPCIE_IDMA
#define IDMA_SET_DMAINDEX(i, h, l, s, ts) \
({ \
	HADDR64_HI_SET((i)->daddr64, h); \
	HADDR64_LO_SET((i)->daddr64, l); \
	(i)->size = (s); \
	(ts) -= (s); \
	(l) += (s); \
	(i)++; \
})
#define IDMA_UPD_DMAINDEX(i, h, l) \
({ \
	ASSERT((i)->size != 0); \
	HADDR64_HI_SET((i)->haddr64, h); \
	HADDR64_LO_SET((i)->haddr64, l); \
	(l) += (i)->size; \
	(i)->inited = TRUE; \
	(i)++; \
})

/**
 * Interrupt handler for processing DMA H2D channel 2 interrupts. (IDMA)
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

uint32
pciedev_handler_dma_h2d_idma(uint32 intstatus, void *cbdata)
{
	pciedev_t *pciedev = (pciedev_t*)cbdata;
	uint32 intstatus_frg = 0;
	uint32 intstatus_frg1 UNUSED_VAR = 0;
	int i UNUSED_VAR = 0;
	uint32 index UNUSED_VAR = 0;
	idma_info_t *idma_info = pciedev->idma_info;

	if (intstatus & PD_DMA_INT_MASK_H2D) {
		PCI_TRACE(("IDMA done, ds_state %d\n", pciedev->ds_state));
		pciedev->idma_dmaxfer_active = FALSE;

		if (intstatus & PD_DMA_INT_MASK_H2D_ERRORS) {
			PCI_PRINT(("D2H IDMA error (%08x)\n",
				intstatus));

			if (intstatus & (I_PC | I_PD | I_DE | I_RU)) {
				PCI_ERROR(("idma desc reload from error\n"));
				pciedev_dma_params_init_h2d(pciedev, pciedev->idma_h2d_di);
				if (pciedev_idma_desc_load(pciedev) != BCME_OK) {
					PCI_ERROR(("%s: implicit dma desc load fail\n",
						__FUNCTION__));
					pciedev->idma_info->desc_loaded = FALSE;
				} else {
					pciedev->idma_info->desc_loaded = TRUE;
				}
			}
		}

		if (intstatus & I_RI) {
			intr_module_lock_state_t saved;
			/* There might be new messages in the circular buffer, schedule DMA
			 * for those too
			 */
			pciedev_msgbuf_intr_process(pciedev);

			intr_module_lock(intr_get_inst(pciedev->osh), saved);

			/* Read DMA_H2D_FRG interrupt status and clear */
			intstatus_frg = pciedev_intr_get_status(pciedev->osh,
				PCIEDEV_INTR_DMA_H2D_FRG, TRUE);
			if (PCIE_IDMA64_ACTIVE(pciedev)) {
				idma_info->index = intstatus_frg;
				/* Read DMA_H2D_FRG1 interrupt status and clear */
				intstatus_frg1 = pciedev_intr_get_status(
					pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG1, TRUE);
				idma_info->index1 = intstatus_frg1;
			} else {
				idma_info->index = intstatus_frg & PD_IDMA_COMP;
			}

			intr_module_unlock(intr_get_inst(pciedev->osh), saved);
		} /* if (intstatus & I_RI) */

		if (pciedev->ipc_data_supported) {
			uint32 cnt = pciedev->ipc_data->h2d2_idma_cnt %
				PCIEDEV_IPC_MAX_H2D_DB0;
			pciedev->ipc_data->h2d2_idma_cnt++;
			pciedev->ipc_data->last_idma_done_time[cnt] =
				OSL_SYSUPTIME();
		}
	}

	/* Don't reschedule */
	return 0;
}

/**
 * Interrupt handler for processing H2D DEV0 doorbell 6 interrupts (IntStatus.Doorbell6_HostToDev0).
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

uint32
pciedev_handler_dev2_idma(uint32 intstatus, void *cbdata)
{
	pciedev_t *pciedev = (pciedev_t*)cbdata;

	if (intstatus & PD_DEV2_INTMASK) {
		PCI_TRACE(("H2D2 doorbell, ds_state %d\n",
			pciedev->ds_state));
		pciedev->idma_dmaxfer_active = TRUE;

		if (PCIE_DAR_ENAB(pciedev)) {
			PCIEDEV_PWRREQ_CLEAR(pciedev);
		}

		if (pciedev->ipc_data_supported) {
			uint cnt = pciedev->ipc_data->h2d2_db0_cnt %
				PCIEDEV_IPC_MAX_H2D_DB0;
			pciedev->ipc_data->h2d2_db0_cnt++;
			pciedev->ipc_data->last_h2d2_db0_time[cnt] =
				OSL_SYSUPTIME();
		}
	}

	/* Don't reschedule */
	return 0;
}

int
BCMATTACHFN(pciedev_idma_setup)(struct dngl_bus *pciedev)
{
	pciedev->idma_info = (idma_info_t*) MALLOCZ(pciedev->osh, sizeof(idma_info_t));
	if (pciedev->idma_info == NULL) {
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		TRAP_IN_PCIEDRV(("Setup iDMA: malloc idma_info_t failure\n"));
		goto fail_cleanup;
	}

	pciedev->idma_info->enable = TRUE;
	return BCME_OK;

fail_cleanup:
	return BCME_NOMEM;

} /* pciedev_idma_setup */

void
BCMATTACHFN(pciedev_idma_cleanup)(struct dngl_bus *pciedev)
{
	if (pciedev->idma_info) {
		if (pciedev->idma_info->dmaindex) {
			MFREE(pciedev->osh,
				pciedev->idma_info->dmaindex,
				pciedev->idma_info->dmaindex_sz);
			pciedev->idma_info->dmaindex = NULL;
		}

		pciedev->idma_info->enable = FALSE;
		MFREE(pciedev->osh, pciedev->idma_info, sizeof(idma_info_t));
		pciedev->idma_info = NULL;
	}
} /* pciedev_idma_cleanup */

/** Bind the bus layer iDMA subsystem to the PCIE IPC dongle side */
int
BCMATTACHFN(pciedev_idma_bind_pcie_ipc)(struct dngl_bus *pciedev)
{
	int i = 0;
	dmaindex_t *dmaindex;
	daddr32_t daddr32;
	uint32 size, alloc_sz;
	pcie_ipc_t *pcie_ipc = pciedev->pcie_ipc;
	pcie_ipc_rings_t *pcie_ipc_rings = (pcie_ipc_rings_t*)pcie_ipc->rings_daddr32;
	idma_info_t *idma_info = pciedev->idma_info;
	uint32 idma_h2d_size = (PCIE_RW_INDEX_SZ * pciedev->max_h2d_rings);
	uint32 idma_d2h_size = (PCIE_RW_INDEX_SZ * pciedev->max_d2h_rings);

	/* Use dongle maximum iDMA set capability in the bind phase,
	 * Note: Adjust idma_info->dmaset in the link phase if
	 * Host supports only 16.
	 */
	idma_info->dmaset = BCMPCIE_IDMA_SET16;
	idma_info->dmaset = BCMPCIE_IDMA_SET64;

	/* Allocate FRM write index dmaindex info */
	alloc_sz = sizeof(dmaindex_t) * idma_info->dmaset;
	dmaindex = MALLOCZ(pciedev->osh, alloc_sz);
	if (dmaindex == NULL) {
		PCI_ERROR(("iDMA bind pcie_ipc malloc dmaindex failure\n"));
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		goto fail_cleanup;
	}
	idma_info->dmaindex = dmaindex;
	idma_info->dmaindex_sz = alloc_sz;

	/* Implicit DMAing d2h read and h2d write indices from host memory */
	/* See bcmpcie.h for iDMA partition layout. */
	/* NOTE: iDMA is including Common rings */

	/* 0. D2H_RD */
	daddr32 = pcie_ipc_rings->d2h_rd_daddr32;
	size = idma_d2h_size;
	IDMA_SET_DMAINDEX(dmaindex, 0U, daddr32, size, idma_d2h_size);

	/* 1. H2D_WR */
	daddr32 = pcie_ipc_rings->h2d_wr_daddr32;
	size = BCMPCIE_IDMA_BYTES_PER_SET;
	PCI_PRINT(("%s: using %d iDMA flows per set\n", __FUNCTION__,
		size/sizeof(pcie_rw_index_t)));
	for (i = 1; i < idma_info->dmaset-1; i++) {
		if (i == BCMPCIE_IDMA_SET16)
			idma_info->dmaset_hi_totsize = idma_h2d_size;
		if (size > idma_h2d_size)
			size = idma_h2d_size;
		IDMA_SET_DMAINDEX(dmaindex, 0U, daddr32, size, idma_h2d_size);
		if (idma_h2d_size == 0)
			break;
	}

	/* 2. H2D_WR, rest indices */
	if (idma_h2d_size > 0) {
		size = idma_h2d_size;
		IDMA_SET_DMAINDEX(dmaindex, 0U, daddr32, size, idma_h2d_size);
	}

	PCI_TRACE(("Bind iDMA success\n"));

	return BCME_OK;

fail_cleanup:
	/* pciedev_detach will clean it up. */
	return BCME_NOMEM;

} /* pciedev_idma_bind_pcie_ipc */

void
pciedev_idma_dmaset_fixup(struct dngl_bus *pciedev)
{
	dmaindex_t *dmaindex;

	if (pciedev->idma_info->dmaset_hi_totsize == 0)
		return;

	/* Fix up the size of dmaset 15 if Host does not support iDMA64 */
	dmaindex = pciedev->idma_info->dmaindex;
	dmaindex += (BCMPCIE_IDMA_SET16 - 1);
	dmaindex->size += pciedev->idma_info->dmaset_hi_totsize;

	PCI_PRINT(("iDMA: Fix up dmaset15 size to %d\n", dmaindex->size));

	/* disable interrupts for iDMA 64 */
	pciedev_intr_disable(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG, PD_IDMA64_COMP);
	pciedev_intr_disable(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG1, PD_IDMA64_COMP);

	/* enable interrupts for iDMA 16 only */
	pciedev_intr_enable(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG, PD_IDMA_COMP);

	PCI_INFORM(("%s: iDMA16 Fixup: PCIEDEV_INTR_DMA_H2D_FRG interrupts 0x%x "
		"PCIEDEV_INTR_DMA_H2D_FRG1 interrupts = 0x%x\n", __FUNCTION__,
		pciedev_intr_get_enabled(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG),
		pciedev_intr_get_enabled(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG1)));
}

/** Link the bus layer iDMA subsystem to the PCIE IPC dongle side.
 * Allocate the descriptors for the iDMA's mem2mem engine.
 */
int
pciedev_idma_link_pcie_ipc(struct dngl_bus *pciedev)
{
	uint index = 0;
	uint haddr64_h, haddr64_l;
	dmaindex_t *dmaindex;
	idma_info_t *idma_info;
	pcie_ipc_t *pcie_ipc = pciedev->pcie_ipc;
	pcie_ipc_rings_t *pcie_ipc_rings = (pcie_ipc_rings_t *)pcie_ipc->rings_daddr32;

	if (IS_DEFAULT_HOST_PCIE_IPC(pciedev)) {
		PCI_ERROR(("%s::IS_DEFAULT_HOST_PCIE_IPC() is false!\n", __FUNCTION__));
		goto err_out;
	}

	/* Host acknowledges ability to handle iDMA */
	idma_info = pciedev->idma_info;

	idma_info->dmaset = BCMPCIE_IDMA_SET16;
	if (!(pcie_ipc->hcap1 & PCIE_IPC_HCAP1_IDMA) &&
	    !(pcie_ipc->hcap2 & PCIE_IPC_HCAP2_IDMA64)) {
		PCI_ERROR(("Host does not support iDMA\n"));
		goto err_out;
	}

	if (pcie_ipc->hcap2 & PCIE_IPC_HCAP2_IDMA64) {
		idma_info->dmaset = BCMPCIE_IDMA_SET64;
	} else {
		idma_info->dmaset = BCMPCIE_IDMA_SET16;
		pciedev_idma_dmaset_fixup(pciedev);
	}
	PCI_PRINT(("iDMA: Use IDMA_SET%d\n", idma_info->dmaset));

	/* H2D WR */
	if (HADDR64_IS_ZERO(pcie_ipc_rings->h2d_wr_haddr64)) {
		PCI_ERROR(("%s::H2D HADDR64 is 0\n", __FUNCTION__));
		goto err_out;
	}

	/* D2H RD */
	if (HADDR64_IS_ZERO(pcie_ipc_rings->d2h_rd_haddr64)) {
		PCI_ERROR(("%s::D2H HADDR64 is 0\n", __FUNCTION__));
		goto err_out;
	}

	dmaindex = idma_info->dmaindex;
	/* 0. D2H_RD */
	haddr64_h = HADDR64_HI(pcie_ipc_rings->d2h_rd_haddr64);
	haddr64_l = HADDR64_LO(pcie_ipc_rings->d2h_rd_haddr64);
	IDMA_UPD_DMAINDEX(dmaindex, haddr64_h, haddr64_l);
	index++;

	/* 1. H2D_WR */
	haddr64_h = HADDR64_HI(pcie_ipc_rings->h2d_wr_haddr64);
	haddr64_l = HADDR64_LO(pcie_ipc_rings->h2d_wr_haddr64);
	ASSERT((0xFFFFFFFF - haddr64_l) >= (PCIE_RW_INDEX_SZ * pciedev->max_h2d_rings));
	while (index < idma_info->dmaset && dmaindex->size != 0) {
		IDMA_UPD_DMAINDEX(dmaindex, haddr64_h, haddr64_l);
		index++;
	}

	idma_info->inited = TRUE;

	/* program 16rx/16tx desc and prefetch desc */
	if (!idma_info->desc_loaded && pciedev->idma_h2d_di != 0) {
		pciedev_dma_params_init_h2d(pciedev, pciedev->idma_h2d_di);

		if (pciedev_idma_desc_load(pciedev) != BCME_OK) {
			PCI_ERROR(("implicit dma desc load fail\n"));
			idma_info->desc_loaded = FALSE;
			goto err_out;
		} else {
			idma_info->desc_loaded = TRUE;
		}
	} else {
		PCI_ERROR(("idma not prog, inited %d, desc_loaded %d, h2d_di2 0x%8x\n",
			idma_info->inited, idma_info->desc_loaded,
			(uint32)(pciedev->idma_h2d_di)));
		goto err_out;
	}

#if defined(BCMDBG) || defined(WLTEST)
	index = 0;
	dmaindex = idma_info->dmaindex;
	while (dmaindex->inited && index < idma_info->dmaset) {
		PCI_INFORM(("link idma index%2u size %3u haddr64 0x%x_%08x "
			"daddr64 0x%x\n", index, dmaindex->size,
			dmaindex->haddr64.hi, dmaindex->haddr64.lo,
			dmaindex->daddr64.lo));
		index++; dmaindex++;
	}
#endif

	PCI_TRACE(("Link idma success\n"));

	return BCME_OK;

err_out:
	TRAP_IN_PCIEDRV(("%s::init error\n", __FUNCTION__));
	return BCME_ERROR;
} /* pciedev_idma_link_pcie_ipc */

static uint pd_msglevel = 1;

int
pciedev_idma_init(struct dngl_bus *pciedev)
{
	pcie_devdmaregs_t *dmaregs;
	osl_t *osh = pciedev->osh;
	si_t *sih = pciedev->sih;

	uint idma_n_desc, nrxpost;

	/* Configure the dma engines for both tx and rx */
	dmaregs = &pciedev->regs->u.pcie2.h2d2_dmaregs;
	/*     Hw provides max 16 Implicit dma rx/tx desc.
	*       However current Implicit DMA feature uses only two desc
	*       (h2d write index transfer and d2h read index transfer).
	*       For DMA attach function, it should use grater desc number
	*       than the real use which is two.
	*       Also it should be two's power. So, attach here 16 descs for now.
	*         TBD : to reduce the memory, fix dma apis to attach equal desc number
	*                  as the real use.
	*       Attaches Implicit DMA here because dma attach is in attach context.
	*         TBD : find the way to attach in pciedev_idma_init() instead here,
	*               so we can save memory if implicit dma is not inited.
	*/
	/* Ideally, we should set ntxd and nrxd to MAX_IDMA_DESC+1, but
	* since we don't merge the NOTPOWEROF2_DD from EAGLE so let's
	* twice MAX_IDMA_DESC for ntxd and nrxd.
	*/
	idma_n_desc = BCMPCIE_IDMA_SET16 * 2;
	nrxpost = BCMPCIE_IDMA_SET16;
	idma_n_desc = BCMPCIE_IDMA_SET64 * 2;
	nrxpost = BCMPCIE_IDMA_SET64;

	pciedev->idma_h2d_di =
		pciedev_dma_attach(osh, "H2D", sih,
			&dmaregs->tx, &dmaregs->rx,
			idma_n_desc, idma_n_desc,
			pciedev->tunables[RXBUFSIZE],
			PD_RX_HEADROOM, nrxpost,
			0 /* h2d dma rxoffset */, &pd_msglevel);
	pciedev_dma_params_init_h2d(pciedev, pciedev->idma_h2d_di);

	return BCME_OK;
}

void pciedev_idma_halt(struct dngl_bus *pciedev)
{
}

/** reset implicit dma */
void
pciedev_idma_reset(struct dngl_bus *pciedev, pciedev_dma_t *di)
{
	/* toggle implicit dma mode */
	AND_REG(pciedev->osh, PCIE_pciecontrol(pciedev->autoregs), ~PCIE_IDMA_MODE_EN);
	OR_REG(pciedev->osh, PCIE_pciecontrol(pciedev->autoregs), PCIE_IDMA_MODE_EN);

	/* enable ctrl/rx/tx interrupt index for implicit dma */
	pciedev_intr_enable(pciedev->osh, PCIEDEV_INTR_DMA_H2D_2, PD_DMA_INT_MASK_H2D);
	if (PCIE_IDMA64_ACTIVE(pciedev)) {
		pciedev_intr_enable(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG, PD_IDMA64_COMP);
		pciedev_intr_enable(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG1, PD_IDMA64_COMP);
	} else {
		pciedev_intr_enable(pciedev->osh, PCIEDEV_INTR_DMA_H2D_FRG, PD_IDMA_COMP);
	}

	/* toggle rx dma chan enable */
	pciedev_dma_rxchan_reset(di);
	/* toggle tx dma chan enable */
	pciedev_dma_txchan_reset(di);
}

/* program and prefetch implicit dma 16rx/16tx descriptors */
int
pciedev_idma_desc_load(struct dngl_bus *pciedev)
{
	int i, ret = BCME_OK;
	dmaindex_t *dmaindex;
	pciedev_dma_t *di = pciedev->idma_h2d_di;
	pcie_m2m_req_t *m2m_req = NULL;
	idma_info_t *idma_info = pciedev->idma_info;
	uint size;

	/* set implicit dma mode */
	pciedev_idma_reset(pciedev, pciedev->idma_h2d_di);

	if (!idma_info->inited) {
		PCI_ERROR(("idma desc prg fail because host is not inited\n"));
		ASSERT(0);
		return BCME_ERROR;
	}

	/* Allocate m2m_req, total desc number for both RX and TX */
	size = sizeof(pcie_m2m_req_t) + (idma_info->dmaset * 2 * sizeof(pcie_m2m_vec_t));
	m2m_req = (pcie_m2m_req_t *)MALLOCZ(pciedev->osh, size);
	if (m2m_req == NULL) {
		PCI_ERROR(("idma desc memory allocation fail for size %d\n", size));
		ASSERT(0);
		ret = BCME_NOMEM;
		goto exit;
	}
	m2m_req->vec_max = (idma_info->dmaset * 2);

	PCIE_M2M_REQ_INIT(m2m_req);

	/* Program Rx Desc for frm */
	for (i = 0; i < idma_info->dmaset; i++) {
		dmaindex = &idma_info->dmaindex[i];

		if (!dmaindex->inited)
			break;

		PCIE_M2M_REQ_RX_SETUP(m2m_req, dmaindex->daddr64, dmaindex->size);
	}
	ASSERT(i > 0);

	/* Program Tx Desc for frm */
	for (i = 0; i < idma_info->dmaset; i++) {
		dmaindex = &idma_info->dmaindex[i];

		if (!dmaindex->inited)
			break;

		PCIE_M2M_REQ_TX_SETUP(m2m_req, dmaindex->haddr64, dmaindex->size);
	}

	if (PCIE_M2M_REQ_SUBMIT_IMPLICIT(di, m2m_req)) {
		PCI_ERROR(("idma desc fill failed\n"));
		ASSERT(0);
		ret = BCME_ERROR;
	}

exit:
	/* Free m2m_req */
	if (m2m_req)
		MFREE(pciedev->osh, m2m_req, size);

	return ret;
}
#endif /* BCMPCIE_IDMA */
