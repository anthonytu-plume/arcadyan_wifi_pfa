/*
 * Internal interface to gkt per classid implementation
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
 * $Id:$
 */
#include "km_key_pvt.h"
#include "km_pvt.h"
#include "km_hw_impl.h"
#include "km_gtk_classid.h"
#include <bcmstdlib_s.h>

#ifdef WL_GTK_CLASSID
static int km_find_classid(km_bss_classid_key_idx_t *classid_keyidx_list,
		uint16 classid, wlc_key_index_t *key_idx);
static wlc_key_t *
wlc_keymgmt_create_bss_key_classid(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	wlc_key_id_t key_id, uint16 classid, wlc_key_info_t *key_info);

static km_bss_classid_key_idx_t *
km_create_classid_keyidx_node(keymgmt_t *km, const wlc_bsscfg_t *bsscfg,
	km_bsscfg_t *bss_km, uint16 classid, wlc_key_index_t key_idx)
{
	km_bss_classid_key_idx_t *ptr = NULL;
	wlc_info_t *wlc;

	wlc = km->wlc;

	ptr = MALLOCZ(wlc->osh, sizeof(*ptr));

	if (!ptr) {
		KM_ERR(("wl%d.%d: %s: classid keyid alloc failed classid %d key_idx %d\n",
			KM_UNIT(km), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__,
			classid, key_idx));
		return ptr;
	}

	ptr->key_idx = key_idx;
	ptr->classid = classid;
	return ptr;
}

static void km_delete_classid_keyidx_node(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	uint16 classid, wlc_key_index_t key_idx)
{
	km_bss_classid_key_idx_t *ptr, *prev;
	km_bsscfg_t *bss_km;

	bss_km = KM_BSSCFG(km, bsscfg);
	ptr = bss_km->classid_keyidx_list;
	if (ptr == NULL)
		return;

	if (ptr->classid == classid && ptr->key_idx == key_idx) {
		bss_km->classid_keyidx_list = ptr->next;
		MFREE(KM_OSH(km), ptr, sizeof(*ptr));
		KM_LOG(("wl%d.%d: %s: free node with classid %d key_idx %d\n",
			KM_UNIT(km), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__,
			classid, key_idx));
		return;
	}

	prev = ptr;
	ptr = ptr->next;
	while (ptr != NULL) {
		if (ptr->classid == classid && ptr->key_idx == key_idx) {
			prev->next = ptr->next;
			MFREE(KM_OSH(km), ptr, sizeof(*ptr));
			return;
		}
		prev = ptr;
		ptr = ptr->next;
	}
	return;
}

static int km_find_classid(km_bss_classid_key_idx_t *classid_keyidx_list,
		uint16 classid, wlc_key_index_t *key_idx)
{
	km_bss_classid_key_idx_t *ptr;
	int err = BCME_NOTFOUND;

	ptr = classid_keyidx_list;
	while (ptr != NULL) {
		if (ptr->classid == classid) {
			*key_idx = ptr->key_idx;
			err = BCME_OK;
			break;
		}
		ptr = ptr->next;
	}
	return err;
}

void
km_delete_classid_keyidx_block(keymgmt_t *km, wlc_key_flags_t key_flags,
		wlc_bsscfg_t *bsscfg)
{
	wlc_key_index_t key_idx;
	km_pvt_key_t *km_pvt_key;
	km_bsscfg_t *bss_km;
	km_bss_classid_key_idx_t *ptr;

	KM_DBG_ASSERT(KM_VALID(km));
	BCM_REFERENCE(key_idx);

	bss_km = KM_BSSCFG(km, bsscfg);

	KM_LOG(("wl%d: %s: enter flags 0x%08x\n",
		KM_UNIT(km), __FUNCTION__, key_flags));

	(void)key_flags;

	ptr = bss_km->classid_keyidx_list;

	while (bss_km->classid_keyidx_list != NULL) {
		km_pvt_key = &km->keys[ptr->key_idx];

		/* must have been allocated */
		KM_ASSERT((km_pvt_key->flags & KM_FLAG_IDX_ALLOC) != 0);

		if (km_pvt_key->key != NULL) {
			key_idx = ptr->key_idx;
			KM_ASSERT(KM_VALID_KEY_IDX(km, key_idx));
			KM_ASSERT(KM_VALID_KEY(&km->keys[key_idx]));
			km_key_destroy(&km_pvt_key->key);
			KM_ASSERT_KEY_DESTROYED(km, key_idx);
		}

		km_pvt_key->flags = KM_FLAG_NONE;

		bss_km->classid_keyidx_list  = bss_km->classid_keyidx_list->next;
		MFREE(KM_OSH(km), ptr, sizeof(*ptr));
		ptr = bss_km->classid_keyidx_list;
	}
	return;
}

static int km_create_classid_entry(keymgmt_t *km, const wlc_bsscfg_t *bsscfg,
	km_bsscfg_t *bss_km, uint16 classid, wlc_key_index_t key_idx)
{
	km_bss_classid_key_idx_t *ptr, *last;
	int err = BCME_OK;

	KM_LOG(("wl%d: %s: enter create classid %d\n",
		KM_UNIT(km), __FUNCTION__, classid));

	ptr = km_create_classid_keyidx_node(km, bsscfg, bss_km, classid, key_idx);

	if (!ptr) {
		KM_ERR(("wl%d: %s: create classid %d failed no mem\n",
			KM_UNIT(km), __FUNCTION__, classid));
		err = BCME_NOMEM;
		goto done;
	}

	if (bss_km->classid_keyidx_list == NULL) {
		err = BCME_OK;
		bss_km->classid_keyidx_list = ptr;
		goto done;
	}

	last = bss_km->classid_keyidx_list;
	while (last->next != NULL) {
		last = last->next;
	}

	last->next = ptr;
done:
	return err;
}

static int km_find_other_bsscfg_classid(keymgmt_t *km, wlc_bsscfg_t *cur_bsscfg,
		uint16 classid, wlc_key_index_t *key_idx)
{
	km_bss_classid_key_idx_t *classid_keyidx_list;
	wlc_bsscfg_t *bsscfg;
	km_bsscfg_t *bss_km;
	int i;
	int err = BCME_NOTFOUND;

	FOR_ALL_UP_BSS(km->wlc, i, bsscfg) {
		bss_km = KM_BSSCFG(km, bsscfg);
		if (memcmp(&cur_bsscfg->BSSID, &bsscfg->BSSID, ETHER_ADDR_LEN) != 0) {
			classid_keyidx_list = bss_km->classid_keyidx_list;
			if (classid_keyidx_list != NULL) {
				err = km_find_classid(bss_km->classid_keyidx_list,
					classid, key_idx);
				if (err == BCME_OK) {
					KM_ERR(("wl%d: %s: found in other bssidx %d"
						"classid %d\n", KM_UNIT(km), __FUNCTION__,
						WLC_BSSCFG_IDX(bsscfg), classid));
					break;
				}
			}
		}
	}
	return err;
}

wlc_key_t *
wlc_keymgmt_get_bss_key_classid(wlc_keymgmt_t *km, const wlc_bsscfg_t *bsscfg,
	wlc_key_id_t key_id, uint16 classid, wlc_key_info_t *key_info)
{
	wlc_key_index_t key_idx = WLC_KEY_INDEX_INVALID;
	wlc_key_t *key = NULL;
	const km_bsscfg_t *bss_km;
	int err = BCME_OK;

	KM_DBG_ASSERT(KM_VALID(km) && bsscfg != NULL);
	BCM_REFERENCE(key_id);

	bss_km = KM_CONST_BSSCFG(km, bsscfg);

	if (bss_km == NULL)
		goto done;

	err = km_find_classid(bss_km->classid_keyidx_list, classid, &key_idx);
	if (err) {
		KM_LOG(("wl%d.%d: %s: classid %02x, key index %u not found.\n",
			KM_UNIT(km), WLC_BSSCFG_IDX(bsscfg), __FUNCTION__, classid, key_idx));
		goto done;
	}

	if (key_idx == WLC_KEY_INDEX_INVALID)
		goto done;

	KM_ASSERT(KM_VALID_KEY_IDX(km, key_idx));
	KM_DBG_ASSERT(KM_VALID_KEY(&km->keys[key_idx]));
	key = km->keys[key_idx].key;

done:
	/* check for NULL */
	if (!key) {
		key = km->null_key;
	}
	wlc_key_get_info(key, key_info);
	return key;
}

static wlc_key_t *
wlc_keymgmt_create_bss_key_classid(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	wlc_key_id_t key_id, uint16 classid, wlc_key_info_t *key_info)
{
	int err = BCME_OK;
	km_bsscfg_t *bss_km;
	wlc_key_index_t key_idx_arr[2*WLC_KEYMGMT_NUM_STA_GROUP_KEYS + 1];
	wlc_key_index_t key_idx;
	size_t key_idx_arr_pos = 0;
	wlc_key_t *key = NULL;
	wlc_key_flags_t alloc_flags;
	km_pvt_key_t *km_pvt_key;
	size_t num_keys;
	km_flags_t km_flags;

	KM_LOG(("wl%d.%d: %s: enter\n",  KM_UNIT(km), WLC_BSSCFG_IDX(bsscfg),
		__FUNCTION__));

	bss_km = KM_BSSCFG(km, bsscfg);

	err = km_find_other_bsscfg_classid(km, bsscfg, classid, &key_idx);

	if (err == BCME_OK) {
		/* The classid entry is present in other bss list.
		 * New entry with the same classid is not allowed
		 */
		err = BCME_BADKEYIDX;
		goto done;
	}

	err = km_find_classid(bss_km->classid_keyidx_list, classid, &key_idx);

	/* The classid based GTK is plumbed on sta association.
	 * The classid within same BSSID may exist. If found just return
	 * the key and key_idx
	 */
	if (err == BCME_OK) {
		key = wlc_keymgmt_get_bss_key_classid(km, bsscfg,
				key_id, classid, key_info);
		/* Update key id. The key updation may be due to a refresh too */
		key->info.key_id = key_id;
		goto done;
	}

	/*
	 * At this point, mark the state as "initialized". We do this here
	 * so key resources can be freed during cubby deinit, even if a resource
	 * allocaion fail.
	 */
	bss_km->flags |= KM_BSSCFG_FLAG_INITIALIZED;

	/* reserve a key block for bss keys, not all of them are used by
	 * all features. PSTA does not use them, STA uses only 2 group keys
	 */
	alloc_flags = WLC_KEY_FLAG_NONE;
	num_keys = 1; /* only group key by default */
	alloc_flags |= WLC_KEY_FLAG_GROUP;
	alloc_flags |= KM_WLC_DEFAULT_BSSCFG(km, bsscfg) ?
		WLC_KEY_FLAG_DEFAULT_BSS : 0;
	if (BSSCFG_AP(bsscfg))
		alloc_flags |= WLC_KEY_FLAG_AP;

	KM_LOG(("wl%d.%d: %s: alloc key for classid %d\n",  KM_UNIT(km),
		WLC_BSSCFG_IDX(bsscfg), __FUNCTION__, classid));
	err = km_alloc_key_block(km, alloc_flags, key_idx_arr, num_keys);
	if (err != BCME_OK)
		goto done;

	/* create bss classid key, as necessary */
	key_idx = key_idx_arr[key_idx_arr_pos];

	KM_LOG(("wl%d.%d: %s: allocated key_idx %d for classid %d\n",  KM_UNIT(km),
		WLC_BSSCFG_IDX(bsscfg), __FUNCTION__, key_idx, classid));

	/* create the key */
	key_info->key_idx = key_idx;
	key_info->flags = alloc_flags;

	if (BSSCFG_AP(bsscfg) && (key_id == bss_km->tx_key_id))
		key_info->flags |= WLC_KEY_FLAG_TX;

	key_info->key_id = key_id;

	err = km_key_create(km, key_info, &key);

	/* create a classid key entry */
	err = km_create_classid_entry(km, bsscfg, bss_km, classid,  key_idx);

	if (err != BCME_OK) {
		KM_ALLOC_ERR(("wl%d.%d: %s: key create status %d\n",  KM_UNIT(km),
		WLC_BSSCFG_IDX(bsscfg), __FUNCTION__, err));
		km_free_key_block(km, WLC_KEY_FLAG_NONE, &key_idx_arr[key_idx_arr_pos], 1);
		goto done; /* so we initialize all bss keys */
	}

	km->keys[key_idx].key = key;
	km_pvt_key = &km->keys[key_idx];
	km_flags = KM_FLAG_NONE;
	if (key_info->flags & WLC_KEY_FLAG_TX)
		km_flags |= KM_FLAG_TX_KEY;
	km_flags |= KM_FLAG_BSS_KEY;
	km_flags |= KM_FLAG_SWONLY_KEY;

	km_init_pvt_key(km, km_pvt_key, CRYPTO_ALGO_NONE, key, km_flags, bsscfg, NULL);

done:
	if (err == BCME_OK) {
		key = km->keys[key_idx].key;
	}
	KM_LOG(("wl%d.%d: %s: exit status %d\n",  KM_UNIT(km),
		WLC_BSSCFG_IDX(bsscfg), __FUNCTION__, err));
	return key;

}

int
wlc_keymgmt_delete_bss_key_classid(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	wlc_key_id_t key_id, uint16 classid, wlc_key_info_t *key_info)
{
	wlc_key_t *key = NULL;
	wlc_key_index_t key_idx = WLC_KEY_INDEX_INVALID;
	const km_bsscfg_t *bss_km;
	int err = BCME_OK;

	KM_LOG(("wl%d.%d: %s: enter\n",  KM_UNIT(km), WLC_BSSCFG_IDX(bsscfg),
		__FUNCTION__));
	bss_km = KM_CONST_BSSCFG(km, bsscfg);

	if (bss_km == NULL) {
		err = BCME_BADARG;
		goto done;
	}

	key = wlc_keymgmt_get_bss_key_classid(km, bsscfg, key_id, classid, key_info);

	/* if removal, lookup based on key and remove it */
	if (WLC_KEY_IS_GROUP(key_info)) {
		if (!KM_VALID_DATA_KEY_ID(key_id)) {
			err = BCME_BADKEYIDX;
			goto done;
		}
		err = km_find_classid(bss_km->classid_keyidx_list,
				classid, &key_idx);
		if (err == BCME_OK) {
			key = km->keys[key_idx].key;
			err = wlc_key_reset(key);
			km_delete_classid_keyidx_node(km, bsscfg, classid, key_idx);
		} else {
		    err = BCME_NOTFOUND;
		}
	} else {
		err = BCME_BADKEYIDX;
	}
done:
	return err;
}

wlc_key_t *
km_find_classid_key(keymgmt_t *km, wlc_bsscfg_t *bsscfg, const struct ether_addr *addr,
	wlc_key_id_t key_id, uint16 classid, wlc_key_info_t *key_info)
{
	wlc_key_t *key = NULL;
	wlc_key_info_t tmp_ki;

	KM_DBG_ASSERT(KM_VALID(km));

	if (!key_info)
		key_info = &tmp_ki;

	if (KM_ADDR_IS_BCMC(addr)) {
		key = wlc_keymgmt_get_bss_key_classid(km, bsscfg,
				key_id, classid, key_info);
	}

	KM_DBG_ASSERT(key != NULL);
	return key;
}

int
km_handle_wsec_key_gtk_classid(wlc_keymgmt_t *km, wlc_bsscfg_t *bsscfg,
	wlc_key_id_t key_id, wl_wsec_key_t *wl_key)
{
	wlc_key_t *key = NULL;
	wlc_key_info_t key_info;
	uint16 classid =  0;
	struct ether_addr *ea;
	int err = BCME_OK;

	classid = wl_key->classid;
	ea = &(wl_key->ea);

	KM_ASSERT(classid != 0);

	KM_LOG(("wl%d.%d: %s: enter\n", KM_UNIT(km), WLC_BSSCFG_IDX(bsscfg),
		__FUNCTION__));
	bzero(&key_info, sizeof(key_info));
	key_info.key_idx = WLC_KEY_INDEX_INVALID;

	if ((wl_key->len != 0)) {
		KM_LOG(("wl%d %s: create key to classid %d\n",
			KM_UNIT(km), __FUNCTION__, classid));
		key = wlc_keymgmt_create_bss_key_classid(km, bsscfg, key_id,
				classid, &key_info);
		if (key_info.key_idx == WLC_KEY_INDEX_INVALID) {
			err = BCME_BADKEYIDX;
			goto done;
		}
		key_id = key_info.key_id;
	} else if (!wl_key->len) {
		KM_LOG(("wl%d %s: delete key with classid %d\n",
			KM_UNIT(km),  __FUNCTION__, classid));
		err = wlc_keymgmt_delete_bss_key_classid(km, bsscfg, key_id,
				classid, &key_info);
		goto done;
	}

	if (key_info.key_idx == WLC_KEY_INDEX_INVALID) {
		KM_ERR(("wl%d %s: invalid key_idx for classid %d\n",
			KM_UNIT(km), __FUNCTION__, classid));
		err = BCME_BADKEYIDX;
		goto done;
	}

	/* handle classid key addition/update */
	key = km_find_classid_key(km, bsscfg, ea, key_id, classid, &key_info);
	/* avoid scb creation for STAs (PTK) in AP BSS case */

	if (key_info.key_idx == WLC_KEY_INDEX_INVALID) {
			err = BCME_BADKEYIDX;
			KM_ERR(("wl%d: %s: status %d, key lookup failed.\n",
				KM_UNIT(km), __FUNCTION__, err));
			goto done;
	}
	/* update key algorithm and data */
	KM_ERR(("wl%d: %s: set key data. key_len %d key_algo %d\n",
		KM_UNIT(km), __FUNCTION__, wl_key->len, (wlc_key_algo_t)wl_key->algo));
	err = wlc_key_set_data(key, (wlc_key_algo_t)wl_key->algo, wl_key->data, wl_key->len);
done:
	return err;
}
#endif /* WL_GTK_CLASSID */
