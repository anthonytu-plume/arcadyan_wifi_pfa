/*
 * wlc_wpapsk.c -- idsup & idauth common routines.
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
 * $Id: wlc_wpapsk.c 879349 2026-09-21 08:19:32Z $
 */

#include <typedefs.h>
#include <osl.h>
#include <bcmdefs.h>
#include <wlc_keymgmt.h>
#include <wlc_pub.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#if defined(WLFBT)
#include <wlc_wpa.h>
#include <wlc_assoc.h>
#include <wlc_fbt.h>
#endif

#include <typedefs.h>
#include <wlioctl.h>
#include <eapol.h>
#include <eap.h>
#include <bcmwpa.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <eapol.h>
#include "wlc_sup.h"
#include "wlc_wpa.h"
#include <wlc_iocv.h>

#if defined(WLFBT)
bool
wlc_wpapsk_start(wlc_info_t *wlc, wpapsk_t *wpa, uint8 *sup_ies, uint sup_ies_len,
	uint8 *auth_ies, uint auth_ies_len)
{
	uchar *auth_wpaie, *sup_wpaie;
	wpa_suite_t *cipher_suite;
	bool wep_ok = FALSE;
	bool ret = TRUE;

	/* get STA's WPA IE */
	if (bcmwpa_is_rsn_auth(wpa->WPA_auth)) {
		sup_wpaie = (uchar *)bcm_find_tlv(sup_ies, sup_ies_len, DOT11_MNG_RSN_ID);
		if (sup_wpaie == NULL) {
			WL_WSEC(("wl%d: wlc_wpapsk_start: STA RSN IE not found in association"
				" request\n", wlc->pub->unit));
			return FALSE;
		}
	} else {
		sup_wpaie = (uchar *)bcm_find_wpaie(sup_ies, sup_ies_len);
		if (sup_wpaie == NULL) {
			WL_WSEC(("wl%d: wlc_wpapsk_start: STA WPA IE not found in sup_ies\n",
				wlc->pub->unit));
			return FALSE;
		}
	}

	/* get AP's WPA IE */
	if (bcmwpa_is_rsn_auth(wpa->WPA_auth)) {
		auth_wpaie = (uchar *)bcm_find_tlv(auth_ies, auth_ies_len, DOT11_MNG_RSN_ID);
		if (auth_wpaie == NULL) {
			WL_WSEC(("wl%d: wlc_wpapsk_start: AP RSN IE not found in auth_ies\n",
			         wlc->pub->unit));
			return FALSE;
		}
	} else {
		auth_wpaie = (uchar *)bcm_find_wpaie(auth_ies, auth_ies_len);
		if (auth_wpaie == NULL) {
			WL_WSEC(("wl%d:  wlc_wpapsk_start: AP WPA IE not found in probe response\n",
				wlc->pub->unit));
			return FALSE;
		}
	}

	/* initialize with default ciphers */
	wpa->ucipher = CRYPTO_ALGO_TKIP;
	wpa->mcipher = CRYPTO_ALGO_TKIP;
	if (bcmwpa_is_rsn_auth(wpa->WPA_auth)) {
		wpa->ucipher = CRYPTO_ALGO_AES_CCM;
		wpa->mcipher = CRYPTO_ALGO_AES_CCM;
	}

	/* get ciphers from STA's WPA IE if it's long enough */
	if (bcmwpa_is_rsn_auth(wpa->WPA_auth)) {
		bcm_tlv_t *wpa2ie;
		wpa_suite_mcast_t *mcast;
		wpa_suite_ucast_t *ucast_suites;

		wpa2ie = (bcm_tlv_t *)sup_wpaie;
		mcast = (wpa_suite_mcast_t *)&wpa2ie->data[WPA2_VERSION_LEN];
		ucast_suites = (wpa_suite_ucast_t *)&mcast[1];
		cipher_suite = ucast_suites->list;
		if (!wpa2_cipher(cipher_suite, &wpa->ucipher, wep_ok)) {
			WL_WSEC(("wl%d: wlc_wpapsk_start: unexpected unicast cipher"
			         " %02x:%02x:%02x:%02x\n",
			         wlc->pub->unit, cipher_suite->oui[0],
			         cipher_suite->oui[1], cipher_suite->oui[2],
			         cipher_suite->type));
			return FALSE;
		}
	} else
	if (sup_wpaie[1] + TLV_HDR_LEN > WPA_IE_FIXED_LEN + WPA_SUITE_LEN) {
		wpa_suite_ucast_t *ucast_suites;

		/* room for ucast cipher, so use that */
		ucast_suites = (wpa_suite_ucast_t *)
			((uint8 *)sup_wpaie + WPA_IE_FIXED_LEN + WPA_SUITE_LEN);
		cipher_suite = ucast_suites->list;
		if (!wpa_cipher(cipher_suite, &wpa->ucipher, wep_ok)) {
			WL_WSEC(("wl%d: wlc_wpapsk_start: unexpected unicast cipher"
			         " %02x:%02x:%02x:%02x\n",
			         wlc->pub->unit, cipher_suite->oui[0],
			         cipher_suite->oui[1], cipher_suite->oui[2],
			         cipher_suite->type));
			return FALSE;
		}
	}
	if (!wlc_wpa_set_ucipher(wpa, wpa->ucipher, wep_ok)) {
		return FALSE;
	}

	if (bcmwpa_is_rsn_auth(wpa->WPA_auth)) {
		bcm_tlv_t *wpa2ie;

		wpa2ie = (bcm_tlv_t *)sup_wpaie;
		cipher_suite = (wpa_suite_t *)&wpa2ie->data[WPA2_VERSION_LEN];
		wep_ok = TRUE;
		if (!wpa2_cipher(cipher_suite, &wpa->mcipher, wep_ok)) {
			WL_WSEC(("wl%d: wlc_wpapsk_start: unexpected multicast cipher"
			         " %02x:%02x:%02x:%02x\n",
			         wlc->pub->unit, cipher_suite->oui[0],
			         cipher_suite->oui[1], cipher_suite->oui[2],
			         cipher_suite->type));
			return FALSE;
		}
	} else
	if (sup_wpaie[1] + TLV_HDR_LEN >= WPA_IE_FIXED_LEN + WPA_SUITE_LEN) {
		/* room for a mcast cipher, so use that */
		cipher_suite = (wpa_suite_t *)(sup_wpaie + WPA_IE_FIXED_LEN);
		wep_ok = TRUE;

		if (!wpa_cipher(cipher_suite, &wpa->mcipher, wep_ok)) {
			WL_WSEC(("wl%d: wlc_wpapsk_start: unexpected multicast cipher"
			         " %02x:%02x:%02x:%02x\n",
			         wlc->pub->unit, cipher_suite->oui[0],
			         cipher_suite->oui[1], cipher_suite->oui[2],
			         cipher_suite->type));
			return FALSE;
		}
	}

	/* Save copy of AP's WPA IE */
	wpa->auth_wpaie_len = (uint16) (auth_wpaie[1] + TLV_HDR_LEN);
	wpa->auth_wpaie = (uchar *) MALLOC(wlc->osh, wpa->auth_wpaie_len);
	if (!wpa->auth_wpaie) {
		WL_ERROR(("wl%d: %s: out of memory, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		return FALSE;
	}
	bcopy(auth_wpaie, wpa->auth_wpaie, wpa->auth_wpaie_len);

	/* Save copy of STA's WPA IE */
	wpa->sup_wpaie_len = (uint16) (sup_wpaie[1] + TLV_HDR_LEN);
	wpa->sup_wpaie = (uchar *) MALLOC(wlc->osh, wpa->sup_wpaie_len);
	if (!wpa->sup_wpaie) {
		WL_ERROR(("wl%d: %s: out of memory, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		return FALSE;
	}
	bcopy(sup_wpaie, wpa->sup_wpaie, wpa->sup_wpaie_len);

	return ret;
}

/* setup cipher info in supplicant stucture */
bool
wlc_wpa_set_ucipher(wpapsk_t *wpa, ushort ucipher, bool wep_ok)
{
	BCM_REFERENCE(wep_ok);

	/* update sta supplicant info */
	switch (ucipher) {
	case CRYPTO_ALGO_AES_CCM:
		wpa->ptk_len = AES_PTK_LEN;
		wpa->tk_len = AES_TK_LEN;
		wpa->desc = WPA_KEY_DESC_V2;
		break;
	case CRYPTO_ALGO_TKIP:
		wpa->ptk_len = TKIP_PTK_LEN;
		wpa->tk_len = TKIP_TK_LEN;
		wpa->desc = WPA_KEY_DESC_V1;
		break;
	case CRYPTO_ALGO_AES_GCM:
		wpa->ptk_len = AES_GCM_PTK_LEN;
		wpa->tk_len = AES_GCM_TK_LEN;
		wpa->desc = WPA_KEY_DESC_V2;
		break;
	case CRYPTO_ALGO_AES_GCM256:
		wpa->ptk_len = AES_GCM256_PTK_LEN;
		wpa->tk_len = AES_GCM256_TK_LEN;
		wpa->desc = WPA_KEY_DESC_V2;
		break;

	default:
		WL_WSEC(("wlc_wpa_set_ucipher: unexpected unicast cipher (%d)\n",
			(int)ucipher));
		return FALSE;
	}
	return TRUE;
}
#endif

#if defined(WLFBT)
/** Look for AP's and STA's IE list in probe response and assoc req */
void
wlc_find_sup_auth_ies(wlc_sup_info_t *sup_info, wlc_bsscfg_t *cfg, uint8 **sup_ies,
	uint *sup_ies_len, uint8 **auth_ies, uint *auth_ies_len)
{
	wlc_assoc_t *as = cfg->assoc;
	wlc_bss_info_t *current_bss = cfg->current_bss;

	BCM_REFERENCE(sup_info);

	if ((current_bss->bcn_prb == NULL) ||
	    (current_bss->bcn_prb_len <= sizeof(struct dot11_bcn_prb))) {
		*auth_ies = NULL;
		*auth_ies_len = 0;
	} else {
		*auth_ies = (uint8 *)&current_bss->bcn_prb[1];
		*auth_ies_len = current_bss->bcn_prb_len - sizeof(struct dot11_bcn_prb);
	}

	if ((as->req == NULL) || as->req_len == 0) {
		*sup_ies = NULL;
		*sup_ies_len = 0;
	} else {

		*sup_ies = (uint8 *)&as->req[1];	/* position past hdr */
		*sup_ies_len = as->req_len;

		/* If this was a re-assoc, there's another ether addr to skip */
		if (as->req_is_reassoc) {
			*sup_ies_len -= ETHER_ADDR_LEN;
			*sup_ies += ETHER_ADDR_LEN;
		}
		*sup_ies_len -= sizeof(struct dot11_assoc_req);
	}
}

int
wlc_set_pmk(wlc_info_t *wlc, wpapsk_info_t *info, wpapsk_t *wpa,
	struct wlc_bsscfg *cfg, wsec_pmk_t *pmk, bool assoc)
{
	/* Zero length means forget what's there now */
	if (pmk->key_len == 0)
		return BCME_OK;

	info->pmk_len = 0;
	info->psk_len = 0;

#if defined(WLFBT)
	/* A key that needs hashing has to wait until we see the SSID */
	if (pmk->flags & WSEC_PASSPHRASE) {
		WL_WSEC(("wl%d: %s: saving raw PSK\n",
		         wlc->pub->unit, __FUNCTION__));

		if (pmk->key_len == WSEC_MAX_PSK_LEN) {
			info->psk_len = 0;
			/* this size must be legible hex and need not wait */
			if (wlc_wpa_cobble_pmk(info, (char *)pmk->key, pmk->key_len,
				NULL, 0) < 0) {
				return BCME_ERROR;
			} else {
				if (bcmwpa_includes_rsn_auth(wpa->WPA_auth) && assoc) {
					int ret = BCME_OK;
#ifdef WLFBT
					if (BSSCFG_IS_FBT(cfg) && (ret == BCME_OK) &&
						(cfg->WPA_auth & WPA2_AUTH_FT))
						wlc_fbt_calc_fbt_ptk(wlc->fbt, cfg);
#endif
					if (ret != BCME_OK)
						/* coverity[dead_error_line] (CID 12223) */
						return ret;
				}
				return BCME_OK;
			}
		} else if ((pmk->key_len >= WSEC_MIN_PSK_LEN) &&
		    (pmk->key_len < WSEC_MAX_PSK_LEN)) {
			bcopy((char*)pmk->key, info->psk, pmk->key_len);
			info->psk_len = pmk->key_len;
			return BCME_OK;
		}
		return BCME_ERROR;
	}
#endif

	/* If it's not a passphrase it must be a proper PMK */
	if (pmk->key_len > TKIP_KEY_SIZE) {
		WL_WSEC(("wl%d: %s: unexpected key size (%d)\n",
		         wlc->pub->unit, __FUNCTION__, pmk->key_len));
		return BCME_BADARG;
	}

	bcopy((char*)pmk->key, info->pmk, pmk->key_len);
	info->psk_len = 0;
	info->pmk_len = pmk->key_len;

#ifdef WLFBT
	if (BSSCFG_IS_FBT(cfg) && (cfg->WPA_auth & WPA2_AUTH_FT))
		wlc_fbt_calc_fbt_ptk(wlc->fbt, cfg);
#endif

	return BCME_OK;
}

void
wlc_wpapsk_free(wlc_info_t *wlc, wpapsk_t *wpa)
{
	/* Toss IEs if there are any */
	if (wpa) {
		if (wpa->auth_wpaie != NULL)
			MFREE(wlc->osh, wpa->auth_wpaie, wpa->auth_wpaie_len);
		if (wpa->sup_wpaie != NULL)
			MFREE(wlc->osh, wpa->sup_wpaie, wpa->sup_wpaie_len);
		bzero(wpa, sizeof(wpapsk_t));
	}
}

/* Make a PMK from a pre-shared key */
/* Return 0 when pmk calculation is done and 1 when pmk calculation is in progress.
 * Return -1 when any error happens.
 */
int
wlc_wpa_cobble_pmk(wpapsk_info_t *info, char *psk, size_t psk_len, uchar *ssid, uint ssid_len)
{
	uchar in_key[DOT11_MAX_KEY_SIZE*2];

	/* There must be a PSK of at least 8 characters and no more than 64
	 * characters.  If it's 64 characters, they must all be legible hex.
	 * (It could be 66 characters if the first are the hex radix.)
	 */
	if ((psk == NULL) || (psk_len < WPA_MIN_PSK_LEN)) {
		WL_WSEC(("wl%d: wlc_wpa_cobble_pmk: insufficient key material for PSK\n",
			info->wlc->pub->unit));
		return -1;
	}
	/* check for hex radix if long enough for one */
	if ((psk_len ==  WSEC_MAX_PSK_LEN + 2) && (psk[0] == '0') &&
	    ((psk[1] == 'x') || (psk[1] == 'X'))) {
		psk += 2;
		psk_len -= 2;
	}

	/* If it's the right size for a hex PSK, check that it is
	 * really all ASCII hex characters.
	 */
	if (psk_len == WSEC_MAX_PSK_LEN) {
		char hex[] = "XX";
		int i = 0;

		do {
			hex[0] = *psk++;
			hex[1] = *psk++;
			if (!bcm_isxdigit(hex[0]) || !bcm_isxdigit(hex[1])) {
				WL_WSEC(("wl%d: wlc_wpa_cobble_pmk: numeric PSK is not 256-bit hex"
					" number\n", info->wlc->pub->unit));
				return -1;
			}
			/* okay so far; make this piece a number */
			in_key[i] = (uint8) bcm_strtoul(hex, NULL, 16);
		} while (++i < DOT11_MAX_KEY_SIZE);
		bcopy(in_key, info->pmk, sizeof(info->pmk));

	} else if (psk_len < WSEC_MAX_PSK_LEN) {

		/* Make certain the PSK string is NULL-terminated */
		psk[psk_len] = '\0';

		/* It's something that needs hashing */

		if (init_passhash(&info->passhash_states, psk, (int)psk_len, ssid, ssid_len))
			return -1;

		worklet_schedule(info->passhash_worklet);
		return 1;
	} else {
		WL_WSEC(("wl%d: wlc_wpa_cobble_pmk: illegal PSK length (%u)\n",
		         info->wlc->pub->unit, (uint)psk_len));
		return -1;
	}
	info->pmk_len = PMK_LEN;
	return 0;
}

/* plumb the pairwise key */
void
wlc_wpa_plumb_tk(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint8 *tk, uint32 tk_len,
	uint32 cipher, struct ether_addr *ea)
{
	wl_wsec_key_t *key;
// #if defined(BCMINTSUP) || defined(BCMAUTH_PSK)
	int err;
// #endif

	if (!(key = MALLOC(wlc->osh, sizeof(wl_wsec_key_t)))) {
		WL_ERROR(("wl%d: %s: out of memory, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__,  MALLOCED(wlc->osh)));
		return;
	}

	WL_WSEC(("wlc_wpa_plumb_tk\n"));

	bzero(key, sizeof(wl_wsec_key_t));
	key->len = tk_len;
	bcopy(tk, key->data, key->len);
	bcopy(ea, &key->ea, ETHER_ADDR_LEN);
	/* NB: wlc_insert_key() will re-infer key.algo from key_len */
	key->algo = cipher;
	key->flags = WL_PRIMARY_KEY;
#if !defined(WLFBT)
	PLUMB_TK(key, bsscfg);
#else
	err = wlc_iovar_op(wlc, "wsec_key", NULL, 0, key, sizeof(wl_wsec_key_t),
	                   IOV_SET, bsscfg->wlcif);
	if (err) {
		WL_ERROR(("wl%d: ERROR %d calling wlc_iovar_op with iovar \"wsec_key\"\n",
		          wlc->pub->unit, err));
	}
#endif
	MFREE(wlc->osh, key, sizeof(wl_wsec_key_t));
	return;
}

/* plumb the group key */
uint32
wlc_wpa_plumb_gtk(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, uint8 *gtk, uint32 gtk_len,
	uint32 key_index, uint32 cipher, uint8 *rsc, bool primary_key)
{
	wl_wsec_key_t *key;
	uint32 ret_index;

	WL_WSEC(("wlc_wpa_plumb_gtk\n"));

	if (!(key = MALLOC(wlc->osh, sizeof(wl_wsec_key_t)))) {
		WL_ERROR(("wl%d: %s: out of memory, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__,  MALLOCED(wlc->osh)));
		return (uint32)(-1);
	}

	bzero(key, sizeof(wl_wsec_key_t));
	key->index = key_index;
	/* NB: wlc_insert_key() will re-infer key->algo from key_len */
	key->algo = cipher;
	key->len = MIN(gtk_len, sizeof(key->data));
	bcopy(gtk, key->data, key->len);

	if (primary_key)
		key->flags |= WL_PRIMARY_KEY;

	/* Extract the Key RSC in an Endian independent format */
	key->iv_initialized = 1;
	if (rsc != NULL) {
		/* Extract the Key RSC in an Endian independent format */
		key->rxiv.lo = (((rsc[1] << 8) & 0xFF00) |
			(rsc[0] & 0x00FF));
		key->rxiv.hi = (((rsc[5] << 24) & 0xFF000000) |
			((rsc[4] << 16) & 0x00FF0000) |
			((rsc[3] << 8) & 0x0000FF00) |
			((rsc[2]) & 0x000000FF));
	} else {
		wlc_key_t *wlc_key;
		wlc_key_info_t wlc_key_info;
		uint8 seq[DOT11_WPA_KEY_RSC_LEN];
		uint seq_len = 0;

		wlc_key = wlc_keymgmt_get_bss_tx_key(wlc->keymgmt, bsscfg, &wlc_key_info,
				WLC_KEY_FLAG_TX);
		ASSERT(wlc_key != NULL);
		seq_len = wlc_key_get_seq(wlc_key, seq, sizeof(seq), wlc_key_info.key_id, TRUE);
		if (seq_len > (sizeof(key->rxiv.lo) + sizeof(key->rxiv.hi))) {
			key->rxiv.lo = ltoh16_ua(seq);
			key->rxiv.hi = ltoh32_ua(seq+sizeof(uint16));
		} else {
			key->iv_initialized = 0;
		}
	}

	WL_WSEC(("wl%d: wlc_wpa_plumb_gtk: Group Key is stored as Low :0x%x,"
	         " High: 0x%x\n", wlc->pub->unit, key->rxiv.lo, key->rxiv.hi));

	// (void)PLUMB_GTK(key, bsscfg);
	ret_index = key->index;
	MFREE(wlc->osh, key, sizeof(wl_wsec_key_t));
	return ret_index;
}
#endif
