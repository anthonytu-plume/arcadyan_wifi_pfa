/*
<:copyright-BRCM:2023:DUAL/GPL:standard

   Copyright (c) 2023 Broadcom
   All Rights Reserved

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

/*
 *******************************************************************************
 * File Name : fpi_blog.c
 *
 *******************************************************************************
 */

#include <linux/version.h>
#include <linux/module.h>
#include <linux/vmalloc.h>
#include <linux/netdevice.h>
#include <linux/jiffies.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/blog.h>
#include <linux/bcm_skb_defines.h>
#include <linux/bcm_netdev_path.h>
#include <linux/bcm_log_mod.h>
#include <linux/bcm_log.h>

#include "fpi.h"
#include "idx_pool_util.h"
#include "bcm_OS_Deps.h"

#if LINUX_VERSION_CODE < KERNEL_VERSION(5,17,0)
#define pde_data PDE_DATA
#endif


/* debug use! create debug proc file for testing eviction event */
/* #define CC_FPI_BLOG_DEBUG_EVICT	1 */

#define FPI_BLOG_FLOW_MAX	FPI_MAX_FLOWS
#define FPI_BLOG_DEL_INACTIVE	10
#define FPI_BLOG_TIMER_INTERVAL	msecs_to_jiffies(10 * 1000)

typedef struct {
	fpi_flow_handle_t handle;
	fpi_stat_t stat;
	int inactive_cnt;	/* to track if the entry is used */
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	blog_score_info_t score_info;
	void *score_owner;
	/* Flow context cached at flow-add for SCORE monitor registration. */
	struct {
		struct net_device *tx_dev;	/* egress TX net device */
		struct net_device *rx_dev_p;	/* ingress RX net device */
		uint32_t           queue_id;	/* SW egress queue priority */
		BlogInfo_t         tx_info;	/* TX phy type + channel */
		uint8_t            wan_flow;	/* WAN channel (GPON/EPON only) */
		uint8_t            dpi_queue;	/* DPI queue id */
		uint8_t            nf_dir;	/* CT direction: 0=orig, 1=reply */
	} score_ctx;
#endif
} fpi_blog_entry_t;

typedef struct {
	bool enable;
	atomic_t num_flow;
	IdxPool_t idx_pool;
	fpi_blog_entry_t *table_p;
	struct timer_list timer;
	struct notifier_block netdev_notifier;
} fpi_blog_db_t;

static fpi_blog_db_t fpi_blog_db;

#if defined(CONFIG_SMP) || defined(CONFIG_PREEMPT)
DEFINE_SPINLOCK(FPI_BLOG_LOCK_BH);
#define FPI_BLOG_LOCK_BH()	spin_lock_bh(&FPI_BLOG_LOCK_BH)
#define FPI_BLOG_UNLOCK_BH()	spin_unlock_bh(&FPI_BLOG_LOCK_BH)
#else
#define FPI_BLOG_LOCK_BH()	do {} while (0)
#define FPI_BLOG_UNLOCK_BH()	do {} while (0)
#endif

#define FPI_BLOG_DEBUG(args...)	BCM_LOG_DEBUG(BCM_LOG_ID_FPI, ##args)
#define FPI_BLOG_INFO(args...)	BCM_LOG_INFO(BCM_LOG_ID_FPI, ##args)
#define FPI_BLOG_WARN(args...)	BCM_LOG_NOTICE(BCM_LOG_ID_FPI, ##args)
#define FPI_BLOG_ERR(args...)	BCM_LOG_ERROR(BCM_LOG_ID_FPI, ##args)

static char *_fpi_blog_err_msg(int rc)
{
	switch (rc) {
	case 0:
		return "OK";
	case fpi_err_outresrc:
		return "out of resource";
	case fpi_err_dupl:
		return "duplicate entry";
	case fpi_err_reject:
		return "hash collision occurs";
	case fpi_err_invalid:
		return "invalid parameter";
	case fpi_err_notfound:
		return "entry not found";
	case fpi_err_wlnotfound:
		return "wireless client info not found";
	case fpi_err_perm:
		return "HW accelerator is not ready";
	case fpi_err_fault:
		return "IO fault";
	case fpi_err_nomem:
		return "no memory";
	case fpi_err_nodev:
		return "no such device";
	default:
		return "unknown errno";
	}
}

/* return index (>= 0) when succeeds, -1 when fails. */
static int fpi_blog_entry_add(fpi_flow_handle_t handle, Blog_t *blog_p,
			      void *score_owner)
{
	int index;
	fpi_blog_entry_t *fpi_blog_entry_p;

	index = idx_pool_get_index(&fpi_blog_db.idx_pool);
	if (index < 0)
		return -EINVAL;

	fpi_blog_entry_p = &fpi_blog_db.table_p[index];
	memset(fpi_blog_entry_p, 0x0, sizeof(fpi_blog_entry_t));
	fpi_blog_entry_p->handle = handle;
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	fpi_blog_entry_p->score_owner = score_owner;
	if (blog_p != NULL) {
		/* Cache TX flow context for QSTAT monitor registration. */
		fpi_blog_entry_p->score_ctx.tx_dev   = BLOG_TX_DEV_P(blog_p);
		fpi_blog_entry_p->score_ctx.rx_dev_p = BLOG_RX_DEV_P(blog_p);
		fpi_blog_entry_p->score_ctx.queue_id = blog_bcmmark_get_q_prio(blog_p);
		memcpy(&fpi_blog_entry_p->score_ctx.tx_info, &blog_p->tx.info,
		       sizeof(fpi_blog_entry_p->score_ctx.tx_info));
		fpi_blog_entry_p->score_ctx.wan_flow =
			((blog_p->tx.info.phyHdrType == BLOG_GPONPHY) ||
			 (blog_p->tx.info.phyHdrType == BLOG_EPONPHY))
				? blog_p->tx.info.channel : 0;
		fpi_blog_entry_p->score_ctx.dpi_queue = blog_p->dpi_queue;
		fpi_blog_entry_p->score_ctx.nf_dir    =
			blog_p->nxe[BLOG_NXE_CT].flags.dir;

		if (blog_p->score_info.score_key.idx != 0)
			fpi_blog_entry_p->score_info = blog_p->score_info;
	}
#endif
	atomic_inc(&fpi_blog_db.num_flow);

	return index;
}

#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
/* Notify SCORE of flow delete; caller must hold FPI_BLOG_LOCK_BH. */
static void _fpi_blog_score_flow_delete(fpi_blog_entry_t *entry_p)
{
	blog_score_flow_info_t info;

	if (!entry_p->score_info.score_key.idx)
		return; /* not SCORE-monitored; nothing to release */

	memset(&info, 0, sizeof(info));
	info.cmd               = BLOG_SCORE_FLOW_DELETE;
	info.score_key         = entry_p->score_info.score_key;
	info.score_dcp_bitmask = entry_p->score_info.score_dcp_bitmask;
	info.ct                = entry_p->score_owner;

	if (blog_score_flow_notify_cb)
		blog_score_flow_notify_cb(&info);

	/* Clear key to prevent a double-free (e.g. a concurrent walker). */
	entry_p->score_info.score_key.key = 0;
}
#endif /* CONFIG_BCM_SCORE */

/* 0 when succeeds.  < 0 when fails */
static int fpi_blog_entry_refresh(int index)
{
	fpi_blog_entry_t *fpi_blog_entry_p = &fpi_blog_db.table_p[index];
	fpi_stat_t curr_stat;
	int rc;

	rc = fpi_get_stat(fpi_blog_entry_p->handle, &curr_stat);
	if (rc)
		return rc;

	if (fpi_blog_entry_p->stat.pkt != curr_stat.pkt) {
		/* it's active, so reset inactive_cnt */
		fpi_blog_entry_p->inactive_cnt = 0;
		fpi_blog_entry_p->stat.pkt = curr_stat.pkt;
		fpi_blog_entry_p->stat.byte = curr_stat.byte;
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
		/* while HW traffic is active, keep the score_owner
		 * handle alive via Blog. */
		if (fpi_blog_entry_p->score_owner != NULL)
			blog_fpi_owner_keepalive(fpi_blog_entry_p->score_owner);
#endif
	} else if (++fpi_blog_entry_p->inactive_cnt >= FPI_BLOG_DEL_INACTIVE) {
		/* entry has been inactive for a while, delete it */
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
		_fpi_blog_score_flow_delete(fpi_blog_entry_p);
#endif
		fpi_delete_flow_by_handle(fpi_blog_entry_p->handle);
		FPI_BLOG_INFO("%d:flow with handle#%x is deleted\n",
			__LINE__, fpi_blog_entry_p->handle);
		memset(fpi_blog_entry_p, 0x0, sizeof(fpi_blog_entry_t));
		idx_pool_return_index(&fpi_blog_db.idx_pool, index);
		atomic_dec(&fpi_blog_db.num_flow);
	}
	return 0;
}

/* a simple timer task should be able to handle it. will see if it needs
 * to use worker thread */
static void fpi_blog_timer_callback(struct timer_list *timer_p)
{
	uint32_t index;
	int rc;

	FPI_BLOG_LOCK_BH();

	if (atomic_read(&fpi_blog_db.num_flow) == 0)
		goto reschedule_timer;

	rc = idx_pool_first_in_use(&fpi_blog_db.idx_pool, &index);
	if (rc != 0)
		goto reschedule_timer;

	do {
		fpi_blog_entry_refresh(index);
	} while (idx_pool_next_in_use(&fpi_blog_db.idx_pool, index,
				      &index) == 0);

reschedule_timer:

	FPI_BLOG_UNLOCK_BH();
	mod_timer(&fpi_blog_db.timer, jiffies + FPI_BLOG_TIMER_INTERVAL);

	return;
}

static void fpi_blog_table_flush(void)
{
	uint32_t index;
	fpi_blog_entry_t *fpi_blog_entry_p;
	int rc;

	FPI_BLOG_LOCK_BH();

	rc = idx_pool_first_in_use(&fpi_blog_db.idx_pool, &index);
	if (rc < 0)
		goto done_flush;

	do {
		fpi_blog_entry_p = &fpi_blog_db.table_p[index];
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
		_fpi_blog_score_flow_delete(fpi_blog_entry_p);
#endif
		fpi_delete_flow_by_handle(fpi_blog_entry_p->handle);
		FPI_BLOG_INFO("%d:flow with handle#%x is deleted\n", __LINE__,
			fpi_blog_entry_p->handle);
		memset(fpi_blog_entry_p, 0, sizeof(fpi_blog_entry_t));
		idx_pool_return_index(&fpi_blog_db.idx_pool, index);
		atomic_dec(&fpi_blog_db.num_flow);
	} while (idx_pool_next_in_use(&fpi_blog_db.idx_pool, index,
				      &index) == 0);

done_flush:

	FPI_BLOG_UNLOCK_BH();

	if (atomic_read(&fpi_blog_db.num_flow) != 0)
		FPI_BLOG_WARN("%d:flush isn't complete with %d entry left\n",
			__LINE__, atomic_read(&fpi_blog_db.num_flow));
	else
		FPI_BLOG_INFO("%d:successfully flush the table\n", __LINE__);

	return;
}

/* return the number of VLAN tag.  -1, if error. */
static int _fpi_blog_common_parsing(char *hdr_p, BlogHeader_t *bHdr_p,
				    BlogFcArgs_t *args, Blog_t *blog_p)
{
	BlogTuple_t *rx4_p;
	BlogTupleV6_t *rx6_p;
	uint32_t h_proto;
	uint16_t *ul_p;
	BlogIpv4Hdr_t *ip_p;
	BlogIpv6Hdr_t *ip6_p;
	int i, vtag_num = 0;


	bHdr_p->length = 0;
	bHdr_p->count = 0;
	bHdr_p->info.bmap.VLAN_8021Q = 0;

	switch (args->h_proto) {
	case TYPE_ETH:
		break;
	case TYPE_IP:
		if ((*hdr_p & 0xF0) == 0x40)
			h_proto = htons(BLOG_ETH_P_IPV4);
		else
			h_proto = htons(BLOG_ETH_P_IPV6);
		goto parse_l3;
	default:
		return -1;
	}

	/* Parser Start.  L2/ETH header */
	/* we only copy the MAC addresses but not EthType */
	bHdr_p->info.hdrs |= (1U << ETH_802x);
	bHdr_p->encap[bHdr_p->count++] = ETH_802x;
	memcpy(&bHdr_p->l2hdr[bHdr_p->length], hdr_p,
	       (BLOG_ETH_ADDR_LEN * 2 + BLOG_ETH_TYPE_LEN));
	bHdr_p->length += BLOG_ETH_ADDR_LEN * 2 + BLOG_ETH_TYPE_LEN;
	hdr_p += BLOG_ETH_ADDR_LEN * 2;
	h_proto = *((uint16_t *)hdr_p);
	hdr_p += BLOG_ETH_TYPE_LEN;

	/* learn VLAN tags. we only support 1 tag */
	switch (h_proto) {
	case htons(BLOG_ETH_P_8021Q):
	case htons(BLOG_ETH_P_8021AD):
	case htons(BLOG_ETH_QINQ1):
	case htons(BLOG_ETH_QINQ2):
		bHdr_p->vlan_8021ad = bHdr_p->info.bmap.VLAN_8021Q;
		bHdr_p->info.hdrs |= (1U << VLAN_8021Q);
		bHdr_p->encap[bHdr_p->count++] = VLAN_8021Q;

		memcpy(&bHdr_p->l2hdr[bHdr_p->length], hdr_p,
		       BLOG_VLAN_HDR_LEN);
		bHdr_p->length += BLOG_VLAN_HDR_LEN;

		vtag_num = 1;

		blog_p->vtag[0] = blog_read32_align16((uint16_t *)hdr_p);
		h_proto = *((uint16_t *)hdr_p + 1);
		hdr_p += BLOG_VLAN_HDR_LEN;
		break;

	case htons(BLOG_ETH_P_IPV4):
	case htons(BLOG_ETH_P_IPV6):
		break;

	default:
		return -1;
	};

parse_l3:
	/* parse L3 */
	switch (h_proto) {
	case htons(BLOG_ETH_P_IPV4):
		rx4_p = &bHdr_p->tuple;
		ip_p = (BlogIpv4Hdr_t *)hdr_p;

		/* do not handle IPv4 with option */
		if (unlikely(*(uint8_t *)ip_p != 0x45))
			return -1;

		bHdr_p->info.bmap.PLD_IPv4 = 1;
		rx4_p->daddr = blog_read32_align16((uint16_t *)&ip_p->dAddr);
		rx4_p->saddr = blog_read32_align16((uint16_t *)&ip_p->sAddr);
		ul_p = (uint16_t *)(hdr_p + BLOG_IPV4_HDR_LEN);
		rx4_p->ports = blog_read32_align16(ul_p);
		rx4_p->tos = ip_p->tos;
		blog_p->key.protocol = ip_p->proto;
		break;

	case htons(BLOG_ETH_P_IPV6):
		rx4_p = &bHdr_p->tuple;
		rx6_p = &blog_p->tupleV6;
		ip6_p = (BlogIpv6Hdr_t *)hdr_p;

		bHdr_p->info.bmap.PLD_IPv6 = 1;
		rx6_p->word0 = blog_read32_align16((uint16_t *)ip6_p);

		for (i = 0; i < 4; i++) {
			rx6_p->saddr.p32[i] = blog_read32_align16(
				(uint16_t *)&ip6_p->sAddr.u32[i]);
			rx6_p->daddr.p32[i] = blog_read32_align16(
				(uint16_t *)&ip6_p->dAddr.u32[i]);
		}

		/* we don't support multicast IPv6 */
		if (rx6_p->daddr.p8[0] == 0xFF)
			return -1;

		blog_p->key.protocol = ip6_p->nextHdr;
		ul_p = (uint16_t *)((BlogIpv6Hdr_t *)ip6_p + 1);
		rx6_p->ports = blog_read32_align16(ul_p);

		/* even though rx4_p is used for IPv4 header, but purposely
		 * use it to simplify the logic for later TOS-mangle check */
		rx4_p->tos = PKT_IPV6_GET_TOS_WORD(rx6_p->word0);
		break;

	default:
		/* will only get here if there is one VLAN Tag,
		 * and the inside the VLAN, packet is not IPV4 nor IPV6 */
		return -1;
	};

	return vtag_num;
}


static BlogAction_t fpi_blog_receive(FkBuff_t *fkb_p, void *dev_p,
				     BlogFcArgs_t *args)
{
	Blog_t *blog_p;
	char *hdr_p;
	BlogHeader_t *bHdr_p;
	BlogHash_t blogKey;
	int vtag_num;

	if (fpi_blog_db.enable == false) {
		if (unlikely(_IS_BPTR_(fkb_p->blog_p)))
			WARN_ON(fkb_p->blog_p != NULL);

		return PKT_NORM;
	}

	FPI_BLOG_LOCK_BH();

	/* the following is a simplified parser */
	blog_p = blog_fkb(fkb_p);
	if (unlikely(blog_p == NULL))
		goto pkt_norm_return;

	hdr_p = fkb_p->data;
	bHdr_p = &blog_p->rx;
	blogKey.match = args->key_match;

	if (blogKey.l1_tuple.phyType == BLOG_ENETPHY)
		bHdr_p->info.bmap.BCM_SWC = 1;
	else if ((blogKey.l1_tuple.phyType == BLOG_SPU_DS) ||
			(blogKey.l1_tuple.phyType == BLOG_SPU_US) ||
			(blogKey.l1_tuple.phyType == BLOG_WLANPHY)) {
		/* SPU and WLAN interfaces are allowed; No action */
	} else	/* Unsupported Interfaces; return packet normal */
		goto blog_norm_return;

	bHdr_p->info.channel = blogKey.l1_tuple.channel;
	bHdr_p->info.phyHdr = blogKey.l1_tuple.phy;

	/* for Mcast or Bcast, we always return */
	if (args->h_proto == TYPE_ETH &&
			(((BlogEthHdr_t *)hdr_p)->macDa.u8[0] & 0x1))
		goto blog_norm_return;

	vtag_num = _fpi_blog_common_parsing(hdr_p, bHdr_p, args, blog_p);
	if (vtag_num < 0)
		goto blog_norm_return;
	blog_p->vtag_num = vtag_num;
	blog_p->eth_type = ((BlogEthHdr_t *)
			    (hdr_p + vtag_num * BLOG_VLAN_HDR_LEN))->ethType;

	FPI_BLOG_UNLOCK_BH();
	return PKT_BLOG;

blog_norm_return:

	fkb_release_blog(fkb_p);

pkt_norm_return:

	fkb_p->blog_p = NULL;
	FPI_BLOG_UNLOCK_BH();
	return PKT_NORM;
}

static BlogAction_t fpi_blog_transmit(struct sk_buff *skb_p, void *dev_p,
				      uint32_t h_proto, uint32_t key_match,
				      BlogFcArgs_t *args)
{
	Blog_t *blog_p;
	char *hdr_p;
	BlogHeader_t *tx_bHdr_p, *rx_bHdr_p;
	uint16_t rx_protocol, src_port, dst_port;
	uint32_t rx_vtag;
	BlogTupleV6_t rxTupleV6;
	fpi_flow_t new_flow;
	fpi_mode_t flow_mode;
	uint32_t esp_flow_type = ESP_IGNORE, esp_spi_key = 0;
	uint8_t is_ipv6 = 0, esp_spi_ctxt = 0;
	fpi_flow_handle_t new_handle;
	uint8_t packet_priority = 0, rx_phyHdrType, tx_phyHdrType;
	uint8_t egress_priority, wl_user_priority = 0, napt_enable = 0;
	uint32_t prepend_hdr;
	int rc, i, vtag_num;
	uint32_t src_ip[4], dst_ip[4];
	struct net_device *rx_dev_p;
	struct net_device *tx_dev_p;
	BlogHash_t txBlogKey;
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	void *score_owner;
#endif

	if (fpi_blog_db.enable == false)
		return PKT_NORM;

	/* quick sanity check */
	if ((skb_p == NULL) || (skb_p->blog_p == NULL) ||
		(h_proto != TYPE_ETH && h_proto != TYPE_IP))
		return PKT_NORM;

	blog_p = skb_p->blog_p;
	args->h_proto = h_proto;

	rx_dev_p = BLOG_RX_DEV_P(blog_p);
	tx_dev_p = BLOG_TX_DEV_P(blog_p);

	/* device check */
	if (rx_dev_p == NULL)
		return PKT_NORM;
	else {
		rx_phyHdrType = netdev_path_get_hw_port_type(rx_dev_p);
		if ((BLOG_GET_PHYTYPE(rx_phyHdrType) != BLOG_ENETPHY) &&
		    (BLOG_GET_PHYTYPE(rx_phyHdrType) != BLOG_WLANPHY) &&
		    (BLOG_GET_PHYTYPE(rx_phyHdrType) != BLOG_SPU_US) &&
		    (BLOG_GET_PHYTYPE(rx_phyHdrType) != BLOG_SPU_DS))
			return PKT_NORM;
	}

	if (tx_dev_p == NULL)
		return PKT_NORM;
	else {
		tx_phyHdrType = netdev_path_get_hw_port_type(tx_dev_p);
		if ((BLOG_GET_PHYTYPE(tx_phyHdrType) != BLOG_ENETPHY) &&
		    (BLOG_GET_PHYTYPE(tx_phyHdrType) != BLOG_WLANPHY) &&
		    (BLOG_GET_PHYTYPE(tx_phyHdrType) != BLOG_SPU_US) &&
		    (BLOG_GET_PHYTYPE(tx_phyHdrType) != BLOG_SPU_DS))
			return PKT_NORM;
	}

	FPI_BLOG_LOCK_BH();

	hdr_p = skb_p->data;
	rx_bHdr_p = &blog_p->rx;
	tx_bHdr_p = &blog_p->tx;

	if (!tx_bHdr_p->info.bmap.ESP) {
		tx_bHdr_p->word = 0; /* clear pktlen */
		tx_bHdr_p->word1 = 0; /* clear pktlen */
		/* Restore L1 PHY info and channel cleared above. */
		txBlogKey.match = key_match;
		tx_bHdr_p->info.channel    = txBlogKey.l1_tuple.channel;
		tx_bHdr_p->info.phyHdrType = BLOG_GET_PHYTYPE(tx_phyHdrType);
	}
	tx_bHdr_p->info.bmap.PLD_L2 = blog_p->rx.info.bmap.PLD_L2;

	blog_p->tupleV6.tunnel = 0; /* initialize tunnel bit */

	/* back up the followings, the common parsing function overwrites them.
	 * blog_p->key.protocol, blog_p->vtag[0], and blog_p->tupleV6 */
	rx_protocol = blog_p->key.protocol;
	rx_vtag = blog_p->vtag[0];
	memcpy(&rxTupleV6, &blog_p->tupleV6, sizeof(BlogTupleV6_t));

	/* parse the TX packet */
	vtag_num = _fpi_blog_common_parsing(hdr_p, tx_bHdr_p, args, blog_p);
	if (vtag_num < 0)
		goto skip_learning;
	blog_p->vtag_tx_num = vtag_num;

	/* decision making */
	rc = fpi_get_mode(&flow_mode);
	if (rc)
		goto skip_learning;

	/* adjust the mode. if h_proto is TYPE_IP, force it to L3L4 mode */
	if ((flow_mode != fpi_mode_l3l4) && h_proto == TYPE_IP)
		flow_mode = fpi_mode_l3l4;

	/* if rxHdr->DST_MAC passes AP_MAC check, force the mode to L3L4. */
	if ((flow_mode != fpi_mode_l3l4) &&
	    fpi_check_ap_mac(rx_bHdr_p->l2hdr))
		flow_mode = fpi_mode_l3l4;

	/* first, let's get the RX packet priority */
	if (rx_bHdr_p->info.bmap.PLD_IPv4 == 1)
		packet_priority = BLOG_IPTOS2DSCP(rx_bHdr_p->tuple.tos);
	else if (rx_bHdr_p->info.bmap.PLD_IPv6 == 1)
		packet_priority = BLOG_IPTOS2DSCP(
				PKT_IPV6_GET_TOS_WORD(rxTupleV6.word0));
	else if (rx_bHdr_p->info.bmap.VLAN_8021Q == 1)
		packet_priority = (ntohl(rx_vtag) >> 29) & 0x7;

	if (flow_mode == fpi_mode_l2) {
		/* creating a L2 flow */
		rc = fpi_init_l2_flow(&new_flow,
				(uint64_t)(uintptr_t)rx_dev_p,
				&rx_bHdr_p->l2hdr[BLOG_ETH_ADDR_LEN], /* src */
				&rx_bHdr_p->l2hdr[0], /* dst */
				ntohs(blog_p->eth_type), blog_p->vtag_num,
				packet_priority, 0, 0);
		if (rc)
			goto skip_learning;

		goto prepare_context;
	}

	/* now we check if L3L4 flow can be created */
	/* note: small assumption here, supposedly we need to check if
	 * DST MAC == AP MAC, but it is skipped. */

	/* it has to be either IPv4 or IPv6 */
	if ((rx_bHdr_p->info.bmap.PLD_IPv4 == 0) &&
	    (rx_bHdr_p->info.bmap.PLD_IPv6 == 0))
		goto skip_learning;

	/* We only support TCP/UDP and ESP (not ESPoUDP) in this sample
	 * application */
	if (((rx_protocol != blog_p->key.protocol) &&
			(tx_phyHdrType != BLOG_SPU_US)) ||
	    ((rx_protocol != BLOG_IPPROTO_UDP) &&
			(rx_protocol != BLOG_IPPROTO_TCP) &&
			(rx_protocol != BLOG_IPPROTO_ESP)))
		goto skip_learning;

	/* Skip learning for the following control packets.  They are usually
	 * handled by the host protocol stack and not accelerated.  Please note
	 * that customer might have different requirements, and they shall
	 * implement their own exception tables.  FPI_BLOG, the sample
	 * application, has to have the following exceptions implemented to
	 * satisfy and pass some certification testing.
	 */
	if (rx_bHdr_p->info.bmap.PLD_IPv4) {
		src_ip[0] = ntohl(rx_bHdr_p->tuple.saddr);
		dst_ip[0] = ntohl(rx_bHdr_p->tuple.daddr);
		src_port = ntohs(rx_bHdr_p->tuple.port.source);
		dst_port = ntohs(rx_bHdr_p->tuple.port.dest);
	} else { /* if (rx_bHdr_p->info.bmap.PLD_IPv6) */
		is_ipv6 = 1;
		for (i = 0; i < 4; i++) {
			src_ip[i] = ntohl(rxTupleV6.saddr.p32[i]);
			dst_ip[i] = ntohl(rxTupleV6.daddr.p32[i]);
		}
		src_port = ntohs(rxTupleV6.port.source);
		dst_port = ntohs(rxTupleV6.port.dest);
	}

	/* skip DHCP */
	if ((rx_protocol == BLOG_IPPROTO_UDP) &&
	    ((dst_port == 67) || (dst_port == 68) ||
	     (dst_port == 546) || (dst_port == 547)))
		goto skip_learning;

	/* skip DNS */
	if (((rx_protocol == BLOG_IPPROTO_UDP) ||
	     (rx_protocol == BLOG_IPPROTO_TCP)) &&
	    ((src_port == 53) || (dst_port == 53)))
		goto skip_learning;

	/* we can now create L3L4 Flow.  Fill in Key info. */

	if (tx_phyHdrType == BLOG_SPU_US) {
		if (args->esp_over_udp)
			esp_flow_type = ESP_US_UDP;
		else
			esp_flow_type = ESP_US;
		esp_spi_ctxt = htonl(args->esp_spi);
	}

	if (rx_phyHdrType == BLOG_SPU_US) {
		if (rx_protocol == BLOG_IPPROTO_ESP) {
			esp_flow_type = ESP_US_FWD;
			esp_spi_key = ntohl(rx_bHdr_p->tuple.esp_spi);
			src_port = 0;
			dst_port = 0;
		} else if (rx_protocol == BLOG_IPPROTO_UDP) {
			esp_flow_type = ESP_US_FWD_UDP;
			esp_spi_ctxt = htonl(args->esp_spi);
		}
	}

	if (tx_phyHdrType == BLOG_SPU_DS) {
		if (rx_protocol == BLOG_IPPROTO_ESP) {
			esp_flow_type = ESP_DS;
			esp_spi_key = ntohl(rx_bHdr_p->tuple.esp_spi);
			src_port = 0;
			dst_port = 0;
		} else {
			/* add the outer tunnel flow for ESP-UDP */
			esp_flow_type = ESP_DS_UDP;

			rc = fpi_init_l3l4_flow(&new_flow,
					(uint64_t)(uintptr_t)rx_dev_p,
					is_ipv6, src_ip, dst_ip, rx_protocol,
					src_port, dst_port, esp_flow_type,
				 	esp_spi_key, blog_p->vtag_num,
					packet_priority, 0, 0);
			if (rc)
				goto skip_learning;

			rc = fpi_set_flow_egress_info(&new_flow,
					(uint64_t)(uintptr_t)tx_dev_p,
					0, 0, 0);
			if (rc)
				goto skip_learning;

			rc = fpi_set_l3l4_flow_ipsec_esp_info(&new_flow,
					ntohl(args->esp_spi), NULL, NULL, 0, 0);
			if (rc)
				goto skip_learning;

			rc = fpi_add_flow(&new_flow, &new_handle);
			if (rc)
				goto skip_learning;
			rc = fpi_blog_entry_add(new_handle, blog_p, NULL);
			if (rc < 0)
				FPI_BLOG_ERR("%d:failed to add IPsec tunnel "
					"flow: %s (rc=%d)!\n", __LINE__,
					_fpi_blog_err_msg(rc), rc);
			else
				FPI_BLOG_INFO("%d:successfully added new "
					"tunnel flow with handle#%x\n",
					__LINE__, new_handle);

			/* setting up for the 2nd outer flow */
			esp_flow_type = ESP_DS;
			esp_spi_key = ntohl(args->esp_spi);
			src_port = 0;
			dst_port = 0;
		}
	}

	rc = fpi_init_l3l4_flow(&new_flow,
				(uint64_t)(uintptr_t)rx_dev_p,
				is_ipv6, src_ip, dst_ip, rx_protocol, src_port,
				dst_port, esp_flow_type, esp_spi_key,
				blog_p->vtag_num, packet_priority, 0, 0);
	if (rc)
		goto skip_learning;

prepare_context:

	if (tx_phyHdrType == BLOG_WLANPHY) {
		if (blog_p->wfd.nic_ucast.is_wfd == 1) {
			egress_priority = blog_p->wfd.nic_ucast.wfd_prio;
			if (blog_p->wfd.nic_ucast.is_chain == 1)
				wl_user_priority =
					blog_p->wfd.nic_ucast.priority >> 1;
			else
				wl_user_priority =
					blog_p->wfd.dhd_ucast.priority;
		} else {
			wl_user_priority = blog_p->rnr.priority;
			egress_priority = 0;
		}
	} else
		egress_priority = blog_bcmmark_get_q_prio(blog_p);

	rc = fpi_set_flow_egress_info(&new_flow,
			(uint64_t)(uintptr_t)tx_dev_p,
			egress_priority, wl_user_priority,
			blog_getTxMtu(blog_p) + blog_p->rx.length);
	if (rc)
		goto skip_learning;


	if (blog_p->vtag_num) {
		rc = fpi_set_flow_vtag_check(&new_flow, 1,
				(uint16_t)(ntohl(rx_vtag) >> 16) & 0x0fff);
		if (rc)
			goto skip_learning;
	}

	/* the only case that we support inserting vlan tag */
	if ((blog_p->vtag_num == 0) && (blog_p->vtag_tx_num == 1)) {
		prepend_hdr = ntohl(blog_read32_align16(
			(uint16_t *)&tx_bHdr_p->l2hdr[BLOG_ETH_ADDR_LEN * 2]));
		rc = fpi_set_flow_vlan_8021q_action(&new_flow, 1,
				prepend_hdr, 0);
		if (rc)
			goto skip_learning;
	}

	if ((blog_p->vtag_num == 1) && (blog_p->vtag_tx_num == 0)) {
		rc = fpi_set_flow_vlan_8021q_action(&new_flow, 0, 0, 1);
		if (rc)
			goto skip_learning;
	}

	if ((blog_p->vtag_num == 1) && (blog_p->vtag_tx_num == 1) &&
	    (rx_vtag != blog_p->vtag[0])) {
		prepend_hdr = ntohl(blog_read32_align16(
			(uint16_t *)&tx_bHdr_p->l2hdr[BLOG_ETH_ADDR_LEN * 2]));
		rc = fpi_set_flow_vlan_8021q_action(&new_flow, 1,
				prepend_hdr, 1);
		if (rc)
			goto skip_learning;
	}

	if (BLOG_IPTOS2DSCP(rx_bHdr_p->tuple.tos) !=
	    BLOG_IPTOS2DSCP(tx_bHdr_p->tuple.tos)) {
		rc = fpi_set_flow_dscp_rewrite(&new_flow, 1,
				BLOG_IPTOS2DSCP(tx_bHdr_p->tuple.tos));
		if (rc)
			goto skip_learning;
	}

	if (flow_mode != fpi_mode_l3l4)
		goto add_flow;

	if (BLOG_GET_PHYTYPE(rx_phyHdrType) == BLOG_ENETPHY) {
		rc = fpi_set_flow_eth_mac_valid(&new_flow, 1,
				&rx_bHdr_p->l2hdr[BLOG_ETH_ADDR_LEN],
				&rx_bHdr_p->l2hdr[0]);
		if (rc)
			goto skip_learning;
	}

	if (esp_flow_type <= ESP_US_FWD) {
		rc = fpi_set_l3l4_flow_mac(&new_flow,
				&tx_bHdr_p->l2hdr[BLOG_ETH_ADDR_LEN],
				&tx_bHdr_p->l2hdr[0]);
		if (rc)
			goto skip_learning;

		/* check if SRC/DST IP/PORT got changed, if so, napt_enable */
		if (is_ipv6 == 1) {
			if ((memcmp(rxTupleV6.saddr.p8, blog_p->tupleV6.saddr.p8, 16)) ||
			    (memcmp(rxTupleV6.daddr.p8, blog_p->tupleV6.daddr.p8, 16)) ||
			    (rxTupleV6.ports != blog_p->tupleV6.ports)) {
				napt_enable = 1;
				for (i = 0; i < 4; i++) {
					src_ip[i] = ntohl(
						blog_p->tupleV6.saddr.p32[i]);
					dst_ip[i] = ntohl(
						blog_p->tupleV6.daddr.p32[i]);
				}
				src_port = ntohs(blog_p->tupleV6.port.source);
				dst_port = ntohs(blog_p->tupleV6.port.dest);
			}
		} else { /* IPv4 */
			if ((rx_bHdr_p->tuple.saddr != tx_bHdr_p->tuple.saddr) ||
			    (rx_bHdr_p->tuple.daddr != tx_bHdr_p->tuple.daddr) ||
			    (rx_bHdr_p->tuple.ports != tx_bHdr_p->tuple.ports)) {
				napt_enable = 1;
				src_ip[0] = ntohl(tx_bHdr_p->tuple.saddr);
				dst_ip[0] = ntohl(tx_bHdr_p->tuple.daddr);
				src_port = ntohs(tx_bHdr_p->tuple.port.source);
				dst_port = ntohs(tx_bHdr_p->tuple.port.dest);
			}
		}
		if (napt_enable) {
			rc = fpi_set_l3l4_flow_napt(&new_flow, napt_enable,
					src_ip, dst_ip, src_port, dst_port);
			if (rc)
				goto skip_learning;
		}
	} else if ((esp_flow_type == ESP_US_UDP) || (esp_flow_type == ESP_US)) {
		if (is_ipv6 == 1) {
			for (i = 0; i < 4; i++) {
				src_ip[i] = ntohl(
					blog_p->tupleV6.saddr.p32[i]);
				dst_ip[i] = ntohl(
					blog_p->tupleV6.daddr.p32[i]);
			}
		} else {
			src_ip[0] =
				ntohl(tx_bHdr_p->tuple.saddr);
			dst_ip[0] =
				ntohl(tx_bHdr_p->tuple.daddr);
		}
		if (esp_flow_type == ESP_US_UDP) {
			src_port = ntohs(tx_bHdr_p->tuple.port.source);
			dst_port = ntohs(tx_bHdr_p->tuple.port.dest);
		} else {
			src_port = 0;
			dst_port = 0;
		}
		rc = fpi_set_l3l4_flow_ipsec_esp_info(&new_flow, esp_spi_ctxt,
				src_ip, dst_ip, src_port, dst_port);
		if (rc)
			goto skip_learning;
	} else if (esp_flow_type == ESP_US_FWD_UDP) {
		rc = fpi_set_l3l4_flow_ipsec_esp_info(&new_flow, esp_spi_ctxt,
				NULL, NULL, 0, 0);
		if (rc)
			goto skip_learning;
	}

	if ((esp_flow_type == ESP_IGNORE) || (esp_flow_type == ESP_US_UDP) ||
	    (esp_flow_type == ESP_US)) {
		rc = fpi_set_l3l4_flow_ip_frag(&new_flow, 1,
				blog_getTxMtu(blog_p), 0);
		if (rc)
			goto skip_learning;
	}

add_flow:
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	/*
	 * Auto-provisioning only: 
	 */
	score_owner = blog_p->nxe[BLOG_NXE_CT].ct_p;
	blog_request(FLOWTRACK_SCORE_SET, blog_p, BLOG_SCORE_FLOW_ADD, 1);

	if (blog_p->is_score_sw_only_en) {
		FPI_BLOG_INFO("%d:score sw-only: skip HW add\n", __LINE__);
		goto skip_learning;
	}

	/* Bake SCORE fields into new_flow so fpi_add_flow() programs NATC
	 * with the correct stream_key and dcp_bitmask in one write. */
	if (blog_p->score_info.score_key.idx)
		fpi_set_flow_score_info(&new_flow,
					blog_p->score_info.score_key.key,
					blog_p->score_info.score_dcp_bitmask);
#endif

	rc = fpi_add_flow(&new_flow, &new_handle);
	if (rc) {
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
		/* SCORE was notified before the add failed; release its
		 * resources so the stream slot is not leaked. */
		if (blog_p->score_info.score_key.idx && blog_score_flow_notify_cb) {
			blog_score_flow_info_t info;
			memset(&info, 0, sizeof(info));
			info.cmd               = BLOG_SCORE_FLOW_DELETE;
			info.score_key         = blog_p->score_info.score_key;
			info.score_dcp_bitmask = blog_p->score_info.score_dcp_bitmask;
			info.ct                = score_owner;
			blog_score_flow_notify_cb(&info);
		}
#endif
		goto skip_learning;
	}

#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	/* Register entry with score_owner so mid-life UPDATE_SCOREINFO
	 * events can match by the opaque key pointer. */
	rc = fpi_blog_entry_add(new_handle, blog_p, score_owner);
#else
	rc = fpi_blog_entry_add(new_handle, blog_p, NULL);
#endif /* CONFIG_BCM_SCORE */

	if (rc < 0) {
		/* fails to add it to the local table. delete the entry */
		fpi_delete_flow_by_handle(new_handle);
		FPI_BLOG_ERR("%d:failed to add flow: %s (rc=%d)\n", __LINE__,
			_fpi_blog_err_msg(rc), rc);
	} else
		FPI_BLOG_INFO("%d:successfully added new flow with handle#%x\n",
			__LINE__, new_handle);

skip_learning:

	FPI_BLOG_UNLOCK_BH();
	return PKT_NORM;
}

static void fpi_blog_bind_blog(int enable_f)
{
	BlogBind_t hook_info;

	if (enable_f != 0) {
		hook_info.bmap.RX_HOOK = 1;
		hook_info.bmap.TX_HOOK = 1;
		hook_info.bmap.XX_HOOK = 0;
		hook_info.bmap.QR_HOOK = 0;
		hook_info.bmap.SC_HOOK = 0;
		hook_info.bmap.SD_HOOK = 0;
		hook_info.bmap.FA_HOOK = 0;
		hook_info.bmap.FD_HOOK = 0;
		hook_info.bmap.BM_HOOK = 0;
		hook_info.bmap.HC_HOOK = 0;
		hook_info.bmap.GLC_HOOK = 0;

		/* Bind handlers */
		blog_bind(fpi_blog_receive, fpi_blog_transmit, NULL, NULL, NULL,
			  NULL, hook_info);
		blog_bind_config(NULL, NULL, NULL, hook_info);
	} else {
		/* unbind RX and TX hooks with blog */
		hook_info.bmap.RX_HOOK = 1;
		hook_info.bmap.TX_HOOK = 1;
		blog_bind(NULL, NULL, NULL, NULL, NULL, NULL, hook_info);
	}
}

static int _fpi_blog_flush_dev(fpi_event_param_t *param_p)
{
	struct net_device *dev;
	uint64_t dev_in_u64;
	uint32_t index;
	int rc = 0, found;
	fpi_blog_entry_t *fpi_blog_entry_p;
	fpi_flow_t flow;

	if (atomic_read(&fpi_blog_db.num_flow) == 0)
		return 0;

	/* can easily assume when entering this function,
	 * param_p->type.flush_dev is set, and dev_id is provided */
	dev = dev_get_by_index(&init_net, param_p->dev_id);
	if (dev == NULL)
		return -ENOENT;
	dev_in_u64 = (uint64_t)(uintptr_t)dev;

	FPI_BLOG_DEBUG("Flush device %s\n", dev->name);

	FPI_BLOG_LOCK_BH();
	rc = idx_pool_first_in_use(&fpi_blog_db.idx_pool, &index);
	if (rc != 0)
		goto flush_dev_exit;

	do {
		found = 0;
		fpi_blog_entry_p = &fpi_blog_db.table_p[index];
		rc = fpi_get_flow(fpi_blog_entry_p->handle, &flow);
		if (rc != 0)
			goto flush_dev_exit;

		if (flow.context.egress_device_ptr == dev_in_u64)
			found = 1;
		else if ((flow.key.mode == fpi_mode_l2) &&
		    (flow.key.l2_key.ingress_device_ptr == dev_in_u64))
			found = 1;
		else if ((flow.key.mode == fpi_mode_l3l4) &&
		    (flow.key.l3l4_key.ingress_device_ptr == dev_in_u64))
			found = 1;

		if (found == 0)
			continue;

		/* if reach here, a matching flow has been found. delete it */
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
		_fpi_blog_score_flow_delete(fpi_blog_entry_p);
#endif
		fpi_delete_flow_by_handle(fpi_blog_entry_p->handle);
		memset(fpi_blog_entry_p, 0x0, sizeof(fpi_blog_entry_t));
		idx_pool_return_index(&fpi_blog_db.idx_pool, index);
		atomic_dec(&fpi_blog_db.num_flow);
	} while (idx_pool_next_in_use(&fpi_blog_db.idx_pool, index,
				      &index) == 0);

flush_dev_exit:

	FPI_BLOG_UNLOCK_BH();
	dev_put(dev);
	return rc;
}

static int _fpi_blog_flush_mac(fpi_event_param_t *param_p, int dst_mac_only)
{
	uint32_t index;
	int rc = 0, found;
	fpi_blog_entry_t *fpi_blog_entry_p;
	fpi_flow_t flow;

	if (atomic_read(&fpi_blog_db.num_flow) == 0)
		return 0;

	FPI_BLOG_DEBUG("Flush MAC: dst_mac_only %d\n", dst_mac_only);
	FPI_BLOG_DEBUG("MAC address: %02x:%02x:%02x:%02x:%02x:%02x\n",
		param_p->mac[0], param_p->mac[1], param_p->mac[2],
		param_p->mac[3], param_p->mac[4], param_p->mac[5]);

	FPI_BLOG_LOCK_BH();
	rc = idx_pool_first_in_use(&fpi_blog_db.idx_pool, &index);
	if (rc != 0)
		goto flush_mac_exit;

	do {
		found = 0;
		fpi_blog_entry_p = &fpi_blog_db.table_p[index];
		rc = fpi_get_flow(fpi_blog_entry_p->handle, &flow);
		if (rc != 0)
			goto flush_mac_exit;

		FPI_BLOG_DEBUG("index %d, fpi_handle 0x%08x\n", index,
				fpi_blog_entry_p->handle);
		FPI_BLOG_DEBUG("mac = %02x:%02x:%02x:%02x:%02x%02x\n",
				flow.key.l2_key.src_mac[0],
				flow.key.l2_key.src_mac[1],
				flow.key.l2_key.src_mac[2],
				flow.key.l2_key.src_mac[3],
				flow.key.l2_key.src_mac[4],
				flow.key.l2_key.src_mac[5]);
		if (flow.key.mode == fpi_mode_l2) {
			if ((dst_mac_only == 0) &&
			    (memcmp(param_p->mac, flow.key.l2_key.src_mac,
				    ETH_ALEN) == 0))
				found = 1;
			if ((memcmp(param_p->mac, flow.key.l2_key.dst_mac,
				    ETH_ALEN) == 0))
				found = 1;
		} else { /* if (flow.key.mode == fpi_mode_l3l4) */
			if ((dst_mac_only == 0) &&
			    (memcmp(param_p->mac, flow.context.src_mac,
				    ETH_ALEN) == 0))
				found = 1;
			if ((memcmp(param_p->mac, flow.context.dst_mac,
				    ETH_ALEN) == 0))
				found = 1;
		}

		if (flow.context.eth_mac_valid_en == 1) {
			if ((dst_mac_only == 0) &&
			    (memcmp(param_p->mac, flow.context.src_mac_valid,
				    ETH_ALEN) == 0))
				found = 1;
			if ((memcmp(param_p->mac, flow.context.dst_mac_valid,
				    ETH_ALEN) == 0))
				found = 1;
		}

		if (found == 0)
			continue;

		/* if reach here, a matching flow has been found. delete it */
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
		_fpi_blog_score_flow_delete(fpi_blog_entry_p);
#endif
		fpi_delete_flow_by_handle(fpi_blog_entry_p->handle);
		memset(fpi_blog_entry_p, 0x0, sizeof(fpi_blog_entry_t));
		idx_pool_return_index(&fpi_blog_db.idx_pool, index);
		atomic_dec(&fpi_blog_db.num_flow);
	} while (idx_pool_next_in_use(&fpi_blog_db.idx_pool, index,
				      &index) == 0);

flush_mac_exit:

	FPI_BLOG_UNLOCK_BH();

	return rc;
}

static int _fpi_blog_flush_meta(fpi_event_param_t *param_p)
{
	struct net_device *dev;
	uint32_t index;
	int rc = 0;
	fpi_blog_entry_t *fpi_blog_entry_p;

	if (atomic_read(&fpi_blog_db.num_flow) == 0)
		return 0;

	/* can easily assume when entering this function,
	 * param_p->type.flush_dev is set, and dev_id is provided */
	dev = dev_get_by_index(&init_net, param_p->dev_id);
	if (dev == NULL)
		return -ENOENT;

	FPI_BLOG_DEBUG("Flush device %s\n", dev->name);

	FPI_BLOG_LOCK_BH();
	rc = idx_pool_first_in_use(&fpi_blog_db.idx_pool, &index);
	if (rc != 0)
		goto flush_meta_exit;

	do {
		fpi_blog_entry_p = &fpi_blog_db.table_p[index];

		if (fpi_flow_check_meta(fpi_blog_entry_p->handle, (void *)dev,
				&param_p->meta)) {
			/* if reach here, a dev+meta matching flow has been
			 * found. delete it */
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
			_fpi_blog_score_flow_delete(fpi_blog_entry_p);
#endif
			fpi_delete_flow_by_handle(fpi_blog_entry_p->handle);
			memset(fpi_blog_entry_p, 0x0, sizeof(fpi_blog_entry_t));
			idx_pool_return_index(&fpi_blog_db.idx_pool, index);
			atomic_dec(&fpi_blog_db.num_flow);
		}
	} while (idx_pool_next_in_use(&fpi_blog_db.idx_pool, index,
				      &index) == 0);

flush_meta_exit:

	FPI_BLOG_UNLOCK_BH();
	dev_put(dev);
	return rc;
}

#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
/* Handle UPDATE_SCOREINFO: push updated score_info to all matching HW flows. */
static int _fpi_blog_update_scoreinfo(fpi_event_param_t *param_p)
{
	uint32_t index;
	int rc = 0, update_rc;
	fpi_blog_entry_t *fpi_blog_entry_p;
	blog_score_flow_info_t sinfo;
	fpi_flow_update_t upd;
	uint16_t sk_val;

	if (atomic_read(&fpi_blog_db.num_flow) == 0)
		return 0;

	FPI_BLOG_LOCK_BH();
	rc = idx_pool_first_in_use(&fpi_blog_db.idx_pool, &index);
	if (rc != 0)
		goto update_scoreinfo_exit;

	do {
		fpi_blog_entry_p = &fpi_blog_db.table_p[index];

		if (fpi_blog_entry_p->score_owner == NULL ||
		    fpi_blog_entry_p->score_owner != param_p->score_owner)
			continue;

		/*
		 * Register or deregister the Score software monitor for
		 * this flow so score_mon can report per-stream latency stats.
		 */
		if (blog_score_flow_notify_cb) {
			memset(&sinfo, 0, sizeof(sinfo));
			sinfo.cmd               = BLOG_SCORE_FLOW_UPDATE;
			sinfo.ct                = fpi_blog_entry_p->score_owner;
			sinfo.score_dcp_bitmask =
				fpi_blog_entry_p->score_info.score_dcp_bitmask;
			sinfo.nf_dir            = fpi_blog_entry_p->score_ctx.nf_dir;
			sinfo.hw_flow_enabled   = 1;
			sinfo.tx_dev            = fpi_blog_entry_p->score_ctx.tx_dev;
			sinfo.rx_dev_p          = fpi_blog_entry_p->score_ctx.rx_dev_p;
			sinfo.queue_id          = fpi_blog_entry_p->score_ctx.queue_id;
			memcpy(&sinfo.tx_info, &fpi_blog_entry_p->score_ctx.tx_info,
			       sizeof(sinfo.tx_info));
			sinfo.wan_flow          = fpi_blog_entry_p->score_ctx.wan_flow;
			sinfo.dpi_queue         = fpi_blog_entry_p->score_ctx.dpi_queue;

			blog_score_flow_notify_cb(&sinfo);
		}

		/*
		 * Push updated SCORE info to NATC. 
		 */
		sk_val = param_p->score_stream_key |
			((uint16_t)fpi_blog_entry_p->score_ctx.nf_dir << 13);

		upd.type              = FPI_FLOW_UPDATE_SCORE_INFO;
		upd.score.stream_key  = sk_val;
		upd.score.dcp_bitmask = param_p->score_dcp_bitmask;

		update_rc = fpi_update_flow(fpi_blog_entry_p->handle, &upd);
		if (update_rc)
			FPI_BLOG_WARN("fpi_update_flow rc %d (handle 0x%x)\n",
				      update_rc, fpi_blog_entry_p->handle);

		/* Sync cache after SCORE notification */
		fpi_blog_entry_p->score_info.score_key.key = sk_val;
		fpi_blog_entry_p->score_info.score_dcp_bitmask =
				param_p->score_dcp_bitmask;

	} while (idx_pool_next_in_use(&fpi_blog_db.idx_pool, index,
				      &index) == 0);

	rc = 0; /* partial failures logged above; do not stall event loop */

update_scoreinfo_exit:
	FPI_BLOG_UNLOCK_BH();
	return rc;
}
#endif /* CONFIG_BCM_SCORE */

#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
static int _fpi_blog_evict_by_score_owner(fpi_event_param_t *param_p)
{
	uint32_t index;
	int rc;
	fpi_blog_entry_t *entry_p;

	if (atomic_read(&fpi_blog_db.num_flow) == 0)
		return 0;

	FPI_BLOG_LOCK_BH();
	rc = idx_pool_first_in_use(&fpi_blog_db.idx_pool, &index);
	if (rc != 0)
		goto exit;

	do {
		entry_p = &fpi_blog_db.table_p[index];
		if (entry_p->score_owner != param_p->score_owner)
			continue;

		/* SCORE already cleaned up on IPCT_DESTROY; just evict */
		entry_p->score_owner = NULL;
		entry_p->score_info.score_key.key = 0;
		fpi_delete_flow_by_handle(entry_p->handle);
		memset(entry_p, 0x0, sizeof(fpi_blog_entry_t));
		idx_pool_return_index(&fpi_blog_db.idx_pool, index);
		atomic_dec(&fpi_blog_db.num_flow);
	} while (idx_pool_next_in_use(&fpi_blog_db.idx_pool, index,
				      &index) == 0);
	rc = 0;
exit:
	FPI_BLOG_UNLOCK_BH();
	return rc;
}
#endif /* CONFIG_BCM_SCORE */

static int fpi_blog_event_handler(fpi_event_param_t *param_p)
{
	FPI_BLOG_DEBUG("%d:event %d\n", __LINE__, param_p->type);

	switch (param_p->type) {
	case fpi_event_evict_by_device:
		return _fpi_blog_flush_dev(param_p);
	case fpi_event_evict_by_mac:
		return _fpi_blog_flush_mac(param_p, 0);
	case fpi_event_evict_by_dstmac:
		return _fpi_blog_flush_mac(param_p, 1);
	case fpi_event_evict_by_meta:
		return _fpi_blog_flush_meta(param_p);
#if defined(CONFIG_BCM_SCORE) || defined(CONFIG_BCM_SCORE_MODULE)
	case fpi_event_update_scoreinfo:
		return _fpi_blog_update_scoreinfo(param_p);
	case fpi_event_evict_by_score_owner:
		return _fpi_blog_evict_by_score_owner(param_p);
#endif
	default:
	}

	return 0;
}

/*
 * To receive notifications of link state changes and device down, so we
 * can update AP MAC address.
 *------------------------------------------------------------------------------
 */
static int fpi_blog_netdev_notifier(struct notifier_block *this, unsigned long event,
			     void *dev_ptr)

{
	struct net_device *dev_p = NETDEV_NOTIFIER_GET_DEV(dev_ptr);
	char *dev_addr;
	fpi_event_param_t fpi_event_param;

	if (!blog_is_config_netdev_mac(dev_p, 0))
		return NOTIFY_DONE;

	dev_addr = (char *)blog_request(NETDEV_ADDR, dev_p, 0, 0);
	FPI_BLOG_DEBUG("%s:%d:dev<%s> dev_p<%px> event<%lu> <%pM> vs (%pM)\n",
		 __func__, __LINE__, dev_p->name, dev_p, event,
		 dev_p->dev_addr, dev_addr);

	memset(&fpi_event_param, 0x0, sizeof(fpi_event_param_t));
	fpi_event_param.type = fpi_event_evict_by_device;
	fpi_event_param.dev_id = dev_p->ifindex;

	switch (event) {
	case NETDEV_UP:
		fpi_add_ap_mac((uint8_t *)dev_addr);
		_fpi_blog_flush_dev(&fpi_event_param);
		break;

	case NETDEV_CHANGE:
		if (blog_request(LINK_NOCARRIER, dev_p, 0, 0)) {
			fpi_delete_ap_mac((uint8_t *)dev_addr);
			_fpi_blog_flush_dev(&fpi_event_param);
		} else
			fpi_add_ap_mac((uint8_t *)dev_addr);
		break;

	case NETDEV_DOWN:
		fpi_delete_ap_mac((uint8_t *)dev_addr);
		_fpi_blog_flush_dev(&fpi_event_param);
		break;

	case NETDEV_GOING_DOWN:
		_fpi_blog_flush_dev(&fpi_event_param);
		break;

	case NETDEV_CHANGEADDR:
		_fpi_blog_flush_dev(&fpi_event_param);
		/* in this demo, we choose not to implement this event
		 * notifier due to the extra book keeping required to obtain
		 * the old MAC address that needs to be deleted */
#if 0
		fpi_delete_ap_mac((uint8_t *)old_addr);
		fpi_add_ap_mac((uint8_t *)dev_addr);
#endif
		break;

	default:
	case NETDEV_CHANGEMTU:
	case NETDEV_REGISTER:
	case NETDEV_UNREGISTER:
		break;
	}

	return NOTIFY_DONE;
}

#define PROC_DIR		"driver/fpi_blog"
#define ENABLE_PROC_FILE	"enable"
#define FLUSH_PROC_FILE		"flush"

static struct proc_dir_entry *proc_dir;
static struct proc_dir_entry *enable_proc_file;
static struct proc_dir_entry *flush_proc_file;

#ifdef CC_FPI_BLOG_DEBUG_EVICT
#define EVICT_DIR		"driver/fpi_blog/evict"
#define EVICT_DEV_FILE		"device"
#define EVICT_MAC_FILE		"mac"
#define EVICT_DSTMAC_FILE	"dstmac"
#define EVICT_META_FILE		"meta"

static struct proc_dir_entry *evict_proc_dir;
static struct proc_dir_entry *evict_dev_proc_file;
static struct proc_dir_entry *evict_mac_proc_file;
static struct proc_dir_entry *evict_dstmac_proc_file;
static struct proc_dir_entry *evict_meta_proc_file;
#endif

static int enable_proc_show(struct seq_file *m, void *v)
{
	int val;

	if (fpi_blog_db.enable)
		val = 1;
	else
		val = 0;

	seq_printf(m, "%d\n", val);

	return 0;
}

static int enable_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, enable_proc_show, pde_data(inode));
}

static ssize_t enable_proc_write(struct file *file, const char *buf,
				 size_t len, loff_t *offset)
{
	char temp_buf[16];
	int count;
	unsigned long input_val;

	if (len >= sizeof(temp_buf)) {
		FPI_BLOG_ERR("invalid input value\n");
		return len;
	}

	count = min((unsigned long)len, (unsigned long)(sizeof(temp_buf) - 1));

	if (copy_from_user(temp_buf, buf, count) != 0) {
		FPI_BLOG_ERR("invalid input value\n");
		return len;
	}

	temp_buf[count] = '\0';
	if (kstrtoul(temp_buf, 0, &input_val)) {
		FPI_BLOG_ERR("invalid input value\n");
		return len;
	}

	/* input_val can only be 0 and 1 */
	if (input_val > 1) {
		FPI_BLOG_ERR("invalid input value\n");
		return len;
	}

	FPI_BLOG_LOCK_BH();
	if (input_val == 0)
		fpi_blog_db.enable = false;
	else
		fpi_blog_db.enable = true;
	FPI_BLOG_UNLOCK_BH();

	if (fpi_blog_db.enable == false)
		fpi_blog_table_flush();

	return len;
}

static int flush_proc_show(struct seq_file *m, void *v)
{
	seq_printf(m, "Write anything to flush\n");
	return 0;
}

static int flush_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, flush_proc_show, pde_data(inode));
}

static ssize_t flush_proc_write(struct file *file, const char *buf,
				size_t len, loff_t *offset)
{
	char temp_buf[16];
	int count;

	count = min((unsigned long)len, (unsigned long)(sizeof(temp_buf) - 1));

	if (copy_from_user(temp_buf, buf, count) != 0)
		return -EFAULT;

	fpi_blog_table_flush();

	return len;
}

#ifdef CC_FPI_BLOG_DEBUG_EVICT
static int evict_dev_proc_show(struct seq_file *m, void *v)
{
	seq_printf(m, "provide interface name, i.e, eth0\n");
	return 0;
}

static int evict_dev_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, evict_dev_proc_show, pde_data(inode));
}

static ssize_t evict_dev_proc_write(struct file *file, const char *buf,
				size_t len, loff_t *offset)
{
	char temp_buf[16];
	char devname[IFNAMSIZ + 1];
	int count;
	struct net_device *dev;
	BlogFlushParams_t params = {};

	count = min((unsigned long)len, (unsigned long)(sizeof(temp_buf) - 1));

	if (copy_from_user(temp_buf, buf, count) != 0)
		return -EFAULT;

	if (sscanf(temp_buf, "%"__stringify(IFNAMSIZ)"s", devname) != 1)
		return -EINVAL;

	dev = dev_get_by_name(&init_net, devname);
	if (dev == NULL) {
		FPI_BLOG_ERR("Invalid device: %s\n", devname);
		return -EINVAL;
	}

	FPI_BLOG_DEBUG("Evicting device %s, ifindex = %d\n", devname,
			dev->ifindex);

	dev_put(dev);
	params.flush_dev = 1;
	params.devid = dev->ifindex;
	blog_notify_async_wait(FLUSH, dev, (unsigned long)&params, 0);

	return len;
}

static int evict_mac_proc_show(struct seq_file *m, void *v)
{
	seq_printf(m, "provide mac address, i.e, 01:23:45:67:89:ab\n");
	return 0;
}

static int evict_mac_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, evict_mac_proc_show, pde_data(inode));
}

static ssize_t evict_mac_proc_write(struct file *file, const char *buf,
				size_t len, loff_t *offset)
{
	char temp_buf[32];
	int count, rc;
	BlogFlushParams_t params = {};

	count = min((unsigned long)len, (unsigned long)(sizeof(temp_buf) - 1));

	if (copy_from_user(temp_buf, buf, count) != 0)
		return -EFAULT;

	rc = sscanf(temp_buf, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%*c",
		    &params.mac[0], &params.mac[1], &params.mac[2],
		    &params.mac[3], &params.mac[4], &params.mac[5]);
	if (rc != 6) {
		FPI_BLOG_ERR("Invalid MAC address: %s\n", temp_buf);
		return -EINVAL;
	}

	FPI_BLOG_DEBUG("MAC address: %02x:%02x:%02x:%02x:%02x:%02x\n",
		params.mac[0], params.mac[1], params.mac[2],
		params.mac[3], params.mac[4], params.mac[5]);

	params.flush_dstmac = 1;
	params.flush_srcmac = 1;
	blog_notify_async_wait(FLUSH, NULL, (unsigned long)&params, 0);

	return len;
}
static int evict_dstmac_proc_show(struct seq_file *m, void *v)
{
	seq_printf(m, "provide mac address, i.e, 01:23:45:67:89:ab\n");
	return 0;
}

static int evict_dstmac_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, evict_dstmac_proc_show, pde_data(inode));
}

static ssize_t evict_dstmac_proc_write(struct file *file, const char *buf,
				size_t len, loff_t *offset)
{
	char temp_buf[32];
	int count, rc;
	BlogFlushParams_t params = {};

	count = min((unsigned long)len, (unsigned long)(sizeof(temp_buf) - 1));

	if (copy_from_user(temp_buf, buf, count) != 0)
		return -EFAULT;

	rc = sscanf(temp_buf, "%hhx:%hhx:%hhx:%hhx:%hhx:%hhx%*c",
		    &params.mac[0], &params.mac[1], &params.mac[2],
		    &params.mac[3], &params.mac[4], &params.mac[5]);
	if (rc != 6) {
		FPI_BLOG_ERR("Invalid MAC address: %s\n", temp_buf);
		return -EINVAL;
	}

	FPI_BLOG_DEBUG("Evicting DST MAC address: %02x:%02x:%02x:%02x:%02x:"
		"%02x\n", params.mac[0], params.mac[1], params.mac[2],
		params.mac[3], params.mac[4], params.mac[5]);

	params.flush_dstmac = 1;
	blog_notify_async_wait(FLUSH, NULL, (unsigned long)&params, 0);

	return len;
}
static int evict_meta_proc_show(struct seq_file *m, void *v)
{
	seq_printf(m, "provide interface name and flowring id, i.e, wl0:100\n");
	return 0;
}

static int evict_meta_proc_open(struct inode *inode, struct file *file)
{
	return single_open(file, evict_meta_proc_show, pde_data(inode));
}

static int evict_meta_flowring_match(void *metadata_p,
				     const Blog_t * const blog_p)
{
	if (!metadata_p || !blog_p) {
		/* invalid pointers, can not match */
		FPI_BLOG_ERR("Invalid pointers metadata_p [0x%px] or blog_p "
			     "[0x%px]\r\n", metadata_p, blog_p);
		return 0;
	}

	return ((*((uint16_t *)metadata_p)) == blog_p->rnr.flowring_idx);
}

static ssize_t evict_meta_proc_write(struct file *file, const char *buf,
				size_t len, loff_t *offset)
{
	char temp_buf[16], devname[IFNAMSIZ + 1];
	int rc, count;
	uint16_t flowring;
	struct net_device *dev;
	BlogFlushParams_t params = {};

	count = min((unsigned long)len, (unsigned long)(sizeof(temp_buf) - 1));

	if (copy_from_user(temp_buf, buf, count) != 0)
		return -EFAULT;
	temp_buf[count] = '\0';

	rc = sscanf(temp_buf, "%hu:%"__stringify(IFNAMSIZ)"s", &flowring,
			devname);
	if (rc != 2) {
		FPI_BLOG_ERR("Invalid flowring:dev %s\n", temp_buf);
		return -EINVAL;
	}

	dev = dev_get_by_name(&init_net, devname);
	if (dev == NULL) {
		FPI_BLOG_ERR("Invalid device: %s\n", devname);
		return -EINVAL;
	}

	FPI_BLOG_DEBUG("evicting DHD Flowring of device %s, ifindex = %d, "
		"flowring = %d\n", temp_buf, dev->ifindex, flowring);

	dev_put(dev);
	params.flush_dev = 1;
	params.flush_meta = 1;
	params.devid = dev->ifindex;
	params.metadata_p = (void *)&flowring;
	params.func_p = evict_meta_flowring_match;
	blog_notify_async_wait(FLUSH, dev, (unsigned long)&params, 0);

	return len;
}
#endif

#if (LINUX_VERSION_CODE > KERNEL_VERSION(5,10,0))
static const struct proc_ops enable_proc_ops = {
	.proc_open	= enable_proc_open,
	.proc_read	= seq_read,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
	.proc_write	= enable_proc_write,
};

static const struct proc_ops flush_proc_ops = {
	.proc_open	= flush_proc_open,
	.proc_read	= seq_read,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
	.proc_write	= flush_proc_write,
};
#ifdef CC_FPI_BLOG_DEBUG_EVICT
static const struct proc_ops evict_dev_proc_ops = {
	.proc_open	= evict_dev_proc_open,
	.proc_read	= seq_read,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
	.proc_write	= evict_dev_proc_write,
};

static const struct proc_ops evict_mac_proc_ops = {
	.proc_open	= evict_mac_proc_open,
	.proc_read	= seq_read,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
	.proc_write	= evict_mac_proc_write,
};

static const struct proc_ops evict_dstmac_proc_ops = {
	.proc_open	= evict_dstmac_proc_open,
	.proc_read	= seq_read,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
	.proc_write	= evict_dstmac_proc_write,
};

static const struct proc_ops evict_meta_proc_ops = {
	.proc_open	= evict_meta_proc_open,
	.proc_read	= seq_read,
	.proc_lseek	= seq_lseek,
	.proc_release	= single_release,
	.proc_write	= evict_meta_proc_write,
};
#endif
#else
static const struct file_operations enable_proc_ops = {
	.owner		= THIS_MODULE,
	.open 		= enable_proc_open,
	.read 		= seq_read,
	.llseek 	= seq_lseek,
	.release 	= single_release,
	.write		= enable_proc_write,
};

static const struct file_operations flush_proc_ops = {
	.owner		= THIS_MODULE,
	.open 		= flush_proc_open,
	.read 		= seq_read,
	.llseek 	= seq_lseek,
	.release 	= single_release,
	.write		= flush_proc_write,
};
#ifdef CC_FPI_BLOG_DEBUG_EVICT
static const struct file_operations evict_dev_proc_ops = {
	.owner		= THIS_MODULE,
	.open 		= evict_dev_proc_open,
	.read 		= seq_read,
	.llseek 	= seq_lseek,
	.release 	= single_release,
	.write		= evict_dev_proc_write,
};
static const struct file_operations evict_mac_proc_ops = {
	.owner		= THIS_MODULE,
	.open 		= evict_mac_proc_open,
	.read 		= seq_read,
	.llseek 	= seq_lseek,
	.release 	= single_release,
	.write		= evict_mac_proc_write,
};
static const struct file_operations evict_dstmac_proc_ops = {
	.owner		= THIS_MODULE,
	.open 		= evict_dstmac_proc_open,
	.read 		= seq_read,
	.llseek 	= seq_lseek,
	.release 	= single_release,
	.write		= evict_dstmac_proc_write,
};
static const struct file_operations evict_meta_proc_ops = {
	.owner		= THIS_MODULE,
	.open 		= evict_meta_proc_open,
	.read 		= seq_read,
	.llseek 	= seq_lseek,
	.release 	= single_release,
	.write		= evict_meta_proc_write,
};
#endif
#endif

static void fpi_proc_exit(void)
{
#ifdef CC_FPI_BLOG_DEBUG_EVICT
	if (evict_dev_proc_file) {
		remove_proc_entry(EVICT_DEV_FILE, evict_proc_dir);
		evict_dev_proc_file = NULL;
	}
	if (evict_mac_proc_file) {
		remove_proc_entry(EVICT_MAC_FILE, evict_proc_dir);
		evict_mac_proc_file = NULL;
	}
	if (evict_dstmac_proc_file) {
		remove_proc_entry(EVICT_DSTMAC_FILE, evict_proc_dir);
		evict_dstmac_proc_file = NULL;
	}
	if (evict_meta_proc_file) {
		remove_proc_entry(EVICT_META_FILE, evict_proc_dir);
		evict_meta_proc_file = NULL;
	}
	if (evict_proc_dir) {
		remove_proc_entry(EVICT_DIR, NULL);
		evict_proc_dir = NULL;
	}
#endif
	if (enable_proc_file) {
		remove_proc_entry(ENABLE_PROC_FILE, proc_dir);
		enable_proc_file = NULL;
	}
	if (flush_proc_file) {
		remove_proc_entry(FLUSH_PROC_FILE, proc_dir);
		flush_proc_file = NULL;
	}
	if (proc_dir) {
		remove_proc_entry(PROC_DIR, NULL);
		proc_dir = NULL;
	}
}

static int __init fpi_proc_init(void)
{
	int status = 0;

	proc_dir = proc_mkdir(PROC_DIR, NULL);
	if (!proc_dir) {
		FPI_BLOG_ERR("Failed to create PROC directory %s.\n",
		       PROC_DIR);
		status = -EIO;
		goto done;
	}

	enable_proc_file = proc_create(ENABLE_PROC_FILE, S_IRUSR | S_IWUSR,
				       proc_dir, &enable_proc_ops);
	if (!enable_proc_file) {
		FPI_BLOG_ERR("Failed to create %s\n", ENABLE_PROC_FILE);
		status = -EIO;
		fpi_proc_exit();
		goto done;
	}

	flush_proc_file = proc_create(FLUSH_PROC_FILE, S_IRUSR | S_IWUSR,
				      proc_dir, &flush_proc_ops);
	if (!flush_proc_file) {
		FPI_BLOG_ERR("Failed to create %s\n", FLUSH_PROC_FILE);
		status = -EIO;
		fpi_proc_exit();
		goto done;
	}

#ifdef CC_FPI_BLOG_DEBUG_EVICT
	evict_proc_dir = proc_mkdir(EVICT_DIR, NULL);
	if (!evict_proc_dir) {
		FPI_BLOG_ERR("Failed to create directory %s.\n", EVICT_DIR);
		status = -EIO;
		goto done;
	}

	evict_dev_proc_file = proc_create(EVICT_DEV_FILE, S_IRUSR | S_IWUSR,
					evict_proc_dir, &evict_dev_proc_ops);
	if (!evict_dev_proc_file) {
		FPI_BLOG_ERR("Failed to create %s\n", EVICT_DEV_FILE);
		status = -EIO;
		fpi_proc_exit();
		goto done;
	}
	evict_mac_proc_file = proc_create(EVICT_MAC_FILE, S_IRUSR | S_IWUSR,
					evict_proc_dir, &evict_mac_proc_ops);
	if (!evict_mac_proc_file) {
		FPI_BLOG_ERR("Failed to create %s\n", EVICT_MAC_FILE);
		status = -EIO;
		fpi_proc_exit();
		goto done;
	}
	evict_dstmac_proc_file = proc_create(EVICT_DSTMAC_FILE, S_IRUSR | S_IWUSR,
					evict_proc_dir, &evict_dstmac_proc_ops);
	if (!evict_dstmac_proc_file) {
		FPI_BLOG_ERR("Failed to create %s\n", EVICT_DSTMAC_FILE);
		status = -EIO;
		fpi_proc_exit();
		goto done;
	}
	evict_meta_proc_file = proc_create(EVICT_META_FILE, S_IRUSR | S_IWUSR,
					  evict_proc_dir, &evict_meta_proc_ops);
	if (!evict_meta_proc_file) {
		FPI_BLOG_ERR("Failed to create %s\n", EVICT_META_FILE);
		status = -EIO;
		fpi_proc_exit();
		goto done;
	}

#endif

done:
	return status;
}

static int __init fpi_blog_init(void)
{
	int rc;
	char owner_name[16];

	memset(&fpi_blog_db, 0, sizeof(fpi_blog_db_t));
	snprintf(owner_name, sizeof(owner_name), "FPI_BLOG");
	rc = idx_pool_init(&fpi_blog_db.idx_pool, FPI_BLOG_FLOW_MAX, owner_name);
	if (rc)
		return rc;

	atomic_set(&fpi_blog_db.num_flow, 0);
	/* by default enable it if fpi_blog is initialized/insmod */
	fpi_blog_db.enable = true;

	fpi_blog_db.table_p = vmalloc(sizeof(fpi_blog_entry_t) * FPI_BLOG_FLOW_MAX);
	if (fpi_blog_db.table_p == NULL) {
		idx_pool_exit(&fpi_blog_db.idx_pool);
		return -ENOMEM;
	}

	rc = fpi_event_register_callback(fpi_blog_event_handler);
	if (rc) {
		vfree(fpi_blog_db.table_p);
		idx_pool_exit(&fpi_blog_db.idx_pool);
		return rc;
	}

	timer_setup(&fpi_blog_db.timer, fpi_blog_timer_callback, 0);
	mod_timer(&fpi_blog_db.timer, jiffies + FPI_BLOG_TIMER_INTERVAL);

	fpi_blog_bind_blog(1);

	fpi_blog_db.netdev_notifier.notifier_call = fpi_blog_netdev_notifier;
	register_netdevice_notifier(&fpi_blog_db.netdev_notifier);

	fpi_proc_init();

	FPI_BLOG_INFO("Broadcom Sample FPI Control Dataplane Registered!\n");

	return 0;
}

static void __exit fpi_blog_exit(void)
{
	fpi_event_unregister_callback();
	unregister_netdevice_notifier(&fpi_blog_db.netdev_notifier);

	fpi_blog_bind_blog(0);

	fpi_proc_exit();
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,15,0))
	timer_delete(&fpi_blog_db.timer);
#else
	del_timer(&fpi_blog_db.timer);
#endif
	fpi_blog_table_flush();
	vfree(fpi_blog_db.table_p);
	idx_pool_exit(&fpi_blog_db.idx_pool);

	FPI_BLOG_INFO("Broadom Sample FPI Control Dataplane Unregistered!\n");
}

module_init(fpi_blog_init);
module_exit(fpi_blog_exit);
MODULE_DESCRIPTION("FPI_BLOG");
MODULE_VERSION("0.2beta");
MODULE_LICENSE("GPL");

