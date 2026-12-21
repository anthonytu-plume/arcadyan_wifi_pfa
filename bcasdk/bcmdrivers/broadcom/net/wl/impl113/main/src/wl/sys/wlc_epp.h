/*
 * EPP (Enhanced Packet Processing)
 * Broadcom 802.11 Networking Device Driver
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
 * $Id: wlc_epp.h 879556 2026-09-24 19:01:15Z $
 */

/*
 * wlc_epp.h: definitions for 802.11bi Enhanced Privacy Protection (EPP)
 *
 * Copyright (C) Broadcom Corporation
 * All Rights Reserved.
 */

#ifndef _WLC_EPP_H_
#define _WLC_EPP_H_

#include <wlc_types.h>
#include <d11.h>

#if defined(WL_IEEE8021X_AUTH) && !defined(WL_EPP)
#error "WL_IEEE8021X_AUTH requires WL_EPP: MLO LME/AMT init for IEEE8021X-over-Auth \
	stations(wlc_mlo_eppke_init_link_entry and related TK-install notification \
	in km_iovars.c) is compiled only under #ifdef WL_EPP. Define WL_EPP alongside \
	WL_IEEE8021X_AUTH in the product config."
#endif /* WL_IEEE8021X_AUTH && !WL_EPP */

#ifdef WL_EPP

/* Forward declaration */
typedef struct wlc_epp_info wlc_epp_info_t;

/* ===== Per-STA EPP Capability Flags ===== */

#define SCB_EPP_ASSOC_ENCRYPT       0x01  /* STA supports Association Frame Encryption (Bit 27) */
#define SCB_EPP_IEEE8021X_AUTH      0x02  /* STA supports 802.1X Auth Frame Encryption (Bit 28) */
#define SCB_EPP_PMKSA_PRIVACY       0x04  /* STA supports PMKSA Caching Privacy (Bit 29) */

/* ===== Module Interface Functions ===== */

/* Attach EPP module to driver */
extern wlc_epp_info_t* wlc_epp_attach(wlc_info_t *wlc);

/* Detach EPP module from driver */
extern void wlc_epp_detach(wlc_epp_info_t *epp);

/* EPPKE: HW-decrypted association/reassoc request post-processing.
 * Verifies the replay counter, strips the IV, and exposes the plaintext body.
 * Call site must refresh body/body_len from PKTDATA/PKTLEN after TRUE return.
 * Returns TRUE on success, FALSE on key-absent or decrypt failure (toss packet).
 */
extern bool wlc_epp_rx(wlc_epp_info_t *epp, struct scb *scb,
			d11rxhdr_t *rxhdr, struct dot11_management_header *hdr,
			void *p);

/* EPPKE: mark that the pairwise TK has been installed for this STA.
 * Called from the firmware key-add path when SCB_IS_EPPKE(scb).
 * Gates the Phase E encrypted-association RX path.
 */
extern void wlc_epp_notify_tk_installed(wlc_epp_info_t *epp, struct scb *scb);

/* EPPKE: mark that the encrypted association exchange is complete.
 * Called from wlc_ap_process_assocreq_done() after ASSOCIATED is set.
 */
extern void wlc_epp_notify_encrypted_assoc_done(wlc_epp_info_t *epp, struct scb *scb);

/* EPPKE: return the epp_caps bitmask (SCB_EPP_*) for this STA.
 * Returns 0 if the SCB has no EPP cubby or EPPKE is not active.
 * Used by MLO to propagate capability flags to AAP links.
 */
extern uint8 wlc_epp_get_scb_caps(wlc_epp_info_t *epp, struct scb *scb);
extern int wlc_epp_update_assoc_resp_ies(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, scb_t *scb,
	uint8 *body, uint32 len);

/* EPPKE: reset all per-SCB EPPKE state for a reused SCB.
 *
 * Must be called whenever an SCB is reused for a new authentication session
 * WITHOUT going through wlc_scbfree() (which is the only other path that
 * resets EPPKE state via epp_scb_deinit).  Specifically:
 *
 *   1. Non-MLO EPPKE: wlc_scb_disassoc_cleanup resets most SCB state but
 *      never calls epp_scb_deinit, so ptk_derived / encrypted_assoc_done /
 *      epp_caps persist from the previous session.
 *
 *   2. MLO EPPKE (avoid_scbfree=TRUE path): wlc_scb_disassoc_cleanup is
 *      skipped entirely to preserve AMT/LME slots, leaving ALL EPPKE state
 *      stale (SCB4_EPPKE, ptk_derived, encrypted_assoc_done, epp_caps).
 *      The stale ml_ie_valid + PENDING_AUTH + SCB4_EPPKE combination causes
 *      the next auth to also take the avoid_scbfree=TRUE path, creating a
 *      self-perpetuating cycle of unclean state.
 *
 * Clears: SCB4_EPPKE flag, ptk_derived, encrypted_assoc_done, epp_caps,
 *         pmksa_privacy.  Does NOT touch hardware keys or AMT/LME entries
 *         (those are managed separately to preserve the avoid_scbfree intent).
 */
extern void wlc_epp_scb_reset(wlc_epp_info_t *epp, struct scb *scb);
#endif /* WL_EPP */
#endif /* _WLC_EPP_H_ */
