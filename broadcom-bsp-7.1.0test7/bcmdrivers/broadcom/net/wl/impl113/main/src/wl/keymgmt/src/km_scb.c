/*
 * Key Management Module Implementation - scb support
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
 * $Id: km_scb.c 879538 2026-09-24 15:48:07Z $
 */

#include "km_pvt.h"
/* internal interface */
#include <wlc_ratelinkmem.h>
#include <sha2.h>
#include <bcmstdlib_s.h>

static void
km_scb_update_key(keymgmt_t *km, wlc_key_index_t key_idx,
	scb_t *scb, bool multi_band, wlc_key_info_t *key_info)
{
	wlc_key_t *key;
	wlc_key_info_t tmp_ki;

	KM_DBG_ASSERT(scb != NULL);

	KM_TRACE(("wl%d: %s: scb %p enter\n",  KM_UNIT(km), __FUNCTION__, scb));

	if (key_info == NULL)
		key_info = &tmp_ki;

	key = km->keys[key_idx].key;
	wlc_key_get_info(key, key_info);
	if (multi_band)
		key_info->flags |= WLC_KEY_FLAG_MULTI_BAND;
	else
		key_info->flags &= ~WLC_KEY_FLAG_MULTI_BAND;

	km_key_set_flags(key, key_info->flags);
	km->keys[key_idx].u.scb = scb;
}

static void
km_scb_cleanup(keymgmt_t *km, scb_t *scb)
{
	km_scb_t *scb_km;
	scb_t *other_scb;
	wlc_key_id_t key_id;
	KM_LOG_DECL(char eabuf[ETHER_ADDR_STR_LEN]);

	KM_LOG(("wl%d: %s: scb@%p %s enter\n",  KM_UNIT(km), __FUNCTION__,
		scb, bcm_ether_ntoa(&scb->ea, eabuf)));

	/* ignore internal scb */
	if (SCB_INTERNAL(scb))
		goto done;

	(void)key_id;

	/* check for scb in other band with the same address. If it is present,
	 * do not destroy keys, as they are shared. Also update the scb
	 * reference in km_pvt_key to other scb to keep it valid.
	 */
	other_scb = NULL;
	if (!KM_ADDR_IS_BCMC(&scb->ea) && !IS_SINGLEBAND(km->wlc)) {
		enum wlc_bandunit bandunit;
		FOREACH_WLC_BAND(km->wlc, bandunit) {
			if (bandunit == scb->bandunit) {
				continue; /* search only other bands */
			}
			other_scb = wlc_scbfindband(km->wlc, SCB_BSSCFG(scb), &scb->ea, bandunit);
			if (other_scb != NULL) {
				break;
			}
		}
	}

	scb_km = KM_SCB(km, scb);

	if (!other_scb)
		km_bsscfg_reset_sta_info(km, SCB_BSSCFG(scb), NULL);

	if (scb_km->key_idx != WLC_KEY_INDEX_INVALID) {
		if (!other_scb) {
			km_free_key_block(km, WLC_KEY_FLAG_NONE, &scb_km->key_idx, 1);
			KM_DBG_ASSERT(scb_km->key_idx == WLC_KEY_INDEX_INVALID);
		} else {
			km_scb_update_key(km, scb_km->key_idx, other_scb, FALSE, NULL);
			scb_km->key_idx = WLC_KEY_INDEX_INVALID;
		}
	}

	km_scb_amt_release(km, scb);

done:
	KM_LOG(("wl%d: %s: exit\n",  KM_UNIT(km), __FUNCTION__));
}

static int
km_scb_init_internal(keymgmt_t *km, scb_t *scb)
{
	int err = BCME_OK;
	km_scb_t *scb_km;
	wlc_key_flags_t alloc_flags;
	size_t num_keys;
	wlc_key_index_t key_idx_arr[2*WLC_KEYMGMT_NUM_STA_GROUP_KEYS + 1];
	size_t key_idx_arr_pos = 0;
	wlc_key_index_t key_idx;
	wlc_key_t *key;
	wlc_key_info_t key_info;
	km_pvt_key_t *km_pvt_key;
	bool swkeys = FALSE;
	scb_t *other_scb;
	km_scb_t *other_scb_km = NULL;
	bool multi_band = FALSE;
	km_flags_t km_flags;
	wlc_key_id_t key_id;
	wlc_bsscfg_t *bsscfg;
	km_amt_idx_t amt_idx;
	bool is_mlo_scb = FALSE;

	STATIC_ASSERT(WLC_KEYMGMT_NUM_STA_GROUP_KEYS == 2);

	KM_LOG(("wl%d: %s: scb@%p "MACF" enter\n",  KM_UNIT(km), __FUNCTION__,
		scb, ETHER_TO_MACF(scb->ea)));

	/* ignore internal scb */
	if (SCB_INTERNAL(scb)) {
		goto done;
	}

	(void)key_id;

	scb_km = KM_SCB(km, scb);
	bsscfg = SCB_BSSCFG(scb);
	KM_DBG_ASSERT(bsscfg != NULL);

	/* if scb exists in another band for the same bsscfg and address, use the key
	 * indicies allocated for it
	 */
	other_scb = NULL;
	if (!KM_ADDR_IS_BCMC(&scb->ea) && !IS_SINGLEBAND(km->wlc)) {
		enum wlc_bandunit bandunit;
		FOREACH_WLC_BAND(km->wlc, bandunit) {
			if (bandunit == scb->bandunit) {
				continue; /* search only other bands */
			}
			other_scb = wlc_scbfindband(km->wlc, bsscfg, &scb->ea, bandunit);
			if (other_scb != NULL) {
				break;
			}
		}
	}

	if (other_scb) {
		other_scb_km = KM_SCB(km, other_scb);
		multi_band = TRUE;
		*scb_km = *other_scb_km;

		/* If keys have not been allocated, allocate them now. If keys are present
		 * mark them as multi-band
		 */
		if (scb_km->key_idx != WLC_KEY_INDEX_INVALID) {
			key_idx = scb_km->key_idx;

			km_scb_update_key(km, key_idx, scb, TRUE, &key_info);
			km_bsscfg_reset_sta_info(km, bsscfg, &key_info);

			goto done;
		}
	}

	swkeys = km_bsscfg_swkeys(km, bsscfg);

	alloc_flags = WLC_KEY_FLAG_NONE;
	num_keys = 1;	/* only pairwise key, by default */

	scb_km->key_idx = WLC_KEY_INDEX_INVALID;
	scb_km->amt_idx = KM_HW_AMT_IDX_INVALID;

	/* if BSS has no security, we can defer the rest since the key idx(s) in
	 * scb are now invalid. Nothing more for bcmc scb's, but the above init
	 * will allow them to be reused.
	 */
	if (KM_ADDR_IS_BCMC(&scb->ea) || !bsscfg->wsec)
		goto done;

	if (BSSCFG_AP(bsscfg))
		alloc_flags |= WLC_KEY_FLAG_AP;

	err = km_alloc_key_block(km, alloc_flags, key_idx_arr, num_keys);
	if (err != BCME_OK)
		goto done;

	/* create the pairwise key */
	key_idx = key_idx_arr[key_idx_arr_pos++];

	memset(&key_info, 0, sizeof(key_info));
	key_info.key_idx = key_idx;
	key_info.addr = scb->ea;
	key_info.flags = alloc_flags | WLC_KEY_FLAG_RX | WLC_KEY_FLAG_TX;
	if (multi_band)
		key_info.flags |= WLC_KEY_FLAG_MULTI_BAND;
	key_info.key_id = WLC_KEY_ID_PAIRWISE;
	err = km_key_create(km, &key_info, &key);
	if (err != BCME_OK) {
		km_free_key_block(km, alloc_flags, key_idx_arr, num_keys);
		goto done;
	}

	scb_km->key_idx = key_idx;

	km_pvt_key = &km->keys[key_idx];
	km_flags = KM_FLAG_TX_KEY | KM_FLAG_SCB_KEY;

#ifdef WL_MLO
	is_mlo_scb = SCB_MLO_CAP(scb);
#endif /* WL_MLO */
	amt_idx = km_hw_amt_find_free_idx(km->hw, is_mlo_scb);
	if (amt_idx == KM_HW_AMT_IDX_INVALID || KM_NOAMT_TESTMODE(km)) {
		swkeys = TRUE;
		scb->no_amt = TRUE;
	} else {
		scb->no_amt = FALSE;
	}

	if (swkeys)
		km_flags |= KM_FLAG_SWONLY_KEY;

	km_init_pvt_key(km, km_pvt_key, CRYPTO_ALGO_NONE, key, km_flags, NULL, scb);
	km_bsscfg_reset_sta_info(km, bsscfg, &key_info);

	/* assign created keys to other scb if applicable */
	if (multi_band) {
		KM_DBG_ASSERT(other_scb_km != NULL);
		*other_scb_km = *scb_km;
	}

done:
	KM_LOG(("wl%d: %s: scb "MACF" exit status %d\n",  KM_UNIT(km), __FUNCTION__,
		ETHER_TO_MACF(scb->ea), err));

	return BCME_OK;
}

/* public interface */
int
km_scb_init(void *ctx, scb_t *scb)
{
	keymgmt_t *km = (keymgmt_t *)ctx;
	km_scb_t *scb_km;
	int err;

	KM_DBG_ASSERT(KM_VALID(km) && scb != NULL);

	KM_TRACE(("wl%d: %s: scb %p enter\n",  KM_UNIT(km), __FUNCTION__, scb));

	scb_km = KM_SCB(km, scb);
	memset(scb_km, 0, sizeof(*scb_km));
	/* When alloc failure for scb, driver may use un-initialize scb cubby in cubby fn_deinit.
	 * This will cause some unexpected handling and trap.
	 * Set flags to indicate that this scb_cubby fn_init is executed.
	 */
	scb_km->flags |= KM_SCB_FLAG_INIT;
	err = km_scb_init_internal(km, scb);
	if (err == BCME_OK) {
		wlc_keymgmt_notify(km, WLC_KEYMGMT_NOTIF_SCB_BSSCFG_CHANGED,
			NULL, scb, NULL, NULL);
		if (SCB_MARKED_DEL(scb))
			err = BCME_NOMEM;
	}
	return err;
}

void
km_scb_deinit(void *ctx,  scb_t *scb)
{
	keymgmt_t *km = (keymgmt_t *)ctx;
	km_scb_t *scb_km;

	KM_DBG_ASSERT(KM_VALID(km) && scb != NULL);
	/* If the KM_SCB_FLAG_INIT is not set. It means that cubby fn_init is not executed.
	 * Driver should not do km_scb_cleanup().
	 */
	KM_TRACE(("wl%d: %s: scb %p enter\n",  KM_UNIT(km), __FUNCTION__, scb));

	scb_km = KM_SCB(km, scb);
	if (scb_km->flags & KM_SCB_FLAG_INIT) {
		scb_km->flags &= ~KM_SCB_FLAG_INIT;
		km_scb_cleanup(km, scb);
	}
}

void
km_scb_reset(keymgmt_t *km, scb_t *scb)
{
	KM_LOG_DECL(char eabuf[ETHER_ADDR_STR_LEN]);

	KM_DBG_ASSERT(KM_VALID(km));
	KM_DBG_ASSERT(scb != NULL);
	KM_LOG(("wl%d: %s: scb %s enter\n",  KM_UNIT(km), __FUNCTION__,
		bcm_ether_ntoa(&scb->ea, eabuf)));

	km_scb_cleanup(km, scb);
	km_scb_init_internal(km, scb);

	KM_LOG(("wl%d: %s: scb %s exit\n",  KM_UNIT(km), __FUNCTION__,
		bcm_ether_ntoa(&scb->ea, eabuf)));
}

wlc_key_t*
wlc_keymgmt_get_scb_key(wlc_keymgmt_t *km, scb_t *scb,
	wlc_key_id_t key_id, wlc_key_flags_t key_flags, wlc_key_info_t *key_info)
{
	km_scb_t *scb_km;
	wlc_key_index_t key_idx;
	km_pvt_key_t *km_pvt_key;
	wlc_key_t *key = NULL;
	wlc_key_info_t key_info_s;

	KM_DBG_ASSERT(KM_VALID(km));
	KM_ASSERT(scb != NULL);

	if (!key_info)
		key_info = &key_info_s;

	if (KM_IGNORED_SCB(scb))
		goto done;

	scb_km = KM_SCB(km, scb);
	if (!(key_flags & WLC_KEY_FLAG_GROUP) &&
		!(key_flags & WLC_KEY_FLAG_IBSS_PEER_GROUP)) { /* pairwise key */
		key_idx = scb_km->key_idx;
		if (!KM_VALID_KEY_IDX(km, key_idx))
			goto done;

		km_pvt_key = &km->keys[key_idx];
		KM_DBG_ASSERT(KM_VALID_KEY(km_pvt_key));

		wlc_key_get_info(km_pvt_key->key, key_info);

		/* scb key will have pairwise key id */
		if (key_id == key_info->key_id) {
			key = km_pvt_key->key;
			goto done;
		}

		/* allow lookup in dynamic 802.1x/wep case irrespective of key id */
		{
			wlc_bsscfg_t *bsscfg = SCB_BSSCFG(scb);
			if (WSEC_WEP_ENABLED(bsscfg->wsec) && (key_id == WLC_KEY_ID_8021X_WEP)) {
				key = km_pvt_key->key;
				goto done;
			}
		}
	}
	else if (KM_BSSCFG_NEED_STA_GROUP_KEYS(km, SCB_BSSCFG(scb)) &&
		(key_flags & WLC_KEY_FLAG_GROUP) && WLC_KEY_ID_IS_DEFAULT(key_id)) {
			key = wlc_keymgmt_get_bss_key(km, SCB_BSSCFG(scb), key_id, key_info);
			goto done;
	}

done:
	/* check for NULL */
	if (!key) {
		key = km->null_key;
		wlc_key_get_info(key, key_info);
	}

	return key;
} /* wlc_keymgmt_get_scb_key */

wlc_key_t*
wlc_keymgmt_get_tx_key(wlc_keymgmt_t *km, scb_t *scb,
	wlc_bsscfg_t *bsscfg, wlc_key_info_t *key_info)
{
	wlc_key_t *key = NULL;

	if (scb) {
		const km_key_cache_t *kc = km->key_cache;
		if (kc && !ether_cmp(&scb->ea, &kc->key_info->addr)) {
			key = kc->key;
			if (key_info) {
				*key_info = *kc->key_info;
			}
			goto done;
		}
		key = wlc_keymgmt_get_scb_key(km, scb, WLC_KEY_ID_PAIRWISE,
			WLC_KEY_FLAG_NONE, key_info);
	} else {
		key = wlc_keymgmt_get_bss_tx_key(km, bsscfg, key_info, WLC_KEY_FLAG_TX);
	}

done:
	/* If a real pairwise key (algo != NONE) is installed but its TX flag is
	 * cleared (SW-only pre-install before M3 Tx), signal this to callers by
	 * returning C NULL with algo = CRYPTO_ALGO_OFF.
	 *
	 * Callers use this signal to:
	 *   - Skip frame encryption (FC.WEP = 0, frame goes out unprotected).
	 *   - Write the null-pairwise-key-equivalent EncryptInfo in
	 *     wlc_tx_fill_link_entry: EncryptAlgo = 0 (no privacy enforcement),
	 *     KeyIdx = INVALID (non-zero, routes to FIFO1).  This is identical
	 *     to the state before any pairwise key is installed.
	 *
	 * The algo guard (algo != NONE) keeps the uninitialized pairwise slot
	 * (algo = NONE, TX flag always set from allocation) on the normal path.
	 * RX decryption is unaffected: the RX path calls wlc_keymgmt_get_scb_key
	 * directly and never passes through this function.
	 */
	if (key && key_info && key_info->algo != CRYPTO_ALGO_NONE &&
	    !(key_info->flags & WLC_KEY_FLAG_TX)) {
		key_info->algo = CRYPTO_ALGO_OFF;
		key = NULL;
	}
	return key;
}

/* M4 Rx on the AP authenticator. If a SW-only pairwise key is pending
 * (installed at M3 Tx with RX/TX deferred), release the gating and promote it
 * to a HW key here, reusing the TK already staged at M3 (PNs are preserved -
 * key data is unchanged). Returns TRUE if it acted, so the caller authorizes
 * the SCB. Returns FALSE when there is no pending SW key (e.g. a rekey, where
 * the M3 SW install is skipped) so hostapd's post-M4 path remains the trigger.
 */
bool
wlc_keymgmt_m4_rx_upgrade(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg, scb_t *scb)
{
	wlc_key_t *key;
	wlc_key_info_t key_info;
	km_pvt_key_t *pvt;

	BCM_REFERENCE(bsscfg);
	KM_DBG_ASSERT(KM_VALID(km));
	if (scb == NULL)
		return FALSE;

	key = wlc_keymgmt_get_scb_key(km, scb, WLC_KEY_ID_PAIRWISE,
		WLC_KEY_FLAG_NONE, &key_info);
	if (key == NULL || key_info.key_idx == WLC_KEY_INDEX_INVALID)
		return FALSE;

	pvt = &km->keys[key_info.key_idx];
	if (!(pvt->flags & KM_FLAG_SWKEY_DEFER))
		return FALSE;

	/* SWONLY must be cleared before km_key_set_flags() fires the KEY_UPDATE
	 * notify so km_needs_hw_key() creates the HW slot. Setting TX both
	 * restores TX use and (being in the notify mask) drives HW key creation.
	 */
	pvt->flags &= ~(KM_FLAG_SWONLY_KEY | KM_FLAG_SWKEY_DEFER);
	km_key_set_flags(key, key_info.flags | WLC_KEY_FLAG_TX);

	KM_ERR(("wl%d: %s: M4 Rx: promoted SW pairwise key to HW for "MACF"\n",
		KM_UNIT(km), __FUNCTION__, ETHER_TO_MACF(key_info.addr)));
	return TRUE;
}

#ifdef BRCMAPIVTW
int
wlc_keymgmt_ivtw_enable(wlc_keymgmt_t *km, scb_t *scb, bool enable)
{
	int err = BCME_OK;
	km_scb_t *scb_km;
	wlc_bsscfg_t *bsscfg;

	KM_DBG_ASSERT(KM_VALID(km));
	if (scb == NULL)
		goto done;

	bsscfg = SCB_BSSCFG(scb);
	KM_DBG_ASSERT(bsscfg != NULL);

	scb_km = KM_SCB(km, scb);
	if (KM_VALID_KEY_IDX(km, scb_km->key_idx))
		err = km_ivtw_enable(km->ivtw, scb_km->key_idx, enable, scb);
	err =  km_bsscfg_ivtw_enable(km, bsscfg, enable);
done:
	return err;
}

void
wlc_keymgmt_set_ivtw_twsize(wlc_keymgmt_t *km, scb_t *scb, uint8 tid, uint16 wsize)
{
	km_scb_t *scb_km;

	KM_DBG_ASSERT(KM_VALID(km));
	if (scb == NULL) {
	        return;
	}
	scb_km = KM_SCB(km, scb);

	if (KM_VALID_KEY_IDX(km, scb_km->key_idx)) {
		km_ivtw_set_twsize(km->ivtw, scb_km->key_idx, tid, wsize);
	}
}
#endif /* BRCMAPIVTW */

void
km_scb_state_upd(keymgmt_t *km, scb_state_upd_data_t *data)
{
	scb_t *scb;
	wlc_bsscfg_t *bsscfg;
	wlc_key_t *key;
	wlc_key_info_t key_info;

	KM_DBG_ASSERT(data != NULL && data->scb != NULL);

	scb = data->scb;
	if (KM_IGNORED_SCB(scb))
		return;

	bsscfg = SCB_BSSCFG(scb);

	/* clear scb key on state update when wpa scb is unauthorized */
	key = wlc_keymgmt_get_scb_key(km, scb, WLC_KEY_ID_PAIRWISE, WLC_KEY_FLAG_NONE, &key_info);
	if ((key_info.algo != CRYPTO_ALGO_OFF) &&
			/*
			 * EPPKE: suppress key-clear only during the pre-association window
			 * (TK is pre-installed before the SCB reaches ASSOCIATED state).
			 * On teardown (oldstate had ASSOCIATED set, meaning we are
			 * transitioning away), the normal key-clear must still run so the
			 * stale TK does not persist in the AMT slot post-disassociation.
			 * IEEE8021X enc_assoc (auth_alg=8): same requirement -- TK is installed
			 * before ASSOC REQ, so do not clear it here. Same pre-association-only
			 * scoping as EPPKE applies: on teardown, the stale TK must still be
			 * cleared, or it persists in the AMT slot across disassociation/roam.
			 */
			!(SCB_IS_EPPKE(scb) && !(data->oldstate & ASSOCIATED)) &&
#ifdef WL_IEEE8021X_AUTH
			!((scb->auth_alg == DOT11_AUTH_IEEE8021X) &&
			  !(data->oldstate & ASSOCIATED)) &&
#endif /* WL_IEEE8021X_AUTH */
			((!bsscfg->BSS && !SCB_AUTHORIZED(scb)) ||
			(bsscfg->BSS && !SCB_WDS(scb) && !SCB_ASSOCIATED(scb)) ||
			(bsscfg->BSS && SCB_WDS(scb) && !SCB_AUTHORIZED(scb))) &&
			(bsscfg->WPA_auth != WPA_AUTH_DISABLED) &&
			(bsscfg->WPA_auth != WPA_AUTH_NONE)) {
		wlc_key_set_data(key, CRYPTO_ALGO_OFF, NULL, 0);
		if (BSSCFG_STA(bsscfg))
			km_bsscfg_reset(km, bsscfg, FALSE);
	}

	/* note: scb amt is released when the scb is reset - even though
	 * it is not needed once the sta is disassociated because the process
	 * of destroying the key clears key data and thus may use the key/amt idx
	 */

#ifdef BRCMAPIVTW
	/* update ivtw for key as necessary */
	{
		int ivtw_mode;
		bool enable = FALSE;

		if (key_info.key_idx == WLC_KEY_INDEX_INVALID ||
			bsscfg->WPA_auth == WPA_AUTH_DISABLED ||
			(bsscfg->BSS && !SCB_ASSOCIATED(scb))) {
			goto upd_ivtw;
		}

		ivtw_mode = km_ivtw_get_mode(km->ivtw);
		if ((ivtw_mode == ON) || (ivtw_mode == AUTO)) {
			enable = TRUE;
		}
#ifdef WLAMPDU_HOSTREORDER
		else if (AMPDU_HOST_REORDER_ENAB(KM_PUB(km))) {
			if (ivtw_mode == OFF)
				(void)km_ivtw_set_mode(km->ivtw, AUTO);
			enable = TRUE;
		}
#endif /* WLAMPDU_HOSTREORDER */

upd_ivtw:
		(void)wlc_keymgmt_ivtw_enable(km, scb, enable);
	}
#endif /* BRCMAPIVTW */
}

km_amt_idx_t
km_scb_amt_alloc(keymgmt_t *km, scb_t *scb)
{
	km_amt_idx_t amt_idx;
	km_scb_t *scb_km;
	wlc_bsscfg_t *bsscfg;
	const struct ether_addr *ea;
	km_amt_attr_t amt_attr;
	bool is_mlo_scb = FALSE;

	KM_DBG_ASSERT(KM_VALID(km) && scb != NULL);

	bsscfg = SCB_BSSCFG(scb);
	KM_DBG_ASSERT(bsscfg != NULL);

	ea = &scb->ea;
	scb_km = KM_SCB(km, scb);
	amt_idx = scb_km->amt_idx;
#ifdef WL_MLO
	is_mlo_scb = SCB_MLO_CAP(scb);
#endif /* WL_MLO */
	BCM_REFERENCE(is_mlo_scb);
	if (amt_idx != KM_HW_AMT_IDX_INVALID) {
		/* if wlc is reinitialized - i.e. s/w state is preserved, but km_hw
		 * is reset, any reservation for this amt index is lost; so restore it
		 */
		km_hw_amt_reserve(km->hw, amt_idx, 1, TRUE);
		goto done;
	}

	/* use bss amt allocation for a sta, if available */
	if (bsscfg->BSS && BSSCFG_STA(bsscfg)) {
		amt_idx = km_bsscfg_get_amt_idx(km, bsscfg);
		if (amt_idx != KM_HW_AMT_IDX_INVALID) {
			scb_km->flags |= KM_SCB_FLAG_OWN_AMT;
			goto upd_amt;
		}
	}

#ifdef ACKSUPR_MAC_FILTER
	/* find key idx from amt table confiured by white list in macfilter module */
	if ((BSSCFG_AP(bsscfg) && WLC_ACKSUPR(km->wlc))) {
		amt_idx = km_hw_amt_alloc_acksupr(km->hw, scb);
		if (amt_idx != KM_HW_AMT_IDX_INVALID) {
			scb_km = KM_SCB(km, scb);
			scb_km->flags |= KM_SCB_FLAG_OWN_AMT;
			scb_km->amt_idx = amt_idx;
			KM_LOG(("wl%d.%d: %s: allocate amt_idx %d for "MACF"\n",
				km->wlc->pub->unit, WLC_BSSCFG_IDX(bsscfg),
				__FUNCTION__, amt_idx, CONST_ETHERP_TO_MACF(ea)));
			goto done;
		}
	}
#endif /* ACKSUPR_MAC_FILTER */

	if (KM_NOAMT_TESTMODE(km) || !SCB_HAS_AMT(scb)) {
		amt_idx = KM_HW_AMT_IDX_INVALID;
		goto done;
	}
	/* reserve and own an amt entry */
	amt_idx = km_hw_amt_alloc(km->hw, ea, is_mlo_scb);
	if (amt_idx == KM_HW_AMT_IDX_INVALID)
		goto done;

	scb_km->flags |= KM_SCB_FLAG_OWN_AMT;

upd_amt:
	/* preserve any valid amt attributes */
	amt_attr = wlc_clear_addrmatch(km->wlc, amt_idx);
	if (!(amt_attr & AMT_ATTR_VALID)) {
		amt_attr = 0;
	}
	amt_attr |= (AMT_ATTR_VALID | AMT_ATTR_A2);
	wlc_set_addrmatch(km->wlc, amt_idx, ea, amt_attr);

	scb_km->amt_idx = amt_idx;

	KM_LOG(("wl%d.%d: %s: reserved amt index %d for addr "MACF"\n",
		KM_UNIT(km), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__,
		amt_idx, CONST_ETHERP_TO_MACF(ea)));

done:
	return amt_idx;
}

void
km_scb_amt_release(keymgmt_t *km, scb_t *scb)
{
	km_scb_t *scb_km;
#ifdef ACKSUPR_MAC_FILTER
	wlc_bsscfg_t *tmp_cfg;
	uint16 idx;
#endif /* ACKSUPR_MAC_FILTER */
	KM_DBG_ASSERT(KM_VALID(km) && scb != NULL);

	scb_km = KM_SCB(km, scb);
	KM_LOG(("wl%d.%d: %s: releasing amt index %d\n",
		KM_UNIT(km), WLC_BSSCFG_IDX(SCB_BSSCFG(scb)), __FUNCTION__, scb_km->amt_idx));

	if (scb_km->amt_idx == KM_HW_AMT_IDX_INVALID)
		goto done;
#ifdef ACKSUPR_MAC_FILTER
	if (WLC_ACKSUPR(km->wlc)) {
		FOREACH_AP(km->wlc, idx, tmp_cfg) {
			if (BSSCFG_ACKSUPR(tmp_cfg) && (wlc_macfltr_addr_match(km->wlc->macfltr,
				tmp_cfg, &scb->ea) == WLC_MACFLTR_ADDR_ALLOW)) {
				km_hw_amt_reserve(km->hw, scb_km->amt_idx, 1, FALSE);
				scb_km->amt_idx = KM_HW_AMT_IDX_INVALID;
				scb_km->flags &= ~KM_SCB_FLAG_OWN_AMT;
				goto done;
			}
		}
	}
#endif /* ACKSUPR_MAC_FILTER */

	/* Notify RateLinkMem of the pending release */
	wlc_ratelinkmem_scb_amt_release(km->wlc, scb, scb_km->amt_idx);

	if (!KM_SCB_OWN_AMT(scb_km)) {
		scb_km->amt_idx = KM_HW_AMT_IDX_INVALID;
		goto done;
	}

	km_hw_amt_release(km->hw, &scb_km->amt_idx);
	scb_km->flags &= ~KM_SCB_FLAG_OWN_AMT;

done:
	KM_DBG_ASSERT(scb_km->amt_idx == KM_HW_AMT_IDX_INVALID);
}

void
km_scb_amt_clear_all(keymgmt_t *km)
{
	struct scb_iter scbiter;
	scb_t *scb;
	km_scb_t *scb_km;

	KM_DBG_ASSERT(KM_VALID(km));

	if (km == NULL || km->wlc == NULL || km->wlc->scbstate == NULL) {
		return;
	}

	FOREACHSCB(km->wlc->scbstate, &scbiter, scb) {
		if (scb == NULL || SCB_BSSCFG(scb) == NULL) {
			continue;
		}

		scb_km = KM_SCB(km, scb);
		if (scb_km != NULL && scb_km->amt_idx != KM_HW_AMT_IDX_INVALID) {
			km_scb_amt_release(km, scb);
		}
	}
}

int wlc_keymgmt_get_scb_amt_idx(wlc_keymgmt_t *km, scb_t *scb)
{
	km_amt_idx_t amt_idx;
	int err;

	KM_ASSERT(KM_VALID(km));

	err = BCME_NOTFOUND;
	if (!scb || (KM_IGNORED_SCB(scb))) {
		goto done;
	}

	if (SCB_MARKED_DEL(scb)) {
		goto done;
	}

	ASSERT((KM_SCB(km, scb)->flags & KM_SCB_FLAG_INIT) != 0);

	amt_idx = km_scb_amt_alloc(km, scb);
	if (amt_idx != KM_HW_AMT_IDX_INVALID) {
		err = amt_idx;
	}

done:
	return err;
}

void wlc_keymgmt_restore_scb_amt_entry(wlc_keymgmt_t *km, scb_t *scb)
{
	km_amt_idx_t amt_idx;
	km_scb_t *scb_km;
	const struct ether_addr *ea;
	km_amt_attr_t amt_attr;

	KM_DBG_ASSERT(KM_VALID(km) && scb != NULL);

	KM_DBG_ASSERT(SCB_BSSCFG(scb) != NULL);

	ea = &scb->ea;
	if (KM_IGNORED_SCB(scb)) {
		return;
	}

	scb_km = KM_SCB(km, scb);
	amt_idx = scb_km->amt_idx;

	if (amt_idx == KM_HW_AMT_IDX_INVALID) {
		return;
	}

	/* if wlc is reinitialized - i.e. s/w state is preserved, but km_hw
	 * is reset, any reservation for this amt index is lost; so restore it
	 */
	km_hw_amt_reserve(km->hw, amt_idx, 1, TRUE);

	/* preserve any valid amt attributes */
	amt_attr = wlc_clear_addrmatch(km->wlc, amt_idx);
	if (!(amt_attr & AMT_ATTR_VALID)) {
		amt_attr = 0;
	}
	amt_attr |= (AMT_ATTR_VALID | AMT_ATTR_A2);
	wlc_set_addrmatch(km->wlc, amt_idx, ea, amt_attr);

	KM_LOG(("wl%d.%d: %s: reserved amt index %d for addr "MACF" flags 0x%04x\n",
		KM_UNIT(km), WLC_BSSCFG_IDX(SCB_BSSCFG(scb)), __FUNCTION__,
		amt_idx, CONST_ETHERP_TO_MACF(ea), scb_km->flags));
}

#if defined(ACKSUPR_MAC_FILTER) || defined(WL_CCA_STATS_MESH)
bool wlc_keymgmt_amt_idx_isset(wlc_keymgmt_t *km, int amt_idx)
{
	return km_hw_amt_idx_isset(km->hw, amt_idx);
}
#endif /* ACKSUPR_MAC_FILTER  || WL_CCA_STATS_MESH */

int
wlc_keymgmt_scb_amt_release(wlc_keymgmt_t *km, scb_t *scb)
{
	km_scb_t *scb_km;

	scb_km = KM_SCB(km, scb);

	if (scb_km->amt_idx != KM_HW_AMT_IDX_INVALID) {
		km_scb_amt_release(km, scb);
	}
	return 0;
}

/* Wrapper to get the valid amt index if allocated, otherwise depending on the
 * "alloc" argument get new amt index
 */
int
BCMWATCHDOG(wlc_keymgmt_get_scb_amt_idx_only)(wlc_keymgmt_t *km, scb_t *scb, bool alloc)
{
	if (!alloc) {
		return KM_SCB(km, scb)->amt_idx;
	}

	return wlc_keymgmt_get_scb_amt_idx(km, scb);
}

#ifdef WL_MLO
/* wrapper to reserve amt index on peer AP, objective is to have the same amt index
 * across all the AP participating in MLD for MLD scb.
 * Quite possible that by the time scb_alloc amt index already allocated, if so
 * release allocated one and reserve amt index came as argument.
 */
int
wlc_keymgmt_reserve_amt_idx_for_mlo_scb(wlc_keymgmt_t *km, scb_t *scb, int amt_idx)
{
	const struct ether_addr *ea;
	km_amt_attr_t amt_attr;
	km_scb_t *scb_km;

	ea = &scb->ea;
	scb_km = KM_SCB(km, scb);

	if (scb_km->amt_idx != KM_HW_AMT_IDX_INVALID) {
		int old_amt_idx = scb_km->amt_idx; /* store for call to wlc_clear_addrmatch */
#ifdef BCMDBG
		MLO_INFO(("wl%d.%d %s: release existing amt idx[%d] of client["MACF"],"
			" reserve new amt idx[%d] at line %d\n", KM_UNIT(km),
			WLC_BSSCFG_IDX(SCB_BSSCFG(scb)), __FUNCTION__,
			scb_km->amt_idx, ETHERP_TO_MACF(&scb->ea), amt_idx, __LINE__));
#endif /* BCMDBG */
		/* TODO:
		 * - MAP should be the single entity to allocate amt index for all mlo scb
		 *   across all peer AP at time of creating scb, km_scb_amt_release will not
		 *   be required.
		 */
		km_scb_amt_release(km, scb);
		if (BSSCFG_STA(scb->bsscfg)) {
			wlc_clear_addrmatch(km->wlc, old_amt_idx);
		}
	}
	km_hw_amt_reserve(km->hw, amt_idx, 1, TRUE);

	scb_km->flags |= KM_SCB_FLAG_OWN_AMT;

	/* preserve any valid amt attributes */
	amt_attr = wlc_clear_addrmatch(km->wlc, amt_idx);
	if (!(amt_attr & AMT_ATTR_VALID))
		amt_attr = 0;
	amt_attr |= (AMT_ATTR_VALID | AMT_ATTR_A2);
	wlc_set_addrmatch(km->wlc, amt_idx, ea, amt_attr);

	scb_km->amt_idx = amt_idx;
	return 0;
}

int
wlc_keymgmt_reserve_amt_idx_for_dummy_linkmem(wlc_keymgmt_t *km, struct ether_addr *mld_addr,
	int amt_idx, bool reserve)
{
	ASSERT(amt_idx != KM_HW_AMT_IDX_INVALID);

	if (reserve) {
#ifdef BCMDBG
		MLO_INFO(("%s: reserve amt idx[%d] for mld add["MACF"]\n",
			__FUNCTION__, amt_idx, ETHERP_TO_MACF(mld_addr)));
#endif /* BCMDBG */
		km_hw_amt_reserve(km->hw, amt_idx, 1, TRUE);
	} else {
#ifdef BCMDBG
		MLO_INFO(("%s: release amt idx[%d] for mld add["MACF"]\n",
			__FUNCTION__, amt_idx, ETHERP_TO_MACF(mld_addr)));
#endif /* BCMDBG */
		km_hw_amt_reserve(km->hw, amt_idx, 1, FALSE);
	}
	return BCME_OK;
}
#endif /* WL_MLO */

uint16
wlc_keymgmt_get_kdk_len(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *peer_addr)
{
	scb_t *scb = NULL;
	km_scb_t *scb_km;

	scb = wlc_scbfind_dualband(km->wlc, bsscfg, peer_addr);
	if (scb == NULL) {
		return 0u;
	}
	scb_km = KM_SCB(km, scb);
	return scb_km->kdk_len;
}

kdk_hash_type_t
wlc_keymgmt_get_kdk_hash_type(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *peer_addr)
{
	scb_t *scb = NULL;
	km_scb_t *scb_km;

	scb = wlc_scbfind_dualband(km->wlc, bsscfg, peer_addr);
	if (scb == NULL) {
		return HASH_NONE;
	}
	scb_km = KM_SCB(km, scb);
	return scb_km->kdk_hash_type;
}

int
wlc_keymgmt_get_kdk(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	const struct ether_addr *peer_addr, uint8 *kdk)
{
	scb_t *scb = NULL;
	km_scb_t *scb_km;
	int err = BCME_OK;

	scb = wlc_scbfind_dualband(km->wlc, bsscfg, peer_addr);
	if (scb == NULL) {
		err = BCME_NOTFOUND;
		goto done;
	}
	scb_km = KM_SCB(km, scb);
	memcpy(kdk, scb_km->kdk, scb_km->kdk_len);
done:
	return err;
}

#define WPA_KDK_MAX_LEN   32
/* Store kdk derived from PASN or supplicant/authentictor */
int
wlc_keymgmt_set_kdk(wlc_keymgmt_t *km, struct ether_addr *peer_addr,
	kdk_hash_type_t kdk_hash_type, const uint8 *kdk, uint16 kdk_len)
{
	wlc_info_t *wlc = km->wlc;
	wlc_bsscfg_t *bsscfg;
	km_scb_t *scb_km = NULL;
	scb_t *scb = NULL;
	kdk_notify_info_t kdk_ni;
	int idx;
	int err = BCME_OK;

	if (!(KM_VALID(km))) {
		err = BCME_BADARG;
		goto done;
	}
	if (!kdk) {
	  kdk_len = 0;
	} else if (!kdk_len) {
	  kdk = NULL;
	} else {
		if (kdk_len > WPA_KDK_MAX_LEN) {
			err = BCME_BADLEN;
			goto done;
		}
	}
	if (peer_addr == NULL) {
		err = BCME_BADADDR;
		goto done;
	}
	FOREACH_BSS(wlc, idx, bsscfg) {
		scb = wlc_scbfind(wlc, bsscfg, peer_addr);
		if (scb) {
			break;
		}
	}
	if (!scb) {
		err = BCME_NOTFOUND;
		goto done;
	}

	/* free kdk in scb cubby unconditionally and allocate */
	scb_km = KM_SCB(km, scb);
	if (scb_km->kdk) {
		MFREE(wlc->osh, scb_km->kdk, scb_km->kdk_len);
		scb_km->kdk = NULL;
		scb_km->kdk_len = 0;
	}
	if (!kdk) {
		goto done;
	}
	if ((scb_km->kdk = MALLOCZ(wlc->osh, kdk_len)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}
	scb_km->kdk_len = kdk_len;
	(void)memcpy_s(scb_km->kdk, scb_km->kdk_len, kdk, kdk_len);
	scb_km->kdk_hash_type = kdk_hash_type;
#ifdef BCMDBG
	prhex("set_kdk", scb_km->kdk, scb_km->kdk_len);
#endif
done:
	/* notify kdk update */
	if (err == BCME_OK) {
		KM_KDK_NOTIFY_INFO(&kdk_ni, peer_addr, kdk_hash_type, (const uint8 *)kdk, kdk_len);
		km_notify(km, WLC_KEYMGMT_NOTIF_KDK_UPDATED, scb->bsscfg, scb, NULL,
			(void *)(&kdk_ni));
	}
	KM_LOG(("wl%d: wlc_keymgmt_set_kdk: status %d\n", WLCWLUNIT(wlc), err));
	return err;
}

#ifdef WL_GTK_CLASSID
uint16
wlc_keymgmt_get_scb_classid(wlc_keymgmt_t *km, scb_t *scb)
{
	km_scb_t *scb_km;

	scb_km = KM_SCB(km, scb);

	return (scb_km->class_id);
}

int
wlc_keymgmt_set_scb_classid(wlc_keymgmt_t *km,
	wlc_bsscfg_t *bsscfg, wl_wsec_scb_classid_t *scb_classid)
{
	km_scb_t *scb_km;
	scb_t *scb;

	scb = wlc_scbfind(km->wlc, bsscfg, &(scb_classid->addr));
	if (!scb) {
		KM_LOG(("wl%d: %s: scb not found "MACF"\n",
			KM_UNIT(km), __FUNCTION__, ETHER_TO_MACF(scb_classid->addr)));
		return BCME_NOTFOUND;
	}

	KM_ASSERT(scb_classid->class_id > 0);

	scb_km = KM_SCB(km, scb);

	scb_km->class_id = scb_classid->class_id;
	return BCME_OK;
}
#endif /* WL_GTK_CLASSID */
