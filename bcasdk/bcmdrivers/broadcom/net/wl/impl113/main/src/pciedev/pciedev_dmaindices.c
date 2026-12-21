/*
 * PCIEDEV dma index handling and operations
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
 * $Id:$
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <pciedev.h>
#include <pciedev_dbg.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_ctrlflow.h>
#include <bcm_buzzz.h>
#include <sbtopcie.h>
#include <hndbme.h>
/**
 * dmaindex structures are part of the pciedev dngl_bus structure.
 */
int
BCMATTACHFN(pciedev_setup_dmaindex)(struct dngl_bus *pciedev)
{
	uint32 dmaindex_h2d_size = (PCIE_RW_INDEX_SZ * pciedev->max_h2d_rings);
	uint32 dmaindex_d2h_size = (PCIE_RW_INDEX_SZ * pciedev->max_d2h_rings);

	/* H2D direction dmaindex support */
	pciedev->dmaindex_h2d_wr.size = dmaindex_h2d_size;
	pciedev->dmaindex_h2d_rd.size = dmaindex_h2d_size;

	/* D2H direction dmaindex support */
	pciedev->dmaindex_d2h_wr.size = dmaindex_d2h_size;
	pciedev->dmaindex_d2h_rd.size = dmaindex_d2h_size;

	return BCME_OK;

} /* pciedev_setup_dmaindex */

/**
 * Bind the bus layer dmaindex feature to the dongle side of PCIE IPC.
 * Each of the 4 Indices arrays' dongle address and size are retrieved and
 * saved in the bus layer as part of the PCIE IPC BIND phase. The Host side
 * addresses will be retrieved and and saved later in the PCIE IPC LINK
 * phase, at which time the dmaindex support will be enabled for the rings.
 */
int
BCMATTACHFN(pciedev_dmaindex_bind_pcie_ipc)(struct dngl_bus *pciedev)
{
	pcie_ipc_t *pcie_ipc = pciedev->pcie_ipc;
	pcie_ipc_rings_t *pcie_ipc_rings = (pcie_ipc_rings_t*)pcie_ipc->rings_daddr32;

	/* Bind H2D WR and RD indices arrays' dongle side info */
	pciedev->dmaindex_h2d_wr.daddr64.lo = pcie_ipc_rings->h2d_wr_daddr32;
	pciedev->dmaindex_h2d_rd.daddr64.lo = pcie_ipc_rings->h2d_rd_daddr32;

	PCI_INFORM(("h2d [sz %u wr 0x%08x rd 0x%08x]\n",
		pciedev->dmaindex_h2d_wr.size,
		pciedev->dmaindex_h2d_wr.daddr64.lo,
		pciedev->dmaindex_h2d_rd.daddr64.lo));

	/* Bind D2H WR and RD indices arrays' dongle side info */
	pciedev->dmaindex_d2h_wr.daddr64.lo = pcie_ipc_rings->d2h_wr_daddr32;
	pciedev->dmaindex_d2h_rd.daddr64.lo = pcie_ipc_rings->d2h_rd_daddr32;

	PCI_INFORM(("d2h [sz %u wr 0x%08x rd 0x%08x]\n",
		pciedev->dmaindex_d2h_wr.size,
		pciedev->dmaindex_d2h_wr.daddr64.lo,
		pciedev->dmaindex_d2h_rd.daddr64.lo));

	PCI_TRACE(("Bind dmaindex success\n"));

	return BCME_OK;

} /* pciedev_dmaindex_bind_pcie_ipc */

/**
 * Link the bus layer dmaindex feature to the host side of PCIE IPC.
 * Each of the 4 Indices arrays' host address are retrieved and saved in the
 * bus layer as part of the PCIE IPC BIND phase.
 */
int
pciedev_dmaindex_link_pcie_ipc(struct dngl_bus *pciedev)
{
	pcie_ipc_t *pcie_ipc = pciedev->pcie_ipc;
	pcie_ipc_rings_t *pcie_ipc_rings = (pcie_ipc_rings_t*)pcie_ipc->rings_daddr32;

	/* Link H2D WR indices arrays' host side info */
	if (!HADDR64_IS_ZERO(pcie_ipc_rings->h2d_wr_haddr64))
	{
		HADDR64_SET(pciedev->dmaindex_h2d_wr.haddr64,
		              pcie_ipc_rings->h2d_wr_haddr64);
		pciedev->dmaindex_h2d_wr.inited = TRUE;

		PCI_INFORM(("link dmaindex h2d wr" HADDR64_FMT "\n",
			HADDR64_VAL(pciedev->dmaindex_h2d_wr.haddr64)));
	} else {
		TRAP_IN_PCIEDRV(("No host's dmaindex h2d wr info\n"));
	}

	/* Link H2D RD indices arrays' host side info */
	if (!HADDR64_IS_ZERO(pcie_ipc_rings->h2d_rd_haddr64))
	{
		HADDR64_SET(pciedev->dmaindex_h2d_rd.haddr64,
		              pcie_ipc_rings->h2d_rd_haddr64);
		pciedev->dmaindex_h2d_rd.inited = TRUE;

		PCI_INFORM(("link dmaindex h2d rd" HADDR64_FMT "\n",
			HADDR64_VAL(pciedev->dmaindex_h2d_rd.haddr64)));
	} else {
		TRAP_IN_PCIEDRV(("No host's dmaindex h2d rd info\n"));
	}

	/* Link D2H WR indices arrays' host side info */
	if (!HADDR64_IS_ZERO(pcie_ipc_rings->d2h_wr_haddr64))
	{
		HADDR64_SET(pciedev->dmaindex_d2h_wr.haddr64,
		              pcie_ipc_rings->d2h_wr_haddr64);
		pciedev->dmaindex_d2h_wr.inited = TRUE;

		PCI_INFORM(("link dmaindex d2h wr" HADDR64_FMT "\n",
			HADDR64_VAL(pciedev->dmaindex_d2h_wr.haddr64)));
	} else {
		PCI_ERROR(("No host's dmaindex d2h wr info\n"));
	}

	/* Link D2H RD indices arrays' host side info */
	if (!HADDR64_IS_ZERO(pcie_ipc_rings->d2h_rd_haddr64))
	{
		HADDR64_SET(pciedev->dmaindex_d2h_rd.haddr64,
		              pcie_ipc_rings->d2h_rd_haddr64);
		pciedev->dmaindex_d2h_rd.inited = TRUE;

		PCI_INFORM(("link dmaindex d2h rd" HADDR64_FMT "\n",
			HADDR64_VAL(pciedev->dmaindex_d2h_rd.haddr64)));
	} else {
		PCI_ERROR(("No host's dmaindex d2h rd info\n"));
	}

	PCI_TRACE(("Link dmaindex success\n"));

	return BCME_OK;

} /* pciedev_dmaindex_link_pcie_ipc */

void /* Sync to host, dmaindex_h2d_rd of H2D rings[common rings + flow rings] */
pciedev_sync_dmaindex_h2d_rd(struct dngl_bus * pciedev, msgring_cmn_t * cmn)
{
	uint32 array_idx;
	uint32 haddr_lo32;
	uint32 haddr_hi32;
	uint64 haddr_u64;
	uint32 index_val;
	const size_t index_sz = PCIE_RW_INDEX_SZ;

#ifdef PCIE_HBQD
	BUZZZ_KPI_QUE1(KPI_QUE_BUS_RD_UPD, 2, cmn->rd_ptr->idx, cmn->ringid);
	BUZZZ_KPI_LAT(KPI_QUE_BUS_RD_UPD, 2, cmn->rd_ptr->idx, cmn->ringid);
#else
	BUZZZ_KPI_QUE1(KPI_QUE_BUS_RD_UPD, 2, *cmn->rd_ptr, cmn->ringid);
	BUZZZ_KPI_LAT(KPI_QUE_BUS_RD_UPD, 2, *cmn->rd_ptr, cmn->ringid);
#endif

	array_idx  = cmn->ringid; // In H2D rings, ringid is array index

	// Compute host address where the h2d_rd will be transferred
	haddr_hi32 = HADDR64_HI(pciedev->dmaindex_h2d_rd.haddr64);
	haddr_lo32 = HADDR64_LO(pciedev->dmaindex_h2d_rd.haddr64);
	haddr_lo32 = (uint32)BCMPCIE_RW_INDEX_ADDR(haddr_lo32, index_sz, array_idx);
	haddr_u64  = LOHI32_TO_U64(haddr_lo32, haddr_hi32);

	// Transfer h2d_rd to host h2d_rd indices array by pio in D2H direction
#ifdef PCIE_HBQD
	index_val  = cmn->rd_ptr->idx; // value to transfer to host from MSGBUF
#else
	index_val  = *cmn->rd_ptr;
#endif
	sbtopcie_pio((uintptr)&index_val, haddr_u64, index_sz, SBTOPCIE_DIR_D2H);
}

#ifdef SBTOPCIE_INDICES
void /* Sync from host, dmaindex_d2h_rd for D2H completion ring */
pciedev_sync_dmaindex_d2h_rd(struct dngl_bus * pciedev, msgring_t* ring)
{
	uint32 array_idx;
	uint32 haddr_lo32;
	uint32 haddr_hi32;
	uint64 haddr_u64;
	uint32 index_val;
	const size_t index_sz = PCIE_RW_INDEX_SZ;

	// D2H ring, need to compute array index from ringid
	array_idx  = BCMPCIE_D2H_RING_IDX(ring->cmn.ringid);

	// Compute host address from where the d2h_rd will be retrieved
	haddr_hi32 = HADDR64_HI(pciedev->dmaindex_d2h_rd.haddr64);
	haddr_lo32 = HADDR64_LO(pciedev->dmaindex_d2h_rd.haddr64);
	haddr_lo32 = (uint32)BCMPCIE_RW_INDEX_ADDR(haddr_lo32, index_sz, array_idx);
	haddr_u64  = LOHI32_TO_U64(haddr_lo32, haddr_hi32);

	// Fetch d2h_rd from host d2h_rd indices array by pio in H2D direction
	sbtopcie_pio((uintptr)&index_val, haddr_u64, index_sz, SBTOPCIE_DIR_H2D);
	MSGBUF_RD(ring) = index_val; // value fetched from host saved into MSGBUF
}
#endif /* SBTOPCIE_INDICES */

void
pciedev_h2d_submit_bme_sync_rd(struct dngl_bus * pciedev, msgring_cmn_t * cmn)
{
	uint32 array_idx;
	uint32 haddr_lo32;
	uint32 haddr_hi32;
	uint64 haddr_u64;
	uint64 daddr_u64;
	const size_t index_sz = PCIE_RW_INDEX_SZ;

	ASSERT(pciedev->dmaindex_h2d_rd.inited);
	ASSERT(pciedev->bme_d2h_key != BME_INVALID);

	array_idx  = BCMPCIE_H2D_RING_IDX(cmn->ringid);

	// Compute host address where the h2d_rd will be transferred
	haddr_hi32 = HADDR64_HI(pciedev->dmaindex_h2d_rd.haddr64);
	haddr_lo32 = HADDR64_LO(pciedev->dmaindex_h2d_rd.haddr64);
	haddr_lo32 = (uint32)BCMPCIE_RW_INDEX_ADDR(haddr_lo32, index_sz, array_idx);
	haddr_u64  = LOHI32_TO_U64(haddr_lo32, haddr_hi32);

	// Transfer h2d_rd to host h2d_rd indices array by BME in D2H direction
#ifdef PCIE_HBQD
	pciedev->index_val  = cmn->rd_ptr->idx; // value to transfer to host from MSGBUF
#else
	pciedev->index_val  = *cmn->rd_ptr;
#endif
	daddr_u64 = (uint64)(uintptr)&pciedev->index_val;

	PCI_TRACE(("%s: bme sync rdidx to"HADDR64_FMT " from" HADDR64_FMT " len %ld\n",
		__FUNCTION__, HADDR_U64_VAL(haddr_u64),
		HADDR_U64_VAL(daddr_u64), index_sz));

	pciedev_bme_xfer(pciedev, pciedev->bme_d2h_key, daddr_u64, haddr_u64, index_sz);
}

void
pciedev_d2h_cpl_bme_sync_wr(struct dngl_bus *pciedev, msgring_t *ring)
{
	uint32 array_idx;
	uint32 haddr_lo32;
	uint32 haddr_hi32;
	uint64 haddr_u64;
	uint64 daddr_u64;
	const size_t index_sz = PCIE_RW_INDEX_SZ;

	ASSERT(ring == pciedev->dtoh_ctrlcpl ||
#ifdef BCM_PCAP
		ring == pciedev->pcap_cpl_ring ||
#endif /* BCM_PCAP */
#ifdef BCM_HMO_EVENT_RING
		ring == pciedev->dtoh_hmoeventcpl ||
#endif /* BCM_HMO_EVENT_RING */
		FALSE);

	// D2H ring, need to compute array index from ringid
	array_idx  = BCMPCIE_D2H_RING_IDX(ring->cmn.ringid);

	// Compute host address where the d2h_wr will be transferred
	haddr_hi32 = HADDR64_HI(pciedev->dmaindex_d2h_wr.haddr64);
	haddr_lo32 = HADDR64_LO(pciedev->dmaindex_d2h_wr.haddr64);
	haddr_lo32 = (uint32)BCMPCIE_RW_INDEX_ADDR(haddr_lo32, index_sz, array_idx);
	haddr_u64  = LOHI32_TO_U64(haddr_lo32, haddr_hi32);

	// Transfer d2h_wr to host d2h_wr indices array by BME in D2H direction
	pciedev->index_val  = MSGBUF_WR(ring); // value to transfer to host from MSGBUF
	daddr_u64  = (uint64)(uintptr)&pciedev->index_val;

	PCI_TRACE(("%s: bme sync wridx to"HADDR64_FMT " from" HADDR64_FMT " len %ld\n",
		__FUNCTION__, HADDR_U64_VAL(haddr_u64),
		HADDR_U64_VAL(daddr_u64), index_sz));

	pciedev_bme_xfer(pciedev, pciedev->bme_d2h_key, daddr_u64, haddr_u64, index_sz);
}

/** H2D direction: update h2d ring read pointer after h2d dma is complete */
void
pciedev_ring_update_readptr(struct dngl_bus *pciedev, msgring_t *ring, uint16 bytes_read)
{
	uint16 index_read;
	uint16 rd_idx;

	ASSERT(ring);

	index_read = bytes_read / MSGBUF_LEN(ring);
	ASSERT(index_read <= MSGBUF_MAX(ring));

	if (index_read == 0) {
		PCI_ERROR(("pciedev_ring_update_readeptr: index_read is 0\n"));
		ASSERT(index_read);
	}

	rd_idx = MSGBUF_RD(ring);

	/* Update the read pointer */
	if ((rd_idx + index_read) >= MSGBUF_MAX(ring))
		MSGBUF_RD(ring) = (rd_idx + index_read) - MSGBUF_MAX(ring);
	else
		MSGBUF_RD(ring) = (rd_idx + index_read);
}

/** H2D direction: update h2d ring read pointer after h2d bme is complete */
void
pciedev_ring_bme_update_readptr(struct dngl_bus *pciedev, msgring_t *ring, uint16 bytes_read)
{
	pciedev_ring_update_readptr(pciedev, ring, bytes_read);

	pciedev_h2d_submit_bme_sync_rd(pciedev, &ring->cmn);
}

/** D2H direction: Update write ptr after d2h dma complete */
void
pciedev_ring_update_writeptr(msgring_t *ring, uint16 bytes_written)
{
	uint16 wrt_idx;
	uint16 index;

	ASSERT(ring);

	index = bytes_written / MSGBUF_LEN(ring);
	ASSERT(index <= MSGBUF_MAX(ring));

	if (index == 0) {
		PCI_ERROR(("pciedev_ring_update_writeptr: index is 0\n"));
		ASSERT(index);
	}

	wrt_idx = MSGBUF_WR(ring);

	/* Update Write pointer */
	if ((wrt_idx + index) >= MSGBUF_MAX(ring)) {
		MSGBUF_WR(ring) = (wrt_idx + index) - MSGBUF_MAX(ring);
	} else {
		MSGBUF_WR(ring) = (wrt_idx + index);
	}
}

/** D2H direction: Update write ptr after d2h bme complete */
void
pciedev_ring_bme_update_writeptr(struct dngl_bus *pciedev,
	msgring_t *ring, uint16 bytes_written)
{
	ASSERT(pciedev->dmaindex_d2h_wr.inited);

	pciedev_ring_update_writeptr(ring, bytes_written);

	pciedev_d2h_cpl_bme_sync_wr(pciedev, ring);

	pciedev_ring_d2h_doorbell_ringer(pciedev, ring);
}
