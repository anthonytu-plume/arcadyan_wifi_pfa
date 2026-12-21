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
 * $Id: wlc_epp.c 880324 2026-10-09 12:41:24Z $
 */

/*
 * wlc_epp.c: Implementation of 802.11bi Enhanced Privacy Protection (EPP)
 *
 * Copyright (C) Broadcom Corporation
 * All Rights Reserved.
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <wl_dbg.h>
#include <wlc_rate.h>
#include <wlc.h>
#include <wlc_pub.h>
#include <wlc_bsscfg.h>
#include <wlc_scb.h>
#include <wlc_keymgmt.h>
#include <wlc_epp.h>
#include <wlc_epp_priv.h>
#include <wlc_ie_mgmt_types.h>
#include <wlc_ie_mgmt.h>
#include <wlc_ie_mgmt_ft.h>
#include <802.11.h>
#include <bcmtlv.h>
#include <bcmwpa.h>
#include <wlc_iocv.h>
#include <bcmstdlib_s.h>

#ifdef WL_EPP

/* ===== IOVAR Definitions ===== */

enum {
	IOV_EPP_ENABLE = 0,       /* Enable/disable EPP module on this BSS */
	IOV_EPP_UNAUTH_ENABLE,    /* Unauthenticated EPPKE (AKM 29, PMKz, RSNXE bit 36) */
	IOV_EPP_LAST
};

static const bcm_iovar_t epp_iovars[] = {
	{"epp_enable",        IOV_EPP_ENABLE,        0, 0, IOVT_BOOL, 0},
	{"epp_unauth_enable", IOV_EPP_UNAUTH_ENABLE, 0, 0, IOVT_BOOL, 0},
	{NULL, 0, 0, 0, 0, 0}
};

/* ===== Forward Declarations ===== */

static int epp_doiovar(void *context, uint32 actionid, void *params,
	uint p_len, void *arg, uint len, uint val_size, wlc_if_t *wlcif);
static void epp_bsscfg_deinit(void *context, wlc_bsscfg_t *cfg);
static void epp_scb_deinit(void *context, struct scb *scb);
static int epp_parse_rsnxe_assoc_req(void *ctx, wlc_iem_parse_data_t *data);
#if defined(BCMDBG)
static void epp_scb_dump(void *context, struct scb *scb, struct bcmstrbuf *b);
#else
#define epp_scb_dump NULL
#endif

/* ===== IOVAR Handler ===== */

static int
epp_doiovar(void *context, uint32 actionid, void *params,
	uint p_len, void *arg, uint len, uint val_size, wlc_if_t *wlcif)
{
	wlc_epp_info_t *epp = (wlc_epp_info_t *)context;
	wlc_bsscfg_t *bsscfg = wlc_bsscfg_find_by_wlcif(epp->wlc, wlcif);
	epp_bsscfg_cubby_t *bss_epp;
	int32 int_val = 0;
	int32 *ret_int_ptr = (int32 *)arg;

	if (!bsscfg) {
		return BCME_NOTFOUND;
	}

	/* Get per-BSS cubby once at the start */
	bss_epp = EPP_BSSCFG_CUBBY(epp, bsscfg);
	if (!bss_epp) {
		return BCME_ERROR;
	}

	if (p_len >= (int)sizeof(int_val)) {
		bcopy(params, &int_val, sizeof(int_val));
	}

	switch (actionid) {
	case IOV_GVAL(IOV_EPP_ENABLE):
		/* Get global EPP enable state from cubby */
		*ret_int_ptr = (bss_epp->epp_enabled) ? 1 : 0;
		break;

	case IOV_SVAL(IOV_EPP_ENABLE):
		/* Set global EPP enable state */
		bss_epp->epp_enabled = (int_val != 0) ? TRUE : FALSE;
		break;

	case IOV_GVAL(IOV_EPP_UNAUTH_ENABLE):
		/* Get unauthenticated EPPKE state: set when RSNXE bit 36 is advertised */
		*ret_int_ptr = (bss_epp->eppke_unauth_enabled) ? 1 : 0;
		break;

	case IOV_SVAL(IOV_EPP_UNAUTH_ENABLE):
		/* Set unauthenticated EPPKE (802.11bi 12.16.9.1): AP uses AKM 29 / PMKz,
		 * no base AKM exchange. Driven from RSNXE bit 36 via wl_set_epp(). */
		bss_epp->eppke_unauth_enabled = (int_val != 0) ? TRUE : FALSE;
		break;

	default:
		WL_ERROR(("EPP wl%d: %s: Unsupported IOVAR action: 0x%x\n",
			epp->wlc->pub->unit, __FUNCTION__, actionid));
		return BCME_UNSUPPORTED;
	}

	return BCME_OK;
} /* epp_doiovar */

/* ===== BSSCFG Cubby Deinit Callback ===== */

static void
epp_bsscfg_deinit(void *context, wlc_bsscfg_t *cfg)
{
	wlc_epp_info_t *epp = (wlc_epp_info_t *)context;
	epp_bsscfg_cubby_t *bss_epp;

	ASSERT(epp != NULL);

	bss_epp = EPP_BSSCFG_CUBBY(epp, cfg);
	if (bss_epp) {
		bss_epp->epp_enabled = FALSE;
		bss_epp->assoc_encrypt_enabled = FALSE;
		bss_epp->pmksa_privacy_enabled = FALSE;
		bss_epp->eppke_unauth_enabled = FALSE;
	}
} /* epp_bsscfg_deinit */

static void
epp_scb_deinit(void *context, struct scb *scb)
{
	wlc_epp_info_t *epp = (wlc_epp_info_t *)context;
	scb_epp_t *scb_epp = EPP_SCB(epp, scb);

	if (scb_epp) {
		scb_epp->epp_caps = 0;
		scb_epp->ptk_derived = FALSE;
		scb_epp->encrypted_assoc_done = FALSE;
		scb_epp->pmksa_privacy = FALSE;
	}
} /* epp_scb_deinit */

#if defined(BCMDBG)
static void
epp_scb_dump(void *context, struct scb *scb, struct bcmstrbuf *b)
{
	wlc_epp_info_t *epp = (wlc_epp_info_t *)context;
	scb_epp_t *scb_epp = EPP_SCB(epp, scb);

	bcm_bprintf(b, "\tEPP state for STA %pM:\n", scb->ea.octet);
	bcm_bprintf(b, "\t  epp_caps: 0x%02x\n", scb_epp->epp_caps);
	bcm_bprintf(b, "\t  ptk_derived: %s\n", scb_epp->ptk_derived ? "yes" : "no");
	bcm_bprintf(b, "\t  encrypted_assoc_done: %s\n",
		scb_epp->encrypted_assoc_done ? "yes" : "no");
	bcm_bprintf(b, "\t  pmksa_privacy: %s\n", scb_epp->pmksa_privacy ? "yes" : "no");
} /* epp_scb_dump */
#endif

/* ===== RSNXE Information Element Handler ===== */

static int
epp_parse_rsnxe_assoc_req(void *ctx, wlc_iem_parse_data_t *data)
{
	wlc_epp_info_t *epp = (wlc_epp_info_t *)ctx;
	wlc_iem_ft_pparm_t *ftpparm;
	struct scb *scb;
	dot11_rsnxe_t *rsnxe_ie;
	uint8 epp_caps = 0;
	epp_bsscfg_cubby_t *bss_epp;
	scb_epp_t *scb_epp;

	ASSERT(epp != NULL);
	ASSERT(data != NULL);

	if (!data->ie) {
		return BCME_OK;
	}

	/* pparm / ft may be NULL when not applicable for this frame path */
	if ((data->pparm == NULL) || (data->pparm->ft == NULL)) {
		return BCME_OK;
	}

	ftpparm = data->pparm->ft;

	scb = ftpparm->assocreq.scb;
	if (!scb) {
		return BCME_OK;
	}

	/* Check if EPP is enabled on this BSS */
	bss_epp = EPP_BSSCFG_CUBBY(epp, data->cfg);
	if (!bss_epp || !bss_epp->epp_enabled) {
		return BCME_OK;
	}

	rsnxe_ie = (dot11_rsnxe_t *)data->ie;
	if (!IS_RSNXE_VALID(rsnxe_ie)) {
		return BCME_OK;
	}

	/* Check Association Frame Encryption capability (Bit 27) */
	if (wpa_rsnxe_cap_isset((uint8 *)rsnxe_ie->cap, DOT11_RSNX_CAP_ASSOC_FRAME_ENCRYPT)) {
		epp_caps |= SCB_EPP_ASSOC_ENCRYPT;
	}

	/* Check 802.1X Authentication Frame capability (Bit 28) */
	if (wpa_rsnxe_cap_isset((uint8 *)rsnxe_ie->cap, DOT11_RSNX_CAP_IEEE8021X_AUTH_FRAME)) {
		epp_caps |= SCB_EPP_IEEE8021X_AUTH;
	}

	/* Check PMKSA Caching Privacy capability (Bit 29) */
	if (wpa_rsnxe_cap_isset((uint8 *)rsnxe_ie->cap, DOT11_RSNX_CAP_PMKSA_CACHING_PRIVACY)) {
		epp_caps |= SCB_EPP_PMKSA_PRIVACY;
	}

	/* Store parsed capabilities in per-STA state */
	if (epp_caps != 0) {
		scb_epp = EPP_SCB(epp, scb);
		if (scb_epp) {
			scb_epp->epp_caps = epp_caps;
		} else {
			WL_ERROR(("EPP wl%d: %s: Failed to get SCB EPP state for STA %pM\n",
				epp->wlc->pub->unit, __FUNCTION__, scb->ea.octet));
		}
	} else {
		WL_ERROR(("EPP wl%d: %s: STA %pM reports no EPP capabilities\n",
			epp->wlc->pub->unit, __FUNCTION__, scb->ea.octet));
	}

	return BCME_OK;
} /* epp_parse_rsnxe_assoc_req */

/* ===== EPPKE State Notification APIs ===== */

/*
 * wlc_epp_rx() - Post-decryption IV strip for EPPKE-encrypted association frames.
 *
 * Called from wlc_recv_mgmt_ctl() when an FC_ASSOC_REQ or FC_REASSOC_REQ
 * arrives with the FC_WEP bit set from an EPPKE STA.
 *
 * The pairwise TK is installed in the AMT (HW key store) before the STA
 * sends the association request.  Hardware decrypts the frame and sets
 * RXS_DECATMPT=1, RXS_DECERR=0.  KEY_SW_ENC_DEC() returns FALSE so
 * wlc_key_rx_mpdu() takes the HW path: replay-counter check and ICV strip
 * from the tail only -- no SW crypto.
 *
 * This function then strips the 8-byte GCMP/CCMP IV from the front of the
 * packet and exposes the plaintext assoc req body to the caller.
 *
 * Callers must refresh body/body_len from PKTDATA/PKTLEN after TRUE return.
 * Returns TRUE on success, FALSE if the TK is absent or decryption fails.
 */
bool
wlc_epp_rx(wlc_epp_info_t *epp, struct scb *scb,
		d11rxhdr_t *rxhdr, struct dot11_management_header *hdr, void *p)
{
	wlc_info_t     *wlc = epp->wlc;
	osl_t          *osh = wlc->osh;
	uint8          *body;
	int             body_off;
	wlc_key_t      *key;
	wlc_key_info_t  key_info;

	ASSERT(scb != NULL);

	body     = (uint8 *)PKTDATA(osh, p);
	body_off = (int)((uint8 *)body - (uint8 *)hdr);

	if (body_off <= 0) {
		WL_ERROR(("wl%d: %s: invalid body_off %d from "MACF"\n",
		         WLCWLUNIT(wlc), __FUNCTION__, body_off,
		         ETHER_TO_MACF(hdr->sa)));
		return FALSE;
	}
	PKTPUSH(osh, p, body_off);
	WLPKTTAGSCBSET(wlc, p, scb);

	key = wlc_keymgmt_get_scb_key(wlc->keymgmt, scb,
	          WLC_KEY_ID_PAIRWISE, WLC_KEY_FLAG_NONE, &key_info);

	if (key_info.algo == CRYPTO_ALGO_OFF) {
		PKTPULL(osh, p, body_off);
		WL_ERROR(("wl%d: %s: EPPKE assoc req: no key for "MACF
		         " (algo=%d hw_algo=%d hw_idx=%d flags=0x%x key_idx=%d)\n",
		         WLCWLUNIT(wlc), __FUNCTION__, ETHER_TO_MACF(hdr->sa),
		         key_info.algo, key_info.hw_algo,
		         wlc_key_get_hw_idx(key), key_info.flags,
		         key_info.key_idx));
		return FALSE;
	}

	/* HW decrypted the frame (KEY_SW_ENC_DEC = FALSE when WLC_KEY_FLAG_IN_HW
	 * and RXS_DECATMPT are both set).  wlc_key_rx_mpdu() performs the
	 * replay-counter check and strips the ICV from the packet tail.
	 */
	if (wlc_key_rx_mpdu(key, p, rxhdr) != BCME_OK) {
		PKTPULL(osh, p, body_off);
		WL_ERROR(("wl%d: %s: EPPKE assoc req decrypt failed from "MACF"\n",
		         WLCWLUNIT(wlc), __FUNCTION__, ETHER_TO_MACF(hdr->sa)));
		return FALSE;
	}

	/* Strip the GCMP/CCMP IV (iv_len bytes) from the front of the payload.
	 * After this PKTPULL, PKTDATA/PKTLEN expose the decrypted plaintext body.
	 * Validate iv_len first: a zero value or one that exceeds the remaining
	 * packet data would produce an underflow in PKTPULL.
	 */
	if (key_info.iv_len == 0 ||
	    (int)key_info.iv_len > (int)PKTLEN(osh, p) - body_off) {
		WL_ERROR(("wl%d: %s: EPPKE assoc req: invalid iv_len %u "
		         "(pktlen %d body_off %d) from "MACF"\n",
		         WLCWLUNIT(wlc), __FUNCTION__, key_info.iv_len,
		         (int)PKTLEN(osh, p), body_off, ETHER_TO_MACF(hdr->sa)));
		PKTPULL(osh, p, body_off);
		return FALSE;
	}
	body_off += key_info.iv_len;
	PKTPULL(osh, p, body_off);

	return TRUE;
} /* wlc_epp_rx */

/*
 * Called from the firmware pairwise key-add path when a TK is installed for an
 * EPPKE STA (SCB_IS_EPPKE). Sets scb_epp->ptk_derived = TRUE which gates the
 * Phase E encrypted association RX path.
 */
void
wlc_epp_notify_tk_installed(wlc_epp_info_t *epp, struct scb *scb)
{
	scb_epp_t *scb_epp = EPP_SCB(epp, scb);
	if (scb_epp) {
		scb_epp->ptk_derived = TRUE;
		WL_ASSOC(("EPP wl%d: %s: TK installed for STA %pM\n",
			epp->wlc->pub->unit, __FUNCTION__, scb->ea.octet));
	} else {
		WL_ERROR(("EPP wl%d: %s: Failed to get SCB EPP state for STA %pM\n",
			epp->wlc->pub->unit, __FUNCTION__, scb->ea.octet));
	}
} /* wlc_epp_notify_tk_installed */

/*
 * Called from wlc_ap_process_assocreq_done() after ASSOCIATED is set for an
 * EPPKE STA. Marks the encrypted association exchange as complete.
 */
void
wlc_epp_notify_encrypted_assoc_done(wlc_epp_info_t *epp, struct scb *scb)
{
	scb_epp_t *scb_epp = EPP_SCB(epp, scb);
	if (scb_epp) {
		scb_epp->encrypted_assoc_done = TRUE;
		WL_ASSOC(("EPP wl%d: %s: encrypted assoc done for STA %pM\n",
			epp->wlc->pub->unit, __FUNCTION__, scb->ea.octet));
	}
} /* wlc_epp_notify_encrypted_assoc_done */

uint8
wlc_epp_get_scb_caps(wlc_epp_info_t *epp, struct scb *scb)
{
	scb_epp_t *scb_epp;
	if (!epp || !scb) {
		return 0;
	}
	scb_epp = EPP_SCB(epp, scb);
	return scb_epp ? scb_epp->epp_caps : 0;
} /* wlc_epp_get_scb_caps */

/*
 * wlc_epp_scb_reset - reset all per-SCB EPPKE state on SCB reuse.
 *
 * Called before an SCB is handed to a new authentication session without going
 * through wlc_scbfree().  epp_scb_deinit (the cubby free callback) is the only
 * other place that resets these fields, but it only fires on SCB free.  For
 * reused SCBs both in the non-MLO path (wlc_scb_disassoc_cleanup does not touch
 * the EPP cubby) and the MLO avoid_scbfree=TRUE path (cleanup is skipped
 * entirely), stale values of ptk_derived or SCB4_EPPKE can cause:
 *   - ptk_derived=TRUE with no key installed  -> Phase-E IV strip fires on a
 *     plaintext frame, causing a spurious decrypt failure.
 *   - SCB4_EPPKE set while STA retries with SAE -> wrong association path.
 *   - encrypted_assoc_done=TRUE from prior session suppresses expected events.
 */
void
wlc_epp_scb_reset(wlc_epp_info_t *epp, struct scb *scb)
{
	scb_epp_t *scb_epp;
	wlc_info_t *wlc;

	if (!epp || !scb) {
		return;
	}

	wlc = epp->wlc;

	/* Free any cached EPPKE IEs so that a reused SCB does not leak them
	 * on the avoid_scbfree=TRUE re-authentication path (wlc_scbfree() is
	 * not called, so these buffers would otherwise persist until SCB free).
	 */
	wlc_scb_kde_ie_free(wlc, scb);
	wlc_scb_nonce_ie_free(wlc, scb);
	wlc_scb_rsn_ie_free(wlc, scb);

	/*
	 * Clear the SCB4_EPPKE flag so a non-EPPKE retry (e.g. standard SAE)
	 * does not enter the encrypted-association path.  The flag is re-set
	 * in wlc_ap_authresp when the STA sends auth_alg=DOT11_AUTH_EPPKE.
	 *
	 * SCB_IS_EPPKE() also falls back to (scb->auth_alg == DOT11_AUTH_EPPKE)
	 * for callers that can race ahead of the MAP<->AAP flag mirroring (see
	 * wlc_scb.h).  Reset auth_alg here too, or that fallback would
	 * immediately re-assert SCB_IS_EPPKE() from the stale value and defeat
	 * the whole point of this reset.  wlc_ap_authresp() overwrites auth_alg
	 * unconditionally from the wire on every new auth1 frame, so this does
	 * not affect a legitimate same-algorithm retry.
	 */
	SCB_CLR_EPPKE(scb);
	scb->auth_alg = DOT11_OPEN_SYSTEM;

	scb_epp = EPP_SCB(epp, scb);
	if (!scb_epp) {
		return;
	}

	scb_epp->ptk_derived        = FALSE;
	scb_epp->encrypted_assoc_done = FALSE;
	scb_epp->epp_caps           = 0;
	scb_epp->pmksa_privacy      = FALSE;
} /* wlc_epp_scb_reset */

int
wlc_epp_update_assoc_resp_ies(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, scb_t *scb,
	uint8 *body, uint32 body_len)
{
	bcm_tlv_t *ie = NULL;
	int ret = BCME_OK;
	uint err_at = 0u;

	/* Find and save RSN Information Element.  Free any previously cached
	 * copy first - this function can be re-entered on group rekey or
	 * repeat assoc-response IOCTLs.  Without the free-before-realloc the
	 * prior MALLOC would leak (the MLO build paths no longer free
	 * scb->{rsn,nonce,kde}_ie immediately after the local body is built,
	 * because the cached IEs are reused for the MAP<->AAP merge).
	 */
	ie = bcm_find_tlv(body, body_len, DOT11_MNG_RSN_ID);
	if (ie != NULL) {
		wlc_scb_rsn_ie_free(wlc, scb);
		scb->rsn_ie = (bcm_tlv_t *)MALLOC(wlc->osh, ie->len + TLV_HDR_LEN);
		if (scb->rsn_ie == NULL) {
			ret = BCME_NOMEM;
			err_at = 1u;
			goto done;
		}
		/* Save RSN IE; included in the firmware-generated assoc response. */
		if (memcpy_s(scb->rsn_ie, ie->len + TLV_HDR_LEN,
			ie, ie->len + TLV_HDR_LEN) != BCME_OK) {
			ret = BCME_ERROR;
			err_at = 4u;
			goto done;
		}
	}

	/* Find and save FILS/EPPKE Nonce Element */
	ie = bcm_find_tlv_ext(body, body_len, DOT11_MNG_ID_EXT_ID, FILS_EXTID_MNG_NONCE_ID);
	if (ie != NULL) {
		wlc_scb_nonce_ie_free(wlc, scb);
		scb->nonce_ie = (bcm_tlv_t *)MALLOC(wlc->osh, ie->len + TLV_HDR_LEN);
		if (scb->nonce_ie == NULL) {
			ret = BCME_NOMEM;
			err_at = 2u;
			goto done;
		}
		/* Save nonce IE; included in the firmware-generated assoc response. */
		if (memcpy_s(scb->nonce_ie, ie->len + TLV_HDR_LEN,
			ie, ie->len + TLV_HDR_LEN) != BCME_OK) {
			ret = BCME_ERROR;
			err_at = 5u;
			goto done;
		}
	}

	/*
	 * Find and save Key Delivery Element (supporting KDE IE fragmentation).
	 * hostapd's wpa_auth_eid_key_delivery() already emits the KDE in
	 * spec-compliant fragmented form when it exceeds 254 bytes of payload:
	 * primary ID=255/ExtID=7 immediately followed by contiguous continuation
	 * Fragment elements ID=242, per 802.11 fragmentation rules -- nothing
	 * else is interspersed between them. The whole multi-fragment element is
	 * therefore one contiguous byte range in the frame; just measure it and
	 * copy it verbatim, the same way RSN/Nonce are saved above.
	 */
	ie = bcm_find_tlv_ext(body, body_len, DOT11_MNG_ID_EXT_ID, KDE_EXTID_MNG_ID);
	if (ie != NULL) {
		uint kde_tot_len = 0u;

		if (bcm_tlv_dot11_frag_tot_data_len(body, body_len, DOT11_MNG_KEY_DELIVERY_ID,
			&kde_tot_len, NULL) == BCME_OK && kde_tot_len > 0) {
			wlc_scb_kde_ie_free(wlc, scb);
			scb->kde_ie = (bcm_tlv_t *)MALLOC(wlc->osh, kde_tot_len);
			if (scb->kde_ie == NULL) {
				ret = BCME_NOMEM;
				err_at = 3u;
				goto done;
			}
			/* Save KDE IE (Tag 255 + any Tag 242 fragments) verbatim;
			 * included in the firmware-generated assoc response.
			 */
			if (memcpy_s(scb->kde_ie, kde_tot_len, ie, kde_tot_len) != BCME_OK) {
				ret = BCME_ERROR;
				err_at = 6u;
				goto done;
			}
			scb->kde_ie_len = (uint16)kde_tot_len;
		}
	}

done:
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d: %s err %d err_at %u\n", wlc->pub->unit, __FUNCTION__,
			ret, err_at));
		/* Free any IEs that were successfully allocated before the
		 * failing allocation, so the caller does not see a partial set.
		 */
		wlc_scb_rsn_ie_free(wlc, scb);
		wlc_scb_nonce_ie_free(wlc, scb);
		wlc_scb_kde_ie_free(wlc, scb);
	}
	return ret;
} /* wlc_epp_update_assoc_resp_ies */

static uint
wlc_epp_calc_kde_ie(void *ctx, wlc_iem_calc_data_t *data)
{
	uint16 ie_len = 0;
	wlc_iem_ft_cbparm_t *ftcbparm = data->cbparm->ft;
	struct scb *scb = ftcbparm->assocresp.scb;

	BCM_REFERENCE(ctx);
	if ((scb == NULL) ||
	    (scb->auth_alg != DOT11_AUTH_EPPKE &&
#ifdef WL_IEEE8021X_AUTH
	     scb->auth_alg != DOT11_AUTH_IEEE8021X &&
#endif /* WL_IEEE8021X_AUTH */
	     TRUE) || !scb->kde_ie) {
		return 0;
	}
	/*
	 * For MLO, KDE IE is mirrored from MAP to every affiliated AAP via
	 * wlc_mlo_epp_sync_assoc_resp_ies, so every per-link SCB has the same
	 * KDE.  Include it in the local body on whichever link is building it;
	 * the MAP merger will keep it in the outer (reporting-link) body and
	 * suppress duplicates in non-reporting per-STA profiles via the standard
	 * inheritance logic (wlc_iem_mlo_perlink_tag).
	 */
	ie_len = scb->kde_ie_len;
	return ie_len;
} /* wlc_epp_calc_kde_ie */

static int
wlc_epp_build_kde_ie(void *ctx, wlc_iem_build_data_t *data)
{
	wlc_epp_info_t *epp = ctx;
	wlc_info_t *wlc = epp->wlc;
	wlc_iem_ft_cbparm_t *ftcbparm = data->cbparm->ft;
	struct scb *scb = ftcbparm->assocresp.scb;
	bcm_tlv_t *kde_ie = (bcm_tlv_t *)data->buf;
	int err = BCME_OK;

	if ((scb == NULL) ||
#ifdef WL_EPP
		!SCB_IS_ENC_ASSOC(scb) ||
#endif /* WL_EPP */
		!scb->kde_ie) {
		goto done;
	}

	err = memcpy_s(kde_ie, data->buf_len, scb->kde_ie, scb->kde_ie_len);
	if (err != BCME_OK) {
		WL_ERROR(("wlc_epp_build_kde_ie() memcpy_s failed err %d\n", err));
		goto done;
	}

	/* For non-MLO SCBs free immediately; MLO SCB's KDE is freed when the
	 * SCB is torn down (or replaced by a future sync) so that the same KDE
	 * remains available to both MAP- and AAP-side local body builders.
	 */
	if (!SCB_MLO_CAP(scb)) {
		wlc_scb_kde_ie_free(wlc, scb);
	}
done:
	return err;
} /* wlc_epp_build_kde_ie */

static uint
wlc_epp_calc_nonce_ie(void *ctx, wlc_iem_calc_data_t *data)
{
	uint16 ie_len = 0;
	wlc_iem_ft_cbparm_t *ftcbparm = data->cbparm->ft;
	struct scb *scb = ftcbparm->assocresp.scb;

	BCM_REFERENCE(ctx);
	if ((scb != NULL) &&
	    (scb->auth_alg == DOT11_AUTH_EPPKE ||
#ifdef WL_IEEE8021X_AUTH
	     scb->auth_alg == DOT11_AUTH_IEEE8021X ||
#endif /* WL_IEEE8021X_AUTH */
	     FALSE) && scb->nonce_ie) {
		ie_len += scb->nonce_ie->len + TLV_HDR_LEN;
	}

	return ie_len;
} /* wlc_epp_calc_nonce_ie */

static int
wlc_epp_build_nonce_ie(void *ctx, wlc_iem_build_data_t *data)
{
	wlc_epp_info_t *epp = ctx;
	wlc_info_t *wlc = epp->wlc;
	wlc_iem_ft_cbparm_t *ftcbparm = data->cbparm->ft;
	struct scb *scb = ftcbparm->assocresp.scb;
	bcm_tlv_t *nonce_ie = (bcm_tlv_t *)data->buf;

	if ((scb != NULL) &&
	    (scb->auth_alg == DOT11_AUTH_EPPKE ||
#ifdef WL_IEEE8021X_AUTH
	     scb->auth_alg == DOT11_AUTH_IEEE8021X ||
#endif /* WL_IEEE8021X_AUTH */
	     FALSE) && scb->nonce_ie) {
		bcopy(scb->nonce_ie, nonce_ie, scb->nonce_ie->len + TLV_HDR_LEN);
		/* For MLO scb, it will be used at the time of merging the assoc response */
		if (!SCB_MLO_CAP(scb)) {
			wlc_scb_nonce_ie_free(wlc, scb);
		}
	}

	return BCME_OK;
} /* wlc_epp_build_nonce_ie */

/* ===== Module Attach ===== */

wlc_epp_info_t*
BCMATTACHFN(wlc_epp_attach)(wlc_info_t *wlc)
{
	wlc_epp_info_t *epp = NULL;
	int ret;
	uint16 assoc_req_fstbmp = FT2BMP(FC_ASSOC_REQ) | FT2BMP(FC_REASSOC_REQ);
	uint16 assoc_resp_fstbmp = FT2BMP(FC_ASSOC_RESP) | FT2BMP(FC_REASSOC_RESP);

	/* Allocate module structure */
	epp = MALLOCZ(wlc->osh, sizeof(*epp));
	if (epp == NULL) {
		WL_ERROR(("EPP wl%d: %s: out of mem, malloced %u bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	epp->wlc = wlc;

	/* Register IOVARs */
	ret = wlc_module_register(wlc->pub, epp_iovars, "epp", epp,
		epp_doiovar, NULL, NULL, NULL);
	if (ret != BCME_OK) {
		WL_ERROR(("EPP wl%d: %s: wlc_module_register failed %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

	/* Reserve per-BSS configuration cubby */
	if (wlc_bsscfg_cubby_reserve(wlc, sizeof(epp_bsscfg_cubby_t), 0,
		&epp->bsscfg_h, NULL, NULL, epp_bsscfg_deinit, NULL, epp)) {
			WL_ERROR(("EPP wl%d: %s: wlc_bsscfg_cubby_reserve failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* Reserve per-STA cubby for EPP capability tracking */
	if (wlc_scb_cubby_reserve(wlc, 0, sizeof(scb_epp_t), NULL,
		&epp->scb_sec_h, NULL, epp_scb_deinit, epp_scb_dump, epp)) {
			WL_ERROR(("EPP wl%d: %s: wlc_scb_cubby_reserve failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* Parse RSNXE in (Re)Association Request to extract STA EPP capabilities */
	ret = wlc_iem_add_parse_fn_mft(wlc->iemi, assoc_req_fstbmp, DOT11_MNG_RSNXE_ID,
		epp_parse_rsnxe_assoc_req, epp);
	if (ret != BCME_OK) {
		WL_ERROR(("EPP wl%d: %s: wlc_iem_add_parse_fn_mft (RSNXE/assocreq) failed %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}

	/* Register Key Delivery Extended Element calc+build for (Re)Assoc Response.
	 * IEM uses the combined tag (DOT11_MNG_ID_EXT_ID + ExtID) for extended elements.
	 */
	ret = wlc_iem_add_build_fn_mft(wlc->iemi, assoc_resp_fstbmp,
		DOT11_MNG_KEY_DELIVERY_ID,
		wlc_epp_calc_kde_ie, wlc_epp_build_kde_ie, epp);
	if (ret != BCME_OK) {
		WL_ERROR(("EPP wl%d: %s: wlc_iem_add_build_fn_mft (KDE/assocresp) failed %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}
	ret = wlc_iem_add_build_fn_mft(wlc->iemi, assoc_resp_fstbmp,
		DOT11_MNG_FILS_NONCE,
		wlc_epp_calc_nonce_ie, wlc_epp_build_nonce_ie, epp);
	if (ret != BCME_OK) {
		WL_ERROR(("EPP wl%d: %s: wlc_iem_add_build_fn_mft (NONCE/assocresp) failed %d\n",
			wlc->pub->unit, __FUNCTION__, ret));
		goto fail;
	}
/* Global capability flag: firmware supports EPP */
	wlc->pub->cmn->_epp = TRUE;
	return epp;

fail:
	MODULE_DETACH(epp, wlc_epp_detach);
	return NULL;
} /* wlc_epp_attach */

/* ===== Module Detach ===== */

void
wlc_epp_detach(wlc_epp_info_t *epp)
{
	if (epp == NULL) {
		return;
	}

	/* Unregister IOVARs (optional - driver handles module cleanup) */
	wlc_module_unregister(epp->wlc->pub, "epp", epp);

	/* Free module structure */
	MFREE(epp->wlc->osh, epp, sizeof(wlc_epp_info_t));
} /* wlc_epp_detach */
#endif /* WL_EPP */
