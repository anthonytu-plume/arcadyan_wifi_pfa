/*
 * Header for the common Pktfetch use cases in WLC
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
 * $Id: wlc_pktfetch.h 874654 2026-06-19 16:55:26Z $
 */

#ifndef _wlc_pktfetch_h_
#define _wlc_pktfetch_h_

#if defined(BCMSPLITRX) && defined(DONGLEBUILD)
#include <wlc_types.h>
#include <wlc_frmutil.h>
#include <bcmendian.h>
#include <wl_export.h>

/* this bit shifting is as per RcvHdrConvCtrlSts register */
#define ETHER_HDR_CONV_TYPE     (1<<9)

#define LLC_SNAP_HEADER_CHECK(lsh) \
			(lsh->dsap == 0xaa && \
			lsh->ssap == 0xaa && \
			lsh->ctl == 0x03 && \
			lsh->oui[0] == 0 && \
			lsh->oui[1] == 0 && \
			lsh->oui[2] == 0)

#define EAPOL_PKTFETCH_REQUIRED(ether_type)  (ether_type == ETHER_TYPE_802_1X)

extern bool wlc_pktfetch_required(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, struct wlc_frminfo *f,
	wlc_key_info_t *key_info, bool skip_iv);
bool wlc_rx_eapol(wlc_info_t *wlc, uint32 fmap);
bool wlc_rx_pktfetch(wlc_info_t *wlc, uint32 fmap, bool htc);
#endif /* BCMSPLITRX && DONGLEBUILD */

#if defined(BCMPCIEDEV)
extern bool wlc_tx_pktfetch_required(wlc_info_t *wlc, wlc_if_t *wlcif, wlc_bsscfg_t *bsscfg,
	struct lbuf *lb);
#endif /* BCMPCIEDEV */

#if defined(BME_PKTFETCH)

/*
 * ------------------------------------------------------------------------------------------------
 *  BME_PKTFETCH - Synchronous PktFetch
 * ------------------------------------------------------------------------------------------------
 */

/** Initialize PktFetch using BME service */
extern int wlc_bme_pktfetch_init(wlc_info_t *wlc);

#if defined(BCMSPLITRX)
/**  Fetch the hostdata and recreate frameinfo for a receive packet */
extern  int wlc_bme_pktfetch_recvdata(wlc_info_t *wlc, wlc_frminfo_t *f, bool amsdu_msdus);
#if defined(PKTC) || defined(PKTC_DONGLE)
/**  Fetch the hostdata for a chained receive packet */
extern int wlc_bme_pktfetch_sendup(wlc_info_t *wlc, void **pkt_p);
#endif /* PKTC || PKTC_DONGLE */
#endif /* BCMSPLITRX */

#if defined(BCMPCIEDEV)
/** Fetch the hostdata for a transmit packet */
extern int wlc_bme_pktfetch_tx(wlc_info_t *wlc, void *pkt);
#endif /* BCMPCIEDEV */

#endif /* BME_PKTFETCH */

#endif	/* _wlc_pktfetch_h_ */
