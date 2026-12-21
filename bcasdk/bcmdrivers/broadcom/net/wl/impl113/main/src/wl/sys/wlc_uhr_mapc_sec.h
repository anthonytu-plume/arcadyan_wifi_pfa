/*
 * 802.11bn UHR Multi-AP Coordination (MAPC) security negotiation
 *
 * Implements IEEE P802.11bn/D2.0 37.15.1.3 (MAPC security negotiation):
 * establishment of a PTKSA between two APs by tunnelling a standard
 * authentication algorithm inside MAPC Negotiation frames, after which MAPC
 * agreement negotiation moves to Protected MAPC Negotiation frames.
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
 * $Id: wlc_uhr_mapc_sec.h 879556 2026-09-24 19:01:15Z $
 */

#ifndef _wlc_uhr_mapc_sec_h_
#define _wlc_uhr_mapc_sec_h_

/* RX handler for a MAPC Negotiation frame whose MAPC Negotiation Type field
 * is 0 (Authentication).
 */
extern int wlc_uhr_mapc_sec_recv_negotiation_auth(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	struct ether_addr *sa, uint8 *body, uint body_len);

/* TRUE once a PTKSA has been established with peer, i.e. Protected MAPC
 * Negotiation frames may be used for agreement negotiation.
 */
extern bool wlc_uhr_mapc_sec_ptksa_established(wlc_info_t *wlc, struct ether_addr *peer);

/* TRUE if scb still holds what the TX path needs to actually protect a robust
 * action frame (the PASN/MFP marking plus a live pairwise key). The discovered
 * peer's sec_state and the scb have independent lifetimes, so a peer can still
 * claim PTKSA_ESTABLISHED after the scb carrying the key has been aged out and
 * recreated - check this before emitting a Category 9 frame.
 */
extern bool wlc_uhr_mapc_sec_scb_can_protect(wlc_info_t *wlc, struct scb *scb);

/* Drop a peer's PTKSA claim so the next discovery event renegotiates. Called
 * when the above check fails.
 */
extern void wlc_uhr_mapc_sec_ptksa_lost(wlc_info_t *wlc, struct ether_addr *peer);

/* TRUE if either side requires Protected MAPC Negotiation frames for
 * agreement negotiation (Protected Negotiations Required, 37.15.1.4.1).
 */
extern bool wlc_uhr_mapc_sec_prot_neg_required(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	struct ether_addr *peer);

/* TRUE if local policy requires Protected MAPC Negotiation frames for
 * agreement negotiation (MAPC iovar feature bit UHR_MAPC_PROTECTED_NEG_REQUIRED).
 * This is the value advertised as Protected Negotiations Required in outgoing
 * MAPC frames, and one of the two conditions gating MAPC security negotiation.
 */
extern bool wlc_uhr_mapc_sec_local_prot_neg_required(wlc_info_t *wlc);

/* Record the peer's RSNE/RSNXE as exchanged during MAPC authentication (or, for
 * the responding AP, as sent in the MAPC Discovery Response), so that the
 * copies presented later in the first Protected MAPC Negotiation frame can be
 * validated against them.
 */
extern int wlc_uhr_mapc_sec_snapshot_peer_rsn(wlc_info_t *wlc, struct ether_addr *peer,
	const uint8 *rsne, uint16 rsne_len, const uint8 *rsnxe, uint16 rsnxe_len);

/* Validate a peer-supplied RSNE/RSNXE pair against the snapshot taken above.
 * Returns BCME_OK on match, BCME_EPERM otherwise (37.15.1.3.1).
 */
extern int wlc_uhr_mapc_sec_validate_peer_rsn(wlc_info_t *wlc, struct ether_addr *peer,
	const uint8 *rsne, uint16 rsne_len, const uint8 *rsnxe, uint16 rsnxe_len);

/* Capture the peer's RSNE/RSNXE from a received MAPC Discovery Request or
 * Response frame; 37.15.1.3.2 requires these as the Beacon RSNE/RSNXE inputs
 * to the MIC computation.
 */
extern int wlc_uhr_mapc_sec_snapshot_discovery_rsn(wlc_info_t *wlc,
	struct ether_addr *peer_addr, uint8 *body, uint body_len);

/* Ask hostapd to begin MAPC security negotiation with a discovered peer, if
 * the peer advertised MAPC Security Supported (37.15.1.3.1).
 */
extern int wlc_uhr_mapc_sec_maybe_start(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	struct ether_addr *peer_addr);

/* Store the local MAPC RSNE/RSNXE pushed down by hostapd, and emit it into
 * outgoing MAPC Discovery frames (37.15.1.2).
 */
extern int wlc_uhr_mapc_sec_set_local_rsne(wlc_info_t *wlc,
	const uhr_mapc_rsne_t *info, uint16 info_len);
extern void wlc_uhr_mapc_sec_free_local_rsne(wlc_info_t *wlc);
extern uint16 wlc_uhr_mapc_sec_local_rsne_len(wlc_info_t *wlc);
extern uint16 wlc_uhr_mapc_sec_local_rsne_build(wlc_info_t *wlc, uint8 *buf,
	uint16 buf_len);

/* Release any security state held for peer (snapshots, PASN session). */
extern void wlc_uhr_mapc_sec_cleanup_peer(wlc_info_t *wlc, struct ether_addr *peer);

/* As above, for callers that already hold the discovered-peer slot pointer.
 * Used by the discovery database when a slot is evicted, removed or torn down:
 * the heap-allocated RSNE/RSNXE snapshots have to be released and the security
 * state cleared before the slot is reused for a different peer.
 */
struct mapc_discovered_peer;
extern void wlc_uhr_mapc_sec_reset_peer(wlc_info_t *wlc,
	struct mapc_discovered_peer *peer);

/* Build and send a MAPC Negotiation frame with MAPC Negotiation Type 0
 * (Authentication) carrying an Authentication frame body supplied by hostapd
 * (UHR_MSG_TYPE_MAPC / UHR_MAPC_AUTH_TX).
 */
extern int wlc_uhr_mapc_sec_send_auth(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	struct ether_addr *peer_addr, uint8 *auth_body, uint16 auth_body_len);

/* Install a MAPC PTKSA established by hostapd as the pairwise key for the peer
 * AP (UHR_MSG_TYPE_MAPC / UHR_MAPC_PTK). Entity mapping per 37.15.1.3.2.
 */
extern int wlc_uhr_mapc_sec_install_ptk(wlc_info_t *wlc, wlc_bsscfg_t *cfg,
	const uhr_mapc_ptk_t *ptk);

/* ---- Security Profile subelement (9.4.2.362.4.3, Figure 9-aa39) ---- */

/* Length the Security Profile subelement will occupy for the supplied parts. */
extern uint16 wlc_uhr_mapc_sec_prof_se_len(uint16 rsne_len, uint16 rsnxe_len,
	uint16 sec_info_len);

/* Encode a Security Profile subelement into buf. Any of the three payload
 * parts may be absent (NULL/0); the Security Control field is set to match.
 */
extern int wlc_uhr_mapc_sec_prof_se_build(uint8 *buf, uint16 buf_len,
	const uint8 *rsne, uint16 rsne_len,
	const uint8 *rsnxe, uint16 rsnxe_len,
	const uint8 *sec_info, uint16 sec_info_len, uint16 *out_len);

#endif /* _wlc_uhr_mapc_sec_h_ */
