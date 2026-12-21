/*
 * Broadcom Dongle Host Driver (DHD), CM WiFi Linux-specific impl.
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
 * $Id: dhd_cmwifi.c 880967 2026-10-22 00:20:39Z $
 */

#include <typedefs.h>
#include <linuxver.h>
#include <osl.h>

#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/slab.h>
#include <linux/skbuff.h>
#include <linux/netdevice.h>
#include <linux/inetdevice.h>
#include <linux/rtnetlink.h>
#include <linux/etherdevice.h>
#include <linux/random.h>
#include <linux/spinlock.h>
#include <linux/ethtool.h>
#include <linux/fcntl.h>
#include <linux/fs.h>
#include <linux/ip.h>
#include <linux/reboot.h>
#include <linux/notifier.h>
#include <net/addrconf.h>
#include <net/sch_generic.h>
#ifdef ENABLE_ADAPTIVE_SCHED
#include <linux/cpufreq.h>
#endif /* ENABLE_ADAPTIVE_SCHED */

#include <bcmutils.h>
#include <siutils.h>
#include <bcmendian.h>

#include <bcmipv6.h>
#include <dngl_stats.h>
#include <dhd_linux_wq.h>
#include <dhd.h>
#include <dhd_linux.h>

#include <ethernet.h>

#include <dhd_flowring.h>
#include <dhd_bus.h>
#include <dhd_proto.h>
#include <dhd_dbg.h>
#include <wl_core.h>

#ifdef CONFIG_COMPAT
#include <linux/compat.h>
#endif

#ifdef DHD_WMF
#include <dhd_wmf_linux.h>
#endif /* DHD_WMF */

#ifdef CMWIFI
#include <net/sock.h>
#include <linux/netlink.h>
#include <linux/skbuff.h>
#ifdef CMWIFI_EROUTER
#include <bcmnethooks.h>
#include <dqnet.h>
#include <dhd_cmwifi.h>
#include <wl_erouter.h>
#endif /* CMWIFI_EROUTER */
#endif /* CMWIFI */

#if defined(BCM_DHD_RUNNER)
#include <dhd_runner.h>
#if defined(CMWIFI_33940)
#include <r2g_adapter.h>
#endif /* CMWIFI_33940 */
#endif /* BCM_DHD_RUNNER */

#if defined(DHD_TCP_WINSIZE_ADJUST)
#include <linux/tcp.h>
#include <net/tcp.h>
#endif /* DHD_TCP_WINSIZE_ADJUST */

#ifdef MLO_BCMC
#include <dhd_mlo_ipc.h>
#include <mlo_ipc.h>
#endif /* MLO_BCMC */

#if defined(CMWIFI) && defined(BCM_DHD_RUNNER)

/* CM dqnet and wl integ defines */
#define DQNET_PRIORITY(skb)                   (skb->priority & 0x7)
#define DQNET_GET_FLOWRING(skb)               (skb->priority)
#define DQNET_SET_FLOWRING(skb, prio, flowid) (skb->priority = prio << 16 | flowid)
#define DQNET_INVALID_FLOWRING(skb)           (skb->priority = DHD_OF_BADPARAM)

void
dhd_cm_dor_init(dhd_pub_t *dhdp)
{
	int i, j;
	dhd_cm_ctx_t *cm_ctx = MALLOC(dhdp->osh, sizeof(dhd_cm_ctx_t));
	ASSERT(cm_ctx != NULL);

	if (cm_ctx == NULL) {
		DHD_ERROR(("%s: wl%d cm_ctx MALLOC error\n", __FUNCTION__, dhdp->unit));
		return;
	}

	/* initial CM DoR stuffs */
	memset(cm_ctx, 0, sizeof(dhd_cm_ctx_t));

	spin_lock_init(&cm_ctx->lock);

	cm_ctx->pub = dhdp;

	cm_ctx->cm_dor_state = 1;
	cm_ctx->cm_dor_ver = 1;

	/* init DHD Offload cached queue per BSS */
	for (i = 0; i < DHD_MAX_IFS; i++) {
		skb_queue_head_init(&cm_ctx->dor_txq[i]);
	}

#if defined(BCM_DHD_TX_ON_RUNNER) && defined(DQNET_DOR_API_V2)
		/* DQNET v2 DoR WMF APIs, 0 if not defined */
	cm_ctx->cm_dor_ver = 2;
#endif /* BCM_DHD_TX_ON_RUNNER && DQNET_DOR_API_V2 */

	cm_ctx->cm_cbs = MALLOC(dhdp->osh, sizeof(struct dhd_erouter_cb) * DHD_MAX_IFS);
	ASSERT(cm_ctx->cm_cbs != NULL);

	if (cm_ctx->cm_cbs == NULL) {
		MFREE(dhdp->osh, cm_ctx, sizeof(dhd_cm_ctx_t));
		DHD_ERROR(("%s: wl%d cm_cbs MALLOC error\n", __FUNCTION__, dhdp->unit));
		return;
	}

	memset(cm_ctx->cm_cbs, 0, sizeof(struct dhd_erouter_cb) * DHD_MAX_IFS);

	/* set bcmc_flowid to invalid, 0 is a valid id */
	for (i = 0; i < DHD_MAX_IFS; i++) {
		for (j = 0; j < NUMPRIO; j++) {
			cm_ctx->bcmc_flowid[i][j] = FLOWID_INVALID;
		}
	}

	DHD_CM_SET_CTX(dhdp, cm_ctx);
}

static void
dhd_cm_dor_txq_reset(dhd_pub_t *dhdp, int ifidx)
{
	dhd_cm_ctx_t *cm_ctx = DHD_CM_CTX(dhdp);
	struct sk_buff *skb;

	ASSERT(ifidx < DHD_MAX_IFS);

	/* free up skb */
	while ((skb = skb_dequeue(&cm_ctx->dor_txq[ifidx])) != NULL) {
		PKTFREE(dhdp->osh, skb, TRUE);
	}

	cm_ctx->cm_dor_state = 0;
	cm_ctx->pkt_cnt = 0;

}

void
dhd_cm_dor_deinit(dhd_pub_t *dhdp)
{
	dhd_cm_ctx_t *cm_ctx = DHD_CM_CTX(dhdp);
	unsigned long flags;
	int i;

	/* free up cm_dor_wmf_txq */
	if (cm_ctx != NULL) {

		DHD_CM_CTX_LOCK(cm_ctx, flags);

		if (cm_ctx->cm_cbs != NULL) {
			MFREE(dhdp->osh, cm_ctx->cm_cbs,
				sizeof(struct dhd_erouter_cb) * DHD_MAX_IFS);
		}

		for (i = 0; i < DHD_MAX_IFS; i++) {
			dhd_cm_dor_txq_reset(dhdp, i);
		}

		DHD_CM_CTX_UNLOCK(cm_ctx, flags);

		MFREE(dhdp->osh, cm_ctx, sizeof(dhd_cm_ctx_t));
		DHD_CM_SET_CTX(dhdp, NULL);
	}
}

#define DHD_OF_BADPARAM (-1)

/* Map a packet buffer into a flow ring id
 * TBD: replace dhd_get_flowid with dhd_flowid_update
 */
int
dhd_offload_map_flowring(void *ctx, u8 *buf, int buf_len, unsigned char priority,
	int if_idx, int *radio, int *flowring)
{
	int ret = BCME_OK;
	dhd_cm_ctx_t *cm_ctx = (dhd_cm_ctx_t *) ctx;
	dhd_pub_t *dhdp = (dhd_pub_t *) cm_ctx->pub;
	struct ether_header *eh;
	uint8 prio = priority;
	uint16 flowid = FLOWID_INVALID;
	struct sk_buff skb;
#ifdef DQNET_DOR_TX_FLUSH
#ifdef MLO_BCMC
	uint16 flowid_override;
#endif /* MLO_BCMC */
	struct sk_buff *skb_in = (struct sk_buff *) buf;
#ifdef DHD_USE_IF_STA_LIST_LOCK
	dhd_sta_t *sta;
#endif /* DHD_USE_IF_STA_LIST_LOCK */

	ASSERT(skb_in != NULL);
	buf = (u8 *) PKTDATA(dhdp->osh, skb_in);
#endif /* DQNET_DOR_TX_FLUSH */

	ASSERT(if_idx < DHD_MAX_IFS);

	/* initialize default return values */
	*radio    = DHD_OF_BADPARAM;
	*flowring = DHD_OF_BADPARAM;

	eh = (struct ether_header *) buf;

	DHD_INFO(("Mapping flow: len=%d radio=%d prio=%d if=%d src=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x"
		" dst=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x\n",
		buf_len, dhdp->unit, prio, if_idx,
		eh->ether_shost[0], eh->ether_shost[1], eh->ether_shost[2],
		eh->ether_shost[3], eh->ether_shost[4], eh->ether_shost[5],
		eh->ether_dhost[0], eh->ether_dhost[1], eh->ether_dhost[2],
		eh->ether_dhost[3], eh->ether_dhost[4], eh->ether_dhost[5]));

	if (!dhdp->flowid_allocator) {
		DHD_ERROR(("%s: Flow ring not intited yet\n", __FUNCTION__));
		return BCME_ERROR;
	}

	skb.data = buf;
	skb.len = buf_len;	/* without this pktgetdscp always returns FALSE */

#if defined(QOS_MAP_SET) && defined(BCM_ROUTER)
	/* CM SDK SET_WLAN_PRIORITY_OVRD(1) for SCS and MSCS traffic
	 * SCS > MSCS > QosMap
	 * if SCS and MSCS didn't update the priority then only QosMap is allowed
	 * skb_in.prio came as 0 for MAP traffic. If this could change for MAP traffic
	 * in the future, then we need to hard-code it zero before dhd_tx_pktprio
	 */
#if IS_ENABLED(CONFIG_NF_MSCS) && defined(BCM_QOSMGMT_R2)
	skb.priority = skb_in->priority;
	SET_WLAN_PRIORITY_OVRD(&skb, GET_WLAN_PRIORITY_OVRD(skb_in));
#else
	skb.priority = 0;	 /* must be 0 so pktprio_updated does not skip dhd_tx_pktprio */
#endif /* IS_ENABLED(CONFIG_NF_MSCS) && defined(BCM_QOSMGMT_R2) */
	dhd_tx_pktprio(dhdp, if_idx, &skb);
#else
	skb.priority = prio;
#ifndef PKTPRIO_OVERRIDE
	if (PKTPRIO(&skb) == 0)
#endif
		pktsetprio(&skb, FALSE);
#endif /* defined(QOS_MAP_SET) && defined(BCM_ROUTER) */

	prio = PKTPRIO(&skb);
#if IS_ENABLED(CONFIG_NF_MSCS) && defined(BCM_QOSMGMT_R2)
	DHD_INFO(("%s: final prio=%u skb.priority=%u mark_prio_ovrd=%u\n", __FUNCTION__,
		prio, skb.priority, GET_WLAN_PRIORITY_OVRD(&skb)));
#else
	DHD_INFO(("%s: final prio=%u skb.priority=%u\n", __FUNCTION__,
		prio, skb.priority));
#endif /* IS_ENABLED(CONFIG_NF_MSCS) && defined(BCM_QOSMGMT_R2) */
	prio = dhdp->flow_prio_map[prio];
	if (ETHER_ISMULTI(eh->ether_dhost)) {
		flowid = cm_ctx->bcmc_flowid[if_idx][prio];
	}
#ifdef DHD_USE_IF_STA_LIST_LOCK
	if (flowid == FLOWID_INVALID) {
		sta = dhd_find_sta(dhdp, if_idx, eh->ether_dhost);
		if (sta)
			flowid = sta->flowid[prio];
	}
#endif /* DHD_USE_IF_STA_LIST_LOCK */
	if (flowid == FLOWID_INVALID) {
		DHD_LOCK(dhdp);
		ret = dhd_get_flowid(dhdp, if_idx, prio, eh->ether_shost, eh->ether_dhost, &flowid);
		DHD_UNLOCK(dhdp);

		if (ETHER_ISMULTI(eh->ether_dhost)) {
			/* cache bcmc flow id */
			cm_ctx->bcmc_flowid[if_idx][prio] = flowid;
		}
	}

	if (flowid == FLOWID_INVALID) {
		return BCME_ERROR;
	}

	/* upper 16 bits 3'b priority + flowid for cm runner DoR handling */
	*radio = dhdp->unit;
	*flowring = (int)((prio << 16) | flowid);
#ifdef DQNET_DOR_TX_FLUSH
	/* MLO BCMC seqno, and 1'b bcmc_flag markings for gfap fw */
	/* upper 16 bits have 12'b override + 1'b bcmc_flag + 3'b priority */
	if (ETHER_ISMULTI(eh)) {
		*flowring |= (int) (1 << 19);
#ifdef MLO_BCMC
		if (dhd_is_mlo_ap(dhdp) && DHD_PKT_GET_MLO_BCMC(skb_in)) {
			flowid_override = DHD_MLO_BCMC_PKTTAG_SEQ(skb_in);
			if (MLO_BCMC_SEQNO_ISVALID(flowid_override)) {
				*flowring |= (int) (flowid_override << 20);
			}
		}
#endif /* MLO_BCMC */
	}
#endif /* DQNET_DOR_TX_FLUSH */

	DHD_INFO(("Flow mapped: radio=%d, flowring=%08x flowid=%d prio=%d ret=%d\n",
		*radio, (unsigned int)*flowring, flowid, prio, ret));

	return (ret);
}

/** Is packet transmission allowed to a STA? */
void *
dhd_find_intrabss_sta(void *ctx, int ifidx, void *ea)
{
	dhd_cm_ctx_t *cm_ctx = (dhd_cm_ctx_t *) ctx;
	dhd_pub_t *dhdp = cm_ctx->pub;
	dhd_sta_t *sta;

	ASSERT(ea != NULL);

	/*  Not allowed when AP isolation is on or intf role is not AP */
	if (DHD_IFP_AP_ISOLATE(dhdp, ifidx) || !DHD_IF_ROLE_AP(dhdp, ifidx)) {
		return NULL;
	}

	/* Always allowed for multicast and broadcast  */
	if (ETHER_ISMULTI(ea))
		return ea;
#if !defined(DHD_USE_IF_STA_LIST_LOCK)
	/* add locking as function is a callback from dqnet stack */
	DHD_LOCK(dhdp);
#endif /* !DHD_USE_IF_STA_LIST_LOCK */
	/* For unicast, only allowed when STA has been learned */
	sta = dhd_find_sta(dhdp, ifidx, ea);
#if !defined(DHD_USE_IF_STA_LIST_LOCK)
	DHD_UNLOCK(dhdp);
#endif /* !DHD_USE_IF_STA_LIST_LOCK */

	return (void *)sta;
}

static void
dhd_cm_dor_flush_txq(void *ctx, int ifidx, struct sk_buff_head *txq)
{
	dhd_cm_ctx_t *cm = (dhd_cm_ctx_t *) ctx;
	dhd_pub_t *dhdp = (dhd_pub_t *) cm->pub;
	struct sk_buff_head *dor_txq;
	int dor_txq_len;
	unsigned long flags;

	DHD_CM_CTX_LOCK(cm, flags);
	dor_txq = &cm->dor_txq[ifidx];

	dor_txq_len = skb_queue_len(dor_txq);
	DHD_INFO(("%s,%d: wl%d.%d dor_txq length=%d pkt_cnt=%ld\n",
		__FUNCTION__, __LINE__,
		dhdp->unit, ifidx, dor_txq_len, cm->pkt_cnt));

	if (dor_txq_len) {
		struct sk_buff *skb_tmp;

		/* skbs are in dor_txq. Move them into txq for transmission */
		while ((skb_tmp = skb_dequeue(dor_txq)) != NULL) {
			/* update DoR tx queue */
			skb_queue_tail(txq, skb_tmp);
		}

	}
	DHD_CM_CTX_UNLOCK(cm, flags);
}

/* Return the following to dqnet:
 *    BCM_NETHOOK_DROP: dqnet will access p to do statistic counting then free it.
 *    BCM_NETHOOK_PASS: queue p in txq, dqnet will transmit all skbs in txq.
 */
int
dhd_tx_skb_nethook(void *ctx, int ifidx, void *p, struct sk_buff_head *txq)
{
	dhd_cm_ctx_t *cm = (dhd_cm_ctx_t *) ctx;
	dhd_pub_t *dhdp = (dhd_pub_t *) cm->pub;
	int wmf_ret = WMF_NOP, ret = BCM_NETHOOK_PASS;
	struct sk_buff *skb = (struct sk_buff *)p;
	struct ether_header *eh;

	ASSERT(dhdp != NULL);
	ASSERT(txq != NULL);
	ASSERT(ifidx < DHD_MAX_IFS);

	if (!dhdp->flowid_allocator ||
		(DHD_IF_ROLE_AP(dhdp, ifidx) && !DHD_IF_BSS_UP(dhdp, ifidx))) {
		DHD_INFO(("%s: Flow ring 0x%p not initiated, or bss ifidx %d not up yet\n",
			__FUNCTION__, dhdp->flowid_allocator, ifidx));
		return BCM_NETHOOK_DROP;
	}

#ifdef MLO_BCMC
	if (skb == NULL) {
		/* DoR BCMC Tx queue flush request */
		dhd_cm_dor_flush_txq(ctx, ifidx, txq);
		return ret;
	}
#else
	ASSERT(skb != NULL);
#endif /* MLO_BCMC */

#ifdef DHD_L2_FILTER
	if (dhd_l2filter_check(dhdp, ifidx, p, TRUE) == BCME_OK) {
		return BCM_NETHOOK_DROP;
	}
#endif /* DHD_L2_FILTER */

	eh = (struct ether_header *) PKTDATA(dhdp->osh, skb);

	DHD_INFO(("%s,%d dhdp->unit=%d ifidx=%d src=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x"
		" dst=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x ether_type=0x%x\n",
		__FUNCTION__, __LINE__,
		dhdp->unit, ifidx,
		eh->ether_shost[0], eh->ether_shost[1], eh->ether_shost[2],
		eh->ether_shost[3], eh->ether_shost[4], eh->ether_shost[5],
		eh->ether_dhost[0], eh->ether_dhost[1], eh->ether_dhost[2],
		eh->ether_dhost[3], eh->ether_dhost[4], eh->ether_dhost[5],
		ntoh16(eh->ether_type)));

	if (DHD_IF_WMF_ENABLE(dhdp, ifidx) && ETHER_ISMULTI(eh)) {
		/* WMF converted unicast frames handling */
		wmf_ret = dhd_wmf_packets_handle(dhdp, skb, DHD_IFP(dhdp, ifidx), ifidx, 0);

		/* wmf_ret is either WMF_DROP, WMF_NOP or WMF_TAKEN:
		 *    WMF_DROP: inform caller to drop the skb.
		 *    WMF_NOP: skb is not processed by WMF.
		 *    WMF_TAKEN: owned by lower layer, do not free/queue skb.
		 */
		if (wmf_ret == WMF_DROP) {
			/* Packet DROP decision by WMF. */
			DHD_INFO(("%s: WMF decides to drop packet 0\n", __FUNCTION__));
			/* dqnet will print and free this skb. */
			ret = BCM_NETHOOK_DROP;
			return ret;
		}
	}

#ifdef MLO_BCMC
	if (wmf_ret == WMF_NOP && DHD_IF_ROLE_AP(dhdp, ifidx) &&
		ETHER_ISMULTI(eh->ether_dhost) &&
		(dhd_get_mld_unit(dhdp, ifidx) != DHD_MLO_MLD_UNIT_INVALID) &&
		(ntoh16(eh->ether_type) != ETHER_TYPE_IAPP_L2_UPDATE)) {
		DHD_INFO(("%s,%d: wl%d ifidx %d DoR BCMC handling, 0x%x, seqno:0x%x send\n",
				__FUNCTION__, __LINE__, dhdp->unit, ifidx,
				ntoh16(eh->ether_type), DHD_MLO_BCMC_PKTTAG_SEQ(p)));
		if (dhd_is_mlo_map(dhdp)) {
			PKTCLRCHAINED(dhdp->osh, skb);
			/* notify configured MLO AAPs */
			if (dhd_mlo_ipc_is_active(dhdp)) {
				dhd_mlo_map_handle_bcmc(dhdp, ifidx, skb);
			}
			/* and fall through to DoR queueing the skb */
		} else { /* AAPs, BCMC tagged pkt, send; others, drop */
			if (MLO_BCMC_SEQNO_ISVALID(DHD_MLO_BCMC_PKTTAG_SEQ(skb)) &&
				DHD_PKT_GET_MLO_BCMC(skb)) {
				/* DoR BCMC send this pkt */
				DHD_INFO(("%s,%d: wl%d ifidx %d BCMC pkt 0x%x, seq:0x%x send\n",
					__FUNCTION__, __LINE__, dhdp->unit, ifidx,
					ntoh16(eh->ether_type), DHD_MLO_BCMC_PKTTAG_SEQ(p)));
			} else {
				/* DoR BCMC drop this pkt */
				DHD_INFO(("%s,%d: wl%d ifidx %d BCMC non-tag pkt seq:0x%x drop\n",
					__FUNCTION__, __LINE__, dhdp->unit, ifidx,
					DHD_MLO_BCMC_PKTTAG_SEQ(p)));
				return BCM_NETHOOK_DROP;
			}
		}
		/*  Queue this skb at the end of txq after dhd_cm_dor_flush_txq()
		 *  to avoid out of order issue.
		 */
	}
#endif /* MLO_BCMC */
	dhd_cm_dor_flush_txq(ctx, ifidx, txq);

	if (wmf_ret == WMF_NOP) {
		/* Append this skb to the end of txq */
		skb_queue_tail(txq, skb);
	}
	DHD_INFO(("%s,%d: pkt_cnt:%ld ret=%d\n",
		__FUNCTION__, __LINE__, cm->pkt_cnt, ret));

	return (ret);
}

int
dhd_rx_skb_nethook(void *ctx, int ifidx, void *p)
{
	dhd_cm_ctx_t *cm = (dhd_cm_ctx_t *) ctx;
	dhd_pub_t *dhdp = (dhd_pub_t *) cm->pub;
	dhd_sta_t *sta = NULL;
	dhd_sta_t *dst_sta;
	int ret = BCME_OK;
	struct sk_buff *skb = NULL;
	/*	struct ether_header *eh = (struct ether_header *)PKTDATA(dhdp->osh, p); */
	struct ether_header *eh;
	int result = BCM_NETHOOK_PASS;
	uint8 *iph;
#ifdef CMWIFI_WMF_IPV6
	bool is_igmp_mld = 0;
#endif /* CMWIFI_WMF_IPV6 */

	ASSERT(dhdp != NULL);
	ASSERT(p != NULL);

	skb = PKTTONATIVE(dhdp->osh, p);
	eh = (struct ether_header *) skb_mac_header(skb);

	DHD_INFO(("%s,%d dhdp->unit=%d ifidx=%d src=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x"
		" dst=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x ether_type=0x%x\n",
		__FUNCTION__, __LINE__,
		dhdp->unit, ifidx,
		eh->ether_shost[0], eh->ether_shost[1], eh->ether_shost[2],
		eh->ether_shost[3], eh->ether_shost[4], eh->ether_shost[5],
		eh->ether_dhost[0], eh->ether_dhost[1], eh->ether_dhost[2],
		eh->ether_dhost[3], eh->ether_dhost[4], eh->ether_dhost[5],
		ntoh16(eh->ether_type)));

	if (DHD_IF_ROLE_AP(dhdp, ifidx) && !DHD_IF_BSS_UP(dhdp, ifidx)) {
		DHD_INFO(("%s: bss ifidx %d not up yet\n", __FUNCTION__, ifidx));
		return BCM_NETHOOK_DROP;
	}

	/*  Not allowed when intf role is not AP */
	if (!DHD_IF_ROLE_AP(dhdp, ifidx)) {
		return BCM_NETHOOK_DROP;
	}

#ifdef DHD_L2_FILTER
	if (dhd_l2filter_check(dhdp, ifidx, p, FALSE) == BCME_OK) {
		return BCM_NETHOOK_DROP;
	}
#endif /* DHD_L2_FILTER */

	result = DHD_IFP_AP_ISOLATE(dhdp, ifidx) ? BCM_NETHOOK_DROP : BCM_NETHOOK_PASS;

	/* multicast and broadcast IGMP snooping handling DoR in RX direction */
	if (ETHER_ISMULTI(eh->ether_dhost)) {
		if (!DHD_IF_WMF_ENABLE(dhdp, ifidx)) {
			/* Always allowed for multicast and broadcast */
			return result;
		}

#if !defined(DHD_USE_IF_STA_LIST_LOCK)
		/* add locking as function is a callback from dqnet stack */
		DHD_LOCK(dhdp);
#endif /* !DHD_USE_IF_STA_LIST_LOCK */
		sta = dhd_find_sta(dhdp, ifidx, (void *)eh->ether_shost);
#if !defined(DHD_USE_IF_STA_LIST_LOCK)
		DHD_UNLOCK(dhdp);
#endif /* !DHD_USE_IF_STA_LIST_LOCK */
		if (sta == NULL) {
			return result;
		}

		iph = (uint8 *)eh + ETHER_HDR_LEN;

#ifdef CMWIFI_WMF_IPV6
		if ((IP_VER(iph)) == IP_VER_6) {
			struct ipv6_hdr *hdr = (struct ipv6_hdr *)iph;
			u8 *nextHdr = (u8 *)((u8*)hdr + sizeof(struct ipv6_hdr));
			if ((hdr->nexthdr == 0) && (*nextHdr) == IPPROTO_ICMPV6)
				is_igmp_mld = 1;
		}

		if ((IP_VER(iph) == IP_VER_4) && (IPV4_PROT(iph) == IP_PROT_IGMP))
			is_igmp_mld = 1;

		if (!is_igmp_mld)
			return result;
#else
		if ((IP_VER(iph) != IP_VER_4) || (IPV4_PROT(iph) != IP_PROT_IGMP))
			return result;
#endif /* CMWIFI_WMF_IPV6 */

		/* IGMP snooping, need to adjust skb offset */
		skb_push(skb, ETH_HLEN);

		ret = dhd_wmf_packets_handle(dhdp, p, sta, ifidx, 1);
		switch (ret) {
			case WMF_TAKEN:
				/* WMF can't take packets here as rxhook function can't handle it */
				DHD_INFO(("%s: WMF should never take packets\n", __FUNCTION__));
				return BCM_NETHOOK_CONSUMED;
			case WMF_DROP:
				/* Packet DROP decision by WMF. Toss it */
				DHD_INFO(("%s: WMF decides to drop packet\n", __FUNCTION__));
				break;
			default:
				break;
		}
		/* old logic to for DoR multicast and broadcast, casting */
		skb_pull(skb, ETH_HLEN);	/* DoR readjust skb offset */

		/* Always allowed for multicast and broadcast */
		return result;
	} else if (DHD_IFP_AP_ISOLATE(dhdp, ifidx)) {
		/* Not allowed when AP isolation is on */
		return BCM_NETHOOK_DROP;
	}

	/* add locking as function is a callback from dqnet stack */
#if !defined(DHD_USE_IF_STA_LIST_LOCK)
	/* add locking as function is a callback from dqnet stack */
	DHD_LOCK(dhdp);
#endif /* !DHD_USE_IF_STA_LIST_LOCK */
	dst_sta = dhd_find_sta(dhdp, ifidx, (void *)eh->ether_dhost);
#if !defined(DHD_USE_IF_STA_LIST_LOCK)
	DHD_UNLOCK(dhdp);
#endif /* !DHD_USE_IF_STA_LIST_LOCK */
	DHD_INFO(("%s,%d DoR Rx sta=0x%p dst_sta=0x%p\n",
		__FUNCTION__, __LINE__, sta, dst_sta));

	return (dst_sta != NULL ? BCM_NETHOOK_PASS : BCM_NETHOOK_DROP);
}

int BCMFASTPATH
dhd_offload_sendpkt(dhd_pub_t *dhdp, int ifidx, void *pktbuf)
{
	int ret = BCME_OK;
	dhd_cm_ctx_t *cm_ctx = DHD_CM_CTX(dhdp);
	struct ether_header *eh = NULL;
	uint8 *pktdata = (uint8 *)PKTDATA(dhdp->osh, pktbuf);
	struct sk_buff *skb = (struct sk_buff *)pktbuf;
	unsigned long flags;

	ASSERT(ifidx < DHD_MAX_IFS);

	eh = (struct ether_header *)pktdata;

	DHD_INFO(("wl%d ifidx %d offload forwarding"
		" src=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x dst=%.2x:%.2x:%.2x:%.2x:%.2x:%.2x\n",
		dhdp->unit, ifidx,
		eh->ether_shost[0], eh->ether_shost[1], eh->ether_shost[2],
		eh->ether_shost[3], eh->ether_shost[4], eh->ether_shost[5],
		eh->ether_dhost[0], eh->ether_dhost[1], eh->ether_dhost[2],
		eh->ether_dhost[3], eh->ether_dhost[4], eh->ether_dhost[5]));

	/* DHD DoR enable, just return a list to converted WMF skb list to caller */
	DHD_CM_CTX_LOCK(cm_ctx, flags);
	skb_queue_tail(&cm_ctx->dor_txq[ifidx], skb);
	cm_ctx->pkt_cnt++;
	DHD_CM_CTX_UNLOCK(cm_ctx, flags);

	return ret;
}

int
dhd_send_iff_event(dhd_pub_t *dhdp, int ifidx, char *addr,
	uint8 *cmd, uint32 cmdlen)
{
	wl_event_msg_t event;

	/* Add wl_event_msg */
	bzero(&event, sizeof(event));
	event.version = ntoh16(BCM_EVENT_MSG_VERSION);
	event.event_type = ntoh32(WLC_E_DHD_IFF);
	event.datalen = ntoh32(cmdlen);
	memcpy(event.ifname, dhd_ifname(dhdp, ifidx), IFNAMSIZ);
	event.ifidx = ifidx;
	eacopy(addr, &event.addr);

	dhd_sendup_event(dhdp, &event, cmd);

	return BCME_OK;
}

int
dhd_flowmgr_flushwifi(dhd_pub_t *dhdp,  flow_ring_node_t *flow_ring_node)
{
	char cmd[128];

	sprintf(cmd, "flow_flushwifi %.2x:%.2x:%.2x:%.2x:%.2x:%.2x %d 2",
		flow_ring_node->flow_info.da[0], flow_ring_node->flow_info.da[1],
		flow_ring_node->flow_info.da[2], flow_ring_node->flow_info.da[3],
		flow_ring_node->flow_info.da[4], flow_ring_node->flow_info.da[5],
		flow_ring_node->flowid);

	return dhd_send_iff_event(dhdp, flow_ring_node->flow_info.ifindex,
			flow_ring_node->flow_info.da, cmd, strlen(cmd) + 1);
}

int dhd_cm_flow_rings_delete(dhd_pub_t *dhdp, int ifidx)
{
	dhd_cm_ctx_t *cm_ctx = DHD_CM_CTX(dhdp);
	int i;

	for (i = 0; i < NUMPRIO; i++) {
		cm_ctx->bcmc_flowid[ifidx][i] = FLOWID_INVALID;
	}

	return BCME_OK;
}

#if defined(BCM_DHD_TX_ON_RUNNER)
/* callout to notify dqnet flush the queue */
int dhd_cm_dor_tx_flush(dhd_pub_t *dhdp, struct net_device *ndev, int ifidx)
{
	int ret = BCME_ERROR;
#ifdef DQNET_DOR_TX_FLUSH
	dqnet_dhdol_tx_flush_t dhdol_tx_flush;
	struct dhd_erouter_cb *pcb;

	ASSERT(ifidx < DHD_MAX_IFS);

	pcb = dhd_cm_dor_get_cb(dhdp, ifidx);
	ASSERT(pcb != NULL);

	dhdol_tx_flush = pcb->dhdol_tx_flush;
	if (dhdol_tx_flush == NULL) {
		DHD_ERROR(("%s,%d: wl%d ifidx:%d dhdol_tx_flush NULL\n",
			__FUNCTION__, __LINE__, dhdp->unit, ifidx));
		return ret;
	}

	/* ndev is DoR registered net_device to wlerouter */
	ret = dhdol_tx_flush(ndev, ifidx);

	DHD_INFO(("%s,%d: wl%d ifidx:%d dhdol_tx_flush ret=%d\n",
		__FUNCTION__, __LINE__, dhdp->unit, ifidx, ret));
#endif /* DQNET_DOR_TX_FLUSH */

	return ret;
}

struct dhd_erouter_cb *
dhd_cm_dor_register_cb(dhd_pub_t *dhdp, int ifidx)
{
	struct dhd_erouter_cb *pcb = NULL;
	dhd_cm_ctx_t *cm_ctx = DHD_CM_CTX(dhdp);
	struct dhd_erouter_cb *cbs;

	ASSERT(cm_ctx != NULL);
	ASSERT(ifidx < DHD_MAX_IFS);
	ASSERT(cm_ctx->cm_cbs);

	cbs = (struct dhd_erouter_cb *) cm_ctx->cm_cbs;
	pcb = &cbs[ifidx];

	memset(pcb, 0, sizeof(*pcb));
	pcb->dhd_ctx = cm_ctx;	/* DHD CM context */

	pcb->ver = cm_ctx->cm_dor_ver;

	pcb->pfn_get_flow = dhd_offload_map_flowring;
	pcb->pfn_find_sta = dhd_find_intrabss_sta;
	pcb->dhd_tx_skb_nethook = dhd_tx_skb_nethook;
	pcb->dhd_rx_skb_nethook = dhd_rx_skb_nethook;

	/* WiFi Radio interface Id supporting multi-Function PCIE.
	 * Older SDK usage of pci_domain_nr which is for single Function API
	 * is no more supported.
	 */
	pcb->wl_id = r2g_radio_index(osl_pci_device(dhdp->osh));
#if defined(CMWIFI_33940)
        /* WiFi Radio interface Id from PCIE is being assigned */
        pcb->wl_id = r2g_radio_index(osl_pci_device(dhdp->osh));
#else
        pcb->wl_id = pci_domain_nr(osl_pci_device(dhdp->osh)->bus);
#endif /* CMWIFI_33940 */

#if defined(CMWIFI_PREPENDED_BD_SUPPORT)
	pcb->fpm_dma_addr_hi = (u32)(r2g_fpm_dma_addr(&osl_pci_device(dhdp->osh)->dev) >> 32);
#endif /* CMWIFI_PREPENDED_BD_SUPPORT */

	DHD_ERROR(("%s,%d: wl%d ifidx %d domain_nr %d\n", __FUNCTION__, __LINE__,
		dhdp->unit, ifidx, pcb->wl_id));

	return pcb;
}

struct dhd_erouter_cb *
dhd_cm_dor_get_cb(dhd_pub_t *dhdp, int ifidx)
{
	dhd_cm_ctx_t *cm_ctx = DHD_CM_CTX(dhdp);
	struct dhd_erouter_cb *cbs;

	ASSERT(cm_ctx != NULL);
	ASSERT(ifidx < DHD_MAX_IFS);

	cbs = (struct dhd_erouter_cb *)cm_ctx->cm_cbs;
	ASSERT(cbs);

	return &cbs[ifidx];
}
#endif /* BCM_DHD_TX_ON_RUNNER */
#endif /* CMWIFI && BCM_DHD_RUNNER */
