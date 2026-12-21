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
 * $Id: wl_erouter_pktc.h 835944 2024-02-01 00:00:39Z $
 */

#if defined(CMWIFI) && defined(CMWIFI_EROUTER)
#if !defined(PKTC_TAG_IN_SKB_CB)

typedef struct hot_cache_t {
	uint8   mac[ETH_ADR_LEN];	/* Dest mac addr */
	uint16  PAD;                    /* To round size to 8 bytes */
	uint32  update_counter;         /* keep track of number of updates */
	uint32  update_changed_counter; /* keep track of number of updates */
	uint32  compare_counter;        /* keep track of number of compares */
} hot_cache_t;

/*
 * Chaining descriptors.  This will allow us to handle an array of chains based
 * on different DA's or ones chainable in the hotcache.  This will allow us to
 * chain up a variety of different unique tuples if they all come in mixed order
 * so we are able to chain up a good deal of packets per DQM processing path.
 */
typedef struct pktc_chain {
	void		*chain_head;		/* chain head */
	void		*chain_tail;		/* chain tail */
	uint8		*h_da;			/* pointer to da of chain head */
	uint8		*h_sa;			/* pointer to sa of chain head */
	uint8		h_prio;			/* prio of chain head */
	uint8		chainable;		/* chainable status */
	uint32		total_pkts_chained;	/* total packets chained */
	uint64		total_bytes_chained;	/* total bytes chained */
	uint32		mac_id;			/* store off the macId for this chain */
						/* the dest if will be */
						/* the same for the entire chain */
	uint32		sub_idx;		/* wifi virtual interface index */
} pktc_chain_t;

/* Use 8 bytes of skb tstamp field to store below info */
struct chain_node {
	struct sk_buff	*link;
	unsigned int	flags:3, pkts:9, bytes:20;
};
#define CHAIN_NODE(skb)((struct chain_node*)(&(((struct sk_buff*)skb)->tstamp)))

#define SKIPCT		(1 << 1)
#define CHAINED		(1 << 2)
#define PKTSETSKIPCT(osh, skb)	(PKTCFLAGS(skb) |= SKIPCT)
#define PKTCLRSKIPCT(osh, skb)	(PKTCFLAGS(skb) &= (~SKIPCT))
#define PKTSKIPCT(osh, skb)		(PKTCFLAGS(skb) & SKIPCT)
#define PKTSETCHAINED(osh, skb)	(PKTCFLAGS(skb) |= CHAINED)
#define PKTCLRCHAINED(osh, skb)	(PKTCFLAGS(skb) &= (~CHAINED))
#define PKTISCHAINED(skb)		(PKTCFLAGS(skb) & CHAINED)

#define PKTCSETATTR(s, f, p, b)	({CHAIN_NODE(s)->flags = (f); \
							CHAIN_NODE(s)->pkts = (p); \
							CHAIN_NODE(s)->bytes = (b);})

#define PKTCCLRATTR(s)		({CHAIN_NODE(s)->flags = CHAIN_NODE(s)->pkts = \
	                         CHAIN_NODE(s)->bytes = 0;})

#define PKTCGETATTR(s)		(CHAIN_NODE(s)->flags << 29 | \
							CHAIN_NODE(s)->pkts << 20 | \
							CHAIN_NODE(s)->bytes)

#define PKTCCNT(skb)		(CHAIN_NODE(skb)->pkts)
#define PKTCLEN(skb)		(CHAIN_NODE(skb)->bytes)
#define PKTCGETFLAGS(skb)	(CHAIN_NODE(skb)->flags)
#define PKTCSETFLAGS(skb, f)	(CHAIN_NODE(skb)->flags = (f))
#define PKTCCLRFLAGS(skb)	(CHAIN_NODE(skb)->flags = 0)
#define PKTCFLAGS(skb)		(CHAIN_NODE(skb)->flags)
#define PKTCSETCNT(skb, c)	(CHAIN_NODE(skb)->pkts = (c))
#define PKTCINCRCNT(skb)	(CHAIN_NODE(skb)->pkts++)
#define PKTCADDCNT(skb, c)	(CHAIN_NODE(skb)->pkts += (c))
#define PKTCSETLEN(skb, l)	(CHAIN_NODE(skb)->bytes = (l))
#define PKTCADDLEN(skb, l)	(CHAIN_NODE(skb)->bytes += (l))
#define PKTCSETFLAG(skb, fb)	(CHAIN_NODE(skb)->flags |= (fb))
#define PKTCCLRFLAG(skb, fb)	(CHAIN_NODE(skb)->flags &= ~(fb))
#define PKTCLINK(skb)		(CHAIN_NODE(skb)->link)
#define PKTSETCLINK(skb, x)	(CHAIN_NODE(skb)->link = (struct sk_buff*)(x))

#define FOREACH_CHAINED_PKT(skb, nskb) \
	for (; (skb) != NULL; (skb) = (nskb)) \
		if ((nskb) = (PKTISCHAINED(skb) ? PKTCLINK(skb) : NULL), \
		    PKTSETCLINK((skb), NULL), 1)
#define PKTCFREE		PKTFREE

#define PKTCENQTAIL(h, t, p) \
do { \
	if ((t) == NULL) { \
		(h) = (t) = (p); \
	} else { \
		PKTSETCLINK((t), (p)); \
		(t) = (p); \
	} \
} while (0)

#define HOT_CACHE_NUM_WAYS		2
#define	HOT_CACHE_ENTRIES		16
#define MAX_HOT_CACHE_ENTRIES		(HOT_CACHE_ENTRIES * HOT_CACHE_NUM_WAYS)
#define MAX_HOT_CACHE_NUM_IFS		16
#define INVALID_HASH_BUCKET		((int)-1)
#define WLER_MAX_CHAINED_PKTS		16

/*
 * Number of different endpoints to process in one pass through a DQM
 * This is the maximum number of chains lists we support
 */
#define MAX_NUM_CHAIN_LISTS			MAX_HOT_CACHE_ENTRIES

/*
 * Zero will be a total match, the higher the value the less of a match.  If
 * anything does not match we are simply greater than 0.
 */
#define PKTCHN_MAC_COMPARE(a, b)       ((((uint8 *)(a))[0] ^ ((uint8 *)(b))[0]) | \
					(((uint8 *)(a))[1] ^ ((uint8 *)(b))[1]) | \
					(((uint8 *)(a))[2] ^ ((uint8 *)(b))[2]) | \
					(((uint8 *)(a))[3] ^ ((uint8 *)(b))[3]) | \
					(((uint8 *)(a))[4] ^ ((uint8 *)(b))[4]) | \
					(((uint8 *)(a))[5] ^ ((uint8 *)(b))[5]))

/* Goto an entry in our hot cache based on our interface and hash provided */
#define	PKTCHN_HOT_CACHE_ENTRY(iface, hash)	\
	(hot_cache[(((iface) & \
		(MAX_HOT_CACHE_NUM_IFS - 1)) * MAX_HOT_CACHE_ENTRIES) \
			+ (hash)])

/*
 * Perform hash on our dest mac, using last 3 bytes of the
 * MAC ADDR to hash on
 */
#define PKTCHN_HOT_CACHE_HASH(dmac)  ((((uint8 *)dmac)[3] ^ \
		((uint8 *)dmac)[4] ^ ((uint8 *)dmac)[5]) & \
		(HOT_CACHE_ENTRIES - 1))

/*
 * Check to see if our dest mac on this interface matches a entry in our hot
 * cache.
 */
#define PKTCHN_HOT_CACHE_HASH_CMP(iface, hash, dmac) \
	PKTCHN_MAC_COMPARE(PKTCHN_HOT_CACHE_ENTRY(iface, hash).mac, (dmac))

/* Add a new dest mac on this interface into our hot cache */
#define	PKTCHN_HOT_CACHE_HASH_UPDATE(iface, hash, dmac) \
	memcpy(PKTCHN_HOT_CACHE_ENTRY(iface, hash).mac, \
	(uint8 *)(dmac), ETH_ADR_LEN)

#endif /* !PKTC_TAG_IN_SKB_CB */

#ifdef BCMDONGLEHOST
#define wlerpktc_cache_add			dhderpktc_cache_add
#define wlerpktc_cache_compare			dhderpktc_cache_compare
#define wlerpktc_cache_delete			dhderpktc_cache_delete
#define wlerpktc_cache_print			dhderpktc_cache_print
#define wlerpktc_cache_update			dhderpktc_cache_update
#define wlerpktc_chain_pkts			dhderpktc_chain_pkts
#define wlerpktc_chain_toggle			dhderpktc_chain_toggle
#define wlerpktc_fini				dhderpktc_fini
#define wlerpktc_get_bucket			dhderpktc_get_bucket
#define wlerpktc_init				dhderpktc_init
#define wlerpktc_is_chainable			dhderpktc_is_chainable
#define wlerpktc_print				dhderpktc_print
#define wlerpktc_rx_counter			dhderpktc_rx_counter
#define wlerpktc_tx_counter			dhderpktc_tx_counter
#define wlerpktc_wifi_cache_compare_update	dhderpktc_wifi_cache_compare_update
#define wlerpktc_zero_chain			dhderpktc_zero_chain
#endif /* BCMDONGLEHOST */

void	wlerpktc_init(void);
void    wlerpktc_fini(void);
bool	wlerpktc_is_chainable(u8 *pkt, u32 iface);
int	wlerpktc_get_bucket(int hash, u8 *pkt, u32 iface);
int	wlerpktc_zero_chain(u8 *pkt);
int	wlerpktc_print(u8 *head_pkt);
void	wlerpktc_tx_counter(u32 pkt_cnt);
void	wlerpktc_rx_counter(u32 pkt_cnt);
int	wlerpktc_chain_pkts(u8 *pkt_head, u8 *pkt_tail, u8 *pkt, u32 iface);
int	wlerpktc_cache_compare(u8 *mac, u32 iface);
int	wlerpktc_cache_update(int hash, u8 *mac, u32 iface);
void	wlerpktc_cache_delete(u8 *mac);
void	wlerpktc_chain_toggle(void);
void	wlerpktc_cache_print(void);

#endif /* defined(CMWIFI) && defined(CMWIFI_EROUTER) */
