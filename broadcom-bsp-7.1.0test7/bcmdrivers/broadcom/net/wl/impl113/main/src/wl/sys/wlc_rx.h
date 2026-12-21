/*
 * wlc_rx.h
 *
 * Common headers for receive datapath components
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
 * $Id: wlc_rx.h 876582 2026-07-27 18:52:43Z $
 *
 */
#ifndef _wlc_rx_h_
#define _wlc_rx_h_

#include <typedefs.h>
#include <osl.h>
#include <d11_cfg.h>
#include <wlc_cfg.h>

#define RXHDR_PAD_LEN	2

#define IS_D11RXHDRSHORT(rxh)	((D11RXHDR_ACCESS_VAL(rxh, dma_flags) & RXS_SHORT_MASK) != 0)

#define RXHDR_GET_PAD_LEN(rxh) \
	(((D11RXHDR_ACCESS_VAL(rxh, mrxs) & RXSS_PBPRES) != 0) ? HDRCONV_PAD : 0)

#define RXHDR_GET_AMSDU(rxh) ((D11RXHDR_ACCESS_VAL(rxh, mrxs) & RXSS_AMSDU_MASK) != 0)

#define RXHDR_GET_CONV_TYPE(rxh) \
	((D11RXHDR_ACCESS_VAL(rxh, HdrConvSt) & HDRCONV_ETH_FRAME) != 0)

#define RXHDR_GET_AGG_TYPE(rxh) \
	((D11RXHDR_ACCESS_VAL(rxh, mrxs) & RXSS_AGGTYPE_MASK) >> RXSS_AGGTYPE_SHIFT)

#if defined(BCMDBG) || defined(BCMDBG_AMSDU) || defined(WLSCB_HISTO)
#define RXHDR_GET_MSDU_COUNT(rxh) \
	((D11RXHDR_ACCESS_VAL(rxh, mrxs) & RXSS_MSDU_CNT_MASK) >> RXSS_MSDU_CNT_SHIFT)
#endif /* BCMDBG | BCMDBG_AMSDU | WLSCB_HISTO */

#define FC_TYPE_MAX		FC_TYPE_DATA
#define FC_SUBTYPE_MNG_MAX	FC_SUBTYPE_ACTION_NOACK
#define FC_SUBTYPE_CTL_MAX	FC_SUBTYPE_CF_END_ACK
#define FC_SUBTYPE_DATA_MAX	FC_SUBTYPE_QOS_CF_ACK_POLL

void BCMFASTPATH
wlc_recv(wlc_info_t *wlc, void *p);

void BCMFASTPATH
wlc_recvdata(wlc_info_t *wlc, osl_t *osh, wlc_d11rxhdr_t *wrxh, void *p);

void BCMFASTPATH
wlc_recvdata_ordered(wlc_info_t *wlc, struct scb *scb, struct wlc_frminfo *f);

void BCMFASTPATH
wlc_recvdata_sendup_msdus(wlc_info_t *wlc, struct scb *scb, struct wlc_frminfo *f);

void BCMFASTPATH
wlc_sendup_msdus(wlc_info_t *wlc, wlc_bsscfg_t *cfg, struct scb *scb, void *pkt);

void wlc_sendup_event(wlc_info_t *wlc, wlc_bsscfg_t *cfg, struct scb *scb, void *pkt);

extern int BCMFASTPATH wlc_recvdata_sendpkt(wlc_info_t *wlc, void *p, wlc_if_t *wlcif);

#if defined(STA) && defined(WL_MLO)
extern void
wlc_bcmc_dup_det_healthcheck(void *dup);
#endif /* defined(STA) && defined(WL_MLO) */

extern uint32 wlc_he_sig_a1_from_plcp(uint8 *plcp);
extern uint32 wlc_he_sig_a2_from_plcp(uint8 *plcp);
extern void wlc_tsf_adopt_bcn(wlc_bsscfg_t *cfg, wlc_d11rxhdr_t *wrxh, uint8 *plcp,
	struct dot11_bcn_prb *bcn);

extern void
wlc_bcn_ts_tsf_calc(wlc_info_t *wlc, wlc_d11rxhdr_t *wrxh,
	void *plcp, uint32 *tsf_h, uint32 *tsf_l);

extern void wlc_bcn_tsf_diff(wlc_bsscfg_t *cfg, wlc_d11rxhdr_t *wrxh, void *plcp,
	struct dot11_bcn_prb *bcn, int32 *diff_h, int32 *diff_l);
extern int wlc_bcn_tsf_later(wlc_bsscfg_t *cfg, wlc_d11rxhdr_t *wrxh, void *plcp,
	struct dot11_bcn_prb *bcn);
int wlc_arq_pre_parse_frame(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint16 ft,
	uint8 *ies, uint ies_len, wlc_pre_parse_frame_t *ppf);
int wlc_scan_pre_parse_frame(wlc_info_t *wlc, wlc_bsscfg_t *cfg, uint16 ft,
	uint8 *ies, uint ies_len, wlc_pre_parse_frame_t *ppf);

#if defined(PKTC) || defined(PKTC_DONGLE) || defined(PKTC_TX_DONGLE)
extern bool wlc_rxframe_chainable(wlc_info_t *wlc, void **pp, uint16 index);
extern void wlc_sendup_chain(wlc_info_t *wlc, void *p);
#endif /* PKTC || PKTC_DONGLE */

chanspec_t wlc_recv_mgmt_rx_chspec_get(wlc_info_t *wlc, wlc_d11rxhdr_t *wrxh);
extern int wlc_process_eapol_frame(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
		struct scb *scb, struct wlc_frminfo *f, void *pkt);

extern void wlc_stamon_monitor(wlc_info_t *wlc, wlc_d11rxhdr_t *wrxh,
	struct dot11_header * h, struct wlc_if *wlcif);

void
wlc_rxhdr_set_pad_present(d11rxhdr_t *rxh, wlc_info_t *wlc);

#define PKTC_MIN_FRMLEN(wlc) (D11_PHY_RXPLCP_LEN(wlc->pub->corerev) + DOT11_A3_HDR_LEN + \
				DOT11_QOS_LEN + DOT11_FCS_LEN)

#if defined(WL_EAP_FFT_SAMPLE)
#define FFT_HEADER_MAGIC_NUM_L 0xfcde
#define FFT_HEADER_MAGIC_NUM_H 0xfedc
#endif /* WL_EAP_FFT_SAMPLE  */

#if (defined(BCM_AWL) || defined(BCM_WLAN_RXMC_RNR_OFFLOAD)) && \
	defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING)
/* indication to BSP support of this change */
#define PKT_INTRABSS_FWD 1
#endif

#ifdef BCMSPLITRX
#define DOT3HDR_OFFSET		16	/* PAD(2) + DA(6) + SA(6) + Type(2) */
#define LLC_HDR_LEN             8
#define ETHER_TYPE_2_OFFSET	14	/* PAD(2) + DA(6) + SA(6) */
#define ETHER_TYPE_1_OFFSET	22	/* PAD(2) + DA(6) + SA(6) + LEN(2) + 6(aa aa 03 00 00 00) */
#define LLC_START_OFFSET_LEN	(DOT11_LLC_SNAP_HDR_LEN - ETHER_TYPE_LEN)

#if defined(BCM_WKB)
extern bool wlc_splitrx_fixup_required(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg,
	struct wlc_frminfo *f,	wlc_key_info_t *key_info, bool skip_iv);
extern int wlc_splitrx_fixup_recvdata(wlc_info_t *wlc, wlc_frminfo_t *f, bool amsdu_msdus);
#define wlc_pktfetch_required	wlc_splitrx_fixup_required
#define wlc_pktfetch_recvdata	wlc_splitrx_fixup_recvdata
#elif defined(BME_PKTFETCH)
#define wlc_pktfetch_recvdata	wlc_bme_pktfetch_recvdata
#endif /* BME_PKTFETCH */
#endif /* BCMSPLITRX */

#endif /* _wlc_rx_h */
