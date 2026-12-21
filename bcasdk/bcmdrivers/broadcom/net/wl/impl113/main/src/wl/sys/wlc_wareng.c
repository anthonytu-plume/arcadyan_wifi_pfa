/*
 * WAR-engine related declarations
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_wareng.c 879061 2026-09-15 20:44:09Z $
 */

#include <wlc_cfg.h>

#if defined(WLWARENG)
#include <typedefs.h>
#include <wlc.h>
#include <wlc_hw_priv.h>
#include <d11wareng_code.h>
#include <wlc_wareng.h>
#include <phy_wareng_api.h>

/* Download wareng code and bring it up to run */
void
BCMINITFN(wlc_wareng_download)(wlc_hw_info_t *wlc_hw)
{
	wlc_info_t *wlc;
	wlc = wlc_hw->wlc;

	if (D11REV_LE(wlc_hw->corerev, 152) || (D11REV_IS(wlc_hw->corerev, 155)) ||
            (D11REV_IS(wlc_hw->corerev, 156))) {
		// 6719C0 5G
		WL_TRACE(("wl%d: %s\n", wlc_hw->unit, __FUNCTION__));

		// phy cpu reset core
		if (D11REV_GE(wlc_hw->corerev, 141)) {
			si_core_cflags(wlc->pub->sih, 1 << 20, 0 << 20);
		} else {
			si_wrapperreg(wlc->pub->sih, AI_IOCTRL, 1 << 20, 0 << 20);
		}

		OSL_DELAY(10);

		// Release phy cpu reset top
		if (D11REV_GE(wlc_hw->corerev, 141)) {
			si_core_cflags(wlc->pub->sih, 1 << 21, 1 << 21);
		} else {
			si_wrapperreg(wlc->pub->sih, AI_IOCTRL, 1 << 21, 1 << 21);
		}

		if (wlc_hw->wareng_loaded == FALSE) {
			if (D11REV_IS(wlc_hw->corerev, 134)) {
				// 6726B0
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv3d1sz, d11wareng_v3d1);
			} else if (D11REV_IS(wlc_hw->corerev, 135)) {
				// 6765A0/A1
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv4d1sz, d11wareng_v4d1);
			} else if (D11REV_IS(wlc_hw->corerev, 136)) {
				// 6766A0
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv5d1sz, d11wareng_v5d1);
			} else if (D11REV_IS(wlc_hw->corerev, 137)) {
				// 6766A0 2x2
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv7d1sz, d11wareng_v7d1);
			} else if (D11REV_IS(wlc_hw->corerev, 138)) {
				// 6711A0
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv6d1sz, d11wareng_v6d1);
			} else if ((D11REV_IS(wlc_hw->corerev, 139)) ||
				(D11REV_IS(wlc_hw->corerev, 140))) {
				// 6764A0
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv7d1sz, d11wareng_v7d1);
			} else if (D11REV_IS(wlc_hw->corerev, 141)) {
				// 6718A0
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv8d1sz, d11wareng_v8d1);
			} else if (D11REV_IS(wlc_hw->corerev, 150)) {
				// 6718B0
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv8d2sz, d11wareng_v8d2);
#if defined(BCMQT_PHYLESS)
			} else if (D11REV_IS(wlc_hw->corerev, 143) ||
				D11REV_IS(wlc_hw->corerev, 152)) {
				// 6719A0 5G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv9d1sz, d11wareng_v9d1);
			} else if (D11REV_IS(wlc_hw->corerev, 142) ||
				D11REV_IS(wlc_hw->corerev, 151)) {
				// 6719A0 2G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv10d1sz, d11wareng_v10d1);
#else /* !BCMQT_PHYLESS */
			} else if ((D11REV_IS(wlc_hw->corerev, 143) ||
				D11REV_IS(wlc_hw->corerev, 147)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 140))) {
				// 6719A0 5G, 6776A0 5G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv9d1sz, d11wareng_v9d1);
			} else if ((D11REV_IS(wlc_hw->corerev, 143)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 142))) {
				// 6719B0 5G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv9d2sz, d11wareng_v9d2);
			} else if ((D11REV_IS(wlc_hw->corerev, 152)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 142))) {
				// 6719C0 5G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv9d3sz, d11wareng_v9d3);
			} else if ((D11REV_IS(wlc_hw->corerev, 142)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 141))) {
				// 6719A0 2G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv10d1sz, d11wareng_v10d1);
			} else if ((D11REV_IS(wlc_hw->corerev, 142)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 143))) {
				// 6719B0 2G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv10d2sz, d11wareng_v10d2);
			} else if ((D11REV_IS(wlc_hw->corerev, 151)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 143))) {
				// 6719C0 2G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv10d3sz, d11wareng_v10d3);
#endif /* BCMQT_PHYLESS */
			} else if ((D11REV_IS(wlc_hw->corerev, 148)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 144))) {
				// 6776A0 2G
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv11d1sz, d11wareng_v11d1);
			} else if ((D11REV_IS(wlc_hw->corerev, 145)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 145))) {
				// 6775A0 320M slice
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv12d1sz, d11wareng_v12d1);
			} else if ((D11REV_IS(wlc_hw->corerev, 146)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 146))) {
				// 6775A0 160M slice
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv13d1sz, d11wareng_v13d1);
			} else if ((D11REV_IS(wlc_hw->corerev, 156)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 147))) {
				// 6712A0 160M slice
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv14d1sz, d11wareng_v14d1);
			} else if ((D11REV_IS(wlc_hw->corerev, 155)) &&
				(ACREV_IS(wlc_hw->band->phyrev, 148))) {
				// 6712A0 40M slice
				phy_wareng_download(wlc_hw->band->pi,
					d11warengv15d1sz, d11wareng_v15d1);
			} else {
				ASSERT(0);
			}
		}

		// Release phy cpu reset core
		if (D11REV_GE(wlc_hw->corerev, 141)) {
			si_core_cflags(wlc->pub->sih, 1 << 20, 1 << 20);
		} else {
			si_wrapperreg(wlc->pub->sih, AI_IOCTRL, 1 << 20, 1 << 20);
		}
		wlc_hw->wareng_loaded = TRUE;
	}
}

#endif /* WLWARENG */
