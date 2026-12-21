/*
 * PCIEDEV dma indices structures and macro definitions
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
 * $Id: pciedev_dmaindices.h  $
 */

#ifndef _pciedev_dmaindices_h_
#define _pciedev_dmaindices_h_

#include <bcmpcie.h>
/*
 * DMA Index feature: Instead of having the host to PIO into dongle's memory
 * where the 4 arrays carrying the H2D WR, H2D RD, D2H WR and D2H RD indices,
 * the DMA Index feature is used to sync all indices into host memory. Host may
 * directly access the indices from local host system memory (DDR).
 *
 * An optimization call SBTOPCIE_INDICES may be used to sync individually the
 * H2D RD, D2H WR and D2H RD index. SBTOPCIE is not DMA based and CPU savings
 * (not requiring to program mem2mem engines+DMA dones) and PCIE bandwidth
 * reduction (2B index instead of full array) is afforded.
 *
 * Dongle bus layer uses 4 dmaindex_info objects to track the dongle side and
 * host side addresses.
 */

#define PCIE_DMAINDEX_MAXFETCHPENDING   1

/** A DMA Index Context describes an array of indices in dongle and host */
typedef struct dmaindex {
	haddr64_t   haddr64; /**< host address of indices array */
	dma64addr_t daddr64; /**< dongle address of indices array */
	uint32      size;    /**< size in bytes of indices array to dma */
	bool        inited;  /**< host address has been initialized (link phase) */
} dmaindex_t;

struct msgring_cmn_s;
typedef struct msgring_cmn_s msgring_cmn_t;
struct msgring_s;
typedef struct msgring_s msgring_t;
struct dngl_bus;
typedef struct dngl_bus pciedev_t;

/** Use mem2mem DMA to sync indices arrays to/from host */
/* Setup the bus layer dmaindex */
int  BCMATTACHFN(pciedev_setup_dmaindex)(struct dngl_bus *pciedev);
/** Bind the bus layer dmaindex to the PCIE IPC dongle side */
int  BCMATTACHFN(pciedev_dmaindex_bind_pcie_ipc)(struct dngl_bus *pciedev);
/** Link the bus layer dmaindex to the PCIE IPC host side */
int pciedev_dmaindex_link_pcie_ipc(struct dngl_bus *pciedev);

#ifdef SBTOPCIE_INDICES
void pciedev_sync_dmaindex_d2h_rd(struct dngl_bus *pciedev, msgring_t *ring);
#endif /* SBTOPCIE_INDICES */
void pciedev_sync_dmaindex_h2d_rd(struct dngl_bus *pciedev, msgring_cmn_t *cmn);

void pciedev_ring_update_readptr(struct dngl_bus *pciedev, msgring_t *ring,
	uint16 bytes_read);
void pciedev_ring_bme_update_readptr(struct dngl_bus *pciedev, msgring_t *ring,
	uint16 bytes_read);
void pciedev_ring_update_writeptr(msgring_t *ring, uint16 bytes_written);
void pciedev_ring_bme_update_writeptr(struct dngl_bus *pciedev,
	msgring_t *ring, uint16 bytes_written);

#endif /* _pciedev_dmaindices_h */
