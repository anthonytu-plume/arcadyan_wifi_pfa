/*
 * Common (OS-independent) portion of Broadcom 802.11 Networking Device Driver
 * Tx and PhyRx status transfer module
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
 * $Id: wlc_sts_xfer.h 874442 2026-06-17 07:00:23Z $
 */

#ifndef _WLC_STS_XFER_
#define _WLC_STS_XFER_

/* Tx and PhyRx Status Tranfer module */
struct wlc_sts_xfer_info {
	int	unit;		/* Radio unit */
};

/* STS_XFER module attach and detach handlers */
extern void	wlc_sts_xfer_pre_attach(wlc_hw_info_t *wlc_hw);
extern wlc_sts_xfer_info_t *wlc_sts_xfer_attach(wlc_info_t *wlc);
extern void	wlc_sts_xfer_detach(wlc_sts_xfer_info_t *wlc_sts_xfer_info);
extern int	wlc_sts_xfer_link_hme(wlc_info_t *wlc);

#if defined(STS_XFER_TXS)

/** STS_XFER Tx Status reclaim */
extern void	wlc_sts_xfer_txs_reclaim(wlc_info_t *wlc, bool reinit, bool consume_mlo);

/* STS_XFER Tx Status access handlers */
extern d11txsts_t * wlc_sts_xfer_txs_get_status(wlc_info_t *wlc, uint8 txs_type);
extern bool	wlc_sts_xfer_txs_bmac_txstatus_done(wlc_info_t *wlc, uint8 txs_type);
extern bool	wlc_sts_xfer_txs_ring_legacy_thr_check(wlc_info_t *wlc, uint8 txs_type);

#if defined(STS_XFER_TXS_MBX_PP)
/* STS_XFER Tx Status page-in response callback */
extern void	wlc_sts_xfer_txs_pagein_process(wlc_info_t *wlc, uint8 txs_type);
#endif /* STS_XFER_TXS_MBX_PP */
#if defined(WLSPP) && !defined(DONGLEBUILD)
extern uint16 wlc_sts_xfer_txs_spp_txp_cb(void* ctx, uint8 tid, uint16 fifo,
	uint16 req_cnt, uint32 sched_flags);
#endif /* WLSPP && !DONGLEBUILD */

#ifdef STS_XFER_MACINFOSTS
int wlc_sts_xfer_macinfosts_cons_process(wlc_info_t *wlc);
int wlc_sts_xfer_minfo_sts_complete_process(wlc_info_t *wlc);
void wlc_sts_xfer_minfo_sts_error_dump(wlc_info_t *wlc, bool reg_dump);
void wlc_sts_xfer_minfo_sts_reclaim(wlc_info_t *wlc, bool reinit);
#endif /* STS_XFER_MACINFOSTS */
/* STS_XFER dump Tx Status error logs */
extern void	wlc_sts_xfer_txs_error_dump(wlc_info_t *wlc, d11txsts_t *d11txsts,
	bool reg_dump, uint8 txs_type);

#if defined(WL_MLO)
extern bool	wlc_sts_xfer_txs_mn_reclaim(void * svc_cbdata, uint32 mlo_unit);
extern void	wlc_sts_xfer_txs_mn_reclaim_ex(wlc_info_t *wlc);
#endif /* WL_MLO */

#endif /* STS_XFER_TXS */

#if defined(STS_XFER_PHYRXS_PKT)
extern void wlc_sts_xfer_phyrxpkt_dma_flags_war(wlc_info_t *wlc, void *pkt, d11rxhdr_t *rxh);
extern bool wlc_sts_xfer_phyrxs_pkt_process(wlc_info_t *wlc, int bound);

/** STS_XFER PhyRx Status reclaim */
extern void wlc_sts_xfer_phyrxs_reclaim(wlc_info_t *wlc);

/** STS_XFER current PhyRx Status handlers */
extern void wlc_sts_xfer_phyrxs_set_cur_status(wlc_info_t *wlc, wlc_d11rxhdr_t *wrxh,
	d11rxhdr_t *rxh);
extern void wlc_sts_xfer_phyrxs_release_cur_status(wlc_info_t *wlc);

extern bool wlc_sts_xfer_phyrxs_received(wlc_info_t *wlc);
#endif /* STS_XFER_PHYRXS_PKT */

#if defined(STS_XFER_M2M_INTR)

#if !defined(DONGLEBUILD)
extern uint wlc_sts_xfer_m2m_si_flag(wlc_info_t *wlc);
#endif /* ! DONGLEBUILD */

extern void wlc_sts_xfer_intr_control(wlc_info_t *wlc, bool enable);

#endif /* STS_XFER_M2M_INTR */
extern void sts_xfer_m2m_macif_enable(wlc_info_t *wlc);
extern void sts_xfer_m2m_status_polling(wlc_info_t *wlc);

#if defined(WL_MLO)
extern void wlc_sts_xfer_mlc_h2s_cons_reconfig(wlc_info_t *wlc, uint8 new_mlo_unit);
#endif /* WL_MLO */
#if defined(BCMDBG) || defined(WL_DP_DBG)
int wlc_sts_xfer_dump(void *ctx, struct bcmstrbuf *b);
#endif
#endif /* _WLC_STS_XFER_ */
