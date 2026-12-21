/*
 * Key Management Module km_hw Implementation - allocation support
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
 * $Id: km_hw_alloc.c 872950 2026-05-21 17:57:19Z $
 */

#include "km_hw_pvt.h"
#include "km_pvt.h"
#ifdef WL_MLO
#include <wlc_mlo.h>
#endif /* WL_MLO */

/* functions exported to km */
void
km_hw_amt_reserve(km_hw_t *hw, amt_idx_t amt_idx, size_t count, bool val)
{
	amt_idx_t end_idx;

	KM_DBG_ASSERT(KM_HW_AMT_IDX_VALID(hw, amt_idx));
	end_idx = amt_idx + (amt_idx_t)count;
	KM_ASSERT(KM_HW_AMT_IDX_VALID(hw, end_idx - 1));

	for (; amt_idx < end_idx; ++amt_idx) {
		if (val)
			setbit(hw->used_bmp, amt_idx);
		else
			clrbit(hw->used_bmp, amt_idx);
	}
}

bool
km_hw_amt_idx_isset(km_hw_t *hw, int amt_idx)
{
	if (isset(hw->used_bmp, amt_idx))
		return TRUE;
	return FALSE;
}

amt_idx_t
km_hw_amt_find_and_resrv(km_hw_t *hw)
{
	amt_idx_t amt_idx;
	for (amt_idx = 0; KM_HW_AMT_IDX_VALID(hw, amt_idx); ++amt_idx) {
		if (!km_hw_amt_idx_isset(hw, amt_idx))
			break;
	}
	if (KM_HW_AMT_IDX_VALID(hw, amt_idx)) {
		km_hw_amt_reserve(hw, amt_idx, 1, TRUE);
		return amt_idx;
	}
	return KM_HW_AMT_IDX_INVALID;
}

#ifdef ACKSUPR_MAC_FILTER
amt_idx_t
km_hw_amt_alloc_acksupr(km_hw_t *hw, scb_t *scb)
{
	int amt_idx = -1;
	uint16 attr;
	wlc_info_t *wlc = KM_HW_WLC(hw);

	attr = (AMT_ATTR_VALID | AMT_ATTR_A2);

	amt_idx = wlc_macfltr_find_and_add_addrmatch(wlc, SCB_BSSCFG(scb),
		&scb->ea, attr);
	if (amt_idx == BCME_NOTFOUND || !KM_HW_AMT_IDX_VALID(hw, amt_idx))
		return KM_HW_AMT_IDX_INVALID;

	km_hw_amt_reserve(hw, amt_idx, 1, TRUE);

	return amt_idx;
}
#endif /* ACKSUPR_MAC_FILTER */

amt_idx_t
km_hw_amt_find_free_idx(km_hw_t *hw, bool is_mlo_scb)
{
	amt_idx_t amt_idx = KM_HW_AMT_IDX_INVALID, start_idx = 0, end_idx = (hw->max_amt_users - 1);

	/* we expect hw to be initialized at this point */
	KM_DBG_ASSERT(KM_HW_VALID(hw) && !KM_HW_NEED_INIT(hw));

	if (is_mlo_scb) {
		for (amt_idx = end_idx; amt_idx >= start_idx; --amt_idx) {
			if (!isset(hw->used_bmp, amt_idx)) {
				break;
			}
		}
	} else {
		for (amt_idx = start_idx; amt_idx <= end_idx; ++amt_idx) {
			if (!isset(hw->used_bmp, amt_idx)) {
				break;
			}
		}
	}

	if (amt_idx > end_idx || !KM_HW_AMT_IDX_VALID(hw, amt_idx)) {
		amt_idx = KM_HW_AMT_IDX_INVALID;
	}

	return amt_idx;
}

amt_idx_t
km_hw_amt_alloc(km_hw_t *hw, const struct ether_addr *ea, bool is_mlo_scb)
{
	amt_idx_t  amt_idx;

	/* we expect hw to be initialized at this point */
	KM_DBG_ASSERT(KM_HW_VALID(hw) && !KM_HW_NEED_INIT(hw));

	amt_idx = km_hw_amt_find_free_idx(hw, is_mlo_scb);

	if (amt_idx != KM_HW_AMT_IDX_INVALID) {
		/* reserve the amt_idx and update */
		km_hw_amt_reserve(hw, amt_idx, 1, TRUE);
		hw_amt_update(hw, amt_idx, ea);
	}

	KM_HW_LOG(("wl%d: %s: %sVALID amt_idx:%d, is_mlo_scb:%d for "MACF"\n", KM_HW_UNIT(hw),
			__FUNCTION__, (KM_HW_AMT_IDX_VALID(hw, amt_idx) ? "" : "IN"), amt_idx,
			is_mlo_scb, CONST_ETHERP_TO_MACF(ea)));

	return amt_idx;
}

void
km_hw_amt_release(km_hw_t *hw, amt_idx_t *amt_idx)
{
	KM_DBG_ASSERT(amt_idx != NULL);

	if (!KM_HW_AMT_IDX_VALID(hw, *amt_idx))
		return;

#if defined(WET) || defined(WET_DONGLE)
	/* amt reservation support for wet */
	if (WET_ENAB(KM_HW_WLC(hw)) || WET_DONGLE_ENAB(KM_HW_WLC(hw))) {
		if (*amt_idx == WET_CLIENT_AMT_INDX) {
			/* for wet client, keep bit set in used_bmp, will
			 * use same bit again in next join attempt
			 */
			goto skip_clear_bmp_exit;
		}
	}
#endif /* WET || WET_DONGLE */
	km_hw_amt_reserve(hw, *amt_idx, 1, FALSE);

#if defined(WET) || defined(WET_DONGLE)
skip_clear_bmp_exit:
#endif /* WET || WET_DONGLE */
	hw_amt_update(hw, *amt_idx, NULL);
	*amt_idx = KM_HW_AMT_IDX_INVALID;
}

/* functions local to km_hw */
void
hw_amt_update(km_hw_t *hw, amt_idx_t amt_idx, const struct ether_addr *ea)
{
	uint16 amt_attr;

	if (!KM_HW_WLC(hw)->clk)
		return;

	amt_attr = wlc_clear_addrmatch(KM_HW_WLC(hw), amt_idx);
	if (isset(hw->used_bmp, amt_idx)) {
		amt_attr |= AMT_ATTR_VALID;
	} else {
		amt_attr &= ~AMT_ATTR_VALID;
	}

	if ((amt_attr & AMT_ATTR_VALID) && (ea != NULL))
		(void)wlc_set_addrmatch(KM_HW_WLC(hw), amt_idx, ea, amt_attr);
}

hw_idx_t
hw_idx_alloc_specific(km_hw_t *hw, hw_idx_t hw_idx, skl_idx_t skl_idx)
{
	if (!KM_HW_IDX_VALID(hw, hw_idx))
		return WLC_KEY_INDEX_INVALID;

	if (KM_HW_SKL_IDX(hw, hw_idx)  != KM_HW_SKL_IDX_INVALID)
		return WLC_KEY_INDEX_INVALID; /* in use */

	KM_ASSERT(KM_HW_SKL_IDX_VALID(hw, skl_idx));
	KM_HW_SKL_IDX(hw, hw_idx) = skl_idx;

	/* assuming caller allocated/updated any required amt */
	return hw_idx;
}

void
hw_idx_release(km_hw_t *hw, hw_idx_t hw_idx_start, size_t count,
	const struct ether_addr *ea)
{
	size_t i;
	BCM_REFERENCE(ea);
	for (i = 0; i < count; ++i) {
		hw_idx_t hw_idx;

		hw_idx = hw_idx_start + (hw_idx_t)i;
		if (!KM_HW_IDX_VALID(hw, hw_idx))
			break;
		KM_HW_SKL_IDX(hw, hw_idx) = KM_HW_SKL_IDX_INVALID;
	}
}

/* allocate a block of hw idx,  and assign all of them the same skl index.
 * always allocates a pairwise idx, followed by requested (count - 1)
 * contiguous group keys. this call is not used to allocate ibss peer
 * group keys.  assigns an skl index, reserves AMT if required. returns the
 * first h/w index (pairwise) assigned.
 */
hw_idx_t
hw_idx_alloc(km_hw_t *hw, size_t count, km_alloc_key_info_t *alloc_info)
{
	hw_idx_t hw_idx;
	hw_idx_t i = 0;
	hw_idx_t j;
	skl_idx_t skl_idx;
	amt_idx_t amt_idx;
	scb_t *scb = NULL;
	wlc_bsscfg_t *bsscfg = NULL;
	km_bsscfg_t *bss_km;
	bool at_end;
#ifdef WL_MLO
	bool is_mlo_scb = FALSE;
#endif /* WL_MLO */

	KM_HW_LOG(("wl%d: %s: req count %lu\n", KM_HW_UNIT(hw),
		__FUNCTION__, (unsigned long)count));

	KM_DBG_ASSERT(count != 0);

	hw_idx = WLC_KEY_INDEX_INVALID;
	amt_idx = KM_HW_AMT_IDX_INVALID;
	skl_idx = KM_HW_SKL_IDX_INVALID;

	/* for non-tx only alloc, skip default BSS slots, otherwise start at the end */
	at_end = (alloc_info == NULL);
	if (alloc_info) {
		scb = alloc_info->scb_info.scb;
		bsscfg = alloc_info->bss_info.bsscfg;
		KM_ASSERT(scb != NULL);
		KM_ASSERT(bsscfg != NULL);
#ifdef WL_MLO
		if (BSSCFG_IS_MLD(bsscfg) && SCB_MLO_CAP(scb)) {
			if (WLC_IS_MLC_MAIN(hw->wlc)) {
				at_end = 1;
				is_mlo_scb = TRUE;
			} else {
				wlc_mlo_get_scb_hw_idx(hw->wlc, bsscfg, scb, &hw_idx);
				KM_HW_LOG(("wl%d: %s: reserve hw index: %d for scb "MACF"\n",
					KM_HW_UNIT(hw), __FUNCTION__,
					hw_idx, ETHER_TO_MACF(scb->ea)));
				goto have_hw_idx;
			}
		}
#endif /* WL_MLO */
	}

	i = (at_end ?
#ifdef WL_MLO
	/* Reserve (WLC_KEYMGMT_NUM_GROUP_KEYS * WLC_MAXBSSCFG) from end
	 * for group keys of virtual interfaces.
	 */
	is_mlo_scb ? (hw->max_idx - (hw_idx_t)count - WLC_KEYMGMT_NUM_BSS_HW_KEYS * WLC_MAXBSSCFG) :
#endif /* WL_MLO */
		(hw->max_idx - (hw_idx_t)count) : WLC_KEYMGMT_NUM_BSS_HW_KEYS);
	do {
		size_t num_found = 0;
		for (j = 0; j < (hw_idx_t)count && num_found < count; ++j) {
			hw_idx_t slot;
			skl_idx_t slot_skl;

			slot = i + j;
			if (!KM_HW_IDX_VALID(hw, slot))
				break;

			/* a slot with valid skl or tx only is allocated */
			slot_skl = KM_HW_SKL_IDX(hw, slot);
			if (KM_HW_SKL_IDX_VALID(hw, slot_skl) ||
				(slot_skl == KM_HW_SKL_IDX_TXONLY)) {
				j++;
				break;
			}
			num_found++;
		}

		if (num_found == count) {
			hw_idx = i;
			break;
		}

		i = at_end ? (i - 1) : (i + j);
	} while (at_end ? (i >= WLC_KEYMGMT_NUM_BSS_HW_KEYS) : KM_HW_IDX_VALID(hw, i));

#ifdef WL_MLO
have_hw_idx:
#endif /* WL_MLO */
	if (hw_idx == WLC_KEY_INDEX_INVALID)
		goto done;

	if (!alloc_info) { /* tx only keys */
		skl_idx = KM_HW_SKL_IDX_TXONLY;
		goto set_skl;
	}

	amt_idx = km_scb_amt_alloc(KM_HW_KM(hw), scb);

	if (bsscfg && BSSCFG_STA(bsscfg) && !KM_HW_IS_DEFAULT_BSSCFG(hw, bsscfg)) {
		bss_km = KM_BSSCFG(KM_HW_KM(hw), bsscfg);

		if (bss_km->amt_idx != KM_HW_AMT_IDX_INVALID)
			amt_idx = bss_km->amt_idx;
	}

	if (!KM_HW_AMT_IDX_VALID(hw, amt_idx)) {
		hw_idx = WLC_KEY_INDEX_INVALID;
		goto done;
	}

	KM_DBG_ASSERT(isset(hw->used_bmp, amt_idx));
	skl_idx =  amt_idx + WLC_KEYMGMT_NUM_GROUP_KEYS;

set_skl:
	for (j = 0; j < count; ++j) {
		KM_HW_SKL_IDX(hw, hw_idx + j) = skl_idx;
	}

done:
	KM_HW_LOG(("wl%d: %s: hw idx %d skl %d amt %d "
		"at_end %d\n", KM_HW_UNIT(hw), __FUNCTION__,
		hw_idx, skl_idx, amt_idx, at_end));
	return hw_idx;
}

bool
hw_idx_delete_ok(km_hw_t *hw, hw_idx_t hw_idx, const km_alloc_key_info_t *info)
{
	int i;
	bool ok = TRUE;

	KM_DBG_ASSERT(hw_idx != WLC_KEY_INDEX_INVALID);

	do {

		/* scb keys of default bss on a infra sta are okay to delete */
		if ((info->bss_info.bsscfg->BSS) && (hw_idx == info->scb_info.hw_idx) &&
			BSSCFG_STA(info->bss_info.bsscfg) &&
			KM_HW_IS_DEFAULT_BSSCFG(hw, info->bss_info.bsscfg)) {
				break;
		}

		/* valid scb h/w idx that is not being deleted, not okay to delete */
		if (info->scb_info.hw_idx != WLC_KEY_INDEX_INVALID) {
			if (hw_idx != info->scb_info.hw_idx) {
				ok = FALSE;
				break;
			}
		}

		/* if sta group keys are allocated, not okay if there is another valid one */
		if (KM_HW_BSSCFG_NEED_STA_GROUP_KEYS(hw, info->bss_info.bsscfg)) {
			/* valid bss h/w idx that is not being deleted, not okay to delete */
			for (i = 0; i < WLC_KEYMGMT_NUM_GROUP_KEYS; ++i) {
				if (info->bss_info.hw_idx[i] != WLC_KEY_INDEX_INVALID) {
					if (hw_idx !=  info->bss_info.hw_idx[i]) {
						ok = FALSE;
						break;
					}
				}
			}
			if (!ok)
				break;
		}

	} while (0);

	return ok;
}

/* compute and return the h/w idx to use in skl from alloc_info */
void
hw_get_hw_idx_from_alloc_info(km_hw_t *hw, const wlc_key_info_t *key_info,
	km_alloc_key_info_t *alloc_info, hw_idx_t *out_hw_idx)
{
	int i;
	hw_idx_t hw_idx;

	KM_DBG_ASSERT(out_hw_idx != NULL && key_info != NULL && alloc_info != NULL);

	hw_idx = alloc_info->scb_info.hw_idx;
	if (hw_idx != WLC_KEY_INDEX_INVALID)
		goto done;

	KM_DBG_ASSERT(alloc_info->bss_info.bsscfg != NULL);

	/* for default BSS use h/w idx index from bss keys only if rx is allowed */
	if (WLC_KEY_IS_DEFAULT_BSS(key_info)) {
		if (WLC_KEY_RX_ALLOWED(key_info))
			hw_idx = alloc_info->bss_info.hw_idx[key_info->key_id];
		goto done;
	}

	/* No hw idx for skl AP group key for non-default BSS */
	if (WLC_KEY_IS_AP(key_info)) {
		if (!WLC_KEY_IS_PAIRWISE(key_info) && WLC_KEY_RX_ALLOWED(key_info))
			hw_idx = alloc_info->bss_info.hw_idx[key_info->key_id];
		goto done;
	}

	if (KM_HW_BSSCFG_NEED_STA_GROUP_KEYS(hw, alloc_info->bss_info.bsscfg)) {
		for (i = 0; i < WLC_KEYMGMT_NUM_GROUP_KEYS; ++i) {
			if (alloc_info->bss_info.hw_idx[i] != WLC_KEY_INDEX_INVALID) {
				KM_ASSERT(WLC_KEY_ID_IS_STA_GROUP(i));
				hw_idx = alloc_info->bss_info.hw_idx[i] - i;
				KM_DBG_ASSERT(KM_HW_IDX_VALID(hw, hw_idx));
				break;
			}
		}
	}

done:
	*out_hw_idx = hw_idx;
}

const struct ether_addr*
hw_amt_get_addr(km_hw_t *hw, const wlc_key_info_t *key_info,
	const wlc_bsscfg_t *bsscfg, const scb_t *scb)
{
	const struct ether_addr *ea;
	BCM_REFERENCE(hw);

	ea = &key_info->addr;
	if (ETHER_ISNULLADDR(ea)) {
		if (scb != NULL)    /* STA group keys */
			ea = &scb->ea;
		else
			ea = &bsscfg->BSSID;
	}

	return ea;
}
