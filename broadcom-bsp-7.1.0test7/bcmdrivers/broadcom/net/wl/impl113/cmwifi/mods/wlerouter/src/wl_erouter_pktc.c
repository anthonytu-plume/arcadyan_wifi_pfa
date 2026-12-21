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
 * $Id: wl_erouter_pktc.c 878436 2026-09-02 18:47:57Z $
 */

#include <typedefs.h>
#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
#include <linux/kernel.h>
#include <linux/kconfig.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/irqreturn.h>
#include <linux/spinlock.h>
#include <linux/kthread.h>
#include <linux/sched.h>
#include <linux/time.h>
#include <linux/wait.h>
#include <linux/bcm_media_gw/msgfifo.h>
#if defined(CONFIG_BCM7145) || defined(CONFIG_BCM3384)
#include <gFapConfig.h>
#endif
#include <dqm.h>
#include <dqm_dev.h>
#include <dqnet.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <bcmdevs.h>
#include <ethernet.h>
#include <vlan.h>
#include <ethernet.h>
#include <802.1d.h>
#include <802.1d.h>
#include <802.11.h>
#include <bcmip.h>
#include <bcmipv6.h>
#include <bcmtcp.h>
#include <wl_erouter.h>
#include <wler_utils.h>

static hot_cache_t *hot_cache = NULL;
static u32 total_hotcache_packets;
static u32 total_hotcache_hits;
static u32 total_rx_chained_pkts;
static u32 total_tx_chained_pkts;
static u32 high_tx_chained_watermark;
static u32 high_rx_chained_watermark;
static u32 pktc_on_off = 0;

/* #define WLER_PKTC_DEBUG */

#if defined(BCMDONGLEHOST)
/* Rename to avoid kernel symbol conflict */
/* #define wler_dump_pktskb			dhder_dump_pktskb */
#endif /* BCMDONGLEHOST */

/*
 * FUNCTION:  wlerpktc_is_enabled
 *
 * This function returns if packet chaining is enabled or disabled.
 *
 * Parameters:
 *     N/A
 *
 * Returns:
 *     u8  enabled(1) or disabled(0)
 */
static inline int
wlerpktc_is_enabled(void)
{
	return (pktc_on_off);
}

/*
 * FUNCTION:  wlerpktc_init
 *
 * This initalizes our packet chaining support. Called at WLAN driver start.
 *
 */
void wlerpktc_init(void)
{
	u32 size;

	if (hot_cache != NULL) {
		/* Already initialized */
		return;
	}
	/*
	 * Allocate our hot cache tables
	 * Here we are using 4 interfaces and 4 hot cache entries per interface
	 */
	size = MAX_HOT_CACHE_NUM_IFS * MAX_HOT_CACHE_ENTRIES * sizeof(hot_cache_t);
	if ((hot_cache = (hot_cache_t *)kmalloc(size, GFP_KERNEL)) == NULL) {
		pr_err("%s: Error allocating hot cache memory.\n", __func__);
		pktc_on_off = 0;
		return;
	}

	/* Clear out cache and our counters */
	memset(hot_cache, 0, size);
	total_hotcache_packets = total_hotcache_hits   = 0;
	total_tx_chained_pkts  = total_rx_chained_pkts = 0;
	high_tx_chained_watermark = high_rx_chained_watermark = 0;
	pktc_on_off = 1;

	return;
}
EXPORT_SYMBOL(wlerpktc_init);

void wlerpktc_fini(void)
{
	if (hot_cache != NULL) {
		pktc_on_off = 0;
		kfree(hot_cache);
		hot_cache = NULL;
	}
}
EXPORT_SYMBOL(wlerpktc_fini);

/*
 * FUNCTION:  wlerpktc_is_chainable
 *
 * This function if a packet is chainable or not.
 *
 * Parameters:
 *     pkt: Pointer to the ethernet data buffer
 *     iface  : interface this CPE/STA is on
 *
 * Returns:
 *     true if chainable, otherwise returns false
 */
bool wlerpktc_is_chainable(u8 *pkt, u32 iface)
{
	u16 ether_type = ((pkt[12] << 8) | pkt[13]);
	/* u8  ip_version = ether_type + 2; */

	if (!wlerpktc_is_enabled())
		return false;

#ifdef WLER_PKTC_DEBUG
	pr_info("%s, %x %x %x %x %x %x %x %x %x %x %x %x %x %x\n", __func__,
		(u8)pkt[0], (u8)pkt[1], (u8)pkt[2], (u8)pkt[3], (u8)pkt[4],
		(u8)pkt[5], (u8)pkt[6], (u8)pkt[7], (u8)pkt[8], (u8)pkt[9],
		(u8)pkt[10], (u8)pkt[11], (u8)pkt[12], (u8)pkt[13]);
#endif

	/*
	 * Verify the following:
	 * 1) Entry is not in our hot cache
	 * 2) Packet is not L2 unicast (most significant bit in mac)
	 * 3) Packet is not a Ethernet II type packet (ether type > 1500 bytes)
	 * 4) Packet is not a IPv4 or IPv6 type
	 * Then this is a no match if any of these criteria match
	 */
	if ((((u8 *)pkt)[0] & 0x01) || (ether_type < 1500))
		goto invalid;
	if ((ether_type != 0x0800) && (ether_type != (0x86dd)))
		goto invalid;

	/* This packet is chainable */
#ifdef WLER_PKTC_DEBUG
	pr_info("%s, %x %x %x %x %x %x %x %x %x %x %x %x %x %x\n", __func__,
		(u8)pkt[0], (u8)pkt[1], (u8)pkt[2], (u8)pkt[3], (u8)pkt[4],
		(u8)pkt[5], (u8)pkt[6], (u8)pkt[7], (u8)pkt[8], (u8)pkt[9],
		(u8)pkt[10], (u8)pkt[11], (u8)pkt[12], (u8)pkt[13]);
	pr_info("%s, multi:%d ethtype:%d  iface: %d\n",
		__func__, ((UCHAR *)pkt)[0] & 0x01, ether_type, iface);
	pr_info("%s: pkt is chainable.\n", __func__);
#endif
	return true;
invalid:

#ifdef WLER_PKTC_DEBUG
	pr_info("%s, %x %x %x %x %x %x %x %x %x %x %x %x %x %x\n", __func__,
		(u8)pkt[0], (u8)pkt[1], (u8)pkt[2], (u8)pkt[3], (u8)pkt[4],
		(u8)pkt[5], (u8)pkt[6], (u8)pkt[7], (u8)pkt[8], (u8)pkt[9],
		(u8)pkt[10], (u8)pkt[11], (u8)pkt[12], (u8)pkt[13]);
	pr_info("%s, multi:%d ethtype:%d  iface: %x\n",
		__func__, ((UCHAR *)pkt)[0] & 0x01, ether_type, iface);
#endif
	return (false);
}
EXPORT_SYMBOL(wlerpktc_is_chainable);

/*
 * FUNCTION:  wlerpktc_zero_chain
 *
 * This function clears out any pkt chaining for this packet.  Typically used at
 * the start before we know if we are going to chain to it or not.
 *
 * Parameters:
 *    pkt    : Pointer to the current ethernet data buffer
 *
 * Returns:
 *   1 on a Success, 0 is a failure
 */
int wlerpktc_zero_chain(u8 *pkt)
{
	PKTSETCLINK((void *)pkt, NULL);
	return 1;
}
EXPORT_SYMBOL(wlerpktc_zero_chain);

/*
 * FUNCTION:  wlerpktc_rx_counter
 *
 * This increases our Rx chaining counter.
 *
 * Parameters:
 *    u32 pkt_cnt  - This is the number of chained packets to add to our count
 *
 * Returns:
 *    N/A
 */
void wlerpktc_rx_counter(u32 pkt_cnt)
{
	total_rx_chained_pkts += pkt_cnt;

	/* Update our high watermark */
	if (pkt_cnt > high_rx_chained_watermark)
		high_rx_chained_watermark = pkt_cnt;
}
EXPORT_SYMBOL(wlerpktc_rx_counter);

/*
 * FUNCTION:  wlerpktc_tx_counter
 *
 * This increases our Tx chaining counter.
 *
 * Parameters:
 *    u32 pkt_cnt  - This is the number of chained packets to add to our count
 *
 * Returns:
 *    N/A
 */
void wlerpktc_tx_counter(u32 pkt_cnt)
{
	total_tx_chained_pkts += pkt_cnt;

	/* Update our high watermark */
	if (pkt_cnt > high_tx_chained_watermark)
		high_tx_chained_watermark = pkt_cnt;
}
EXPORT_SYMBOL(wlerpktc_tx_counter);

/*
 * FUNCTION:  wlerpktc_print
 *
 * This function prints all the ethernet packet pointers in the chain.
 *
 * Parameters:
 *    head_pkt    : Pointer to the head current ehernet data buffer chain
 *
 * Returns:
 *    1 on a Success, 0 is a failure
 */
int wlerpktc_print(u8 *head_pkt)
{
	struct sk_buff *pkt, *next;

	pkt = (struct sk_buff *)head_pkt;
	next = (struct sk_buff *)PKTCLINK(pkt);

	for (; (pkt != NULL); (pkt = next)) {
		if ((next = (PKTISCHAINED(pkt) ? PKTCLINK(pkt): NULL), 1))
			wler_dump_pktskb((void *)pkt, 32, 0, __func__);
	}

	/* Return our success status */
	return (1);
}

/*
 * FUNCTION:  wlerpktc_chain_pkts
 *
 * This function checks for matches in the pkt chain cache and if matches then
 * chains the packet.
 *
 * Parameters:
 *    pkt_head : Pointer to the head ethernet data buffer chain
 *    pkt_tail : Pointer to the tail ethernet data buffer chain
 *    pkt      : Pointer to the current ethernet data buffer
 *    iface    : interface this CPE/STA is on
 *
 * Returns:
 *    1 on a Success, 0 is a failure
 */
int wlerpktc_chain_pkts(u8 *pkt_head, u8 *pkt_tail, u8 *pkt, u32 iface)
{
	/* Queue up the packet into our chain */
#ifdef WLER_PKTC_DEBUG
	pr_info("%s: head=%08x, tail=%08x, pkt=%08x\n", __func__,
		(u32)pkt_head, (u32)pkt_tail, (u32)pkt);
#endif

	PKTSETCHAINED(0, pkt_tail);

	PKTSETCLINK(pkt_tail, pkt);

	/* Make sure our current packet link is NULL */
	PKTSETCLINK((void *)pkt, NULL);

	/* Increment our chained packet counter */
	PKTCINCRCNT((void *)pkt_head);

	/*
	 * Updated the head total length to include the total
	 * size of all the chains
	 */
	PKTCADDLEN((void *)pkt_head, (((struct sk_buff *)(pkt))->len));

	return (1);
}
EXPORT_SYMBOL(wlerpktc_chain_pkts);

/*
 * FUNCTION:  wlerpktc_cache_compare
 *
 * This compares our packet to our hot cache
 *
 * Parameters:
 *    mac   : MAC address of the dest CPE/STA
 *    iface : interface this CPE/STA is on
 *
 * Returns:
 *    hash_bucket entry number or -1 if no match
 */
int wlerpktc_cache_compare(u8 *mac, u32 iface)
{
	int hash_bucket;
	int hash;
	int way;

	/*
	 * If we are not doing chaining then it is not chainable
	 * NOTE: This will disable Rx and Tx chaining as both directions
	 * require a match through here to chain any packets.
	 */
	if (wlerpktc_is_enabled() == 0)
		return (INVALID_HASH_BUCKET);

	total_hotcache_packets++;
	/*
	 * First lets obtain our hash. This will return hash based off
	 * our last 2 bytes of our 6 byte MAC address.  Our bucket number will lie
	 * within our maximum buckets we have defined.
	 */
	hash = PKTCHN_HOT_CACHE_HASH(mac);

	for (way = 0; way < HOT_CACHE_NUM_WAYS; way++) {
		hash_bucket = hash + (way * HOT_CACHE_ENTRIES);
#ifdef WLER_PKTC_DEBUG
		pr_info("%s: cmp if:%d bucket:%d mac%02x:%02x:%02x:%02x:%02x:%02x if:%d\n",
			__func__, (((iface) & (MAX_HOT_CACHE_NUM_IFS - 1)) *
			MAX_HOT_CACHE_ENTRIES), hash_bucket, mac[0], mac[1],
			mac[2], mac[3], mac[4], mac[5], iface);
#endif
		/* Increment our compare counter */
		PKTCHN_HOT_CACHE_ENTRY(iface, hash_bucket).compare_counter++;

		if (PKTCHN_HOT_CACHE_HASH_CMP(iface, hash_bucket, mac) == 0) {
			/* We did match in our hot cache so we are chainable */
#ifdef WLER_PKTC_DEBUG
			pr_info("%s: comp: h:%d if: %d\n", __func__, hash_bucket, iface);
			pr_info("%s: pkt is chainable.\n", __func__);
#endif
			total_hotcache_hits++;
			return (hash_bucket);
		}
	}

#ifdef WLER_PKTC_DEBUG
	pr_info("%s: comp: h:%d if: %d\n", __func__, hash, iface);
#endif

	return (INVALID_HASH_BUCKET);
}

/*
 * FUNCTION:  wlerpktc_get_bucket
 *
 * This function is for getting next slot for given hash/mac
 *
 * Parameters:
 *     mac      : MAC address of the dest CPE/STA
 *     iface    : interface this CPE/STA is on
 *
 * Returns:
 *     hash_bucket slot number
 */
int wlerpktc_get_bucket(int bucket, u8 *mac, u32 iface)
{
	if (bucket != INVALID_HASH_BUCKET)
		bucket = bucket + HOT_CACHE_ENTRIES;
	else
		bucket = PKTCHN_HOT_CACHE_HASH(mac);

	if (bucket >= MAX_HOT_CACHE_ENTRIES)
		bucket = INVALID_HASH_BUCKET;

	return bucket;
}

EXPORT_SYMBOL(wlerpktc_get_bucket);

/*
 * FUNCTION:  wlerpktc_cache_update
 *
 * This function is for updating entries in out hot cache
 *
 * Parameters:
 *     mac      : MAC address of the dest CPE/STA
 *     iface    : interface this CPE/STA is on
 *
 * Returns:
 *     hash_bucket slot number
 */
int wlerpktc_cache_update(int hash_bucket, u8 *mac, u32 iface)
{

	if (!wlerpktc_is_enabled())
		return INVALID_HASH_BUCKET;

	/* Check to see if our mac address changed or not */
	if (PKTCHN_HOT_CACHE_HASH_CMP(iface, hash_bucket, mac) != 0) {
		/* Increment our changed counter */
		PKTCHN_HOT_CACHE_ENTRY(iface, hash_bucket).update_changed_counter++;
	}

	/* Insert the new hot cache entry */
	PKTCHN_HOT_CACHE_HASH_UPDATE(iface, hash_bucket, mac);

	/* Increment our update counter */
	PKTCHN_HOT_CACHE_ENTRY(iface, hash_bucket).update_counter++;

#ifdef WLER_PKTC_DEBUG
	pr_info("%s: mac %02x:%02x:%02x:%02x:%02x:%02x\n", __func__,
		mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
	pr_info("%s if: %d\n", __func__, iface);
	wlerpktc_cache_print();
#endif

	return (hash_bucket);
}
EXPORT_SYMBOL(wlerpktc_cache_update);

/*
 * FUNCTION:  wlerpktc_cache_delete
 *
 * This function is for removing entries from our dest CPE cache
 *
 * Parameters:
 *     mac      : MAC address of the dest CPE/STA
 *
 * Returns:
 *     N/A
 */
void wlerpktc_cache_delete(u8 *mac)
{
	int i, j;

	if (hot_cache == NULL)
		return;

	/* Allow delete of cache when pktc_on_off is 0 */
	/* Find and clear the hot cache entry */
	for (i = 0; i < MAX_HOT_CACHE_NUM_IFS; i++) {
		for (j = 0; j < MAX_HOT_CACHE_ENTRIES; j++) {
			/* See if we have a match */
			if (PKTCHN_MAC_COMPARE(mac, &PKTCHN_HOT_CACHE_ENTRY(i, j).mac)) {
				/* Clear out the entry */
				memset(&PKTCHN_HOT_CACHE_ENTRY(i, j), 0, sizeof(hot_cache_t));
			}
		}
	}
}

/*
 * FUNCTION:  wlerpktc_chain_toggle
 *
 * This function toggles at run-time the packet chaining functionality on/off
 *
 * Parameters:
 *     N/A
 *
 * Returns:
 *     N/A
 */
void wlerpktc_chain_toggle(void)
{
	if (pktc_on_off == 1) {
		pr_info("%s: Disabling packet chaining...\n", __func__);
		pktc_on_off = 0;
	} else if (hot_cache != NULL) {
		pr_info("%s: Enabling packet chaining...\n", __func__);
		pktc_on_off = 1;
	}
}

/*
 * FUNCTION:  BcmPktChnCachePrint
 *
 * This function dumps the current entries in the hot cache
 *
 * Parameters:
 *     N/A
 *
 * Returns:
 *     N/A
 */
void wlerpktc_cache_print(void)
{
	int i, j;

	/* dump our hot cache hit/miss counters */
	printk("Total hot cache total pkts  : %lu\n",
	       (unsigned long)total_hotcache_packets);
	printk("Total hot cache hits        : %lu\n",
	       (unsigned long)total_hotcache_hits);
	printk("==================================\n");

	/* dump our chained summary stats and read/clear them */
	printk("Total Rx Chained packets    : %lu\n",
	       (unsigned long)total_rx_chained_pkts);
	printk("Maximum Rx Chained Watermark: %lu\n",
	       (unsigned long)high_rx_chained_watermark);
	printk("Total Tx Chained packets    : %lu\n",
	       (unsigned long)total_tx_chained_pkts);
	printk("Maximum Tx Chained Watermark: %lu\n",
	       (unsigned long)high_tx_chained_watermark);

	/* Clear out our counters */
	total_hotcache_packets = total_hotcache_hits = 0;
	total_rx_chained_pkts = total_tx_chained_pkts = 0;
	high_rx_chained_watermark = high_tx_chained_watermark = 0;

	if (hot_cache == NULL)
		return;

	printk("==================================\n");
	printk("Dumping Hot Cache Table\n");

	/* Find and clear the hot cache entry */
	for (i = 0; i < MAX_HOT_CACHE_NUM_IFS; i++) {
		for (j = 0; j < MAX_HOT_CACHE_ENTRIES; j++) {
			if ((hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[0] == 0) &&
				(hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[1] == 0) &&
				(hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[2] == 0) &&
				(hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[3] == 0) &&
				(hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[4] == 0) &&
				(hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[5] == 0)) {
				continue;
			}

			printk("if:%02d bucket:%02d  mac:%02x:%02x:%02x:%02x:%02x:%02x "
				"Chng:%10u Upd:%10u Cmp:%10u\n", i, j,
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[0],
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[1],
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[2],
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[3],
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[4],
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].mac[5],
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].update_changed_counter,
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].update_counter,
				hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].compare_counter);

			/* Flush the counters */
			hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].update_changed_counter = 0;
			hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].update_counter = 0;
			hot_cache[(i * MAX_HOT_CACHE_ENTRIES) + j].compare_counter = 0;
		}
	}

}
EXPORT_SYMBOL(wlerpktc_cache_print);

#if defined(WLEROUTER_AS_MODULE)
/* Copy of bcmutils functions to avoid linking with shared lib
 */

/* Returns TRUE and DSCP if IP header found, FALSE otherwise.
 */
bool BCMFASTPATH
pktgetdscp(uint8 *pktdata, uint pktlen, uint8 *dscp)
{
	struct ether_header *eh;
	struct ethervlan_header *evh;
	uint8 *ip_body;
	bool rc = FALSE;

	/* minimum length is ether header and IP header */
	if (pktlen < sizeof(struct ether_header) + IPV4_MIN_HEADER_LEN)
		return FALSE;

	eh = (struct ether_header *) pktdata;

	if (eh->ether_type == HTON16(ETHER_TYPE_IP)) {
		ip_body = pktdata + sizeof(struct ether_header);
		*dscp = IP_DSCP46(ip_body);
		rc = TRUE;
	}
	else if (eh->ether_type == HTON16(ETHER_TYPE_8021Q)) {
		evh = (struct ethervlan_header *)eh;

		/* minimum length is ethervlan header and IP header */
		if (pktlen >= sizeof(struct ethervlan_header) + IPV4_MIN_HEADER_LEN &&
			evh->ether_type == HTON16(ETHER_TYPE_IP)) {
			ip_body = pktdata + sizeof(struct ethervlan_header);
			*dscp = IP_DSCP46(ip_body);
			rc = TRUE;
		}
	}

	return rc;
}
/* Takes an Ethernet frame and sets out-of-bound PKTPRIO.
 * Also updates the inplace vlan tag if requested.
 * For debugging, it returns an indication of what it did.
 */
uint BCMFASTPATH
pktsetprio(void *pkt, bool update_vtag)
{
	struct ether_header *eh;
	struct ethervlan_header *evh;
	uint8 *pktdata;
	int priority = 0;
	int rc = 0;

	pktdata = (uint8 *)PKTDATA(OSH_NULL, pkt);
	ASSERT(ISALIGNED((uintptr)pktdata, sizeof(uint16)));

	eh = (struct ether_header *) pktdata;

	if (eh->ether_type == hton16(ETHER_TYPE_8021Q)) {
		uint16 vlan_tag;
		int vlan_prio, dscp_prio = 0;

		evh = (struct ethervlan_header *)pktdata;

		vlan_tag = ntoh16(evh->vlan_tag);
		vlan_prio = (int) (vlan_tag >> VLAN_PRI_SHIFT) & VLAN_PRI_MASK;

		if ((evh->ether_type == hton16(ETHER_TYPE_IP)) ||
			(evh->ether_type == hton16(ETHER_TYPE_IPV6))) {
			uint8 *ip_body = pktdata + sizeof(struct ethervlan_header);
			uint8 tos_tc = IP_TOS46(ip_body);
			dscp_prio = (int)(tos_tc >> IPV4_TOS_PREC_SHIFT);
#if defined(MULTIAP)
		} else if (evh->ether_type == hton16(ETHER_TYPE_1905_1)) {
			vlan_prio = vlan_prio ? vlan_prio : PRIO_8021D_VI;
#endif /* MULTIAP */
		}

		/* DSCP priority gets precedence over 802.1P (vlan tag) */
		if (dscp_prio != 0) {
			priority = dscp_prio;
			rc |= PKTPRIO_VDSCP;
		} else {
			priority = vlan_prio;
			rc |= PKTPRIO_VLAN;
		}
		/*
		 * If the DSCP priority is not the same as the VLAN priority,
		 * then overwrite the priority field in the vlan tag, with the
		 * DSCP priority value. This is required for Linux APs because
		 * the VLAN driver on Linux, overwrites the skb->priority field
		 * with the priority value in the vlan tag
		 */
		if (update_vtag && (priority != vlan_prio)) {
			vlan_tag &= ~(VLAN_PRI_MASK << VLAN_PRI_SHIFT);
			vlan_tag |= (uint16)priority << VLAN_PRI_SHIFT;
			evh->vlan_tag = hton16(vlan_tag);
			rc |= PKTPRIO_UPD;
		}
#if defined(EAPOL_PKT_PRIO) || defined(DHD_LOSSLESS_ROAMING)
	} else if (eh->ether_type == hton16(ETHER_TYPE_802_1X)) {
		priority = PRIO_8021D_NC;
		rc = PKTPRIO_DSCP;
#endif /* EAPOL_PKT_PRIO || DHD_LOSSLESS_ROAMING */
	} else if (eh->ether_type == hton16(ETHER_TYPE_89_0D)) {
		/* Bump up the priority for TDLS frames */
		priority = PRIO_8021D_VI;
		rc = PKTPRIO_DSCP;
	} else if ((eh->ether_type == hton16(ETHER_TYPE_IP)) ||
		(eh->ether_type == hton16(ETHER_TYPE_IPV6))) {
		uint8 *ip_body = pktdata + sizeof(struct ether_header);
		uint8 tos_tc = IP_TOS46(ip_body);
		uint8 dscp = tos_tc >> IPV4_TOS_DSCP_SHIFT;
		switch (dscp) {
		case DSCP_EF:
			priority = PRIO_8021D_VO;
			break;
		case DSCP_AF31:
		case DSCP_AF32:
		case DSCP_AF33:
			priority = PRIO_8021D_CL;
			break;
		case DSCP_AF21:
		case DSCP_AF22:
		case DSCP_AF23:
		case DSCP_AF11:
		case DSCP_AF12:
		case DSCP_AF13:
			priority = PRIO_8021D_EE;
			break;
		default:
#if !(defined(CUSTOM_DSCP_TO_PRIO_MAPPING) || defined(CONFIG_BCM_DPI_WLAN_QOS))
			priority = (int)(tos_tc >> IPV4_TOS_PREC_SHIFT);
#else
#if defined(CONFIG_BCM_DPI_WLAN_QOS)
				priority = (int)dscp2dpipriomap[((tos_tc >> IPV4_TOS_DSCP_SHIFT)
					& CUST_IPV4_TOS_PREC_MASK)];
#else
			if (dhd_dscpmap_enable) {
				priority = (int)dscp2priomap[((tos_tc >> IPV4_TOS_DSCP_SHIFT)
					& CUST_IPV4_TOS_PREC_MASK)];
			}
			else {
				priority = (int)(tos_tc >> IPV4_TOS_PREC_SHIFT);
			}
#endif /* CONFIG_BCM_DPI_WLAN_QOS */
#endif /* CUSTOM_DSCP_TO_PRIO_MAPPING || CONFIG_BCM_DPI_WLAN_QOS */
			break;
		}

		rc |= PKTPRIO_DSCP;
#if defined(MULTIAP)
	} else if (eh->ether_type == hton16(ETHER_TYPE_1905_1)) {
		priority = PRIO_8021D_VI;
#endif /* MULTIAP */
	}

	ASSERT(priority >= 0 && priority <= MAXPRIO);
	PKTSETPRIO(pkt, priority);
	return (rc | priority);
}
#endif /* WLEROUTER_AS_MODULE */
#endif /* CMWIFI && EROUTER */
