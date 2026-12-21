/*
 * Required functions exported by the wlc_ftm_svc.c
 * to common driver code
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
 * $Id: wlc_ftm_svc.h 879448 2026-09-23 09:42:02Z $
 */

/**
 * @file
 * @brief FTM frond end interface to wlc layer
 */

#ifndef _WLC_FTM_SVC_H_
#define _WLC_FTM_SVC_H_

#include <typedefs.h>
#include <wlc_types.h>

/** @brief structure to offload results */
struct pdsvc_offload_results {
	uint64		rx,tx;		/**< receive/transmit timestamps */
	int32		gd;		/**< from tof_rtd_adj_params */
	int32		adj;		/**< RX time adjustment */
	int8		rssip;		/**< frame rssi */
	bool		discard;	/**< TRUE if measurement discarded */
	uint8		padding[2];	/**< padding */
};

/* Attache the FTM service module to wlc. */
wlc_pdsvc_info_t *wlc_proxd_attach(wlc_info_t *wlc);

/* Detach the FTM service module from wlc. */
int wlc_proxd_detach(wlc_pdsvc_info_t *pdsvc);

/* wlc call to process the action frame from the network */
int wlc_ftm_recv_action_frames(wlc_info_t *wlc,
	wlc_bsscfg_t *bsscfg, struct dot11_management_header *hdr,
	uint8 *body, uint body_len, wlc_d11rxhdr_t *wrxh, ratespec_t rspec);

#ifdef FTM_11AZ
/* wlc call to handle Ranging NDPA frames */
void wlc_ftm_recv_ndpa(wlc_info_t *wlc, scb_t *scb,
	wlc_d11rxhdr_t *wrxh, ratespec_t rspec,
	const dot11_ctl_header_t *hdr, uint8 *body, uint body_len);

/* wlc call to handle Ranging trigger frame */
void wlc_ftm_recv_trigger(wlc_info_t *wlc, scb_t *scb,
	const wlc_d11rxhdr_t *wrxh, ratespec_t rspec,
	const dot11_ctl_header_t *hdr, uint8 *body, uint body_len);
#endif /* FTM_11AZ */

/* Configure mac control / phy control  used for ftm pkts */
void wlc_ftm_tx_conf(wlc_info_t *wlc, uint16 *phyctl, uint16 *mch, wlc_pkttag_t *pkttag);

/* Determine if it is an TOF/FTM frame */
bool wlc_ftm_frame(wlc_info_t *wlc, wlc_pkttag_t *pkttag);

/* Determine it is TOF/FTM request frame */
bool wlc_ftm_req_frame(wlc_info_t *wlc, wlc_pkttag_t *pkttag);

/* Determine if it is TOF/FTM measurement frame */
bool wlc_ftm_meas_frame(wlc_info_t *wlc, wlc_pkttag_t *pkttag);

/* TX sequence number space 8 for Protected Fine Timing and Public action LMR frames */
bool wlc_ftm_use_d11seq_sns8(wlc_info_t *wlc, wlc_pkttag_t *pkttag);
uint16 wlc_ftm_get_d11seq_sns8(wlc_info_t *wlc, wlc_pkttag_t *pkttag);

/* RX sequence control cache 13 for Protected Fine Timing and Public action LMR frames */
bool wlc_ftm_rx_actfrm_rc13(uint16 fc, const uint8* body, uint body_len);
bool wlc_ftm_rx_actfrm_rc13_dup(wlc_info_t *wlc, const struct dot11_management_header *hdr,
		struct scb **passed_in_scb, wlc_bsscfg_t *bsscfg, int rx_bandunit);

/* Min length of FTM VS action frame */
#define FTM_VS_AF_MIN_LEN	20u /* min len of ftm vs action frame */
#define PROXD_AF_FIXED_LEN	FTM_VS_AF_MIN_LEN /* to be obsoleted after updating wlc_rx.c */

/* TODO : document based on ftm_mc_burst.c */
void wlc_ftm_process_tx_rx_status(wlc_info_t *wlc, wlc_txs_t *txs,
	wlc_txs_rtc_t *rtc, d11rxhdr_t *rxh, struct ether_addr *peer);

/* Check if the frame is an FTM action frame */
bool wlc_ftm_is_ftm_act_frame(wlc_info_t * wlc, wlc_bsscfg_t *bsscfg,
	struct dot11_management_header *hdr, const uint8 * body, uint body_len);
/* Check if ftm is active and retrieve current chanspec */
bool wlc_ftm_is_active(wlc_info_t *wlc, wlc_bsscfg_t *cfg, chanspec_t *chanspec);

/* Set the chanspec and if specfied, activate ftm */
void wlc_ftm_set_active(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	chanspec_t chanspec, bool active);

/* configures TXH of 11az NDPA control frame from wl TX path */
void wlc_ftm_ndpa_tx_conf(wlc_info_t *wlc, uint16* plcp, uint16 *phyctl,
	uint16 *mch, uint16 *mcl, wlc_pkttag_t *pkttag);

#ifdef FTM_TEST_MODE
/* Check if the special mode to not check IV is enabled */
bool wl_ftm_test_mode_nopftivchk(wlc_info_t *wlc);
#else
#define wl_ftm_test_mode_nopftivchk(...)	FALSE
#endif /* FTM_TEST_MODE */

void wlc_ftm_reclaim_done(wlc_info_t *wlc);
uint16 wlc_ftm_get_tx_subband(wlc_info_t *wlc, chanspec_t chanspec);
uint16 wlc_ftm_core_get(wlc_info_t *wlc);
int wlc_ftm_read_bm(wlc_info_t *wlc, uint32 offset, uint8 *writeptr, uint32 len);
uint16 wlc_ftm_phyts_ftm_sep(wlc_info_t *wlc, bool is_bme, chanspec_t cspec, ratespec_t rspec);
void * wlc_ftm_hal_csi_buf_get(wlc_pdsvc_info_t *pdsvc_info);

#endif /* _WLC_FTM_SVC_H_ */
