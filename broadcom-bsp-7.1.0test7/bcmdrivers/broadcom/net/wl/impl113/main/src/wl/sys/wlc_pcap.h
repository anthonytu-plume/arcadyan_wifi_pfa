/*
 * Packet Capture Module interface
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
 * <<Broadcom-WL-IPTag/Proprietary>>
 *
 * $Id: wlc_pcap.h 880313 2026-10-09 10:28:24Z $
 */

#ifndef _WLC_PCAP_H_
#define _WLC_PCAP_H_
#include <wlc_types.h>
#include <bcm_pcap.h>
#include <bcmwifi_rspec.h>

#define PCAP_RXCPY(_wlc)	pcap_rx_cpy_en(_wlc)

void wlc_pcap_noise_cb(wlc_info_t *wlc, int8 noise_dbm);
void wlc_pcap_get_scan_noise(wlc_info_t *wlc, int8 scan_noise);

/* pcap_txs_ctx_t is used for passing tx status context information to the pcap
 * code for the TX Copy function. Needed TX Status info is stored in a single struct.
 */
typedef struct pcap_txs_ctx {
	void *pkt;			/* packet pointer */
	wlc_txs_t *txs;			/* tx status info */
	wlc_txs_rtc_t *rtc;		/* Run context of TxStatus in process */
	ratespec_t rspec;		/* phy bw/mcs/nss used */
	uint32 tx_rate_500kbps;		/* data rate used */
	struct scb *scb;		/* scb info */
	bool is_local;			/* is the captured pkt locally generated on the dongle */
} pcap_txs_ctx_t;

#define PCAP_FRAGMENTED_PKTID 0xdeadbeef

bool pcap_rx_cpy_en(wlc_info_t *wlc);
bool pcap_tx_cpy_en(wlc_info_t *wlc);
bool pcap_promisc_en(wlc_info_t *wlc);
uint64 wlc_get_pcap_filter(wlc_pcap_info_t *ctxt);
#ifdef BCM_PCAP
uint32 wlc_get_pcap_config(wlc_pcap_info_t *ctxt);
wlc_pcap_info_t *wlc_pcap_attach(wlc_info_t *wlc);
void wlc_pcap_detach(wlc_pcap_info_t *ctxt);
#endif /* BCM_PCAP */

#ifdef DONGLEBUILD
void wlc_pcap_rxcopy_hdr_add(wlc_info_t *wlc, uint32 pkt_id, uint8 *rxhdr, uint8 *uc_rxhdr,
	uint8 *mac_hdr, uint32 flags, uint16 d11hdr_len, void *pkt);
int wlc_pcap_bufpost(void *wlc_hdl, haddr64_t *haddr, uint32 host_pktid);
uint32 wlc_pcap_log_clr_pktid(void *wlc_hdl, uint32 pkt_hdl);
int wlc_pcap_txrxfill(void *pcap_hdl, dma64addr_t *haddr, uint32 *host_pktid);
void wlc_pcap_pciedev_register(void* ctx, void* arg);
int wlc_pcap_rx(void *pcap_hdl, uint32 host_pktid, bool final);
int wlc_pcap_tx(void *pcap_hdl, uint32 host_pktid, bool ctlmgmt);
int wlc_pcap_reclaim_pkt(void *pcap_hdl, uint32 host_pktid);
int wlc_pcap_reclaim_pkts_done(void *pcap_hdl);
void wlc_pcap_dma_params(wlc_info_t *wlc, uint16 *nrxpost);
int wlc_pcap_pool_avail(void *wlc_hdl);

/* TX Copy */
void BCMFASTPATH wlc_pcap_txstatus_mpdu(wlc_info_t *wlc, pcap_txs_ctx_t *ctx, wlc_bsscfg_t *bsscfg);
int wlc_pcap_txlocal_pkt_copy(wlc_info_t *wlc, void *p);
int wlc_pcap_rxmgmt_pkt_copy(wlc_info_t *wlc, void *src, int len);
int wlc_pcap_bcn_pkt_copy(wlc_info_t *wlc, wlc_bsscfg_t *cfg);
void wlc_pcap_pktfetch_copy(wlc_info_t *wlc, uint8 *rxh, uint8 *plcp, void *p, uint16 len);
bool wlc_pcap_rx_filter(wlc_info_t *wlc, void *p, uint32 fmap, uint16 pad, uint8 fifo, uint16 dec);
bool wlc_pcap_tx_filter(wlc_info_t *wlc, void *p);
bool wlc_pcap_filter(wlc_info_t *wlc, uint16 type, uint16 subtype);
void wlc_pcap_rx_upd(wlc_info_t *wlc, uint8 *rxhdr, uint8 *uc_rxhdr, uint8 *plcp, uint32 flags,
	uint16 d11hdr_plcp_len, void *pkt, bool amsdu);

#ifdef BCM_PCAP
int wlc_pcap_init(wlc_pcap_info_t *pcap);
int wlc_pcap_deinit(wlc_pcap_info_t *pcap);
#endif /* BCM_PCAP */
#endif /* DONGLEBUILD */

#endif /* _WLC_PCAP_H_ */
