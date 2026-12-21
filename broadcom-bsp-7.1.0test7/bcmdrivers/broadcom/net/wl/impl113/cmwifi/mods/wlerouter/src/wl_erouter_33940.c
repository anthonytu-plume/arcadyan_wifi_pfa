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
 * $Id: wl_erouter_33940.c 816729 2022-09-29 22:42:19Z $
 */
#if defined(CMWIFI) && defined(CMWIFI_EROUTER) && defined(CMWIFI_33940)
/*
 * For CM33940 - netxl layer is used for acceleration
 * The reason to create erouter hooks for 33940 is
 * - to avoid adding exception in common code
 * - reduce 33940 platform spill over to wl/dhd common files
 * - maintaining familarity with existing apis, framework
 * - warn if any of erouter function is invoked in error
 */
#if !defined(WLEROUTER_AS_MODULE)
#error "CM33940 only support wlerouter_as_module mode"
#endif /* WLEROUTER_AS_MODULE */

#include <typedefs.h>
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
#include <bcmutils.h>
#include <wl_erouter.h>
#include <linux/atomic.h>
#include <dqnet.h>
#include <wler_utils.h>

#define MAX_CMWIFI_SSID_PER_RADIO 16

#define MAC_HDR_LEN	ETH_HLEN

#if defined(BCM_DHD_RUNNER)
#include "host_api_defs.h"
#include "interface_defs_rg.h"
#include "gfap_host_api.h"
#define PRIMARY_FAP_IF_ID		0
static struct net_device *ndevs0[MAX_CMWIFI_SSID_PER_RADIO];
static struct net_device *ndevs1[MAX_CMWIFI_SSID_PER_RADIO];
static struct net_device *ndevs2[MAX_CMWIFI_SSID_PER_RADIO];
static int num_rdpa_if_ssid_per_radio = MAX_CMWIFI_SSID_PER_RADIO;

static u32 wlan_fap_id_list[3] = {
	GFAP_RG_IF_PCIE0, GFAP_RG_IF_PCIE1, GFAP_RG_IF_PCIE2
};

/* WiFi DHD and dqnet callbacks, and callouts
 *      registration struct dhd_erouter_cb, and dqnet_dhdol_info_t
 *      note legacy impl. casted, and on the stack in early DoR impl.
 *      struct alignment needs to be matched.
 *      Followings are used to decouple the matching alignments
 */
static dqnet_dhdol_info_t wl_dqnet_cbs[NUM_WLIFS][MAX_CMWIFI_SSID_PER_RADIO];
#endif /* BCM_DHD_RUNNER */

typedef int (*xmit_fn_t)(struct sk_buff *skb, struct net_device *dev);
static xmit_fn_t xmit_fn[NUM_WLIFS] = {NULL};

#define WLER_PROC_FS				"driver/wler"

static struct proc_dir_entry *wler_proc_fs = NULL;
static struct proc_dir_entry *wler_config_proc_fs = NULL;
static ssize_t wler_read_wler_stats(
	struct file *filp, char __user *buffer, size_t length, loff_t *data);
static ssize_t wler_read_config(
	struct file *filp, char __user *buffer, size_t length, loff_t *data);
static ssize_t wler_write_config(
	struct file *filp, const char __user *buffer, size_t length, loff_t *data);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0))
static const struct proc_ops wler_proc_ops = {
	.proc_read	= wler_read_wler_stats,
};

static const struct proc_ops wler_config_proc_ops = {
	.proc_read	= wler_read_config,
	.proc_write	= wler_write_config,
};
#else
static const struct file_operations wler_proc_ops = {
	.owner	= THIS_MODULE,
	.read	= wler_read_wler_stats,
};

static const struct file_operations wler_config_proc_ops = {
	.owner	= THIS_MODULE,
	.read	= wler_read_config,
	.write	= wler_write_config,
};
#endif /* (LINUX_VERSION_CODE >= KERNEL_VERSION(5, 6, 0)) */

/* wler rx/tx stats */
static unsigned int netif_rx_dropped = 0;
static unsigned int netif_rx_calls = 0;
static unsigned int wlan_rx_calls = 0;
static unsigned int wlan_pktc_next_err = 0;
static unsigned int wlan_skb_next_err = 0;
static unsigned int wlan_rx_event_q_process_preempt = 0;

static unsigned int wlan_tx_event_q_overflow = 0;
static unsigned int wlan_tx_event_q_process_preempt = 0;
static unsigned int wlan_tx_event_dev_xmit = 0;

/* driver tx config, rx config: tbd */
static unsigned int wler_txq_threshold = 4096;
static unsigned int wler_txq_preempt_budget = 256;
static unsigned int wler_rxq_preempt_budget = 128;
static unsigned int wler_txq_yield_usec = 100;
static unsigned int wler_rxq_yield_usec = 100;
/* every 4k packet = 256 * 16, if under stress */
static unsigned int wler_tx_yield_threshold = 16;
static unsigned int wler_rx_yield_threshold = 16;
static unsigned int wler_tx_yield_cnt = 0;
static unsigned int wler_rx_yield_cnt = 0;
static unsigned int wler_tx_yield_total = 0;
static unsigned int wler_rx_yield_total = 0;

/* locks for access to stats when reading through proc file system */
static DEFINE_SPINLOCK(wler_rx_stats_lock);
static DEFINE_SPINLOCK(wler_tx_stats_lock);

static struct fpm_hw_info fpm_info;
static int token_pad_size;
static u64 fpm_virt_base[2];
static u64 fpm_virt_offset[2];
static u64 skb_sharedinfo_size;

static void
wler_clear_rx_stats_locked(void)
{
	unsigned long flags;

	spin_lock_irqsave(&wler_rx_stats_lock, flags);
	netif_rx_dropped = 0;
	netif_rx_calls = 0;
	wlan_rx_calls = 0;
	wlan_rx_event_q_process_preempt = 0;
	wler_rx_yield_total = 0;
	spin_unlock_irqrestore(&wler_rx_stats_lock, flags);
}

static void
wler_clear_tx_stats_locked(void)
{
	unsigned long flags;

	spin_lock_irqsave(&wler_tx_stats_lock, flags);
	wlan_tx_event_dev_xmit = 0;
	wlan_tx_event_q_process_preempt = 0;
	wlan_tx_event_q_overflow  = 0;
	wler_tx_yield_total = 0;
	spin_unlock_irqrestore(&wler_tx_stats_lock, flags);
}

static int def_xmit_fn(struct sk_buff *skb, struct net_device *dev)
{
	pr_err("Error: device %s: netxl opmode: use driver api for xmit\n", dev->name);
	wlerouter_free_skb(skb);
	return -1;
}

/*
 * Returns the number of extra pad bytes that are used by the CMWIFI_EROUTER
 * shim module to hold extra context data.
 */
int wler_dqnet_privdata_size(void)
{
	return dqnet_priv_data_size();
}
EXPORT_SYMBOL(wler_dqnet_privdata_size);

bool wler_is_accelerated(int unit, int bus_num, bool use_unit)
{
#if !defined(BCM_DHD_RUNNER)
	return false;
#else /* BCM_DHD_RUNNER */
	return true;
#endif /* BCM_DHD_RUNNER */
}

/* 33940: netxl opeational mode: all buffers are linux allocated */
int wler_is_native_buffer(void *skb_in, uintptr addr)
{
	struct sk_buff *skb = (struct sk_buff *)skb_in;
	int is_fpm = 0;

	/* if skb is passed, use skb->head to check buffer */
	if (skb)
		is_fpm = fpm_is_fpm_buf_wler((void *)skb->head);
	else
		is_fpm = fpm_is_fpm_buf_wler((void *)addr);

	return is_fpm;
}
EXPORT_SYMBOL(wler_is_native_buffer);

/* Physical to Virtual/ Virtual to Physical memory pointer converters. */
uintptr wler_phys(uintptr adr)
{
	if (!fpm_virt_base[1] || adr < fpm_virt_base[1])
		return (adr - fpm_virt_offset[0]);
	else
		return (adr - fpm_virt_offset[1]);
}

uintptr wler_virt(uintptr adr)
{
	if (!fpm_virt_base[1] || adr < fpm_info.pool_base[1])
		return (adr + fpm_virt_offset[0]);
	else
		return (adr + fpm_virt_offset[1]);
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

struct sk_buff* wlerouter_alloc_skb(void *pdev, int len, bool internal_use)
{
	struct sk_buff *skb;
	if (len < ETH_FRAME_LEN)
		len = ETH_FRAME_LEN;
	skb = netdev_alloc_skb((struct net_device *)pdev, len);
	if (skb) {
		PKTSETCLINK(skb, NULL);
		PKTCCLRATTR(skb);
	}
	return skb;
}
EXPORT_SYMBOL(wlerouter_alloc_skb);

void* wler_clone_skbuf(void *p)
{
	struct sk_buff *skb;
	skb = skb_clone((struct sk_buff *)p, GFP_ATOMIC);
	if (skb) {
		PKTSETCLINK(skb, NULL);
		PKTCCLRATTR(skb);
	}
	return skb;
}
EXPORT_SYMBOL(wler_clone_skbuf);

static void wlerouter_cleanup_skb(struct sk_buff *skb)
{
#if defined(CONFIG_BCM_KF_CM) && defined(CONFIG_SKB_RECYCLE)
	uintptr_t buf = (uintptr_t)skb->head;

	/* Please refer to skbuff.h and netxl_fpm_recycle/dqnet_fpm_recycle.
	 * Note that all fpm buffers are chunk_size aligned.
	 */
	if ((buf & (fpm_info.chunk_size - 1)) || !fpm_is_fpm_buf((void *)buf)) {
		skb->recycle = NULL;
		skb->recycle_shinfo = NULL;
		skb->recycle_arg = 0;
		skb->recycle_hw_data = 0;
	}
#endif /* CONFIG_BCM_KF_CM && CONFIG_SKB_RECYCLE */
}

int wlerouter_free_skb(struct sk_buff *skb)
{
	struct sk_buff *skb_next = NULL;
#ifdef PKTC
	do {
		skb_next = PKTCLINK(skb);
#endif /* PTKC */
		wlerouter_cleanup_skb(skb);
		dev_kfree_skb(skb);
#ifdef PKTC
		skb = skb_next;
	} while (skb);
#endif /* PTKC */

	return 0;
}
EXPORT_SYMBOL(wlerouter_free_skb);

/*
 * Called at WLAN driver init to setup any resources needed for
 * packet handling from WLAN driver to the FAP based routing
 * and acceleration system.
 *
 * Args:
 *     - None
 */

static int wl_erouter_initialized = 0;

int wl_erouter_initialize(void)
{
	int i;

	/* Call once */
	if (wl_erouter_initialized)
		return 0;

	/* initialize def xmit_fn */
	for (i = 0; i < NUM_WLIFS; i++) {
		xmit_fn[i] = (void *)def_xmit_fn;
	}

	wl_erouter_initialized = 1;

	/* Create Proc entry only if it is null */
	if (wler_proc_fs == NULL) {
		wler_proc_fs = proc_mkdir(WLER_PROC_FS, NULL);
		if (!wler_proc_fs) {
			pr_err("%s: Failed to create WLER PROC directory\n", __func__);
			return -1;
		}
		wler_proc_fs = proc_create(
				WLER_PROC_FS "/wler_stats",
				0644, NULL, &wler_proc_ops);
		if (wler_proc_fs == NULL) {
			remove_proc_entry(WLER_PROC_FS, NULL);
			pr_err("%s: Failed to create wler_stats\n", __func__);
			return -1;
		}
		wler_config_proc_fs = proc_create(
				WLER_PROC_FS "/wler_config",
				0644, NULL, &wler_config_proc_ops);
		if (wler_config_proc_fs == NULL) {
			remove_proc_entry(WLER_PROC_FS "/wler_stats", NULL);
			remove_proc_entry(WLER_PROC_FS, NULL);
			pr_err("%s: Failed to create wler_config\n", __func__);
			return -1;
		}
	}

	/* Get packet memory parameters from the FPM token driver. */
	fpm_get_hw_info(&fpm_info);
	fpm_virt_base[0] = (u64)fpm_buf_phys_to_virt(fpm_info.pool_base[0]);
	fpm_virt_base[1] = (u64)fpm_buf_phys_to_virt(fpm_info.pool_base[1]);
	fpm_virt_offset[0] = (fpm_virt_base[0] - fpm_info.pool_base[0]);
	fpm_virt_offset[1] = (fpm_virt_base[1] - fpm_info.pool_base[1]);
	token_pad_size = fpm_info.net_buf_tail_pad;
	skb_sharedinfo_size = SKB_DATA_ALIGN(sizeof(struct skb_shared_info));

	printk("    FPM Virtual Base 0 is: %llx\n", fpm_virt_base[0]);
	printk("    FPM Virtual Base 1 is: %llx\n", fpm_virt_base[1]);
	printk("    FPM Virt/Phys Offset 0 is: %llx\n", fpm_virt_offset[0]);
	printk("    FPM Virt/Phys Offset 1 is: %llx\n", fpm_virt_offset[1]);
	printk("    FPM token_offset_size = %d\n", fpm_info.net_buf_head_pad);
	printk("    FPM token_pad_size = %d\n", token_pad_size);
	printk("    FPM Chunk Size = %d\n", fpm_info.chunk_size);
	printk("    SKB Buff Size = %lx\n", sizeof(struct sk_buff));
	printk("    SKB Shared Info Size = %llx\n", skb_sharedinfo_size);
	printk("    NET_SKB_PAD size: %d\n", NET_SKB_PAD);
	printk("    Max used shared info size = %lx\n",
		offsetof(struct skb_shared_info, dataref));
	printk("    Max Token Alloc Size = %d\n",
		(2048 + fpm_info.net_buf_head_pad + token_pad_size));

	return 0;
}
EXPORT_SYMBOL(wl_erouter_initialize);

/*
 * Called to register a start_tx_fn callback instead of static
 * callback compiled in.
 */
int wl_erouter_start_tx_cb(struct net_device *dev, void *start_tx_fn)
{
	pr_err("%s: xmit_cb: using driver xmit function dev-name: %s\n",
			__func__, dev->name);
	return 0;
}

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
	int ifindex;
#if defined(BCM_DHD_RUNNER)
	dqnet_dhdol_info_t *dqnet_cb = NULL;
#endif /* BCM_DHD_RUNNER */

	if (cb) {
		ifindex = cb->wl_id;
	} else {
		pr_err("%s: ERROR ret 0\n", __func__);
		return 0;
	}
	if (ifindex < 0)
		return -1;
#if !defined(BCM_DHD_RUNNER)
	return 0;
#else /* BCM_DHD_RUNNER */
	/* The zero instance always holds the primary network. */
	if (ifindex == 0) {
		ndevs0[0] = dev;
	} else if (ifindex == 1) {
		ndevs1[0] = dev;
	} else {
		ndevs2[0] = dev;
	}

	dqnet_cb = &wl_dqnet_cbs[ifindex][PRIMARY_FAP_IF_ID];
	wler_wl2dqnet_cbs(cb, dqnet_cb);

#if defined(BCM_DHD_TX_ON_RUNNER) && defined(DQNET_DOR_API_V2)
	/* Open a connection to the DQNET network interface. */
	if (dqnet_wifi_open_ext2(dev, wlan_fap_id_list[ifindex], PRIMARY_FAP_IF_ID,
		dqnet_cb) == 0) {
		pr_err("%s: dqnet_wifi_open_ext2 dor v2 for ifindex=%d successfully\n",
			__func__, ifindex);
	}
	else
#endif /* BCM_DHD_TX_ON_RUNNER && DQNET_DOR_API_V2 */
	if (dqnet_wifi_open_ext(dev, wlan_fap_id_list[ifindex], PRIMARY_FAP_IF_ID,
		dqnet_cb) < 0) {
		pr_err("%s: dqnet_wifi_open_ext err ifindex=%d\n", __func__, ifindex);
		wl_erouter_release(ifindex);
		goto err_exit;
	}

	/* registered successfully, sync */
	wler_dqnet2wl_cbs(cb, dqnet_cb);
#ifdef DQNET_DOR_TX_FLUSH
	pr_err("%s: ifindex=%d dhdol_tx_flush=0x%p\n", __func__, ifindex, cb->dhdol_tx_flush);
#endif /* DQNET_DOR_TX_FLUSH */

	return 0;
err_exit:
	pr_err("Error initializing wl%d\n", ifindex);
	return -1;
#endif /* BCM_DHD_RUNNER */
}
EXPORT_SYMBOL(wl_erouter_start);

int
wl_erouter_stop(int wlan_index, struct dhd_erouter_cb *cb)
{
#if !defined(BCM_DHD_RUNNER)
	return 0;
#else /* BCM_DHD_RUNNER */
	int ret;
	struct net_device **cur_devs;
	int ifindex;

	if (cb)
		ifindex = cb->wl_id;
	else {
		return 0;
	}

	pr_info("%s: --> ifindex %d\n", __func__, ifindex);

	if (ifindex == 0) {
		cur_devs = ndevs0;
	} else if (ifindex == 1) {
		cur_devs = ndevs1;
	} else {
		cur_devs = ndevs2;
	}

	if (cur_devs[0] == NULL) {
		pr_err("%s: wl%d is not initializd\n", __FUNCTION__, wlan_index);
		return 0;
	}

	ret = dqnet_wifi_close(cur_devs[0]);

	return ret;
#endif /* BCM_DHD_RUNNER */
}
EXPORT_SYMBOL(wl_erouter_stop);

/* Used for adding secondary-wifi interfaces (VAP) */
int wl_erouter_addif(struct net_device *dev, int wlan_index, int subid,
	struct dhd_erouter_cb *cb)
{
#if !defined(BCM_DHD_RUNNER)
	return subid;
#else  /* BCM_DHD_RUNNER */
	struct net_device **cur_devs;
	int status = -1;
	int ifindex;

	dqnet_dhdol_info_t *dqnet_cb = NULL;

	if (cb)
		ifindex = cb->wl_id;
	else {
		/* cb == NULL, NIC default, return subid */
		return subid;
	}

	pr_info("%s: --> ifindex %d subid %d \n", __func__, ifindex, subid);
	/* The zero instance always holds the primary network. */
	if (ifindex == 0)
		cur_devs = ndevs0;
	else if (ifindex == 1)
		cur_devs = ndevs1;
	else
		cur_devs = ndevs2;

	if (subid >= num_rdpa_if_ssid_per_radio) {
		pr_err("%s: ERROR: guest network ID (%d) exceeds maximum allowed!\n",
				__func__, subid);
		return status;
	} else if (subid < 1) {
		pr_err("%s: ERROR: guest network ID (%d) is less than minimum allowed!\n",
				__func__, subid);
		return status;
	}

	dqnet_cb = &wl_dqnet_cbs[ifindex][subid];
	wler_wl2dqnet_cbs(cb, dqnet_cb);

#if defined(BCM_DHD_TX_ON_RUNNER) && defined(DQNET_DOR_API_V2)
	if ((status = dqnet_wifi_open_ext2(dev,
			wlan_fap_id_list[ifindex], subid, dqnet_cb)) == 0) {
		cur_devs[subid] = dev;

		/* registered successfully, sync */
		wler_dqnet2wl_cbs(cb, dqnet_cb);

		pr_err("%s: dqnet_wifi_open_ext2 for ifindex=%d subif=%d successfully\n",
				__func__, ifindex, subid);
	}
	else
#endif /* BCM_DHD_TX_ON_RUNNER && DQNET_DOR_API_V2 */
	if ((status = dqnet_wifi_open_ext(dev,
		wlan_fap_id_list[ifindex], subid, dqnet_cb)) == 0)
		cur_devs[subid] = dev;

	pr_info("%s: --> status %d ifindex %d subid %d \n", __func__, status, ifindex, subid);
	/* no error return subid */
	return (status != -1) ? subid : -1;
#endif /* BCM_DHD_RUNNER */
}
EXPORT_SYMBOL(wl_erouter_addif);

int wl_erouter_delif(int wlan_index, int subid, struct dhd_erouter_cb *cb)
{
#if !defined(BCM_DHD_RUNNER)
	return 0;
#else /* BCM_DHD_RUNNER */
	int status = -1;
	struct net_device **cur_devs;
	int ifindex;

	if (cb)
		ifindex = cb->wl_id;
	else {
		return 0;
	}
	pr_info("%s: --> ifindex %d subid %d \n", __func__, ifindex, subid);

	/* The zero instance always holds the primary network. */
	if (ifindex == 0)
		cur_devs = ndevs0;
	else if (ifindex == 1)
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
	return status;
#endif /* BCM_DHD_RUNNER */
}
EXPORT_SYMBOL(wl_erouter_delif);

int BCMFASTPATH wl_erouter_start_rx(struct net_device *ndev)
{
	return 0;
}

void BCMFASTPATH
wlan_to_linux_rx_hook(int wlan_index, int subid_index, struct sk_buff *skb)
{
	struct net_device *dev;
	int status;
#ifdef PKTC
	struct sk_buff *skb_next = NULL;
#endif /* PTKC */
	unsigned long flags;
	unsigned int rx_calls = 0;
	unsigned int rx_dropped = 0;

	dev = skb->dev;
	ASSERT(dev != NULL);
#ifdef PKTC
	do {
		if (!PKTISCHAINED(skb) && PKTCLINK(skb)) {
			/* error: PKTCLINK should be NULL for unchained packets */
			wlan_pktc_next_err += PKTCCNT(skb)-1;
		}
		else {
			skb_next = PKTCLINK(skb);
		}
		if (skb->next)
		{
			/* error:  skb->next !NULL for packets */
			wlan_skb_next_err++;
		}
		PKTSETCLINK(skb, NULL);
		PKTCCLRATTR(skb);
#endif /* PTKC */
		skb->dev = dev;
		if (in_interrupt())
			status = netif_rx(skb);
		else
			status = netif_rx_ni(skb);
		rx_calls++;
		if (status == NET_RX_DROP) {
			rx_dropped++;
		}
#ifdef PKTC
		skb = skb_next;
		if (skb)
			skb->protocol = eth_type_trans(skb, dev);
	} while (skb);
#endif /* PTKC */

	/* update rx stats */
	spin_lock_irqsave(&wler_rx_stats_lock, flags);
	wlan_rx_calls++;
	netif_rx_dropped += rx_dropped;
	netif_rx_calls += rx_calls;
	spin_unlock_irqrestore(&wler_rx_stats_lock, flags);

	return;
}

/*
 * WLAN shim module cleanup and de-register functions.
 */
int wl_erouter_release(int wlan_index)
{
	if (wler_config_proc_fs != NULL) {
		remove_proc_entry(WLER_PROC_FS "/wler_config", NULL);
		wler_config_proc_fs = NULL;
	}
	if (wler_proc_fs != NULL) {
		remove_proc_entry(WLER_PROC_FS "/wler_stats", NULL);
		remove_proc_entry(WLER_PROC_FS, NULL);
		wler_proc_fs = NULL;
	}

	return 0;
}
EXPORT_SYMBOL(wl_erouter_release);

void dhder_dump_pktskb_force(void *p, int num_data_bytes, int head_adj, const char *caller)
{
	/* stub for 33940 platform: netxl mode */
}
EXPORT_SYMBOL(dhder_dump_pktskb_force);
/*
 * Debug print for the skb structure.
 *	p is a sk_buff structure
 *      num_data_bytes is the number of skb->data bytes to print
 */
void wler_dump_pktskb(void *p, int num_data_bytes, int head_adj, const char *caller)
{
	/* stub for 33940 platform: netxl mode */
}
EXPORT_SYMBOL(wler_dump_pktskb);

void BCMFASTPATH
wlan_to_wler_event_hook(int wlan_index, int event, int *data)
{
	unsigned long flags;

	switch (event) {
		case WLER_EVENT_TXQ_OVERFLOW:
			spin_lock_irqsave(&wler_tx_stats_lock, flags);
			wlan_tx_event_q_overflow++;
			if (!wler_txq_threshold) {
				wler_txq_threshold = *data;
			}
			if (wler_txq_threshold != *data) {
				*data = wler_txq_threshold;
			}
			spin_unlock_irqrestore(&wler_tx_stats_lock, flags);
			break;
		case WLER_EVENT_TXQ_PROCESS_PREEMPT:
			spin_lock_irqsave(&wler_tx_stats_lock, flags);
			wlan_tx_event_q_process_preempt++;
			wler_tx_yield_cnt++;
			if (!wler_txq_preempt_budget) {
				wler_txq_preempt_budget = *data;
			}
			if (wler_txq_preempt_budget != *data) {
				*data = wler_txq_preempt_budget;
			}
			spin_unlock_irqrestore(&wler_tx_stats_lock, flags);
			break;
		case WLER_EVENT_TX_PROCESS_YIELD:
			spin_lock_irqsave(&wler_tx_stats_lock, flags);
			if (wler_tx_yield_cnt >= wler_tx_yield_threshold) {
				wler_tx_yield_cnt = 0;
				wler_tx_yield_total++;
				if (wler_txq_yield_usec) {
					*data = wler_txq_yield_usec;
				}
			}
			spin_unlock_irqrestore(&wler_tx_stats_lock, flags);
			break;
		case WLER_EVENT_RX_PROCESS_YIELD:
			spin_lock_irqsave(&wler_rx_stats_lock, flags);
			if (wler_rx_yield_cnt >= wler_rx_yield_threshold) {
				wler_rx_yield_cnt = 0;
				wler_rx_yield_total++;
				if (wler_rxq_yield_usec) {
					*data = wler_rxq_yield_usec;
				}
			}
			spin_unlock_irqrestore(&wler_rx_stats_lock, flags);
			break;
		case WLER_EVENT_DEV_XMIT:
			spin_lock_irqsave(&wler_tx_stats_lock, flags);
			wlan_tx_event_dev_xmit += *data;
			spin_unlock_irqrestore(&wler_tx_stats_lock, flags);
			break;
		case WLER_EVENT_RXQ_PROCESS_PREEMPT:
			spin_lock_irqsave(&wler_rx_stats_lock, flags);
			wlan_rx_event_q_process_preempt++;
			wler_rx_yield_cnt++;
			if (!wler_rxq_preempt_budget) {
				wler_rxq_preempt_budget = *data;
			}
			if (wler_rxq_preempt_budget != *data) {
					*data = wler_rxq_preempt_budget;
			}
			spin_unlock_irqrestore(&wler_rx_stats_lock, flags);
			break;
		default:
			printk("%s: unsupported event id = %d\n", __FUNCTION__, event);
			break;
	}
}

static ssize_t
wler_read_wler_stats(struct file *filp, char __user *buffer, size_t length, loff_t *data)
{
	printk("WLER stats:\n");
	printk("wlan txq xmit = %d\n", wlan_tx_event_dev_xmit);
	printk("wlan txq preempt count = %d\n", wlan_tx_event_q_process_preempt);
	printk("wlan txq overflow count = %d\n", wlan_tx_event_q_overflow);
	printk("wlan tx yield count = %d\n", wler_tx_yield_total);
	printk("wlan rx push = %d\n", wlan_rx_calls);
	printk("wlan netif_rx push = %d\n", netif_rx_calls);
	printk("wlan netif_rx drop = %d\n", netif_rx_dropped);
	printk("wlan rxq preempt count = %d\n", wlan_rx_event_q_process_preempt);
	printk("wlan rx yield count = %d\n", wler_rx_yield_total);
	wler_clear_rx_stats_locked();
	wler_clear_tx_stats_locked();
	return 0;
}

static void
wler_dump_config(void)
{
	printk("WLER Config:\n");
	printk("txq threshold = %d\n", wler_txq_threshold);
	printk("txq preempt budget = %d\n", wler_txq_preempt_budget);
	printk("txq process yield usec = %d\n", wler_txq_yield_usec);
	printk("tx yield threshold = %d\n", wler_tx_yield_threshold);
	printk("rxq preempt budget = %d\n", wler_rxq_preempt_budget);
	printk("rxq process yield usec = %d\n", wler_rxq_yield_usec);
	printk("rx yield threshold = %d\n", wler_rx_yield_threshold);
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
	len = count > (sizeof(cmd_buffer) - 1) ? sizeof(cmd_buffer) - 1 : count;
	if (copy_from_user(cmd_buffer, buffer, len)) {
		return (-EFAULT);
	}

	/* force NULL termination */
	cmd_buffer[len] = '\0';
	cmd[len] = '\0';
	/* parsing cmd */
	scan_items = sscanf(cmd_buffer, "%s %d", cmd, &new_val);

	if (scan_items != 2) {
		printk("Cmd Format:\n"
			"[ txq_threshold | txq_preemt_budget ] <val>\n"
			"[ txq_yield_usec | tx_yield_threshold ] <val>\n"
			"[ rxq_preemt_budget| rxq_yield_usec | rx_yield_threshold ] <val>\n");
	}
	else {
		if (!strcmp("txq_threshold", cmd))
			wler_txq_threshold = new_val;
		if (!strcmp("txq_preempt_budget", cmd))
			wler_txq_preempt_budget = new_val;
		if (!strcmp("txq_yield_usec", cmd))
			wler_txq_yield_usec = new_val;
		if (!strcmp("tx_yield_threshold", cmd))
			wler_tx_yield_threshold = new_val;

		if (!strcmp("rxq_preempt_budget", cmd))
			wler_rxq_preempt_budget = new_val;
		if (!strcmp("rxq_yield_usec", cmd))
			wler_rxq_yield_usec = new_val;
		if (!strcmp("rx_yield_threshold", cmd))
			wler_rx_yield_threshold = new_val;
	}
	wler_dump_config();
	return len;
}

#if defined(WLEROUTER_AS_MODULE)
EXPORT_SYMBOL(wl_erouter_start_tx_cb);
EXPORT_SYMBOL(wler_phys);
EXPORT_SYMBOL(wler_virt);
EXPORT_SYMBOL(wler_dma_flush);
EXPORT_SYMBOL(wler_dma_invalidate);
EXPORT_SYMBOL(wl_erouter_start_rx);
EXPORT_SYMBOL(wler_is_accelerated);
EXPORT_SYMBOL(wlan_to_linux_rx_hook);
EXPORT_SYMBOL(wlan_to_wler_event_hook);
#endif /* WL_EROUTER_AS_MODULE */

#endif /* CMWIFI && CMWIFI_EROUTER && CMWIFI_33940 */
