/*
 * Common (OS-independent) portion of
 * Broadcom 802.11bang Networking Device Driver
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
 * $Id: wlc_addrmatch.c 879349 2026-09-21 08:19:32Z $
 */

/**
 * @file
 * @brief
 * This file implements the address matching interface to be used by the driver.
 * Supports AMT with attributes for matching in addition to the address.
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <ethernet.h>
#include <bcmeth.h>
#include <bcmevent.h>
#include <bcmwifi_channels.h>
#include <siutils.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlioctl.h>
#include <wlc_pub.h>
#include <wlc.h>
#include <wlc_hw.h>
#include <wlc_bmac.h>
#include <wlc_txcfg.h>
#include <wlc_txbf.h>
#include <wlc_dump.h>
#ifdef WLCFP
#include <wlc_cfp.h>
#include <d11_cfg.h>
#endif
#include <wlc_stamon.h>
#include <wlc_addrmatch.h>
#include <wlc_scb.h>
#include <d11_cfg.h>
#include <wlc_mlo.h>

#ifdef ACKSUPR_MAC_FILTER
#define ADDRMATCH_INFO_STATUS_GET(wlc, idx) wlc->addrmatch_info[idx].status
#define ADDRMATCH_INFO_STATUS_SET(wlc, idx, val) wlc->addrmatch_info[idx].status = val

/* amt entry status */
enum {
	ADDRMATCH_INIT = 0,
	ADDRMATCH_EMPTY,
	ADDRMATCH_USED,
	ADDRMATCH_NEED_DELETE
};

/* for acksupr amt info */
struct wlc_addrmatch_info {
	int8 status;
};

int
wlc_addrmatch_info_alloc(wlc_info_t *wlc, int max_entry_num)
{
	if (wlc->addrmatch_info == NULL) {
		int i;
		struct ether_addr ea;
		uint16 attr;

		wlc->addrmatch_info = MALLOC(wlc->osh,
			sizeof(wlc_addrmatch_info_t) * max_entry_num);
		if (wlc->addrmatch_info == NULL) {
			WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			         wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			return BCME_NOMEM;
		}
		memset(wlc->addrmatch_info, ADDRMATCH_INIT,
			sizeof(wlc_addrmatch_info_t) * max_entry_num);

		for (i = 0; i < max_entry_num; i++) {
			/* generic used entry sync */
			wlc_get_addrmatch(wlc, i, &ea, &attr);
			if (attr)
				ADDRMATCH_INFO_STATUS_SET(wlc, i, ADDRMATCH_USED);
			else
				ADDRMATCH_INFO_STATUS_SET(wlc, i, ADDRMATCH_EMPTY);
		}
	}
	return BCME_OK;
}

void
wlc_addrmatch_info_free(wlc_info_t *wlc, int max_entry_num)
{
	if (wlc->addrmatch_info != NULL) {
		MFREE(wlc->osh, wlc->addrmatch_info,
			sizeof(wlc_addrmatch_info_t) * max_entry_num);
		wlc->addrmatch_info = NULL;
	}
	return;
}
#endif /* ACKSUPR_MAC_FILTER */

uint16
wlc_set_addrmatch(wlc_info_t *wlc, int idx, const struct ether_addr *addr,
	uint16 attr)
{
	uint16 prev_attr = 0;
#ifdef ACKSUPR_MAC_FILTER
	int slot = idx;
#endif /* ACKSUPR_MAC_FILTER */

	if (!ETHER_ISNULLADDR(addr)) {
		WL_WSEC(("wl%d: %s: "MACF": idx %d attr 0x%04x\n", WLCWLUNIT(wlc),
			__FUNCTION__, CONST_ETHERP_TO_MACF(addr), idx, attr));
	}

	switch (idx) {
	case WLC_ADDRMATCH_IDX_MAC:
		prev_attr = wlc_bmac_write_amt(wlc->hw, AMT_IDX_MAC(wlc->pub->corerev), addr, attr);
#ifdef ACKSUPR_MAC_FILTER
		slot = AMT_IDX_MAC(wlc->pub->corerev);
#endif /* ACKSUPR_MAC_FILTER */
		break;
	case WLC_ADDRMATCH_IDX_BSSID:
		prev_attr = wlc_bmac_write_amt(wlc->hw,
			AMT_IDX_BSSID(wlc->pub->corerev), addr, attr);
#ifdef WL_BEAMFORMING
		if (TXBF_ENAB(wlc->pub)) {
			uint16 mac_l, mac_m, mac_h;

			mac_l = addr->octet[0] | (addr->octet[1] << 8);
			mac_m = addr->octet[2] | (addr->octet[3] << 8);
			mac_h = addr->octet[4] | (addr->octet[5] << 8);

			wlc_write_shm(wlc, M_BSS_BLK(wlc), mac_l);
			wlc_write_shm(wlc, M_BSS_BLK(wlc)+2, mac_m);
			wlc_write_shm(wlc, M_BSS_BLK(wlc)+4, mac_h);
		}
#endif /* WL_BEAMFORMING */

#ifdef ACKSUPR_MAC_FILTER
		slot = AMT_IDX_BSSID(wlc->pub->corerev);
#endif /* ACKSUPR_MAC_FILTER */
		break;
	default:
		ASSERT(idx >= 0);
		if (idx < (int)wlc->pub->max_addrma_idx) {
			/* Link AMT A2[Transmitter] index with SCB flow ID */
			if ((attr & AMT_ATTR_VALID) &&
				((attr & AMT_ATTR_ADDR_MASK) == AMT_ATTR_A2)) {

				/* Try to link AMT id with SCB */
				struct scb *scb = NULL;
				int incarn = wlc_scb_amt_link(wlc, idx, addr, &scb);

				if (incarn >= 0) {
					/* Valid incarnation id should be 2 bits */
					ASSERT(((uint8)incarn &
						~__AMT_ATTR_INCARN_MASK) == 0);

					attr = attr & ~AMT_ATTR_INCARN_MASK;
					attr = attr | ((uint8)incarn <<
						AMT_ATTR_INCARN_SHIFT);
#ifdef WL_MLO
					if (scb && !wlc_mlo_scb_is_link_present_in_assoc_bmp(wlc,
							SCB_BSSCFG(scb), scb)) {
						attr &= ~AMT_ATTR_A2;
					}
#endif /* WL_MLO */
				}
			}

			/* Update AMT table */
			prev_attr = wlc_bmac_write_amt(wlc->hw, idx, addr, attr);
		}
		break;
	}

#ifdef ACKSUPR_MAC_FILTER
	if (WLC_ACKSUPR(wlc)) {
		if (attr)
			ADDRMATCH_INFO_STATUS_SET(wlc, slot, ADDRMATCH_USED);
		else
			ADDRMATCH_INFO_STATUS_SET(wlc, slot, ADDRMATCH_EMPTY);
	}
#endif /* ACKSUPR_MAC_FILTER */
	return prev_attr;
}

uint16
wlc_clear_addrmatch(wlc_info_t *wlc, int idx)
{
	if (wlc_bmac_get_noreset(wlc->hw)) {
		WL_WSEC(("%s Skip clearing AMT entry for index %d\n",
			__FUNCTION__, idx));
		return BCME_OK;
	}

	/* De-Link AMT-SCB flow ids */
	if (idx >= 0) {
		wlc_scb_amt_delink(wlc, idx, WLC_SCB_FLOWID_INVALID(wlc));
	}

	return wlc_set_addrmatch(wlc, idx, &ether_null, 0);
}

#if defined(BCMDBG) || defined(WL_BEAMFORMING) || defined(ACKSUPR_MAC_FILTER) || \
	defined(TESTBED_AP_11BE)

void
wlc_get_addrmatch(wlc_info_t *wlc, int idx, struct ether_addr *addr,
	uint16 *attr)
{
#ifdef ACKSUPR_MAC_FILTER
	if (WLC_ACKSUPR(wlc) &&
		(ADDRMATCH_INFO_STATUS_GET(wlc, idx) == ADDRMATCH_EMPTY)) {
		*attr = 0;
		memset(addr, 0, sizeof(*addr));
		return;
	}
#endif /* ACKSUPR_MAC_FILTER */
	switch (idx) {
	case WLC_ADDRMATCH_IDX_MAC: idx = AMT_IDX_MAC(wlc->pub->corerev); break;
	case WLC_ADDRMATCH_IDX_BSSID: idx = AMT_IDX_BSSID(wlc->pub->corerev); break;
	default: break;
	}
	wlc_bmac_read_amt(wlc->hw, idx, addr, attr);
}

#endif /* BCMDBG || BCMDBG_DUMP || BCMINTERNAL || WL_BEAMFORMING || ACKSUPR_MAC_FILTER || \
	* TESTBED_AP_11BE
	*/

#if defined(BCMDBG) || defined(TESTBED_AP_11BE)
static int
wlc_dump_addrmatch(void *ctx, struct bcmstrbuf *b)
{
	wlc_info_t *wlc = ctx;
	int i;
	struct ether_addr ea;
	uint16 attr;
	char flagstr[64];
	static const bcm_bit_desc_t attr_flags[] = {
		{AMT_ATTR_VALID, "Valid"},
		{AMT_ATTR_A1, "A1"},
		{AMT_ATTR_A2, "A2"},
		{AMT_ATTR_A3, "A3"},
		{0, NULL}
	};

	if (!wlc->clk) {
		return BCME_NOCLK;
	}

	for (i = 0; i < (int)wlc->pub->max_addrma_idx; i ++) {
		wlc_get_addrmatch(wlc, i, &ea, &attr);
		if (ETHER_ISNULLADDR(&ea) && !(attr & AMT_ATTR_VALID))
			continue;
		bcm_bprintf(b, " %02d (%03d:%02d)  "MACF" 0x%04x", i,
				wlc_scb_amt_linkid_get(wlc, i),
				wlc_scb_amt_incarnation_id_get(wlc, i), ETHER_TO_MACF(ea), attr);

		if (attr != 0) {
			bcm_format_flags(attr_flags, attr, flagstr, 64);
			bcm_bprintf(b, " (%s)", flagstr);
		}
		bcm_bprintf(b, " amtinfo 0x%04x\n", wlc_read_amtinfo_by_idx(wlc, i));
	}

	return BCME_OK;
}
#endif

int
BCMATTACHFN(wlc_addrmatch_attach)(wlc_info_t *wlc)
{
#if defined(BCMDBG) || defined(TESTBED_AP_11BE)
	wlc_dump_add_fns(wlc, "amt", wlc_dump_addrmatch, NULL, wlc);
#endif
	return BCME_OK;
}

void
BCMATTACHFN(wlc_addrmatch_detach)(wlc_info_t *wlc)
{
}
