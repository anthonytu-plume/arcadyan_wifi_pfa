/*
 * Linux Packet (skb) interface
 *
 * Copyright (C) 2026, Broadcom. All Rights Reserved.
 *
 * Permission to use, copy, modify, and/or distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR ANY
 * SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN ACTION
 * OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF OR IN
 * CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 *
 *
 * <<Broadcom-WL-IPTag/Open:>>
 *
 * $Id: linux_pkt.c 877811 2026-08-23 21:37:16Z $
 */

#define PKTFREE_NEW_API

#include <typedefs.h>
#include <bcmendian.h>
#include <linuxver.h>
#include <bcmdefs.h>

#include <linux/random.h>

#include <osl.h>
#include <bcmutils.h>
#include <pcicfg.h>

#include <linux/fs.h>
#include "linux_osl_priv.h"

#if defined(BCM_NBUFF)
#include <linux/nbuff.h>
#endif
#if defined(BCM_BLOG)
#include <wl_blog.h>
#endif

#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
#include "wl_erouter.h"

_Static_assert(sizeof(uint32) == 4,
	"uint32 must be 4 bytes (unsigned int);");

#endif /* CMWIFI & CMWIFI_EROUTER */

/* Audit the size and alignment of different control blocks in skb structure,
 * used by WL Driver
 *
 * @pkttag_struct_size size of structure wlc_pkttag_t
 * @return 1 for success, 0 for failure
 */
int
osl_skb_audit(unsigned long pkttag_struct_size)
{
	/* Audit skb->cb */

	if (pkttag_struct_size > sizeof(OSL_SKB_CB)) {
		printk("%s:%d - SKB Audit Failed\n", __FUNCTION__, __LINE__);
		return 0;
	}
	if (!ISALIGNED(OSL_SKB_CB, OSL_SKB_CB_ALIGN_SZ)) {
		printk("%s:%d - SKB Audit Failed\n", __FUNCTION__, __LINE__);
		return 0;
	}

#if defined(PKTC) && !(defined(CMWIFI) && defined(CMWIFI_EROUTER))
	/* Audit pktc->cb */

	if (OSL_CHAIN_NODE_SZ > sizeof(OSL_SKB_PKTC_CB)) {
		printk("%s:%d - SKB Audit Failed\n", __FUNCTION__, __LINE__);
		return 0;
	}

	if (!ISALIGNED(OSL_SKB_PKTC_CB, OSL_SKB_CB_ALIGN_SZ)) {
		printk("%s:%d - SKB Audit Failed\n", __FUNCTION__, __LINE__);
		return 0;
	}
#endif /* #if defined(PKTC) && !(defined(CMWIFI) && defined(CMWIFI_EROUTER)) */

	printk("%s: PASS\n", __FUNCTION__);

	return 1;
}

#if defined(CONFIG_BCM_KF_WL) && defined(BCM_PKTFWD)
#define OSL_PKTTAG_CLEAR(p) \
{ \
	struct sk_buff *s = (struct sk_buff *)(p); \
	unsigned long long * wl_cb = (unsigned long long *)&s->wl_cb[0]; \
	__OSL_PKTTAG_CLEAR(p); \
	ASSERT((sizeof(s->wl_cb) == 24)); \
	*(wl_cb + 0) = 0ULL; *(wl_cb + 1) = 0ULL; \
	*(wl_cb + 2) = 0ULL; \
}
#else
#define OSL_PKTTAG_CLEAR  __OSL_PKTTAG_CLEAR
#endif /* CONFIG_BCM_KF_WL */

/* BCM_OBJECT_TRACE - don't clear the first 4 byte that is the pkt sn */
#ifdef BCM_OBJECT_TRACE
#define __OSL_PKTTAG_CLEAR(p) \
do { \
	struct sk_buff *s = (struct sk_buff *)(p); \
	ASSERT(OSL_PKTTAG_SZ == 48); \
	*(uint32 *)(&s->cb[4]) = 0; \
	*(uint32 *)(&s->cb[8]) = 0; *(uint32 *)(&s->cb[12]) = 0; \
	*(uint32 *)(&s->cb[16]) = 0; *(uint32 *)(&s->cb[20]) = 0; \
	*(uint32 *)(&s->cb[24]) = 0; *(uint32 *)(&s->cb[28]) = 0; \
	*(uint32 *)(&s->cb[32]) = 0; *(uint32 *)(&s->cb[36]) = 0; \
	*(uint32 *)(&s->cb[40]) = 0; *(uint32 *)(&s->cb[44]) = 0; \
} while (0)
#elif defined(PKTC_TAG_IN_SKB_CB)
/* PKTC_TAG_IN_SKB_CB: uses cb[32] to cb[47] for PKTC */
#define __OSL_PKTTAG_CLEAR(p) \
do { \
	struct sk_buff *s = (struct sk_buff *)(p); \
	ASSERT(OSL_PKTTAG_SZ == 32); \
	*(uint32 *)(&s->cb[0]) = 0; *(uint32 *)(&s->cb[4]) = 0; \
	*(uint32 *)(&s->cb[8]) = 0; *(uint32 *)(&s->cb[12]) = 0; \
	*(uint32 *)(&s->cb[16]) = 0; *(uint32 *)(&s->cb[20]) = 0; \
	*(uint32 *)(&s->cb[24]) = 0; *(uint32 *)(&s->cb[28]) = 0; \
} while (0)
#else
#define __OSL_PKTTAG_CLEAR(p) \
do { \
	struct sk_buff *s = (struct sk_buff *)(p); \
	ASSERT(OSL_PKTTAG_SZ == 48); \
	*(uint32 *)(&s->cb[0]) = 0; *(uint32 *)(&s->cb[4]) = 0; \
	*(uint32 *)(&s->cb[8]) = 0; *(uint32 *)(&s->cb[12]) = 0; \
	*(uint32 *)(&s->cb[16]) = 0; *(uint32 *)(&s->cb[20]) = 0; \
	*(uint32 *)(&s->cb[24]) = 0; *(uint32 *)(&s->cb[28]) = 0; \
	*(uint32 *)(&s->cb[32]) = 0; *(uint32 *)(&s->cb[36]) = 0; \
	*(uint32 *)(&s->cb[40]) = 0; *(uint32 *)(&s->cb[44]) = 0; \
} while (0)
#endif /* BCM_OBJECT_TRACE */

#if !(defined(CMWIFI) && defined(CMWIFI_EROUTER) && !defined(BCMDONGLEHOST))
static struct sk_buff * BCMFASTPATH
osl_alloc_skb(osl_t *osh, unsigned int len)
{
	struct sk_buff *skb;

	gfp_t flags = (in_atomic() || irqs_disabled()) ? GFP_ATOMIC : GFP_KERNEL;
#ifdef DHD_USE_ATOMIC_PKTGET
	flags = GFP_ATOMIC;
#endif /* DHD_USE_ATOMIC_PKTGET */
	skb = __dev_alloc_skb(len, flags);
	return skb;
}
#endif /* !(CMWIFI && CMWIFI_EROUTER && !BCMDONGLEHOST) */

/* Reset the SKB header for packets which will be
 * consumed in the wl driver
 */
void
osl_pkt_reset(osl_t *osh, void *p, int max_pkt_bytes)
{
	struct sk_buff *skb = (struct sk_buff *)p;

	ASSERT(skb != NULL);
	ASSERT(osh != NULL);

	/* SKB header recycle */
	skb->data = skb->head + PKT_HEADROOM_DEFAULT;
#ifdef NET_SKBUFF_DATA_USES_OFFSET
	skb_set_tail_pointer(skb, (PKT_HEADROOM_DEFAULT + max_pkt_bytes));
#else
	skb->tail = skb->data + (PKT_HEADROOM_DEFAULT + max_pkt_bytes);
#endif /* NET_SKBUFF_DATA_USES_OFFSET */
	skb->len  = max_pkt_bytes;

	/* clear pkttag */
	if (OSH_PUB(osh).pkttag) {
		OSL_PKTTAG_CLEAR(skb);
	}
}

/* Convert a driver packet to native(OS) packet
 * In the process, packettag is zeroed out before sending up
 * IP code depends on skb->cb to be setup correctly with various options
 * In our case, that means it should be 0
 */
struct sk_buff * BCMFASTPATH
osl_pkt_tonative(osl_t *osh, void *pkt)
{
	struct sk_buff *cskb, *nskb;
	uint32	pktcnt = 0;

#if defined(BCM_NBUFF)
	ASSERT(IS_SKBUFF_PTR(pkt));
#endif /* BCM_NBUFF */

	/* walk the PKTCLINK() list */
	for (cskb = (struct sk_buff *)pkt;
	     cskb != NULL;
	     cskb = PKTISCHAINED(cskb) ? PKTCLINK(cskb) : NULL) {

		/* walk the pkt buffer list */
		for (nskb = cskb; nskb; nskb = nskb->next) {

			/* Increment the packet counter */
			pktcnt++;

			/* clear pkttag inside pkt list */
			if (OSH_PUB(osh).pkttag)
				OSL_PKTTAG_CLEAR(nskb);

#ifdef BCMDBG_CTRACE
			DEL_CTRACE(osh, nskb);
#endif /* BCMDBG_CTRACE */
		}
	}

	atomic_sub(pktcnt, &osh->cmn->pktalloced);
	return (struct sk_buff *)pkt;
}

/* Convert a native(OS) packet to driver packet.
 * In the process, native packet is destroyed, there is no copying
 * Also, a packettag is zeroed out
 */
#ifdef BCMDBG_CTRACE
void * BCMFASTPATH
osl_pkt_frmnative(osl_t *osh, void *pkt, int line, char *file)
#else
void * BCMFASTPATH
osl_pkt_frmnative(osl_t *osh, void *pkt)
#endif /* BCMDBG_CTRACE */
{
	struct sk_buff *cskb;
	struct sk_buff *nskb;
	unsigned long pktalloced = 0;

#if defined(BCM_NBUFF)
	ASSERT(IS_SKBUFF_PTR(pkt));
#endif /* BCM_NBUFF */

	/* walk the PKTCLINK() list */
	for (cskb = (struct sk_buff *)pkt;
	     cskb != NULL;
	     cskb = PKTISCHAINED(cskb) ? PKTCLINK(cskb) : NULL) {

		/* walk the pkt buffer list */
		for (nskb = cskb; nskb; nskb = nskb->next) {

			/* Increment the packet counter */
			pktalloced++;

			/* clear pkttag inside pkt list */
			if (OSH_PUB(osh).pkttag)
				OSL_PKTTAG_CLEAR(nskb);

			/* clean the 'prev' pointer
			 * Kernel 3.18 is leaving skb->prev pointer set to skb
			 * to indicate a non-fragmented skb
			 */
			nskb->prev = NULL;

#ifdef BCMDBG_CTRACE
			ADD_CTRACE(osh, nskb, file, line);
#endif /* BCMDBG_CTRACE */
		}
	}

	/* Increment the packet counter */
	atomic_add(pktalloced, &osh->cmn->pktalloced);

	return (void *)pkt;
}

/* Return a new packet. zero out pkttag */
#ifdef BCMDBG_CTRACE
void * BCMFASTPATH
linux_pktget(osl_t *osh, uint len, int line, char *file)
#else
#ifdef BCM_OBJECT_TRACE
void * BCMFASTPATH
linux_pktget(osl_t *osh, uint len, int line, const char *caller)
#else
void * BCMFASTPATH
linux_pktget(osl_t *osh, uint len)
#endif /* BCM_OBJECT_TRACE */
#endif /* BCMDBG_CTRACE */
{
	struct sk_buff *skb;
	uchar num = 0;
	if (lmtest != FALSE) {
		get_random_bytes(&num, sizeof(uchar));
		if ((num + 1) <= (256 * lmtest / 100))
			return NULL;
	}

#if defined(CMWIFI) && defined(CMWIFI_EROUTER) && !defined(BCMDONGLEHOST)
	if ((skb = wlerouter_alloc_skb(osh->pdev, len, false))) {
#else
	if ((skb = osl_alloc_skb(osh, len))) {
#endif /* CMWIFI && CMWIFI_EROUTER && !BCMDONGLEHOST */
#ifdef BCMDBG
		skb_put(skb, len);
#else
		skb->tail += len;
		skb->len  += len;
#endif
		skb->priority = 0;

		/* clear pkttag */
		if (OSH_PUB(osh).pkttag) {
			OSL_PKTTAG_CLEAR(skb);
		}

#ifdef BCMDBG_CTRACE
		ADD_CTRACE(osh, skb, file, line);
#endif
		atomic_inc(&osh->cmn->pktalloced);
#ifdef BCM_OBJECT_TRACE
		bcm_object_trace_opr(skb, BCM_OBJDBG_ADD_PKT, caller, line);
#endif /* BCM_OBJECT_TRACE */
	}

	return ((void*) skb);
}

#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
/* Return a new packet. zero out pkttag */
#if defined(BCMDBG_CTRACE)
void * BCMFASTPATH
osl_pktget_data(osl_t *osh, uint len, int line, char *file)
#elif defined(BCM_OBJECT_TRACE)
void * BCMFASTPATH
osl_pktget_data(osl_t *osh, uint len, int line, const char *caller)
#else
void * BCMFASTPATH
osl_pktget_data(osl_t *osh, uint len)
#endif
{
	struct sk_buff *skb;
#if defined(BCMDONGLEHOST)
	if (wler_is_accelerated(0, OSL_PCIE_BUS(osh), false)) {
#endif /* BCMDONGLEHOST */
		if ((skb = wlerouter_alloc_skb(osh->pdev, len, false))) {
			skb->tail += len;
			skb->len  += len;
			skb->priority = 0;

			/* clear pkttag */
			if (OSH_PUB(osh).pkttag) {
				OSL_PKTTAG_CLEAR(skb);
			}

#ifdef BCMDBG_CTRACE
			ADD_CTRACE(osh, skb, file, line);
#endif
			atomic_inc(&osh->cmn->pktalloced);
		}
		return ((void*) skb);
#if defined(BCMDONGLEHOST)
	}

	return ((void*)linux_pktget(osh, len));
#endif /* BCMDONGLEHOST */
}
#endif /* CMWIFI && CMWIFI_EROUTER */

static void BCMFASTPATH
linux_pktfree_callbacks(osl_t *osh, void *pkt, bool send)
{
	if (send) {
		if (OSH_PUB(osh).tx_fn) {
			OSH_PUB(osh).tx_fn(OSH_PUB(osh).tx_ctx, pkt, 0);
		}
	} else {
		if (OSH_PUB(osh).rx_fn) {
			OSH_PUB(osh).rx_fn(OSH_PUB(osh).rx_ctx, pkt);
		}
	}

	PKTDBG_TRACE(osh, (void *) pkt, PKTLIST_PKTFREE);
}

#ifdef BPM_BULK_FREE
/* Free the driver packet. Free the tag if present */
#ifdef BCM_OBJECT_TRACE
void BCMFASTPATH
linux_pktfree_slow(osl_t *osh, void *p, bool docb, bool send, int line, const char *caller)
#else
void BCMFASTPATH
linux_pktfree_slow(osl_t *osh, void *p, bool docb, bool send)
#endif /* BCM_OBJECT_TRACE */
{
	struct sk_buff *skb, *nskb;
	uint32 pkt_cnt = 0;

	if (osh == NULL)
		return;

	if (docb) {
		linux_pktfree_callbacks(osh, p, send);
	}

#if defined(BCM_WKB)
	if (IS_WKBUFF_PTR(p)) {

		/* Recycle the packet through MSGBUF (HWSPC) rings */
		if (OSH_PUB(osh).recycle_fn != NULL) {
			/* recycle_fn will also take care of OSH accounting */
			if (OSH_PUB(osh).recycle_fn(OSH_PUB(osh).recycle_ctx, p, send) == BCME_OK) {
				return;
			}
		}

		/* Continue with non-MSGBUF path */
		pkt_cnt = pktcnt(osh, p);
		atomic_sub(pkt_cnt, &osh->cmn->pktalloced);
		nbuff_free(p);
		return;
	}
#endif /* BCM_WKB */

#if defined(BCM_NBUFF)
	ASSERT(IS_SKBUFF_PTR(p));
#endif /* BCM_NBUFF */

	skb = (struct sk_buff*) p;

	/* perversion: we use skb->next to chain multi-skb packets */
	while (skb) {

		pkt_cnt++;
		nskb = skb->next;
		skb->next = NULL;

#ifdef BCMDBG_CTRACE
		DEL_CTRACE(osh, skb);
#endif

#ifdef BCM_OBJECT_TRACE
		bcm_object_trace_opr(skb, BCM_OBJDBG_REMOVE, caller, line);
#endif /* BCM_OBJECT_TRACE */

#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
		if (wlerouter_free_skb(skb) < 0)
#endif
		{
			if (skb->destructor) {
				/* cannot kfree_skb() on hard IRQ (net/core/skbuff.c) if
				 * destructor exists
				 */
				dev_kfree_skb_any(skb);
			} else {
				/* can free immediately (even in_irq()) if destructor
				 * does not exist
				 */
				dev_kfree_skb(skb);
			}
		}

		skb = nskb;
	}

	atomic_sub(pkt_cnt, &osh->cmn->pktalloced);
}

void
linux_commit_pkt_free_list(osl_t *osh)
{
	pkt_free_list_t	*pkt_free_list;

	/* commit pending SKBs (if any) to skbfree thread */
	pkt_free_list = &(OSH_PUB(osh).skb_free_list);
	if (pkt_free_list->len) {

		ASSERT(BCM_PKT_FREE_OFFLOAD_ENAB(osh));
		atomic_sub(pkt_free_list->len, &osh->cmn->pktalloced);

		dev_kfree_skb_thread_bulk(pkt_free_list->head, pkt_free_list->tail,
				pkt_free_list->len);

		pkt_free_list->head = NULL;
		pkt_free_list->tail = NULL;
		pkt_free_list->len = 0;
	}

#if defined(BCM_WKB)
	/* commit pending WKBs (if any) to skbfree thread */
	pkt_free_list = &(OSH_PUB(osh).wkb_free_list);

	if (pkt_free_list->len) {

		ASSERT(BCM_PKT_FREE_OFFLOAD_ENAB(osh));
		atomic_sub(pkt_free_list->len, &osh->cmn->pktalloced);

		nbuff_free_pktlist(pkt_free_list->head, pkt_free_list->tail,
				pkt_free_list->len);

		pkt_free_list->head = NULL;
		pkt_free_list->tail = NULL;
		pkt_free_list->len = 0;
	}
#endif /* BCM_WKB */
}
#endif /* BPM_BULK_FREE */

/*
 * BCM_OBJECT_TRACE requires a caller site to be an argument. Instead of a bunch
 * of ifdefs and elses around the function definition and call sites, let's just
 * use a macro for the optional argument.
 */
#ifdef BCM_OBJECT_TRACE
#define BCM_OBJECT_TRACE_ARGS line, caller
#else
#define BCM_OBJECT_TRACE_ARGS 0, NULL
#endif

static inline void BCMFASTPATH
linux_pktfree_do_traces(osl_t *osh, struct sk_buff *skb, int line, const char *caller)
{

	BCM_REFERENCE(line);
	BCM_REFERENCE(caller);
#ifdef BCMDBG_CTRACE
	DEL_CTRACE(osh, skb);
#endif

#ifdef BCM_OBJECT_TRACE
	bcm_object_trace_opr(skb, BCM_OBJDBG_REMOVE, caller, line);
#endif /* BCM_OBJECT_TRACE */
}

#ifdef BCM_SKB_FREE_OFFLOAD
#ifdef BPM_BULK_FREE
static inline void BCMFASTPATH
linux_pktfree_offload_bulk(osl_t *osh, pkt_free_list_t *pkt_free_list,
	void *first, void *last, uint32 pkt_cnt, bool commit)
{
	pkt_free_list->len += pkt_cnt;

	if (pkt_free_list->head) {
#if defined(BCM_WKB)
		if (IS_WKBUFF_PTR(pkt_free_list->head)) {
			ASSERT(IS_WKBUFF_PTR(first));
			PKTSETLINK(pkt_free_list->tail, first);
		} else
#endif /* BCM_WKB */
		{
			PKTSETNEXT(osh, pkt_free_list->tail, first);
		}
	} else {
		pkt_free_list->head = first;
	}

	pkt_free_list->tail = last;

	/* Commit to skbfree thread only after budget
	 * no of skb or wl down is triggered
	 */
	if (commit || OSH_PUB(osh).wl_going_down ||
		(pkt_free_list->len >= BCM_PKT_FREE_OFFLOAD_BUDGET)) {
		linux_commit_pkt_free_list(osh);
	}
}
#endif /* BPM_BULK_FREE */

static inline void BCMFASTPATH
linux_pktfree_offload(osl_t *osh, struct sk_buff *skb, bool send, int line, const char *caller)
{
	struct sk_buff *fskb, *pskb;
	uint32 skbcnt = 0;
#ifdef BPM_BULK_FREE
	bool	commit_freelist = FALSE;
#endif /* BPM_BULK_FREE */

	BCM_REFERENCE(line);
	BCM_REFERENCE(caller);
	fskb = skb;

	/* perversion: we use skb->next to chain multi-skb packets */
	while (skb) {
#if defined(CONFIG_HAVE_SKBUFF_WL_SPC_V2)
		/*
		 * a non-spc might have been marked a candidate but might have
		 * been sent up without actually being converted to an SPC.
		 * Clear all SKBs anyhow here.
		 */
		PKTCLRSPCCANDIDATE(osh, skb);
#endif /* CONFIG_HAVE_SKBUFF_WL_SPC_V2 */
		pskb = skb;
		skbcnt++;

		linux_pktfree_do_traces(osh, skb, BCM_OBJECT_TRACE_ARGS);

#ifdef BPM_BULK_FREE
		if (!(skb->recycle_flags & SKB_RECYCLE)) {
			/* If freelist has host generated packets, free up the list immediately */
			commit_freelist = TRUE;
		}
#endif /* BPM_BULK_FREE */

		skb = skb->next;
	}

#ifdef BPM_BULK_FREE
	linux_pktfree_offload_bulk(osh, &(OSH_PUB(osh).skb_free_list),
		fskb, pskb, skbcnt, commit_freelist);
#else /* !  BPM_BULK_FREE */
	atomic_sub(skbcnt, &osh->cmn->pktalloced);
	dev_kfree_skb_thread_bulk(fskb);
#endif /* ! BPM_BULK_FREE */

}
#endif /* BCM_SKB_FREE_OFFLOAD */

#if defined(BCM_WKB)
/* WKB equivalent of linux_pktfree_offload
 * No need to break the AMSDU chain, wkb_free will take care of it
 */
static inline void BCMFASTPATH
linux_pktfree_wkb(osl_t *osh, void *p, bool send, int line, const char *caller)
{
	uint32 pkt_cnt = 0;

#ifdef BCM_SKB_FREE_OFFLOAD
	if (BCM_PKT_FREE_OFFLOAD_ENAB(osh)) {
		bool commit_freelist = FALSE;

		if (PKT_HAS_LNX_DB(p)) {
			/* If packet is a Linux host generated, free up the list immediately */
			commit_freelist = TRUE;
		}

		/* Update packet accounting for Legacy AMSDU chain
		 * SPC is accounted as only one packet
		 */
		if (!PKTISSPC(osh, p) && PKTNEXT(osh, p)) {
			pkt_cnt = pktcnt(osh, p);
			/* Head MSDU will be accounted by offload API linux_commit_pkt_free_list */
			atomic_sub(pkt_cnt - 1, &osh->cmn->pktalloced);
		}

		linux_pktfree_offload_bulk(osh, &(OSH_PUB(osh).wkb_free_list),
			p, p, 1, commit_freelist);
	} else
#endif /* BCM_SKB_FREE_OFFLOAD */
	{
		if (!PKTISSPC(osh, p) && PKTNEXT(osh, p)) {
			pkt_cnt = pktcnt(osh, p);
		} else {
			pkt_cnt = 1;
		}

		atomic_sub(pkt_cnt, &osh->cmn->pktalloced);
		nbuff_free(p);
	}
}
#endif /* BCM_WKB */

/* Free the driver packet. Free the tag if present */
#ifdef BCM_OBJECT_TRACE
void BCMFASTPATH
linux_pktfree(osl_t *osh, void *p, bool docb, bool send, int line, const char *caller)
#else
void BCMFASTPATH
linux_pktfree(osl_t *osh, void *p, bool docb, bool send)
#endif /* BCM_OBJECT_TRACE */
{
	struct sk_buff *skb, *nskb;
	uint32	pkt_cnt = 0;

	if (osh == NULL)
		return;

	ASSERT(p);

	if (docb) {
		linux_pktfree_callbacks(osh, p, send);
	}

#if defined(BCM_WKB)
	if (IS_WKBUFF_PTR(p)) {
		/* Recycle the packet through MSGBUF (HWSPC) rings */
		if (OSH_PUB(osh).recycle_fn != NULL) {

			/* recycle_fn will also take care of OSH accounting */
			if (OSH_PUB(osh).recycle_fn(OSH_PUB(osh).recycle_ctx, p, send) == BCME_OK) {
				return;
			}

			/* Continue with non-MSGBUF path */
		}

		linux_pktfree_wkb(osh, p, send, BCM_OBJECT_TRACE_ARGS);
		return;
	}
#endif /* BCM_WKB */

#if defined(BCM_NBUFF)
	if (!IS_SKBUFF_PTR(p)) {
		nbuff_free(p);
		return;
	}
#endif /* BCM_NBUFF */

	skb = (struct sk_buff *) p;

#if defined(BCM_SKB_FREE_OFFLOAD)
	if (BCM_PKT_FREE_OFFLOAD_ENAB(osh)) {
		ASSERT(IS_SKBUFF_PTR(p));
		linux_pktfree_offload(osh, skb, send, BCM_OBJECT_TRACE_ARGS);
		return;
	}
#endif /* BCM_SKB_FREE_OFFLOAD */

	/* perversion: we use skb->next to chain multi-skb packets */
	while (skb) {
		pkt_cnt++;
		nskb = skb->next;

		linux_pktfree_do_traces(osh, skb, BCM_OBJECT_TRACE_ARGS);

#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
		if (wlerouter_free_skb(skb) < 0)
#endif
		{
			if (skb->destructor) {
				/* cannot kfree_skb() on hard irq
				 * (net/core/skbuff.c) if
				 * destructor exists
				 */
				dev_kfree_skb_any(skb);
			} else {
				/* can free immediately (even in_irq())
				 * if destructor does not exist
				 */
				dev_kfree_skb(skb);
			}
		}

		skb = nskb;
	}
	atomic_sub(pkt_cnt, &osh->cmn->pktalloced);
}

/* Clone a packet.
 * The pkttag contents are NOT cloned.
 */
#ifdef BCMDBG_CTRACE
void *
osl_pktdup(osl_t *osh, void *skb, int line, char *file)
#else
#ifdef BCM_OBJECT_TRACE
void *
osl_pktdup(osl_t *osh, void *skb, int line, const char *caller)
#else
void *
osl_pktdup(osl_t *osh, void *skb)
#endif /* BCM_OBJECT_TRACE */
#endif /* BCMDBG_CTRACE */
{
	void * p;

	ASSERT(!PKTISCHAINED(skb));

	/* clear the CTFBUF flag if set and map the rest of the buffer
	 * before cloning.
	 */
	PKTCTFMAP(osh, skb);

#if defined(CMWIFI) && defined(CMWIFI_EROUTER) && !defined(CMWIFI_33940)
	if (wler_is_native_buffer(skb, 0)) {
		if ((p = wler_clone_skbuf((void *)skb)) == NULL)
			return NULL;
	} else {
#endif /* CMWIFI && CMWIFI_EROUTER && !CMWIFI_33940 */

	if ((p = skb_clone((struct sk_buff *)skb, GFP_ATOMIC)) == NULL)
		return NULL;

#if defined(CMWIFI) && defined(CMWIFI_EROUTER) && !defined(CMWIFI_33940)
	}
#endif /* CMWIFI && CMWIFI_EROUTER && !CMWIFI_33940 */

	/* skb_clone copies skb->cb.. we don't want that */
	if (OSH_PUB(osh).pkttag)
		OSL_PKTTAG_CLEAR(p);

	/* Increment the packet counter */
	atomic_inc(&osh->cmn->pktalloced);
#ifdef BCM_OBJECT_TRACE
	bcm_object_trace_opr(p, BCM_OBJDBG_ADD_PKT, caller, line);
#endif /* BCM_OBJECT_TRACE */

#ifdef BCMDBG_CTRACE
	ADD_CTRACE(osh, (struct sk_buff *)p, file, line);
#endif
	return (p);
}

/* Copy a packet.
 * The pkttag contents are NOT cloned.
 */
#ifdef BCMDBG_CTRACE
void *
osl_pktdup_cpy(osl_t *osh, void *skb, int line, char *file)
#else
#ifdef BCM_OBJECT_TRACE
void *
osl_pktdup_cpy(osl_t *osh, void *skb, int line, const char *caller)
#else
void *
osl_pktdup_cpy(osl_t *osh, void *skb)
#endif /* BCM_OBJECT_TRACE */
#endif /* BCMDBG_CTRACE */
{
	void * p;
#if defined(BCM_BLOG) && defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING)
	struct blog_t *blog_p = ((struct sk_buff *)skb)->blog_p;
#endif

	ASSERT(!PKTISCHAINED(skb));

	/* clear the CTFBUF flag if set and map the rest of the buffer
	 * before cloning.
	 */
	PKTCTFMAP(osh, skb);

	if ((p = pskb_copy((struct sk_buff *)skb, GFP_ATOMIC)) == NULL)
		return NULL;

	/* Clear PKTC  context */
	PKTSETCLINK(p, NULL);
	PKTCCLRFLAGS(p);
	PKTCSETCNT(p, 1);
	PKTCSETLEN(p, PKTLEN(osh, skb));

	/* skb_clone copies skb->cb.. we don't want that */
	if (OSH_PUB(osh).pkttag)
		OSL_PKTTAG_CLEAR(p);

	/* Increment the packet counter */
	atomic_inc(&osh->cmn->pktalloced);
#ifdef BCM_OBJECT_TRACE
	bcm_object_trace_opr(p, BCM_OBJDBG_ADD_PKT, caller, line);
#endif /* BCM_OBJECT_TRACE */

#ifdef BCMDBG_CTRACE
	ADD_CTRACE(osh, (struct sk_buff *)p, file, line);
#endif
#if defined(BCM_BLOG) && defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING)
	if (blog_p) {
		/* pskb_cpy transfer blog to coped skb, to allocate
		 * a new blog and assigned to original skb
		 */
#ifndef BCM_WLAN_MCAST_BLOG_SHARED_INFO
		if (blog_skb((struct sk_buff *)skb) != NULL)
			blog_copy(((struct sk_buff *)skb)->blog_p, ((struct sk_buff *)p)->blog_p);
		else
			ASSERT(((struct sk_buff *)skb)->blog_p != NULL);
#else
		wl_mcast_blog_clone_handler(skb, p);
#endif
	}
#endif  /* BCM_BLOG && BCM_WLAN_PER_CLIENT_FLOW_LEARNING */
	return (p);
}

#ifdef BCMDBG_CTRACE
int osl_pkt_is_frmnative(osl_t *osh, struct sk_buff *pkt)
{
	unsigned long flags;
	struct sk_buff *skb;
	int ck = FALSE;

	spin_lock_irqsave(&osh->ctrace_lock, flags);

	list_for_each_entry(skb, &osh->ctrace_list, ctrace_list) {
		if (pkt == skb) {
			ck = TRUE;
			break;
		}
	}

	spin_unlock_irqrestore(&osh->ctrace_lock, flags);
	return ck;
}

void osl_ctrace_dump(osl_t *osh, struct bcmstrbuf *b)
{
	unsigned long flags;
	struct sk_buff *skb;
	int idx = 0;
	int i, j;

	spin_lock_irqsave(&osh->ctrace_lock, flags);

	if (b != NULL)
		bcm_bprintf(b, " Total %d sbk not free\n", osh->ctrace_num);
	else
		printk(" Total %d sbk not free\n", osh->ctrace_num);

	list_for_each_entry(skb, &osh->ctrace_list, ctrace_list) {
		if (b != NULL)
			bcm_bprintf(b, "[%d] skb %p:\n", ++idx, skb);
		else
			printk("[%d] skb %p:\n", ++idx, skb);

		for (i = 0; i < skb->ctrace_count; i++) {
			j = (skb->ctrace_start + i) % CTRACE_NUM;
			if (b != NULL)
				bcm_bprintf(b, "    [%s(%d)]\n", skb->func[j], skb->line[j]);
			else
				printk("    [%s(%d)]\n", skb->func[j], skb->line[j]);
		}
		if (b != NULL)
			bcm_bprintf(b, "\n");
		else
			printk("\n");
	}

	spin_unlock_irqrestore(&osh->ctrace_lock, flags);

	return;
}
#endif /* BCMDBG_CTRACE */

/*
 * BINOSL selects the slightly slower function-call-based binary compatible osl.
 */
#ifdef BINOSL
bool
osl_pktshared(void *skb)
{
	return (((struct sk_buff*)skb)->cloned);
}

uchar*
osl_pktdata(osl_t *osh, void *skb)
{
	return (((struct sk_buff*)skb)->data);
}

uint
osl_pktlen(osl_t *osh, void *skb)
{
	return (((struct sk_buff*)skb)->len);
}

uint
osl_pktheadroom(osl_t *osh, void *skb)
{
	return (uint) skb_headroom((struct sk_buff *) skb);
}

uint
osl_pkttailroom(osl_t *osh, void *skb)
{
	return (uint) skb_tailroom((struct sk_buff *) skb);
}

void*
osl_pktnext(osl_t *osh, void *skb)
{
	return (((struct sk_buff*)skb)->next);
}

void
osl_pktsetnext(void *skb, void *x)
{
	((struct sk_buff*)skb)->next = (struct sk_buff*)x;
}

void
osl_pktsetlen(osl_t *osh, void *skb, uint len)
{
	__skb_trim((struct sk_buff*)skb, len);
}

uchar*
osl_pktpush(osl_t *osh, void *skb, int bytes)
{
	return (skb_push((struct sk_buff*)skb, bytes));
}

uchar*
osl_pktpull(osl_t *osh, void *skb, int bytes)
{
	return (skb_pull((struct sk_buff*)skb, bytes));
}

void*
osl_pkttag(void *skb)
{
	return ((void*)(((struct sk_buff*)skb)->cb));
}

void*
osl_pktlink(void *skb)
{
	return (((struct sk_buff*)skb)->prev);
}

void
osl_pktsetlink(void *skb, void *x)
{
	((struct sk_buff*)skb)->prev = (struct sk_buff*)x;
}

uint
osl_pktprio(void *skb)
{
	return (((struct sk_buff*)skb)->priority);
}

void
osl_pktsetprio(void *skb, uint x)
{
	((struct sk_buff*)skb)->priority = x;
}

void *
osl_pktdev(void *skb)
{
	return (void *)(((struct sk_buff*)skb)->dev);
}

void
osl_pktsetdev(void *skb, void *devx)
{
	((struct sk_buff*)skb)->dev = (struct net_device)dev;
}
#endif	/* BINOSL */

uint
osl_pktalloced(osl_t *osh)
{
	return (atomic_read(&osh->cmn->pktalloced));
}

uint
osl_pktalloced_persistently(osl_t *osh)
{
	return (atomic_read(&osh->cmn->persistently));
}

void
osl_pktalloced_persistently_inc(osl_t *osh, uint cnt)
{
	atomic_add(cnt, &osh->cmn->persistently);
}

void
osl_pktalloced_persistently_dec(osl_t *osh, uint cnt)
{
	atomic_sub(cnt, &osh->cmn->persistently);
}

#if defined(TSQ_MULTIPLIER)
#include <linux/kallsyms.h>
#include <net/sock.h>
void
osl_pkt_orphan_partial(struct sk_buff *skb)
{
	uint32 fraction;
	static void *p_tcp_wfree = NULL;

	if (!skb->destructor || skb->destructor == sock_wfree)
		return;

	if (unlikely(!p_tcp_wfree)) {
		char sym[KSYM_SYMBOL_LEN];
		sprint_symbol(sym, (unsigned long)skb->destructor);
		sym[9] = 0;
		if (!strcmp(sym, "tcp_wfree"))
			p_tcp_wfree = skb->destructor;
		else
			return;
	}

	if (unlikely(skb->destructor != p_tcp_wfree || !skb->sk))
		return;

	/* abstract a certain portion of skb truesize from the socket
	 * sk_wmem_alloc to allow more skb can be allocated for this
	 * socket for better cusion meeting WiFi device requirement
	 */
	fraction = skb->truesize * (TSQ_MULTIPLIER - 1) / TSQ_MULTIPLIER;
	skb->truesize -= fraction;
#if LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 85)
	atomic_sub(fraction, (atomic_t *)&skb->sk->sk_wmem_alloc);
#else
	atomic_sub(fraction, &skb->sk->sk_wmem_alloc);
#endif /* LINUX_VERSION >= 5.4.85 */
}
#endif /* TSQ_MULTIPLIER */

#ifdef BCM_BLOG
uint
osl_pktprio(void *p)
{
#if defined(BCM_SKB_MARK_ACCESSORS)
	return skb_bcmmark_get_q_prio((struct sk_buff*)p);
#else /* !BCM_SKB_MARK_ACCESSORS */
	return (((struct sk_buff*)p)->mark>>PRIO_LOC_NFMARK & 0x7);
#endif /* !BCM_SKB_MARK_ACCESSORS */
}

void
osl_pktsetprio(void *p, uint x)
{
#if defined(BCM_SKB_MARK_ACCESSORS)
	skb_bcmmark_set_q_prio((struct sk_buff*)p, x);
#else /* !BCM_SKB_MARK_ACCESSORS */
	((struct sk_buff*)p)->mark &= ~(0x7 << PRIO_LOC_NFMARK);
	((struct sk_buff*)p)->mark |= (x & 0x7) << PRIO_LOC_NFMARK;
#endif /* !BCM_SKB_MARK_ACCESSORS */
}
#endif /* BCM_BLOG */

void
osl_pkt_account(osl_t *osh, int skb_cnt, bool add)
{
	if (add)
		atomic_add(skb_cnt, &osh->cmn->pktalloced);
	else
		atomic_sub(skb_cnt, &osh->cmn->pktalloced);
}

/* use platform specific packet free to skb and non-skb data packet on list
 * (e.g. fpm buffers for cmwifi platform)
 */
void
osl_pkt_queue_purge(osl_t *osh, struct sk_buff_head * list)
{
#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
	struct sk_buff *skb;
	while ((skb = skb_dequeue(list)) != NULL) {
		(void)wlerouter_free_skb(skb);
	}
#else
	skb_queue_purge(list);
#endif /* CMWIFI */
}
