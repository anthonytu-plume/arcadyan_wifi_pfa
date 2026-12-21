/**
 * @file
 * @brief
 * tx header caching module source - It caches the d11 header of
 * a packet and copy it to the next packet if possible.
 * This feature saves a significant amount of processing time to
 * build a packet's d11 header from scratch.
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
 * $Id: wlc_txc.c 879349 2026-09-21 08:19:32Z $
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <bcmwpa.h>
#include <bcmdevs.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_keymgmt.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#include <wlc_scb.h>
#include <wlc_txc.h>
#include <wlc_hw.h>
#include <wlc_tx.h>
#include <wlc_dump.h>
#ifdef WLCFP
#include <d11_cfg.h>
#include <wlc_cfp.h>
#endif
#include <wlc_he.h>

#ifdef BCMDBG
/* iovar table */
enum {
	IOV_TXC,
	IOV_TXC_POLICY,
	IOV_LAST
};

static const bcm_iovar_t txc_iovars[] = {
	{"txc", IOV_TXC, (0), 0, IOVT_BOOL, 0},
	{"txc_policy", IOV_TXC_POLICY, (0), 0, IOVT_BOOL, 0},
	{NULL, 0, 0, 0, 0, 0}
};
#else /* !BCMDBG */
#define txc_iovars NULL
#endif /* !BCMDBG */

/* module private states */
struct wlc_txc_info {
	wlc_info_t *wlc;
	uint16 scbh;
};

/* scb private states */
struct scb_txc_info {
	uint16	txhlen;		/* #bytes txh[] valid, 0=invalid */
	uint16	fifo;		/* fifo for the pkt */
	uint16	offset;		/* offset of actual data from txh array start point */
	uint16	d11hdr_len;	/* lenght of d11 mac hdr */
	uint8	prio;		/* pkt prio */
	uint8	ps_on;		/* the scb was in power save mode when cache was built */
	uint8	icv_len;	/* ICV length for security overhead */
	bool	valid;		/* Is the TXC cubby valid */
	/* Don't change the order of next two variables, as txh need to start
	 * at a 32bit aligned location
	 */
	uint	flags;		/* pkt flags */
	uint8	txh[TXOFF];	/* cached tx header */
#ifdef BCMDBG
	/* keep these debug stats at the end of the struct */
	uint	hit;
	uint	used;
	uint	added;
	uint	missed;
#endif
};

#define SCB_TXC_INFO(txc, scb) (SCB_CUBBY(scb, txc->scbh))

/* handy macros */
#ifdef BCMDBG
#define INCCNTHIT(sti) ((sti)->hit++)
#define INCCNTUSED(sti) ((sti)->used++)
#define INCCNTADDED(sti) ((sti)->added++)
#define INCCNTMISSED(sti) ((sti)->missed++)
#else
#define INCCNTHIT(sti)
#define INCCNTUSED(sti)
#define INCCNTADDED(sti)
#define INCCNTMISSED(sti)
#endif

/* WLF_ flags treated as miss when toggling */
#define WLPKTF_TOGGLE_MASK	WLF_TX_AMPDU_MPDU
/* WLF_ flags to save in cache */
#define WLPKTF_STORE_MASK	(WLPKTF_TOGGLE_MASK | WLF_MIMO | WLF_RATE_AUTO | WLF_NOIACK)

/* local function */
/* module entries */
#ifdef BCMDBG
static int wlc_txc_doiovar(void *ctx, uint32 actionid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif);
#else
#define wlc_txc_doiovar NULL
#endif
#if defined(BCMDBG)
static int wlc_txc_dump(void *ctx, struct bcmstrbuf *b);
#endif

/* scb cubby */
static int wlc_txc_scb_init(void *ctx, scb_t *scb);
#if defined(BCMDBG)
static void wlc_txc_scb_dump(void *ctx, scb_t *scb, struct bcmstrbuf *b);
#else
#define wlc_txc_scb_dump NULL
#endif

/* module entries */
wlc_txc_info_t *
BCMATTACHFN(wlc_txc_attach)(wlc_info_t *wlc)
{
	wlc_txc_info_t *txc;

	/* module states */
	if ((txc = MALLOCZ(wlc->osh, sizeof(*txc))) == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}

	TXC_CACHE_ENAB(wlc->pub) = TRUE;

	txc->wlc = wlc;

	/* reserve a cubby in the scb */
	if (wlc_scb_cubby_reserve(wlc, sizeof(scb_txc_info_t), 0, &txc->scbh, NULL,
		wlc_txc_scb_init, NULL, wlc_txc_scb_dump, txc)) {
		WL_ERROR(("wl%d: %s: cubby register for txc failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* register module up/down, watchdog, and iovar callbacks */
	if (wlc_module_register(wlc->pub, txc_iovars, "txc", txc, wlc_txc_doiovar,
	                        NULL, NULL, NULL) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_module_register() failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
#if defined(BCMDBG)
	wlc_dump_add_fns(wlc, "txc", wlc_txc_dump, NULL, txc);
#endif

	return txc;

fail:
	MODULE_DETACH(txc, wlc_txc_detach);
	return NULL;
}

void
BCMATTACHFN(wlc_txc_detach)(wlc_txc_info_t *txc)
{
	wlc_info_t *wlc;

	if (txc == NULL) {
		return;
	}

	wlc = txc->wlc;

	wlc_module_unregister(wlc->pub, "txc", txc);

	MFREE(wlc->osh, txc, sizeof(*txc));
}

#ifdef BCMDBG
/* handle related iovars */
static int
wlc_txc_doiovar(void *ctx, uint32 actionid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	wlc_txc_info_t *txc = (wlc_txc_info_t *)ctx;
	wlc_info_t *wlc = txc->wlc;
	int32 *ret_int_ptr;
	bool bool_val;
	int32 int_val = 0;
	int err = BCME_OK;

	BCM_REFERENCE(vsize);
	BCM_REFERENCE(alen);
	BCM_REFERENCE(wlcif);

	/* convenience int ptr for 4-byte gets (requires int aligned arg) */
	ret_int_ptr = (int32 *)a;

	if (plen >= (int)sizeof(int_val)) {
		bcopy(p, &int_val, sizeof(int_val));
	}

	bool_val = (int_val != 0) ? TRUE : FALSE;

	/* all iovars require mcnx being enabled */
	switch (actionid) {
	case IOV_GVAL(IOV_TXC):
		*ret_int_ptr = (int32)TXC_CACHE_ENAB(wlc->pub);
		break;

	case IOV_GVAL(IOV_TXC_POLICY):
		*ret_int_ptr = (int32)TXC_CACHE_ENAB(wlc->pub);
		break;

	case IOV_SVAL(IOV_TXC_POLICY):
		TXC_CACHE_ENAB(wlc->pub) = bool_val;
		break;

	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	if (!IOV_ISSET(actionid))
		return err;

	return err;
}
#endif /* BCMDBG */

#if defined(BCMDBG)
static int
BCMPAGEABLEFN(wlc_txc_dump)(void *ctx, struct bcmstrbuf *b)
{
	wlc_txc_info_t *txc = (wlc_txc_info_t *)ctx;

	bcm_bprintf(b, "txc %d policy %d\n", TXC_CACHE_ENAB(txc->wlc->pub),
		TXC_CACHE_ENAB(txc->wlc->pub));

	return BCME_OK;
}
#endif

/* retrieve tx header from the cache and copy it to the packet.
 * return d11txh pointer in the packet where the copy started.
 */
d11txhdr_t * BCMFASTPATH
wlc_txc_cp(wlc_tx_rtc_t *rtc, void *pkt, uint *flags)
{
	wlc_info_t *wlc;
	wlc_txc_info_t *txc;
	scb_txc_info_t *sti;
	d11txhdr_t *txh;
	uint txhlen;
	uint8 *cp;
	uint32 htc_code;
	bool htc_enab = FALSE;
	struct dot11_header *h;
	uint32 *phtc;
	uint8 *data;
	uint16 d11hdr_len;
	uint16 fc;
	uint16 offset;
	scb_t *scb;

	wlc = rtc->wlc;
	scb = rtc->scb;

	ASSERT(scb != NULL);

	txc = (wlc_txc_info_t *)wlc->txc;
	sti = SCB_TXC_INFO(txc, scb);
	ASSERT(sti != NULL && sti->valid);
	ASSERT(sti->txhlen);

	txhlen = sti->txhlen;

	/* Possibly append HTC+ if needed */
	htc_code = 0;
	if (SCB_QOS(scb) && rtc->he_htc_enab) {
		htc_enab = wlc_he_htc_rtc_tx(rtc, pkt);
		if (htc_enab) {
			htc_code = rtc->htc_code;
			txhlen += DOT11_HTC_LEN;
		}
	}

	/* basic sanity check the tx cache */
	ASSERT(txhlen <= wlc->txhroff);
	cp = PKTPUSH(wlc->osh, pkt, txhlen);
#if defined(WL_SPC)
	if (PKTISSPC(wlc->osh, pkt)) {
		/* PKTPUSH adjusts len but not spc_tot_len... */
		PKTADDTOTLEN(wlc->osh, pkt, txhlen);
	}
#endif
	bcopy(&sti->txh[0], cp, txhlen);

	txh = (d11txhdr_t *)(cp + sti->offset);
	if (htc_enab) {
		d11hdr_len = sti->d11hdr_len;
		h = (struct dot11_header *)((uint8 *)cp + txhlen - d11hdr_len - DOT11_HTC_LEN);
		fc = ltoh16(h->fc);
		/* Update ORDER bit in hdr */
		h->fc |= htol16(FC_ORDER);
		/* create room to insert htc+, move rest of hdr */
		offset = DOT11_A3_HDR_LEN + DOT11_QOS_LEN;
		if ((fc & (FC_TODS | FC_FROMDS)) == (FC_TODS | FC_FROMDS)) {
			offset += ETHER_ADDR_LEN;
		}
		data = (uint8 *)h;
		while (offset < d11hdr_len) {
			d11hdr_len--;
			data[d11hdr_len + DOT11_HTC_LEN] = data[d11hdr_len];
		}

		phtc = (uint32 *)(((uint8 *)h) + offset);
		*phtc = htol32(htc_code);

		/* For now only rev128 and higher will come here (!!AX supported chips). So
		 * use this knowledge to address the IVOffset update directly.
		 */
		txh->rev128.IVOffset_Lifetime_lo += DOT11_HTC_LEN;
		ASSERT(txh->rev128.IVOffset_Lifetime_lo < (1 << D11_REV128_LIFETIME_LO_SHIFT));
	}

	/* return the saved pkttag flags */
	*flags = sti->flags;

	/* Store the cached ICV length in runtime context */
	rtc->icv_len = sti->icv_len;

	INCCNTUSED(sti);

	return txh;
}

/* check if we can find anything in the cache */
bool BCMFASTPATH
wlc_txc_hit(wlc_txc_info_t *txc, scb_t *scb, void *sdu, uint16 pktlen, uint16 fifo, uint8 prio)
{
	wlc_info_t *wlc = txc->wlc;
	scb_txc_info_t *sti;
	uint miss;

	ASSERT(wlc->pub->_txc == TRUE);

	ASSERT(scb != NULL);

	sti = SCB_TXC_INFO(txc, scb);
	if (!sti->valid) {
		return FALSE;
	}

	miss = (sti->txhlen == 0);
	miss |= (fifo != sti->fifo);
	miss |= (prio != sti->prio);
	miss |= ((sti->flags & WLPKTF_TOGGLE_MASK) != (WLPKTTAG(sdu)->flags & WLPKTF_TOGGLE_MASK));
	miss |= ((pktlen >= wlc->fragthresh[WME_PRIO2AC(prio)]) &&
		((WLPKTTAG(sdu)->flags & WLF_AMSDU) == 0));
	if (BSSCFG_AP(SCB_BSSCFG(scb))) {
		miss |= (sti->ps_on != SCB_PS(scb));
	}
#if defined(BCMDBG) || defined(WLMSG_PRPKT)
	if (miss && WL_PRPKT_ON()) {
		printf("txc missed: scb "MACF" hdr_len %d pkt_len %d\n",
			ETHER_TO_MACF(scb->ea), sti->txhlen, pktlen);
	}
#endif

	if (miss == 0) {
		INCCNTHIT(sti);
		return TRUE;
	}

	INCCNTMISSED(sti);
	return FALSE;
}

/* install tx header from the packet into the cache */
void BCMFASTPATH
wlc_txc_add(wlc_txc_info_t *txc, scb_t *scb, void *pkt, uint16 txhlen, uint16 fifo,
	uint8 prio, uint16 txh_off, uint16 d11hdr_len, uint8 icv_len)
{
	wlc_info_t *wlc = txc->wlc;
	wlc_bsscfg_t *cfg;
	scb_txc_info_t *sti;
	d11txhdr_t *txh;
	osl_t *osh;
	struct dot11_header *h;
	uint16 fc;
	uint32 offset;
	uint8 *data;

	ASSERT(wlc->pub->_txc == TRUE);
	ASSERT(scb != NULL);

	sti = SCB_TXC_INFO(txc, scb);
	if (!sti->valid)
		return;

	cfg = SCB_BSSCFG(scb);
	BCM_REFERENCE(cfg);
	ASSERT(cfg != NULL);

	osh = wlc->osh;

#if defined(BCMDBG)
	/* validation moved from txc_cp */
	if (!(txhlen >= (D11_TXH_LEN + DOT11_A3_HDR_LEN) &&
		txhlen <= wlc->txhroff)) {
		WL_ERROR(("%s %s: txhlen=%d outside valid range\n",
			SCB_PFX(scb), __FUNCTION__, txhlen));
	}
#endif /* BCMDBG */

	ASSERT(txhlen >= (D11_TXH_LEN + DOT11_A3_HDR_LEN) &&
		txhlen <= wlc->txhroff);
	sti->offset = txh_off;
	sti->txhlen = txhlen;

	bcopy(PKTDATA(osh, pkt), &sti->txh[0], txhlen);
	/* With 11ax a dynamic field HTC+ got introduced. This field should not be
	 * cached, nor should the mac hdr default identify it to be included. So strip
	 * it away here if the machdr holds this field
	 */
	h = (struct dot11_header *)&sti->txh[txhlen - d11hdr_len];
	fc = ltoh16(h->fc);
	sti->d11hdr_len = d11hdr_len;
	if ((fc & FC_ORDER) && FC_SUBTYPE_ANY_QOS(FC_SUBTYPE(fc))) {
		/* Strip away HTC+ */
		h->fc = htol16(fc & ~FC_ORDER);
		/* move the data from after HTC to begin HTC (overwriting HTC) */
		offset = DOT11_A3_HDR_LEN + DOT11_QOS_LEN;
		if ((fc & (FC_TODS | FC_FROMDS)) == (FC_TODS | FC_FROMDS)) {
			offset += ETHER_ADDR_LEN;
		}
		data = (uint8 *)h;
		sti->d11hdr_len -= DOT11_HTC_LEN;
		while (offset < sti->d11hdr_len) {
			data[offset] = data[offset + DOT11_HTC_LEN];
			offset++;
		}
		sti->txhlen -= DOT11_HTC_LEN;
		/* For now only rev128 and higher will come here (11AX supported chips). So
		 * use this knowledge to address the IVOffset update directly.
		 */
		txh = (d11txhdr_t *)&sti->txh[sti->offset];
		txh->rev128.IVOffset_Lifetime_lo -= DOT11_HTC_LEN;
		ASSERT(txh->rev128.IVOffset_Lifetime_lo < (1 << D11_REV128_LIFETIME_LO_SHIFT));
	}

	sti->fifo = fifo;
	sti->prio = prio;
	sti->icv_len = icv_len;

	if (BSSCFG_AP(cfg)) {
		sti->ps_on = SCB_PS(scb);
	}
	/* need TXHDR flag to avoid going back to prep_sdu */
	sti->flags = WLF_TXHDR;
	sti->flags |= (WLPKTTAG(pkt)->flags & WLPKTF_STORE_MASK);

#if defined(BCMDBG) || defined(WLMSG_PRPKT)
	if (WL_PRPKT_ON()) {
		printf("install txc: scb "MACF" hdr_len %d\n", ETHER_TO_MACF(scb->ea), sti->txhlen);
	}
#endif

	INCCNTADDED(sti);
#ifdef WLCFP
	/* Enable CFP Txcache state only for AMPDU capable rates
	 * CFP bypass assumes its AMPDU path and always sets up txheaders
	 * for AMPDU transmissions
	 */
	if (CFP_ENAB(wlc->pub)) {
		if (WLPKTTAG(pkt)->flags & WLF_MIMO) {
			wlc_cfp_tcb_upd_cache_state(wlc, scb, TRUE);
		} else {
			wlc_cfp_tcb_upd_cache_state(wlc, scb, FALSE);
		}
	}
#endif
}

static int
wlc_txc_scb_init(void *ctx, scb_t *scb)
{
	wlc_txc_info_t *txc = (wlc_txc_info_t *)ctx;
	scb_txc_info_t *sti;

	sti = SCB_TXC_INFO(txc, scb);

	sti->valid = !SCB_INTERNAL(scb);

	return BCME_OK;
}

#if defined(BCMDBG)
static void
wlc_txc_scb_dump(void *ctx, scb_t *scb, struct bcmstrbuf *b)
{
	wlc_txc_info_t *txc = (wlc_txc_info_t *)ctx;
	scb_txc_info_t *sti;

	ASSERT(scb != NULL);

	sti = SCB_TXC_INFO(txc, scb);
	if (!sti->valid)
		return;

	bcm_bprintf(b, "     txc %d\n", TXC_CACHE_ENAB(txc->wlc->pub));
	bcm_bprintf(b, "\toffset %u length %u\n", sti->offset, sti->txhlen);
	bcm_bprhex(b, "\ttxh ", TRUE, sti->txh, txc->wlc->txhroff);
	bcm_bprintf(b, "\tflags 0x%x fifo %u prio %u ps %u\n",
		sti->flags, sti->fifo, sti->prio, sti->ps_on);
#ifdef BCMDBG
	bcm_bprintf(b, "\thit %u used %u added %u missed %u\n",
		sti->hit, sti->used, sti->added, sti->missed);
#endif
}
#endif

/* invalidate the cache entry */
void
wlc_txc_inv(wlc_txc_info_t *txc, scb_t *scb)
{
	scb_txc_info_t *sti;

	ASSERT(txc != NULL);
	ASSERT(scb != NULL);

	sti = SCB_TXC_INFO(txc, scb);
	if (!sti->txhlen)
		return;
#ifdef WLCFP
	if (CFP_ENAB(txc->wlc->pub)) {
		/* Invalidate TCB state for given scb */
		wlc_cfp_tcb_upd_cache_state(txc->wlc, scb, FALSE);
	}
#endif
	sti->txhlen = 0;
}

/* invalidate all cache entries */
void
wlc_txc_inv_all(wlc_txc_info_t *txc)
{
	scb_iter_t scbiter;
	scb_t *scb;

	if (!txc) {
		return;
	}
	FOREACHSCB(txc->wlc->scbstate, &scbiter, scb) {
		wlc_txc_inv(txc, scb);
	}
}
