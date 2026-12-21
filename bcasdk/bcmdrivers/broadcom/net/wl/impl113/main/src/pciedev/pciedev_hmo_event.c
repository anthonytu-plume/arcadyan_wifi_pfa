/*
 * PCIEDEV HMO Event handling and operations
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
 * $Id: pciedev_hmo_event.c $
 */

#ifdef BCM_HMO_EVENT_RING
#include <typedefs.h>
#include <osl.h>
#include <hnd_cplt.h>
#include <d11_cfg.h>
#include <sbtopcie.h>
#include <pciedev_dmaindices.h>
#include <pciedev_priv.h>
#include <pciedev_ctrlflow.h>
#include <pciedev_txflow.h>
#include <pciedev_sqs.h>
#include <pciedev.h>
#include <pciedev_dbg.h>
#include <pciedev_hmo_event.h>
#include <bcmutils.h>
#include <sbchipc.h>
#include <wlc_cfg.h>
#include <rte.h>
#include <bcmevent.h>
#include <bcmhme.h>
#include <bcmstdlib_s.h>

/* Maximum HMO event size in bytes - based on max event statistics tracked */
#ifndef HMO_EVENT_MAX_SIZE
#define HMO_EVENT_MAX_SIZE	4096
#endif

/* Threshold for dropping low-priority events when ring space is limited */
#ifndef HMO_EVENT_DROP_THOLD
#define HMO_EVENT_DROP_THOLD	64
#endif

/* DMA transfer helper function using BME */
static INLINE int
pciedev_hmo_event_d2h_xfer_bme(osl_t *osh, struct dngl_bus *pciedev, void *pktdata,
	uint16 len, msgring_t *ring)
{
	haddr64_t haddr64;
	uint32 haddr_lo32;
	int ret;

	/* get ring space from d2h ring */
	haddr_lo32 = (uint32)pciedev_get_ring_space(pciedev, ring, MSGBUF_LEN(ring));
	if (haddr_lo32 == NULL) {
		PCI_ERROR(("ring name: %s pciedev_hmo_event_d2h_xfer_bme:"
			"DTOH ring not available\n", pciedev_ring_name(ring)));
		return BCME_ERROR;
	}

	HADDR64_LO_SET(haddr64, haddr_lo32);
	HADDR64_HI_SET(haddr64, HADDR64_HI(MSGBUF_HADDR64(ring)));

	/* Use HME/BME to transfer event data */
	ret = hme_d2h_xfer((const void *)pktdata, &haddr64, len, TRUE, HME_USER_NOOP);
	if (ret < 0) {
		PCI_ERROR(("%s: hme_d2h_xfer error %d\n", __FUNCTION__, ret));
		return BCME_ERROR;
	}

	return BCME_OK;
}

/**
 * Transfer HMO events to the host ring
 * Uses D2H ring WR/RD index mechanism (like PCAP)
 * BUT uses BME for actual data transfer (like hnd_hmo_event_xfer)
 *
 * @param[in] osh        OSL handle
 * @param[in] pciedev    PCIe device context
 * @param[in] p          Packet containing event data
 * @param[in] event_type Event type (for filtering/logging)
 * @return BCME_OK on success, error code otherwise
 */
int
pciedev_hmo_event_xfer(osl_t *osh, struct dngl_bus *pciedev, void *p, uint32 event_type)
{
	uint16 xfer_len = PKTLEN(osh, p);
	uint16 remain_len = 0;
	uint16 req, avail, len = 0;
	uint16 buffers_used = 0;
	uint8 *cur_buf = (uint8 *)PKTDATA(osh, p);
	hmoevent_msg_hdr_t msg_hdr;
	hmoevent_stat_t *hmo_evt = &pciedev->hmoevent_stat;
	msgring_t *ring = pciedev->dtoh_hmoeventcpl;
	int ret = BCME_ERROR;

	STATIC_ASSERT(sizeof(cmn_msg_hdr_t) == sizeof(hmoevent_msg_hdr_t));

	/* Check if HMO event ring is initialized */
	if (!ring || !MSGBUF_INITED(ring)) {
		PCI_INFORM(("%s: HMO event ring not initialized\n", __FUNCTION__));
		return BCME_NOTREADY;
	}

	/* Copy header for modification */
	(void)memcpy_s(&msg_hdr, sizeof(msg_hdr), cur_buf, sizeof(msg_hdr));

	/* Validate message type */
	if (msg_hdr.msg_type != MSG_TYPE_WL_EVENT && msg_hdr.msg_type != MSG_TYPE_RX_PYLD) {
		ret = BCME_ERROR;
		PCI_ERROR(("%s: not supported msg_type %d len %d\n",
			__FUNCTION__, msg_hdr.msg_type, xfer_len));
		goto done;
	}

	/* Check size limits */
	if (xfer_len > HMO_EVENT_MAX_SIZE) {
		PCI_ERROR(("%s: event too large %d > %d\n",
			__FUNCTION__, xfer_len, HMO_EVENT_MAX_SIZE));
		hmo_evt->overlength_cnt++;
		ret = BCME_ERROR;
		goto done;
	}

	/* Calculate required ring slots */
	req = (xfer_len + MSGBUF_LEN(ring) - 1) / MSGBUF_LEN(ring);

	/* Check write space using D2H ring mechanism */
	avail = MSGBUF_WRITE_SPACE_AVAIL(ring);

	/* Low host buffer ring case, drop logging/dbg event types */
	if ((msg_hdr.msg_type == MSG_TYPE_WL_EVENT) && (avail < HMO_EVENT_DROP_THOLD) &&
		((event_type == WLC_E_CEVENT) || (event_type == WLC_E_MACDBG) ||
		(event_type == WLC_E_TRACE))) {
		ret = BCME_NORESOURCE;
		hmo_evt->drop_cnt++;
		PCI_INFORM(("%s: low resource! type %d avail %d len %d\n",
			__FUNCTION__, event_type, avail, xfer_len));
		goto done;
	}

	if (req > avail) {
		/* host buffer ring full, still use legacy path for important events */
		ret = BCME_ERROR;
		PCI_ERROR(("%s: ring full! req %d avail %d len %d\n",
			__FUNCTION__, req, avail, xfer_len));
		goto done;
	}

	/* Fill in HMO event header fields */
	msg_hdr.if_id = PKTIFINDEX(osh, p);
	msg_hdr.xfer_len = xfer_len;
	msg_hdr.magic = HMOEVENT_MAGIC;

	/* Update packet header with HMO event header */
	(void)memcpy_s(cur_buf, PKTLEN(osh, p), &msg_hdr, sizeof(msg_hdr));

	remain_len = xfer_len;

	/* Transfer data in chunks using BME */
	while (remain_len > 0) {
		len = MIN(remain_len, MSGBUF_LEN(ring));

		/* Transfer using BME */
		if (pciedev_hmo_event_d2h_xfer_bme(osh, pciedev, cur_buf, len, ring) == BCME_OK) {
			cur_buf += len;
			remain_len -= len;
			buffers_used++;
			hmo_evt->tot_xfer_len += len;
			ret = BCME_OK;
		} else {
			hmo_evt->xfer_fail++;
			ret = BCME_ERROR;
			goto done;
		}
	}

	hmo_evt->xfer_success += buffers_used;
	ret = BCME_OK;

	/* Statistics for event size */
	if (xfer_len <= 128) {
		hmo_evt->tot_len128_cnt++;
	} else if (xfer_len <= 256) {
		hmo_evt->tot_len256_cnt++;
	} else if (xfer_len <= 512) {
		hmo_evt->tot_len512_cnt++;
	} else if (xfer_len <= 1024) {
		hmo_evt->tot_len1024_cnt++;
	} else if (xfer_len <= 2048) {
		hmo_evt->tot_len2048_cnt++;
	} else {
		/* xfer_len > 2048 && xfer_len <= 4096 (already validated at line 118) */
		hmo_evt->tot_len4096_cnt++;
	}

	if (msg_hdr.msg_type == MSG_TYPE_RX_PYLD) {
		hmo_evt->msg_type_rx_pyld_cnt++;
	}

done:
	if (buffers_used > 0) {
		/* Update write pointer, sync to host, and ring doorbell */
		pciedev_ring_bme_update_writeptr(pciedev, ring, buffers_used * MSGBUF_LEN(ring));
	}

	return ret;
}

/* HMO EVENT cons dump function */
void BCMPAGEABLEFN(pciedev_cons_hmoevent_dump)(void *arg, int argc, char *argv[])
{
	struct dngl_bus *pciedev = (struct dngl_bus *)arg;
	msgring_t *ring;

	if (!pciedev) {
		printf("HMO Event Ring: pciedev is NULL\n");
		return;
	}

	ring = pciedev->dtoh_hmoeventcpl;

	if (!ring || !MSGBUF_INITED(ring)) {
		printf("HMO Event Ring: Not initialized\n");
		return;
	}

	printf("HMO Event Ring:\n");
	printf("    ring:          %s\n", MSGBUF_INITED(ring) ? "Initialized" : "Not Initialized");
	printf("    rd:            %u\n", MSGBUF_RD(ring));
	printf("    wr:            %u\n", MSGBUF_WR(ring));
	printf("    max_items:     %u\n", MSGBUF_MAX(ring));
	printf("    item_size:     %u\n", MSGBUF_LEN(ring));
	printf("    ring_buf:      HI:0x%08x LO:0x%08x\n",
		HADDR64_HI(MSGBUF_HADDR64(ring)),
		HADDR64_LO(MSGBUF_HADDR64(ring)));
	printf("    xfer_success:  %u\n", pciedev->hmoevent_stat.xfer_success);
	printf("    xfer_fail:     %u\n", pciedev->hmoevent_stat.xfer_fail);
	printf("    drop_cnt:      %u\n", pciedev->hmoevent_stat.drop_cnt);
	printf("    rx_pyld_cnt:   %u\n", pciedev->hmoevent_stat.msg_type_rx_pyld_cnt);
	printf("    overlength:    %u (rejected, >4096)\n", pciedev->hmoevent_stat.overlength_cnt);
	printf("    tot_xfer_len:  %u\n", pciedev->hmoevent_stat.tot_xfer_len);
	printf("    length  <=128: %u\n", pciedev->hmoevent_stat.tot_len128_cnt);
	printf("    length  <=256: %u\n", pciedev->hmoevent_stat.tot_len256_cnt);
	printf("    length  <=512: %u\n", pciedev->hmoevent_stat.tot_len512_cnt);
	printf("    length <=1024: %u\n", pciedev->hmoevent_stat.tot_len1024_cnt);
	printf("    length <=2048: %u\n", pciedev->hmoevent_stat.tot_len2048_cnt);
	printf("    length <=4096: %u\n", pciedev->hmoevent_stat.tot_len4096_cnt);
}

/**
 * Setup HMO event ring - dynamically allocated like PCAP
 * Called during attach phase
 * NOTE: HMO event ring does NOT need local buffer pool as data is transferred
 * directly via BME to HME buffer
 */
int
BCMATTACHFN(pciedev_setup_hmo_event_ring)(struct dngl_bus *pciedev)
{
	int ret;

	ASSERT(pciedev->dtoh_hmoeventcpl == NULL);

	if (!(pciedev->dtoh_hmoeventcpl = (msgring_t*) MALLOCZ(pciedev->osh,
		sizeof(msgring_t)))) {
		PCI_ERROR(("Setup HMO Event ring: malloc failure\n"));
		ret = BCME_NOMEM;
		PCIEDEV_MALLOC_ERR_INCR(pciedev);
		goto fail_cleanup;
	}

	/* ringid is invalid (0) for dynamic rings: setup when the dyn ring is created later */
	pciedev->dtoh_hmoeventcpl->cmn.ringid = 0;

	/* HMO event ring does NOT setup msgbuf_lpool - data transferred via BME to HME buffer */

	/* Initialize statistics counters */
	pciedev->hmoevent_stat.xfer_success = 0;
	pciedev->hmoevent_stat.xfer_fail = 0;
	pciedev->hmoevent_stat.drop_cnt = 0;
	pciedev->hmoevent_stat.msg_type_rx_pyld_cnt = 0;
	pciedev->hmoevent_stat.overlength_cnt = 0;
	pciedev->hmoevent_stat.tot_xfer_len = 0;
	pciedev->hmoevent_stat.tot_len128_cnt = 0;
	pciedev->hmoevent_stat.tot_len256_cnt = 0;
	pciedev->hmoevent_stat.tot_len512_cnt = 0;
	pciedev->hmoevent_stat.tot_len1024_cnt = 0;
	pciedev->hmoevent_stat.tot_len2048_cnt = 0;
	pciedev->hmoevent_stat.tot_len4096_cnt = 0;

	return BCME_OK;

fail_cleanup:
	pciedev_cleanup_hmo_event_ring(pciedev);
	return ret;
}

/**
 * Cleanup HMO event ring resources
 */
void
BCMATTACHFN(pciedev_cleanup_hmo_event_ring)(struct dngl_bus *pciedev)
{
	if (pciedev->dtoh_hmoeventcpl != NULL) {
		/* No msgbuf_lpool cleanup needed - HMO event ring uses HME buffer */
		MFREE(pciedev->osh, pciedev->dtoh_hmoeventcpl, sizeof(msgring_t));
	}

	pciedev->dtoh_hmoeventcpl = NULL;
}
#endif /* BCM_HMO_EVENT_RING */
