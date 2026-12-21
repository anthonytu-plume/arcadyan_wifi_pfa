/*
 * Generic Broadcom PCIE IDMA engine SW interface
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
 * $Id: pciedev_idma.h $
 */

#ifndef _PCIEDEV_IDMA_H_
#define _PCIEDEV_IDMA_H_

#include <typedefs.h>
#include <osl_decl.h>
#include <siutils.h>
#include <sbhnddma.h>
#include <bcmutils.h>
#include <dngl_bus.h>
#include <bcmpcie.h>
#include <pciedev_dma.h>
#include <pciedev_priv.h>

/* Check if IDMA64 is ACTIVE after Host Dongle PCIE IPC training */
#ifdef BCMPCIE_IDMA

#define PCIE_IDMA64_ACTIVE(pciedev) \
	(pciedev->idma_info->dmaset == BCMPCIE_IDMA_SET64) ? TRUE : FALSE

/** Array of H2D WR indices array, similar to dmaindex */
typedef struct idma_info {
	uint32      index; /* DMA_H2D_FRG interrupt status */
	uint32      index1; /* DMA_H2D_FRG1 interrupt status */
	bool        enable; /* use dma channel 2 */
	bool        inited; /* host and dev address are ready */
	bool        desc_loaded; /* desc is loaded */
	bool        chan_disabled; /* for memory retention */
	dmaindex_t  *dmaindex; /* dmaindex info */
	uint16      dmaset; /* Flow Ring group set, 16 or 64 */
	uint16      dmaindex_sz;
	uint16      dmaset_hi_totsize; /* total size in bytes of dmaset 16 ~ 63 */
} idma_info_t;

int pciedev_idma_desc_load(struct dngl_bus *pciedev);

/** Use Implicit DMA HW to transfer a subset of the DMA indices to dongle */
int  BCMATTACHFN(pciedev_idma_setup)(struct dngl_bus *pciedev);
void BCMATTACHFN(pciedev_idma_cleanup)(struct dngl_bus *pciedev);

int pciedev_idma_init(struct dngl_bus *pciedev);
void pciedev_idma_halt(struct dngl_bus *pciedev);
void pciedev_idma_reset(struct dngl_bus *pciedev, pciedev_dma_t *di);

/** Bind the Bus layer iDMA to the PCIE IPC dongle side */
int  BCMATTACHFN(pciedev_idma_bind_pcie_ipc)(struct dngl_bus *pciedev);
/** Link the Bus layer iDMA to the PCIE IPC host side */
int  pciedev_idma_link_pcie_ipc(struct dngl_bus *pciedev);
void pciedev_idma_dmaset_fixup(struct dngl_bus *pciedev);
uint32 pciedev_handler_dev2_idma(uint32 intstatus, void *cbdata);
uint32 pciedev_handler_dma_h2d_idma(uint32 intstatus, void *cbdata);
#endif /* BCMPCIE_IDMA */

#endif /* _PCIEDEV_IDMA_H_ */
