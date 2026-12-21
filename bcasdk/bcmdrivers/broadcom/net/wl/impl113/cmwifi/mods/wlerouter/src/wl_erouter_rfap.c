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
 * $Id: wl_erouter_rfap.c 879691 2026-09-28 23:57:45Z $
 */

#include <typedefs.h>
#if defined(CMWIFI) && defined(CMWIFI_EROUTER) && defined(CONFIG_BCM_RUNNER)
#include <linux/kernel.h>
#include <linux/kconfig.h>
#include <linux/netdevice.h>
#include <linux/etherdevice.h>
#include <linux/irqreturn.h>
#include <linux/spinlock.h>
#include <linux/kthread.h>
#include <linux/of.h>
#include <linux/sched.h>
#include <linux/time.h>
#include <linux/wait.h>
#include <linux/proc_fs.h>
#include <linux/if_ether.h>
#include <linux/bcm_media_gw/msgfifo.h>
#include <dqm.h>
#include <dqm_dev.h>
#include <dqnet.h>
#include <802.1d.h>
#include <rdpa_types.h>
#include <rdpa_cpu_helper.h>
#ifdef FIELD_GET
/* limit rdpa macro FIELD_GET use */
#undef FIELD_GET
#endif /* FIELD_GET */
#include <bcmutils.h>
#include <wl_erouter.h>
#include <linux/atomic.h>
#if defined(CONFIG_WLER_BUZZZ_BCG)
#include <asm/buzzz.h>
#endif /* CONFIG_WLER_BUZZZ_BCG */
#define MDQM
#ifdef MDQM
#include <mdqm.h>
#endif /* MDQM */

#define MAC_HDR_LEN	ETH_HLEN
#define USE_DQM_OFFLOAD
/* #define USE_TX_TASKLET  * when turned off, use kthreads */

/* The DQM arrays uninit value, 0 is valid. */
#define DQM_UNINIT_VALUE -1

#include <wler_utils.h>

#define DTS_WLER_WIFIDRVR_TO_HWDQM_PRI0_RX_Q		33
#define DTS_WLER_WIFIDRVR_TO_HWDQM_PRI1_RX_Q		33
#define DTS_WLER_WIFIDRVR_TO_HWDQM_PRI2_RX_Q		33
#define DTS_WLER_WIFIDRVR_TO_HWDQM_GST0_RX_Q		33
#define DTS_WLER_WIFIDRVR_TO_HWDQM_GST1_RX_Q		33
#define DTS_WLER_WIFIDRVR_TO_HWDQM_GST2_RX_Q		33
#define DTS_WLER_HWDQM_TO_WIFIDRVR_PRI0				56
#define DTS_WLER_HWDQM_TO_WIFIDRVR_PRI1				58
#define DTS_WLER_HWDQM_TO_WIFIDRVR_PRI2				60
#define DTS_WLER_HWDQM_TO_WIFIDRVR_GST0				56
#define DTS_WLER_HWDQM_TO_WIFIDRVR_GST1				58
#define DTS_WLER_HWDQM_TO_WIFIDRVR_GST2				60
#define DTS_HWDQM_BLOCK_NAME						"cpucomm"

#define FPM_POOL_CNT						2
#define MAX_RDPA_IF_SSIDS					16

#ifdef WL_FPM_IN_SKB
#include <wl_fpm_in_skb.h>
static fpm_in_skbuff_t	rx_fskb[MAX_SKB_RX_PKT_QUEUE_LEN];
static fpm_in_skbuff_t	tx_fskb[MAX_SKB_TX_PKT_QUEUE_LEN];
static fpm_in_skbuff_t fskb_rx_list[1];
static fpm_in_skbuff_t fskb_tx_list[1];
static int rx_list_cnt = 0;
static int tx_list_cnt = 0;
static int rx_list_overflow = 0;
static int tx_list_overflow = 0;
static spinlock_t rx_list_lock;
static spinlock_t tx_list_lock;
static struct sk_buff* wlerouter_get_skb_prealloc_pool(void *pdev, int dir);
static void wlerouter_deinit_fpm_in_skb(void);
static int wlerouter_invalid_recycle(struct sk_buff *skb);
#define	FPM_LIST_LOCK_INIT()	do { \
	spin_lock_init(&rx_list_lock); \
	spin_lock_init(&tx_list_lock); \
	} while (0)

#define	FPM_LOCK_LIST(d)	do { \
	if (d == FPM_IN_SKB_TX_LIST) \
		spin_lock_irqsave(&tx_list_lock, flags); \
	else \
		spin_lock_irqsave(&rx_list_lock, flags); \
	} while (0)

#define	FPM_UNLOCK_LIST(d)	do { \
	if (d == FPM_IN_SKB_TX_LIST) \
		spin_unlock_irqrestore(&tx_list_lock, flags); \
	else \
		spin_unlock_irqrestore(&rx_list_lock, flags); \
	} while (0)

#else /* !WL_FPM_IN_SKB */
#define GET_WLER_CNTXT(skb)	(skb + sizeof(struct sk_buff));
#endif /* WL_FPM_IN_SKB */

#if defined(CONFIG_BCM_FPM_TOKEN_MAGIC_MARKER)
#undef fpm_free_token
#ifdef _fpm_free_token_3
/* New SDK: route calls to _fpm_free_token_3 with return address & line number */
#define fpm_free_token(tok)	_fpm_free_token_3(tok, \
					(u32)(uintptr_t)__builtin_return_address(0), \
					__LINE__)
#else
/* Legacy SDK: fallback to 3-argument C function */
#define fpm_free_token(tok)	fpm_free_token(tok, \
					(u32)(uintptr_t)__builtin_return_address(0), \
					__LINE__)
#endif
#endif /* CONFIG_BCM_FPM_TOKEN_MAGIC_MARKER */

static int num_rdpa_if_ssid_per_radio = 8;
static u32 wlan_fap_id_list[NUM_WLIFS][MAX_RDPA_IF_SSIDS];

/* WiFi DHD and dqnet callbacks, and callouts
 *      registration struct dhd_erouter_cb, and dqnet_dhdol_info_t
 *      note legacy impl. casted, and on the stack in early DoR impl.
 *      struct alignment needs to be matched.
 *      Followings are used to decouple the matching alignments
 */
#if defined(BCM_DHD_RUNNER)
static dqnet_dhdol_info_t wl_dqnet_cbs[NUM_WLIFS][MAX_RDPA_IF_SSIDS];
#endif /* BCM_DHD_RUNNER */

static void
wl_erouter_init_fap_id_list(void)
{
	int i;
	int wlif;
	int ssid_idx;

	memset((void *)wlan_fap_id_list, 0, sizeof(wlan_fap_id_list));

	/*
	 * run time detection is needed for backward compatibility with
	 * older openbfc releases
	 * check if rdpa_types defined 8 or 16 ssid per radio
	 */
	if ((rdpa_if__number_of - rdpa_if_ssid23) > MAX_RDPA_IF_SSIDS)
	{
		/* rdpa_types exporst 16 ssid per radio */
		num_rdpa_if_ssid_per_radio = MAX_RDPA_IF_SSIDS;
	}
	else
		num_rdpa_if_ssid_per_radio = 8;

	ssid_idx = 0;
	for (wlif = 0; wlif < NUM_WLIFS; wlif++) {
		for (i = 0; i < num_rdpa_if_ssid_per_radio; i++) {
			wlan_fap_id_list[wlif][i] = rdpa_if_ssid0 + ssid_idx++;
		}
	}
}

#ifdef MDQM
static char *rx_primary_mdqm_list[NUM_WLIFS] = {
	"mdqmtx",
	"mdqmtx",
	"mdqmtx",
};
#else
static u32 rx_primary_dqm_list[NUM_WLIFS] = {
	DTS_WLER_WIFIDRVR_TO_HWDQM_PRI0_RX_Q,
	DTS_WLER_WIFIDRVR_TO_HWDQM_PRI1_RX_Q,
	DTS_WLER_WIFIDRVR_TO_HWDQM_PRI2_RX_Q
};

static u32 rx_guest_dqm_list[NUM_WLIFS] = {
	DTS_WLER_WIFIDRVR_TO_HWDQM_GST0_RX_Q,
	DTS_WLER_WIFIDRVR_TO_HWDQM_GST1_RX_Q,
	DTS_WLER_WIFIDRVR_TO_HWDQM_GST2_RX_Q
};
#endif /* !MDQM */

static u32 tx_primary_dqm_list[NUM_WLIFS] = {
	DTS_WLER_HWDQM_TO_WIFIDRVR_PRI0,
	DTS_WLER_HWDQM_TO_WIFIDRVR_PRI1,
	DTS_WLER_HWDQM_TO_WIFIDRVR_PRI2
};

#ifndef USE_DQM_OFFLOAD
static u32 tx_guest_dqm_list[NUM_WLIFS] = {
	DTS_WLER_HWDQM_TO_WIFIDRVR_GST0,
	DTS_WLER_HWDQM_TO_WIFIDRVR_GST1,
	DTS_WLER_HWDQM_TO_WIFIDRVR_GST2
};
#endif /* USE_DQM_OFFLOAD */
#define WLER_MAX_RECV_MSG_CNT		32
#define WLER_FPM_LOW_TOKEN_WATERMARK    (10*1024)
#if defined(DROP_PKT_BY_DSCP)
#include <bcmip.h>
#define WLER_DSCP_DROP_VO_THRSH	   (WLER_FPM_LOW_TOKEN_WATERMARK)
#define WLER_DSCP_DROP_VI_THRSH	   (WLER_FPM_LOW_TOKEN_WATERMARK+2*1024)
#define WLER_DSCP_DROP_BE_THRSH	   (WLER_FPM_LOW_TOKEN_WATERMARK+4*1024)
#define WLER_DSCP_DROP_BK_THRSH	   (WLER_FPM_LOW_TOKEN_WATERMARK+6*1024)
#endif /* DROP_PKT_BY_DSCP */

static u8 hwdqm_to_wifi_txqlo_msg_size;
static u8 wifi_to_hwdqm_rxqlo_msg_size;
static struct fpm_hw_info fpm_info;
static int token_pad_size;
static u32 fpm_virt_base[2];
static u32 fpm_virt_offset[2];
static u32 skb_sharedinfo_size;

/*
 * reusing some bit defines from bcmutils.h
 * file include has typedef conflict
 */
#define	NBBY	8	/* 8 bits per byte */
#define	setbit(a, i)	(((uint8 *)a)[(i) / NBBY] |= 1 << ((i) % NBBY))
#define	clrbit(a, i)	(((uint8 *)a)[(i) / NBBY] &= ~(1 << ((i) % NBBY)))
#define	isset(a, i)	(((const uint8 *)a)[(i) / NBBY] & (1 << ((i) % NBBY)))
#define	isclr(a, i)	((((const uint8 *)a)[(i) / NBBY] & (1 << ((i) % NBBY))) == 0)

/* keep track of rdpa_if allocations */
static u32 devifmap[NUM_WLIFS];

static struct net_device *ndevs0[MAX_RDPA_IF_SSIDS];
static struct net_device *ndevs1[MAX_RDPA_IF_SSIDS];
static struct net_device *ndevs2[MAX_RDPA_IF_SSIDS];

/*
 * Storage for packet counters. Include high priority, primary, and
 * all guest networks.
 */
static struct wler_pkt_mib pkt_mib[NUM_WLIFS][MAX_RDPA_IF_SSIDS];
static u32 wler_total_cloned_pkts;
static u32 wler_total_cloned_fails;

extern void *tx_primary_dqm_h[NUM_WLIFS];
#ifndef USE_DQM_OFFLOAD
extern void *tx_guest_dqm_h[NUM_WLIFS];
extern void *tx_hipri_dqm_h[NUM_WLIFS];
#endif /* !USE_DQM_OFFLOAD */

extern void *rx_primary_dqm_h[NUM_WLIFS];
extern void *rx_guest_dqm_h[NUM_WLIFS];

#ifdef MDQM
int rx_primary_mdqm_qid[NUM_WLIFS] = { [0 ... (NUM_WLIFS - 1)] = DQM_UNINIT_VALUE };
int rx_guest_mdqm_qid[NUM_WLIFS] = { [0 ... (NUM_WLIFS - 1)] = DQM_UNINIT_VALUE };
#endif /* MDQM */

static irqreturn_t rx_from_hwdqm_wlantx_q(void *q_h, void *context, u32 flags);
static struct dqm_cb hwdqm_wlantx_callback[NUM_WLIFS] =
{
	{ rx_from_hwdqm_wlantx_q, (void *)NULL },
	{ rx_from_hwdqm_wlantx_q, (void *)NULL },
	{ rx_from_hwdqm_wlantx_q, (void *)NULL }
};

static int get_ifindex(struct net_device *ndev);
static struct sk_buff* wlerouter_prep_skb(
	void *pdev, int len, struct sk_buff *skb, u8 *data_buf,
	u32 offset, u32 tok, u32 idx, u32 dir, bool internal_use);
static int BCMFASTPATH wl_erouter_process_q(
	int idx, struct net_device **ndevs, void *q_h,
	int budget, int sub_index);

#if defined(USE_TX_TASKLET)
static int wler_txwork_func(int ifindex, ulong data);
static void wler_txwork_thread0(ulong data);
static void wler_txwork_thread1(ulong data);
static void wler_txwork_thread2(ulong data);
#else
static int wler_txwork_func(int ifindex, void *data);
static int wler_txwork_thread0(void *data);
static int wler_txwork_thread1(void *data);
static int wler_txwork_thread2(void *data);
#endif /* !USE_TX_TASKLET */

typedef int (*xmit_fn_t)(struct sk_buff *skb, struct net_device *dev);
static xmit_fn_t xmit_fn[NUM_WLIFS] = {NULL};

#if defined(WLEROUTER_AS_MODULE)
#define WLER_PROC_FS				"driver/wler"
#define WLER_MONITOR				"wler_monitor"

static int def_xmit_fn(struct sk_buff *skb, struct net_device *dev)
{
	pr_err("WLEROUTER: Error: xmit_fn not registered for device %s\n", dev->name);
	wlerouter_free_skb(skb);
	return -1;
}
#else
#if defined(BCMDONGLEHOST)
extern int dhd_start_xmit(struct sk_buff *skb, struct net_device *dev);
#define def_xmit_fn				dhd_start_xmit

#define WLER_PROC_FS				"driver/dhder"
#define WLER_MONITOR				"dhder_monitor"

/* Rename to avoid kernel symbol conflict */
#define wler_dqnet_privdata_size		dhder_dqnet_privdata_size
#define wler_dump_pktskb			dhder_dump_pktskb
/* #define wler_is_native_buffer			dhder_is_native_buffer */
#define wlerouter_alloc_skb			dhderouter_alloc_skb
#define wler_clone_skbuf			dhder_clone_skbuf
#define wlerouter_free_skb			dhderouter_free_skb
#define wl_erouter_addif			dhd_erouter_addif
#define wl_erouter_delif			dhd_erouter_delif
#define wl_erouter_release			dhd_erouter_release
#define wl_erouter_start_rx			dhd_erouter_start_rx
#define wl_erouter_initialize			dhd_erouter_initialize
#define wl_erouter_start			dhd_erouter_start
#define wl_erouter_stop				dhd_erouter_stop
#else /* BCMDONGLEHOST */
extern int wl_start(struct sk_buff *skb, struct net_device *dev);
#define def_xmit_fn				wl_start
#define WLER_PROC_FS				"driver/wler"
#define WLER_MONITOR				"wler_monitor"
#endif /* BCMDONGLEHOST */
#endif /* WLEROUTER_AS_MODULE */

extern u32 fpm_incr_multicount(u32 token);
extern int dhd_wl_instances;

spinlock_t tx_lock0, tx_lock1, tx_lock2;
spinlock_t rx_lock;

#if defined(USE_TX_TASKLET)
static struct tasklet_struct wler_tx_tasklet[NUM_WLIFS]; /* tx tasklets */
#else
wait_queue_head_t rx_wq[NUM_WLIFS];
static struct task_struct *thread_cxt[NUM_WLIFS];
#endif /* !USE_TX_TASKLET */
static struct task_struct *kthread_monitor = NULL;

atomic_t rx_pkt_avail[NUM_WLIFS];

#ifdef PKTC
/* Packet chaining buffer list array. One for each WL instance */
pktc_chain_t global_chain_list[NUM_WLIFS][MAX_HOT_CACHE_ENTRIES];
#endif /* PTKC */

static struct proc_dir_entry *wler_proc_fs = NULL;
static struct proc_dir_entry *wler_config_proc_fs = NULL;
static ssize_t wler_read_pkt_stats(
	struct file *filp, char __user *buffer, size_t length, loff_t *data);
static ssize_t wler_read_config(
	struct file *filp, char __user *buffer, size_t length, loff_t *data);
static ssize_t wler_write_config(
	struct file *filp, const char __user *buffer, size_t length, loff_t *data);

static int wler_fpm_low_token_watermark = WLER_FPM_LOW_TOKEN_WATERMARK;
#if defined(DROP_PKT_BY_DSCP)
static int wler_fpm_vo_drop_threshold = WLER_DSCP_DROP_VO_THRSH;
static int wler_fpm_vi_drop_threshold =	WLER_DSCP_DROP_VI_THRSH;
static int wler_fpm_be_drop_threshold = WLER_DSCP_DROP_BE_THRSH;
static int wler_fpm_bk_drop_threshold = WLER_DSCP_DROP_BK_THRSH;
#endif /* DROP_PKT_BY_DSCP */
static int wler_max_chained_pkts = WLER_MAX_CHAINED_PKTS;
static int wler_pkt_budget = PACKET_BUDGET;

static bool wler_data_path_enable[FPM_POOL_CNT];
static bool wler_data_path_enable_old[FPM_POOL_CNT];

static inline int
wler_fpm_state_callback(struct notifier_block *self, unsigned long event, void *ctx)
{
	struct fpm_notifier_info *info = (struct fpm_notifier_info *) ctx;

	if (!info) {
		pr_err("WLER: info is NULL\n");
		return 0;
	}

	if (info->pool >= FPM_POOL_CNT) {
		pr_err("WLER: Pool%d out of range\n", info->pool);
		return 0;
	}

	switch (event) {
	case FPM_EVENT_XOFF:
		pr_debug("WLER: FPM Pool %d: XOFF state\n", info->pool);
		wler_data_path_enable[info->pool] = false;
		break;
	case FPM_EVENT_XON:
		pr_debug("WLER: FPM Pool %d: XON state\n", info->pool);
		wler_data_path_enable[info->pool] = true;
		break;
	}
	return 0;
}

static struct notifier_block wler_nb_fpm = {
		.notifier_call = wler_fpm_state_callback
};

/*
 * Returns the number of extra pad bytes that are used by the CMWIFI_EROUTER
 * shim module to hold extra context data.
 */
int wler_dqnet_privdata_size(void)
{
	return dqnet_priv_data_size();
}
EXPORT_SYMBOL(wler_dqnet_privdata_size);

/* Physical to Virtual/ Virtual to Physical memory pointer converters. */
u32 wler_phys(u32 adr)
{
	if (!fpm_virt_base[1] || adr < fpm_virt_base[1])
		return (adr - fpm_virt_offset[0]);
	else
		return (adr - fpm_virt_offset[1]);
}

u32 wler_virt(u32 adr)
{
	if (!fpm_virt_base[1] || adr < fpm_info.pool_base[1])
		return (adr + fpm_virt_offset[0]);
	else
		return (adr + fpm_virt_offset[1]);
}

/*
 * Debug print for the skb structure.
 *	p is a sk_buff structure
 *	num_data_bytes is the number of skb->data bytes to print
 */
void wler_dump_pktskb(void *p, int num_data_bytes, int head_adj, const char *caller)
{
	unsigned char *pData;
	struct sk_buff *skb = (struct sk_buff *)p;
	u32 *wler_cntxt = (u32 *)GET_WLER_CNTXT((u32)skb);

	pr_debug("SKB Raw Dump: Caller = %s\n", caller);
	pr_debug("    skb: %08x\n", (u32)skb);
	pr_debug("    skb->len: %d\n", skb->len);
	pr_debug("    skb->truesize: %d\n", skb->truesize);
	pr_debug("    skb->prev: %08x\n", (u32)skb->prev);
	pr_debug("    skb->next: %08x\n", (u32)skb->next);
	pr_debug("    skb->head: %08x\n", (u32)skb->head);
	pr_debug("    skb->data: %08x, data-head = %d\n", (u32)skb->data,
		((u32)skb->data - (u32)skb->head));
	pr_debug("    skb->tail: %08x, tail-data = %d\n", (u32)skb->tail,
		((u32)skb->tail - (u32)skb->data));
	pr_debug("    skb->end: %08x, end-tail = %d\n", (u32)skb->end,
		((u32)skb->end - (u32)skb->tail));
	pr_debug("    skb->mac_header = %08x\n", (u32)skb->mac_header);

	pr_debug("    SKB size: %d\n", ALIGN(sizeof(struct sk_buff), sizeof(u32)));
	pr_debug("    SHINFO size: %d\n", ALIGN(sizeof(struct skb_shared_info), sizeof(u32)));
	pr_debug("    NET_SKB_PAD size: %d\n", NET_SKB_PAD);
	pr_debug("    skb->shinfo: %08x\n", (u32)skb_shinfo(skb));
	pr_debug("    wler_context = %08x\n", (u32)wler_cntxt);
	pr_debug("    wler_context[0] = %08x\n", (u32)wler_cntxt[0]);
	pr_debug("    wler_context[1] = %08x\n", (u32)wler_cntxt[1]);
	pr_debug("\n Orig Token = %08x, Start of Buffer = %08x\n",
		(u32)(wler_cntxt[0]), (u32)fpm_token_to_buffer((u32)wler_cntxt[0]));

	/* Some calls to dump occur after the MAC header has been offset. Adjust
	 * the data start location for this.
	 */
	pData = (unsigned char *)((unsigned int)skb->data - head_adj);

	pr_debug("DEST MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
		pData[0], pData[1], pData[2], pData[3], pData[4], pData[5]);
	pr_debug("SRC MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
		pData[6], pData[7], pData[8], pData[9], pData[10], pData[11]);
	pr_debug("PORT: %02x%02x\n", pData[12], pData[13]);

	if (num_data_bytes) {
		pr_debug("    Raw Packet Data:\n");
		print_hex_dump_bytes("", DUMP_PREFIX_NONE, pData, num_data_bytes + head_adj);
	}
}
EXPORT_SYMBOL(wler_dump_pktskb);

/*
 * Use the netdevice interface name to determine the
 * driver instance interface ID.
 */
static int get_ifindex(struct net_device *ndev)
{
	int ifindex = -1;
	int ifindex_idx = 0;

	if (strstr(ndev->name, "wds")) { /* wdsx.x */
		ifindex_idx = strlen("wds");
	}
	else /* wlx.x */
		ifindex_idx = strlen("wl");

	switch (ndev->name[ifindex_idx]) {
	case '0':
		ifindex = 0;
		break;
	case '1':
		ifindex = 1;
		break;
	case '2':
		ifindex = 2;
		break;
	default:
		pr_err("%s: ERROR: wl_erouter get_ifindex invalid ifindex! %d\n",
			__func__, ifindex);
		break;
	}
	return ifindex;
}

/*
 * Checks to see if a buffer address is within the FPM pool memory range.
 * If it is, we are dealing with a native buffer, not a system
 * allocated buffer
 *
 *  Returns 1 if true, 0 if false.
 */
int wler_is_native_buffer(void *skb_in, u32 addr)
{
	struct sk_buff *skb = (struct sk_buff *)skb_in;
	int is_fpm;

	if (skb) {
		addr = (u32)skb->head;
	}

	is_fpm = fpm_is_fpm_buf_wler((void *)addr);

	return is_fpm;
}
EXPORT_SYMBOL(wler_is_native_buffer);

/*
 * Allocates a FPM buffer for use when transmitting or receiving packets via
 * the WIFI driver. This call will allocate the entire buffer and the prepare
 * the SKB located after the data space.
 *
 * Args:
 *	- pdev - network device context struct
 *	- len does not include offset or pad bytes
 *
 * Returns:
 *	- Prepared data buffer with attach skb and WLER data space.
 */
struct sk_buff* wlerouter_alloc_skb(void *pdev, int len, bool internal_use)
{
	u8 *buf;
	struct sk_buff *skb;
	u32 offset;
	u32 tok;
	u32 total_alloc_size;

	pr_debug("%s: -->\n", __func__);

	/* make all non rxfill allocs to uniform 2048 token buffer alloc */
	if (len < ETH_FRAME_LEN)
		len = ETH_FRAME_LEN;

	/* Get an FPM buffer with hdr offset and skb area + orig token. */
	if (!internal_use) {
		/* These are used by WLAN RX. The header space is already included. */
		offset = 0;
	} else {
		/* These are used by WLAN TX. The header space NOT is already included. */
		offset = fpm_info.net_buf_head_pad;
	}

	total_alloc_size = SKB_DATA_ALIGN(offset + len);
#if !defined(WL_FPM_IN_SKB)
	/* alloc for skb in fpm buffer */
	total_alloc_size += token_pad_size;
#endif /* WL_FPM_IN_SKB */
	tok = fpm_alloc_token(total_alloc_size);
	if (tok) {
		buf = fpm_token_to_buffer(tok);
	}
	else {
		pr_err("%s: Error alloc token failed!\n", __func__);
		return NULL;
	}

#if !defined(WL_FPM_IN_SKB)
	/* Map SKB->data to FPM start. */
	skb = (struct sk_buff *)((u32)&buf[SKB_DATA_ALIGN(len + offset) + skb_sharedinfo_size]);
	skb = PTR_ALIGN(skb, sizeof(u32));
#else /* WL_FPM_IN_SKB */
	skb = wlerouter_get_skb_prealloc_pool(pdev, WL_DIR_RX);
	if (!skb)
		return NULL;
#endif /* !WL_FPM_IN_SKB */
	wlerouter_prep_skb(pdev, len, skb, buf, offset, tok, 0, WL_DIR_RX, internal_use);

	return skb;
}
EXPORT_SYMBOL(wlerouter_alloc_skb);

/*
 * Initializes an SKB structure for use by the WIFI driver for transmitting
 * data packets.
 * Notes:
 *	- len does not include offset or pad bytes
 *	- skb is located in the tail pad area of the buffer
 */
struct sk_buff* wlerouter_prep_skb(
	void *pdev, int len, struct sk_buff *skb,
	u8 *buf, u32 offset, u32 tok, u32 idx,
	u32 dir, bool internal_use)
{
	u32 *wler_cntxt;
	struct skb_shared_info *shinfo;

	pr_debug("%s: --> %px\n", __func__, buf);
#if defined(WL_FPM_IN_SKB)
	skb->truesize = SKB_DATA_ALIGN(offset + len);
#else /* !WL_FPM_IN_SKB */
	memset(skb, 0, offsetof(struct sk_buff, tail));
	/* token pad size is to account for skb in fpm buffer */
	skb->truesize = (SKB_DATA_ALIGN(offset + len) + token_pad_size);
#endif /* WL_FPM_IN_SKB */

#ifdef PKTC
	/* This space is used by the WLAN driver for some packet chain context */
	memset((void *)&skb->cb[0], 0, 48);
	PKTSETCLINK(skb, NULL);
	PKTCCLRATTR(skb);
#endif /* PTKC */

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 0))
	refcount_set(&skb->users, 1);
#else
	atomic_set(&skb->users, 1);
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(5, 4, 0) */

	skb->head = &buf[0];
	skb->data = skb->head;
	skb->tail = skb->data;
	skb->len = 0;
	skb->end = skb->tail + SKB_DATA_ALIGN(len + offset);

	skb->mac_header = (typeof(skb->mac_header))~0U;
	skb->transport_header = (typeof(skb->transport_header))~0U;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 18, 0))
	skb->alloc_cpu = raw_smp_processor_id();
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(5, 18, 0) */

	skb->cloned = 0;
	skb->next = NULL;
	skb_reserve(skb, offset);

	shinfo = skb_shinfo(skb);
	memset(shinfo, 0, offsetof(struct skb_shared_info, dataref));
	atomic_set(&shinfo->dataref, 1);
#if ((LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 31)) && (LINUX_VERSION_CODE <= \
	KERNEL_VERSION(4, 15, 0)))
	kmemcheck_annotate_variable(shinfo->destructor_arg);
#endif /* 2.6.31 <= LINUX_VERSION_CODE <= 4.15.0 */
	skb->dev = pdev;

	/* Save off original token. */
	wler_cntxt = (u32 *)GET_WLER_CNTXT((u32)skb);
	wler_cntxt[0] = tok;
	wler_cntxt[1] = (WLER_CNTXT_TAG & CONTEXT_MASK);

	/*
	 * Add special tag in TX for stat keeping.
	 * The top byte is used to hold interface ID and WLAN traffic direction.
	 * This is used to track per-direction packet stats.
	 */
	if (dir == WL_DIR_TX)
		wler_cntxt[1] |= (((WL_DIR_TX << DIR_NIBBLE_SHIFT) & 0xf0000000) |
				((idx & 0x0f) << IF_NIBBLE_SHIFT));
	else
		wler_cntxt[1] &= ~0xff000000;

	pr_debug("%s: <--\n", __func__);
	return skb;
}

/*
 * Make a copy of the SKB into a newly allocated FPM buffer.
 * This function makes a complete copy of the packet and sets up
 * all skb fields associated with it. The original packet is not
 * touched.
 *
 * Args:
 *	- p is the SKB buffer to clone
 * Returns:
 *	- copied SKB in newly allocated buffer.
 */
void* wler_clone_skbuf(void *p)
{
	struct sk_buff *new_skb = NULL;
	struct sk_buff *skb = (struct sk_buff *)p;
	u32 *wler_cntxt;
	u32 skb_head_size = 0;
	u32 skb_tail_size = 0;
	u32 copy_len = 0;
	/* u32 tok; */

	pr_debug("%s: -->\n", __func__);
	if (skb) {
		/* Sanity check the source - see if it is an FPM allocated buffer */
		if (wler_is_native_buffer((void *)skb, 0)) {
			wler_cntxt = (u32 *)GET_WLER_CNTXT((u32)skb);
			if ((wler_cntxt[1] & CONTEXT_MASK) != (WLER_CNTXT_TAG & CONTEXT_MASK)) {
				pr_err("%s: ERROR: FPM buffer with no context skb=%px.\n",
					__func__, skb);
				pr_err("%s: ERROR: skb->head=%px, skb->data=%px, skb->len=%d\n",
					__func__, skb->head, skb->data, skb->len);
				wler_dump_pktskb((void *)skb, 32, 0, __func__);
				return NULL;
			}

#if !defined(WL_FPM_IN_SKB)
			/*
			 * Copy everything in the buffer up to the SKB pointer itself.
			 * This would include head + data + shinfo space. Any FPM based
			 * SKB should be located inside of the FPM buffer itself after
			 * all other data.
			 */
			copy_len = ((u32)skb - (u32)skb->head);
#else /* WL_FPM_IN_SKB */
			copy_len = ((u32)skb->end - (u32)skb->head);
#endif /* !WL_FPM_IN_SKB */

			/* Account for head bytes on top of regular header offset. */
			skb_head_size = ((u32)skb->data - (u32)skb->head);
			skb_tail_size = ((u32)skb->end - (u32)skb->tail);
			/* Internally alloc'ed SKBs already have a 240 byte header offset,
			 * but we need more.
			 */
			new_skb = wlerouter_alloc_skb(skb->dev, copy_len, false);
			if (new_skb) {
				memcpy((u8 *)(new_skb->head), (u8 *)((u32)skb->head), copy_len);

				new_skb->data = (new_skb->head + skb_head_size);
				new_skb->len = skb->len;
				new_skb->tail = new_skb->data + new_skb->len;
				new_skb->end = (new_skb->tail + skb_tail_size);
			} else {
				wler_total_cloned_fails++;
				return NULL;
			}
		} else {
			pr_err("%s: got a non-FPM buffer to copy!\n", __func__);
			return NULL;
		}
	}

	wler_total_cloned_pkts++;
	pr_debug("%s: <--\n", __func__);
	return (void *)new_skb;
}
EXPORT_SYMBOL(wler_clone_skbuf);

/*
 * Checks to see if a SKB structure was allocated from the FPM pool.
 * If so, it returns the entire FPM buffer back to the pool. If not,
 * the function returns -1 so that the caller can handle the free.
 */
int wlerouter_free_skb(struct sk_buff *skb)
{
	u32 *wler_cntxt;
	struct wler_pkt_mib *mib = NULL;
	u32 tok;
#ifdef PKTC
	struct sk_buff *skb_next = NULL;
#endif /* PTKC */

	pr_debug("%s: -->\n", __func__);

#ifdef PKTC
	/*
	 * If packet chaining is enabled, we may get a multi-pkt list to
	 * free. Iterate the chain in that case.
	 */
	do {
		/*
		 * Get the next packet in the chain, if any. We need to
		 * save it here because we need to use it after we've invalidated
		 * the cache and can no longer access the FPM.
		 */
		skb_next = PKTCLINK(skb);
#endif /* PTKC */
#if !defined(WL_FPM_IN_SKB)
		if (wler_is_native_buffer((void *)skb, 0)) {
#else
		/* enforce recycle check to filter, system buffers can be 'skb' in fpm */
		if (wler_is_native_buffer((void *)skb, 0) &&
			(skb->recycle == wlerouter_invalid_recycle)) {
#endif /* WL_FPM_IN_SKB */
			wler_cntxt = (u32 *)GET_WLER_CNTXT((u32)skb);
			tok = wler_cntxt[0];
			if ((wler_cntxt[1] & CONTEXT_MASK) != (WLER_CNTXT_TAG & CONTEXT_MASK)) {
				pr_err("%s: ERROR: FPM buffer with no context skb=%px.\n",
					__func__, skb);
				pr_err("%s: ERROR: skb->head=%px, skb->data=%px, skb->len=%d\n",
					__func__, skb->head, skb->data, skb->len);
				wler_dump_pktskb(skb, 32, 0, __func__);
#ifdef PKTC
				return 0; /* drop the packet chain if there is packet corruption */
#endif /* PTKC */
			}

			/* Update counter for TXs on this interface */
			if ((wler_cntxt[1] >> IF_NIBBLE_SHIFT) & 0xf0) {
				mib = &pkt_mib[
					((wler_cntxt[1] >> IF_NIBBLE_SHIFT) & 0x0f) % NUM_WLIFS][0];
				mib->wler_total_frees++;
			}

			if (!(tok & 0x80000000))
				pr_err("ERROR(1): TOK = %08x\n", tok);
			else
			{

				/*
				 * Make sure we invalidate cache before freeing.
				 * This prevents later victimization corruptions when the FPM is
				 * re-used.
				 *
				 * *** Don't access the FPM after the invalidation! ***
				 */
				fpm_invalidate_token(tok, 0, 0, 0);
				fpm_free_token(tok);
			}
#if defined(WL_FPM_IN_SKB)
			/* skb recycle for WL_IN_FPM_CASE */
			wlerouter_free_skb_header(skb);
#endif /* WL_FPM_IN_SKB */
		} else {
			pr_debug("%s: Free called on non-FPM buffer!\n", __func__);
			dev_kfree_skb(skb);
			if (skb_next) {
				pr_err("%s:received non FPM buffer chain: not expected\n",
					__func__);
				skb_next = NULL;
			}
		}

#ifdef PKTC
		/*
		 * Can't reference current SKB anymore because we already
		 * invalidated the cache.
		 */
		skb = skb_next;
	} while (skb);
#endif /* PTKC */

	pr_debug("%s: <--\n", __func__);
	return 0;
}
EXPORT_SYMBOL(wlerouter_free_skb);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0))
static const struct proc_ops wler_proc_ops = {
	.proc_read	= wler_read_pkt_stats,
};

static const struct proc_ops wler_config_proc_ops = {
	.proc_read	= wler_read_config,
	.proc_write	= wler_write_config,
};
#else
static const struct file_operations wler_proc_ops = {
	.owner	= THIS_MODULE,
	.read	= wler_read_pkt_stats,
};

static const struct file_operations wler_config_proc_ops = {
	.owner	= THIS_MODULE,
	.read	= wler_read_config,
	.write	= wler_write_config,
};
#endif /* LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)) */

/*
 * Thread to monitor wler_data_path_enable stuck condition.
 * When wler_data_path_enable is FALSE for 1 min,
 * the thread will reset wler_data_path_enable to TRUE.
 */
static int
wler_monitor_thread(void *data)
{
	int count;

	while (1) {
		for (count = 0; count < FPM_POOL_CNT; count++) {
			if ((wler_data_path_enable[count] == false) &&
				(wler_data_path_enable_old[count] == false)) {
				pr_debug("\n\n%s set wler_data_path_enable to TRUE\n",
					__FUNCTION__);
				wler_data_path_enable[count] = true;
			}

			wler_data_path_enable_old[count] = wler_data_path_enable[count];
			pr_debug("\n\n %s wler_data_path_enable=%d, wler_data_path_enable_old=%d\n",
				__FUNCTION__,
				wler_data_path_enable[count],
				wler_data_path_enable_old[count]);
		}

		count = 0;
		while (count++ < 30) {
			if (kthread_should_stop()) {
				printk("%s stopping!\n", __FUNCTION__);
				return 0;
			}
			msleep_interruptible(2000);
		}
	}
	return 0;
}

/*
 * Called at WLAN driver init to setup any resources needed for
 * packet handling from WLAN driver to the FAP based routing
 * and acceleration system.
 *
 * Args: - None
 */
static int wl_erouter_initialized = 0;

int wl_erouter_initialize(void)
{
	int i;

	/* Call once */
	if (wl_erouter_initialized)
		return 0;

#if defined(WL_FPM_IN_SKB)
	wlerouter_init_fpm_in_skb();
#endif /* WL_FPM_IN_SKB */

	/* initialize def xmit_fn */
	for (i = 0; i < NUM_WLIFS; i++) {
		xmit_fn[i] = (void *)def_xmit_fn;
	}

	/* Clear WL shim MIB counters */
	memset((void *)pkt_mib, 0, sizeof(pkt_mib));

	/* clear global_chain_list */
	memset((void *)global_chain_list, 0, sizeof(global_chain_list));

	/* clear devifmap */
	memset((void *)devifmap, 0, sizeof(devifmap));

	wl_erouter_init_fap_id_list();

	wler_total_cloned_pkts = 0;
	wler_total_cloned_fails = 0;

	/* Get packet memory parameters from the FPM token driver. */
	fpm_get_hw_info(&fpm_info);
	fpm_virt_base[0] = (u32)fpm_buf_phys_to_virt(fpm_info.pool_base[0]);
	fpm_virt_base[1] = (u32)fpm_buf_phys_to_virt(fpm_info.pool_base[1]);
	fpm_virt_offset[0] = (fpm_virt_base[0] - fpm_info.pool_base[0]);
	fpm_virt_offset[1] = (fpm_virt_base[1] - fpm_info.pool_base[1]);
	token_pad_size = fpm_info.net_buf_tail_pad;
	skb_sharedinfo_size = (fpm_info.net_buf_tail_pad - WLER_CNTXT_SIZE -
			sizeof(struct sk_buff));
	printk("    FPM Virtual Base 0 is: %08x\n", fpm_virt_base[0]);
	printk("    FPM Virtual Base 1 is: %08x\n", fpm_virt_base[1]);
	printk("    FPM Virt/Phys Offset 0 is: %08x\n", fpm_virt_offset[0]);
	printk("    FPM Virt/Phys Offset 1 is: %08x\n", fpm_virt_offset[1]);
	printk("    FPM token_offset_size = %d\n", fpm_info.net_buf_head_pad);
	printk("    FPM token_pad_size = %d\n", token_pad_size);
	printk("    FPM Chunk Size = %d\n", fpm_info.chunk_size);
	printk("    SKB Buff Size = %d\n", sizeof(struct sk_buff));
	printk("    SKB Shared Info Size = %d\n", skb_sharedinfo_size);
	printk("    NET_SKB_PAD size: %d\n", NET_SKB_PAD);
	printk("    Max used shared info size = %d\n",
		offsetof(struct skb_shared_info, dataref));
	printk("    Max Token Alloc Size = %d\n",
		(2048 + fpm_info.net_buf_head_pad + token_pad_size));
#if defined(CONFIG_WLER_BUZZZ_BCG)
	buzzz_klog_reg(WLER_BUZZZ_BASE+1,  "wler::txwork_thread");
	buzzz_klog_reg(WLER_BUZZZ_BASE+2,  "wler::txwork_func");
	buzzz_klog_reg(WLER_BUZZZ_BASE+3,  "wler::process_q::preamble");
	buzzz_klog_reg(WLER_BUZZZ_BASE+4,  "wler::process_q::dqm_receive");
	buzzz_klog_reg(WLER_BUZZZ_BASE+5,  "wler::process_q::rdpa_cpu_rx_pd_get");
	buzzz_klog_reg(WLER_BUZZZ_BASE+6,  "wler::process_q::fpm_token_to_buffer");
	buzzz_klog_reg(WLER_BUZZZ_BASE+7,  "wler::process_q::fpm_invalidate_token");
	buzzz_klog_reg(WLER_BUZZZ_BASE+8,  "wler::process_q::rdpa_dest_ssid_to_subindex");
	buzzz_klog_reg(WLER_BUZZZ_BASE+9,  "wler::process_q::wlerouter_prep_skb");
	buzzz_klog_reg(WLER_BUZZZ_BASE+10, "dhd::start_xmit::preamble");
	buzzz_klog_reg(WLER_BUZZZ_BASE+11, "dhd::start_xmit::decl_stack_push");
	buzzz_klog_reg(WLER_BUZZZ_BASE+12, "dhd::start_xmit::general_lock");
	buzzz_klog_reg(WLER_BUZZZ_BASE+13, "dhd::start_xmit::skb_realign_headroom");
	buzzz_klog_reg(WLER_BUZZZ_BASE+14, "dhd::start_xmit::pktfrmnative");
	buzzz_klog_reg(WLER_BUZZZ_BASE+15, "dhd::start_xmit::dhd_wmf_psta");
	buzzz_klog_reg(WLER_BUZZZ_BASE+16, "dhd::start_xmit::dhd_sendpkt");
	buzzz_klog_reg(WLER_BUZZZ_BASE+17, "wler::process_q::pktc 1");
	buzzz_klog_reg(WLER_BUZZZ_BASE+18, "wler::process_q::pktc 2");
	buzzz_klog_reg(WLER_BUZZZ_BASE+19, "wler::process_q::pktc 3");
	buzzz_klog_reg(WLER_BUZZZ_BASE+20, "wler::process_q::pktc 4");
	buzzz_klog_reg(WLER_BUZZZ_BASE+21, "wler::process_q::pktc 5");
#endif /* CONFIG_WLER_BUZZZ_BCG */
	wl_erouter_initialized = 1;

	/* initialize xon/xoff enable */
	for (i = 0; i < FPM_POOL_CNT; i++) {
		wler_data_path_enable[i] = true;
		wler_data_path_enable_old[i] = true;
	}

	/* register wler Xon/Xoff notification callback */
	register_fpm_notifier(&wler_nb_fpm);
	return 0;
}
EXPORT_SYMBOL(wl_erouter_initialize);

#ifdef WLEROUTER_AS_MODULE
/*
 * Called to register a start_tx_fn callback instead of static
 * callback compiled in.
 */
int wl_erouter_start_tx_cb(struct net_device *dev, void *start_tx_fn)
{
	int ifindex = get_ifindex(dev);

	pr_debug("%s: Init called for ifindex: %d, name=%s\n", __func__, ifindex, dev->name);
	if ((ifindex < 0) || (ifindex >= NUM_WLIFS)) {
		pr_err("Error initializing wl%d\n", ifindex);
		return -1;
	}

	xmit_fn[ifindex] = start_tx_fn;
	return 0;
}
#endif /* WL_EROUTER_AS_MODULE */

/*
 * Called at WLAN driver init to setup any resources needed for
 * packet handling from WLAN driver to the HW based routing
 * and acceleration system.
 *
 * Args:
 *      - Linux network device context.
 */

int wl_erouter_start(struct net_device *dev, struct dhd_erouter_cb *cb)
{
	struct net_device **cur_devs;
#if !defined(USE_TX_TASKLET)
	char thread_name[32];
#endif /* !USE_TX_TASKLET */
	int ifindex = get_ifindex(dev);
#if defined(BCM_DHD_RUNNER)
	dqnet_dhdol_info_t *dqnet_cb = NULL;
#endif /* BCM_DHD_RUNNER */

	pr_debug("%s: Init called for ifindex: %d, name=%s\n", __func__, ifindex, dev->name);
	if (ifindex < 0)
		goto err_exit;

	/* The zero instance always holds the primary network. */
	if (ifindex == 0) {
		ndevs0[0] = dev;
		cur_devs = ndevs0;
	} else if (ifindex == 1) {
		ndevs1[0] = dev;
		cur_devs = ndevs1;
	} else {
		ndevs2[0] = dev;
		cur_devs = ndevs2;
	}

	atomic_set(&rx_pkt_avail[ifindex], 0);

	/* Create a wait queue for receive events. */
#if !defined(USE_TX_TASKLET)
	init_waitqueue_head(&rx_wq[ifindex]);
#endif /* !USE_TX_TASKLET */

#ifdef MDQM
	{
		struct mdqm_cb cb;
		cb.name = dev->name;
		cb.dev_id = 0;
		cb.ctx = dev;
		cb.handler = 0;
		rx_primary_mdqm_qid[ifindex] = mdqm_register(rx_primary_mdqm_list[ifindex], &cb);
		rx_primary_dqm_h[ifindex] = mdqm_to_dqm_h(rx_primary_mdqm_list[ifindex], 0);
		if (rx_primary_mdqm_qid[ifindex] < 0)
			goto err_exit;
		wifi_to_hwdqm_rxqlo_msg_size = ((struct dqm *)rx_primary_dqm_h[ifindex])->msg_size;
	}
	/* Set the guest dqm to the same as the primary */
	rx_guest_dqm_h[ifindex] = rx_primary_dqm_h[ifindex];
#else
	/* Primary network receive packet DQM registration. */
	if ((ifindex > 0) && (rx_primary_dqm_h[0])) {
		/* Queue for ifindex 0 was already set, so use it here */
		rx_primary_dqm_h[ifindex] = rx_primary_dqm_h[0];
		pr_debug("%s: rx_primary_dqm_h = %px - DQM %d\n", __func__,
			rx_primary_dqm_h[ifindex], rx_primary_dqm_list[ifindex]);
	} else if ((rx_primary_dqm_h[ifindex] = dqm_register(
							DTS_HWDQM_BLOCK_NAME,
							rx_primary_dqm_list[ifindex], NULL,
							&wifi_to_hwdqm_rxqlo_msg_size,
							DQM_F_RX)) == NULL) {
		goto err_exit;
	} else
		pr_debug("%s: rx_primary_dqm_h = %px - DQM %d\n", __func__,
			rx_primary_dqm_h[ifindex], rx_primary_dqm_list[ifindex]);

	/* Set the guest dqm to the same as the primary */
	rx_guest_dqm_h[ifindex] = rx_primary_dqm_h[ifindex];
	pr_debug("%s: rx_guest_dqm_h= %px - DQM %d\n", __func__,
		rx_guest_dqm_h[ifindex], rx_guest_dqm_list[ifindex]);
#endif /* MDQM */

	/* Hook the primary WLAN transmit and receive DQM services. */
	hwdqm_wlantx_callback[ifindex].context = (void *)cur_devs;
	tx_primary_dqm_h[ifindex] = dqm_register(
						DTS_HWDQM_BLOCK_NAME,
						tx_primary_dqm_list[ifindex],
						&hwdqm_wlantx_callback[ifindex],
						&hwdqm_to_wifi_txqlo_msg_size,
						(DQM_F_TX | DQM_F_RX));
	if (!tx_primary_dqm_h[ifindex])
		goto err_exit;
	else
		pr_debug("%s: tx_primary_dqm_h name = %px DQM %d\n", __func__,
			tx_primary_dqm_h[ifindex], tx_primary_dqm_list[ifindex]);

#ifndef USE_DQM_OFFLOAD
	/*
	 * If we are not using DQM offload services, we need additional
	 * DQM services since all packets from different sub-interfaces will
	 * use addtional Q's. Offload services use just one DQM per interface.
	 */

	/* Hook the guest WLAN High Priority transmit and recieve DQM services. */
	hwdqm_wlantx_callback[ifindex].context = (void *)cur_devs;
	tx_hipri_dqm_h[ifindex] = dqm_register(
						DTS_HWDQM_BLOCK_NAME,
						tx_hipri_dqm_list[ifindex],
						&hwdqm_wlantx_callback[ifindex],
						&hwdqm_to_wifi_txqhi_msg_size,
						(DQM_F_TX | DQM_F_RX));
	if (!tx_hipri_dqm_h[ifindex])
		goto err_exit;
	else
		pr_debug("%s: tx_hipri_dqm_h = %px\n\n", __func__,
			tx_hipri_dqm_h[ifindex]);

	/* Hook the guest WLAN Guest transmit and recieve DQM services. */
	hwdqm_wlantx_callback[ifindex].context = (void *)cur_devs;
	tx_guest_dqm_h[ifindex] = dqm_register(
						DTS_HWDQM_BLOCK_NAME,
						tx_guest_dqm_list[ifindex],
						&hwdqm_wlantx_callback[ifindex],
						&hwdqm_to_wifi_txqlo_msg_size,
						(DQM_F_TX | DQM_F_RX));
	if (!tx_guest_dqm_h[ifindex])
		goto err_exit;
	else
		pr_debug("%s: tx_guest_dqm_h = %px\n\n", __func__,
			tx_guest_dqm_h[ifindex]);
#endif /* !USE_DQM_OFFLOAD */

#ifdef PKTC
	/* Start the packet chaining helper module */
	wlerpktc_init();
#endif /* PKTC */
	/* Add the proc files for debug */
	{
#ifdef CMWIFI
		/* Create Proc entry only if it is null */
		if (wler_proc_fs == NULL) {
#endif /* CMWIFI */
			wler_proc_fs = proc_mkdir(WLER_PROC_FS, NULL);
			if (!wler_proc_fs) {
				pr_err("%s: Failed to create WLER PROC directory\n", __func__);
				return -1;
			}
			wler_proc_fs = proc_create(
					WLER_PROC_FS "/pkt_stats",
					0644, NULL, &wler_proc_ops);
			if (wler_proc_fs == NULL) {
				pr_err("%s: Failed to create pkt_stats\n", __func__);
				return -1;
			}
			wler_config_proc_fs = proc_create(
						WLER_PROC_FS "/wler_config",
						0644, NULL, &wler_config_proc_ops);
			if (wler_config_proc_fs == NULL) {
				pr_err("%s: Failed to create wler_config\n", __func__);
				return -1;
			}

#ifdef CMWIFI
		} else {
			pr_err("%s: WLER PROC directory already present\n", __func__);
		}
#endif /* CMWIFI */
	}
#if defined(BCM_DHD_RUNNER)
	dqnet_cb = &wl_dqnet_cbs[ifindex][PRIMARY_FAP_IF_ID];
	wler_wl2dqnet_cbs(cb, dqnet_cb);

#if defined(BCM_DHD_TX_ON_RUNNER) && defined(DQNET_DOR_API_V2)
	/* Open a connection to the DQNET network interface. */
	if (dqnet_wifi_open_ext2(dev, wlan_fap_id_list[ifindex][PRIMARY_FAP_IF_ID], 0,
		dqnet_cb) == 0) {
		/* registered successfully, sync */
		wler_dqnet2wl_cbs(cb, dqnet_cb);
		pr_err("%s: dqnet_wifi_open_ext2 dor v2 for ifindex=%d successfully\n",
			__func__, ifindex);
	}
	else
#endif /* BCM_DHD_TX_ON_RUNNER && DQNET_DOR_API_V2 */
	if (dqnet_wifi_open_ext(dev, wlan_fap_id_list[ifindex][PRIMARY_FAP_IF_ID], 0,
		dqnet_cb) < 0) {
#else
	if (dqnet_wifi_open(dev, wlan_fap_id_list[ifindex][PRIMARY_FAP_IF_ID], 0) < 0) {
#endif /* BCM_DHD_RUNNER */
		pr_err("%s: dqnet_wifi_open XX err ifindex=%d\n", __func__, ifindex);
		wl_erouter_release(ifindex);
		goto err_exit;
	}

	/*
	 * We need to spin up a kernel thread to handle
	 * deferred packet processing.
	 */
	if (ifindex == 0) {
#if !defined(USE_TX_TASKLET)
		strncpy(thread_name, "wler_thread0\0", 13);
		thread_cxt[ifindex] = kthread_create(
					wler_txwork_thread0,
					(void *)cur_devs,
					thread_name);
#else
		tasklet_init(&(wler_tx_tasklet[ifindex]), wler_txwork_thread0,
			(unsigned long)cur_devs);
#endif /* USE_TX_TASKLET */
	} else if (ifindex == 1) {
#if !defined(USE_TX_TASKLET)
		strncpy(thread_name, "wler_thread1\0", 13);
		thread_cxt[ifindex] = kthread_create(
					wler_txwork_thread1,
					(void *)cur_devs,
					thread_name);
#else
		tasklet_init(&(wler_tx_tasklet[ifindex]), wler_txwork_thread1,
			(unsigned long)cur_devs);
#endif /* USE_TX_TASKLET */
	} else {
#if !defined(USE_TX_TASKLET)
		strncpy(thread_name, "wler_thread2\0", 13);
		thread_cxt[ifindex] = kthread_create(
					wler_txwork_thread2,
					(void *)cur_devs,
					thread_name);
#else
		tasklet_init(&(wler_tx_tasklet[ifindex]), wler_txwork_thread2,
			(unsigned long)cur_devs);
#endif /* USE_TX_TASKLET */
	}

#if !defined(USE_TX_TASKLET)
	/* Wake up the thread. */
	if (thread_cxt[ifindex])
		wake_up_process(thread_cxt[ifindex]);

#endif /* !USE_TX_TASKLET */

	if (kthread_monitor == NULL) {
		kthread_monitor = kthread_run(wler_monitor_thread, NULL, WLER_MONITOR);
		if (IS_ERR(kthread_monitor))
			kthread_monitor = NULL;
	}

	pr_debug("%s: <--\n", __func__);
	return 0;

err_exit:
	pr_err("Error initializing wl%d\n", ifindex);
	return -1;
}
EXPORT_SYMBOL(wl_erouter_start);

/*
 * To tear down resources of the primary radio corresponding to the given index.
 *
 * Args:
 *      - radio index.
 */
int
wl_erouter_stop(int wlan_index,  struct dhd_erouter_cb *cb)
{
	int ret;
	struct net_device **cur_devs;

	if (wlan_index == 0) {
		cur_devs = ndevs0;
	} else if (wlan_index == 1) {
		cur_devs = ndevs1;
	} else {
		cur_devs = ndevs2;
	}

	if (kthread_monitor != NULL) {
		kthread_stop(kthread_monitor);
		kthread_monitor = NULL;
	}

	if (cur_devs[0] == NULL) {
		pr_err("%s: wl%d is not initializd\n", __FUNCTION__, wlan_index);
		return 0;
	}

	ret = dqnet_wifi_close(cur_devs[0]);
	if (ret == 0) {
#if !defined(USE_TX_TASKLET)
		atomic_set(&rx_pkt_avail[wlan_index], 1);
		kthread_stop(thread_cxt[wlan_index]);
		wake_up_interruptible(&rx_wq[wlan_index]);
#endif /* USE_TX_TASKLET */
		cur_devs[0] = NULL;
	}
	return ret;
}
EXPORT_SYMBOL(wl_erouter_stop);

/*
 * Opens a channel in the DQNET for tx/rx of unaccelerated traffic.
 * This function is called by the WL driver when guest networks are added
 * to the system.
 *
 * Args:
 *      - Linux network device structure for new IF
 *      - WIFI driver instance ID
 *      - WIFI Interface sub-id
 * Returns:
 *      - (-1) if fail, (0) if success.
 */
int wl_erouter_addif(struct net_device *dev, int wlan_index, int subid,
	struct dhd_erouter_cb *cb)
{
	int status = -1;
	struct net_device **cur_devs;
#if defined(BCM_DHD_RUNNER)
	dqnet_dhdol_info_t *dqnet_cb = NULL;
#endif /* BCM_DHD_RUNNER */

	pr_debug("%s: --> wlan_index %d subid %d \n", __func__, wlan_index, subid);
	/* The zero instance always holds the primary network. */
	if (wlan_index == 0) {
		cur_devs = ndevs0;
	} else if (wlan_index == 1) {
		cur_devs = ndevs1;
	} else {
		cur_devs = ndevs2;
	}

	if (subid >= num_rdpa_if_ssid_per_radio) {
		pr_err("%s: ERROR: guest network ID (%d) exceeds maximum allowed!\n",
			__func__, subid);
		return status;
	} else if (subid < 1) {
		pr_err("%s: ERROR: guest network ID (%d) is less than minimum allowed!\n",
			__func__, subid);
		return status;
	}

	// get a free interface slot for wds
	if (strstr(dev->name, "wds")) {
		int pos;
		// skip primary slot
		for (pos = 1; pos < num_rdpa_if_ssid_per_radio; pos++) {
			if (isclr(&devifmap[wlan_index], pos)) {
				subid = pos;
				break;
			}
		}
		if (pos == num_rdpa_if_ssid_per_radio)
			return status;
	}

	if (!isclr(&devifmap[wlan_index], subid)) {
		pr_err("%s: ERROR: attempt to reuse ID (%d) for interface(%s)!\n",
			__func__, subid, dev->name);
		return status;
	}

	printk("%s: reserving id(%d) for interface(%s)\n", __func__, subid, dev->name);
	setbit(&devifmap[wlan_index], subid);

#if defined(BCM_DHD_RUNNER)
	dqnet_cb = &wl_dqnet_cbs[wlan_index][subid];
	wler_wl2dqnet_cbs(cb, dqnet_cb);

#if defined(BCM_DHD_TX_ON_RUNNER) && defined(DQNET_DOR_API_V2)
	if ((status = dqnet_wifi_open_ext2(dev, wlan_fap_id_list[wlan_index][subid], 0,
		dqnet_cb)) == 0) {
		cur_devs[subid] = dev;

		/* update callouts, only DQNET_DOR_API_V2+ support */
		wler_dqnet2wl_cbs(cb, dqnet_cb);

		pr_err("%s: dqnet_wifi_open_ext2 for wlan_index=%d subif=%d successfully\n",
			__func__, wlan_index, subid);
	}
	else
#endif /* BCM_DHD_TX_ON_RUNNER && DQNET_DOR_API_V2 */
	if ((status = dqnet_wifi_open_ext(dev, wlan_fap_id_list[wlan_index][subid], 0,
		(dqnet_dhdol_info_t *)cb)) == 0)
#else
	if ((status = dqnet_wifi_open(dev, wlan_fap_id_list[wlan_index][subid], 0)) == 0)
#endif /* BCM_DHD_RUNNER */
		cur_devs[subid] = dev;
	if (netif_queue_stopped(cur_devs[0])) {
		pr_debug("%s:%s restarting stopped netif queue.\n", __FUNCTION__, dev->name);
		netif_start_queue(cur_devs[0]);
	}

	/* no error return subid */
	return (status != -1) ? subid : -1;

}
EXPORT_SYMBOL(wl_erouter_addif);

int wl_erouter_delif(int wlan_index, int subid, struct dhd_erouter_cb *cb)
{
	int status = -1;
	struct net_device **cur_devs;

	pr_debug("%s: -->\n", __func__);
	/* The zero instance always holds the primary network. */
	if (wlan_index == 0)
		cur_devs = ndevs0;
	else if (wlan_index == 1)
		cur_devs = ndevs1;
	else
		cur_devs = ndevs2;

	if (subid >= num_rdpa_if_ssid_per_radio) {
		pr_err("%s: ERROR: guest network ID exceeds maximum allowed!\n",
			__func__);
		return status;
	} else if (subid < 1) {
		pr_err("%s: ERROR: guest network ID (%d) is less than minimum allowed!\n",
			__func__, subid);
		return status;
	}

	if (cur_devs[subid] != NULL && (status = dqnet_wifi_close(cur_devs[subid])) == 0) {
		cur_devs[subid] = NULL;
	}

	clrbit(&devifmap[wlan_index], subid);

	pr_debug("%s: <--\n", __func__);
	return status;
}
EXPORT_SYMBOL(wl_erouter_delif);

/*
 * Enable packet handling interrupts for the specified DQM service.
 */
int BCMFASTPATH wl_erouter_start_rx(struct net_device *ndev)
{
	int ifindex;

	pr_debug("%s: -->\n", __func__);
	if (unlikely((ifindex = get_ifindex(ndev)) < 0))
		return -1;

	pr_debug("wl%d: enabling rx interrupts dqm name=%px\n", ifindex, tx_primary_dqm_h[ifindex]);

#ifndef USE_DQM_OFFLOAD
	dqm_enable_rx_cb(tx_hipri_dqm_h[ifindex]);
	dqm_enable_rx_cb(tx_guest_dqm_h[ifindex]);
#endif /* ! USE_DQM_OFFLOAD */
	dqm_enable_rx_cb(tx_primary_dqm_h[ifindex]);

	pr_debug("%s: <--\n", __func__);
	return 0;
}

/* EXPORT_SYMBOL (wl_erouter_start_rx); */

/*
 * This function intercepts calls from the WLAN driver to the
 * Linux network stack receive function. It will package the
 * packet into an FPM buffer and send it to the FAP for
 * acceleration and routing.
 *
 * Args:
 *      - WLAN driver instance
 *      - WLAN driver sub-interface ID
 *      - Received SKB structure from WLAN driver
 */
void BCMFASTPATH
wlan_to_linux_rx_hook(int wlan_index, int subid_index, struct sk_buff *skb)
{
	u32 msgdata[4];
	u32 msglen;
	u32	*wler_cntxt;
	u32 src_token;
	u32 data_len;
	u32 buf_start;
	u32 data_offset;
	int ifindex = wlan_index;
	struct sk_buff *new_skb;
	struct sk_buff *curr_skb;
	int mac_id;
	int start_adj = MAC_HDR_LEN;
	int status = 0;
	struct wler_pkt_mib *mib;
	rdpa_cpu_tx_info_t tx_info;
	int runt_pad_len;
#ifdef PKTC
	int rx_chain_cnt = 0;
	struct sk_buff *skb_next = NULL;
#endif /* PKTC */

	pr_debug("-->: wlanidx=%d subidx=%d\n", ifindex, subid_index);

	if (unlikely(!skb)) {
		pr_err("wlan_to_linux_rx_hook() skb is NULL\n");
		return;
	}

	if (subid_index == 0)
		mib = &pkt_mib[ifindex][0];
	else
		mib = &pkt_mib[ifindex][subid_index];

#ifdef PKTC
	/* If packet chaining is enabled, we might get a linked list of packets. */
	do {
		/* Chained packet data starts at a different point since there
		 * is no WLAN header on packets after the first one.
		 */
		if (rx_chain_cnt > 0)
			start_adj = 0;

		/*
		 * Get the next packet in the chain, if any. We need to get it now and
		 * save it or else we'll be accessing the FPM after the flush & invalidation.
		 */
		skb_next = PKTCLINK(skb);
#endif /* PKTC */
		curr_skb = skb;

		/*
		* Check for buffers from the FPM pool. If not from the pool,
		* e.g emf module can push a non FPM packet to wl stack
		* copy the packet into a FPM based buffer and free the source.
		*/

		if (unlikely(!wler_is_native_buffer((void *)curr_skb, 0))) {
			if (skb_next) {
				pr_err("%s:received non FPM Rx buffer chain: not expected\n",
					__func__);
				skb_next = NULL;
			}
			new_skb = wlerouter_alloc_skb(curr_skb->dev,
					(curr_skb->len + start_adj), true);
			if (new_skb) {
				memcpy((u8 *)new_skb->data, (u8 *)((u32)curr_skb->data - start_adj),
				   (curr_skb->len + start_adj));
			} else {
				mib->wler_total_rx_discard++;
				goto done;
			}

			skb_put(new_skb, (curr_skb->len + start_adj));
			new_skb->protocol = eth_type_trans(new_skb, curr_skb->dev);
			dev_kfree_skb_any(curr_skb);
			curr_skb = new_skb;
		}

		/*
		 *  Locate the saved-off context that is behined the SKB and
		 *  data at the end of the FPM buffer. Get the original source
		 *  token.
		 */
		wler_cntxt = (u32 *)GET_WLER_CNTXT((u32)curr_skb);
		src_token = wler_cntxt[0];

		/*
		 * Find the start of the originally allocated FPM buffer.
		 * Use this to calculate an offset value to the start of
		 * the MAC header and calculate the packet data length.
		 */
		buf_start = (u32)fpm_token_to_buffer(src_token);

		/* Since the WL driver calls eth_trans_type before we get the
		 * packet, the sbk->data pointer will be ETH_HLEN bytes to
		 * far in.
		 */
		data_offset = (((u32)curr_skb->data - start_adj) - buf_start);
		data_len = (curr_skb->len + start_adj);
		runt_pad_len = data_len < ETH_ZLEN ? ETH_ZLEN - data_len : 0;
		data_len += runt_pad_len;

		pr_debug("%s data_off=%d data_len=%d buf_start=%p bytes=%X %X\n",
			__func__, data_offset, data_len, (u32*)buf_start,
			(*(u32*)(((u8*)buf_start) + data_offset)),
			(*(u32*)(((u8*)buf_start) + data_offset + 4)));

		spin_lock_bh(&rx_lock);

		/* Fill out transmit message */
		mac_id = wlan_fap_id_list[ifindex][subid_index];

		memset(&tx_info, 0, sizeof(rdpa_cpu_tx_info_t));
		tx_info.method = rdpa_cpu_tx_bridge;
		tx_info.port = mac_id;
		tx_info.data = src_token;
		tx_info.data_offset = data_offset;
		tx_info.data_size = data_len;

		status = rdpa_cpu_tx_pd_set(&tx_info, msgdata);
		if (unlikely(status)) {
			spin_unlock_bh(&rx_lock);
			pr_err("%s: Failure calling rdpa_cpu_tx_pd_set", __func__);
			fpm_invalidate_token(src_token, 0, 0, 0);
			fpm_free_token(src_token);
#if defined(WL_FPM_IN_SKB)
			/* recycle skb's for WL_FPM_IN_SKB case */
			wlerouter_free_skb_header(curr_skb);
#endif /* WL_FPM_IN_SKB */
			goto done;
		}
		spin_unlock_bh(&rx_lock);

		/* fpm_track_token_tx(src_token); */

		/*
		 * Flush & invalidate packet data and invalidate the rest of the FPM.
		 * *** Don't access the FPM after this!!! ***
		 */
		fpm_flush_invalidate_buffer_wler(curr_skb->data,
			(u32)curr_skb->tail - (u32)curr_skb->data);
		fpm_invalidate_token(src_token, 0, 0, 0);

		/* Send the FPM token to the RX WLAN Q using a TXLAN MSG */
		msglen = wifi_to_hwdqm_rxqlo_msg_size;
		if (subid_index == 0)
			status = dqm_tx(rx_primary_dqm_h[ifindex], 1, msglen, msgdata);
		else
			status = dqm_tx(rx_guest_dqm_h[ifindex], 1, msglen, msgdata);

		if (unlikely(status < 0)) {
			pr_info("Discarding RX packet after dqm send\n");
			mib->wler_total_rx_discard++;
			fpm_free_token(src_token);
		} else {
			mib->wler_total_rx_pkts++;
			mib->wler_total_rx_bytes += curr_skb->len;
			if (ETHER_ISUCAST((u8 *)curr_skb->data))
				mib->wler_total_rx_pkts_unicast++;
			else if (ETHER_ISBCAST((u8 *)curr_skb->data))
				mib->wler_total_rx_pkts_broadcast++;
			else if (ETHER_ISMULTI((u8 *)curr_skb->data))
				mib->wler_total_rx_pkts_multicast++;
		}
#if defined(WL_FPM_IN_SKB)
		/* recycle curr_skb's for WL_FPM_IN_SKB case */
		wlerouter_free_skb_header(curr_skb);
#endif /* WL_FPM_IN_SKB */
#ifdef PKTC
		/* Get the next packet in the chain, if any. */
		skb = skb_next;
		if (skb) {
			rx_chain_cnt++;
			wlerpktc_rx_counter(1);
		}
	} while (skb);
#endif /* PKTC */
done:
	pr_debug("<-- wlanidx=%d subidx=%d mac_id=%d\n", ifindex, subid_index, mac_id);
	pr_debug("%s: <--\n", __func__);
	return;
}

/*
 * This is a callback function that is called when a token
 * packet needs to be retrieved from the FAP to WIFI transmit
 * queue. the FAP will route this packet to the DQM queue and
 * this function will wake the consuming thread.
 *
 * We service all driver instances through this function, and
 * if DQM offload is not used, each instance has three Qs to service,
 * high priority, primary and guest. If DQM offload is used, we only
 * service one Q with all sub data muxed in it.
 */
static irqreturn_t rx_from_hwdqm_wlantx_q(void *q_h, void *context, u32 flags)
{
	pr_debug("%s: -->\n", __func__);
	dqm_disable_rx_cb(q_h);

	if ((q_h == tx_primary_dqm_h[0]) ||
#ifndef USE_DQM_OFFLOAD
		(q_h == tx_guest_dqm_h[0]) ||
		(q_h == tx_hipri_dqm_h[0]) ||
#endif /* !USE_DQM_OFFLOAD */
		FALSE) {
		pr_debug("wl0: q_h=%px\n", q_h);
		atomic_set(&rx_pkt_avail[0], 1);
#if defined(USE_TX_TASKLET)
		tasklet_hi_schedule(&(wler_tx_tasklet[0]));
#else
		wake_up_interruptible(&rx_wq[0]);
#endif /* USE_TX_TASKLET */
	} else if ((q_h == tx_primary_dqm_h[1]) ||
#ifndef USE_DQM_OFFLOAD
			(q_h == tx_guest_dqm_h[1]) ||
			(q_h == tx_hipri_dqm_h[1]) ||
#endif /* !USE_DQM_OFFLOAD */
			FALSE) {
		pr_debug("wl1: q_h=%px\n", q_h);
		atomic_set(&rx_pkt_avail[1], 1);
#if defined(USE_TX_TASKLET)
		tasklet_hi_schedule(&(wler_tx_tasklet[1]));
#else
		wake_up_interruptible(&rx_wq[1]);
#endif /* !USE_TX_TASKLET */
	} else if ((q_h == tx_primary_dqm_h[2]) ||
#ifndef USE_DQM_OFFLOAD
			(q_h == tx_guest_dqm_h[2]) ||
			(q_h == tx_hipri_dqm_h[2]) ||
#endif /* !USE_DQM_OFFLOAD */
			FALSE) {
		pr_debug("wl1: q_h=%px\n", q_h);
		atomic_set(&rx_pkt_avail[2], 1);
#if defined(USE_TX_TASKLET)
		tasklet_hi_schedule(&(wler_tx_tasklet[2]));
#else
		wake_up_interruptible(&rx_wq[2]);
#endif /* !USE_TX_TASKLET */
	} else {
		pr_err("WLEOUTER: Error - Got a DQM receive reuest from an unknown q_h = %px\n",
				q_h);
		return -1;
	}

	pr_debug("%s: <--\n", __func__);
	return 0;
}

/*
 * This is a kernel work thread that is enabled by the DQM driver when a
 * FPM message arrives that is destined for WLAN transmit. It handles
 * retrieving the message, converting it to a SKB buffer, then calls
 * the WLAN transmit function. There is one of these for each WLAN driver
 * instance.
 */
static
#if defined(USE_TX_TASKLET)
void wler_txwork_thread0(ulong data)
#else
int wler_txwork_thread0(void *data)
#endif /* !USE_TX_TASKLET */
{

#if !defined(USE_TX_TASKLET)
	/* unsigned long flags; */
#endif /* !USE_TX_TASKLET */
	struct net_device **ndevs = (struct net_device **)data;
	int ifindex = get_ifindex(ndevs[0]);

	pr_debug("%s: -->\n", __func__);
#if !defined(USE_TX_TASKLET)
	pr_debug("workq started for ifindex %d dev %s\n", ifindex, ndevs ? ndevs[0]->name : "NULL");

	while (1) {

		/* Wait here for more packets. */
		wait_event_interruptible(rx_wq[ifindex],
			(atomic_read(&rx_pkt_avail[ifindex]) == 1));

		if (kthread_should_stop()) {
			printk("%s stopping!\n", __FUNCTION__);
			return 0;
		}

		/* spin_lock_irqsave(&tx_lock0, flags); */
		spin_lock_bh(&tx_lock0);
#endif /* !USE_TX_TASKLET */
		atomic_set(&rx_pkt_avail[ifindex], 0);
		wler_txwork_func(ifindex, data);

		/* If there are packets left - reschedule thread */
		if (atomic_read(&rx_pkt_avail[ifindex]))
#if defined(USE_TX_TASKLET)
			tasklet_hi_schedule(&(wler_tx_tasklet[0]));
#else
			wake_up_interruptible(&rx_wq[ifindex]);
#endif /* !USE_TX_TASKLET */
		else
			wl_erouter_start_rx(ndevs[0]);

#if !defined(USE_TX_TASKLET)
		/* spin_unlock_irqrestore(&tx_lock0, flags); */
		spin_unlock_bh(&tx_lock0);
		schedule();
	}
	pr_debug("%s: <--\n", __func__);
	return (0);
#endif /* !USE_TX_TASKLET */
	pr_debug("%s: <--\n", __func__);
}

static
#if defined(USE_TX_TASKLET)
void wler_txwork_thread1(ulong data)
#else
int wler_txwork_thread1(void *data)
#endif /* !USE_TX_TASKLET */
{
#if !defined(USE_TX_TASKLET)
	/* unsigned long flags; */
#endif /* !USE_TX_TASKLET */

	struct net_device **ndevs = (struct net_device **)data;
	int ifindex = get_ifindex(ndevs[0]);

	pr_debug("%s: -->\n", __func__);
#if !defined(USE_TX_TASKLET)
	pr_debug("workq started for ifindex %d dev %s\n", ifindex, ndevs ? ndevs[0]->name : "NULL");

	while (1) {

		/* Wait here for more packets. */
		wait_event_interruptible(rx_wq[ifindex],
			(atomic_read(&rx_pkt_avail[ifindex]) == 1));

		if (kthread_should_stop()) {
			printk("%s stopping!\n", __FUNCTION__);
			return 0;
		}

		/* spin_lock_irqsave(&tx_lock1, flags); */
		spin_lock_bh(&tx_lock1);
#endif /* !USE_TX_TASKLET */
		atomic_set(&rx_pkt_avail[ifindex], 0);
		wler_txwork_func(ifindex, data);

		/* If there are packets left - reschedule thread */
		if (atomic_read(&rx_pkt_avail[ifindex]))
#if defined(USE_TX_TASKLET)
			tasklet_hi_schedule(&(wler_tx_tasklet[1]));
#else
			wake_up_interruptible(&rx_wq[ifindex]);
#endif /* !USE_TX_TASKLET */
		else
			wl_erouter_start_rx(ndevs[0]);

#if !defined(USE_TX_TASKLET)
		/* spin_unlock_irqrestore(&tx_lock1, flags); */
		spin_unlock_bh(&tx_lock1);
		schedule();
	}
	pr_debug("%s: <--\n", __func__);
	return (0);
#endif /* !USE_TX_TASKLET */
	pr_debug("%s: <--\n", __func__);
}

static
#if defined(USE_TX_TASKLET)
void wler_txwork_thread2(ulong data)
#else
int wler_txwork_thread2(void *data)
#endif /* !USE_TX_TASKLET */
{
#if !defined(USE_TX_TASKLET)
	/* unsigned long flags; */
#endif /* !USE_TX_TASKLET */

	struct net_device **ndevs = (struct net_device **)data;
	int ifindex = get_ifindex(ndevs[0]);

	pr_debug("%s: -->\n", __func__);
#if !defined(USE_TX_TASKLET)
	pr_debug("workq started for ifindex %d dev %s\n", ifindex, ndevs ? ndevs[0]->name : "NULL");

	while (1) {

		/* Wait here for more packets. */
		wait_event_interruptible(rx_wq[ifindex],
			(atomic_read(&rx_pkt_avail[ifindex]) == 1));

		if (kthread_should_stop()) {
			printk("%s stopping!\n", __FUNCTION__);
			return 0;
		}

		/* spin_lock_irqsave(&tx_lock1, flags); */
		spin_lock_bh(&tx_lock2);
#endif /* !USE_TX_TASKLET */
		atomic_set(&rx_pkt_avail[ifindex], 0);
		wler_txwork_func(ifindex, data);

		/* If there are packets left - reschedule thread */
		if (atomic_read(&rx_pkt_avail[ifindex]))
#if defined(USE_TX_TASKLET)
			tasklet_hi_schedule(&(wler_tx_tasklet[2]));
#else
			wake_up_interruptible(&rx_wq[ifindex]);
#endif /* !USE_TX_TASKLET */
		else
			wl_erouter_start_rx(ndevs[0]);

#if !defined(USE_TX_TASKLET)
		/* spin_unlock_irqrestore(&tx_lock1, flags); */
		spin_unlock_bh(&tx_lock2);
		schedule();
	}
	pr_debug("%s: <--\n", __func__);
	return (0);
#endif /* !USE_TX_TASKLET */
	pr_debug("%s: <--\n", __func__);
}

/*
 * Called by the transmit work Q threads. There is one thread
 * per WLAN instance. This functions handles iterating through
 * all Q's that are serviced by the transmit function.
 *
 * Args:
 *      - WLAN driver major index
 *      - Context data sent in by the DQM callback service
 * Returns:
 *      - DQM receive status
 */
static int BCMFASTPATH
#if defined(USE_TX_TASKLET)
wler_txwork_func(int ifindex, ulong data)
#else
wler_txwork_func(int ifindex, void* data)
#endif /* !USE_TX_TASKLET */
{
	int status = 0;
#ifndef USE_DQM_OFFLOAD
	void *hipri_q;
	void *guest_q;
#endif /* !USE_DQM_OFFLOAD */
	void *primary_q;
	struct net_device **ndevs;

#ifdef CONFIG_WLER_BUZZZ_BCG
	/* buzzz_pmon_bgn(); */
	buzzz_kevt_log0(WLER_BUZZZ_BASE+1);
#endif /* CONFIG_WLER_BUZZZ_BCG */

	pr_debug("%s: -->\n", __func__);
	/*
	 * The first ndev passed in on the list is the primary, use that
	 * to get the unit network device context.
	 */
	ndevs = (struct net_device **)data;
	primary_q = tx_primary_dqm_h[ifindex];
#ifndef USE_DQM_OFFLOAD
	hipri_q = tx_hipri_dqm_h[ifindex];
	guest_q = tx_guest_dqm_h[ifindex];
#endif /* !USE_DQM_OFFLOAD */

	pr_debug("wl%d process q: dqm name=%px dev=%s\n", ifindex, primary_q, ndevs[0]->name);

#ifdef CONFIG_WLER_BUZZZ_BCG
	buzzz_kevt_log0(WLER_BUZZZ_BASE+2);
#endif /* CONFIG_WLER_BUZZZ_BCG */

#ifndef USE_DQM_OFFLOAD
	/* Process High Priority Q */
	if ((status = wl_erouter_process_q(ifindex, ndevs, hipri_q, wler_pkt_budget,
			HIPRI_IF_ID)) < 0)
		goto done;
	else if (status == 1)
		atomic_set(&rx_pkt_avail[ifindex], 1);
#endif /* !USE_DQM_OFFLOAD */

	/* Process primary Q */
	if ((status = wl_erouter_process_q(ifindex, ndevs, primary_q,
			wler_pkt_budget, PRIMARY_IF_ID)) < 0)
		goto done;
	else if (status == 1)
		atomic_set(&rx_pkt_avail[ifindex], 1);

#ifndef USE_DQM_OFFLOAD
	/* Process Guest Q */
	if ((status = wl_erouter_process_q(ifindex, ndevs, guest_q,
			wler_pkt_budget, 0)) < 0)
		goto done;
	else if (status == 1)
		atomic_set(&rx_pkt_avail[ifindex], 1);
#endif /* !USE_DQM_OFFLOAD */

done:
	pr_debug("%s: <--\n", __func__);

#ifdef CONFIG_WLER_BUZZZ_BCG
	/* buzzz_pmon_end(17); */
#endif /* CONFIG_WLER_BUZZZ_BCG */

	return 1;
}

/* Return the subindex for the devices array given the rdpa dest_ssid field */
static int rdpa_dest_ssid_to_subindex(u32 dest_ssid)
{
	/* The rdpa dest_ssid uses the low-order 16 bits to encode the subindex for
	 * the destination ssid network device.  If traffic is destined for wl0,
	 * the subindex is encoded in the low-order byte, and if it is destined
	 * for wl1, the subindex is encoded in the high-order byte of the 16 bits.
	 * Bit 0 of either the wl0 or wl1 byte, indicates the traffic is destined
	 * for the primary network.  Bit 1 indicates the traffic is destined for
	 * the 1st ssid on the given wl instance...and so on.
	 * We assume only one bit is set in the dest_ssid.
	 */

	int subidx = 0;
	u8 shift = 0;

	if ((dest_ssid & 0x00FFFFFF) == 0) {
		/* This shouldn't happen - dest_ssid is all 0's */
		return -1;
	} else if (dest_ssid & 0x0000FF00) {
		/* Destined for instance 1 */
		dest_ssid = dest_ssid >> 8;
		subidx = 8;
	} else if (dest_ssid & 0x00FF0000) {
		/* Destined for instance 2 */
		dest_ssid = dest_ssid >> 16;
		subidx = 16;
	}

	while ((shift <= 7) && (dest_ssid >> shift != 1))
		shift++;

	if (shift <= 7)
		subidx += shift;
	else
		subidx = -1;

	return subidx;
}

#if !defined(BCMDONGLEHOST) && defined(DROP_PKT_BY_DSCP)
/*
 * refer to pktsetprio, there is complicated dscp to wmm mapping
 * In this function we simply drop packet according common dscp
 * to wmm mapping.
 */
static bool
wl_erounter_is_pkt_block_by_dscp(
	uint8 *pkt_start,
	int pkt_len,
	int avail_token,
	struct wler_pkt_mib *mib)
{
	uint8 dscp;
	int priority = 0;
	int ret = TRUE;

	/* minimize the code path at normal case */
	if (avail_token >= wler_fpm_bk_drop_threshold)
		return FALSE;

	if (pktgetdscp(pkt_start, pkt_len, &dscp)) {
		priority = (int)(dscp >> (IPV4_TOS_PREC_SHIFT - IPV4_TOS_DSCP_SHIFT));
		switch (priority) {
			case PRIO_8021D_NC:
			case PRIO_8021D_VO:
				if ((ret = (avail_token < wler_fpm_vo_drop_threshold)) == TRUE)
					mib->wler_fpm_drop_vo_pkts++;
				break;
			case PRIO_8021D_VI:
			case PRIO_8021D_CL:
				if ((ret = (avail_token < wler_fpm_vi_drop_threshold)) == TRUE)
					mib->wler_fpm_drop_vi_pkts++;
				break;
			case PRIO_8021D_BE:
			case PRIO_8021D_EE:
				if ((ret = (avail_token < wler_fpm_be_drop_threshold)) == TRUE)
					mib->wler_fpm_drop_be_pkts++;
				break;
			default:
				/* bk case, already checked above */
				ret = TRUE;
				mib->wler_fpm_drop_bk_pkts++;
				break;
		}
	}

	return ret;
}
#endif /* !defined(BCMDONGLEHOST) && defined (DROP_PKT_BY_DSCP) */

/*
 * This function is shared between the WLAN driver instances. It handles
 * the actual packaging of the FPM into a SKB, then calls the xmit_fn
 * WLAN transmit function.
 *
 * This function is shared, and must be protected with a spinlock before
 * being called.
 *
 * Args:
 *      - WLAN major index
 *      - Linux allocated network device context
 *      - DQM service queue index
 *      - Packet budget, num packets to handle before yielding
 *      - WLAN instance sub index ID
*/

#define WLER_DQM_MSG_RECV_SZ 4
static u32 msg_data_list_arr[NUM_WLIFS][WLER_MAX_RECV_MSG_CNT * WLER_DQM_MSG_RECV_SZ];

int BCMFASTPATH
wl_erouter_process_q(int idx, struct net_device **ndevs, void *q_h, int budget, int sub_index)
{
	int status = 0;
	rdpa_cpu_rx_info_t rx_info;
	u32 *msg_data_list = &msg_data_list_arr[idx][0];
	int msg_idx = 0;
	int get_count = 0;
	u8 *buf;
	u8 *pkt_start;
	int len;
	struct sk_buff *skb;
	struct net_device *dev = NULL;
	int rx_count = 0;
	u32 msg_offset;
	u32 tok;
	u8 pool;
	struct wler_pkt_mib *mib = &pkt_mib[idx][0];
	int sub_idx;
	int buf_size;
	u32 msg_size = 0;
#if !defined(BCMDONGLEHOST) || !defined(DROP_PKT_BY_DSCP)
	bool block_wl_enqueue = FALSE;
#endif /* !(BCMDONGLEHOST) || !(DROP_PKT_BY_DSCP) */
#if !defined(BCMDONGLEHOST)
	struct fpm_pool_stats pool_stats;
#if defined(DROP_PKT_BY_DSCP)
	/* TBD: max available fpm tokens, initialized as threshold+1 for safe */
	int fpm_avail_tokens = wler_fpm_bk_drop_threshold + 1;
#endif /* DROP_PKT_BY_DSCP */
#endif /* !BCMDONGLEHOST */

#ifdef CONFIG_WLER_BUZZZ_BCG
	buzzz_kevt_log0(WLER_BUZZZ_BASE+3);
#endif /* CONFIG_WLER_BUZZZ_BCG */

#ifdef PKTC /* Packet Chaining */
	u32 t;
	int pktc_bucket = 0;
	u32 macid;
	u32 chain_count = 0;
	u8 iface = 0;
	pktc_chain_t *chain_list = &global_chain_list[idx][0];
	uint8 prio;

	/* Array of chains */
	for (t = 0; t < MAX_NUM_CHAIN_LISTS; t++) {
		/* Flush out our head/tail pointers */
		if (chain_list[t].chain_head != NULL) {
			pr_err("%s: Non-NULL chain list being cleared!\n", __func__);
			wlerouter_free_skb(chain_list[t].chain_head);
		}
		chain_list[t].chain_head = chain_list[t].chain_tail = NULL;
		/* Clear out our chain counter */
		if (chain_list[t].total_pkts_chained != 0) {
			pr_err("%s: total chained packets!=0\n", __func__);
			chain_list[t].total_pkts_chained = 0;
			chain_list[t].total_bytes_chained = 0;
		}
	}
#endif /* PKTC */

#if !defined(BCMDONGLEHOST)
#if defined(DROP_PKT_BY_DSCP)
	for (t = 0; t < FPM_POOL_CNT; t++) {
		fpm_get_pool_stats(t, &pool_stats);
		if (pool_stats.tok_avail <  fpm_avail_tokens) {
			fpm_avail_tokens = pool_stats.tok_avail;
		}
	}
#else
	/* TBD:replace pool_stats.tok_avail with fpm_get_tok_avail(pool) */
	for (t = 0; t < FPM_POOL_CNT; t++) {
		fpm_get_pool_stats(t, &pool_stats);
		if (pool_stats.tok_avail < wler_fpm_low_token_watermark) {
			block_wl_enqueue = TRUE;
			break;
		}
	}
#endif /* DROP_PKT_BY_DSCP */
#endif  /* BCMDONGLEHOST */

	/* UNUSED var in RFAP, sub-idx is extracted from rdpa_dest_ssid_to_subindex */
	(void)sub_index;
	msg_size = ((struct dqm *)q_h)->msg_size;

	ASSERT(msg_size <= WLER_DQM_MSG_RECV_SZ);

	/* Get the message from the DQM hardware */
	while ((get_count = dqm_rx(q_h, WLER_MAX_RECV_MSG_CNT, msg_size, msg_data_list)) > 0) {
		for (msg_idx = 0; get_count > 0; get_count--, msg_idx += msg_size) {
#ifdef CONFIG_WLER_BUZZZ_BCG
		buzzz_kevt_log0(WLER_BUZZZ_BASE+4);
#endif /* CONFIG_WLER_BUZZZ_BCG */
		memset(&rx_info, 0, sizeof(rdpa_cpu_rx_info_t));
		status = rdpa_cpu_rx_pd_get(&msg_data_list[msg_idx], &rx_info);
		if (unlikely(status)) {
			pr_err("%s: Failure calling rdpa_cpu_rx_pd_get.", __func__);
			continue;
		}

#ifdef CONFIG_WLER_BUZZZ_BCG
		buzzz_kevt_log0(WLER_BUZZZ_BASE+5);
#endif /* CONFIG_WLER_BUZZZ_BCG */
		tok = rx_info.data;
		pool = (u8)fpm_token_pool(tok);

#if !defined(DROP_PKT_BY_DSCP)
		if (block_wl_enqueue || !wler_data_path_enable[pool]) {
			pr_debug("%s: FPM low token level discarding Tx packet \n", __func__);
			fpm_free_token(tok);
			mib->wler_total_tx_pkts_xoff_discard++;
			continue;
		}
#endif /* DROP_PKT_BY_DSCP */
#ifdef CONFIG_WLER_TRACK_TOKEN_RX
		fpm_track_token_rx(tok);
#endif /* CONFIG_WLER_TRACK_TOKEN_RX */
		buf = fpm_token_to_buffer(tok);
		msg_offset = rx_info.data_offset;
		pkt_start = &buf[msg_offset];
		len = fpm_get_token_size(tok);

#if !defined(BCMDONGLEHOST) && defined(DROP_PKT_BY_DSCP)
		block_wl_enqueue = wl_erounter_is_pkt_block_by_dscp(
					pkt_start, len, fpm_avail_tokens, mib);
		if (block_wl_enqueue || !wler_data_path_enable[pool]) {
			pr_debug("%s: FPM low token level discarding Tx packet \n", __func__);
			fpm_free_token(tok);
			mib->wler_total_tx_pkts_xoff_discard++;
			continue;
		}
#endif /* !(BCMDONGLEHOST) && DROP_PKT_BY_DSCP */

#ifdef CONFIG_WLER_BUZZZ_BCG
		buzzz_kevt_log0(WLER_BUZZZ_BASE+6);
#endif /* CONFIG_WLER_BUZZZ_BCG */
		/* set token size as buffers may have pktlen as size */
		buf_size = fpm_get_min_buffer_size(SKB_DATA_ALIGN(msg_offset + len) +
				token_pad_size);
		if (unlikely(buf_size > 2048)) {
			pr_err("%s: Error: invalid token token = 0x%x, plen = %d bufsize = %d\n",
				__func__, tok, len, buf_size);
			ASSERT(0);
			fpm_free_token(tok);
			continue;
		}
		fpm_set_token_size(&tok, buf_size);
		fpm_invalidate_token(tok, 0, 0, 0);

#ifdef CONFIG_WLER_BUZZZ_BCG
		buzzz_kevt_log0(WLER_BUZZZ_BASE+7);
#endif /* CONFIG_WLER_BUZZZ_BCG */
		if (unlikely(len != rx_info.size)) {
			pr_err("%s: Token size does not match pkt desc size len=%d rxinfo_sz=%d",
				__func__, len, rx_info.size);
			continue;
		}

		sub_idx = rdpa_dest_ssid_to_subindex(rx_info.dest_ssid);
		if (unlikely(sub_idx < 0)) {
			pr_err("wl%d: Received invalid dest_ssid (0x%X) in runner descriptor\n",
				idx, rx_info.dest_ssid);
			fpm_free_token(tok);
			continue;
		}

		/* index range is 0..(MAX_NUM_GUEST_IFS-1) */
		sub_idx = sub_idx & (num_rdpa_if_ssid_per_radio - 1);

#ifdef CONFIG_WLER_BUZZZ_BCG
		buzzz_kevt_log0(WLER_BUZZZ_BASE+8);
#endif /* CONFIG_WLER_BUZZZ_BCG */

		pr_debug("wl%d: dest_ssid (0x%X) "
			"Received on q_h=%px for sub_idx=%d radio=%d dev=%s\n", idx,
			rx_info.dest_ssid, q_h, sub_idx, rx_info.radio_idx,
			ndevs[sub_idx] ? ndevs[sub_idx]->name : "NULL");

		/* Set the MIB to the current driver instance and sub IF */
		if (sub_idx == 0)
			mib = &pkt_mib[idx][0];
		else
			mib = &pkt_mib[idx][sub_idx];

		mib->wler_total_dqm_fetches++;

#ifdef PKTC
		/* The packet chaining hash uses received MAC ID as well as MacAddr */
		macid = ((msg_data_list[msg_idx] & MAC_ID_MASK) >> MAC_ID_SHIFT);
		iface = (((macid << 4) & 0xf0) | (sub_idx & 0x0f));

		if ((pktc_bucket = wlerpktc_cache_compare(pkt_start, iface)) ==
			INVALID_HASH_BUCKET) {
			if (wlerpktc_is_chainable(pkt_start, iface)) {
				pktc_bucket = wlerpktc_get_bucket(INVALID_HASH_BUCKET,
						pkt_start, iface);
				do {
					if (chain_list[pktc_bucket].chain_head == NULL) {
						/* update cache only if chain_head is empty */
						wlerpktc_cache_update(pktc_bucket,
							(u8 *)pkt_start, iface);
						break;
					}
					pktc_bucket = wlerpktc_get_bucket(pktc_bucket, pkt_start,
							iface);
				} while (pktc_bucket != INVALID_HASH_BUCKET);
			}
		}
#endif /* PKTC */

		dev = ndevs[sub_idx];

		if (dev == NULL) {
			pr_err("wl%d.%d: Interface not ready yet\n", idx, sub_idx);
			fpm_free_token(tok);
			continue;
		}
#if defined(WL_FPM_IN_SKB)
		skb = wlerouter_get_skb_prealloc_pool(dev, WL_DIR_TX);
		if (!skb) {
			fpm_free_token(tok);
			continue;
		}
#else /* !WL_FPM_IN_SKB */
		/* Locate the pre-allocated SKB context and prep it for transmit */
		skb = (struct sk_buff *)((u32)&buf[
					SKB_DATA_ALIGN(len + msg_offset) + skb_sharedinfo_size]);
		skb = PTR_ALIGN(skb, sizeof(u32));
#endif /* WL_FPM_IN_SKB */

		/* When called, we have a standard offset and tail pad already allocated.
		 * No need to re-allocate these. HOWEVER, the len variable does not include
		 * the rx offset size or any tail padding.
		 */
		wlerouter_prep_skb(dev, len, skb, buf, msg_offset, tok, idx,
			WL_DIR_TX, true);

#ifdef CONFIG_WLER_BUZZZ_BCG
			buzzz_kevt_log0(WLER_BUZZZ_BASE+9);
#endif /* CONFIG_WLER_BUZZZ_BCG */

		skb_put(skb, len);

		/* wler_dump_pktskb(skb, ETH_HLEN, 0, __func__); */

		prio = pktsetprio(skb, FALSE) & ~PKTPRIO_DSCP;
#ifdef PKTC
		/*
		 * If the has indicates that we can chain the packet then either
		 * start a new chain or add to an existing one.
		 */
		if (pktc_bucket != INVALID_HASH_BUCKET) {
			if (pktc_bucket >= MAX_NUM_CHAIN_LISTS) {
				pr_err("%s: Error - hash is greater than MAX num chains!\n",
					__func__);
				pktc_bucket = INVALID_HASH_BUCKET;
				break;
			}

			chain_count++;
			if (chain_list[pktc_bucket].chain_head == NULL) {
#ifdef WLER_PKTC_DEBUG
				pr_debug("%s: start of chain for if: %d  pktc_bucket: %d\n",
					__func__, idx, pktc_bucket);
#endif /* WLER_PKTC_DEBUG */

				/* Start a new chain in the selected hash location. */
				chain_list[pktc_bucket].chain_head =
				   chain_list[pktc_bucket].chain_tail = skb;
				chain_list[pktc_bucket].mac_id = macid;
				chain_list[pktc_bucket].sub_idx = sub_idx;
				wlerpktc_zero_chain(
					(uint8 *)((chain_list[pktc_bucket].chain_head)));
				chain_list[pktc_bucket].h_prio = prio;
				chain_list[pktc_bucket].chainable = 1;
			} else if (chain_list[pktc_bucket].h_prio != prio) {
				/* This skb contains packet with different prio than the head,
				 * stop chaining.
				 */
				chain_list[pktc_bucket].chainable = 0;
			} else {
#ifdef WLER_PKTC_DEBUG
				pr_debug("%s: adding to chain[%d] for if: %d  tot_pkts: %d  "
					"h:0x%x  t:0x%x  p:0x%x\n", __func__, pktc_bucket, idx,
					rx_count, (u32)chain_list[pktc_bucket].chain_head,
					(u32)chain_list[pktc_bucket].chain_tail,
					(u32)skb);
				pr_debug("%s: total chain count = %d\n", __func__, chain_count);
#endif /* WLER_PKTC_DEBUG */

				wlerpktc_chain_pkts((uint8 *)((chain_list[pktc_bucket].chain_head)),
					(uint8 *)((chain_list[pktc_bucket].chain_tail)),
					(uint8 *)skb, iface);

				chain_list[pktc_bucket].chain_tail = skb;
			}
			if (chain_list[pktc_bucket].chainable) {
				chain_list[pktc_bucket].total_pkts_chained++;
				chain_list[pktc_bucket].total_bytes_chained += skb->len;
			}

			/*
			 * Check to see if we hit our max chain size, if so lets blast out
			 * this chain.
			 */
			if (chain_list[pktc_bucket].total_pkts_chained >= wler_max_chained_pkts ||
				chain_list[pktc_bucket].chainable == 0) {
#ifdef WLER_PKTC_DEBUG
				pr_debug("%s: Sending max chain(0x%x) of %u packets for if: %u\n",
					__func__, pktc_bucket,
					(u32)chain_list[pktc_bucket].total_pkts_chained,
					(int)idx);
				pr_debug("  head=%08x, link=%08x, pkts=%d, bytes=%d\n",
					(u32)chain_list[pktc_bucket].chain_head,
					(u32)PKTCLINK(chain_list[pktc_bucket].chain_head),
					PKTCCNT(chain_list[pktc_bucket].chain_head),
					PKTCLEN(chain_list[pktc_bucket].chain_head));
				pr_debug("  tail = %08x, link = %08x\n",
					(u32)chain_list[pktc_bucket].chain_tail,
					(u32)PKTCLINK(chain_list[pktc_bucket].chain_tail));
#endif /* WLER_PKTC_DEBUG */

				/* Send it the the WLAN driver for transmission */
				if (chain_list[pktc_bucket].chain_head) {
					if (!netif_running(dev)) {
						mib->wler_total_tx_discard +=
							chain_list[pktc_bucket].total_pkts_chained;
						/* free entire chain stating at head */
						wlerouter_free_skb(
							chain_list[pktc_bucket].chain_head);
					} else if ((*xmit_fn[idx])(
						chain_list[pktc_bucket].chain_head, dev) != 0) {
						mib->wler_total_tx_discard +=
							chain_list[pktc_bucket].total_pkts_chained;
						pr_err("The %s xmit %u chained packets failed!\n",
							dev->name,
							(unsigned int)chain_list[
								pktc_bucket].total_pkts_chained);
					} else {
						mib->wler_total_tx_pkts_maxxed +=
							chain_list[pktc_bucket].total_pkts_chained;
						mib->wler_total_tx_pkts +=
							chain_list[pktc_bucket].total_pkts_chained;
						mib->wler_total_tx_bytes +=
							chain_list[pktc_bucket].total_bytes_chained;
						mib->wler_total_tx_pkts_unicast +=
							chain_list[pktc_bucket].total_pkts_chained;
						/* Only unicast packets are chained */
						wlerpktc_tx_counter(chain_list[
							pktc_bucket].total_pkts_chained);
					}
					/* Flush out our head/tail pointers */
					chain_list[pktc_bucket].chain_head =
						chain_list[pktc_bucket].chain_tail = NULL;

					/* Clear out our chain counter */
					chain_list[pktc_bucket].total_pkts_chained = 0;
					chain_list[pktc_bucket].total_bytes_chained = 0;
				}
				if (chain_list[pktc_bucket].chainable == 0) {
					/* After sending preious chain,
					 * start the chain from this skb with the new prio.
					 */
					chain_list[pktc_bucket].chain_head =
						chain_list[pktc_bucket].chain_tail = skb;
					chain_list[pktc_bucket].mac_id = macid;
					chain_list[pktc_bucket].sub_idx = sub_idx;
					wlerpktc_zero_chain(
						(uint8 *)((chain_list[pktc_bucket].chain_head)));
					chain_list[pktc_bucket].chainable = 1;
					chain_list[pktc_bucket].h_prio = prio;
					chain_list[pktc_bucket].total_pkts_chained++;
					chain_list[pktc_bucket].total_bytes_chained += skb->len;
				}
			}
		} else
#endif /* PKTC */
		{
			/* Send it the the WLAN driver for transmission */

#ifdef CONFIG_WLER_BUZZZ_BCG
			buzzz_kevt_log0(WLER_BUZZZ_BASE+10);
#endif /* CONFIG_WLER_BUZZZ_BCG */
			if (netif_running(dev)) {
				mib->wler_total_tx_pkts++;
				mib->wler_total_tx_bytes += skb->len;
				pr_debug("at func %s xmit_fn[%d] 0x%x LINE %d",
						__func__, idx, (uint32)*xmit_fn[idx], __LINE__);
				if (ETHER_ISUCAST(pkt_start))
					mib->wler_total_tx_pkts_unicast++;
				else if (ETHER_ISBCAST(pkt_start))
					mib->wler_total_tx_pkts_broadcast++;
				else if (ETHER_ISMULTI(pkt_start))
					mib->wler_total_tx_pkts_multicast++;
				if ((*xmit_fn[idx])(skb, dev) != 0) {
					pr_err("Discarding packet after wl_start()\n");
					mib->wler_total_tx_discard++;
				} else {
					mib->wler_total_tx_pkts_unchained++;
				}
			} else {
				pr_debug("Discarding packet - iface not yet running\n");
				mib->wler_total_tx_discard++;
			}

#ifdef CONFIG_WLER_BUZZZ_BCG
			buzzz_kevt_log0(WLER_BUZZZ_BASE+16);
#endif /* CONFIG_WLER_BUZZZ_BCG */
			}
		} /* End of for(get_count) loop */

		/* limit dqm receive loop to max (budget/WLER_MAX_RECV_MSG_CNT) times */
		if (rx_count < budget) {
			rx_count += WLER_MAX_RECV_MSG_CNT;
		} else {
			status = 1;
			break;
		}
	} /* End of DQM receive loop */

#ifdef CONFIG_WLER_BUZZZ_BCG
	buzzz_kevt_log0(WLER_BUZZZ_BASE+17);
#endif /* CONFIG_WLER_BUZZZ_BCG */

#ifdef PKTC
	/*
	 * Here we need to transmit our packet chain under two cases:
	 *
	 * 1) If we only had a few packets to transmit and they were less than
	 * the max chain amount.
	 *
	 * 2) If we hit the max packets for this queue but we sent less than the
	 * max chain amount.
	 */
	if ((chain_count > 0) && (dev != NULL)) {
		/*
		 *  We need to walk through our entire chain list and send all
		 *  valid chains
		 */
		for (t = 0; t < MAX_NUM_CHAIN_LISTS; t++) {
			/* ndevs entries can be cleared async to this thread */
			dev = ndevs[chain_list[t].sub_idx];
			if ((chain_list[t].chain_head != NULL) && (dev != NULL)) {
#ifdef WLER_PKTC_DEBUG
				pr_info("Send NON-max chain(0x%x): %u packets for if: %d\n",
					t, (u32)chain_list[t].total_pkts_chained, (int)idx);
#endif /* WLER_PKTC_DEBUG */

				if (netif_running(dev) && chain_list[t].chain_head) {
					if ((*xmit_fn[idx])(chain_list[t].chain_head, dev) != 0) {
						mib->wler_total_tx_discard +=
							chain_list[t].total_pkts_chained;
						pr_err("The %s xmit %u chained packets failed!\n",
							dev->name,
							(unsigned int)chain_list[
								t].total_pkts_chained);
					} else {
						mib->wler_total_tx_pkts_nonmax +=
							chain_list[t].total_pkts_chained;
						mib->wler_total_tx_pkts +=
							chain_list[t].total_pkts_chained;
						mib->wler_total_tx_bytes +=
							chain_list[t].total_bytes_chained;
						mib->wler_total_tx_pkts_unicast +=
							chain_list[t].total_pkts_chained;
						wlerpktc_tx_counter(
							chain_list[t].total_pkts_chained);
					}
				} else {
					mib->wler_total_tx_discard +=
						chain_list[t].total_pkts_chained;

					/* Need to call free on the entire chain stating at head */
					if (chain_list[t].chain_head)
						wlerouter_free_skb(chain_list[t].chain_head);
				}

				/* Flush out our head/tail pointers */
				chain_list[t].chain_head = chain_list[t].chain_tail = NULL;

				/* Clear out our chain counter */
				chain_list[t].total_pkts_chained = 0;
				chain_list[t].total_bytes_chained = 0;
			}
		}
	}
#endif /* PKTC */

	if (status < 0)
		pr_err("%s: Error receiving DQM %px on WIFI_TX\n", __func__, q_h);
	pr_debug("%s: <--\n", __func__);
	return status;
}

void wler_dma_flush(uintptr adr, u32 size)
{
	pr_debug("%s: -->\n", __func__);
	fpm_flush_invalidate_buffer_wler((void*)adr, size);
	pr_debug("%s: <--\n", __func__);
}

void wler_dma_invalidate(uintptr adr, u32 size)
{
	pr_debug("%s: -->\n", __func__);
	fpm_invalidate_buffer_wler((void*)adr, size);
	pr_debug("%s: <--\n", __func__);
}

/*
void wler_dma_flush_token(u32 tok)
{
	fpm_flush_invalidate_token(tok, 0, 0, 0);
}

void wler_dma_invalidate_token(u32 tok)
{
	fpm_invalidate_token(tok, 0, 0, 0);
}
*/

/*
 * Proc filesystem read function for packet counter statistics. It prints
 * transmit, receive, and discard counts for each sub-interface, for each
 * registered WLAN driver instance. All counters are cleared after
 * printing.
 */
static ssize_t
wler_read_pkt_stats(struct file *filp, char __user *buffer, size_t length, loff_t *data)
{
	int i;
	int t;
	char str[32];

	pr_debug("%s: -->\n", __func__);
	for (i = 0; i < FPM_POOL_CNT; i++) {
		printk("\nFPM[%d] XON/XOFF state wler_data_path_enable: %s\n",
			i, wler_data_path_enable[i] ? "TRUE" : "FALSE");
	}

	for (i = 0; i < NUM_WLIFS; i++) {
		pr_debug("\nCMWIFI_EROUTER Packet MIB for WL%d: \n", i);
#ifndef USE_DQM_OFFLOAD
		wler_dump_pkt_counts("  High Priority IF", &pkt_mib[i][HIPRI_IF_ID]);
#endif /* !USE_DQM_OFFLOAD */
		wler_dump_pkt_counts("  Primary IF", &pkt_mib[i][0]);

		for (t = 1; t < num_rdpa_if_ssid_per_radio; t++) {
			if (!isclr(&devifmap[i], t)) {
				sprintf(str, "  Guest(%d) IF", t);
				wler_dump_pkt_counts(str, &pkt_mib[i][t]);
			}
		}

		pr_debug("\nTotal Cloned Pkts: %d\n", wler_total_cloned_pkts);
		pr_debug("Total Clone Fails: %d\n", wler_total_cloned_fails);
#if defined(WL_FPM_IN_SKB)
		pr_info("Tx skb pre-alloc use cnts: %d overflow: %d\n", tx_list_cnt,
				tx_list_overflow);
		pr_info("Rx skb pre-alloc use cnts: %d overflow: %d\n", rx_list_cnt,
				rx_list_overflow);
#endif /* WL_FPM_IN_SKB */

		/* Clear MIB counters */
		wler_total_cloned_pkts = 0;
		wler_total_cloned_fails = 0;
	}

	pr_debug("ndevs0 = {%s, %s, %s}\n", ndevs0[0]->name, ndevs0[1]->name, ndevs0[2]->name);
	pr_debug("ndevs1 = {%s, %s, %s}\n", ndevs1[0]->name, ndevs1[1]->name, ndevs1[2]->name);
#if defined(BCMDONGLEHOST)
	if (dhd_wl_instances == 3) {
		pr_info("ndevs2 = {%s, %s, %s}\n",
			ndevs2[0]->name, ndevs2[1]->name, ndevs1[2]->name);
	}
#endif /* BCMDONGLEHOST */

#ifdef PKTC
	pr_debug("CMWIFI_EROUTER Packet Chaining Stats:\n");
	wlerpktc_cache_print();
#endif /* PKTC */

	pr_debug("%s: <--\n", __func__);
	return 0;
}

void wler_dump_pkt_counts(char *cntr_name, struct wler_pkt_mib *mib)
{
	pr_debug("%20s RX Packets:           %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_rx_pkts);
	pr_info("%20s RX Unicast Packets:    %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_rx_pkts_unicast);
	pr_info("%20s RX Multicast Packets:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_rx_pkts_multicast);
	pr_info("%20s RX Broadcast Packets:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_rx_pkts_broadcast);
	pr_info("%20s RX Bytes:              %llu\n", cntr_name,
		(unsigned long long int)mib->wler_total_rx_bytes);
	pr_debug("%20s RX Discards:          %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_rx_discard);
	pr_debug("%20s TX Packets:           %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts);
	pr_info("%20s TX Unicast Packets:    %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts_unicast);
	pr_info("%20s TX Multicast Packets:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts_multicast);
	pr_info("%20s TX Broadcast_Packets:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts_broadcast);
	pr_info("%20s TX Bytes:              %llu\n", cntr_name,
		(unsigned long long int)mib->wler_total_tx_bytes);
	pr_debug("%20s TX Discards:          %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_discard);
	pr_debug("%20s TX Discards:          %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts_xoff_discard);
	pr_debug("%20s TX Max Chain:         %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts_maxxed);
	pr_debug("%20s TX NMaxChnn:          %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts_nonmax);
	pr_debug("%20s TX UChned:            %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_tx_pkts_unchained);
	pr_debug("%20s TX Fetches:           %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_dqm_fetches);
	pr_debug("%20s Total Frees:          %lu\n", cntr_name,
		(unsigned long int)mib->wler_total_frees);

#if defined(DROP_PKT_BY_DSCP)
	pr_info("%20s FPM DROP by dscp VO:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_fpm_drop_vo_pkts);
	pr_info("%20s FPM DROP by dscp VI:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_fpm_drop_vi_pkts);
	pr_info("%20s FPM DROP by dscp BE:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_fpm_drop_be_pkts);
	pr_info("%20s FPM DROP by dscp BK:  %lu\n", cntr_name,
		(unsigned long int)mib->wler_fpm_drop_be_pkts);
#endif /* DROP_PKT_BY_DSCP */

	return;
}

static void
wler_dump_config(void)
{
	pr_info("WLER Config:\n");
	pr_info("fpm low token watermark <%d>\n", wler_fpm_low_token_watermark);
	pr_info("packet budget <%d>\n", wler_pkt_budget);
	pr_info("wler pktcbnd <%d>\n", wler_max_chained_pkts);
#if defined(DROP_PKT_BY_DSCP)
	pr_info("==== FPM Threshold per AC ====\n");
	pr_info("VO: %d \n", wler_fpm_vo_drop_threshold);
	pr_info("VI: %d \n", wler_fpm_vi_drop_threshold);
	pr_info("BE: %d \n", wler_fpm_be_drop_threshold);
	pr_info("BK: %d \n", wler_fpm_bk_drop_threshold);
#endif /* DROP_PKT_BY_DSCP */
}

static ssize_t
wler_read_config(struct file *filp, char __user *buffer, size_t length, loff_t *data)
{
	wler_dump_config();
	return 0;
}

static ssize_t
wler_write_config(struct file *file, const char __user *buffer, size_t count, loff_t *data)
{
	int len = 0;
	int scan_items;
	char cmd_buffer[64];
	int new_val;
	char cmd[64];

	if (*data)
		return 0;

	/* copy from user space */
	len = count > (sizeof(cmd_buffer) -1) ? sizeof(cmd_buffer) -1 : count;
	if (copy_from_user(cmd_buffer, buffer, len)) {
		return (-EFAULT);
	}

	/* force NULL termination */
	cmd_buffer[len] = '\0';
	cmd[len] = '\0';
	/* parsing cmd */
	scan_items = sscanf(cmd_buffer, "%s %d", cmd, &new_val);

	if (scan_items != 2) {
		printk("Cmd Format:[fpm_level|budget|pktcbnd] <val>\n");
#if defined(DROP_PKT_BY_DSCP)
		printk("FPM threshold by DSCP:  Format:[fpm_th_vo|fpm_th_vi|"
			"fpm_th_be|fpm_th_bk] <val>\n");
#endif /* DROP_PKT_BY_DSCP */
	}
	else {
		if (!strcmp("fpm_level", cmd))
			wler_fpm_low_token_watermark = new_val;
		if (!strcmp("budget", cmd))
			wler_pkt_budget = new_val;
		if (!strcmp("pktcbnd", cmd))
			wler_max_chained_pkts = new_val;
#if defined(DROP_PKT_BY_DSCP)
		if (!strcmp("fpm_th_vo", cmd))
			wler_fpm_vo_drop_threshold = new_val;
		if (!strcmp("fpm_th_vi", cmd))
			wler_fpm_vi_drop_threshold = new_val;
		if (!strcmp("fpm_th_be", cmd))
			wler_fpm_be_drop_threshold = new_val;
		if (!strcmp("fpm_th_bk", cmd))
			wler_fpm_bk_drop_threshold = new_val;
#endif /* DROP_PKT_BY_DSCP */
	}

	wler_dump_config();
	return len;
}

/*
 * WLAN shim module cleanup and de-register functions.
 */
int wl_erouter_release(int wlan_index)
{
	int i = wlan_index;
	if (i >= NUM_WLIFS)
		return -1;
	pr_debug("%s: -->\n", __func__);

#ifdef MDQM
	if (rx_primary_mdqm_qid[i] >= 0) {
		pr_debug("%s: release DQM Q = %px\n", __func__, rx_primary_dqm_h[i]);
		mdqm_unregister(rx_primary_mdqm_list[i], rx_primary_mdqm_qid[i]);
		rx_primary_mdqm_qid[i] = DQM_UNINIT_VALUE;
	}
#else
	if (rx_primary_dqm_h[i]) {
		pr_debug("%s: release DQM Q = %px\n", __func__, rx_primary_dqm_h[i]);
		dqm_release(rx_primary_dqm_h[i], DQM_F_RX);
		rx_primary_dqm_h[i] = 0;
	}
	if (rx_guest_dqm_h[i] != rx_primary_dqm_h[i]) {
		pr_debug("%s: release DQM Q = %px\n", __func__, rx_guest_dqm_h[i]);
		dqm_release(rx_guest_dqm_h[i], DQM_F_RX);
		rx_guest_dqm_h[i] = 0;
	}
#endif /* !MDQM */
	if (tx_primary_dqm_h[i]) {
		dqm_release(tx_primary_dqm_h[i], (DQM_F_TX | DQM_F_RX));
		pr_debug("%s: release DQM Q = %px\n", __func__, tx_primary_dqm_h[i]);
		tx_primary_dqm_h[i] = 0;
	}
#ifndef USE_DQM_OFFLOAD
	if (tx_hipri_dqm_h[i]) {
		dqm_release(tx_hipri_dqm_h[i], (DQM_F_TX | DQM_F_RX));
		pr_debug("%s: release DQM Q = %px\n", __func__, tx_hipri_dqm_h[i]);
		tx_hipri_dqm_h[i] = 0;
	}
	if (tx_guest_dqm_h[i]) {
		dqm_release(tx_guest_dqm_h[i], (DQM_F_TX | DQM_F_RX));
		pr_debug("%s: release DQM Q = %px\n", __func__, tx_guest_dqm_h[i]);
		tx_guest_dqm_h[i] = 0;
	}
#endif /* !USE_DQM_OFFLOAD */

	if (wler_config_proc_fs != NULL) {
		remove_proc_entry(WLER_PROC_FS "/wler_config", NULL);
		wler_config_proc_fs = NULL;
	}
	if (wler_proc_fs != NULL) {
		remove_proc_entry(WLER_PROC_FS "/pkt_stats", NULL);
		remove_proc_entry(WLER_PROC_FS, NULL);
		wler_proc_fs = NULL;
	}
#ifdef PKTC
	wlerpktc_fini();
#endif /* PKTC */

#if defined(USE_TX_TASKLET)
	tasklet_kill(&(wler_tx_tasklet[0]));
	tasklet_kill(&(wler_tx_tasklet[1]));
	if (dhd_wl_instances == 3)
		tasklet_kill(&(wler_tx_tasklet[2]));
#endif /* USE_TX_TASKLET */

	if (wl_erouter_initialized != 0) {
		unregister_fpm_notifier(&wler_nb_fpm);
		wl_erouter_initialized = 0;
#if defined(WL_FPM_IN_SKB)
		wlerouter_deinit_fpm_in_skb();
#endif /* WL_FPM_IN_SKB */
	}
	pr_debug("%s: <--\n", __func__);
	return 0;
}
EXPORT_SYMBOL(wl_erouter_release);

#if defined(BCMDONGLEHOST) || defined(WLEROUTER_AS_MODULE)
static int wler_allowed_unit;
static int wler_allowed_bus;

static int wler_setup(const char *str)
{
	   if (strstr(str, "wl0")) {
			   wler_allowed_unit |= (1 << 0);
			   wler_allowed_bus  |= (1 << 1);
			   pr_info("CMWIFI_EROUTER Enabled for wl0\n");
	   } else {
			   pr_info("CMWIFI_EROUTER Disabled for wl0\n");
	   }
	   if (strstr(str, "wl1")) {
			   wler_allowed_unit |= (1 << 1);
			   wler_allowed_bus  |= (1 << 3);
			   pr_info("CMWIFI_EROUTER Enabled for wl1\n");
	   } else {
			   pr_info("CMWIFI_EROUTER Disabled for wl1\n");
	   }
	   if (strstr(str, "wl2")) {
			   wler_allowed_unit |= (1 << 2);
			   wler_allowed_bus  |= (1 << 5);
			   pr_info("CMWIFI_EROUTER Enabled for wl2\n");
	   } else {
			   pr_info("CMWIFI_EROUTER Disabled for wl2\n");
	   }
	   return 0;
}

int nowler;
module_param_named(nowler, nowler, int, 0644);
MODULE_PARM_DESC(nowler, "Enable/Disable wler");

static const char *device_names;

static int dhd_erouter_init_devices(void)
{
	struct device_node *topnode = of_find_node_by_path("/wler_rfap");
	device_names = "nowler";
	if (topnode && !nowler)
		of_property_read_string(topnode, "dev-names", &device_names);
	/* If device node 'wler_rfap' and/or parameter 'dev-names' are
	 *  not present, then assume  wler is disabled on all devices
	 */
	wler_setup(device_names);
	return 0;
}

bool wler_is_accelerated(int unit, int bus_num, bool use_unit)
{
	if (!device_names) {
		dhd_erouter_init_devices();
		wl_erouter_initialize();
	}
	/* only accelerate wl0 and wl1 */
	if (use_unit)
	{
		/* if ((unit == 0) || (unit == 1) || (unit == 2)) */
		if (wler_allowed_unit & (1<<unit))
			return true;
	}
	else
	{
		/* wl0 PCIE BUS#1, wl1 PCIE BUS#3 */
		/* if ((bus_num == 1) || (bus_num == 3) || (bus_num == 5)) */
		if (wler_allowed_bus & (1<<bus_num))
			return true;
	}
	return false;
}

/*
 * Debug print for the skb structure.
 *      p is a sk_buff structure
 *      num_data_bytes is the number of skb->data bytes to print
 */
void dhder_dump_pktskb_force(void *p, int num_data_bytes, int head_adj, const char *caller)
{
	int i;
	unsigned char *pData;
	struct sk_buff *skb = (struct sk_buff *)p;
	u32 *wler_cntxt;

	pr_err("dumping pktskb force p=%p\n", skb);
	wler_cntxt = (u32 *)GET_WLER_CNTXT((u32)skb);

	/* SKIP non broadcast packets. */
	/* if(pData[0] != 0xff) */
	/* return; */

	printk("SKB Raw Dump: Caller = %s\n", caller);
	printk("    skb: %08x\n", (u32)skb);
	printk("    skb->len: %d\n", skb->len);
	printk("    skb->truesize: %d\n", skb->truesize);
	printk("    skb->prev: %08x\n", (u32)skb->prev);
	printk("    skb->next: %08x\n", (u32)skb->next);
	printk("    skb->head: %08x\n", (u32)skb->head);
	printk("    skb->data: %08x, data-head = %d\n", (u32)skb->data,
		((u32)skb->data-(u32)skb->head));
	printk("    skb->tail: %08x, tail-data = %d\n", (u32)skb->tail,
		((u32)skb->tail-(u32)skb->data));
	printk("    skb->end: %08x, end-tail = %d\n", (u32)skb->end,
		((u32)skb->end-(u32)skb->tail));
	printk("    skb->mac_header = %08x\n", (u32)skb->mac_header);

	printk("    SHINFO size: %d\n", SKB_DATA_ALIGN(sizeof(struct sk_buff)));
	printk("    SKBUFF size: %d\n", SKB_DATA_ALIGN(sizeof(struct skb_shared_info)));
	printk("    NET_SKB_PAD size: %d\n", NET_SKB_PAD);
	printk("    skb->shinfo: %08x\n", (u32)skb_shinfo(skb));
	printk("	wler_context = %08x\n", (u32)wler_cntxt);
	printk("	   wler_context[0] = %08x\n", (u32)wler_cntxt[0]);
	printk("	   wler_context[1] = %08x\n", (u32)wler_cntxt[1]);
	printk("\n Orig Token = %08x\n", (u32)(wler_cntxt[0]));

	/* Some calls to dump occur after the MAC header has been offset. Adjust
	 * the data start location for this.
	 */
	pData = (unsigned char *)((unsigned int)skb->data - head_adj);

	printk("DEST MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
		pData[0], pData[1], pData[2], pData[3], pData[4], pData[5]);
	printk("SRC MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
		pData[6], pData[7], pData[8], pData[9], pData[10], pData[11]);
	printk("PORT: %02x%02x\n", pData[12], pData[13]);

	if (num_data_bytes) {
		printk("    Raw Packet Data:\n\t");
		for (i = 0; i < num_data_bytes; i++)
			pr_err("%x ", pData[i]);
		printk("\n");
	}
}
EXPORT_SYMBOL(dhder_dump_pktskb_force);
#endif /* BCMDONGLEHOST */

#if defined(WL_FPM_IN_SKB)
static void
wlerouter_deinit_fpm_in_skb(void)
{
	pr_err("wler: Tx skb pre-alloc use cnts: %d overflow: %d\n", tx_list_cnt,
			tx_list_overflow);
	pr_err("wler: Rx skb pre-alloc use cnts: %d overflow: %d\n", rx_list_cnt,
			rx_list_overflow);
}

static void
wlerouter_init_fpm_in_skb(void)
{
	int cnt = 0;
	fpm_in_skbuff_t *fskb;

	fskb = fskb_rx_list;
	fskb->type = FPM_IN_SKB_RX_LIST;
	rx_list_cnt = 0;
	for (cnt = 0; cnt < MAX_SKB_RX_PKT_QUEUE_LEN; cnt++) {
		fskb->np = &rx_fskb[cnt];
		memset(&rx_fskb[cnt], 0, sizeof(fpm_in_skbuff_t));
		rx_fskb[cnt].type = FPM_IN_SKB_RX_LIST;
		fskb = fskb->np;
	}
	/* set last element next to NULL */
	fskb->np = NULL;

	fskb = fskb_tx_list;
	fskb->type = FPM_IN_SKB_TX_LIST;
	tx_list_cnt = 0;
	for (cnt = 0; cnt < MAX_SKB_TX_PKT_QUEUE_LEN; cnt++) {
		fskb->np = &tx_fskb[cnt];
		memset(&tx_fskb[cnt], 0, sizeof(fpm_in_skbuff_t));
		tx_fskb[cnt].type = FPM_IN_SKB_TX_LIST;
		fskb = fskb->np;
	}
	/* set last element next to NULL */
	fskb->np = NULL;

	FPM_LIST_LOCK_INIT();

}

static int
wlerouter_invalid_recycle(struct sk_buff *skb)
{
	panic("WLER - FPM_IN_SKB, invalid fpm recyle from wl driver\n");
	return 0;
}

static struct sk_buff *
wlerouter_get_skb_header(int dir)
{
	fpm_in_skbuff_t *fskb = NULL;
	fpm_in_skbuff_t *head = NULL;
	unsigned long flags;

#ifdef BCMDONGLEHOST
	dump_stack();
#endif /* BCMDONGLEHOST */

	if (dir == WL_DIR_TX) {
		head = fskb_tx_list;
	}
	else if (dir == WL_DIR_RX) {
		head = fskb_rx_list;
	}
	else {
		panic("%s: a packet requested with dir = %d\n", __FUNCTION__, dir);
		return NULL;
	}

	/* remove a node from front and return */
	FPM_LOCK_LIST(head->type);

	if (!head->np) {
		FPM_UNLOCK_LIST(head->type);
		return NULL;
	}

	fskb = head->np;
	head->np = fskb->np;
	fskb->np = NULL;

	if (fskb->isalloced) {
		panic("allocating already alloced packet\n");
		return NULL;
	}
	if (fskb->type != head->type) {
		panic("fskb->type (%d) != dir(%d)\n",
			fskb->type, dir);
		return NULL;
	}
	/* clearing everything including pktc info, cb etc */
	memset(fskb, 0, sizeof(fpm_in_skbuff_t));
	fskb->type = head->type;
	fskb->s.recycle_shinfo = (void *)&fskb->shinfo;
	fskb->s.recycle = wlerouter_invalid_recycle;
	if (dir == WL_DIR_TX)
		tx_list_cnt++;
	else if (dir == WL_DIR_RX)
		rx_list_cnt++;

	fskb->isalloced = 1;

	FPM_UNLOCK_LIST(head->type);

	return (struct sk_buff *)fskb;
}

void
wlerouter_free_skb_header(struct sk_buff *skb)
{
	fpm_in_skbuff_t *list = NULL;
	fpm_in_skbuff_t *fskb = (fpm_in_skbuff_t *)skb;
	unsigned long flags;
	u32 *wler_cntxt;
#ifdef BCMDONGLEHOST
	dump_stack();
#endif /* BCMDONGLEHOST */

	wler_cntxt = (u32 *)GET_WLER_CNTXT((u32)skb);
	wler_cntxt[0] = 0;
	wler_cntxt[1] = 0;
	if (!fskb->isalloced) {
		panic("freeing a unalloced packet dir = %d\n", fskb->type);
		return;
	}

	FPM_LOCK_LIST(fskb->type);
	if (fskb->type == FPM_IN_SKB_TX_LIST) {
		list = fskb_tx_list;
		tx_list_cnt--;
	}
	else if (fskb->type == FPM_IN_SKB_RX_LIST) {
		list = fskb_rx_list;
		rx_list_cnt--;
	}
	else {
		panic("%s: a packet passed with dir = %d\n", __FUNCTION__, fskb->type);
		return;
	}

	memset(fskb, 0, sizeof(struct sk_buff));
	fskb->isalloced = 0;
	fskb->type = list->type;
	fskb->np = list->np;
	list->np = fskb;
	FPM_UNLOCK_LIST(fskb->type);

	return;
}

static struct sk_buff*
wlerouter_get_skb_prealloc_pool(void *pdev, int dir)
{
	struct sk_buff *skb;
	skb = wlerouter_get_skb_header(dir);

	if (!skb) {
		if (dir == WL_DIR_TX)
			tx_list_overflow++;
		else
			rx_list_overflow++;

	}
	return skb;
}
#endif /* WL_FPM_IN_SKB */

#if defined(WLEROUTER_AS_MODULE)
EXPORT_SYMBOL(wl_erouter_start_tx_cb);
EXPORT_SYMBOL(wler_phys);
EXPORT_SYMBOL(wler_virt);
EXPORT_SYMBOL(wler_dma_flush);
EXPORT_SYMBOL(wler_dma_invalidate);
EXPORT_SYMBOL(wl_erouter_start_rx);
EXPORT_SYMBOL(wler_is_accelerated);
EXPORT_SYMBOL(wlan_to_linux_rx_hook);
#endif /* WL_EROUTER_AS_MODULE */
#endif /* CMWIFI && CMWIFI_EROUTER && CONFIG_BCM_RUNNER */
