/*
 * @file
 * @brief
 *
 *  Air-IQ data capture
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
 * $Id: wlc_airiq_capture.c 880518 2026-10-13 21:14:58Z $
 *
 */

#include <wlc_airiq.h>
#include <bcmstdlib_s.h>
#include <bcm_context.h>
#include <bcm_globals.h>
#include <wlc_event_utils.h>
#include <wlc_event.h>
#include <wlc_vasip.h>
#include <wl_tmr.h>
#include <wlc_bmac.h>

#include <phy_utils_reg.h>
#include <phy_utils_var.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#include <phy_ac_info.h>
#include <phy_intr.h>
#include <wlc_phyreg_ac.h>
#include <bcm_m2m.h>

#ifdef linux
#include <linux/skbuff.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <wl_linux.h>
#endif

#ifdef WLPHYDSP
#include <d11phydsp_code.h>
#include <wlc_phydsp.h>
#endif

uint32 * wlc_airiq_fftbuf_readbytes(airiq_info_t *airiqh, uint32 bytes, uint32 addr,
	uint32 **wrapaddr, uint32 *wrapbytes);

#ifdef WL_EAP_FFT_SAMPLE
void
wlc_airiq_hwfftcapture(airiq_info_t *airiqh, fft_sample_collect_header_t *fftdata, int32 len)
{
	uint8 *buffer;
	airiq_fftdata_header_t *hdr;
	int32 datalen = len - 32 + sizeof(airiq_fftdata_header_t);
	chanspec_t chanspec;
	uint16 seqno, gaincode;
	uint32 timestamp;
#ifdef __LATENCY_DBG
	uint16 latency;
#endif
	/* FFT header byte array - core revs before 128
	 * header[0:3]: magic number
	 * header[4:7]: TSF timestamp
	 * header[8:9]: Seq #
	 * header[10:11]: channel
	 * header[12:13]: latency
	 * header[14:15]: Gain
	 * header[16:31]: Reserved
	 */
	timestamp = ltoh32(fftdata->timestamp);
	seqno     = ltoh16(fftdata->seq_num);
	chanspec  = ltoh16(fftdata->chanspec);
	gaincode  = ltoh16(fftdata->rxgain);

#ifdef __LATENCY_DBG
	latency   = ltoh16(fftdata->latency);
	{
		static uint last_timestamp;
		if (CHSPEC_CHANNEL(chanspec) != CHSPEC_CHANNEL(airiqh->wlc->chanspec))
			WL_AIRIQ(("%s: CH:%d(0x%X) RX CH:%d(0x%X) seq:%d interval:%d latency:%d\n",
				__FUNCTION__, CHSPEC_CHANNEL(airiqh->wlc->chanspec),
				airiqh->wlc->chanspec, CHSPEC_CHANNEL(chanspec),
				chanspec, seqno, (timestamp - last_timestamp), latency));
		last_timestamp = timestamp;
	}
#endif /* __LATENCY_DBG */
	if (seqno - airiqh->seqno_last > 100) {
		/* toss */
		WL_AIRIQ(("%s: Toss FFT chanspec: 0x%x timestamp=0x%x seq: %d gaincode: %d\n",
			__FUNCTION__, chanspec, timestamp, seqno, gaincode));
		return;
	}

	airiqh->seqno_last = seqno;

	airiqh->fft_count++;
	buffer = wlc_airiq_msg_get_buffer(airiqh, datalen);

	if (buffer) {
		hdr = (airiq_fftdata_header_t *)buffer;

		/* Setup the data hdr */
		hdr->timestamp = timestamp;
		hdr->seqno = seqno;
		hdr->flags = 0;
		hdr->message_type = MESSAGE_TYPE_FFTCPX;
		hdr->corerev = airiqh->wlc->pub->corerev;
		hdr->unit = airiqh->wlc->pub->unit;
		hdr->size_bytes = datalen;
		hdr->data_bytes = len-32;
		hdr->fc_mhz = (uint16)airiq_chanspec2fc(chanspec);
		hdr->chanspec = chanspec;
		hdr->gaincode = gaincode;

		switch (hdr->data_bytes) {
		case 256:   /* 20 MHz */
			hdr->bins = 64;
			break;
		case 512:   /* 40 MHz */
			hdr->bins = 128;
			break;
		case 1024:  /* 80 MHz */
			hdr->bins = 256;
			break;
		default:
			WL_ERROR(("wl%d: %s: Unknown FFT length: %d bytes\n",
				WLCWLUNIT(airiqh->wlc), __FUNCTION__, len));
			return;
		}

		/* copy the FFT IQ data */
			memcpy(buffer + sizeof(airiq_fftdata_header_t), &fftdata[1],
				hdr->data_bytes);
		wlc_airiq_msg_sendup(airiqh, datalen, TRUE);
	} else {
		WL_ERROR(("wl%d: %s: Could not get bytes: queue full\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__));
	}
}
#endif /* WL_EAP_FFT_SAMPLE */

#ifdef WLPHYDSP
#if defined(linux) && !defined(DONGLEBUILD)
static void wl_process_airiq_header(airiq_info_t *airiqh, airiq_iqphy_header_t *hdr_only);
#endif

void wlc_airiq_phyiqcapture_multiple(airiq_info_t *airiqh)
{
	uint8 *buffer;
	wlc_info_t *wlc = airiqh->wlc;
	airiq_iqphy_header_t *iqphy_hdr;
	uint16 cap_cnt;
	chanspec_t chanspec = 0, chanspec3x3 = 0;
	uint16 seqno = 0;
	uint32 gain, bw;
	uint16 hdr_bins, hdr_data_bytes;
	uint32 iq_data_len;
	int32 hdr_only_size;

	phy_info_t *pi;

	pi = WLC_PI(airiqh->wlc);
	if (!airiqh->wlc->pub->up) {
		/* Interface down */
		return;
	}

	airiqh->fft_count++;
	gain        = airiqh->gaindb;
	seqno       = airiqh->fft_count;
	chanspec    = airiqh->scan_chanspec;
	if (airiqh->phy_mode == PHYMODE_3x3_1x1){
		chanspec3x3 = pi->radio_chanspec;
	} else {
		chanspec3x3 = 0;
	}

	bw = CHSPEC_BW(chanspec);
	switch (bw) {
	case WL_CHANSPEC_BW_20:
	case WL_CHANSPEC_BW_40:
	case WL_CHANSPEC_BW_80:
	case WL_CHANSPEC_BW_160:
		break;
	default:
		WL_ERROR(("wl%d: %s: Unknown bandwidth: %d bw\n",
			WLCWLUNIT(wlc), __FUNCTION__, bw));
		return;
	}

	/* bins/data_bytes/iq_data_len must reflect the actual number of real IQ
	 * samples per capture - airiq_blkSize samples/block times airiq_blkNum
	 * blocks - not just the channel's native bandwidth. wl_process_airiq_header()
	 * copies exactly iq_data_len bytes per capture, so sizing it to the
	 * bandwidth alone silently truncated every multi-block (binres > 0)
	 * capture down to a single block's worth of samples, forcing
	 * fft_capture.c to zero-pad even though the extra samples were actually
	 * captured. Mirrors the sample-count calculation in
	 * wlc_airiq_phy_enable_fft_capture() (wlc_airiq_phy.c).
	 */
	{
		uint32 num_samp_per_blk;
		uint32 total_samples;

		switch (airiqh->airiq_blkSize) {
		case AIRIQ_SAMPS_PER_BLK_128:
			num_samp_per_blk = 128;
			break;
		case AIRIQ_SAMPS_PER_BLK_256:
			num_samp_per_blk = 256;
			break;
		case AIRIQ_SAMPS_PER_BLK_512:
			num_samp_per_blk = 512;
			break;
		case AIRIQ_SAMPS_PER_BLK_1024:
			num_samp_per_blk = 1024;
			break;
		default:
			WL_ERROR(("wl%d: %s: Unknown airiq_blkSize: %d\n",
				WLCWLUNIT(wlc), __FUNCTION__, airiqh->airiq_blkSize));
			return;
		}

		total_samples = num_samp_per_blk * (uint32)airiqh->airiq_blkNum;
		/* Only the 16-bit header fields are capped; iq_data_len must stay
		 * uncapped or the host would copy fewer bytes than were captured.
		 */
		hdr_bins = (total_samples > 0xffffu) ? 0xffffu : (uint16)total_samples;

		/* Wire format is 4 bytes/complex sample (2B I + 2B Q) regardless of
		 * airiq_sampSize - matches fft_capture.c's nsamples_avail = data_bytes / 4.
		 */
		iq_data_len = total_samples * 4;
		hdr_data_bytes = (iq_data_len > 0xffffu) ? 0xffffu : (uint16)iq_data_len;
	}

	/* Send header-only event - no IQ data in the event packet */
	hdr_only_size = sizeof(airiq_iqphy_header_t);
	buffer = wlc_airiq_msg_get_buffer(airiqh, hdr_only_size);
	if (!buffer) {
		WL_ERROR(("wl%d %s: buffer fail.\n", WLCWLUNIT(airiqh->wlc), __FUNCTION__));
		return;
	}

	/* Setup the header-only data hdr */
	iqphy_hdr = (airiq_iqphy_header_t *)buffer;
	iqphy_hdr->seqno = seqno;
	iqphy_hdr->flags = 0;
	iqphy_hdr->message_type = MESSAGE_TYPE_IQCPX_PHYDSP;
	iqphy_hdr->corerev = wlc->pub->corerev;
	iqphy_hdr->unit = wlc->pub->unit;
	iqphy_hdr->size_bytes = hdr_only_size;
	iqphy_hdr->fc_mhz = (uint16)airiq_chanspec2fc(chanspec);
	iqphy_hdr->chanspec = chanspec;
	iqphy_hdr->gaincode = gain;
	iqphy_hdr->fc_3x3_mhz = (uint16)airiq_chanspec2fc(chanspec3x3);
	iqphy_hdr->bins = hdr_bins;
	iqphy_hdr->data_bytes = hdr_data_bytes;
	iqphy_hdr->timestamp = 0;

	/* Read capture count from PHY DSP */
	AIRIQ_PHYDSP_READ(airiqh->wlc->hw, airiq_capture_seqnum, &cap_cnt);
	iqphy_hdr->count = cap_cnt;
	iqphy_hdr->stride = airiqh->airiq_capture_stride;

	/* Set IQ data location info for host to read directly from HME/DMA buffer */
#if defined(DONGLEBUILD)
	iqphy_hdr->iq_data_offset = AIRIQ_HME_HDR_SIZE;
#else
	iqphy_hdr->iq_data_offset = 0;
#endif
	iqphy_hdr->iq_data_len = iq_data_len;
	iqphy_hdr->airiq_sampSize = airiqh->airiq_sampSize;
	iqphy_hdr->airiq_blkSize = airiqh->airiq_blkSize;

#if defined(DONGLEBUILD)
	/* Send header-only event - host will expand with IQ data */
	wl_airiq_sendup_data(airiqh, buffer, hdr_only_size, AIRIQ_EVENT_DATA_HEADER);
	wlc_airiq_msg_reset(airiqh);

	AIRIQ_PHYDSP_WRITE(wlc->hw, airiq_capture_enable, 0);
	airiqh->fft_count = airiqh->capture_limit;
	airiqh->pkt_up_counter += (cap_cnt - 1);
	/* DONGLE mode: Wait for DHD to copy data from HME buffer */
	airiqh->iqdata_capture_state = AIRIQ_STATE_HME_COPY_IN_PROGRESS;
#else
	/* NIC mode: Bypass event, process directly */
	wl_process_airiq_header(airiqh, (airiq_iqphy_header_t *)buffer);
	wlc_airiq_msg_reset(airiqh);

	AIRIQ_PHYDSP_WRITE(wlc->hw, airiq_capture_enable, 0);
	airiqh->fft_count = airiqh->capture_limit;
	airiqh->pkt_up_counter += (cap_cnt - 1);
#endif
}

void wlc_airiq_phyiqcapture(airiq_info_t *airiqh)
{

	int32 datalen = 0;
	uint8 *buffer;
	wlc_info_t *wlc = airiqh->wlc;
	airiq_iqphydata_header_t *iqphy_hdr;
	chanspec_t chanspec = 0, chanspec3x3 = 0;
	uint16 seqno = 0;
	uint32 timestamp, gain, bw;
	uint16 hdr_bins, hdr_data_bytes;
	phy_info_t *pi;
	uint32 *iqbuf;
	airiq_metadata_t airiq_metadata;

	pi = WLC_PI(airiqh->wlc);
	if (!airiqh->wlc->pub->up) {
		/* Interface down */
		return;
	}

	iqbuf   = (uint32 *)(wlc->airiq->m2m_buffer);
	airiqh->fft_count++;
	gain        = airiqh->gaindb;
	timestamp   = *(uint32 *)(wlc->airiq->m2m_buffer);
	seqno       = airiqh->fft_count;
	chanspec    = airiqh->scan_chanspec;
	if (airiqh->phy_mode == PHYMODE_3x3_1x1){
		chanspec3x3 = pi->radio_chanspec;
	} else {
		chanspec3x3 = 0;
	}
	bw = CHSPEC_BW(chanspec);

	switch (bw) {
	case WL_CHANSPEC_BW_20:
		datalen =  FFT_SZ(20) + sizeof(airiq_iqphydata_header_t);
		hdr_bins = FFT_BINS_CNT(20);
		hdr_data_bytes = FFT_SZ(20);
		break;
	case WL_CHANSPEC_BW_40:
		datalen =  FFT_SZ(40) + sizeof(airiq_iqphydata_header_t);
		hdr_bins = FFT_BINS_CNT(40);
		hdr_data_bytes = FFT_SZ(40);
		break;
	case WL_CHANSPEC_BW_80:
		datalen = FFT_SZ(80) + sizeof(airiq_iqphydata_header_t);
		hdr_bins = FFT_BINS_CNT(80);
		hdr_data_bytes = FFT_SZ(80);
		break;
	default:
		WL_ERROR(("wl%d: %s: Unknown bandwidth: %d bw\n",
			WLCWLUNIT(wlc), __FUNCTION__, bw));
		return;
	}

	OSL_CACHE_INV(wlc->osh, (void*)((wlc->airiq->m2m_buffer)), datalen);

	buffer = wlc_airiq_msg_get_buffer(airiqh, datalen);
	if (! buffer) {
		WL_ERROR(("wl%d %s: buffer fail.\n", WLCWLUNIT(airiqh->wlc), __FUNCTION__));
		return;
	}
	/* Setup the data hdr */
	iqphy_hdr = (airiq_iqphydata_header_t *)buffer;
	iqphy_hdr->timestamp = timestamp;
	iqphy_hdr->seqno = seqno;
	iqphy_hdr->flags = 0;
	iqphy_hdr->message_type = MESSAGE_TYPE_IQCPX_PHYDSP;
	iqphy_hdr->corerev = wlc->pub->corerev;
	iqphy_hdr->unit = wlc->pub->unit;
	iqphy_hdr->size_bytes = datalen;
	iqphy_hdr->fc_mhz = (uint16)airiq_chanspec2fc(chanspec);
	iqphy_hdr->chanspec = chanspec;
	iqphy_hdr->gaincode = gain;
	iqphy_hdr->fc_3x3_mhz = (chanspec3x3 == 0) ? 0 : (uint16)airiq_chanspec2fc(chanspec3x3);
	iqphy_hdr->bins = hdr_bins;
	iqphy_hdr->data_bytes = hdr_data_bytes;
	iqphy_hdr->metadata[0] = *(uint32 *)(iqbuf);
	iqphy_hdr->metadata[1] = *(uint32 *)(iqbuf + 1);
	iqphy_hdr->metadata[2] = *(uint32 *)(iqbuf + 2);
	iqphy_hdr->metadata[3] = *(uint32 *)(iqbuf + 3);
	/* parse meatdata and update counters */
	airiq_metadata = airiq_parse_metadata(iqphy_hdr);
	if (airiq_metadata.external_blanking) {
		airiqh->external_blanking_cnt++;
	}
	if (airiq_metadata.rssi_blanking_p1c) {
		airiqh->p1c_blanking_cnt++;
	}
	airiqh->total_capture_cnt++;
	/* copy the iqdata from DMA buffer */
	/* We are confident about the memcpy parameters, So we ignore the return value */
	(void)memcpy_s(buffer + sizeof(airiq_iqphydata_header_t),
			datalen - sizeof(airiq_iqphydata_header_t),
			(void *) (iqbuf + 4), datalen - sizeof(airiq_iqphydata_header_t));

	wlc_airiq_msg_sendup(airiqh, datalen, FALSE);
	if (airiqh->fft_count < airiqh->capture_limit)
	{
		AIRIQ_PHYDSP_WRITE(wlc->hw, airiq_capture_datasync , SYNC_SC_READY);
	} else {
		AIRIQ_PHYDSP_WRITE(wlc->hw, airiq_capture_enable , 0);
	}
}

#endif /* WLPHYDSP */

#ifdef VASIP_HW_SUPPORT

static INLINE int
__wlc_airiq_xfer_m2mcpy(wlc_info_t *wlc, void * dst_addr,
                         int dst_len, uint32 *svmp_addrp_u32, void *xfer_arg)
{
	m2m_dd_cpy_t cpy_key;
	dma64addr_t xfer_src, xfer_dst;
	uintptr xfer_dst_u64;

	if (m2m_dd_avail(wlc->osh, wlc->airiq->m2m_dd_airiq) < 1) {
		return BCME_NORESOURCE;
	}

	/* Determine the destination in local circular ring */
	xfer_src.hiaddr = 0U;
	xfer_src.loaddr = (uint32)((uintptr)svmp_addrp_u32);
#ifdef VIRT_TO_PHYS
	xfer_dst_u64 = (uintptr)VIRT_TO_PHYS(dst_addr);
#else
	xfer_dst_u64 = (uintptr)(dst_addr);
#endif
#if defined(__ARM_ARCH_7A__) || defined(__ARM_ARCH_8A__)
	xfer_dst.hiaddr = 0U;
#else
	xfer_dst.hiaddr = (uint32)(((uint64)xfer_dst_u64) >> 32);
#endif
	xfer_dst.loaddr = (uint32)(xfer_dst_u64);

	cpy_key	= m2m_dd_xfer(wlc->osh, wlc->airiq->m2m_dd_airiq, &xfer_src,
	                      &xfer_dst, dst_len ,
	                      xfer_arg,
	                      M2M_DD_XFER_COMMIT | M2M_DD_XFER_RESUME);
	if (cpy_key == M2M_INVALID) {
		WL_ERROR(("wl%d: %s: m2m_dd_xfer failure",
			WLCWLUNIT(wlc), __FUNCTION__));
		ASSERT(0);
	}
	return BCME_OK;
}

void // function callback at the completion of the DD-based M2M xfer
wlc_airiq_m2m_dd_done_cb(void *usr_cbdata,
    dma64addr_t *xfer_src, dma64addr_t *xfer_dst, int xfer_len, void *xfer_arg)
{
	airiq_info_t *airiqh = (airiq_info_t *)usr_cbdata;
	uint8 *m2m_buffer= xfer_arg, *fft_buffer;
	chanspec_t chanspec = 0, chanspec3x3 = 0;
	uint16 seqno = 0;
	uint32 timestamp, gain;
	airiq_fftdata_header_t *hdr;
	uint32 bw;
	int32 datalen;
	uint16 *header_ptr;
	uint16 hdr_bins, hdr_data_bytes;
	wlc_info_t * wlc;

	ASSERT(airiqh);
	ASSERT(m2m_buffer);
	wlc = airiqh->wlc;

	OSL_CACHE_INV(wlc->osh, (void*)(xfer_arg), xfer_len);

	header_ptr  = (uint16*)m2m_buffer;
	gain        = ltoh16(header_ptr[3]);
	timestamp   = ltoh32(*(uint32*)(header_ptr + 18));
	seqno       = ltoh16(header_ptr[20]);
	chanspec    = ltoh16(header_ptr[21]);
	chanspec3x3 = ltoh16(header_ptr[22]);
	bw = CHSPEC_BW(chanspec);
	switch (bw) {
	case WL_CHANSPEC_BW_20:
		datalen =  FFT_SZ(20) + sizeof(airiq_fftdata_header_t);
		hdr_bins = FFT_BINS_CNT(20);
		hdr_data_bytes = FFT_SZ(20);
		break;
	case WL_CHANSPEC_BW_40:
		datalen =  FFT_SZ(40) + sizeof(airiq_fftdata_header_t);
		hdr_bins = FFT_BINS_CNT(40);
		hdr_data_bytes = FFT_SZ(40);
		break;
	case WL_CHANSPEC_BW_80:
		datalen = FFT_SZ(80) + sizeof(airiq_fftdata_header_t);
		hdr_bins = FFT_BINS_CNT(80);
		hdr_data_bytes = FFT_SZ(80);
		break;
	default:
		WL_ERROR(("wl%d: %s: Unknown bandwidth: %d bw\n",
			WLCWLUNIT(wlc), __FUNCTION__, bw));
		prhex("FFT header:", (uchar*)header_ptr, VASIP_FFT_HEADER_SIZE);
		return;
	}

	fft_buffer = wlc_airiq_msg_get_buffer(airiqh, datalen);
	if(fft_buffer == NULL)
		return;
	//write the FFT header to fft_buffer
	hdr = (airiq_fftdata_header_t *)fft_buffer;
	/* Setup the data hdr */
	hdr->timestamp = timestamp;
	hdr->seqno = seqno;
	hdr->flags = 0;
	hdr->message_type = MESSAGE_TYPE_FFTCPX_VASIP;
	hdr->corerev = wlc->pub->corerev;
	hdr->unit = wlc->pub->unit;
	hdr->size_bytes = datalen;
	hdr->fc_mhz = (uint16)airiq_chanspec2fc(chanspec);
	hdr->chanspec = chanspec;
	hdr->gaincode = gain;
	hdr->fc_3x3_mhz = (chanspec3x3 == 0) ? 0 : (uint16)airiq_chanspec2fc(chanspec3x3);
	hdr->bins = hdr_bins;
	hdr->data_bytes = hdr_data_bytes;

	/* copy the FFT  data to fft_buffer */
	memcpy(fft_buffer+sizeof(airiq_fftdata_header_t), m2m_buffer + VASIP_FFT_HEADER_SIZE,
			hdr->data_bytes);
	wlc_airiq_msg_sendup(airiqh, datalen, FALSE);

	airiqh->m2m_dma_inprogress=FALSE;
	airiqh->fft_dma_count++;
	/* clean V2H_STATUS flag - Handshake to start next FFT capture  */
	wlc_airiq_phy_clear_svmp_status(airiqh);

	return;
}

#if !defined(DONGLEBUILD)

uint // M2M core bitmap in oobselouta30 reg
wlc_airiq_m2m_si_flag(wlc_info_t *wlc)
{
	return m2m_module_get_core_siflag(wlc->osh, M2MDMA_CORE_0);
}

#endif /* !DONGLEBUILD */

/**
 * Control AirIQ interrupts.
 *
 * @param wlc		Handle to wlc context.
 * @param enable	TRUE to enable interrupts.
 *
 * @note Assumes caller holds interrupt lock, see @ref int_lock().
 */

void
wlc_airiq_intr_control(wlc_info_t *wlc, bool enable)
{
	void *m2m_eng;

	ASSERT(wlc != NULL);
	ASSERT_LOCKED(int_is_locked(wlc->osh));

	/* Get the M2MDMA engine pointer */
	m2m_eng = m2m_dd_eng_get(wlc->osh, wlc->airiq->m2m_dd_airiq);
	if (m2m_eng != NULL) {
		/* Control channel-based M2M interrupts for AirIQ */
		m2m_channel_intr_control(wlc->osh, m2m_eng, enable);
	}
}

#endif /* VASIP_HW_SUPPORT */

#if defined(linux) && !defined(DONGLEBUILD)

/* Validation limits for AirIQ header-only processing */
#define WL_AIRIQ_MAX_FFT_COUNT    512u

/*
 * Process a header-only AirIQ event.
 * For each capture recorded in the header, reads IQ samples from airiqh->m2m_buffer,
 * allocates an expanded skb containing the full airiq_iqphydata_header_t + IQ data,
 * and delivers it up via netif_rx().
 */
static void
wl_process_airiq_header(airiq_info_t *airiqh, airiq_iqphy_header_t *hdr_only)
{
	wl_info_t *wl = airiqh->wlc->wl;
	bcm_event_t *out_msg;
	airiq_iqphydata_header_t *iqphy_hdr;
	uint16 cap_cnt, i;
	uint32 stride, iq_data_len, full_pkt_size, event_hdr_size, pkt_hdr_size;
	uint32 out_pkt_len, m2m_buf_size, dma_size;
	uint32 samp_size_bytes, num_samp_per_blk, blk_bytes, blk_stride, blk_num;
	uint8 *m2m_data_ptr, *iqbuf;
	struct sk_buff *out_skb;
	struct net_device *dev;
	airiq_event_t *out_airiq_event;
	uint8 *pkt_data;

	if (!airiqh || !airiqh->m2m_buffer) {
		WL_ERROR(("wl%d: %s: no m2m_buffer available\n",
			wl->pub->unit, __FUNCTION__));
		return;
	}

	cap_cnt      = hdr_only->count;
	stride       = hdr_only->stride;
	iq_data_len  = hdr_only->iq_data_len;

	/* Validate parameters before using them */
	if (cap_cnt == 0 || cap_cnt > WL_AIRIQ_MAX_FFT_COUNT) {
		WL_ERROR(("wl%d: %s: Invalid count=%u, rejecting\n",
			wl->pub->unit, __FUNCTION__, cap_cnt));
		return;
	}
	if (stride == 0) {
		WL_ERROR(("wl%d: %s: Invalid stride=%u, rejecting\n",
			wl->pub->unit, __FUNCTION__, stride));
		return;
	}
	if (iq_data_len == 0 || iq_data_len > stride) {
		WL_ERROR(("wl%d: %s: Invalid iq_data_len=%u, rejecting\n",
			wl->pub->unit, __FUNCTION__, iq_data_len));
		return;
	}

	/* Cross-validate: iq_data_len should match expected size based on bins */
	if (hdr_only->bins != 0) {
		uint32 expected_iq_len = (uint32)hdr_only->bins * 4;
		if (iq_data_len != expected_iq_len) {
			WL_ERROR(("wl%d: %s: iq_data_len mismatch: got %u, expected %u "
				"(bins=%u), rejecting\n", wl->pub->unit, __FUNCTION__, iq_data_len,
				expected_iq_len, hdr_only->bins));
			return;
		}
	}

	/* Validate against the actual size of the capture buffer */
	m2m_buf_size = airiqh->m2m_alloced;

	if (hdr_only->iq_data_offset >= m2m_buf_size ||
	    (uint64)cap_cnt * stride > m2m_buf_size - hdr_only->iq_data_offset) {
		WL_ERROR(("wl%d: %s: m2m buffer overflow: offset=%u cap_cnt=%u stride=%u buf_size=%u\n",
			wl->pub->unit, __FUNCTION__, hdr_only->iq_data_offset,
			cap_cnt, stride, m2m_buf_size));
		return;
	}

	/* Block geometry: each blkSize-sample sub-block is preceded by its own
	 * AIRIQ_METADATA_SIZE-byte metadata header. Make sure the blocks implied by
	 * iq_data_len (header-supplied) all lie within one capture's stride, so the
	 * per-block copies below cannot read past the capture - or the m2m buffer.
	 */
	samp_size_bytes = (hdr_only->airiq_sampSize == AIRIQ_SAMPSIZE_8BIT) ? 1 : 2;
	switch (hdr_only->airiq_blkSize) {
	case AIRIQ_SAMPS_PER_BLK_128:
		num_samp_per_blk = 128;
		break;
	case AIRIQ_SAMPS_PER_BLK_256:
		num_samp_per_blk = 256;
		break;
	case AIRIQ_SAMPS_PER_BLK_1024:
		num_samp_per_blk = 1024;
		break;
	case AIRIQ_SAMPS_PER_BLK_512:
		num_samp_per_blk = 512;
		break;
	default:
		WL_ERROR(("wl%d: %s: Invalid airiq_blkSize %u, rejecting\n",
			wl->pub->unit, __FUNCTION__, hdr_only->airiq_blkSize));
		return;
	}
	blk_bytes = num_samp_per_blk * samp_size_bytes * 2;
	blk_stride = blk_bytes + AIRIQ_METADATA_SIZE;
	blk_num = (iq_data_len + blk_bytes - 1) / blk_bytes;
	if ((uint64)blk_num * blk_stride > stride) {
		WL_ERROR(("wl%d: %s: Invalid capture geometry: %u blocks of %u bytes + metadata"
			" > stride %u, rejecting\n", wl->pub->unit, __FUNCTION__, blk_num,
			blk_bytes, stride));
		return;
	}

	/* Invalidate CPU cache for DMA buffer before reading IQ data.
	 * The PHY DMA has written data to this buffer and we need to ensure
	 * the CPU sees the updated values, not stale cached data.
	 */
	/* 64-bit math: cannot wrap; also bounded by the overflow check above */
	dma_size = (uint32)MIN((uint64)cap_cnt * stride + hdr_only->iq_data_offset,
		(uint64)m2m_buf_size);
	OSL_CACHE_INV(airiqh->wlc->osh, (void*)airiqh->m2m_buffer, dma_size);

	m2m_data_ptr = airiqh->m2m_buffer + hdr_only->iq_data_offset;

	event_hdr_size = sizeof(airiq_event_t);
	full_pkt_size  = sizeof(airiq_iqphydata_header_t) + iq_data_len;
	/* bytes before airiq_event in the packet */
	pkt_hdr_size   = sizeof(bcm_event_t);
	out_pkt_len    = pkt_hdr_size + event_hdr_size + full_pkt_size;

	dev = wl->dev;

	for (i = 0; i < cap_cnt; i++) {
		iqbuf = m2m_data_ptr + (uint32)i * stride;

		/* Allocate a fresh skb for each capture.
		 * We use dev_alloc_skb instead of skb_copy_expand to avoid
		 * any issues with the original skb structure.
		 */
		out_skb = dev_alloc_skb(out_pkt_len + 64);
		if (!out_skb) {
			WL_ERROR(("wl%d: %s: dev_alloc_skb failed for capture %d\n",
				wl->pub->unit, __FUNCTION__, i));
			continue;
		}

		/* Reserve some headroom */
		skb_reserve(out_skb, 32);

		/* Initialize the pre-event headers (ethernet + bcm_event) */
		pkt_data = skb_put(out_skb, pkt_hdr_size);
		bzero(pkt_data, pkt_hdr_size);

		/* Patch ether_type and bcm_event fields in the header */
		out_msg = (bcm_event_t *)out_skb->data;
		eacopy(dev->dev_addr, out_msg->eth.ether_dhost);
		eacopy(dev->dev_addr, out_msg->eth.ether_shost);
		ETHER_TOGGLE_LOCALADDR(&out_msg->eth.ether_shost);
		out_msg->eth.ether_type = hton16(ETHER_TYPE_BRCM_AIRIQ);
		out_msg->event.version = hton16(BCM_EVENT_MSG_VERSION);
		out_msg->event.event_type = hton32(WLC_E_AIRIQ_EVENT);
		out_msg->event.status = hton32(WLC_E_STATUS_SUCCESS);
		out_msg->event.datalen = hton32(event_hdr_size + full_pkt_size);
		strlcpy(out_msg->event.ifname, dev->name, IFNAMSIZ);

		/* Build the expanded airiq_event in the new skb */
		pkt_data = skb_put(out_skb, event_hdr_size + full_pkt_size);
		out_airiq_event = (airiq_event_t *)pkt_data;
		bzero(out_airiq_event, event_hdr_size);
		out_airiq_event->airiq_event_type = AIRIQ_EVENT_DATA;
		out_airiq_event->data_len         = full_pkt_size;
		out_airiq_event->pkt_counter      = hdr_only->seqno + i;

		/* Expand the iqphydata header from the compact header-only fields */
		iqphy_hdr = (airiq_iqphydata_header_t *)out_airiq_event->data;
		iqphy_hdr->message_type = hdr_only->message_type;
		iqphy_hdr->size_bytes   = full_pkt_size;
		iqphy_hdr->corerev      = hdr_only->corerev;
		iqphy_hdr->unit         = hdr_only->unit;
		iqphy_hdr->gaincode     = hdr_only->gaincode;
		iqphy_hdr->fc_mhz       = hdr_only->fc_mhz;
		iqphy_hdr->chanspec     = hdr_only->chanspec;
		iqphy_hdr->bins         = hdr_only->bins;
		iqphy_hdr->seqno        = hdr_only->seqno + i;
		iqphy_hdr->flags        = hdr_only->flags;
		iqphy_hdr->data_bytes   = hdr_only->data_bytes;
		iqphy_hdr->fc_3x3_mhz   = hdr_only->fc_3x3_mhz;
		iqphy_hdr->airiq_sampSize = hdr_only->airiq_sampSize;
		iqphy_hdr->airiq_blkSize = hdr_only->airiq_blkSize;

		/* Read per-capture metadata from m2m_buffer (first AIRIQ_METADATA_SIZE bytes) */
		iqphy_hdr->timestamp   = *(uint32 *)(iqbuf);
		iqphy_hdr->metadata[0] = *(uint32 *)(iqbuf);
		iqphy_hdr->metadata[1] = *(uint32 *)(iqbuf + 4);
		iqphy_hdr->metadata[2] = *(uint32 *)(iqbuf + 8);
		iqphy_hdr->metadata[3] = *(uint32 *)(iqbuf + 12);

		/* Copy IQ samples that follow the metadata in the m2m buffer.
		 * Each sub-block of a multi-block capture has its own
		 * AIRIQ_METADATA_SIZE-byte metadata header, so strip one out before
		 * every airiq_blkSize-sample chunk rather than doing one contiguous copy.
		 */
		{
			uint32 copied = 0;
			uint32 j;

			for (j = 0; copied < iq_data_len; j++) {
				uint32 chunk = MIN(blk_bytes, iq_data_len - copied);
				(void)memcpy_s(iqphy_hdr->data + copied, iq_data_len - copied,
					iqbuf + j * blk_stride + AIRIQ_METADATA_SIZE, chunk);
				copied += chunk;
			}
		}

		out_skb->dev = dev;

		/* Set protocol using eth_type_trans which parses the ethernet header
		 * and sets skb->protocol based on ether_type (ETHER_TYPE_BRCM_AIRIQ).
		 * This is required for PF_PACKET raw sockets to receive the packet.
		 */
		out_skb->protocol = eth_type_trans(out_skb, dev);

		if (in_interrupt())
			netif_rx(out_skb);
		else
			netif_rx_ni(out_skb);
	}

	/* Signal that the host has finished copying the data */
	airiqh->iqdata_capture_state = AIRIQ_STATE_IQDATA_CAPTURE_IDLE;

	/* Unmap the DMA buffer now that we have copied the data out of it */
	/* DMA_UNMAP(wl->wlc->osh, wl->wlc->airiq->pa_orig,
		wl->wlc->airiq->airiq_dmabuf_size, DMA_RX, NULL, NULL); */
}
#endif /* defined(linux) && !defined(DONGLEBUILD) */
