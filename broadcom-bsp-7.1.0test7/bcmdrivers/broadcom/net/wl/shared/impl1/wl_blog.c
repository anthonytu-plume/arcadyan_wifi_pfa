/*
    Copyright (c) 2017 Broadcom
    All Rights Reserved

    <:label-BRCM:2017:DUAL/GPL:standard

    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:

       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.

    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.

    :>
*/

#if defined(BCM_BLOG)

#include <linux/version.h>
#include <linux/bcm_skb_defines.h>
#include <linux/kthread.h>
#include <linux/wait.h>
#include <linux/list.h>
#include <linux/spinlock.h>

#include <wlan_shared_defs.h>
#include <wlc_cfg.h>
#include <wlc_channel.h>

#include <wlioctl.h>
#include <wl_dbg.h>

#include <wlc_pub.h>
#include <wl_linux.h>
#if defined(BCM_PKTFWD)
#include <wl_pktfwd.h>
#endif /* BCM_PKTFWD */

#include <wl_blog.h>
#include "wl_br_d3lut.h"

#if defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING) || defined(BCM_PKTFWD)
#include <wlc.h>
#include <wlc_ap.h>
#include <wlc_scb.h>
#include <wlc_wmf.h>
#endif

#if defined(BCM_WL_NPO)
#include <wl_msgbuf.h>
#include <wl_flowring.h>
#endif /* BCM_WL_NPO */

extern void bcm_dev_put(void *dev);

/* Translate a pNBuff (FKB|WKB) to SKB */
struct sk_buff *
wl_xlate_to_skb(struct wl_info *wl, void *pkt)
{
	struct sk_buff *skb;

	if (IS_SKBUFF_PTR(pkt)) {
		skb = PNBUFF_2_SKBUFF(pkt);
		/* reset skb->cb field as initializing WLPKTTAG for all incoming skbs */
		memset(&skb->cb[0], 0, sizeof(skb->cb));
#ifdef DSLCPE_CACHE_SMARTFLUSH
		PKTSETDIRTYP(wl->osh, pkt, NULL);
#endif
#if defined(BCM_PKTFWD)
		wl_pktfwd_stats_gp->txf_fkb_pkts++;
#endif
		return skb;
	}

#if defined(BCM_WKB)
	if (IS_WKBUFF_PTR(pkt)) {
		return nbuff_xlate_to_skb(pkt);
	}
#endif

#if defined(BCM_PKTFWD)
	wl_pktfwd_stats_gp->txf_fkb_pkts++;
#endif

	skb = nbuff_xlate(pkt);
	if (skb == NULL) {
		nbuff_free(pkt);
		return NULL;
	}

	return skb;
}

#if defined(BCM_WKB)
/* Translate a pNBuff (FKB|SKB) to WKB */
void *
wl_xlate_to_wkb(wl_info_t *wl, void *pkt)
{
	return nbuff_xlate_to_wkb(pkt);
}
#endif /* BCM_WKB */

#if defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING) && defined(WMF)
/* Sets blog_p->wlsta_id and is_wmf_enabled to enable HW acceleration for
 * a WMF-handled mcast client.
 */
static void wl_blog_set_wmf_client_info(struct wl_info *wl, struct wl_if *wlif,
	struct ether_header *eh, bool iswmf_handled, struct sk_buff *skb)
{
	if (wlif->wlcif->type != WLC_IFTYPE_WDS && iswmf_handled) {
		struct scb *scb = wlc_scbfind_from_wlcif(wl->wlc, wlif->wlcif, eh->ether_dhost);
		wlc_bsscfg_t *bsscfg = wl_bsscfg_find(wlif);
		skb->blog_p->wfd.mcast.is_wmf_enabled = WMF_ENAB(bsscfg);

		if (scb) {
			struct scb *psta_prim = NULL;
			if (!wl_wmf_psta_disable(bsscfg) &&
					(psta_prim = wlc_ap_get_psta_prim(wl->wlc->ap, scb))) {
				scb = psta_prim;
			}
			skb->blog_p->wlsta_id = (scb) ? SCB_AID(scb) : 0;
		}
	} else {
		skb->blog_p->wfd.mcast.is_wmf_enabled = FALSE;
	}
}
#endif /* BCM_WLAN_PER_CLIENT_FLOW_LEARNING && WMF */

/* Handle blog emit for a pNBuff (FKB|WKB) */
int wl_handle_blog_emit(struct wl_info *wl, struct wl_if *wlif, void *pkt,
	struct net_device *dev)
{

	struct sk_buff *skb;
	int	prio = 0;
	int	ret = BCME_OK;
#if defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING)
	bool	iswmf_handled = FALSE;
#endif /* BCM_WLAN_PER_CLIENT_FLOW_LEARNING */

#if defined(BCM_WKB)
	ASSERT(IS_WKBUFF_PTR(pkt));
	prio = PKTPRIO(pkt);

	skb = nbuff_wkb_get_lnx_db(wl->osh, pkt);
	if (skb == NULL) {
		return BCME_OK;
	}

	/* Packet should not be fragmented before blog_emit */
	ASSERT(!skb->blog_p || (PKTFRAGDATA(wl->osh, pkt, WL_WKB_LNX_FRAG_IDX) == NULL));

#else /* ! BCM_WKB */
	ASSERT(IS_SKBUFF_PTR(pkt));
	skb = PNBUFF_2_SKBUFF(pkt);
	prio = PKTPRIO(skb);
#endif /* ! BCM_WKB */

#if defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING)
	if (!PKTISBLOG_TOHANDLE(skb)) {
		ret = BCME_OK;
		goto skip_blog_update;
	}

	iswmf_handled = PKTISWMF_HANDLED(skb);
#endif /* BCM_WLAN_PER_CLIENT_FLOW_LEARNING */

	/* XXX: ================ WKB: Don't use PKTxxx MACROs beyond this point ================ */

	if (skb->dev == NULL)
		skb->dev = dev ? dev : wlif->dev;

#ifndef WL_QOSMGMT
	/* Fix the priority if WME is enabled */
	if (WME_ENAB(wl->pub) && (prio == 0)) {
		pktsetprio(skb, FALSE);
	}
#endif /* WL_QOSMGMT */

	if (wl->pub->fcache && (skb->blog_p != NULL)) {
		uint8_t prio4bit = 0;
		uint32_t hw_port;

#if defined(BCM_WFD) || (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
		struct ether_header *eh = (struct ether_header *)skb->data;
#endif

		prio4bit = skb_bcmmark_get_wlan_priority(skb);
		skb->blog_p->wfd.nic_ucast.priority = (prio4bit & 0x0f);

#if defined(BCM_WL_NPO)
		/* NPO Runner Direct Offload path - similar to DHD Runner Offload.
		 * When NPO is enabled, populate blog_p->rnr.* for Runner to write
		 * directly to NPO flow rings, completely bypassing CPU.
		 *
		 * By this point, PKTFLOWID(pkt) should already be set by
		 * wl_flowring_flowid_update() called earlier in the TX path.
		 * If flowid is not set, skip blog update entirely - no flow learning.
		 *
		 * Mcast handling follows DHD pattern:
		 * - With BCM_WLAN_PER_CLIENT_FLOW_LEARNING: both ucast and mcast offloaded
		 * - Without: only ucast offloaded (mcast excluded)
		 */
		if (WL_NPO_ENAB(wl)) {
			uint16 flowid = PKTFLOWID(pkt);
			/* prio4bit is the encoded NIC wl_prio: bit0 = iq_prio,
			 * bits[1:3] = packet priority. rnr.priority is a plain 3-bit
			 * field, so it must be decoded, not masked - masking leaves the
			 * priority shifted left by one (e.g. prio 3 -> 6).
			 */
			uint8 prio_3bit = GET_WLAN_PRIORITY(prio4bit);
#if !defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING)
			bool b_pkt_mc = ETHER_ISMULTI(eh->ether_dhost);
#endif

			/* If flowid not allocated yet, skip blog update entirely */
			if (flowid == 0 || flowid == WL_FLOWRING_FLOWID_INVALID) {
				goto skip_blog_update;
			}

#if !defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING)
			/* Without per-client flow learning, skip mcast - no Runner offload */
			if (b_pkt_mc) {
				goto skip_blog_update;
			}
#endif

			/* Populate blog_p->rnr.* for Runner Direct Offload */
			skb->blog_p->rnr.is_tx_hw_acc_en = 1;
			skb->blog_p->rnr.is_wfd = 0;  /* NOT using WFD - Runner ignores wfd.* */
			skb->blog_p->rnr.flowring_idx = flowid;
			skb->blog_p->rnr.ssid = wlif->subunit;
			skb->blog_p->rnr.priority = prio_3bit;
			skb->blog_p->rnr.radio_idx = wl->unit;

			/* High priority for VI/VO (prio 4-7) */
			if ((prio2ac[prio_3bit] == AC_VI) ||
			    (prio2ac[prio_3bit] == AC_VO))
				skb->blog_p->rnr.flow_prio = flow_prio_exclusive;
			else
				skb->blog_p->rnr.flow_prio = flow_prio_normal;

			/* Honor blog IQ priority if set */
			if ((skb->blog_p->iq_prio == BLOG_IQ_PRIO_HIGH) &&
			    (skb->blog_p->rnr.flow_prio < flow_prio_high)) {
				skb->blog_p->rnr.flow_prio = flow_prio_high;
			}
			if (skb->blog_p->rnr.flow_prio >= flow_prio_high) {
				skb->blog_p->iq_prio = BLOG_IQ_PRIO_HIGH;
			}
#if defined(BCM_WLHDR)
			skb->blog_p->rnr.llcsnap_flag = WLHDR_SUPPORT(wl) ? 1 : 0;
#endif

#if defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING) && defined(WMF)
			wl_blog_set_wmf_client_info(wl, wlif, eh, iswmf_handled, skb);
#endif /* BCM_WLAN_PER_CLIENT_FLOW_LEARNING && WMF */
		} else
#endif /* BCM_WL_NPO */
		{
			/* Legacy WFD/D3LUT path - used when NPO is not enabled */
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4, 19, 0))
			if (!ETHER_ISMULTI(eh->ether_dhost)) {
				/* Handle WAN as well as OVS case (including EAP case) */
				wl_update_d3lut_and_blog(skb->dev, skb, ETHHDR_DATA);
			}
#endif

#if defined(BCM_WFD)
			if (!WLAN_WFD_ENABLED(wl->wfd_idx)) {
				skb->blog_p->wfd.mcast.is_tx_hw_acc_en = 0;
				skb->blog_p->wfd.mcast.is_wfd = 0;
			} else if (ETHER_ISMULTI(eh->ether_dhost)) {
				skb->blog_p->wfd.mcast.is_tx_hw_acc_en = 1;
				skb->blog_p->wfd.mcast.is_wfd = 1;
				skb->blog_p->wfd.mcast.is_chain = 0;
				skb->blog_p->wfd.mcast.wfd_idx = wl->wfd_idx;
				skb->blog_p->wfd.mcast.wfd_prio = 0;  /* mcast high prio queue */
				skb->blog_p->wfd.mcast.ssid =
				    ((struct wl_if *)WL_DEV_IF(skb->dev))->subunit;
			} else {
				skb->blog_p->wfd.nic_ucast.is_wfd = 1;
#if defined(BCM_WLHDR) && defined(BCM_PKTFWD)
				skb->blog_p->wfd.nic_ucast.llcsnap_flag = WLHDR_SUPPORT(wl) ? 1 : 0;
#endif /* BCM_WLHDR && BCM_PKTFWD */
#if defined(BCM_WLAN_PER_CLIENT_FLOW_LEARNING) && defined(WMF)
				wl_blog_set_wmf_client_info(wl, wlif, eh, iswmf_handled, skb);
#endif /* BCM_WLAN_PER_CLIENT_FLOW_LEARNING && WMF */
			}
#endif /* BCM_WFD */
		}

		hw_port = netdev_path_get_hw_port((struct net_device *)(skb->dev));

#ifdef BCM_WLAN_PER_CLIENT_FLOW_LEARNING
		if (blog_emit(skb, skb->dev, TYPE_ETH, hw_port, BLOG_WLANPHY) ==
		    PKT_DROP) {
			ret = BCME_ERROR;
			goto skip_blog_update;
		}
#else /* ! BCM_WLAN_PER_CLIENT_FLOW_LEARNING */
		blog_emit(skb, skb->dev, TYPE_ETH, hw_port, BLOG_WLANPHY);
#endif /* ! BCM_WLAN_PER_CLIENT_FLOW_LEARNING */
	}

skip_blog_update:

#if defined(BCM_WKB)
	nbuff_wkb_data_fixup(wl->osh, pkt);
#endif /* BCM_WKB */

	return ret;
}

/* NOTE: Works only with SKB. Don't use PKTxxx MACROs when WKB is enabled */
int wl_handle_blog_sinit(struct wl_info *wl, struct sk_buff *skb)
{

#if defined(BCM_WKB)
	ASSERT(IS_SKBUFF_PTR(skb));
#endif /* BCM_WKB */

	/* XXX: ================ WKB: Don't use PKTxxx MACROs beyond this point ================ */

	/* If Linux TCP/IP stack is bypassed by injecting this packet directly to fastpath,
	 * then avoid software FC - it will probably be slower than fastpath.
	 */
	if (wl->pub->fcache && !skb->blog_p) {
		BlogAction_t blog_ret;
		BlogFcArgs_t fc_args;
		uint32_t hw_port;

		memset(&fc_args, 0, sizeof(BlogFcArgs_t));
		hw_port = netdev_path_get_hw_port((struct net_device *)(skb->dev));
		blog_ret = blog_sinit(skb, skb->dev, TYPE_ETH, hw_port, BLOG_WLANPHY, &fc_args);
		if (PKT_DONE == blog_ret) {
			/* Doesnot need go to IP stack */
			return 0;
		} else if (PKT_BLOG == blog_ret) {
			skb->blog_p->rnr.is_rx_hw_acc_en = 0;
#if defined(BCM_AWL)
			/*
			 * Archer platforms support RX acceleration through Archer driver
			 * for all radios that support WFD
			 */
			if (WLAN_WFD_ENABLED(wl->wfd_idx)) {
				skb->blog_p->wl_hw_support.is_rx_hw_acc_en = 1;
			}
#elif defined(BCM_WLAN_NIC_RX_RNR_ACCEL)
			/* inject_to_fastpath == 1 supports WLAN_RX_ACCELERATION
			 * through loopback model
			 */
			/* skb->blog_p->rnr.is_rx_hw_acc_en = (inject_to_fastpath) ? 1 : 0; */
			skb->blog_p->rnr.is_rx_hw_acc_en = 1;
#endif /* BCM_WLAN_NIC_RX_RNR_ACCEL */
		} else if (PKT_DROP == blog_ret) {
			PKTFREE(wl->osh, skb, TRUE);
			return 0;
		}
	}

	return -1;
}

/* Blog event thread structure - safe copy without dangling pointers */
typedef struct wl_blog_event_work {
	struct list_head list;                  /* list linkage for queue */
	uint32_t event_type;                    /* event type from wl_event_msg_t */
	struct ether_addr addr;                 /* MAC address from event */
	char ifname[IFNAMSIZ];                  /* interface name */
} wl_blog_event_work_t;

/* Blog event thread control structure */
typedef struct wl_blog_event_thread_ctrl {
	struct task_struct *thread;             /* kernel thread */
	struct list_head work_queue;            /* work queue head */
	spinlock_t queue_lock;                  /* protection for work queue */
	wait_queue_head_t wait_queue;           /* wait queue for thread */
	bool thread_exit;                       /* flag to exit thread */
} wl_blog_event_thread_ctrl_t;

/* Global thread control for blog events */
static wl_blog_event_thread_ctrl_t blog_event_thread_ctrl = {
	.thread = NULL,
	.work_queue = LIST_HEAD_INIT(blog_event_thread_ctrl.work_queue),
	.queue_lock = __SPIN_LOCK_UNLOCKED(blog_event_thread_ctrl.queue_lock),
	.wait_queue = __WAIT_QUEUE_HEAD_INITIALIZER(blog_event_thread_ctrl.wait_queue),
	.thread_exit = false
};
/* Blog event work handler function - process individual work item */
static void wl_blog_event_process_work(wl_blog_event_work_t *blog_work)
{
	struct net_device *dev;
	BlogFlushParams_t params __attribute__ ((aligned(4))) = { };

	dev = dev_get_by_name(&init_net, blog_work->ifname);
	if (dev == NULL) {
		WL_ERROR(("wl_handle_blog_event - Invalid interface %s\n", blog_work->ifname));
		return;
	}

	switch (blog_work->event_type) {

	case WLC_E_DEAUTH:
	case WLC_E_DEAUTH_IND:
	case WLC_E_DISASSOC:
	case WLC_E_DISASSOC_IND:
		/* mark as STA disassoc */
		WL_ASSOC(("%s: mark as DIS-associated. addr=%02x:%02x:%02x:%02x:%02x:%02x\n",
			__FUNCTION__, blog_work->addr.octet[0], blog_work->addr.octet[1],
			blog_work->addr.octet[2], blog_work->addr.octet[3],
			blog_work->addr.octet[4], blog_work->addr.octet[5]));
#if defined(BCM_PKTFWD)
		wl_pktfwd_request(wl_pktfwd_req_assoc_sta_e, (unsigned long)blog_work->addr.octet,
			0, blog_work->event_type);

		if (wl_pktfwd_del_hook != NULL)
			wl_pktfwd_del_hook(blog_work->addr.octet, dev);
#endif /* BCM_PKTFWD */

		WL_ASSOC(("notify system/blog disconnection event for %s.\n", dev->name));
		/* also destroy the fcache flow */
		params.flush_dstmac = 1;
		params.flush_srcmac = 1;
		eacopy(&blog_work->addr, &params.mac);
		blog_notify_async_wait(FLUSH, dev, (unsigned long)&params, 0);
		break;

	case WLC_E_ASSOC:
	case WLC_E_ASSOC_IND:
	case WLC_E_REASSOC_IND:
#if defined(BCM_PKTFWD)
		wl_pktfwd_request(wl_pktfwd_req_assoc_sta_e, (unsigned long)blog_work->addr.octet,
			1, blog_work->event_type);
		wl_pktfwd_request(wl_pktfwd_req_ins_symbol_e, (unsigned long)blog_work->addr.octet,
			(unsigned long)dev, 0);
#endif /* BCM_PKTFWD */
		WL_ASSOC(("notify system/blog association event for %s.\n", dev->name));
		/* BCM_PKTFWD: flowid and incarn will be updated for this STA
		 * Destroy stale entries in fcache
		 */
		params.flush_dstmac = 1;
		params.flush_srcmac = 1;
		eacopy(&blog_work->addr, &params.mac);
		blog_notify_async_wait(FLUSH, dev, (unsigned long)&params, 0);
		break;

	default:
		break;
	}
	/* Release reference to device */
	bcm_dev_put(dev);
}

/* Blog event kernel thread function */
static int wl_blog_event_thread_handler(void *data)
{
	wl_blog_event_thread_ctrl_t *ctrl = (wl_blog_event_thread_ctrl_t *)data;
	wl_blog_event_work_t *blog_work;
	unsigned long flags;

	WL_PRINT(("wl_blog_event_thread_handler: kernel thread started\n"));

	while (!kthread_should_stop() && !ctrl->thread_exit) {
		/* Wait for work items or thread exit signal */
		/* coverity[double_unlock] - CID 125935 */
		wait_event_interruptible(ctrl->wait_queue,
			!list_empty(&ctrl->work_queue) || ctrl->thread_exit ||
			kthread_should_stop());

		/* Process all work items in the queue */
		while (!list_empty(&ctrl->work_queue) && !ctrl->thread_exit &&
				!kthread_should_stop()) {
			spin_lock_irqsave(&ctrl->queue_lock, flags);
			if (list_empty(&ctrl->work_queue)) {
				spin_unlock_irqrestore(&ctrl->queue_lock, flags);
				break;
			}
			blog_work = list_first_entry(&ctrl->work_queue, wl_blog_event_work_t, list);
			list_del(&blog_work->list);
			spin_unlock_irqrestore(&ctrl->queue_lock, flags);

			/* Process the work item */
			wl_blog_event_process_work(blog_work);

			/* Free the work structure */
			kfree(blog_work);
		}
	}

	WL_PRINT(("wl_blog_event_thread_handler: kernel thread exiting\n"));
	return 0;
}

void wl_handle_blog_event(wl_info_t * wl, wlc_event_t * e)
{
	struct net_device *dev;
	wl_blog_event_work_t *blog_work;
	unsigned long flags;

	if (!(e->addr) || (e->event.status != WLC_E_STATUS_SUCCESS))
		return;

	dev = dev_get_by_name(&init_net, e->event.ifname);
	if (dev == NULL) {
		WL_ERROR(("wl%d: wl_handle_blog_event - Invalid interface\n", wl->pub->unit));
		return;
	}

	switch (e->event.event_type) {
#if defined(BCM_PKTFWD)
	case WLC_E_LINK:
		{
			wl_if_t *wlif = WL_DEV_IF(dev);
			if (e->event.flags & WLC_EVENT_MSG_LINK) {
				/* wl link up */
				WL_INFORM(("%s: %s, link up\n", __FUNCTION__, dev->name));
				netdev_wlan_set_if_up(wlif->d3fwd_wlif);
			} else {
				/* wl link down */
				WL_INFORM(("%s: %s, link down\n", __FUNCTION__, dev->name));
				netdev_wlan_unset_if_up(wlif->d3fwd_wlif);
			}
			break;
		}
#endif /* BCM_PKTFWD */

	case WLC_E_ASSOC:
	case WLC_E_ASSOC_IND:
	case WLC_E_REASSOC_IND:
		/* mark as STA assoc */
		WL_ASSOC(("%s: mark as associated. addr=%02x:%02x:%02x:%02x:%02x:%02x\n",
			__FUNCTION__, e->event.addr.octet[0], e->event.addr.octet[1],
			e->event.addr.octet[2], e->event.addr.octet[3],
			e->event.addr.octet[4], e->event.addr.octet[5]));
#if defined(BCM_PKTFWD)
		/* setting dwds client properly before d3lut_elem insertion */
		{
			wl_if_t *wlif = WL_DEV_IF(dev);
			struct scb *scb = wlc_scbfind_from_wlcif(wl->wlc, wlif->wlcif,
					e->event.addr.octet);
			wlc_bsscfg_t *bsscfg = wl_bsscfg_find(wlif);
			netdev_wlan_unset_dwds_client(wlif->d3fwd_wlif); /* reset first */
			if (BSSCFG_STA(bsscfg) && scb && SCB_DWDS(scb)) {
				netdev_wlan_set_dwds_client(wlif->d3fwd_wlif);
			}
		}
#endif /* BCM_PKTFWD */

	default:
		goto thread_queue;
	}

	/* Release reference to device for direct processing */
	bcm_dev_put(dev);
	return;

thread_queue:
	bcm_dev_put(dev);

	/* Initialize kernel thread if not already done */
	if (blog_event_thread_ctrl.thread == NULL) {
		blog_event_thread_ctrl.thread = kthread_run(wl_blog_event_thread_handler,
			&blog_event_thread_ctrl, "wl_blog_event");
		if (IS_ERR(blog_event_thread_ctrl.thread)) {
			WL_ERROR(("wl%d: Failed to create blog event kernel thread\n",
				wl->pub->unit));
			blog_event_thread_ctrl.thread = NULL;
			return;
		}
	}

	/* Allocate work structure */
	blog_work = kmalloc(sizeof(wl_blog_event_work_t), GFP_ATOMIC);
	if (blog_work == NULL) {
		WL_ERROR(("wl%d: Failed to allocate blog event work\n", wl->pub->unit));
		return;
	}

	/* Initialize work structure with safe copied data */
	INIT_LIST_HEAD(&blog_work->list);
	blog_work->event_type = e->event.event_type;
	eacopy(&e->event.addr, &blog_work->addr);
	strscpy(blog_work->ifname, e->event.ifname, IFNAMSIZ);

	/* Add work to thread queue */
	spin_lock_irqsave(&blog_event_thread_ctrl.queue_lock, flags);
	list_add_tail(&blog_work->list, &blog_event_thread_ctrl.work_queue);
	spin_unlock_irqrestore(&blog_event_thread_ctrl.queue_lock, flags);

	/* Wake up the thread */
	wake_up_interruptible(&blog_event_thread_ctrl.wait_queue);
}

#if defined(BCM_BLOG_UNKNOWN_UCAST)
/*
 * In AP mode, all unknown unicast messages will be dropped by DHD/dongle
 *
 * By informing blog, all subsequent packets on this flow will not be
 * forwareded to DHD, thus saving processing time
 * blog status will be reset on idle flow timeout or bridge fdb entry
 * creation during station association
 *
 * Caller to check AP mode and DA station is not associated before call
 * Caller must free the TX packet after the call
 *
 * Returns
 *   0 on calling blog_emit with pkt_drop=1
 *   1 otherwise
 */
INLINE BCMFASTPATH int
wl_handle_blog_emit_drop(struct wl_info *wl, struct wl_if *wlif,
	void *pkt, struct net_device *dev)
{
	int ret = 1;
	struct sk_buff *skb;

#if defined(BCM_WKB)
	ASSERT(IS_WKBUFF_PTR(pkt));

	skb = nbuff_wkb_get_lnx_db(wl->osh, pkt);
	/* See if there is any back pointer */
	if (skb == NULL) {
		return ret;
	}
#else /* ! BCM_WKB */
	ASSERT(IS_SKBUFF_PTR(pkt));
	skb = PNBUFF_2_SKBUFF(pkt);
#endif /* ! BCM_WKB */

	/* XXX: ================ WKB: Don't use PKTxxx MACROs beyond this point ================ */

	if (wl->pub->fcache && (skb->blog_p != NULL)) {
		uint32_t hw_port;

		if (skb->dev == NULL)
			skb->dev = dev ? dev : wlif->dev;

		skb->blog_p->wfd.u32 = 0;
#if defined(BCM_WFD)
		if (WLAN_WFD_ENABLED(wl->wfd_idx)) {
			/* skip these parameters
			 * priority, wfd_prio, is_chain, chain_idx
			 */
			skb->blog_p->wfd.nic_ucast.is_tx_hw_acc_en = 1;
			skb->blog_p->wfd.nic_ucast.is_wfd = 1;
			skb->blog_p->wfd.nic_ucast.wfd_idx = wl->wfd_idx;
		}
		skb->blog_p->wlsta_id = 0;
#endif /* BCM_WFD */

		/* Inform blog, not to accelerate the flow for this interface */
		blog_set_pkt_drop(skb->blog_p, 1);

		/* Call the blog api to notify */
		hw_port = netdev_path_get_hw_port(skb->dev);
		blog_emit(skb, skb->dev, TYPE_ETH, hw_port, BLOG_WLANPHY);
		ret = 0;
	}

#if defined(BCM_WKB)
	nbuff_wkb_data_fixup(wl->osh, pkt);
#endif /* BCM_WKB */

	return ret;
}
#endif /* BCM_BLOG_UNKNOWN_UCAST */

#endif /* BCM_BLOG */
