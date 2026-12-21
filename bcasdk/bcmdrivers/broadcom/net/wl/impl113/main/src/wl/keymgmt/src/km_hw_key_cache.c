/*
 * Key Management Module Implementation - hardware key caching
 *
 * Hardware key caching allows the driver to treat the hardware encryption key table
 * as a cache. Without this feature, once the hardware key table is full, no other
 * keys can be installed. With this feature, when a soft key is used, the driver can
 * attempt to remove another key from the hw key table to make room for the soft key.
 * The driver looks for a key in the hardware table that has not been used recently.
 * The driver only tries to preempt another key when the soft key is an AES key. It does
 * not attempt to preempt for TKIP or WEP keys. Group keys cannot be preempted.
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
 * $Id: km_hw_key_cache.c 880647 2026-10-15 09:07:44Z $
 */

#include "km_pvt.h"
#include <wlc_txc.h>
#include <wlc_scb.h>
#include <wlc_txcfg.h>
#include <wlc_txbf.h>
#include <wlc_perf_utils.h>

#ifdef WL_KEY_CACHE

#ifndef BF_AMT_BFM_ENABLED
#define BF_AMT_BFM_ENABLED	(1 << 12)
#endif

static bool km_hkc_key_preemptible(keymgmt_t *km, int key_idx);
static int km_hkc_bump_index(keymgmt_t *km);

extern void wlc_scb_pktc_enable(struct scb *scb, const wlc_key_info_t *key_info);

/* Determine whether a key at a given index can be bumped out of hardware
 * to make room for another key we want to get into the hardware.
 *
 * Inputs:  wlc - radio instance
 *          key_idx - Index to the keys[] array of the key being
 *                    considered for preemption.
 * Returns:  TRUE if key is allowed to be preempted
 *           FALSE otherwise
 */
static bool
km_hkc_key_preemptible(keymgmt_t *km, int key_idx)
{
	km_pvt_key_t *pvt_key = &km->keys[key_idx];
	wlc_key_info_t key_info;
	uint32 cur_time = OSL_SYSUPTIME();    /* milliseconds */
	uint32 idle_time;
	uint32 last_hit;
	uint16 amt_info;
	km_amt_idx_t amt_idx;
	struct scb *scb;
	km_scb_t *scb_km;

	if (!KM_VALID_KEY(pvt_key))
		return FALSE;

	if (pvt_key->flags & (KM_FLAG_SWONLY_KEY | KM_FLAG_BSS_KEY)) {
		return FALSE;
	}

	wlc_key_get_info(pvt_key->key, &key_info);

	/* don't bump one of the default BSS group keys */
	if (!WLC_KEY_IS_PAIRWISE(&key_info)) {
		return FALSE;
	}

	if ((pvt_key->flags & KM_FLAG_SCB_KEY) == 0) {
		return FALSE;
	}

	scb = pvt_key->u.scb;
	scb_km = KM_SCB(km, scb);
	if (scb_km->flags & KM_SCB_NO_PREEMPT) {
		return FALSE;
	}

	/* Find the corresponding AMT index and make sure the AMT entry
	 * is not being used for something we don't want to disturb.
	 */
	amt_idx = scb_km->amt_idx;

	if (amt_idx == AMT_SIZE(KM_COREREV(km)))
		return FALSE;

	/* don't preempt a key corresponding to an AMT index used by txbf. If we
	 * remove the AMT entry, then txbf won't work for the client. And without making
	 * the AMT entry available, there's no use in removing a key.
	 */
	amt_info = wlc_read_amtinfo_by_idx(km->wlc, amt_idx);
	if (amt_info & BF_AMT_BFM_ENABLED) {
		/* save this info since reading amt is expensive */
		scb_km->flags |= KM_SCB_NO_PREEMPT;
		return FALSE;
	}

	/* Never preempt a key that hasn't been idle for the minimum time */
	last_hit = wlc_key_last_hit_get(pvt_key->key);
	idle_time = cur_time - last_hit;
	if (idle_time < KM_KEY_CACHE_IDLE_MIN)
		return FALSE;

	return TRUE;
}

/* Find the most desirable key to remove from hardware.
 * Start search at a random index to avoid always bumping
 * the key at the lowest index.
 * Returns: software key index of key to be bumped.
 *          KM_KEY_INDEX_NONE if no key can be bumped
 */
static int
km_hkc_bump_index(keymgmt_t *km)
{
	wlc_info_t *wlc = km->wlc;
	int i;
	int cand_idx;
	int key_idx = KM_KEY_INDEX_NONE;
	km_pvt_key_t *pvt_key;
	wlc_key_info_t key_info;
	uint16 offset;

	/* get a random index */
	(void)wlc_getrand(wlc, (uint8 *)&offset, sizeof(offset));

	for (i = 0; (i < km->max_keys) && (key_idx == KM_KEY_INDEX_NONE); i++) {
		cand_idx = (i + (int) offset) % km->max_keys;

		/* Check if candidate key is in hw */
		pvt_key = &km->keys[cand_idx];
		wlc_key_get_info(pvt_key->key, &key_info);
		if (!WLC_KEY_IN_HW(&key_info)) {
			continue;
		}

		/* Some keys and their corresponding AMT entries must stay in hw.
		 * Check for these conditions.
		 */
		if (!km_hkc_key_preemptible(km, cand_idx)) {
			continue;
		}

		/* Always bump the first preemptible key. Once could consider a
		 * more sophisticated algorithm for selecting the best key to
		 * preempt, such as least recently used or lowest throughput, etc.
		 * Starting simple.
		 */
		key_idx = cand_idx;
	}

	return key_idx;
}

/* Force key at given index out of the hardware key table so that it becomes a soft key.
 * Inputs:  km - key management module
 *          key_index - Index of key in keys[] array to be made a soft key
 * Returns: BCME_OK if key is converted to a soft key
 *          BCME_UNSUPPORTED if key is not an scb key
 *          BCME_NOTFOUND if key could not be moved
 */
int km_hkc_key_soft(keymgmt_t *km, int key_index)
{
	km_pvt_key_t *pvt_key;
	wlc_key_info_t key_info;
	wlc_key_hw_index_t hw_idx;
	struct scb *scb;

	if (km == NULL || key_index < 0 || !KM_VALID_KEY_IDX(km, (wlc_key_index_t)key_index)) {
		return BCME_BADKEYIDX;
	}

	pvt_key = &km->keys[key_index];
	if (!KM_VALID_KEY(pvt_key)) {
		return BCME_BADKEYIDX;
	}

	if ((pvt_key->flags & KM_FLAG_SCB_KEY) == 0) {
		return BCME_UNSUPPORTED;
	}

	wlc_key_get_info(pvt_key->key, &key_info);
	if (WLC_KEY_IN_HW(&key_info)) {
		--(km->stats.num_hw_keys);
		hw_idx = wlc_key_get_hw_idx(pvt_key->key);
		km_hw_key_destroy(km->hw, &hw_idx, &key_info);
		KM_DBG_ASSERT(hw_idx == WLC_KEY_INDEX_INVALID);
		km_key_set_hw_idx(pvt_key->key, WLC_KEY_INDEX_INVALID, FALSE);
		wlc_key_get_info(pvt_key->key, &key_info);

		scb = pvt_key->u.scb;
		if (scb != NULL) {
			/* Release AMT entry if scb owned the entry */
			km_scb_amt_release(km, scb);

			/* Invalidate 802.11 header cache for client */
			wlc_txc_inv(km->wlc->txc, scb);

#if defined(PKTC) || defined(PKTC_DONGLE)
			/* Making key a soft key may preclude use of PKTC for scb using key */
			if (SCB_AUTHORIZED(scb)) {
				wlc_scb_pktc_enable(scb, &key_info);
			}
#endif /* PKTC || PKTC_DONGLE */
		}
	} else {
		/* TKIP keys are always SW keys, so invalidate hw key idx */
		if (key_info.algo == CRYPTO_ALGO_TKIP) {
			km_key_set_hw_idx(pvt_key->key, WLC_KEY_INDEX_INVALID, FALSE);
		} else {
			return BCME_NOTFOUND;
		}
	}

	return BCME_OK;
}

/* Called when a key is used to either software encrypt or decrypt a frame.
 * Determine whether we should attempt to install the key in hardware.
 *
 * Inputs:  km - key management module
 *          key - key being used for software encryption or decryption
 * Returns: TRUE if key should be installed in hardware
 *          FALSE otherwise
 */
bool
km_hkc_should_cache(keymgmt_t *km, wlc_key_t *key)
{
	struct scb *scb;
	wlc_bsscfg_t *bsscfg;
	uint32 cur_time = OSL_SYSUPTIME();
	uint32 holdtime;    /* ms since start of last hold time */
	km_pvt_key_t *pvt_key;
	wlc_key_info_t key_info;
	uint32 last_hit;
	uint32 sw_hits;

	/* If key caching is disabled, don't push this key to hw. */
	if (km->hw_key_cache_enable == 0)
		return FALSE;

	wlc_key_get_info(key, &key_info);

	pvt_key = &km->keys[key_info.key_idx];
	if ((pvt_key->flags & KM_FLAG_SCB_KEY) == 0) {
		/* Only cache pairwise scb keys */
		return FALSE;
	}
	scb = pvt_key->u.scb;
	if (scb == NULL) {
		return FALSE;
	}

	/* Get bsscfg for this key */
	bsscfg = scb->bsscfg;
	if (km_bsscfg_swkeys(km, bsscfg) || ETHER_ISNULLADDR(&key_info.addr)) {
		return FALSE;
	}

	/* If key is already in hardware, don't do anything */

	if (WLC_KEY_IN_HW(&key_info)) {
		return FALSE;
	}

	/* If in key cache holddown, defer cache attempt. */
	holdtime = cur_time - km->hw_key_cache_hold;
	if (holdtime < KM_KEY_CACHE_IDLE_MIN)
		return FALSE;

	/* Only insert key in hw if we have software encrypted or decrypted
	 * more than one frame with this key and if the previous use was less
	 * than 1 second ago. Not worrying about rollover of last_hit time. May
	 * miss a cache opportunity when time rolls over, but will recover when
	 * current time and last hit time have both rolled.
	 */
	last_hit = wlc_key_last_hit_get(pvt_key->key);
	sw_hits = wlc_key_sw_hits_get(pvt_key->key);
	if ((sw_hits >= KM_KEY_CACHE_HIT_MIN) &&
	    (cur_time - last_hit) < KM_KEY_CACHE_HIT_INTERVAL) {
		return TRUE;
	}

	return FALSE;
}

/* Called when we software encrypt or decrypt a frame. Check if key is not
 * installed in hw. If not, see if there is room in the hw key table to add
 * the key, or, if not, if we can bump a key out of hardware and
 * replace it with this one so that the hardware can encrypt or decrypt
 * subsequent packets. Key might be a group key or a paired key.
 * Inputs:  km - key management module
 *          key - key being used for software encryption or decryption
 * Returns: BCME_OK if key moved to hardware
 *          BCME_NOTFOUND if unable to find an unused slot in hardware or
 *                        preempt a key already in hardware
 *          BCME_ERROR if failed to remove a key from the hardware table
 */
int
km_hkc_key_cache(keymgmt_t *km, wlc_key_t *key)
{
	km_pvt_key_t *pvt_key;
	int bump_idx;     /* index of key to preempt */
	wlc_key_info_t key_info;
#ifdef BCMDBG
	char eabuf[ETHER_ADDR_STR_LEN];
	uint32 start_time = OSL_SYSUPTIME_US();
#endif

	BCM_REFERENCE(pvt_key);

	++(km->stats.key_cache_attempts);

	/* Hard to tell if the hw key table is full. So simply try to
	 * restore the key to hw without removing another key.
	 */
	wlc_key_get_info(key, &key_info);
	if (km_ensure_hw_key(km, &key_info)) {
		++(km->stats.key_cache_restore);
	} else {
		/* Need to try to preempt a key from hw table */
		/* Need to make room in the hardware key table.
		 * Find index of key to bump out of the hardware.
		 */
		bump_idx = km_hkc_bump_index(km);
		if (bump_idx == KM_KEY_INDEX_NONE) {
			/* Can't find another key to bump. Reset the hold down time to defer
			 * future attempts for a little while.
			 */
			km->hw_key_cache_hold = OSL_SYSUPTIME();
			++(km->stats.key_cache_no_preempt);
			return BCME_NOTFOUND;
		}
#ifdef BCMDBG
		pvt_key = &km->keys[bump_idx];
		memset(eabuf, 0, ETHER_ADDR_STR_LEN);
		if (pvt_key) {
			wlc_key_get_info(pvt_key->key, &key_info);
			bcm_ether_ntoa(&key_info.addr, eabuf);
		}
		KM_LOG(("wl%d: Replacing key at index %d with key for %s.\n",
			KM_UNIT(km), bump_idx, eabuf));
#endif

		/* Remove unlucky key from hardware */
		if (km_hkc_key_soft(km, bump_idx) != BCME_OK) {
			km->hw_key_cache_hold = OSL_SYSUPTIME();
			KM_LOG(("wl%d: Failed to move key at sw index %d out of hw key table.\n",
				KM_UNIT(km), bump_idx));
			return BCME_ERROR;
		}
		/* Should now be space in the hw key table */
		wlc_key_get_info(key, &key_info);
		if (km_ensure_hw_key(km, &key_info)) {
			++(km->stats.key_cache_replace);
		} else {
			++(km->stats.key_cache_fail);
			KM_LOG(("wl%d: Failed to add key at index %u to hardware.\n",
				KM_UNIT(km), key_info.key_idx));
			return BCME_ERROR;
		}
	}

	wlc_key_sw_hits_reset(key);
#ifdef BCMDBG
	km->stats.key_cache_time += (OSL_SYSUPTIME_US() - start_time);
#endif

	return BCME_OK;
}

#if defined(BCMDBG) || defined(MFP_TEST)
void
km_hkc_sw_enc_start(wlc_keymgmt_t *km, uint32 *start_time)
{
	*start_time = OSL_SYSUPTIME_US();
}

void km_hkc_sw_enc_stop(wlc_keymgmt_t *km, uint32 start_time)
{
	km->stats.sw_encrypt_time += (OSL_SYSUPTIME_US() - start_time);
	++(km->stats.sw_encrypt);
}

void
km_hkc_sw_dec_start(wlc_keymgmt_t *km, uint32 *start_time)
{
	*start_time = OSL_SYSUPTIME_US();
}

void km_hkc_sw_dec_stop(wlc_keymgmt_t *km, uint32 start_time)
{
	km->stats.sw_decrypt_time += (OSL_SYSUPTIME_US() - start_time);
	++(km->stats.sw_decrypt);
}
#endif /* BCMDBG || MFP_TEST */

#endif /* WL_KEY_CACHE */
