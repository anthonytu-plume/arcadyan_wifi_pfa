/**
 * @file
 * @brief
 * packet tx complete callback management module source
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
 * $Id: wlc_pcb.c 874412 2026-06-16 22:41:20Z $
 */

/**
 * @file
 * A packet callback function is used by features to get notification when a tx completion event
 * (good or bad) has occurred for a packet. Examples are AP probing STA, STA sending AUTH request.
 * It's desirable for the feature to add a callback when a packet is created (before or after
 * enqueue to txq) and get callback when it's transmitted. While in transmit path, a packet itself
 * can transform from SDU to PDU with or w/o fragmentation. In that case, the feature cares about
 * transformed packet being transmitted, not the original packet reference which could be now freed.
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <bcmwpa.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc.h>
#include <wlc_dump.h>

#include <wlc_pcb.h>
#include <wlc_txs.h>

/** packet callback descriptor. Each element in the callback array is of this type. */
typedef struct pkt_cb {
	pkcb_fn_t fn;		/**< function to call when tx frame completes */
	void *arg;		/**< void arg for fn */
	uint16 nextidx;		/**< index of next call back if threading */
	bool entered;		/**< recursion check */
} pkt_cb_t;

typedef struct pktfree_cb {
	wlc_pcb_pktfree_fn_t fn;		/**< function to call when tx frame completes */
	void *ctxt;
	bool entered;		/**< recursion check */
} pktfree_cb_t;

/* packet class callback descriptor */
typedef struct {
	wlc_pcb_fn_t *cb;	/**< callback function table */
	uint8 size;		/**< callback function table size */
	uint8 offset;		/**< index byte offset in wlc_pkttag_t */
	uint8 mask;		/**< mask in above byte */
	uint8 shift;		/**< shift in above byte */
} wlc_pcb_cd_t;

#define PCB_FULL_TIMEOUT 5	/**< Timeout (sec) for full PCB table to ASSERT() */
#define PCB_TBL_FULL(pcbi) ((pcbi)->except.start_time_full != 0)
typedef struct {
	uint32 full_cnt;	/**< Number of times PCB registry filled */
	uint32 start_time_full;	/**< Timestamp (seconds) when PCB filled */
} pcb_exceptions_t;

/* module states */
struct wlc_pcb_info {
	wlc_info_t *wlc;
	/**
	 * Each individual packet may register multiple callback functions. To facilitate this, each
	 * element in the callback array 'pkt_callback' may consist of a linked list. The array
	 * contains 'pending' callbacks: as soon as a callback has been called, it is removed from
	 * the array.
	 */
	pkt_cb_t *pkt_callback;	/**< tx completion callback handlers */
	uint16 maxpktcb;
	uint16 maxpcbcds;
	wlc_pcb_cd_t *pcb_cd;	/**< packet class callback registry */
	pktfree_cb_t* pktfree_callback;	/**< pktfree callback */

	pcb_exceptions_t except;
};

/* packet class callback descriptor template - freed after attach! */
static wlc_pcb_cd_t BCMATTACHDATA(pcb_cd_def)[] = {
	{NULL, MAXCD1PCBS, OFFSETOF(wlc_pkttag_t, flags2), WLF2_PCB1_MASK, WLF2_PCB1_SHIFT},
	{NULL, MAXCD2PCBS, OFFSETOF(wlc_pkttag_t, flags2), WLF2_PCB2_MASK, WLF2_PCB2_SHIFT},
	{NULL, MAXCD3PCBS, OFFSETOF(wlc_pkttag_t, flags2), WLF2_PCB3_MASK, WLF2_PCB3_SHIFT},
	{NULL, MAXCD4PCBS, OFFSETOF(wlc_pkttag_t, flags2), WLF2_PCB4_MASK, WLF2_PCB4_SHIFT},
};

enum {
	WLF2_PCB1_INDEX = 0,
	WLF2_PCB2_INDEX,
	WLF2_PCB3_INDEX,
	WLF2_PCB4_INDEX,
	WLF2_PCBMAX_INDEX
};

/* local functions */
/* module entries */
#if defined(BCMDBG)
static int wlc_pcb_dump(void *ctx, struct bcmstrbuf *b);
#endif
static void wlc_pcb_registry_full(wlc_pcb_info_t *pcbi, pkcb_fn_t fn);

/* Noop packet callback, used to abstract cancellled callbacks. */
static void wlc_pktcb_noop_fn(wlc_info_t *wlc, uint txs, void *arg, void *pkt);

/* callback invocation */
static void wlc_pcb_callback(wlc_pcb_info_t *pcbi, void *pkt, uint txs);
static void wlc_pcb_invoke(wlc_pcb_info_t *pcbi, void *pkt, uint txs);

/* Callback function for TX packet */
static void _wlc_pcb_fn_invoke(void *ctx, void *pkt, uint txs);
static void _wlc_pcb_pktfree_fn_invoke(void *ctx, void *pkt, uint txs);
/* Callback function for RX packet */
static void _wlc_pcb_rxpktfree_fn_invoke(void *ctx, void *pkt);

static void BCMFASTPATH
wlc_pktcb_noop_fn(wlc_info_t *wlc, uint txs, void *arg, void *pkt)
{
	BCM_REFERENCE(wlc);
	BCM_REFERENCE(arg);
	BCM_REFERENCE(txs);
	BCM_REFERENCE(pkt);
	return; /* noop */
}

/* module entries */
wlc_pcb_info_t *
BCMATTACHFN(wlc_pcb_attach)(wlc_info_t *wlc)
{
	wlc_pcb_info_t *pcbi;
	int i;

	/* module states */
	if ((pcbi = MALLOCZ(wlc->osh, sizeof(wlc_pcb_info_t))) == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
		          wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}
	pcbi->wlc = wlc;

	pcbi->maxpktcb = wlc->pub->tunables->maxpktcb;
#ifdef DONGLEBUILD
	/* wlc_pkttag_t.callbackidx is uint8 */
	pcbi->maxpktcb = MIN(pcbi->maxpktcb, 255);
#endif /* DONGLEBUILD */

	/* packet callbacks array */
	pcbi->pkt_callback = (pkt_cb_t *)
	        MALLOCZ(wlc->osh, (sizeof(pkt_cb_t) * (pcbi->maxpktcb + 1)));

	if (pcbi->pkt_callback == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
		          wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	/* support one pktfree callback for now */
	pcbi->pktfree_callback = (pktfree_cb_t *)
	        MALLOCZ(wlc->osh, (sizeof(pktfree_cb_t)));
	if (pcbi->pktfree_callback == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
		          wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	/* packet class callback class descriptors array */
	ASSERT(wlc->pub->tunables->maxpcbcds == ARRAYSIZE(pcb_cd_def));
	pcbi->maxpcbcds = wlc->pub->tunables->maxpcbcds;
	if ((pcbi->pcb_cd = MALLOC(wlc->osh, sizeof(pcb_cd_def))) == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
		          wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}
	bcopy(pcb_cd_def, pcbi->pcb_cd, sizeof(pcb_cd_def));
	/* packet class callback descriptors */
	for (i = 0; i < pcbi->maxpcbcds; i++) {
		pcbi->pcb_cd[i].cb = (wlc_pcb_fn_t *)
		        MALLOCZ(wlc->osh, sizeof(wlc_pcb_fn_t) * pcb_cd_def[i].size);

		if (pcbi->pcb_cd[i].cb == NULL) {
			WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			          wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
			goto fail;
		}
	}

#if defined(BCMDBG)
	wlc_dump_add_fns(wlc, "pcb", wlc_pcb_dump, NULL, pcbi);
#endif

	/* Register with OSL the callback to be called when PKTFREE is called (w/o tx attempt) */
	PKTFREESETCB(wlc->osh, _wlc_pcb_pktfree_fn_invoke, pcbi);
	/* Register with OSL the callback to be called when PKTFREE is called for Rx packet */
	PKTFREESETRXCB(wlc->osh, _wlc_pcb_rxpktfree_fn_invoke, pcbi);

	return pcbi;

fail:
	MODULE_DETACH(pcbi, wlc_pcb_detach);
	return NULL;
}

void
BCMATTACHFN(wlc_pcb_detach)(wlc_pcb_info_t *pcbi)
{
	wlc_info_t *wlc;
	int i;

	if (pcbi == NULL)
		return;

	wlc = pcbi->wlc;

	/* Unregister OSL PKTFREE callback for tx packet */
	PKTFREESETCB(wlc->osh, NULL, NULL);
	/* Unregister OSL PKTFREE callback for rx packet */
	PKTFREESETRXCB(wlc->osh, NULL, NULL);

#ifdef BCMDBG
	/* Since all the packets should have been freed,
	 * all callbacks should have been called
	 */
	for (i = 1; i <= pcbi->maxpktcb; i++)
		ASSERT(pcbi->pkt_callback[i].fn == NULL);
#endif

	if (pcbi->pkt_callback != NULL) {
		MFREE(wlc->osh, pcbi->pkt_callback, sizeof(pkt_cb_t) * (pcbi->maxpktcb + 1));
	}
	if (pcbi->pktfree_callback != NULL) {
		MFREE(wlc->osh, pcbi->pktfree_callback, sizeof(pktfree_cb_t));
	}
	if (pcbi->pcb_cd != NULL) {
		for (i = 0; i < pcbi->maxpcbcds; i ++) {
			if (pcbi->pcb_cd[i].cb == NULL)
				continue;
			MFREE(wlc->osh, pcbi->pcb_cd[i].cb,
			      sizeof(wlc_pcb_fn_t) * pcbi->pcb_cd[i].size);
		}
		MFREE(wlc->osh, pcbi->pcb_cd, sizeof(pcb_cd_def));
	}

	MFREE(wlc->osh, pcbi, sizeof(wlc_pcb_info_t));
}

#if defined(BCMDBG)
static int
BCMPAGEABLEFN(wlc_pcb_dump)(void *ctx, struct bcmstrbuf *b)
{
	wlc_pcb_info_t *pcbi = (wlc_pcb_info_t *)ctx;
	int i, j;

	bcm_bprintf(b, "callbacks: %d\n", pcbi->maxpktcb);
	for (i = 1; i <= pcbi->maxpktcb; i ++) {
		bcm_bprintf(b, "\t%d: fn %p arg %p next %d\n", i,
		            OSL_OBFUSCATE_BUF(pcbi->pkt_callback[i].fn),
			OSL_OBFUSCATE_BUF(pcbi->pkt_callback[i].arg),
		            pcbi->pkt_callback[i].nextidx);
	}
	for (i = 0; i < pcbi->maxpcbcds; i ++) {
		bcm_bprintf(b, "class %d callbacks: %d\n", i, pcbi->pcb_cd[i].size);
		bcm_bprintf(b, "class %d pkttag: %d 0x%x %d\n", i,
		            pcbi->pcb_cd[i].offset, pcbi->pcb_cd[i].mask,
		            pcbi->pcb_cd[i].shift);
		for (j = 1; j < pcbi->pcb_cd[i].size; j ++) {
			bcm_bprintf(b, "\t%d: fn %p\n", j,
				OSL_OBFUSCATE_BUF(pcbi->pcb_cd[i].cb[j]));
		}
	}

	bcm_bprintf(b, "PCB table filled: %d\n", pcbi->except.full_cnt);

	return BCME_OK;
}
#endif

static void
wlc_pcb_registry_full(wlc_pcb_info_t *pcbi, pkcb_fn_t fn)
{
	wlc_info_t *wlc = pcbi->wlc;
	int full_time;
	int i;

	WLCNTINCR(wlc->pub->_cnt->pkt_callback_reg_fail);
	WL_ERROR(("wl%d: failed to register PCB %p\n",
			WLCWLUNIT(wlc), OSL_OBFUSCATE_BUF(fn)));

	if (pcbi->except.start_time_full == 0) {
		pcbi->except.start_time_full = wlc->pub->now;
		pcbi->except.full_cnt++;
	} else {
		full_time = wlc->pub->now - pcbi->except.start_time_full;
		if (full_time > PCB_FULL_TIMEOUT) {
			WL_ERROR(("wl%d: PCB table full %d seconds\n", WLCWLUNIT(wlc), full_time));
			ASSERT(0);
		}
	}

	BCM_REFERENCE(i);
#if defined(VERBOSE_PCB_DEBUG)
	for (i = 1; i <= pcbi->maxpktcb; i++) {
		WL_ERROR(("\t%d: fn %p arg %p next %d\n", i,
			OSL_OBFUSCATE_BUF(pcbi->pkt_callback[i].fn),
			OSL_OBFUSCATE_BUF(pcbi->pkt_callback[i].arg),
			pcbi->pkt_callback[i].nextidx));
	}
#endif /* VERBOSE_PCB_DEBUG */
}

/* Can a packet callback be registered?  Used to throttle AMPDU send-bar after reinit */
int
wlc_pcb_fn_can_register(wlc_pcb_info_t *pcbi)
{
	int full_time;

	if (PCB_TBL_FULL(pcbi)) {
		full_time = pcbi->wlc->pub->now - pcbi->except.start_time_full;
		if (full_time > PCB_FULL_TIMEOUT) {
			WL_ERROR(("wl%d: PCB table full %d seconds\n",
			    WLCWLUNIT(pcbi->wlc), full_time));
			ASSERT(0);
		}
	}
	return (PCB_TBL_FULL(pcbi) == FALSE);
}

/* register packet callback */
int
wlc_pcb_fn_register(wlc_pcb_info_t *pcbi, pkcb_fn_t fn, void *arg, void *pkt)
{
	pkt_cb_t *pcb;
	wlc_pkttag_t *pt;
	int i;

	/* find a free entry */
	for (i = 1; i <= pcbi->maxpktcb; i++) {
		if (pcbi->pkt_callback[i].fn == NULL)
			break;
	}

	if (i > pcbi->maxpktcb) {
		wlc_pcb_registry_full(pcbi, fn);
		return -1;
	}
	/* Table is not full, reset the 'full' counter */
	pcbi->except.start_time_full = 0;

	/* alloc and init next free callback struct */
	pcb = &pcbi->pkt_callback[i];
	pcb->fn = fn;
	pcb->arg = arg;
	pcb->entered = FALSE;
	/* Chain this callback */
	pt = WLPKTTAG(pkt);
	pcb->nextidx = pt->callbackidx;
	pt->callbackidx = i;

	return 0;
}

/* Search the callback table for a matching <fn,arg> callback, optionally
 * cancelling all matching callback(s). Return number of matching callbacks.
 */
int BCMFASTPATH
wlc_pcb_fn_find(wlc_pcb_info_t *pcbi, pkcb_fn_t fn, void *arg, bool cancel_all)
{
	int i;
	int matches = 0; /* count of matching callbacks */

	/* search the pktcb array for a matching <fn,arg> entry */
	for (i = 1; i <= pcbi->maxpktcb; i++) {

		pkt_cb_t *pcb = &pcbi->pkt_callback[i];

		if ((pcb->fn == fn) && (pcb->arg == arg)) { /* matching callback */
			matches++;

			if (cancel_all) {
				pcb->fn = wlc_pktcb_noop_fn; /* callback: noop */
				pcb->arg = (void *)pcb; /* self: dummy non zero arg */
			}
		}
	}

	return matches;
}

/* set packet class callback */
int
BCMATTACHFN(wlc_pcb_fn_set)(wlc_pcb_info_t *pcbi, int tbl, int cls, wlc_pcb_fn_t pcb)
{
	if (tbl >= pcbi->maxpcbcds)
		return BCME_NORESOURCE;

	if (cls >= pcbi->pcb_cd[tbl].size)
		return BCME_NORESOURCE;

	pcbi->pcb_cd[tbl].cb[cls] = pcb;
	return BCME_OK;
}

/* Invokes the callback chain attached to 'pkt' */
static void BCMFASTPATH
wlc_pcb_callback(wlc_pcb_info_t *pcbi, void *pkt, uint txs)
{
	wlc_pkttag_t *pt = WLPKTTAG(pkt);
	uint16 idx = pt->callbackidx;
	pkt_cb_t *pcb;

	/* If callbacks */
	if (idx != 0) {
		ASSERT(idx <= pcbi->maxpktcb && pcbi->pkt_callback[idx].fn != NULL);
		if (pcbi->wlc->state == WLC_STATE_GOING_DOWN) {
			/* only clean up bookkeeping  -- going down */
			while (idx != 0 && idx <= pcbi->maxpktcb) {
				pcb = &pcbi->pkt_callback[idx];
				pcb->fn = NULL;
				idx = pcb->nextidx;
				pcb->nextidx = 0;
			}

		} else {
			while (idx != 0 && idx <= pcbi->maxpktcb) {
				pcb = &pcbi->pkt_callback[idx];

				/* ensure the callback is not called recursively */
				ASSERT(pcb->entered == FALSE);
				ASSERT(pcb->fn != NULL);
				pcb->entered = TRUE;
				/* call the function */
				(pcb->fn)(pcbi->wlc, txs, pcb->arg, pkt);
				pcb->fn = NULL;
				pcb->entered = FALSE;
				idx = pcb->nextidx;
				pcb->nextidx = 0;
			}
		}
		pt->callbackidx = 0;
		/* table has available entry */
		pcbi->except.start_time_full = 0;
	}
}

#define CB_INVOKE(cbnum) \
	do { \
		if (*loc & WLF2_PCB##cbnum##_MASK) { \
			idx = (*loc & WLF2_PCB##cbnum##_MASK) >> WLF2_PCB##cbnum##_SHIFT; \
			(pcbi->pcb_cd[WLF2_PCB##cbnum##_INDEX].cb[idx])(pcbi->wlc, pkt, txs); \
			*loc = (*loc & ~WLF2_PCB##cbnum##_MASK); \
		} \
	} while (0)
/*
 * For example
 * CB_INVOKE(1)
 *	if (*loc & WLF2_PCB1_MASK) {
 *		idx = (*loc & WLF2_PCB1_MASK) >> WLF2_PCB1_SHIFT;
 *		(pcbi->pcb_cd[WLF2_PCB1_INDEX].cb[idx])(pcbi->wlc, pkt, txs);
 *		*loc = (*loc & ~WLF2_PCB1_MASK);
 *	}
 */

/* invokes the packet class callback chain attached to 'pkt' */
static void BCMFASTPATH
wlc_pcb_invoke(wlc_pcb_info_t *pcbi, void *pkt, uint txs)
{
	wlc_pkttag_t *pt;
	uint8 *loc;
	uint idx;

	ASSERT(pcbi->maxpcbcds == WLF2_PCBMAX_INDEX);
	if (pcbi->wlc->state == WLC_STATE_GOING_DOWN) {
		return;
	}
	pt = WLPKTTAG(pkt);
	loc = (uint8 *)pt + OFFSETOF(wlc_pkttag_t, flags2);

	/* If there are no registered callbacks, return early */
	if ((*loc & (WLF2_PCB1_MASK | WLF2_PCB2_MASK | WLF2_PCB3_MASK | WLF2_PCB4_MASK)) == 0) {
		return;
	}

	/* invoke all registered callbacks in the order defined by wlc_pcb_tbl */
	CB_INVOKE(1);
	CB_INVOKE(2);
	CB_INVOKE(3);
	CB_INVOKE(4);
}

/* move the packet class callback chain attached from 'pkt_from' to 'pkt_to' */
void BCMFASTPATH
wlc_pcb_cb_move(wlc_pcb_info_t *pcbi, void *pkt_from, void *pkt_to)
{
	wlc_pkttag_t *pt = WLPKTTAG(pkt_from);
	wlc_pkttag_t *pt_to = WLPKTTAG(pkt_to);
	uint16 idx = pt->callbackidx;
	int tbl;

	/* TBD: pcb->arg is not updated with new pkt pointer */
	if (idx != 0) {
		ASSERT(idx <= pcbi->maxpktcb && pcbi->pkt_callback[idx].fn != NULL);
		pt_to->callbackidx = pt->callbackidx;
		pt->callbackidx = 0;

	}

	/* move packet class callbacks */
	for (tbl = 0; tbl < pcbi->maxpcbcds; tbl ++) {
		wlc_pcb_cd_t *pcb_cd = &pcbi->pcb_cd[tbl];
		uint8 *loc = (uint8 *)pt + pcb_cd->offset;
		uint8 *loc_to = (uint8 *)pt_to + pcb_cd->offset;
		idx = (*loc & pcb_cd->mask) >> pcb_cd->shift;

		/* No callback for this packet. Do nothing */
		if (idx == 0)
			continue;

		/* copy the index */
		*loc_to |= (*loc & pcb_cd->mask);

		/* clear index as it got moved to new pkt */
		*loc = (*loc & ~pcb_cd->mask);
	}
}

static bool BCMFASTPATH
wlc_pkt_cb_ignore(wlc_info_t *wlc, uint txs)
{
	uint supr_indication = (txs & TX_STATUS_SUPR_MASK) >> TX_STATUS_SUPR_SHIFT;

	/* If the frame has been suppressed for deferred delivery, skip the callback
	 * now as it will be attempted later.
	 */

	/* skip power save (PMQ) */
	if (supr_indication == TX_STATUS_SUPR_PMQ) {
		return 1;
	}

	return 0;
}

#if defined(BCM_BUZZZ) && defined(BCM_BUZZZ_LAT_NIC)
#include <wlc_scb.h>
#include <bcm_buzzz.h>

static void wlc_update_buzzz(void *ctxt, void *p);

static void
wlc_update_buzzz(void *ctxt, void *p)
{
	wlc_info_t *wlc = (wlc_info_t *)ctxt;
	scb_t *scb;
	void *buzzzp;

	scb = WLPKTTAGSCBGET(wlc, p);
	if (!scb || !p) {
		return;
	}

	if (!SCB_ISMULTI(scb) && !(WLPKTTAG(p)->flags & WLF_CTLMGMT)) {
		for (buzzzp = p; buzzzp; buzzzp = PKTNEXT(wlc->osh, buzzzp)) {
			BUZZZ_KPI_LAT(KPI_PKT_FWT4, 2, (uint32)buzzzp,
					BUZZZ_QUE_ID(scb, buzzzp));
		}
	}
}
#endif /* BCM_BUZZZ && BCM_BUZZZ_LAT_NIC */

static void BCMFASTPATH
_wlc_pcb_pktfree_fn_invoke(void *ctx, void *pkt, uint txs)
{
	wlc_pcb_info_t *pcbi = (wlc_pcb_info_t *)ctx;

#if defined(BCM_WKB)
	if (!IS_WKBUFF_PTR(pkt)) {
		return;
	}
#endif /* BCM_WKB */

	if (pcbi->pktfree_callback->fn && !pcbi->pktfree_callback->entered) {
		pcbi->pktfree_callback->entered = TRUE;
		pcbi->pktfree_callback->fn(pcbi->pktfree_callback->ctxt, pkt);
		pcbi->pktfree_callback->entered = FALSE;
	}

	_wlc_pcb_fn_invoke(pcbi, pkt, txs);

#if defined(BCM_BUZZZ) && defined(BCM_BUZZZ_LAT_NIC)
	wlc_update_buzzz(ctx, pkt);
#endif /* BCM_BUZZZ && BCM_BUZZZ_LAT_NIC */
}

static void BCMFASTPATH
_wlc_pcb_rxpktfree_fn_invoke(void *ctx, void *pkt)
{
	wlc_pcb_info_t *pcbi = (wlc_pcb_info_t *)ctx;

#if defined(BCM_WKB)
	if (!IS_WKBUFF_PTR(pkt)) {
		return;
	}
#endif /* BCM_WKB */
	wlc_pcb_invoke(pcbi, pkt, 0);

	BCM_REFERENCE(pcbi);
}

/* called from either at the end of transmit attempt (success or fail [dotxstatus()]),
 * or when it's freed by OSL [PKTFREE()].
 */
static void BCMFASTPATH
_wlc_pcb_fn_invoke(void *ctx, void *pkt, uint txs)
{
	wlc_pcb_info_t *pcbi = (wlc_pcb_info_t *)ctx;

	wlc_pcb_callback(pcbi, pkt, txs);
	wlc_pcb_invoke(pcbi, pkt, txs);
}

void BCMFASTPATH
wlc_pcb_fn_invoke(wlc_pcb_info_t *pcbi, void *pkt, uint txs)
{
	wlc_info_t *wlc = pcbi->wlc;

	/* skip the callback if the frame txs indicates one of the ignorance conditions */
	if (wlc_pkt_cb_ignore(wlc, txs))
		return;

	_wlc_pcb_fn_invoke(pcbi, pkt, txs);
}

int
wlc_pcb_pktfree_cb_register(wlc_pcb_info_t *pcbi, wlc_pcb_pktfree_fn_t fn, void* ctxt)
{
	ASSERT(pcbi->pktfree_callback->fn == NULL);
	ASSERT(pcbi->pktfree_callback->ctxt == NULL);

	pcbi->pktfree_callback->fn = fn;
	pcbi->pktfree_callback->ctxt = ctxt;

	return BCME_OK;
}

int
wlc_pcb_pktfree_cb_unregister(wlc_pcb_info_t *pcbi, wlc_pcb_pktfree_fn_t fn, void* ctxt)
{
	ASSERT(pcbi->pktfree_callback->fn == fn);
	ASSERT(pcbi->pktfree_callback->ctxt == ctxt);

	/* check and wait to protect pktfree_callback content if someone using on it */
	SPINWAIT((pcbi->pktfree_callback->entered == TRUE), 100);
	ASSERT(pcbi->pktfree_callback->entered == FALSE);

	memset(pcbi->pktfree_callback, 0, sizeof(*(pcbi->pktfree_callback)));
	return BCME_OK;
}
