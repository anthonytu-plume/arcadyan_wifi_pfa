/*
 * Key Management Module Implementation - dump support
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
 * $Id: km_dump.c 880647 2026-10-15 09:07:44Z $
 */

#include "km_pvt.h"
#include <wl_export.h>
#include <bcmstdlib_s.h>

#if defined(BCMDBG) || defined(TESTBED_AP_11BE)

static int
BCMPAGEABLEFN(km_dump_swkeys)(void *ctx, struct bcmstrbuf *b)
{
	keymgmt_t *km = ctx;
	wlc_key_index_t key_idx;

	KM_DBG_ASSERT(KM_VALID(km));

	bcm_bprintf(b, "begin wl%d s/w key dump:\n", KM_UNIT(km));
	for (key_idx = 0; key_idx < km->max_keys; ++key_idx) {
		km_pvt_key_t *km_pvt_key;
		wlc_key_info_t key_info;

		km_pvt_key = &km->keys[key_idx];
		if (!KM_VALID_KEY(km_pvt_key))
			continue;

		wlc_key_get_info(km_pvt_key->key, &key_info);
		if (key_info.algo == CRYPTO_ALGO_OFF)
			continue;

		bcm_bprintf(b, "begin wlc_key@%d\n", key_idx);
		km_key_dump(km_pvt_key->key, b);
		bcm_bprintf(b, "end wlc_key@%d\n", key_idx);
	}
	bcm_bprintf(b, "end s/w key dump\n");
	return BCME_OK;
}

static int
BCMPAGEABLEFN(km_dump_hwkeys)(void *ctx, struct bcmstrbuf *b)
{
	keymgmt_t *km = ctx;

	KM_DBG_ASSERT(KM_VALID(km));
	if (!km->wlc->clk)
		return BCME_NOCLK;

	km_hw_dump(km->hw, b, KM_KEY_DUMP_HW_KEYS);

	return BCME_OK;
}

static int
BCMPAGEABLEFN(km_dump_secalgo)(void *ctx, struct bcmstrbuf *b)
{
	keymgmt_t *km = ctx;
	KM_DBG_ASSERT(KM_VALID(km));
	if (!km->wlc->clk)
		return BCME_NOCLK;

	km_hw_dump(km->hw, b, KM_KEY_DUMP_SECALGO);

	return BCME_OK;
}

#ifdef WL_KEY_CACHE
static int
BCMPAGEABLEFN(km_dump_key_cache)(void *ctx, struct bcmstrbuf *b)
{
	keymgmt_t *km = ctx;
	uint32 cur_time = OSL_SYSUPTIME();
	uint32 cur_wait;

	KM_DBG_ASSERT(KM_VALID(km));

	bcm_bprintf(b, "\thw_key_cache_enable: %d\n", km->hw_key_cache_enable);
	cur_wait = cur_time - km->hw_key_cache_hold;
	if (cur_wait < KM_KEY_CACHE_IDLE_MIN) {
		bcm_bprintf(b, "\tRemaining hw key cache hold time: %u ms\n",
			KM_KEY_CACHE_IDLE_MIN - cur_wait);
	} else {
		bcm_bprintf(b, "\tKey cache not in holddown.\n");
	}

	bcm_bprintf(b, "\tsw_encrypt: %d\n", km->stats.sw_encrypt);
	if (km->stats.sw_encrypt) {
		bcm_bprintf(b, "\tAvg time to encrypt a frame: %u us\n",
			km->stats.sw_encrypt_time / km->stats.sw_encrypt);
	}
	bcm_bprintf(b, "\tsw_decrypt: %d\n", km->stats.sw_decrypt);
	if (km->stats.sw_decrypt) {
		bcm_bprintf(b, "\tAvg time to decrypt a frame: %u us\n",
			km->stats.sw_decrypt_time / km->stats.sw_decrypt);
	}
	bcm_bprintf(b, "\tkey_cache_attempts: %d\n", km->stats.key_cache_attempts);
	bcm_bprintf(b, "\tkey_cache_restore: %d\n", km->stats.key_cache_restore);
	bcm_bprintf(b, "\tkey_cache_replace: %d\n", km->stats.key_cache_replace);
	bcm_bprintf(b, "\tkey_cache_no_preempt: %d\n", km->stats.key_cache_no_preempt);
	bcm_bprintf(b, "\tkey_cache_fail:  %d\n", km->stats.key_cache_fail);
	if (km->stats.key_cache_restore || km->stats.key_cache_replace) {
		bcm_bprintf(b, "\tAvg time to replace key: %u us\n",
			km->stats.key_cache_time /
			(km->stats.key_cache_restore + km->stats.key_cache_replace));
	}

	return BCME_OK;
}
#endif  /* WL_KEY_CACHE */

#ifdef	WL_GTK_CLASSID
static void
BCMPAGEABLEFN(km_gtk_classid_print)(keymgmt_t *km, wlc_bsscfg_t *cfg, struct bcmstrbuf *b,
		km_bss_classid_key_idx_t *ptr)
{
	wlc_key_info_t key_info;
	char ifname[32];

	(void)strlcpy(ifname, wl_ifname(km->wlc->wl, cfg->wlcif->wlif), sizeof(ifname));

	while (ptr != NULL) {
		km_pvt_key_t *km_pvt_key;
		km_pvt_key = &km->keys[ptr->key_idx];

		if (!KM_VALID_KEY(km_pvt_key)) {
		    ptr = ptr->next;
		    continue;
		}

		wlc_key_get_info(km_pvt_key->key, &key_info);

		if (key_info.algo == CRYPTO_ALGO_OFF) {
		    ptr = ptr->next;
		    continue;
		}
		bcm_bprintf(b, "\t classid: %d ifname: %s key_id: %d key_idx: %d\n",
				ptr->classid, ifname, key_info.key_id,  ptr->key_idx);
		ptr = ptr->next;
	}
}

static int
BCMPAGEABLEFN(km_dump_classid)(keymgmt_t *km, struct bcmstrbuf *b)
{
	km_bsscfg_t *bss_km;
	wlc_bsscfg_t *cfg;
	wlc_info_t *wlc;
	int idx;

	KM_DBG_ASSERT(KM_VALID(km));

	bcm_bprintf(b, "begin wl%d classid dump:\n", KM_UNIT(km));
	wlc = km->wlc;

	FOR_ALL_UP_AP_BSS(wlc, idx, cfg) {
		bss_km = KM_BSSCFG(km, cfg);
		if (bss_km != NULL)
			km_gtk_classid_print(km, cfg, b,
					bss_km->classid_keyidx_list);
	}

	bcm_bprintf(b, "end classid dump\n");
	return BCME_OK;
}
#endif /* WL_GTK_CLASSID */

static int
BCMPAGEABLEFN(km_dump)(void *ctx, struct bcmstrbuf *b)
{
	keymgmt_t *km = ctx;
	wlc_key_index_t key_idx;
	char eabuf[ETHER_ADDR_STR_LEN];
	KM_DBG_ASSERT(KM_VALID(km));

	bcm_bprintf(b, "begin wl%d keymgmt dump:\n", KM_UNIT(km));

	bcm_bprintf(b, "\tmagic: %08x\n", km->magic);
	bcm_bprintf(b, "\twlc: %p\n", km->wlc);
	bcm_bprintf(b, "\thw: %p\n", km->hw);
	bcm_bprintf(b, "\tflags: 0x%04x\n", km->flags);
	bcm_bprintf(b, "\th_bsscfg: %d\n", km->h_bsscfg);
	bcm_bprintf(b, "\th_scb: %d\n", km->h_scb);
	bcm_bprintf(b, "\th_notif: %p\n", km->h_notif);

	for (key_idx = 0; key_idx < km->max_keys; ++key_idx) {
		km_pvt_key_t *km_pvt_key;
		km_pvt_key = &km->keys[key_idx];
		if (!KM_VALID_KEY(km_pvt_key))
			continue;
		bcm_bprintf(b, "begin km_pvt_key@%d\n", key_idx);

		bcm_bprintf(b, "\tkey: %p\n", km_pvt_key->key);
		bcm_bprintf(b, "\tflags: 0x%04x\n", km_pvt_key->flags);
		if (km_pvt_key->flags & KM_FLAG_SCB_KEY)
			bcm_bprintf(b, "\tscb@%p: %s in band %u\n", km_pvt_key->u.scb,
				bcm_ether_ntoa(&km_pvt_key->u.scb->ea, eabuf),
				km_pvt_key->u.scb->bandunit);
		if (km_pvt_key->flags & KM_FLAG_BSS_KEY)
			bcm_bprintf(b, "\tbss@%p bssidx %d\n",
				km_pvt_key->u.bsscfg, WLC_BSSCFG_IDX(km_pvt_key->u.bsscfg));
		bcm_bprintf(b, "\tkey algo: %d\n", km_pvt_key->key_algo);
		bcm_bprintf(b, "end km_pvt_key@%d\n", key_idx);
	}

	bcm_bprintf(b, "begin km stats\n");
	bcm_bprintf(b, "\tnum def bss wep: %d\n", km->stats.num_def_bss_wep);
	bcm_bprintf(b, "\tnum sw keys (algo != none): %d\n", km->stats.num_sw_keys);
	bcm_bprintf(b, "\tnum (km) hw keys: %d\n", km->stats.num_hw_keys);
	bcm_bprintf(b, "\tnum num bss up: %d\n", km->stats.num_bss_up);
	bcm_bprintf(b, "\tnum num pktfetch: %d\n", km->stats.num_pkt_fetch);
	bcm_bprintf(b, "end km stats\n");

	km_dump_swkeys(km, b);
	km_hw_dump(km->hw, b, KM_KEY_DUMP_ALL);
#ifdef BRCMAPIVTW
	km_ivtw_dump(km->ivtw, b);
#endif

#ifdef	WL_GTK_CLASSID
	km_dump_classid(km, b);
#endif /* WL_GTK_CLASSID */

#ifdef WL_KEY_CACHE
	km_dump_key_cache(km, b);
#endif
	bcm_bprintf(b, "end keymgmt dump\n");
	return BCME_OK;
}

/* public interface */
void
BCMPAGEABLEFN(km_bsscfg_dump)(void *ctx, wlc_bsscfg_t *bsscfg, struct bcmstrbuf *b)
{
	keymgmt_t *km = (keymgmt_t *)ctx;
	km_bsscfg_t *bss_km;
	uint i;

	KM_DBG_ASSERT(KM_VALID(km) && bsscfg != NULL);
	bss_km = KM_BSSCFG(km, bsscfg);

	bcm_bprintf(b, "\twsec: 0x%08x\n", bss_km->wsec);
	for (i = 0; i < WLC_KEYMGMT_NUM_GROUP_KEYS; ++i) {
		bcm_bprintf(b, "\tdef_key_idx[%d]: %d\n", i, bss_km->key_idx[i]);
	}
	bcm_bprintf(b, "\ttx_key_id: %d\n", bss_km->tx_key_id);
	bcm_bprintf(b, "\tflags: %02x\n", bss_km->flags);

#ifdef MFP
	bcm_bprintf(b, "\tigtk_tx_key_id: %d\n", bss_km->igtk_tx_key_id);
	for (i = 0; i < WLC_KEYMGMT_NUM_BSS_IGTK; ++i) {
		bcm_bprintf(b, "\tigtk_key_idx[%d]: %d\n", i, bss_km->igtk_key_idx[i]);
	}
#endif

	/* Is this duplicate? */
	bcm_bprintf(b, "\ttkip_countermeasures: %d\n", wlc_keymgmt_tkip_cm_enabled(km, bsscfg));

	bcm_bprintf(b, "\ttkip_cm_detected: %d\n", bss_km->tkip_cm_detected);
	bcm_bprintf(b, "\ttkip_cm_blocked: %d\n", bss_km->tkip_cm_blocked);
	bcm_bprintf(b, "\talgo (cached): %d\n", bss_km->algo);
	bcm_bprintf(b, "\tscb key idx: %d\n", bss_km->scb_key_idx);
	bcm_bprintf(b, "\tamt idx: %d\n", bss_km->amt_idx);
}

void
BCMPAGEABLEFN(km_scb_dump)(void *ctx, scb_t *scb, struct bcmstrbuf *b)
{
	keymgmt_t *km = (keymgmt_t *)ctx;
	km_scb_t *scb_km;

	KM_DBG_ASSERT(KM_VALID(km) && scb != NULL);
	scb_km = KM_SCB(km, scb);

	bcm_bprintf(b, "\tflags 0x%04x\n", scb_km->flags);
	bcm_bprintf(b, "\tkey_idx %d\n", scb_km->key_idx);
	bcm_bprintf(b, "\tamt_idx %d\n", scb_km->amt_idx);
}

int
BCMATTACHFN(km_register_dump)(keymgmt_t *km)
{
	wlc_info_t *wlc;

	KM_DBG_ASSERT(KM_VALID(km));
	wlc = km->wlc;

	wlc_dump_add_fns(wlc, KM_MODULE_NAME, km_dump, NULL, km);
	wlc_dump_add_fns(wlc, "hwkeys", km_dump_hwkeys, NULL, km);
	wlc_dump_add_fns(wlc, "swkeys", km_dump_swkeys, NULL, km);
	wlc_dump_add_fns(wlc, "secalgo", km_dump_secalgo, NULL, km);
#ifdef WL_KEY_CACHE
	wlc_dump_add_fns(wlc, "key_cache", km_dump_key_cache, NULL, km);
#endif
	return BCME_OK;
};

#endif
