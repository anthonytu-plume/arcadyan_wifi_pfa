/*
 * SCF (Secured Control Frame) / CIP (Control Integrity Protection)
 * declarations/definitions for Broadcom 802.11 Networking Device Driver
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
 * $Id: wlc_scf.h 879556 2026-09-24 19:01:15Z $
 */

/*
 * IEEE 802.11 REVmf references:
 *   9.4.2.316  CIP Capabilities element (Element ID 255, Extension ID 150)
 *   12.5.5     Control Integrity Protocol (CIP)
 *   RSNXE bit 33: CIP Supported
 *
 * Protocol constants (DOT11_MNG_CIP_CAP_ID = EID 255+150, DOT11_EXT_RSN_CAP_CIP = 33)
 * are defined in 802.11.h - spec values shared with host driver and utilities.
 */

#ifndef _wlc_scf_h_
#define _wlc_scf_h_

wlc_scf_info_t * BCMATTACHFN(wlc_scf_attach)(wlc_info_t *wlc);
void BCMATTACHFN(wlc_scf_detach)(wlc_scf_info_t *scf);

/*
 * Per-BSS SCF/CIP enable check.
 * Returns TRUE if SCF is globally supported (SCF_ENAB) AND the "scf" iovar
 * has been set to 1 on this specific bsscfg.
 * Use this instead of SCF_ENAB() when checking whether to perform
 * SCF/CIP operations on a specific BSS.
 */
bool wlc_scf_bss_enab(wlc_scf_info_t *scf, wlc_bsscfg_t *cfg);

/* Convenience macro: BSS_SCF_ENAB(wlc, cfg) */
#define BSS_SCF_ENAB(wlc, cfg)	\
	((wlc)->scf ? wlc_scf_bss_enab((wlc)->scf, (cfg)) : FALSE)

/* Returns the CIP MIC Padding Delay (in us) configured on this BSS.
 * Per IEEE 802.11 REVmf D1.2 9.4.2.316.
 */
uint16 wlc_scf_bss_cip_mic_pad_delay(wlc_scf_info_t *scf, wlc_bsscfg_t *cfg);

/* Returns TRUE if the given SCB has indicated CIP capability (i.e., the CIP
 * Supported bit was set in RSNXE in its (Re)Association Request).
 */
bool wlc_scf_scb_is_cip_capable(wlc_scf_info_t *scf, struct scb *scb);

/* Fill SCF part of link memory entry (Rev 133).
 * Sets the SCF capability bit when conditions are met.
 *
 * @param scf       SCF module info pointer
 * @param cfg       BSS configuration
 * @param scb       SCB (Station Control Block) for the remote STA
 * @param link_entry Link memory entry to update
 */
extern void wlc_scf_fill_link_entry(wlc_scf_info_t *scf, wlc_bsscfg_t *cfg,
					struct scb *scb, d11linkmem_entry_t *link_entry);

#endif /* _wlc_scf_h_ */
