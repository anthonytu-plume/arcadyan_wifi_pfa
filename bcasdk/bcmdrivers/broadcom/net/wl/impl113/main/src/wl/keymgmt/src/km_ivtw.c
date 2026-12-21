/*
 * Key Management Module Implementation - replay/iv trace window support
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
 * $Id: km_ivtw.c 879501 2026-09-24 02:24:58Z $
 */

#include "km.h"
#include "km_key.h"

#ifdef BRCMAPIVTW
#include <wlc_ampdu_rx.h>
#include <wlc_scb.h>
#include "km_ivtw.h"
#include "wlc_keymgmt.h"

#define IVTW_VALID(_ivtw) ((_ivtw) != NULL)
#define IVTW_LOG(args) KM_LOG(args)
#define IVTW_NONE(args) KM_NONE(args)
#define IVTW_ERR(args) WL_ERROR(args)
#define IVTW_WLC(_ivtw) ((_ivtw)->wlc)
#define IVTW_UNIT(_ivtw) WLCWLUNIT(IVTW_WLC(_ivtw))
#define IVTW_KM(_ivtw) (IVTW_WLC(_ivtw)->keymgmt)
#define IVTW_OSH(_ivtw) IVTW_WLC(_ivtw)->osh
#define IVTW_PUB(_ivtw) IVTW_WLC(_ivtw)->pub
#define IVTW_NUM_RX_SEQ(_ivtw) (IVTW_PUB(_ivtw)->tunables->num_rxivs)

#if defined(DONGLEBUILD) && !defined(BCMROMBUILD)
/* #define IVTW_DONGLE_DEBUGGING */
#endif /* DONGLEBUILD  && !BCMROMBUILD */

#ifdef IVTW_DONGLE_DEBUGGING
#undef IVTW_ERR
#define IVTW_ERR(args) printf args
#undef IVTW_LOG
#define IVTW_LOG(args) printf args
#endif /* IVTW_DONGLE_DEBUGGING */

#define IVTW_SEQ_TO_U64(_seq) ((km_uint64_t)(uint32)ltoh32_ua(_seq) | \
	((km_uint64_t)(ltoh16_ua((const uint8 *)(_seq) + 4)) << 32))

#define U64_TO_IVTW_SEQ(_val, _seq) {\
	htol32_ua_store((km_uint64_t)(_val) & 0xffffffff, (uint8 *)(_seq)); \
	htol16_ua_store((((km_uint64_t)(_val) & 0x0000ffff00000000ULL) >> 32), \
		(uint8 *)(_seq) + 4); \
}

/* On reset there can still be RX packets to be processed. Reset on first replay detection with
 * a max number of packets defined by:
 */
#define IVTW_INITIAL_RESET_COUNT	256

struct ivtw_key_info {
	uint16			reset_count;
	uint16			scb_flowid;
	ivtw_seq_info_t		seq_info[1];
};
typedef struct ivtw_key_info ivtw_key_info_t;

/* key info size for group keys */
#define SIZEOF_IVTW_KEY_INFO(_ivtw) (OFFSETOF(ivtw_key_info_t, seq_info) +\
	IVTW_NUM_RX_SEQ(_ivtw) * sizeof(ivtw_seq_info_t))
/* key info size for client keys */
#define SIZEOF_IVTW_SCB_KEY_INFO(_ivtw) (OFFSETOF(ivtw_key_info_t, seq_info))
#define GROUP_KEY_IDX(_km, _keyidx) km_key_group(_km, _keyidx)
#define IVTW_WINDOW_SIZE(twsize) (CEIL(twsize, NBBY))

#define SCB_RESET_SEQ_INFO_ALGO(_seq_info) \
	(_seq_info).head = 0;

#define SCB_RESET_SEQ_INFO(_ivtw, _scb_seq_info) \
	{\
		KM_DBG_ASSERT(!_scb_seq_info.seq_info.is_dyn); \
		bzero(&_scb_seq_info, sizeof(_scb_seq_info)); \
		_scb_seq_info.seq_info.window = &_scb_seq_info._window[0]; \
		_scb_seq_info.seq_info.wstart = 1; \
		_scb_seq_info.seq_info.ivtw_twsize = IVTW_WIN_SZ; \
		SCB_RESET_SEQ_INFO_ALGO(_scb_seq_info.seq_info) \
	}
#define IVTW_MFP_INS(_ivtw) (IVTW_NUM_RX_SEQ(_ivtw) - 1)

struct km_ivtw {
	wlc_info_t		*wlc;
	int			mode; 			/* ON, OFF or AUTO */
	uint16			max_keys;
	ivtw_key_info_t		**key_info; 		/* 0..max_keys - 1 */
	uint16			ivtw_twsize_max;	/* Maximum tw size */
};
typedef struct km_ivtw ivtw_t;

/* Macro to retrieve seq_info based on index */
ivtw_seq_info_t * km_ivtw_seq_info(km_ivtw_t *ivtw, wlc_key_index_t key_idx, uint8 ins,
		bool create);
/* Macro to retrive and allocate seq_info if it has not been allocated */
#define IVTW_SEQ_INFO_GET(_ivtw, _key_idx, _ins) km_ivtw_seq_info(_ivtw, _key_idx, _ins, TRUE)

static int km_ivtw_alloc_seq_info_window(km_ivtw_t *ivtw, ivtw_key_info_t *ivtw_key_info);
static void km_ivtw_free_seq_info_window(km_ivtw_t *ivtw, ivtw_key_info_t *ivtw_key_info,
		uint16 keyidx);
static int km_ivtw_alloc_scb_dyn_window(km_ivtw_t *ivtw, ivtw_scb_seq_info_t *scb_seq_info,
		uint16 twsize);
static void km_ivtw_free_scb_dyn_window(km_ivtw_t *ivtw, ivtw_scb_seq_info_t *scb_seq_info);
static km_uint64_t ivtw_advance_wstart(const ivtw_seq_info_t *seq_info);

int
km_ivtw_set(km_ivtw_t *ivtw, wlc_key_info_t *key_info, int ins,
	const uint8 *rx_seq, size_t seq_len) {

	ivtw_key_info_t *ivtw_key_info;
	ivtw_seq_info_t *seq_info;
	km_uint64_t lb;
	km_uint64_t rx;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	KM_DBG_ASSERT(key_info != NULL);
	KM_DBG_ASSERT(key_info->key_idx < ivtw->max_keys);
	KM_DBG_ASSERT(ins <  IVTW_NUM_RX_SEQ(ivtw));

	ivtw_key_info = ivtw->key_info[key_info->key_idx];
	if (!ivtw_key_info) {
		return BCME_BADKEYIDX;
	}

	seq_info = IVTW_SEQ_INFO_GET(ivtw, key_info->key_idx, ins);
	if (!seq_info) {
		IVTW_ERR(("wl%d %s invalid keyidx %d prio %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, key_info->key_idx, ins));
		return BCME_BADKEYIDX;
	}
	lb = seq_info->wstart;
	rx = IVTW_SEQ_TO_U64(rx_seq);
	if (!rx) {
		return BCME_OK;
	}
	if (rx < lb) {
		return BCME_REPLAY;
	}

	km_ivtw_update(ivtw, key_info, ins, rx_seq, seq_len, TRUE, FALSE);

	return BCME_OK;
}

int
km_ivtw_get(km_ivtw_t *ivtw, wlc_key_info_t *key_info, int ins,
	uint8 *seq, size_t seq_len)
{
	ivtw_key_info_t *ivtw_key_info;
	ivtw_seq_info_t *seq_info;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	KM_DBG_ASSERT(key_info != NULL);
	KM_DBG_ASSERT(key_info->key_idx < ivtw->max_keys);
	KM_DBG_ASSERT(ins < IVTW_NUM_RX_SEQ(ivtw));

	if (seq_len < KEY_SEQ_SIZE) {
		return BCME_BUFTOOSHORT;
	}

	ivtw_key_info = ivtw->key_info[key_info->key_idx];
	if (!ivtw_key_info) {
		return BCME_BADKEYIDX;
	}

	/* read-only lookup: don't allocate if wstart not yet initialized */
	seq_info = km_ivtw_seq_info(ivtw, key_info->key_idx, (uint8)ins, FALSE);
	if (!seq_info) {
		bzero(seq, seq_len);
		return BCME_OK;
	}

	U64_TO_IVTW_SEQ(seq_info->wstart, seq);

	return BCME_OK;
}

int
km_ivtw_get_highest_pn(km_ivtw_t *ivtw, wlc_key_info_t *key_info, int ins,
	uint8 *seq, size_t seq_len)
{
	ivtw_key_info_t *ivtw_key_info;
	ivtw_seq_info_t *seq_info;
	km_uint64_t highest_rx;
	int rx_off;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	KM_DBG_ASSERT(key_info != NULL);
	KM_DBG_ASSERT(key_info->key_idx < ivtw->max_keys);
	KM_DBG_ASSERT(ins < IVTW_NUM_RX_SEQ(ivtw));

	if (seq_len < KEY_SEQ_SIZE) {
		return BCME_BUFTOOSHORT;
	}

	ivtw_key_info = ivtw->key_info[key_info->key_idx];
	if (!ivtw_key_info) {
		return BCME_BADKEYIDX;
	}

	/* read-only lookup: don't allocate if wstart not yet initialized */
	seq_info = km_ivtw_seq_info(ivtw, key_info->key_idx, (uint8)ins, FALSE);
	if (!seq_info) {
		bzero(seq, seq_len);
		return BCME_OK;
	}

	highest_rx = 0;

	/* Scan circular bit buffer top-down from highest possible offset */
	if (seq_info->window && seq_info->ivtw_twsize) {
		for (rx_off = (int)seq_info->ivtw_twsize - 1; rx_off >= 0; rx_off--) {
			uint32 circ_idx = (seq_info->head + (uint32)rx_off) &
				(seq_info->ivtw_twsize - 1);
			if (seq_info->window[circ_idx >> 3] & (1u << (circ_idx & 7))) {
				highest_rx = seq_info->wstart + (km_uint64_t)rx_off;
				break;
			}
		}
	}

	if (!highest_rx && seq_info->wstart > 1) {
		highest_rx = seq_info->wstart;
	}

	U64_TO_IVTW_SEQ(highest_rx, seq);

	return BCME_OK;
}

/* public interface */
km_ivtw_t*
BCMATTACHFN(km_ivtw_attach)(wlc_info_t *wlc, wlc_keymgmt_t *km)
{
	ivtw_t *ivtw;
	int err = BCME_OK;

	KM_DBG_ASSERT(wlc != NULL && km != NULL);

	ivtw = (ivtw_t *)MALLOCZ(wlc->osh, sizeof(ivtw_t));
	if (!ivtw) {
		err = BCME_NORESOURCE;
		goto done;
	}

	ivtw->wlc = wlc;
	ivtw->max_keys = km_get_max_keys(km) & 0xffff;
	/* default is mode auto, but not enabled */
	ivtw->mode = AUTO;
	ivtw->ivtw_twsize_max = MIN(2u * wlc_ampdu_rx_get_ba_max_rx_wsize(wlc->ampdu_rx),
			IVTW_WIN_MAX);

	ivtw->key_info = (ivtw_key_info_t **)MALLOCZ(wlc->osh,
		(sizeof(ivtw_key_info_t *) * ivtw->max_keys));
	if (!ivtw->key_info) {
		err = BCME_NORESOURCE;
		goto done;
	}

done:
	if (err != BCME_OK) {
		km_ivtw_detach(&ivtw);
		KM_DBG_ASSERT(ivtw == NULL);
	}

	IVTW_LOG(("wl%d: %s: allocated ivtw@%p status %d\n", WLCWLUNIT(wlc), __FUNCTION__,
		ivtw, err));
	return ivtw;
}

void
BCMATTACHFN(km_ivtw_detach)(km_ivtw_t **in_ivtw)
{
	ivtw_t *ivtw;
	if (!in_ivtw || !(*in_ivtw))
		return;

	ivtw = *in_ivtw;
	*in_ivtw = NULL;

	if (ivtw->key_info) {
		int i;
		for (i = 0; i < ivtw->max_keys; ++i) {
			ivtw_key_info_t *ivtw_key_info;
			ivtw_key_info = ivtw->key_info[i];
			if (!ivtw_key_info)
				continue;

			km_ivtw_free_seq_info_window(ivtw, ivtw_key_info, i);
			if (GROUP_KEY_IDX(IVTW_KM(ivtw), i)) {
				DVMFREE(IVTW_OSH(ivtw), ivtw_key_info,
					SIZEOF_IVTW_KEY_INFO(ivtw));
			} else {
				DVMFREE(IVTW_OSH(ivtw), ivtw_key_info,
					SIZEOF_IVTW_SCB_KEY_INFO(ivtw));
			}
		}
		MFREE(IVTW_OSH(ivtw), ivtw->key_info,
			(sizeof(ivtw_key_info_t *) * ivtw->max_keys));
	}
	MFREE(IVTW_OSH(ivtw), ivtw, sizeof(ivtw_t));
}

int km_ivtw_get_mode(km_ivtw_t *ivtw)
{
	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	return ivtw->mode;
}

int km_ivtw_set_mode(km_ivtw_t *ivtw, int val)
{
	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	if (val != AUTO && val != OFF && val != ON)
		return BCME_RANGE;
	ivtw->mode = val;
	return BCME_OK;
}

static int
km_ivtw_alloc_seq_info_window(km_ivtw_t *ivtw, ivtw_key_info_t *ivtw_key_info)
{
	ivtw_seq_info_t *seq_info;
	uint window_malloc_size;
	uint total_malloc_size;
	uint8 *window;
	int i;

	window_malloc_size = IVTW_WINDOW_SIZE(ivtw->ivtw_twsize_max);
	total_malloc_size = window_malloc_size * IVTW_NUM_RX_SEQ(ivtw);
	window = (uint8*)DVMALLOCZ(IVTW_OSH(ivtw), total_malloc_size);

	if (!window) {
		return BCME_NOMEM;
	}
	/* init tw for all seq/iv, group keys only */
	for (i = 0; i < IVTW_NUM_RX_SEQ(ivtw); ++i) {
		seq_info = &ivtw_key_info->seq_info[i];

		/* Initialize window size to be 2 X max rx ba window size */
		seq_info->window = &window[i * window_malloc_size];

		/* Set the negotiated tw size to max value in the begining */
		seq_info->ivtw_twsize = ivtw->ivtw_twsize_max;
		seq_info->wstart = 1;
		SCB_RESET_SEQ_INFO_ALGO(*seq_info)
	}
	/** coverity[leaked_storage]
	 * Not visible to coverity but the allocated variable 'window' is passed as &window[0] in
	 * the loop via seq_info->window (which itself is from ivtw_key_info in the heap) to be
	 * freed later by km_ivtw_free_seq_info_window().
	 */
	return BCME_OK;
}

static void
km_ivtw_free_seq_info_window(km_ivtw_t *ivtw, ivtw_key_info_t *ivtw_key_info, uint16 keyidx)
{
	scb_t *ivtw_scb;

	KM_ASSERT(ivtw_key_info);
	if (GROUP_KEY_IDX(IVTW_KM(ivtw), keyidx)) {
		uint window_malloc_size;
		uint total_malloc_size;
		uint8 *window;

		window = ivtw_key_info->seq_info[0].window;
		if (!window) {
			return;
		}

		window_malloc_size = IVTW_WINDOW_SIZE(ivtw->ivtw_twsize_max);
		total_malloc_size = window_malloc_size * IVTW_NUM_RX_SEQ(ivtw);

		DVMFREE(IVTW_OSH(ivtw), window, total_malloc_size);
		return;
	}

	ivtw_scb = wlc_scb_flowid_lookup(ivtw->wlc, ivtw_key_info->scb_flowid);
	if (ivtw_scb) {
		int i;
		rx_flow_data_t *rxflow;

		for (i = 0; i < (IVTW_NUM_RX_SEQ(ivtw) - 1); i++) {
			/* Free dynamic window before disabling IVTW user.
			 * This is necessary even if other users (e.g., AMPDU) keep
			 * the rxflow alive. The subsequent RXFLOW_FREE() will disable
			 * the IVTW user and free the rxflow only if all users are
			 * disabled.
			 */
			rxflow = SCB_RXFLOW_USER(ivtw->wlc, ivtw_scb, i, RX_FLOW_IVTW);
			if (rxflow) {
				km_ivtw_free_scb_dyn_window(ivtw, &rxflow->ivtw_seq_info);
				RXFLOW_FREE(ivtw->wlc, ivtw_scb, i, RX_FLOW_IVTW);
			}
		}
	}
}

/* Allocate dynamic window for SCB rxflow entry when needed for BA512/BA1024
 *
 * Called in two scenarios:
 *   1. Initial BA negotiation: rxflow freed by ampdu_cleanup_tid_resp before a
 *      new ADDBA is processed, so dyn_window is always NULL.
 *   2. Window resize (dyn->larger-dyn): caller frees the old dynamic window
 *      via km_ivtw_free_scb_dyn_window first, resetting to static, then calls
 *      this function to re-promote to the new larger size.
 * In both cases dyn_window is NULL (is_dyn=0) when this is called.
 *
 * Returns:
 *   BCME_OK - Success
 *   BCME_NOMEM - Dynamic allocation failed; caller must treat as fatal
 */
static int
km_ivtw_alloc_scb_dyn_window(km_ivtw_t *ivtw, ivtw_scb_seq_info_t *scb_seq_info, uint16 twsize)
{
	uint window_buf_size;
	uint8 *dyn_window;

	KM_ASSERT(scb_seq_info);
	KM_ASSERT(!scb_seq_info->seq_info.is_dyn);
	KM_ASSERT(scb_seq_info->seq_info.window == &scb_seq_info->_window[0]);
	KM_ASSERT(twsize > scb_seq_info->seq_info.ivtw_twsize);

	/* Calculate the size needed for the requested twsize */
	window_buf_size = IVTW_WINDOW_SIZE(twsize);

	/* Need dynamic allocation for larger window (BA512/BA1024) */
	dyn_window = (uint8*)DVMALLOCZ(IVTW_OSH(ivtw), window_buf_size);
	if (!dyn_window) {
		IVTW_ERR(("wl%d: %s: failed to allocate %d bytes\n",
			IVTW_UNIT(ivtw), __FUNCTION__, window_buf_size));
		return BCME_NOMEM;
	}

	scb_seq_info->seq_info.is_dyn = 1;
	scb_seq_info->seq_info.ivtw_twsize = twsize;
	scb_seq_info->seq_info.window = dyn_window;

	IVTW_LOG(("wl%d: %s: allocated dynamic window of %d bytes\n",
		IVTW_UNIT(ivtw), __FUNCTION__, window_buf_size));
	return BCME_OK;
}

/* Free dynamic window for SCB rxflow entry */
static void
km_ivtw_free_scb_dyn_window(km_ivtw_t *ivtw, ivtw_scb_seq_info_t *scb_seq_info)
{
	KM_ASSERT(scb_seq_info);

	if (scb_seq_info->seq_info.is_dyn) {
		uint window_size = IVTW_WINDOW_SIZE(scb_seq_info->seq_info.ivtw_twsize);

		DVMFREE(IVTW_OSH(ivtw), scb_seq_info->seq_info.window, window_size);
		scb_seq_info->seq_info.is_dyn = 0;
		SCB_RESET_SEQ_INFO(ivtw, (*scb_seq_info));
	}
}

int
km_ivtw_enable(km_ivtw_t *ivtw, wlc_key_index_t key_idx, bool enable, scb_t* ivtw_scb)
{
	ivtw_key_info_t **ivtw_key_info;
	bool is_enabled = FALSE;
	int err = BCME_OK, key_info_sz;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));

	if (key_idx >= ivtw->max_keys) {
		err = BCME_BADKEYIDX;
		goto done;
	}

	switch (ivtw->mode) {
	case ON:
		enable = TRUE; break;
	case OFF:
		enable = FALSE; break;
	case AUTO:
		break;
	}

	ivtw_key_info = &ivtw->key_info[key_idx];
	is_enabled = ((*ivtw_key_info) != NULL);

	key_info_sz = (GROUP_KEY_IDX(IVTW_KM(ivtw), key_idx)) ?
		SIZEOF_IVTW_KEY_INFO(ivtw) : SIZEOF_IVTW_SCB_KEY_INFO(ivtw);

	if (enable == is_enabled) {
		goto done;
	} else if (!enable) {
		KM_ASSERT(*ivtw_key_info != NULL);
		if (!*ivtw_key_info)
			goto done;

		km_ivtw_free_seq_info_window(ivtw, *ivtw_key_info, key_idx);

		DVMFREE(IVTW_OSH(ivtw), *ivtw_key_info, key_info_sz);
		*ivtw_key_info = NULL;
		goto done;
	}

	/* need to enable */
	KM_ASSERT(*ivtw_key_info == NULL);

	*ivtw_key_info = (ivtw_key_info_t *)DVMALLOCZ(IVTW_OSH(ivtw), key_info_sz);
	if (!(*ivtw_key_info)) {
		err = BCME_NOMEM;
		goto done;
	}

	/* init tw for seq/iv, it is needed for group keys only */
	if (GROUP_KEY_IDX(IVTW_KM(ivtw), key_idx)) {
		if (km_ivtw_alloc_seq_info_window(ivtw, *ivtw_key_info) != BCME_OK) {
			DVMFREE(IVTW_OSH(ivtw), *ivtw_key_info, key_info_sz);
			*ivtw_key_info = NULL;
			err = BCME_NOMEM;
		} else {
			/* no scb for group keys */
			(*ivtw_key_info)->scb_flowid = WLC_SCB_FLOWID_INVALID(ivtw->wlc);
		}
		goto done;
	}

	/* Init mfp seq/iv */
	KM_ASSERT(ivtw_scb);
	KM_ASSERT(WLC_SCB_FLOWID_VALID(ivtw->wlc, SCB_FLOWID(ivtw_scb)));
#if defined(MFP)
	SCB_RESET_SEQ_INFO(ivtw, SCB_MFP_SEQ_INFO(ivtw_scb));
#endif /* MFP */
	(*ivtw_key_info)->scb_flowid = SCB_FLOWID(ivtw_scb);

done:
	IVTW_LOG(("wl%d: %s: key index %d %s status %d enable %d was enabled %d\n",
		IVTW_UNIT(ivtw), __FUNCTION__, key_idx,
		GROUP_KEY_IDX(IVTW_KM(ivtw), key_idx) ? "(group_key)":"", err, enable, is_enabled));
	return err;
}

int
km_ivtw_reset(km_ivtw_t *ivtw,  wlc_key_index_t key_idx, wlc_keymgmt_event_t event)
{
	int err = BCME_OK;
	ivtw_key_info_t *ivtw_key_info;
	bool enabled = FALSE;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	if (key_idx >= ivtw->max_keys) {
		err = BCME_BADKEYIDX;
		goto done;
	}

	ivtw_key_info = ivtw->key_info[key_idx];
	enabled = (ivtw_key_info != NULL);
	if (!enabled)
		goto done;

	/* Set the reset_count only in case of rekey */
	if (event == WLC_KEYMGMT_EVENT_KEY_UPDATED) {
		ivtw_key_info->reset_count = IVTW_INITIAL_RESET_COUNT;
	}

done:
	IVTW_LOG(("wl%d: %s: key index %d status %d enabled %d\n",
		IVTW_UNIT(ivtw), __FUNCTION__, key_idx, err, enabled));
	return err;
}

/* ==============================================================================
 * 2. CBB (Circular Bit-Buffer) Algorithm Implementation
 * ==============================================================================
 */

static bool
km_ivtw_cbb_is_replay(ivtw_seq_info_t *seq_info, km_uint64_t rx)
{
	km_uint64_t lb = seq_info->wstart;
	km_int64_t rx_off = (km_int64_t)(rx - lb);

	if (rx_off < 0) {
		return TRUE;
	} else if (rx_off < seq_info->ivtw_twsize) {
		uint32 circ_idx = (seq_info->head + rx_off) & (seq_info->ivtw_twsize - 1);
		return (seq_info->window[circ_idx >> 3] & (1 << (circ_idx & 7))) != 0;
	} else {
		return FALSE;
	}
}

static void
km_ivtw_cbb_update(ivtw_seq_info_t *seq_info, km_uint64_t rx, bool chained)
{
	km_uint64_t lb = seq_info->wstart;
	km_uint64_t hb = lb + seq_info->ivtw_twsize - 1;

	if (rx < lb) {
		return;
	}

	if (rx > hb) {
		km_uint64_t new_lb = rx - (seq_info->ivtw_twsize - 1);
		km_uint64_t slide = new_lb - lb;

		if (slide >= seq_info->ivtw_twsize) {
			bzero(seq_info->window, seq_info->ivtw_twsize >> 3);
			seq_info->head = 0;
		} else {
			uint32 start_idx = seq_info->head;
			uint32 end_idx = (seq_info->head + slide) & (seq_info->ivtw_twsize - 1);

			if (slide >= 8 && (start_idx & 7) == 0) {
				uint32 byte_count = (uint32)(slide >> 3);
				uint32 start_byte = start_idx >> 3;

				if (end_idx > start_idx) {
					bzero(&seq_info->window[start_byte], byte_count);
				} else {
					uint32 first_chunk =
						(seq_info->ivtw_twsize >> 3) - start_byte;
					bzero(&seq_info->window[start_byte], first_chunk);
					bzero(&seq_info->window[0], byte_count - first_chunk);
				}

				uint32 remaining = (uint32)(slide & 7);
				uint32 i;
				for (i = (uint32)slide - remaining; i < slide; i++) {
					uint32 clear_idx =
						(seq_info->head + i) & (seq_info->ivtw_twsize - 1);
					seq_info->window[clear_idx >> 3] &= ~(1 << (clear_idx & 7));
				}
			} else {
				uint32 i;
				for (i = 0; i < slide; i++) {
					uint32 clear_idx =
						(seq_info->head + i) & (seq_info->ivtw_twsize - 1);
					seq_info->window[clear_idx >> 3] &= ~(1 << (clear_idx & 7));
				}
			}
			seq_info->head = (seq_info->head + slide) & (seq_info->ivtw_twsize - 1);
		}
		seq_info->wstart = new_lb;
		lb = new_lb;
	}

	km_int64_t rx_off = (km_int64_t)(rx - lb);
	uint32 circ_idx = (seq_info->head + rx_off) & (seq_info->ivtw_twsize - 1);
	seq_info->window[circ_idx >> 3] |= (1 << (circ_idx & 7));

	if (chained) {
		while (rx_off-- > 0) {
			uint32 back_idx = (seq_info->head + rx_off) & (seq_info->ivtw_twsize - 1);
			uint8 *bp = &seq_info->window[back_idx >> 3];
			uint8 bmask = (1 << (back_idx & 7));
			if (*bp & bmask) {
				break;
			}
			*bp |= bmask;
		}
	}
}

bool
km_ivtw_is_replay(km_ivtw_t *ivtw, wlc_key_info_t *key_info, int ins,
	uint8 *key_seq, const uint8 *rx_seq, size_t seq_len)
{
	ivtw_key_info_t *ivtw_key_info;
	ivtw_seq_info_t *seq_info;
	bool replay;
	km_uint64_t rx;
	int i;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	KM_DBG_ASSERT(key_info != NULL);
	KM_DBG_ASSERT(key_info->key_idx < ivtw->max_keys);
	KM_DBG_ASSERT(ins <  IVTW_NUM_RX_SEQ(ivtw));

	ivtw_key_info = ivtw->key_info[key_info->key_idx];
	if (!ivtw_key_info) {
		IVTW_LOG(("wl%d: %s: key index %d no ivtw key info or not enabled\n",
			IVTW_UNIT(ivtw), __FUNCTION__, key_info->key_idx));
		key_info->flags &= ~WLC_KEY_FLAG_USE_IVTW;
		return !km_key_seq_less(key_seq, rx_seq, seq_len);
	}

	seq_info = IVTW_SEQ_INFO_GET(ivtw, key_info->key_idx, ins);
	if (!seq_info) {
		IVTW_ERR(("wl%d %s invalid keyidx %d prio %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, key_info->key_idx, ins));
		return TRUE;
	}
	rx = IVTW_SEQ_TO_U64(rx_seq);

	replay = km_ivtw_cbb_is_replay(seq_info, rx);

	IVTW_LOG(("wl%d: %s: replay %d - rx 0x%x.0x%x lb 0x%x.0x%x window size %d\n",
		IVTW_UNIT(ivtw), __FUNCTION__, replay,
		(uint32)((rx >> 32) & 0xffffffff), (uint32)(rx & 0xffffffff),
		(uint32)((seq_info->wstart >> 32) & 0xffffffff),
		(uint32)(seq_info->wstart & 0xffffffff),
		seq_info->ivtw_twsize));

	if (ivtw_key_info->reset_count) {
		ivtw_key_info->reset_count--;
		if ((replay) && (rx > 0)) {
			IVTW_LOG(("wl%d: %s: replay CLEARED, after reset (rekeying), skipped %d\n",
				IVTW_UNIT(ivtw), __FUNCTION__, IVTW_INITIAL_RESET_COUNT -
				ivtw_key_info->reset_count));
			replay = FALSE;

			/* Reset ivtw_key_info */
			ivtw_key_info->reset_count = 0;
			for (i = 0; i < IVTW_NUM_RX_SEQ(ivtw); ++i) {
				seq_info = km_ivtw_seq_info(ivtw, key_info->key_idx, i, FALSE);
				if (seq_info) {
					seq_info->wstart = 1;
					bzero(seq_info->window,
						IVTW_WINDOW_SIZE(seq_info->ivtw_twsize));
					SCB_RESET_SEQ_INFO_ALGO(*seq_info)
				}
			}
		}
	}
	return replay;
}

void
km_ivtw_update(km_ivtw_t *ivtw, wlc_key_info_t *key_info, int ins,
	const uint8 *rx_seq, size_t seq_len, bool chained, bool rekey)
{
	ivtw_key_info_t *ivtw_key_info;
	ivtw_seq_info_t *seq_info;
	km_uint64_t rx;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));
	KM_DBG_ASSERT(key_info != NULL);
	KM_DBG_ASSERT(key_info->key_idx < ivtw->max_keys);
	KM_DBG_ASSERT(ins <  IVTW_NUM_RX_SEQ(ivtw));

	ivtw_key_info = ivtw->key_info[key_info->key_idx];
	if (!ivtw_key_info) {
		return;
	}

	seq_info = IVTW_SEQ_INFO_GET(ivtw, key_info->key_idx, ins);
	if (!seq_info) {
		IVTW_ERR(("wl%d %s invalid keyidx %d prio %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, key_info->key_idx, ins));
		return;
	}

	KM_DBG_ASSERT(seq_info->ivtw_twsize);
	KM_DBG_ASSERT(seq_info->window);

	rx = IVTW_SEQ_TO_U64(rx_seq);

	km_ivtw_cbb_update(seq_info, rx, chained);

	IVTW_LOG(("wl%d: %s: rx %d.%d lb %d.%d\n",
		IVTW_UNIT(ivtw), __FUNCTION__,
		(uint32)((rx >> 32) & 0xffffffff), (uint32)(rx & 0xffffffff),
		(uint32)((seq_info->wstart >> 32) & 0xffffffff),
		(uint32)(seq_info->wstart & 0xffffffff)));
}

#if defined(BCMDBG) || defined(TESTBED_AP_11BE)
void
km_ivtw_dump(km_ivtw_t *ivtw, struct bcmstrbuf *b)
{
	int i, j, k;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));

	bcm_bprintf(b, "begin wl%d ivtww dump: mode %d, max keys %d\n",
		IVTW_UNIT(ivtw), ivtw->mode, ivtw->max_keys);
	for (i = 0; i < ivtw->max_keys; ++i) {
		const ivtw_key_info_t *ivtw_key_info = ivtw->key_info[i];
		if (!ivtw_key_info)
			continue;
		bcm_bprintf(b, "\tivtw key info: key index %d\n", i);
		for (j = 0; j < IVTW_NUM_RX_SEQ(ivtw); ++j) {
			const ivtw_seq_info_t *seq_info =
					km_ivtw_seq_info(ivtw, i, j, FALSE);
			if (!seq_info) {
				continue;
			}
			bcm_bprintf(b, "\t\tivtw seq info: window size %d ,"
				"seq index %d, lb %d.%d\n",
				seq_info->ivtw_twsize, j, (uint32)(seq_info->wstart >> 32),
				(uint32)(seq_info->wstart & 0xffffffff));
			bcm_bprintf(b, "\t\t\twindow: 0x");
			for (k = sizeof(seq_info->window) - 1; k >= 0; --k) {
				bcm_bprintf(b, "%02x", seq_info->window[k]);
			}
			bcm_bprintf(b, "\n");
		}
	}
	bcm_bprintf(b, "end ivtw dump\n");
}
#endif

/*
 * Scan the rx seq bitmap top-down and return wstart advanced to one past
 * the highest received PN.  Returns the original wstart if the bitmap is
 * empty.  Called before discarding or resizing a window so the anti-replay
 * floor is preserved across the transition.
 */
static km_uint64_t
ivtw_advance_wstart(const ivtw_seq_info_t *seq_info)
{
	int twbytes = (int)CEIL(seq_info->ivtw_twsize, NBBY);
	int bi, bit;

	for (bi = twbytes - 1; bi >= 0; bi--) {
		uint8 byte = seq_info->window[bi];

		if (!byte) {
			continue;
		}
		for (bit = 7; bit >= 0; bit--) {
			if (byte & (1u << bit)) {
				return seq_info->wstart +
					(km_uint64_t)((bi << 3) + bit) + 1;
			}
		}
	}
	return seq_info->wstart;
}

/* Set IVTW window based on negotiated RX BA window size */
void
km_ivtw_set_twsize(km_ivtw_t *ivtw, wlc_key_index_t key_idx, uint8 tid, uint16 wsize)
{
	ivtw_seq_info_t *seq_info;
	ivtw_key_info_t *ivtw_key_info;
	ivtw_scb_seq_info_t *scb_seq_info = NULL;
	rx_flow_data_t *rxflow;
	scb_t *scb;
	uint16 ins;
	uint16 new_twsize;

	KM_DBG_ASSERT(IVTW_VALID(ivtw));

	ins = PRIO2IVIDX(QOS_TID(tid));
	ivtw_key_info = ivtw->key_info[key_idx];
	if (!ivtw_key_info) {
		IVTW_ERR(("wl%d: %s: ivtw_key_info is NULL for key_idx %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, key_idx));
		return;
	}
	seq_info = IVTW_SEQ_INFO_GET(ivtw, key_idx, ins);
	if (!seq_info) {
		IVTW_ERR(("wl%d: %s: seq_info is NULL for key_idx %d ins %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, key_idx, ins));
		return;
	}

	new_twsize = MIN(2u * wsize, IVTW_WIN_MAX);

	if (new_twsize == seq_info->ivtw_twsize) {
		IVTW_LOG(("wl%d: %s: no change to cur twsize %u for key_idx %d ins %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, new_twsize, key_idx, ins));
		return;
	}

	/* in case cur window is already a dyn one, but diff size */
	if (seq_info->is_dyn) {
		/* Compute new floor BEFORE freeing: SCB_RESET_SEQ_INFO (called
		 * inside km_ivtw_free_scb_dyn_window) zeros the bitmap and resets
		 * wstart=1, so the scan must happen first.
		 */
		km_uint64_t saved_wstart = ivtw_advance_wstart(seq_info);

		scb = wlc_scb_flowid_lookup(ivtw->wlc, ivtw_key_info->scb_flowid);
		ASSERT(scb);

		rxflow = SCB_RXFLOW_USER(ivtw->wlc, scb, ins, RX_FLOW_IVTW);
		ASSERT(rxflow);

		scb_seq_info = &rxflow->ivtw_seq_info;
		km_ivtw_free_scb_dyn_window(ivtw, scb_seq_info);

		/* Restore anti-replay floor across SCB_RESET_SEQ_INFO */
		seq_info->wstart = saved_wstart;

		/* New size fits in the static window: sizing is done here.
		 * Fall through only when new_twsize > IVTW_WIN_SZ to let the
		 * static-grow block allocate the right-sized dynamic window.
		 */
		if (new_twsize <= seq_info->ivtw_twsize) {
			seq_info->ivtw_twsize = new_twsize;
			return;
		}
	}

	if (new_twsize <= seq_info->ivtw_twsize) {
		seq_info->wstart = ivtw_advance_wstart(seq_info);
		bzero(seq_info->window, IVTW_WINDOW_SIZE(seq_info->ivtw_twsize));
		SCB_RESET_SEQ_INFO_ALGO(*seq_info)  /* reset head after bzero */
		seq_info->ivtw_twsize = new_twsize;
		return;
	}

	/* request a ivtw win size >= 1024 (2 x BA512), only unicast data flows might need
	 * such a big replay window and only after an explicit addba handshake
	 */
	KM_DBG_ASSERT(!GROUP_KEY_IDX(IVTW_KM(ivtw), key_idx));
#if defined(MFP)
	KM_DBG_ASSERT(ins != (IVTW_MFP_INS(ivtw)));
#endif /* MFP */

	scb = wlc_scb_flowid_lookup(ivtw->wlc, ivtw_key_info->scb_flowid);
	if (!scb) {
		IVTW_ERR(("wl%d: %s: scb is NULL for ins %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, ins));
		return;
	}

	rxflow = SCB_RXFLOW_USER(ivtw->wlc, scb, ins, RX_FLOW_IVTW);
	if (!rxflow) {
		IVTW_ERR(("wl%d: %s: rxflow is NULL for ins %d\n",
			IVTW_UNIT(ivtw), __FUNCTION__, ins));
		return;
	}

	scb_seq_info = &rxflow->ivtw_seq_info;

	/* Promote static window to dynamic.  Advance wstart past all received
	 * PNs first; km_ivtw_alloc_scb_dyn_window() replaces the static bitmap
	 * with a zeroed buffer so the floor must be captured before the alloc.
	 */
	{
		int err;
		km_uint64_t saved_wstart = ivtw_advance_wstart(seq_info);

		err = km_ivtw_alloc_scb_dyn_window(ivtw, scb_seq_info, new_twsize);
		if (err != BCME_OK) {
			IVTW_ERR(("wl%d: %s: dyn alloc failed for ins %d, "
				"replay window mismatch\n",
				IVTW_UNIT(ivtw), __FUNCTION__, ins));
			return;
		}
		seq_info->wstart = saved_wstart;
	}
}

ivtw_seq_info_t *
km_ivtw_seq_info(km_ivtw_t *ivtw, wlc_key_index_t key_idx,
	uint8 ins, bool create)
{
	rx_flow_data_t *rxflow;
	ivtw_key_info_t *ivtw_key_info;
	scb_t *scb;

	if (ivtw == NULL || key_idx >= ivtw->max_keys) {
		return NULL;
	}

	/* Check group key, return seq_info in ivtw_key_info */
	ivtw_key_info = ivtw->key_info[key_idx];
	if (ivtw_key_info == NULL) {
		return NULL;
	}

	if (GROUP_KEY_IDX(IVTW_KM(ivtw), key_idx)) {
		return &ivtw_key_info->seq_info[ins];
	}

	scb = wlc_scb_flowid_lookup(ivtw->wlc, ivtw_key_info->scb_flowid);
	if (!scb) {
		return NULL;
	}
#if defined(MFP)
	/* Check mfp */
	if (ins == (IVTW_MFP_INS(ivtw))) {
		return &SCB_MFP_SEQ_INFO(scb).seq_info;
	}
#endif /* MFP */

	rxflow = SCB_RXFLOW_USER(ivtw->wlc, scb, ins, RX_FLOW_IVTW);
	if (rxflow == NULL) {
		if (!create) {
			return NULL;
		}
		rxflow = (rx_flow_data_t *)RXFLOW_ALLOC(ivtw->wlc, scb, ins, RX_FLOW_IVTW);
		if (rxflow == NULL) {
			IVTW_ERR(("wl%d: %s: RXFLOW_ALLOC failed for scb %p ins %d\n",
				IVTW_UNIT(ivtw), __FUNCTION__, (void *)scb, ins));
			return NULL;
		}

		/* Init scb flow seq/iv */
		SCB_RESET_SEQ_INFO(ivtw, rxflow->ivtw_seq_info);
	}

	return &rxflow->ivtw_seq_info.seq_info;
}
#endif /* BRCMAPIVTW */
