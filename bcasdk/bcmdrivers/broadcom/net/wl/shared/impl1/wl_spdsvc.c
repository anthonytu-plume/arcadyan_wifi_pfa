/*
 * Copyright (C) 2018, Broadcom. All Rights Reserved.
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
 */

#include <typedefs.h>
#include <linux/skbuff.h>
#include <linux/netdevice.h>
#if defined(BCM_NBUFF)
#include <linux/nbuff.h>
#endif
#if (defined(CONFIG_BCM_RDPA)||defined(CONFIG_BCM_RDPA_MODULE)) && \
	(defined(CONFIG_BCM_SPDSVC)||defined(CONFIG_BCM_SPDSVC_MODULE)||defined(WLBIN_COMPAT)) && \
	defined(CONFIG_BCM_SPDSVC_SUPPORT)
#define WL_SPDSVC_HW_OFFLOAD_ENABLED 1
#endif

#ifdef WL_SPDSVC_HW_OFFLOAD_ENABLED
#include "rdpa_api.h"
#endif

#include <bcmutils.h>
#include "bcm_spdsvc.h"
#include "wl_br_d3lut.h"

static bcmFun_t *wl_spdsvc_transmit = NULL;
static bcmFun_t *wl_spdsvc_receive = NULL;

void wl_spdsvc_init(void)
{
	wl_spdsvc_transmit = bcmFun_get(BCM_FUN_ID_SPDSVC_TRANSMIT);
	wl_spdsvc_receive = bcmFun_get(BCM_FUN_ID_SPDSVC_RECEIVE);

	return;
}

#if defined(BCM_BLOG)
static int wl_spdsvc_tx_helper(pNBuff_t pNBuff, uint32_t * tag_p)
{
	if (likely(IS_SKBUFF_PTR(pNBuff))) {
		struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

		if (skb->blog_p == BLOG_NULL) {
			uint8_t prio4bit = 0;

			skb->blog_p = blog_get();
			if (skb->blog_p == BLOG_NULL) {
				return -1;
			}

			wl_update_d3lut_and_blog(skb->dev, skb, ETHHDR_DATA);

			prio4bit = skb_bcmmark_get_wlan_priority(skb);
			skb->blog_p->wfd.nic_ucast.priority = (prio4bit & 0x0f);
		}

		skb->wl.u32 = 0;
		skb->wl.ucast.nic.is_ucast = 1;
		skb->wl.ucast.nic.wl_prio = skb->blog_p->wfd.nic_ucast.priority;
		skb->wl.ucast.nic.wl_chainidx = skb->blog_p->wfd.nic_ucast.chain_idx;

		*tag_p = skb->blog_p->wfd.nic_ucast.wfd_idx;

		return 0;
	}

	return -1;
}
#endif /* BCM_BLOG */

int wl_spdsvc_tx(void *pkt, struct net_device *dev)
{
	int ret = -1;

	if (wl_spdsvc_transmit != NULL) {
		spdsvcHook_transmit_t spdsvc_transmit = { };

#if defined(BCM_WKB)
		/* XXX: TODO: Not supported yet */
		ASSERT(IS_SKBUFF_PTR(pkt));
#endif /* BCM_WKB */

		spdsvc_transmit.pNBuff = pkt;
		spdsvc_transmit.dev = dev;
		spdsvc_transmit.header_type = SPDSVC_HEADER_TYPE_ETH;
		spdsvc_transmit.phy_overhead = WL_SPDSVC_OVERHEAD;
#if defined(BCM_BLOG)
		spdsvc_transmit.transmit_helper = wl_spdsvc_tx_helper;
#else
		spdsvc_transmit.transmit_helper = NULL;
#endif /* BCM_BLOG */

		spdsvc_transmit.egress_type = SPDSVC_EGRESS_TYPE_WLAN_NIC;

		if (wl_spdsvc_transmit(&spdsvc_transmit))
		{
#ifdef WL_SPDSVC_HW_OFFLOAD_ENABLED
			if ((spdsvc_transmit.so_mark  & RDPA_UDPSPDTEST_SO_MARK_PREFIX)
				== RDPA_UDPSPDTEST_SO_MARK_PREFIX)
			{
				rdpa_cpu_tx_info_t spdt_cpu_info;

				spdt_cpu_info.spdt_so_mark = spdsvc_transmit.so_mark;
				return rdpa_udpspdtest_tx_start(&spdt_cpu_info, 0, pkt);
			}
			else
			{
				ret = 0;
			}
#else
			return 0;
#endif /* (CONFIG_BCM_RDPA || CONFIG_BCM_RDPA_MODULE) */
		}
	}

	return ret;
}

int wl_spdsvc_rx(void *pkt)
{
	int ret = 1;	/* init as positive value, as BCME_OK is 0 and BCME_XXX are all negative */

	if (wl_spdsvc_receive != NULL) {
		spdsvcHook_receive_t spdsvc_receive;

#if defined(BCM_WKB)
		/* XXX: TODO: Not supported yet */
		ASSERT(IS_SKBUFF_PTR(pkt));
#endif /* BCM_WKB */

		spdsvc_receive.pNBuff = pkt;
		spdsvc_receive.header_type = SPDSVC_HEADER_TYPE_ETH;
		spdsvc_receive.phy_overhead = WL_SPDSVC_OVERHEAD;

		if (wl_spdsvc_receive(&spdsvc_receive))
			ret = BCME_OK;
	}
	return ret;
}
