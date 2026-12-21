/*
 * wlc_sbf_nic.c
 *
 * This module implements a simple scheme for the nic driver to
 * prevent depletion of TX buffers.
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
 * $Id: wlc_sbf_nic.c 868050 2026-02-18 16:02:34Z $
 */

#include <wlc_cfg.h>
#include <osl.h>
#include <bcmutils.h>
#include <wlc.h>
#include <wlc_scb.h>
#include <wlc_ampdu.h>
#include <hnd_pktq.h>
#include <wlc_dump.h>
#include <wlc_sbf_nic.h>
#if defined(BCM_PKTFWD)
#include <wl_pktfwd.h>
#endif /* BCM_PKTFWD */

/*
 * Current state of tx buffer pools:
 * + xbow + mpm = mpm
 * + xbow - mpm = bpm
 * + rnr = bpm
 */
#if defined(CONFIG_BCM_MPM) || defined(CONFIG_BCM_MPM_MODULE) || \
	defined(CONFIG_BCM_BPM_HW_CACHE_SUPPORT)
#include <linux/nbuff.h>
#include "mpm.h"
#define NUM_EBUFS_PER_BUF	CEIL(BCM_PKTBUF_SIZE, 1024)
#define XPM_TOTAL_BUF_CNT()	(mpm_get_total_ebuf_cnt() / NUM_EBUFS_PER_BUF)
#define XPM_FREE_BUF_CNT()	(mpm_get_free_ebuf_cnt() / NUM_EBUFS_PER_BUF)
#elif (defined(CONFIG_BCM_BPM) || defined(CONFIG_BCM_BPM_MODULE))
#define XPM_TOTAL_BUF_CNT()	gbpm_get_total_bufs()
#define XPM_FREE_BUF_CNT()	gbpm_get_avail_bufs()
#else
#error "This module is relevant only to router nic drivers"
#endif

#define XPM_INUSE_BUF_CNT()	(uint32_t) (XPM_TOTAL_BUF_CNT() - XPM_FREE_BUF_CNT())

/* PCT(5, 50) returns 10 PCT(7, 40) returns 18 (rounded up) */
#define PCT(val, of_total)	CEIL((val) * 100, (of_total))
/* PCT_OF(50, 10) returns 5%, PCT_OF(40, 18) returns 7 (rounded down) */
#define PCT_OF(total, percent)	(((percent) * (total)) / 100)

static const char module_name[] = "sbfn_simple";

#define SBFN_LO_DEFAULT		75
#define SBFN_HI_DEFAULT		90
#define SBFN_STEP_DEFAULT	10
#define SBFN_MIN_DEFAULT	25

typedef struct wlc_sbfn_info wlc_sbfn_info_t;
typedef void (*sbfn_state)(wlc_info_t *, wlc_sbfn_info_t *);

struct wlc_sbfn_info {
	wlc_info_t *wlc;	/* Back pointer to wlc */
	uint32_t lo;		/* under this %, restore all queue depth */
	uint32_t hi;		/* over this %, restrict all queue depth */
	uint32_t step;		/* decrease or increase by this % */
	uint32_t min;		/* do not go under this % of tunable */
	const char *state;	/* current weather conditions */
	uint32_t new_len;	/* current len of the ampdu queues */
	sbfn_state f;		/* function to call in our current state */
	bool enable;
};

enum {
	IOV_SBFN,
	IOV_SBFN_LO,
	IOV_SBFN_HI,
	IOV_SBFN_STEP,
	IOV_SBFN_MIN
};

static const bcm_iovar_t sbfn_iovars[] = {
	{"sbfn", IOV_SBFN, 0, 0, IOVT_BOOL, 0},
	{"sbfn_lo", IOV_SBFN_LO, 0, 0, IOVT_UINT32, 0},
	{"sbfn_hi", IOV_SBFN_HI, 0, 0, IOVT_UINT32, 0},
	{"sbfn_step", IOV_SBFN_STEP, 0, 0, IOVT_UINT32, 0},
	{"sbfn_min", IOV_SBFN_MIN, 0, 0, IOVT_UINT32, 0},
	{NULL, 0, 0, 0, 0, 0}
};

/* Function declaration */
static watchdog_result_t wlc_sbfn_watchdog(void *handle);
static int wlc_sbfn_doiovar(void *handle, uint32 actionid, void *params, uint plen, void *arg,
	uint alen, uint vsize, struct wlc_if *wlcif);

/*
 * SBFN state machine is implemented by the following functions.
 * Current states are:
 * - normal: only take action if buffers in use cross the hi watermark
 * - restrict: progressively shorten ampdu queues until the total buffers
 *   in use go back down to the lo watermark
 * - restore: restore ampdu queue lengths to the tunables since we are
 *   under the low watermark
 */
static void wlc_sbfn_normal(wlc_info_t *, wlc_sbfn_info_t *);
static void wlc_sbfn_restore(wlc_info_t *, wlc_sbfn_info_t *);
static void wlc_sbfn_restrict(wlc_info_t *, wlc_sbfn_info_t *);

/*
 * If 'reduce' is set, reduce all AMPDU pktq depths by 'step' percent
 * until it reaches the 'min' threshold.
 * If 'reduce' is not set, restore all AMPDU pktq depths to the original
 * size.
 */
static inline void
wlc_sbfn_set_pktq_sizes(wlc_info_t *wlc, wlc_sbfn_info_t *sbfn, bool reduce)
{
	struct scb_iter scbiter;
	struct scb *scb;
	scb_module_t *scbstate = wlc->scbstate;
	tx_flow_data_t *txflow;

	FOREACHSCB(scbstate, &scbiter, scb) {
		uint8_t tid;

		for (tid = 0; tid < NUMPRIO; tid++) {
			txflow = SCB_TXFLOW_USER(wlc, scb, tid, TX_FLOW_AMPDU_INI);
			if (!txflow) {
				continue;
			}
			int32_t cur = spktq_max(&txflow->txq);
			uint32_t max = cur;
			int32_t new;

			if (reduce) {
				new = PCT_OF(max, (100 - sbfn->step));
				new = MAX(sbfn->min, new);
			} else {
				new = wlc_default_pktq_size(wlc);
			}

			txflow->txq.q.max_pkts = new;

			sbfn->new_len = new;
#if defined(BCM_PKTFWD_FLCTL)
			/*
			 * If the queue size is decreasing, add a negative
			 * number, otherwise add a positive number.
			 *
			 * Also note that if the credits go negative, that's OK,
			 * we do not (and cannot) do any drops here.
			 */
			wl_pktfwd_update_link_credits(wlc->wl, SCB_FLOWID(scb),
				(uint8 *)&scb->ea, tid,
				new - cur, TRUE);
#endif /* BCM_PKTFWD_FLCTL */
		}
	}
}

static void
wlc_sbfn_normal(wlc_info_t *wlc, wlc_sbfn_info_t *sbfn)
{
	uint32_t in_use = XPM_INUSE_BUF_CNT();

	sbfn->state = __FUNCTION__;

	if (in_use > sbfn->hi) {
		sbfn->f = wlc_sbfn_restrict;
	}
}

static void
wlc_sbfn_restore(wlc_info_t *wlc, wlc_sbfn_info_t *sbfn)
{
	sbfn->state = __FUNCTION__;
	wlc_sbfn_set_pktq_sizes(wlc, sbfn, FALSE);
	sbfn->f = wlc_sbfn_normal;
}

static void
wlc_sbfn_restrict(wlc_info_t *wlc, wlc_sbfn_info_t *sbfn)
{
	uint32_t in_use = XPM_INUSE_BUF_CNT();
	sbfn->state = __FUNCTION__;

	if (in_use < sbfn->lo) {
		sbfn->f = wlc_sbfn_restore;
		return;
	}
	wlc_sbfn_set_pktq_sizes(wlc, sbfn, TRUE);
}

#if defined(BCMDBG)
static int wlc_sbfn_dump(void *ctx, struct bcmstrbuf *b);
#endif

wlc_sbfn_info_t *
BCMATTACHFN(wlc_sbfn_attach)(wlc_info_t *wlc)
{
	wlc_sbfn_info_t *sbfn;
	int status;

	sbfn = MALLOCZ(wlc->pub->osh, sizeof(*sbfn));

	if (!sbfn) {
		return NULL;
	}

	status = wlc_module_register(wlc->pub, sbfn_iovars, module_name, sbfn,
		wlc_sbfn_doiovar, NULL, NULL, NULL);

	if (status != BCME_OK) {
		MFREE(wlc->osh, sbfn, sizeof(*sbfn));
		return NULL;
	}

	sbfn->wlc = wlc;
	sbfn->enable = TRUE;
	sbfn->lo = PCT_OF(XPM_TOTAL_BUF_CNT(), SBFN_LO_DEFAULT);
	sbfn->hi = PCT_OF(XPM_TOTAL_BUF_CNT(), SBFN_HI_DEFAULT);
	sbfn->step = SBFN_STEP_DEFAULT;
	sbfn->min = PCT_OF(wlc_default_pktq_size(wlc), SBFN_MIN_DEFAULT);
	sbfn->new_len = wlc_default_pktq_size(wlc);
	sbfn->state = __FUNCTION__;
	sbfn->f = wlc_sbfn_normal;

	wlc_watchdog_add(wlc, wlc_sbfn_watchdog, sbfn);

#if defined(BCMDBG)
	wlc_dump_add_fns(wlc, "sbfn", wlc_sbfn_dump, NULL, sbfn);
#endif

	return sbfn;
}

void
BCMATTACHFN(wlc_sbfn_detach)(wlc_sbfn_info_t *sbfn)
{
	wlc_info_t *wlc = sbfn->wlc;

	/* Unregister the module */
	wlc_module_unregister(wlc->pub, module_name, sbfn);

	MFREE(wlc->osh, sbfn, sizeof(*sbfn));
}

static int
wlc_sbfn_doiovar(void *handle, uint32 actionid, void *params, uint plen, void *arg,
	uint alen, uint vsize, struct wlc_if *wlcif)
{
	wlc_sbfn_info_t *sbfn = (wlc_sbfn_info_t *)handle;
	int status = BCME_OK;
	int32 int_val = 0;
	int32 *ret_int_ptr;
	bool bool_val;

	/* convenience int and bool vals for first 8 bytes of buffer */
	if (plen >= (int)sizeof(int_val))
		bcopy(params, &int_val, sizeof(int_val));
	bool_val = (int_val != 0) ? TRUE : FALSE;

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)arg;

	switch (actionid) {
		/* there is overlap in Set and Get for this iovar */
		case IOV_GVAL(IOV_SBFN):
			*ret_int_ptr = sbfn->enable;
			break;

		case IOV_SVAL(IOV_SBFN):
			sbfn->enable = bool_val;
			break;

		case IOV_GVAL(IOV_SBFN_LO):
			*ret_int_ptr = PCT(sbfn->lo, XPM_TOTAL_BUF_CNT());
			break;

		case IOV_SVAL(IOV_SBFN_LO):
			sbfn->lo = PCT_OF(XPM_TOTAL_BUF_CNT(), int_val);
			break;

		case IOV_GVAL(IOV_SBFN_HI):
			*ret_int_ptr = PCT(sbfn->hi, XPM_TOTAL_BUF_CNT());
			break;

		case IOV_SVAL(IOV_SBFN_HI):
			sbfn->hi = PCT_OF(XPM_TOTAL_BUF_CNT(), int_val);
			break;

		case IOV_GVAL(IOV_SBFN_STEP):
			*ret_int_ptr = sbfn->step;
			break;

		case IOV_SVAL(IOV_SBFN_STEP):
			sbfn->step = int_val;
			break;

		case IOV_GVAL(IOV_SBFN_MIN):
			*ret_int_ptr = PCT(sbfn->min, wlc_default_pktq_size(sbfn->wlc));
			break;

		case IOV_SVAL(IOV_SBFN_MIN):
			sbfn->min = PCT_OF(wlc_default_pktq_size(sbfn->wlc), int_val);
			break;

		default:
			break;
	}

	return status;
}

static watchdog_result_t
wlc_sbfn_watchdog(void *ctx)
{
	wlc_sbfn_info_t *sbfn = (wlc_sbfn_info_t *)ctx;
	wlc_info_t *wlc = sbfn->wlc;

	if (sbfn->enable) {
		sbfn->f(wlc, sbfn);
	}
	return WATCHDOG_RESULT_OK;
}

#if defined(BCMDBG)
static int
wlc_sbfn_dump(void *ctx, struct bcmstrbuf *b)
{
	wlc_sbfn_info_t *sbfn = (wlc_sbfn_info_t *)ctx;
	BCM_REFERENCE(sbfn);
	bcm_bprintf(b, "State: %20s | lo: %6u | hi: %6u | cur: %6u | len: %6u |\n",
			sbfn->state,
			sbfn->lo,
			sbfn->hi,
			XPM_INUSE_BUF_CNT(),
			sbfn->new_len);
	return 0;
}
#endif
