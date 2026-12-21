/*
 * WiFi Blanking definitions for
 * Broadcom 802.11a/b/g/n/ac/ax/be Networking Device Driver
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
 * $Id: wlc_blanking.h 864213 2025-11-17 18:48:08Z $
 */

#ifndef _wlc_blanking_h_
#define _wlc_blanking_h_

#include <wlc.h>

/* Bit map for "wl wifiblank <bitmap>" command */
enum wlc_blanking_iov_params {
	WLC_TXBLANK_RESET		= 0x0000ul,
	WLC_TXBLANK_TXACTIVE_EXT	= 0x0001ul,
	WLC_TXBLANK_TXACTIVE_INT	= 0x0002ul,
	WLC_TXBLANK_EXTBLANKIN_2G	= 0x0010ul,
	WLC_TXBLANK_EXTBLANKIN_5G	= 0x0020ul,
	WLC_TXBLANK_EXTBLANKIN_6G	= 0x0040ul,
	WLC_TXBLANK_INTBLANKIN		= 0x0080ul,
	WLC_TXBLANK_RADAR		= 0x0100ul,
	WLC_TXBLANK_SPECTRUM		= 0x0200ul,
	WLC_TXBLANK_NOISE		= 0x0400ul,
	WLC_TXBLANK_SCAN		= 0x0800ul,
	WLC_RXBLANK_FCS			= 0x1000ul,
	WLC_RXBLANK_CCA			= 0x2000ul,
	WLC_BLANK_IOV_LAST		= WLC_RXBLANK_CCA
};

extern wlc_blanking_info_t *wlc_blanking_attach(wlc_info_t *wlc);
extern void wlc_blanking_detach(wlc_blanking_info_t *blanking_info);
extern bool wlc_blanking_is_cca_blanked(wlc_info_t *wlc, cca_ucode_counts_t *cca_counts);
extern int wlc_blanking_up(wlc_info_t *wlc);

#endif	/* _wlc_blanking_h_ */
