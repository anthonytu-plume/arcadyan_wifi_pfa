/*
 * The wlerouter kernel support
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
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: wl_erouter.h 876588 2026-07-27 23:17:36Z $
 */

#ifndef MAX_WLAN_ADAPTER
#error MAX_WLAN_ADAPTER is not defined!
#endif /* MAX_WLAN_ADAPTER */

#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
#ifndef _WL_EROUTER_H_
#define _WL_EROUTER_H_

#include <fpm_dev.h>
#include "bcmdefs.h"

#define WLER_PHYS(adr)			wler_phys((uintptr)adr)
#define WLER_VIRT(adr)			wler_virt((uintptr)adr)

#define SKB_ALIGN_PAD			4

#if defined(BCMDONGLEHOST)
#define PACKET_BUDGET			64
#else
#define PACKET_BUDGET			128
#endif
#define WLER_CNTXT_TAG			0xddaaee11
#define WLER_CNTXT_TAG_CLONED		0xccaaee11
#define NUM_WLIFS			MAX_WLAN_ADAPTER
#define PKT_PAD				0
#define WLER_CNTXT_SIZE			8
#define ETH_ADR_LEN			6
#define HIPRI_IF_ID			0
#define PRIMARY_IF_ID			1
#define GUEST_IF_ID			2
#define CONTEXT_MASK			0x00ffffff
#define DIR_NIBBLE_SHIFT		28
#define IF_NIBBLE_SHIFT			24
#define WL_DIR_RX			0
#define WL_DIR_TX			1

/* nic driver event  */
#define WLER_EVENT_TXQ_OVERFLOW		1
#define WLER_EVENT_TXQ_PROCESS_PREEMPT	2
#define WLER_EVENT_DEV_XMIT		3
#define WLER_EVENT_RXQ_PROCESS_PREEMPT	4
#define WLER_EVENT_TX_PROCESS_YIELD	5
#define WLER_EVENT_RX_PROCESS_YIELD	6

#if !defined(PKTC)
#define	PKTCLRCHAINED(osh, skb)
#define	PKTISCHAINED(skb)		FALSE
#endif

#ifdef CONFIG_BCM_RUNNER
#define PRIMARY_FAP_IF_ID		0
#define GUEST_FAP_IF_ID			1
#endif

#undef CONFIG_WLER_TRACK_TOKEN_RX
#if defined(BCMDONGLEHOST)
#undef CONFIG_WLER_BUZZZ_BCG
#define WLER_BUZZZ_BASE		(800)
#endif

/* enable drop packets by dscp priority */
#define DROP_PKT_BY_DSCP		1

/* Import macros from main/components/proto/include/ethernet.h */
#ifndef ETHER_ISMULTI
#define ETHER_ISMULTI(ea) (((const u8 *)(ea))[0] & 1)
#endif

#ifndef ETHER_ISUCAST
#define ETHER_ISUCAST(ea) ((((u8 *)(ea))[0] & 0x01) == 0)
#endif

#ifndef ETHER_ISBCAST
#define ETHER_ISBCAST(ea)     ((((const u8 *)(ea))[0] & \
				((const u8 *)(ea))[1] & \
				((const u8 *)(ea))[2] & \
				((const u8 *)(ea))[3] & \
				((const u8 *)(ea))[4] & \
				((const u8 *)(ea))[5]) == 0xff)
#endif /* ETHER_ISBCAST */

/* Pkt Counter MIB Structure. */
struct wler_pkt_mib
{
	u32 wler_total_dqm_fetches;
	u32 wler_total_tx_pkts;
	u32 wler_total_tx_pkts_unicast;
	u32 wler_total_tx_pkts_multicast;
	u32 wler_total_tx_pkts_broadcast;
	u64 wler_total_tx_bytes;
	u32 wler_total_tx_pkts_maxxed;
	u32 wler_total_tx_pkts_nonmax;
	u32 wler_total_tx_discard;
	u32 wler_total_tx_pkts_unchained;
	u32 wler_total_tx_pkts_xoff_discard;

	u32 wler_total_rx_pkts;
	u32 wler_total_rx_pkts_unicast;
	u32 wler_total_rx_pkts_multicast;
	u32 wler_total_rx_pkts_broadcast;
	u64 wler_total_rx_bytes;
	u32 wler_total_rx_discard;

	u32 wler_total_frees;
#if defined(DROP_PKT_BY_DSCP)
	u32	wler_fpm_drop_vo_pkts;
	u32	wler_fpm_drop_vi_pkts;
	u32	wler_fpm_drop_be_pkts;
	u32	wler_fpm_drop_bk_pkts;
#endif /* DROP_PKT_BY_DSCP */

};

/* DHD erouter callback and callout registration structure */
struct dhd_erouter_cb
{
	void *dhd_ctx;
	void *pfn_get_flow;
	void *pfn_find_sta;
	void *dhd_tx_skb_nethook;
	void *dhd_rx_skb_nethook;
	void *dhdol_tx_flush;		/* OUT CM callout function */
	int ver;
	int wl_id;			/* wl interface index or identifier */
	u32 fpm_dma_addr_hi;
};

#if defined(BCMDONGLEHOST) && !defined(WLEROUTER_AS_MODULE)
extern int dhd_erouter_initialize(void);
extern int dhd_erouter_start(struct net_device *dev, struct dhd_erouter_cb *cb);
extern int dhd_erouter_addif(struct net_device *dev, int wlan_index, int subid,
		struct dhd_erouter_cb *cb);
extern int dhd_erouter_stop(int wlan_index, struct dhd_erouter_cb *cb);
extern int dhd_erouter_delif(int wlan_index, int subid, struct dhd_erouter_cb *cb);
extern int dhd_erouter_start_rx(struct net_device *ndev);
extern int dhd_erouter_release(int wlan_index);
extern int dhder_is_native_buffer(void *skb, u32 addr);
extern void *dhder_clone_skbuf(void *skb);
extern int dhder_dqnet_privdata_size(void);
extern struct sk_buff *dhderouter_alloc_skb(void *pdev, int len, bool internal_use);
extern int BCMFASTPATH dhderouter_free_skb(struct sk_buff *skb);
extern void dhder_dump_pktskb(void *p, int num_data_bytes, int head_adj, const char *caller);

/* Rename to avoid kernel symbol conflict */
#define wler_is_native_buffer			dhder_is_native_buffer
#define wler_dump_pktskb			dhder_dump_pktskb
#define wlerouter_alloc_skb			dhderouter_alloc_skb
#define wler_osl_alloc_skb			dhder_osl_alloc_skb
#define wler_clone_skbuf			dhder_clone_skbuf
#define wlerouter_free_skb			dhderouter_free_skb
#define wl_erouter_addif			dhd_erouter_addif
#define wl_erouter_delif			dhd_erouter_delif
#define wl_erouter_release			dhd_erouter_release
#define wl_erouter_start_rx			dhd_erouter_start_rx
#define wl_erouter_initialize			dhd_erouter_initialize
#define wl_erouter_start			dhd_erouter_start
#define wl_erouter_stop				dhd_erouter_stop
#define wler_dqnet_privdata_size		dhder_dqnet_privdata_size
#else
extern int wl_erouter_initialize(void);
extern int wl_erouter_start(struct net_device *dev, struct dhd_erouter_cb *cb);
extern int wl_erouter_addif(struct net_device *dev, int wlan_index, int subid,
		struct dhd_erouter_cb *cb);
extern int wl_erouter_stop(int wlan_index, struct dhd_erouter_cb *cb);
extern int wl_erouter_delif(int wlan_index, int subid, struct dhd_erouter_cb *cb);
extern int wl_erouter_start_rx(struct net_device *ndev);
extern int wl_erouter_release(int wlan_index);
extern int wler_is_native_buffer(void *skb, uintptr addr);
extern void *wler_clone_skbuf(void *skb);
extern int wler_dqnet_privdata_size(void);
extern struct sk_buff *wlerouter_alloc_skb(void *pdev, int len, bool internal_use);
extern int BCMFASTPATH wlerouter_free_skb(struct sk_buff *skb);
extern void wler_dump_pktskb(void *p, int num_data_bytes, int head_adj, const char *caller);
#endif /* BCMDONGLEHOST && !WLEROUTER_AS_MODULE */
#if defined(WLEROUTER_AS_MODULE)
extern int wl_erouter_start_tx_cb(struct net_device *dev, void *start_tx_fn);
#endif /* WLEROUTER_AS_MODULE */
extern bool wler_is_accelerated(int unit, int bus_num, bool use_unit);

void BCMFASTPATH wlan_to_linux_rx_hook(int wlan_index, int ifindex, struct sk_buff *skb);
uintptr wler_phys(uintptr adr);
uintptr wler_virt(uintptr adr);
void wler_dump_pkt_counts(char *cntr_name, struct wler_pkt_mib *mib);
void wler_dma_flush_token(u32 tok);
void wler_dma_invalidate_token(u32 tok);
void wler_dma_flush(uintptr adr, u32 size);
void wler_dma_invalidate(uintptr adr, u32 size);

#if defined(CMWIFI_33940)
void BCMFASTPATH wlan_to_wler_event_hook(int wlan_index, int flag, int *data);
int  wler_txq_process_resched(int wlan_index);
#endif /* CMWIFI_33940 */

#ifdef PKTC
#include <wl_erouter_pktc.h>
#endif /* PKTC */

#endif /* _WL_EROUTER_H_ */

#endif /* CMWIFI && CMWIFI_EROUTER */
