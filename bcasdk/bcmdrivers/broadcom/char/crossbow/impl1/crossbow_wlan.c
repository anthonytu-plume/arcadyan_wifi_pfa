/*
  <:copyright-BRCM:2023:proprietary:standard

  Copyright (c) 2023 Broadcom 
  All Rights Reserved

  This program is the proprietary software of Broadcom and/or its
  licensors, and may only be used, duplicated, modified or distributed pursuant
  to the terms and conditions of a separate, written license agreement executed
  between you and Broadcom (an "Authorized License").  Except as set forth in
  an Authorized License, Broadcom grants no license (express or implied), right
  to use, or waiver of any kind with respect to the Software, and Broadcom
  expressly reserves all rights in and to the Software and all intellectual
  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

  Except as expressly set forth in the Authorized License,

  1. This program, including its structure, sequence and organization,
  constitutes the valuable trade secrets of Broadcom, and you shall use
  all reasonable efforts to protect the confidentiality thereof, and to
  use this information only in connection with your use of Broadcom
  integrated circuit products.

  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
  AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
  WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
  RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
  ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
  FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
  COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
  TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
  PERFORMANCE OF THE SOFTWARE.

  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
  ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
  INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
  WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
  OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
  SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
  SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
  LIMITED REMEDY.
  :> 
*/

/*
*******************************************************************************
*
* File Name  : crossbow_wlan.c
*
* Description: Crossbow WLAN Interface
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/kthread.h>
#include <linux/slab.h>
#include <linux/nbuff.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#include <linux/bcm_skb_defines.h>
#include <linux/gbpm.h>
#include "bpm.h"
#include "bcm_prefetch.h"

#include "wfd_dev.h"

#include "crossbow_rsb.h"
#include "crossbow_classifier.h"

#include "bcm_crossbow.h"
#include "crossbow_driver.h"

#include "crossbow_driver.h"
#include "crossbow_socket.h"

#include "crossbow_wlan.h"

#if defined(CC_CROSSBOW_SOCKET_SHINFO_RESET)
#define CC_CROSSBOW_WLAN_BPM_SKB
#endif

// FIXME: Remove this
#if !defined(BCM_PKTFWD)
#define BCM_PKTFWD
#define CC_CROSSBOW_WLAN_STANDALONE
#endif
#if !defined(CONFIG_BCM_WLAN_16BIT_STATION_CHAIN_IDX_SUPPORT)
#define CONFIG_BCM_WLAN_16BIT_STATION_CHAIN_IDX_SUPPORT
#endif

#include "bcm_pktfwd.h"
#include "bcm_pktfwd_spc.h"
#include "bcm_archer.h"

#if defined(CC_CROSSBOW_WLAN_STANDALONE)
pktlist_context_t *pktlist_context_fini(pktlist_context_t * pktlist_context) { return NULL; }
void pktlist_context_dump(pktlist_context_t * pktlist_context, bool dump_peer, bool dump_verbose) { }
pktlist_context_t *pktlist_context_init(
    pktlist_context_t * pktlist_context_peer,
    pktlist_context_xfer_fn_t pktlist_context_xfer_fn,
    pktlist_context_keymap_fn_t pktlist_context_keymap_fn,
    void * driver, const char * driver_name, uint32_t unit) { return NULL; }
#endif

#define CC_CROSSBOW_WLAN_STATS

#if defined(CC_CROSSBOW_WLAN_STATS)
#define CROSSBOW_WLAN_STATS_UPDATE(_counter)    ( (_counter)++ )
#define CROSSBOW_WLAN_STATS_ADD(_counter, _cnt) ( (_counter) += (_cnt) )
#else
#define CROSSBOW_WLAN_STATS_UPDATE(_counter)
#define CROSSBOW_WLAN_STATS_ADD(_counter, _cnt)
#endif

#define CROSSBOW_WLAN_FLCTL_PKT_PRIO_FAVOR         0xFF  /* Favor Pkt Prio: disabled */
#define CROSSBOW_WLAN_FLCTL_DROP_CREDITS           32

#define CROSSBOW_WLAN_RADIO_MAX                    CROSSBOW_FLOW_WLAN_PORTS_MAX
#define CROSSBOW_WLAN_SOCKET_BUDGET_FWQ            280

#if (CROSSBOW_WLAN_RADIO_MAX != CROSSBOW_SOCKET_WLAN_MAX)
#error "CROSSBOW_WLAN_RADIO_MAX != CROSSBOW_SOCKET_WLAN_MAX"
#endif

#if IS_ENABLED(CONFIG_BCM_SPC_RX) || defined(BCM_WKB)
/* Make sure we have room for at least 2 AMPDU worth of packets
 * With BA256 and 8-in-1 AMSDU , one AMPDU can accommodate 2K packets
 */
#define CROSSBOW_WLAN_SOCKET_RXQ_MAX_PKTS           8192
/* Reducing rxq budget to 8 when SPC RX is enabled. With SPC,
 * we loop for budget no of frags and each subframe frags is
 * converted to FKB before programming crossbow. fkb_init()
 * fetches the buffer from DDR and a costly operation. So having
 * higher RXQ budget leads to underutilization of Crossbow HW.
 *
 * We may increase the budget when crossbow is ready to accept
 * SPC formatted packets
 */
#define CROSSBOW_WLAN_SOCKET_BUDGET_RXQ             21
#endif /* CONFIG_BCM_SPC_RX || BCM_WKB */

typedef struct {
    archer_wlan_rx_miss_handler_t handler;
    void *context;
    pktlist_t pktl;             /* lockless usage */
} crossbow_wlan_radio_rx_miss_t;

typedef struct {
    unsigned int packets;
    unsigned int transfers;
    unsigned int prev_packets;
    unsigned int prev_transfers;
    unsigned int discards;
} crossbow_wlan_radio_rx_stats_t;

typedef struct {
    unsigned int packets;
    unsigned int transfers;
    unsigned int prev_packets;
    unsigned int prev_transfers;
    unsigned int discards_nobuf;
    unsigned int fc_discards_credit;
} crossbow_wlan_radio_tx_stats_t;

#define CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING

#if defined(CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING)
typedef struct {
    int fw_index;
    int drv_index;
} crossbow_wlan_radio_idx_map_t;
#endif /* CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING */

typedef struct {
    int valid;
    int radio_index;
    crossbow_socket_id_t socket_id;
    char name[IFNAMSIZ];
    archer_wlan_radio_mode_t mode;
    pktlist_context_t *pktlist_context;
    crossbow_wlan_radio_rx_stats_t rx_stats;
    crossbow_wlan_radio_tx_stats_t tx_stats;
#if defined(CC_AWL_FLCTL)
    unsigned short pkt_prio_favor;
#endif /* CC_AWL_FLCTL */
    crossbow_wlan_radio_rx_miss_t rx_miss;
#if defined(CC_CROSSBOW_WLAN_BPM_SKB)
    struct sk_buff *skb_cache;
#endif
} crossbow_wlan_radio_t;

typedef struct {
    crossbow_wlan_radio_t radio[CROSSBOW_WLAN_RADIO_MAX];
#if defined(CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING)
    crossbow_wlan_radio_idx_map_t radio_idx_map[CROSSBOW_WLAN_RADIO_MAX];
#endif /* CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING */
} crossbow_wlan_t;

static crossbow_wlan_t crossbow_wlan_g;

/*****************************************************************************
 * SKB flow control
 *****************************************************************************/

#if defined(CC_AWL_FLCTL)
static void crossbow_wlan_pktfwd_flctl_init(crossbow_wlan_radio_t *radio_p,
                                         struct pktlist_context *pktlist_context)
{
    radio_p->pkt_prio_favor = CROSSBOW_WLAN_FLCTL_PKT_PRIO_FAVOR;

#if defined(BCM_PKTFWD_FLCTL)
    if (pktlist_context->fctable != PKTLIST_FCTABLE_NULL) {
        radio_p->pktlist_context->fctable = pktlist_context->fctable;
        pktlist_context->fctable->pkt_prio_favor = radio_p->pkt_prio_favor;

#if defined(BCM_PKTFWD_SPC)
        if (pktlist_context->spc_capable)
        {
            memset(pktlist_context->fctable->max_sframes, 0,
                sizeof(pktlist_context->fctable->max_sframes));
            memset(pktlist_context->fctable->max_aggbytes, 0,
                sizeof(pktlist_context->fctable->max_aggbytes));
        }
#endif /* BCM_PKTFWD_SPC */
    } else {
        radio_p->pktlist_context->fctable = PKTLIST_FCTABLE_NULL;
    }
#endif /* BCM_PKTFWD_FLCTL */

    radio_p->tx_stats.fc_discards_credit = 0;

    bcm_print("WL_FLCTL[%d] prio_favor %d\n",
              radio_p->radio_index, radio_p->pkt_prio_favor);
}

static inline bool crossbow_wlan_pktfwd_flctl_should_drop(
        crossbow_wlan_radio_t *radio_p, wlFlowInf_t wl)
{
    /* Check for flow-control over-subscription */
    bool fc_drop = false;

#if defined(BCM_PKTFWD_FLCTL)
    if(wl.ucast.nic.is_ucast) {
        uint16_t dest;
        uint16_t prio;

        /* Fetch the 3b WLAN prio, by skipping the 1b IQPRIO */
        prio = GET_WLAN_PRIORITY(wl.ucast.nic.wl_prio);
        dest = PKTLIST_DEST(wl.ucast.nic.wl_chainidx);

        if (prio < radio_p->pkt_prio_favor) {
            if ((radio_p->pktlist_context->fctable != PKTLIST_FCTABLE_NULL) &&
                (__pktlist_fctable_get_credits(radio_p->pktlist_context, prio, dest) <= 0)) {
                /* drop BE/BK if no credits available */
                fc_drop = true;
                CROSSBOW_WLAN_STATS_UPDATE(radio_p->tx_stats.fc_discards_credit);
            }
        }
    }
#endif /* BCM_PKTFWD_FLCTL */

    return fc_drop;
}

int crossbow_wlan_flctl_config_set(archer_wlflctl_config_t *cfg_p)
{
    crossbow_wlan_radio_t *radio_p;

    if (!cfg_p) {
        bcm_print("NULL config\n");
        return -EINVAL;
    }

    if (cfg_p->radio_idx >= CROSSBOW_WLAN_RADIO_MAX) {
        bcm_print("Invalid radio index %x\n", cfg_p->radio_idx);
        return -ENODEV;
    }

    radio_p = &crossbow_wlan_g.radio[cfg_p->radio_idx];

    if(!radio_p->valid) {
        bcm_print("Inactive radio index %x\n", cfg_p->radio_idx);
        return -EPERM;
    }

    if (cfg_p->skb_exhaustion_lo) {
        bcm_print("SKB Exhaustion Level Low is not supported, must set to zero\n");
        return -EINVAL;
    }

    if (cfg_p->skb_exhaustion_hi) {
        bcm_print("SKB Exhaustion Level High is not supported, must set to zero\n");
        return -EINVAL;
    }

    if ((cfg_p->pkt_prio_favor > 7)  && (cfg_p->pkt_prio_favor != 0xFF)) {
        bcm_print("Invalid pkt priority <%u>\n", cfg_p->pkt_prio_favor);
        return -EINVAL;
    }

    radio_p->pkt_prio_favor = cfg_p->pkt_prio_favor;

#if defined(BCM_PKTFWD_FLCTL)
    if (radio_p->pktlist_context->fctable != PKTLIST_FCTABLE_NULL) {
        radio_p->pktlist_context->fctable->pkt_prio_favor = cfg_p->pkt_prio_favor;
    }
#endif /* BCM_PKTFWD_FLCTL */

    return 0;
}

int crossbow_wlan_flctl_config_get(archer_wlflctl_config_t *cfg_p)
{
    crossbow_wlan_radio_t *radio_p;

    if (!cfg_p) {
        bcm_print("NULL config\n");
        return -EINVAL;
    }

    if (cfg_p->radio_idx >= CROSSBOW_WLAN_RADIO_MAX) {
        bcm_print("Invalid radio index %x\n", cfg_p->radio_idx);
        return -ENODEV;
    }

    radio_p = &crossbow_wlan_g.radio[cfg_p->radio_idx];

    if(!radio_p->valid) {
        bcm_print("Inactive radio index %x\n", cfg_p->radio_idx);
        return -EPERM;
    }

    cfg_p->skb_exhaustion_hi = 0;
    cfg_p->skb_exhaustion_lo = 0;
    cfg_p->pkt_prio_favor = radio_p->pkt_prio_favor;

    return 0;
}
#endif /* CC_AWL_FLCTL */

#if defined(CC_AWL_FLCTL)
/*
 *******************************************************************************
 * Proc File System Interface for WLAN Flow Control Configuration
 *******************************************************************************
 */

/* Global proc entry */
static struct proc_dir_entry *wlan_flctl_proc_entry;

/*
 * Show function to display current WLAN flow control status (read operation)
 */
static int wlan_flctl_proc_show(struct seq_file *s, void *v)
{
    int radio_idx;
    crossbow_wlan_radio_t *radio_p;
    archer_wlflctl_config_t cfg;
    int ret;

    seq_printf(s, "WLAN Flow Control Status\n");
    seq_printf(s, "========================\n\n");

    for (radio_idx = 0; radio_idx < CROSSBOW_WLAN_RADIO_MAX; radio_idx++) {
        radio_p = &crossbow_wlan_g.radio[radio_idx];
        
        seq_printf(s, "Radio %d: ", radio_idx);
        if (radio_p->valid) {
            seq_printf(s, "ACTIVE\n");
            
            /* Get current configuration using the get function */
            cfg.radio_idx = radio_idx;
            ret = crossbow_wlan_flctl_config_get(&cfg);
            if (ret == 0) {
                seq_printf(s, "  skb_exhaustion_lo: %u\n", cfg.skb_exhaustion_lo);
                seq_printf(s, "  skb_exhaustion_hi: %u\n", cfg.skb_exhaustion_hi);
                seq_printf(s, "  pkt_prio_favor: %u\n", cfg.pkt_prio_favor);
            } else {
                seq_printf(s, "  Error reading config: %d\n", ret);
            }
        } else {
            seq_printf(s, "INACTIVE\n");
        }
        seq_printf(s, "\n");
    }

    return 0;
}

/*
 * Open function for unified wlan_flctl proc file
 */
static int wlan_flctl_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, wlan_flctl_proc_show, NULL);
}

/*
 * Write function for unified wlan_flctl proc file - handles both configuration and help
 */
static ssize_t wlan_flctl_proc_write(struct file *file, 
                                      const char __user *buffer,
                                      size_t count, loff_t *ppos)
{
    char buf[128];
    archer_wlflctl_config_t cfg;
    int ret;

    if (count > sizeof(buf) - 1)
        return -EINVAL;

    if (copy_from_user(buf, buffer, count))
        return -EFAULT;

    buf[count] = '\0';

    /* Remove trailing newline if present */
    if (count > 0 && buf[count-1] == '\n')
        buf[count-1] = '\0';

    /* Check for help request */
    if (strncmp(buf, "?", 1) == 0 && buf[1] == '\0') {
        bcm_print("WLAN Flow Control Configuration Help\n");
        bcm_print("====================================\n\n");
        bcm_print("Usage:\n");
        bcm_print("  echo \"radio_idx skb_exhaustion_lo skb_exhaustion_hi pkt_prio_favor\" > /proc/crossbow/wlan_flctl\n");
        bcm_print("  echo \"?\" > /proc/crossbow/wlan_flctl  (show this help)\n");
        bcm_print("\nWhere:\n");
        bcm_print("  radio_idx: 0-%d (radio index)\n", CROSSBOW_WLAN_RADIO_MAX-1);
        bcm_print("  skb_exhaustion_lo: SKB exhaustion low threshold (currently must be 0)\n");
        bcm_print("  skb_exhaustion_hi: SKB exhaustion high threshold (currently must be 0)\n");
        bcm_print("  pkt_prio_favor: 0-7 or 255 (packet priority favor)\n");
        bcm_print("\nExamples:\n");
        bcm_print("  echo \"0 0 0 3\" > /proc/crossbow/wlan_flctl\n");
        bcm_print("  echo \"1 0 0 7\" > /proc/crossbow/wlan_flctl\n");
        return count;
    }

    /* Parse input: radio_idx skb_exhaustion_lo skb_exhaustion_hi pkt_prio_favor */
    ret = sscanf(buf, "%u %u %u %u", &cfg.radio_idx, &cfg.skb_exhaustion_lo, 
                 &cfg.skb_exhaustion_hi, &cfg.pkt_prio_favor);
    if (ret != 4) {
        bcm_print("Invalid format. Usage: echo \"radio_idx skb_exhaustion_lo skb_exhaustion_hi pkt_prio_favor\" > /proc/crossbow/wlan_flctl\n");
        bcm_print("For help, use: echo ? > /proc/crossbow/wlan_flctl\n");
        return -EINVAL;
    }

    /* Call the configuration set function */
    ret = crossbow_wlan_flctl_config_set(&cfg);
    if (ret) {
        bcm_print("Failed to set WLAN flow control config: %d\n", ret);
        return ret;
    }

    bcm_print("WLAN flow control config set: radio_idx=%u skb_exhaustion_lo=%u skb_exhaustion_hi=%u pkt_prio_favor=%u\n", 
              cfg.radio_idx, cfg.skb_exhaustion_lo, cfg.skb_exhaustion_hi, cfg.pkt_prio_favor);

    return count;
}

/*
 * File operations for unified wlan_flctl proc file (read/write)
 */
static const struct proc_ops wlan_flctl_proc_fops = {
    .proc_open    = wlan_flctl_proc_open,
    .proc_read    = seq_read,
    .proc_write   = wlan_flctl_proc_write,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

/*
 * Initialize WLAN flow control proc interface
 */
static int wlan_flctl_proc_init(void)
{
    /* Verify that proc directory exists */
    if (!crossbow_proc_dir) {
        __logError("/proc/crossbow directory not available\n");
        return -ENOENT;
    }

    /* Create unified file /proc/crossbow/wlan_flctl (read/write) */
    wlan_flctl_proc_entry = proc_create("wlan_flctl", 0644,
                                        crossbow_proc_dir,
                                        &wlan_flctl_proc_fops);
    if (!wlan_flctl_proc_entry) {
        __logError("Failed to create /proc/crossbow/wlan_flctl\n");
        return -ENOMEM;
    }

    __logInfo("Created /proc/crossbow/wlan_flctl\n");

    return 0;
}

/*
 * Cleanup WLAN flow control proc interface
 */
static void wlan_flctl_proc_exit(void)
{
    if (wlan_flctl_proc_entry) {
        remove_proc_entry("wlan_flctl", crossbow_proc_dir);
        wlan_flctl_proc_entry = NULL;
        __logInfo("Removed /proc/crossbow/wlan_flctl\n");
    }
}

#endif /* CC_AWL_FLCTL */

#if defined(BCM_PKTFWD_SPC)
/*
 *******************************************************************************
 * Proc File System Interface for WLAN SPC Capability Configuration
 *******************************************************************************
 */

/* Global proc entry for SPC capability */
static struct proc_dir_entry *pktfwd_spc_proc_entry;

/*
 * Show function to display current SPC capability status (read operation)
 */
static int pktfwd_spc_proc_show(struct seq_file *s, void *v)
{
    int radio_idx;
    crossbow_wlan_radio_t *radio_p;
    archer_pktfwd_spc_cmd_t spc_cmd;
    int ret;

    seq_printf(s, "WLAN SPC Capability Status\n");
    seq_printf(s, "==========================\n\n");

    for (radio_idx = 0; radio_idx < CROSSBOW_WLAN_RADIO_MAX; radio_idx++) {
        radio_p = &crossbow_wlan_g.radio[radio_idx];
        
        seq_printf(s, "Radio %d: ", radio_idx);
        if (radio_p->valid) {
            seq_printf(s, "ACTIVE\n");
            
            /* Get current SPC capability using the get function */
            spc_cmd.radio_idx = radio_idx;
            ret = crossbow_pktfwd_spc_capability_op(&spc_cmd, false);
            if (ret == 0) {
                seq_printf(s, "  spc_capable: %u\n", spc_cmd.spc_capable);
            } else {
                seq_printf(s, "  Error reading SPC capability: %d\n", ret);
            }
        } else {
            seq_printf(s, "INACTIVE\n");
        }
        seq_printf(s, "\n");
    }

    return 0;
}

/*
 * Open function for unified pktfwd_spc proc file
 */
static int pktfwd_spc_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, pktfwd_spc_proc_show, NULL);
}

/*
 * Write function for unified pktfwd_spc proc file - handles both configuration and help
 */
static ssize_t pktfwd_spc_proc_write(struct file *file, 
                                      const char __user *buffer,
                                      size_t count, loff_t *ppos)
{
    char buf[64];
    archer_pktfwd_spc_cmd_t spc_cmd;
    int ret;

    if (count > sizeof(buf) - 1)
        return -EINVAL;

    if (copy_from_user(buf, buffer, count))
        return -EFAULT;

    buf[count] = '\0';

    /* Remove trailing newline if present */
    if (count > 0 && buf[count-1] == '\n')
        buf[count-1] = '\0';

    /* Check for help request */
    if (strncmp(buf, "?", 1) == 0 && buf[1] == '\0') {
        bcm_print("WLAN SPC Capability Configuration Help\n");
        bcm_print("======================================\n\n");
        bcm_print("Usage:\n");
        bcm_print("  echo \"radio_idx spc_capable\" > /proc/crossbow/pktfwd_spc\n");
        bcm_print("  echo \"?\" > /proc/crossbow/pktfwd_spc  (show this help)\n");
        bcm_print("\nWhere:\n");
        bcm_print("  radio_idx: 0-%d (radio index)\n", CROSSBOW_WLAN_RADIO_MAX-1);
        bcm_print("  spc_capable: 0 (disable) or 1 (enable)\n");
        bcm_print("\nExamples:\n");
        bcm_print("  echo \"0 1\" > /proc/crossbow/pktfwd_spc  # Enable SPC for radio 0\n");
        bcm_print("  echo \"1 0\" > /proc/crossbow/pktfwd_spc  # Disable SPC for radio 1\n");
        return count;
    }

    /* Parse input: radio_idx spc_capable */
    ret = sscanf(buf, "%u %u", &spc_cmd.radio_idx, &spc_cmd.spc_capable);
    if (ret != 2) {
        bcm_print("Invalid format. Usage: echo \"radio_idx spc_capable\" > /proc/crossbow/pktfwd_spc\n");
        bcm_print("For help, use: echo ? > /proc/crossbow/pktfwd_spc\n");
        return -EINVAL;
    }

    /* Call the SPC capability set function */
    ret = crossbow_pktfwd_spc_capability_op(&spc_cmd, true);
    if (ret) {
        bcm_print("Failed to set SPC capability: %d\n", ret);
        return ret;
    }

    bcm_print("SPC capability config set: radio_idx=%u spc_capable=%u\n", 
              spc_cmd.radio_idx, spc_cmd.spc_capable);

    return count;
}

/*
 * File operations for unified pktfwd_spc proc file (read/write)
 */
static const struct proc_ops pktfwd_spc_proc_fops = {
    .proc_open    = pktfwd_spc_proc_open,
    .proc_read    = seq_read,
    .proc_write   = pktfwd_spc_proc_write,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

/*
 * Initialize SPC capability proc interface
 */
static int pktfwd_spc_proc_init(void)
{
    /* Verify that proc directory exists */
    if (!crossbow_proc_dir) {
        __logError("/proc/crossbow directory not available\n");
        return -ENOENT;
    }

    /* Create unified file /proc/crossbow/pktfwd_spc (read/write) */
    pktfwd_spc_proc_entry = proc_create("pktfwd_spc", 0644,
                                        crossbow_proc_dir,
                                        &pktfwd_spc_proc_fops);
    if (!pktfwd_spc_proc_entry) {
        __logError("Failed to create /proc/crossbow/pktfwd_spc\n");
        return -ENOMEM;
    }

    __logInfo("Created /proc/crossbow/pktfwd_spc\n");

    return 0;
}

/*
 * Cleanup SPC capability proc interface
 */
static void pktfwd_spc_proc_exit(void)
{
    if (pktfwd_spc_proc_entry) {
        remove_proc_entry("pktfwd_spc", crossbow_proc_dir);
        pktfwd_spc_proc_entry = NULL;
        __logInfo("Removed /proc/crossbow/pktfwd_spc\n");
    }
}

/**
 * SPC configuration using "archerctl pktfwd_spc" command
 *  # archerctl pktfwd_spc [ --get <radio_idx>, --set <radio_idx> <0/1>]
 */
int crossbow_pktfwd_spc_capability_op(archer_pktfwd_spc_cmd_t *pktfwd_spc_cmd, bool set)
{
    crossbow_wlan_radio_t *radio_p;

    if (!pktfwd_spc_cmd) {
        bcm_print("NULL config\n");
        return -EINVAL;
    }

    if (pktfwd_spc_cmd->radio_idx >= CROSSBOW_WLAN_RADIO_MAX) {
        bcm_print("Invalid radio index %x\n", pktfwd_spc_cmd->radio_idx);
        return -ENODEV;
    }

    radio_p = &crossbow_wlan_g.radio[pktfwd_spc_cmd->radio_idx];

    if (!radio_p->valid) {
        bcm_print("Inactive radio index %x\n", pktfwd_spc_cmd->radio_idx);
        return -EPERM;
    }

    if (radio_p->pktlist_context == PKTLIST_CONTEXT_NULL) {
        bcm_print("PKTFWD not configured for radio index %x\n", pktfwd_spc_cmd->radio_idx);
        return -EPERM;
    }

    if (set)
    {
        radio_p->pktlist_context->spc_capable = pktfwd_spc_cmd->spc_capable;
        radio_p->pktlist_context->peer->spc_capable = pktfwd_spc_cmd->spc_capable;
    }
    else
    {
        PKTFWD_ASSERT(radio_p->pktlist_context->spc_capable ==
            radio_p->pktlist_context->peer->spc_capable);
        pktfwd_spc_cmd->spc_capable = radio_p->pktlist_context->spc_capable;
    }

    return 0;
} /* crossbow_pktfwd_spc_capability_op() */

#endif /* BCM_PKTFWD_SPC */

static void crossbow_wlan_llcsnap_init(crossbow_wlan_radio_t *radio_p,
                                       pktlist_context_t *pktlist_context)
{
    pktlist_context->add_llcsnap_header = true;

    bcm_print("LLCSNAP insertion supported for radio index %d\n", radio_p->radio_index);
}

/*******************************************************************
 *
 * SKB Linked List
 *
 *******************************************************************/

static inline void crossbow_wlan_sll_init(pktlist_t *pktl_p)
{
    pktl_p->head = pktl_p->tail = PKTLIST_PKT_NULL;

    PKTLIST_RESET(pktl_p);
}

static inline int crossbow_wlan_sll_size(pktlist_t *pktl_p)
{
    return pktl_p->len;
}

static inline void crossbow_wlan_sll_add_pNBuff(pktlist_t *pktl_p,
            pNBuff_t pNBuff, const NBuffPtrType_t NBuffPtrType)
{
    if(likely(pktl_p->len != 0))
    {
        /* pend to tail */
        PKTFWD_ASSERT(NBUFF_PTR_TYPE(pNBuff) == NBUFF_PTR_TYPE(pktl_p->tail));
        PKTLIST_PKT_SET_SLL(pktl_p->tail, pNBuff, NBuffPtrType);
        pktl_p->tail = pNBuff;
    }
    else
    {
        pktl_p->head = pktl_p->tail = pNBuff;
    }

    ++pktl_p->len;

    return;
}

static inline void crossbow_wlan_rx_miss_sll_transfer(int radio_index)
{
    crossbow_wlan_radio_rx_miss_t *miss_p =
        &crossbow_wlan_g.radio[radio_index].rx_miss;
    pktlist_t *sll_p = &miss_p->pktl;

    if(likely(miss_p->handler && crossbow_wlan_sll_size(sll_p)))
    {
        miss_p->handler(miss_p->context, sll_p);
    }
}

/*******************************************************************
 *
 * Buffer Management
 *
 *******************************************************************/

#if defined(CC_CROSSBOW_WLAN_BPM_SKB)

#define CROSSBOW_WLAN_SKB_CACHE_SIZE  64
static inline int crossbow_wlan_append_data(crossbow_wlan_radio_t *radio_p,
    void *pStart, uint16_t data_length, uint16_t data_offset, wlFlowInf_t wl,
    uint16_t db_pool, bcm_recycle_key_t recycle_key)
{
    int appended = 0;

#if defined(BCM_PKTFWD_SPC)
    PKTFWD_ASSERT(radio_p->pktlist_context->fctable != PKTLIST_FCTABLE_NULL);

    if (wl.ucast.nic.is_ucast)
    {
        uint8_t *pHead = BCM_PSTART_TO_PHEAD(pStart);
        uint16_t wl_key;
        uint16_t pktlist_dest;
        uint16_t pktlist_prio;
        bool qstat_telemetry = false;

        data_offset = data_offset - CROSSBOW_RX_HEADROOM_OFFSET;

        wl_key = wl.ucast.nic.wl_chainidx;

        pktlist_dest = PKTLIST_DEST(wl_key);

#if IS_ENABLED(CONFIG_BCM_SCORE)
        qstat_telemetry = wl.ucast.nic.has_pkt_tlm;
#endif /* CONFIG_BCM_SCORE */

        /* Fetch the 3b WLAN prio, by skipping the 1b IQPRIO */
        pktlist_prio = GET_WLAN_PRIORITY(wl.ucast.nic.wl_prio);

#if defined(BCM_WKB)
        if (ARCHER_WLAN_RADIO_MODE_WKB == radio_p->mode)
        {
            appended = __pktlist_append_data(radio_p->pktlist_context,
                            pktlist_prio, pktlist_dest, wl_key,
                            pHead, data_length, data_offset, WKBUFF_PTR,
                            qstat_telemetry, db_pool, recycle_key);
        } else
#endif /* BCM_WKB */
        {
            PKTFWD_ASSERT(ARCHER_WLAN_RADIO_MODE_SKB == radio_p->mode);
            appended = __pktlist_append_data(radio_p->pktlist_context,
                            pktlist_prio, pktlist_dest, wl_key,
                            pHead, data_length, data_offset, SKBUFF_PTR,
                            qstat_telemetry, db_pool, recycle_key);
        }

        if (appended && (ARCHER_WLAN_RADIO_MODE_SKB == radio_p->mode))
        {
            gbpm_add_skb_hwbuf_attach_cnt(appended);
        }
    }
#endif /* BCM_PKTFWD_SPC */

    return appended;
}

static inline struct sk_buff *crossbow_wlan_skb_header_alloc(crossbow_wlan_radio_t *radio_p)
{
    struct sk_buff *skb;

    if(likely(radio_p->skb_cache))
    {
        goto skb_alloc;
    }
    else
    {
        radio_p->skb_cache = gbpm_alloc_mult_skb(CROSSBOW_WLAN_SKB_CACHE_SIZE);

        if(likely(radio_p->skb_cache))
        {
            goto skb_alloc;
        }
    }

    return NULL;

skb_alloc:

    skb = radio_p->skb_cache;
    radio_p->skb_cache = skb->next;

    return skb;
}

static inline void crossbow_wlan_fkb_to_skb(FkBuff_t *fkb, struct sk_buff *skb)
{
    if(bcm_compare_recycle_key(fkb, crossbow_socket_recycle_key))
    {
        void *pStart = BCM_PFKBUFF_TO_PSTART(fkb);
        uint32_t data_offset = (uintptr_t)(fkb->data) - (uintptr_t)(pStart);
#if defined(CC_VARIABLE_LENGTH_PKTBUF)
        gbpm_attach_skb_hw_buf(skb, pStart, fkb->len, data_offset, 0);
#else
        gbpm_attach_skb_hw_buf(skb, pStart, fkb->len, data_offset, 1);
#endif
    }
    else
    {
        uint8_t *pData = PFKBUFF_TO_PDATA(fkb, crossbow_packet_headroom_g);
        int offset_from_pData = (int)((uintptr_t)(fkb->data) - (uintptr_t)(pData));
        int length_at_pData = fkb->len + offset_from_pData;

        gbpm_attach_skb(skb, pData, length_at_pData);

        if (skb->recycle_flags & SKB_DATA_HW_RECYCLE_CAPABLE)
            bcm_set_recycle_key(skb, g_gbpm_recycle_skb_hw_buf_key);
        else
            bcm_set_recycle_key(skb, g_gbpm_recycle_skb_key);

        if(offset_from_pData < 0)
        {
            skb_push(skb, abs(offset_from_pData));
        }
        else if(offset_from_pData > 0)
        {
            skb_pull(skb, offset_from_pData);
        }
    }
}

static inline
void crossbow_wlan_skb_mpm_attach(struct sk_buff *skb, uint8_t *mpm_buffer_p,
                                  uint32_t data_length, uint32_t data_offset)
{
#if defined(CC_VARIABLE_LENGTH_PKTBUF)
    gbpm_attach_skb_hw_buf(skb, mpm_buffer_p, data_length, data_offset, 0);
#else
    gbpm_attach_skb_hw_buf(skb, mpm_buffer_p, data_length, data_offset, 1);
#endif
}

#else /* !CC_CROSSBOW_WLAN_BPM_SKB */

static inline int crossbow_wlan_append_data(crossbow_wlan_radio_t *radio_p,
    void *pStart, uint16_t data_length, uint16_t data_offset, wlFlowInf_t wl,
    uint16_t db_pool, bcm_recycle_key_t recycle_key)
{
        return 0;
}

static inline struct sk_buff *crossbow_wlan_skb_header_alloc(crossbow_wlan_radio_t *radio_p)
{
    return skb_header_alloc();
}

static inline void crossbow_wlan_fkb_to_skb(FkBuff_t *fkb, struct sk_buff *skb)
{
    uint8_t *pData = BCM_PFKBUFF_TO_PDATA(fkb);
    int data_offset = (int)((uintptr_t)(fkb->data) - (uintptr_t)(pData));

    skb_headerinit((BCM_PKT_HEADROOM + data_offset),
#if defined(CC_VARIABLE_LENGTH_PKTBUF)
                   SKB_DATA_ALIGN(fkb->len + BCM_SKB_TAILROOM),
#else
                   BCM_MAX_PKT_LEN - data_offset,
#endif
                   skb, fkb->data, fkb->recycle_key, fkb->recycle_context, NULL);

    skb_trim(skb, fkb->len);

    skb->recycle_flags &= SKB_NO_RECYCLE; /* no skb recycle, just data recyle */

//    skb->priority = fkb->priority;
//    skb->dev = dev;
//    skb->protocol = eth_type_trans(skb, dev);
}

static inline
void crossbow_wlan_skb_mpm_attach(struct sk_buff *skb, uint8_t *mpm_buffer_p,
                                  uint32_t data_length, uint32_t data_offset)
{
    skb_headerinit((BCM_PKT_HEADROOM + data_offset),
#if defined(CC_VARIABLE_LENGTH_PKTBUF)
                   SKB_DATA_ALIGN(data_length + BCM_SKB_TAILROOM),
#else
                   BCM_MAX_PKT_LEN - data_offset,
#endif
                   skb, mpm_buffer_p + data_offset,
                   crossbow_socket_recycle_key, 0, NULL);

    skb_trim(skb, data_length);

    skb->recycle_flags &= SKB_NO_RECYCLE; /* no skb recycle, just data recyle */
}

#endif /* CC_CROSSBOW_WLAN_BPM_SKB */

/*******************************************************************
 *
 * WLAN Receive
 *
 *******************************************************************/

static void crossbow_wlan_miss_packet(crossbow_socket_id_t socket_id,
                                      pNBuff_t pNBuff)
{
    int radio_index = crossbow_wlan_drv_index(socket_id - CROSSBOW_SOCKET_ID_WLAN_0);
    crossbow_wlan_radio_t *radio_p = 
        &crossbow_wlan_g.radio[radio_index];
    crossbow_wlan_radio_rx_miss_t *miss_p = &radio_p->rx_miss;

#if 0
    int skb_socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + radio_index;

    if(socket_id != skb_socket_id)
    {
        __logError("socket_id %d, skb_socket_id %d", socket_id, skb_socket_id);
    }
#endif

    if(likely(miss_p->handler))
    {
#if defined(BCM_WKB)
        if (ARCHER_WLAN_RADIO_MODE_WKB == radio_p->mode)
        {
            WFD_ASSERT(IS_FKBUFF_PTR(pNBuff));

            pNBuff = nbuff_xlate_to_wkb(pNBuff);

            crossbow_wlan_sll_add_pNBuff(&miss_p->pktl, pNBuff, WKBUFF_PTR);
        }
        else
#endif /* BCM_WKB */
#if IS_ENABLED(CONFIG_BCM_SPC_RX)
        if (IS_FKBUFF_PTR(pNBuff))
        {
            struct sk_buff *skb = NULL;
            FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);

#if defined(CC_CROSSBOW_WLAN_BPM_SKB)
            skb = gbpm_alloc_skb();
#else
            skb = skb_header_alloc();
#endif /* CC_CROSSBOW_WLAN_BPM_SKB */

            if(unlikely(!skb))
            {
                nbuff_free(pNBuff);
                radio_p->rx_stats.discards++;
                return;
            }

            crossbow_wlan_fkb_to_skb(fkb, skb);
            skb->wl = fkb->wl;

#if defined(CONFIG_BCM_CSO)
            if (fkb->rx_csum_verified)
            {
                skb->ip_summed = CHECKSUM_UNNECESSARY;
            }
#endif /* CONFIG_BCM_CSO */

            pNBuff = SKBUFF_2_PNBUFF(skb);

            crossbow_wlan_sll_add_pNBuff(&miss_p->pktl, pNBuff, SKBUFF_PTR);
        }
        else
#endif /* CONFIG_BCM_SPC_RX */
        {
            crossbow_wlan_sll_add_pNBuff(&miss_p->pktl, pNBuff, SKBUFF_PTR);
        }
    }
    else
    {
        nbuff_free(pNBuff);
    }
}

static void crossbow_wlan_miss_done(crossbow_socket_id_t socket_id)
{
    int radio_index = crossbow_wlan_drv_index(socket_id - CROSSBOW_SOCKET_ID_WLAN_0);

    crossbow_wlan_rx_miss_sll_transfer(radio_index);
}

static int crossbow_wlan_rx_register_hook(void *void_p)
{
    archer_wlan_rx_register_arg_t *arg_p = void_p;
    int radio_index = arg_p->radio_index;
    crossbow_wlan_radio_rx_miss_t *miss_p;

    if(radio_index < 0 || radio_index >= CROSSBOW_WLAN_RADIO_MAX)
    {
        bcm_print("Invalid radio_index %d, maximum %u radios",
                  radio_index, CROSSBOW_WLAN_RADIO_MAX);

        return WFD_NOT_SUPPORTED;
    }

    miss_p = &crossbow_wlan_g.radio[radio_index].rx_miss;

    miss_p->handler = arg_p->handler;
    miss_p->context = arg_p->context;

    crossbow_wlan_sll_init(&miss_p->pktl);

    return WFD_SUCCESS;
}

static int crossbow_wlan_rx_send_hook(void *void_p)
{
    crossbow_wlan_radio_t *radio_p;
    crossbow_socket_pktlist_t  tmp_pktlist;
    pktlist_t   *pktlist;
    int         socket_id;
    wlFlowInf_t wl;

    pktlist     = (pktlist_t *) void_p;

    if (pktlist->len == 0)
        return 0;

#if defined(BCM_WKB)
    if (IS_WKBUFF_PTR(pktlist->head))
    {
        WKB_TRACE("WKB pktlist len %d\n", pktlist->len);
        wl      = PNBUFF_2_WKBUFF(pktlist->head)->wl;
    } else
#endif /* BCM_WKB */
    {
        wl      = PNBUFF_2_SKBUFF(pktlist->head)->wl;
    }

    radio_p     = &crossbow_wlan_g.radio[ARCHER_WLAN_RADIO_IDX(wl)];
    socket_id   = radio_p->socket_id;

    tmp_pktlist.head    = pktlist->head;
    tmp_pktlist.tail    = pktlist->tail;
    tmp_pktlist.len     = pktlist->len;

    PKTLIST_RESET(pktlist);

    CROSSBOW_WLAN_STATS_UPDATE(radio_p->rx_stats.transfers);

    /* Handoff packets to CROSSBOW RXQ list */
    if (crossbow_socket_receive_enqueue(socket_id, &tmp_pktlist) == 0)
    {
        CROSSBOW_WLAN_STATS_ADD(radio_p->rx_stats.packets, tmp_pktlist.len);
        return 0;
    }

    /* Threshold reached, drop the packets */
    CROSSBOW_WLAN_STATS_ADD(radio_p->rx_stats.discards, tmp_pktlist.len);

    nbuff_free_pktlist(tmp_pktlist.head, tmp_pktlist.tail, tmp_pktlist.len);

    return 0;
}

/*******************************************************************
 *
 * WLAN Transmit
 *
 *******************************************************************/

static inline void crossbow_wlan_tx_pktlist_add_fkb(crossbow_wlan_radio_t *radio_p,
                                                    FkBuff_t *fkb_p)
{
    uint16_t pktfwd_key = (uint16_t) ~0;
    uint16_t flowring_idx;
    uint16_t pktlist_dest;
    uint16_t pktlist_prio;

    /* Fetch the 3b WLAN prio, by skipping the 1b IQPRIO */
    pktlist_prio = fkb_p->wl.ucast.dhd.wl_prio;

    if(fkb_p->wl.ucast.dhd.is_ucast)
    {
        pktlist_context_t *dst_pktlist_context = radio_p->pktlist_context->peer;

        WFD_ASSERT(dst_pktlist_context->keymap_fn);
        flowring_idx = fkb_p->wl.ucast.dhd.flowring_idx;

        (dst_pktlist_context->keymap_fn)(radio_p->radio_index, &pktfwd_key,
                                         &flowring_idx, pktlist_prio, PKTFWD_KEYMAP_F2K);

        if(pktfwd_key == ((uint16_t)~0))
        {
            /* Stale packets */
            nbuff_free(FKBUFF_2_PNBUFF(fkb_p));
            radio_p->tx_stats.discards_nobuf++;
            return;
        }

        pktlist_dest = PKTLIST_DEST(pktfwd_key);
    }
    else
    {
        pktlist_dest = PKTLIST_MCAST_ELEM; /* last col in 2d pktlist */
    }

    PKTFWD_ASSERT(pktlist_dest <= PKTLIST_MCAST_ELEM);
    PKTFWD_ASSERT(pktlist_prio <  PKTLIST_PRIO_MAX);

    __pktlist_add_pkt(radio_p->pktlist_context, /* add to local pktlist */
                      pktlist_prio, pktlist_dest, pktfwd_key,
                      FKBUFF_2_PNBUFF(fkb_p), FKBUFF_PTR);
}

static inline void crossbow_wlan_tx_pktlist_add_skb(crossbow_wlan_radio_t *radio_p,
                                                    struct sk_buff *skb_p)
{
    uint16_t wl_key;
    uint16_t pktlist_dest;
    uint16_t pktlist_prio;

    if(skb_p->wl.ucast.nic.is_ucast)
    {
        wl_key = skb_p->wl.ucast.nic.wl_chainidx;

        pktlist_dest = PKTLIST_DEST(wl_key);
    }
    else
    {
        wl_key = 0;

        pktlist_dest = PKTLIST_MCAST_ELEM; /* last col in 2d pktlist */
    }

    /* Fetch the 3b WLAN prio, by skipping the 1b IQPRIO */
    pktlist_prio = GET_WLAN_PRIORITY(skb_p->wl.ucast.nic.wl_prio);

    PKTFWD_ASSERT(pktlist_prio == skb_bcmmark_get_q_prio(skb_p));
    PKTFWD_ASSERT(pktlist_dest <= PKTLIST_MCAST_ELEM);
    PKTFWD_ASSERT(pktlist_prio <  PKTLIST_PRIO_MAX);

    /* add to local pktlist */
    __pktlist_add_pkt(radio_p->pktlist_context, pktlist_prio, pktlist_dest,
                      wl_key, (pktlist_pkt_t *)skb_p, SKBUFF_PTR);

#if defined(BCM_PKTFWD_FLCTL)
    if (radio_p->pktlist_context->fctable != PKTLIST_FCTABLE_NULL) {
        /* Decrement available credits for pktlist */
        __pktlist_fctable_dec_credits(radio_p->pktlist_context, pktlist_prio, pktlist_dest);
    }
#endif /* BCM_PKTFWD_FLCTL */
}

#if defined(BCM_WKB)
static inline void crossbow_wlan_tx_pktlist_add_wkb(
    crossbow_wlan_radio_t *radio_p, wkbuff_t *wkb)
{
    uint16_t wl_key;
    uint16_t pktlist_dest;
    uint16_t pktlist_prio;

    if (wkb->wl.ucast.dhd.is_ucast)
    {
        if (radio_p->pktlist_context->wlan_oper_mode == PKTLIST_CONTEXT_WLAN_OPER_MODE_DHD)
        {
            pktlist_context_t *dst_pktlist_context = radio_p->pktlist_context->peer;
            uint16_t flowring_idx;

            BCM_ASSERT(dst_pktlist_context->keymap_fn);
            pktlist_prio = wkb->wl.ucast.dhd.wl_prio;
            flowring_idx = wkb->wl.ucast.dhd.flowring_idx;

            (dst_pktlist_context->keymap_fn)(radio_p->radio_index, &wl_key,
                    &flowring_idx, pktlist_prio, PKTFWD_KEYMAP_F2K);

            if(wl_key == ((uint16_t)~0))
            {
                /* Stale packets */
                nbuff_free(WKBUFF_2_PNBUFF(wkb));
                radio_p->tx_stats.discards_nobuf++;
                return;
            }
        }
        else
        {
            BCM_ASSERT(wkb->wl.ucast.nic.is_ucast);
            wl_key = wkb->wl.ucast.nic.wl_chainidx;
        }

        pktlist_dest = PKTLIST_DEST(wl_key);
    }
    else
    {
        wl_key = 0;
        pktlist_dest = PKTLIST_MCAST_ELEM; /* last col in 2d pktlist */
    }

    /* Fetch the 3b WLAN prio, by skipping the 1b IQPRIO */
    pktlist_prio = GET_WLAN_PRIORITY(wkb->wl.ucast.nic.wl_prio);

    PKTFWD_ASSERT(pktlist_prio == wkb_prio(wkb));
    PKTFWD_ASSERT(pktlist_dest <= PKTLIST_MCAST_ELEM);
    PKTFWD_ASSERT(pktlist_prio <  PKTLIST_PRIO_MAX);

    WKB_PTRACE("WKB " WKB_ADDR_FMT " wl_key %x\n", WKB_ADDR_VAL(wkb), wl_key);

    /* add to local pktlist */
    __pktlist_add_pkt(radio_p->pktlist_context, pktlist_prio, pktlist_dest,
                      wl_key, WKBUFF_2_PNBUFF(wkb), WKBUFF_PTR);

#if defined(BCM_PKTFWD_FLCTL)
    if (radio_p->pktlist_context->fctable != PKTLIST_FCTABLE_NULL) {
        /* Decrement available credits for pktlist */
        __pktlist_fctable_dec_credits(radio_p->pktlist_context,
            pktlist_prio, pktlist_dest);
    }
#endif /* BCM_PKTFWD_FLCTL */

} /* crossbow_wlan_tx_pktlist_add_wkb */
#endif /* BCM_WKB */

static inline void crossbow_wlan_tx_transfer(crossbow_wlan_radio_t *radio_p)
{
    pktlist_context_t *src_pktlist_context = radio_p->pktlist_context;
    pktlist_context_t *dst_pktlist_context = src_pktlist_context->peer;
    NBuffPtrType_t  type;
    int prio;
#if defined(BCM_PKTFWD_SPC)
    bool fwq_empty = !crossbow_fwq_not_empty(radio_p->socket_id);
#endif /* BCM_PKTFWD_SPC */

    if (ARCHER_WLAN_RADIO_MODE_SKB == radio_p->mode)
    {
        type = SKBUFF_PTR;
    }
#if defined(BCM_WKB)
    else if (ARCHER_WLAN_RADIO_MODE_WKB == radio_p->mode)
    {
        type = WKBUFF_PTR;
    }
#endif /* BCM_WKB */
    else
    {
        type = FKBUFF_PTR;
    }

    /* Grab AWL pktlist_context */
    PKTLIST_LOCK(dst_pktlist_context);

    /* Dispatch active mcast pktlists from crossbow to wl - not by priority */
    __pktlist_xfer_work(src_pktlist_context, dst_pktlist_context,
                        &src_pktlist_context->mcast,
                        &dst_pktlist_context->mcast, "MCAST", type);

    /* Dispatch active ucast pktlists from crossbow to wl - by priority */
    for(prio=0; prio<PKTLIST_PRIO_MAX; ++prio)
    {
#if defined(BCM_PKTFWD_SPC)
        if (src_pktlist_context->spc_capable)
        {
            if (fwq_empty)
            {
                __pktlist_commit_spc_pkts(src_pktlist_context,
                                         &src_pktlist_context->ucast[prio], type);
            }
            else
            {
                __pktlist_save_spc_pkts(src_pktlist_context,
                                       &src_pktlist_context->ucast[prio], type);
            }
        }
#endif /* BCM_PKTFWD_SPC */

        /* Process non empty ucast[] worklists in crossbow pktlist context */
        __pktlist_xfer_work(src_pktlist_context, dst_pktlist_context,
                            &src_pktlist_context->ucast[prio],
                            &dst_pktlist_context->ucast[prio],
                            "UCAST", type);
    }

#if defined(BCM_PKTFWD_SPC)
    if (src_pktlist_context->spc_capable && !fwq_empty)
    {
        __pktlist_restore_spc_pkts(src_pktlist_context, type);
    }
#endif /* BCM_PKTFWD_SPC */

    /* Release AWL pktlist context */
    PKTLIST_UNLK(dst_pktlist_context);

    /* Wake peer wl thread: invoke handoff handler to wake peer driver.
     * handoff handler is the HOOK32 wl_completeHook in crossbow_wlan_bind.
     */
    (src_pktlist_context->xfer_fn)(dst_pktlist_context);

    CROSSBOW_WLAN_STATS_UPDATE(radio_p->tx_stats.transfers);
}

static void crossbow_wlan_forward_packet(void *arg_p, crossbow_fwq_packet_t *packet_p)
{
    crossbow_wlan_radio_t *radio_p = arg_p;
#if defined(BCM_WKB) || defined(BCM_PKTFWD_SPC)
    uint16_t db_pool = DB_POOL_INVALID;
#endif /* BCM_WKB || BCM_PKTFWD_SPC */
    bcm_recycle_key_t recycle_key;

    if(!radio_p->valid)
    {
        __logError("Invalid Radio %u", radio_p->radio_index);

        return;
    }

    recycle_key = crossbow_socket_recycle_key;

    if(CROSSBOW_FWQ_BUFFER_TYPE_MPM == packet_p->type)
    {
        wlFlowInf_t wlFlowInf = { .u32 = packet_p->user_value };

        if(ARCHER_WLAN_RADIO_MODE_FKB == radio_p->mode)
        {
            uint8_t *pHead = BCM_PSTART_TO_PHEAD(packet_p->mpm_buffer_p);
            void *data = packet_p->mpm_buffer_p + packet_p->data_offset;
            FkBuff_t *fkb = fkb_init(pHead, 0, data, packet_p->data_length);

            bcm_set_recycle_key(fkb, recycle_key);
            fkb->recycle_context = 0;

            fkb->wl = wlFlowInf;

            crossbow_wlan_tx_pktlist_add_fkb(radio_p, fkb);

            radio_p->tx_stats.packets++;
        }
        else // SKB or WKB
        {
#if IS_ENABLED(CONFIG_BCM_SCORE)
            bool qstat_telemetry = wlFlowInf.ucast.nic.has_pkt_tlm;
#endif
            {

#if defined(BCM_WKB)
                if (ARCHER_WLAN_RADIO_MODE_WKB == radio_p->mode) {
                    db_pool = WKB_DB_HPM; // MPM
                } else
#endif /* BCM_WKB */
                {
#if defined(CC_CROSSBOW_WLAN_BPM_SKB)
                    recycle_key = g_gbpm_recycle_skb_hw_buf_key;
#endif /*  CC_CROSSBOW_WLAN_BPM_SKB */
                }

#if defined(CC_AWL_FLCTL)
#if defined(BCM_PKTFWD_SPC)
                /* Append (SPC) the Tx buffer to the previous Packet (SKB|WKB) */
                if(radio_p->pktlist_context->spc_capable &&
                    crossbow_wlan_append_data(radio_p, packet_p->mpm_buffer_p,
                        packet_p->data_length, packet_p->data_offset, wlFlowInf,
                        db_pool, recycle_key))
                {
                    radio_p->tx_stats.packets++;
                }
                else
#endif /* BCM_PKTFWD_SPC */
                if (crossbow_wlan_pktfwd_flctl_should_drop(radio_p, wlFlowInf) == true)
                {
                    crossbow_socket_buf_free(packet_p->mpm_buffer_p);
                }
                else
#endif /* CC_AWL_FLCTL */
#if defined(BCM_WKB)
                if (ARCHER_WLAN_RADIO_MODE_WKB == radio_p->mode)
                {   /* Can't add the buffer to SPC. Allocate a new WKB */
                    wkbuff_t    *wkb;
                    void        *data;
                    uint16_t    prio;

                    data = packet_p->mpm_buffer_p + packet_p->data_offset;

                    if (likely(wlFlowInf.ucast.nic.is_ucast))
                    {
                        prio = GET_WLAN_PRIORITY(wlFlowInf.ucast.nic.wl_prio);
                    }

                    wkb = wkb_init(packet_p->mpm_buffer_p, data, packet_p->data_length,
                            prio, db_pool, WKB_SE_NP, true);
                    WKB_ASSERT(wkb != NULL);

                    wkb_set_frag_recycle_key(wkb, 0, recycle_key);
                    wkb->wl = wlFlowInf;

#if IS_ENABLED(CONFIG_BCM_SCORE)
                    if (qstat_telemetry) {
                        wkb_frag_set_telemetry(wkb, 0);
                    }
#endif /* CONFIG_BCM_SCORE */

                    WKB_PTRACE("WKB " WKB_ADDR_FMT " len %d prio %d wl %x\n",
                            WKB_ADDR_VAL(wkb), wkb_len(wkb),
                            wkb_prio(wkb), wkb->wl.u32);

                    crossbow_wlan_tx_pktlist_add_wkb(radio_p, wkb);

                    radio_p->tx_stats.packets++;
                }
                else
#endif /* BCM_WKB */
                {
                    struct sk_buff *skb;

                    skb = crossbow_wlan_skb_header_alloc(radio_p);

                    if(unlikely(!skb))
                    {
                        crossbow_socket_buf_free(packet_p->mpm_buffer_p);
                        radio_p->tx_stats.discards_nobuf++;
                        return;
                    }

                    crossbow_wlan_skb_mpm_attach(skb, packet_p->mpm_buffer_p,
                                                 packet_p->data_length,
                                                 packet_p->data_offset);

                    memset(&skb->bcm_ext.wlan, 0, sizeof(struct wlan_ext));

                    skb->wl = wlFlowInf;

                    BCM_ASSERT(!skb->is_spc_candidate);

                    if(likely(wlFlowInf.ucast.nic.is_ucast))
                    {
                        skb_bcmmark_set_wlan_priority(skb, wlFlowInf.ucast.nic.wl_prio);
                        skb->is_spc_candidate = true;
                    }

#if IS_ENABLED(CONFIG_BCM_SCORE)
                    if (qstat_telemetry)
                    {
                       skb_data_set_qstat_telemetry(skb);
                    }
#endif /* CONFIG_BCM_SCORE */

                    crossbow_wlan_tx_pktlist_add_skb(radio_p, skb);

                    radio_p->tx_stats.packets++;
                }
            }
        }
    }
    else // CROSSBOW_FWQ_BUFFER_TYPE_NBUFF
    {
        wlFlowInf_t wlFlowInf;
        pNBuff_t pNBuff;

        crossbow_socket_packet_to_nbuff(packet_p, &pNBuff, &wlFlowInf.u32);

        if(ARCHER_WLAN_RADIO_MODE_FKB == radio_p->mode)
        {
            FkBuff_t *fkb;

            if(IS_SKBUFF_PTR(pNBuff))
            {
                struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

                fkb = fkb_init(skb->head, 0, skb->data, skb->len);

#if defined(CONFIG_BCM_BPM) || defined(CONFIG_BCM_BPM_MODULE)
                if (skb->recycle_flags & SKB_DATA_RECYCLE)
                {
                    bcm_set_recycle_key(fkb, g_gbpm_recycle_pNBuff_key);
                }
                else
#endif /* CONFIG_BCM_BPM || CONFIG_BCM_BPM_MODULE */
                {
                    fkb->recycle_key = skb->recycle_key;
                }

                fkb->recycle_context = skb->recycle_context;

                fkb->wl = wlFlowInf;

                /* Free the SKB Header only */

                // FIXME: Will not work for GDX!
                gbpm_free_skb(skb);
            }
            else
            {
                fkb = PNBUFF_2_FKBUFF(pNBuff);

                fkb->wl = wlFlowInf;
            }

            crossbow_wlan_tx_pktlist_add_fkb(radio_p, fkb);

            radio_p->tx_stats.packets++;
        }
        else // SKB or WKB
        {
#if defined(BCM_WKB)
            if (ARCHER_WLAN_RADIO_MODE_WKB == radio_p->mode)
            {
                wkbuff_t *wkb;
                void    *pStart;
                void    *data;
                uint16_t len;
                uint16_t prio;

                if (IS_SKBUFF_PTR(pNBuff))
                {
                    struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

                    pStart  = BCM_PHEAD_TO_PSTART(skb->head);
                    data    = skb->data;
                    len     = skb->len;
                    recycle_key = skb->recycle_key;
                    /*
                     * Hold the SKB header until we're done with the flctl drop
                     * check. If we need to drop this data buffer, free the
                     * skb header along with the data buffer.
                     */
                }
                else
                {
                    FkBuff_t *fkb;

                    BCM_ASSERT(IS_FKBUFF_PTR(pNBuff));

                    fkb     = PNBUFF_2_FKBUFF(pNBuff);
                    pStart  = BCM_PFKBUFF_TO_PSTART(fkb);
                    data    = fkb->data;
                    len     = fkb->len;
                    recycle_key = fkb->recycle_key;
                }

                if (likely(wlFlowInf.ucast.nic.is_ucast))
                {
                    prio = GET_WLAN_PRIORITY(wlFlowInf.ucast.nic.wl_prio);
                }

                db_pool = wkb_db_is_hpm(pStart) ? WKB_DB_HPM : WKB_DB_SPM;

                /* Check and add the data buffer to the WKB fragments
                 * If AGG limit reaches, Allocate a new WKB.
                 */
#if defined(BCM_PKTFWD_SPC)
                if (!radio_p->pktlist_context->spc_capable ||
                    crossbow_wlan_append_data(radio_p, pStart, len,
                        (uint16_t)(data - pStart), wlFlowInf,
                        db_pool, recycle_key) == 0)
#endif /* BCM_PKTFWD_SPC */
                {

#if defined(CC_AWL_FLCTL)
                    if (crossbow_wlan_pktfwd_flctl_should_drop(radio_p, wlFlowInf) == true)
                    {
                        nbuff_free(pNBuff);

                        return;
                    }
#endif /* CC_AWL_FLCTL */

                    wkb = wkb_init(pStart, data, len, prio, db_pool, WKB_SE_NP, true);
                    WKB_ASSERT(wkb != NULL);

                    wkb_set_frag_recycle_key(wkb, 0, recycle_key);
                    wkb->wl = wlFlowInf;

                    crossbow_wlan_tx_pktlist_add_wkb(radio_p, wkb);
                }

                if (IS_SKBUFF_PTR(pNBuff))
                {
                    /* Free the SKB Header only
                     * FIXME: Will not work for GDX!
                     */
                    gbpm_free_skb(PNBUFF_2_SKBUFF(pNBuff));
                }

                radio_p->tx_stats.packets++;
            } else
#endif /* BCM_WKB */
            {
                struct sk_buff *skb;

                if(IS_SKBUFF_PTR(pNBuff))
                {
                    skb = PNBUFF_2_SKBUFF(pNBuff);

#if defined(CC_AWL_FLCTL)
#if defined(BCM_PKTFWD_SPC)
                    /* We are checking for SKB_RECYCLE flag to identify it as BPM SKB and 
                     * we support SPC aggregation only for those SKBs. 
                     * In future we may need to use a BPM specific flag instead
                     * of this generic one.*/
                    if (skb->recycle_flags & SKB_RECYCLE)
                    {
                        if (radio_p->pktlist_context->spc_capable &&
                                (crossbow_wlan_append_data(radio_p, BCM_PHEAD_TO_PSTART(skb->head),
                                    skb->len, skb->data - BCM_PHEAD_TO_PSTART(skb->head), wlFlowInf,
                                    DB_POOL_INVALID, skb->recycle_key)))
                        {
                            gbpm_free_skb(skb);

                            radio_p->tx_stats.packets++;
                            return;
                        }
                    }
#endif /* BCM_PKTFWD_SPC */

                    if (crossbow_wlan_pktfwd_flctl_should_drop(radio_p, wlFlowInf) == true)
                    {
                        nbuff_free(pNBuff);
                        return;
                    }
#endif /* CC_AWL_FLCTL */
                }
                else // FKB
                {
                    FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);

#if defined(CC_AWL_FLCTL)
#if defined(BCM_PKTFWD_SPC)
                    recycle_key = fkb->recycle_key;

#if defined(CC_CROSSBOW_WLAN_BPM_SKB)
                    if (fkb->data_hw_recycle_capable)
                        /* gbpm_attach_skb_hw_buf */
                        recycle_key = g_gbpm_recycle_skb_hw_buf_key;
                    else
                        /* gbpm_attach_skb */
                        recycle_key = g_gbpm_recycle_skb_key;
                    bcm_set_recycle_key(fkb, recycle_key);
#endif /* CC_CROSSBOW_WLAN_BPM_SKB */

                    if (radio_p->pktlist_context->spc_capable &&
                            (crossbow_wlan_append_data(radio_p, BCM_PFKBUFF_TO_PSTART(fkb),
                            fkb->len, fkb->data - BCM_PFKBUFF_TO_PSTART(fkb),
                            wlFlowInf, DB_POOL_INVALID, recycle_key)))
                    {
                         radio_p->tx_stats.packets++;
                         return;
                    }
#endif /* BCM_PKTFWD_SPC */

                    if (crossbow_wlan_pktfwd_flctl_should_drop(radio_p, wlFlowInf) == true)
                    {
                        nbuff_free(pNBuff);
                        return;
                    }
#endif /* CC_AWL_FLCTL */

                    skb = crossbow_wlan_skb_header_alloc(radio_p);

                    if(unlikely(!skb))
                    {
                        nbuff_free(pNBuff);

                        radio_p->tx_stats.discards_nobuf++;

                        return;
                    }

                    crossbow_wlan_fkb_to_skb(fkb, skb);
                }

                memset(&skb->bcm_ext.wlan, 0, sizeof(struct wlan_ext));

                /* We are checking for SKB_RECYCLE flag to identify it as BPM SKB and 
                 * we support SPC aggregation only for those SKBs.*/ 
                if((skb->recycle_flags & SKB_RECYCLE) && (wlFlowInf.ucast.nic.is_ucast))
                {
                    skb->is_spc_candidate = true;
                }

                skb->wl = wlFlowInf;

                if(likely(wlFlowInf.ucast.nic.is_ucast))
                {
                    skb_bcmmark_set_wlan_priority(skb, wlFlowInf.ucast.nic.wl_prio);
                }

                crossbow_wlan_tx_pktlist_add_skb(radio_p, skb);

                radio_p->tx_stats.packets++;
            }
        }
    }
}

static void crossbow_wlan_forward_done(void *arg_p, int pkt_cnt)
{
    crossbow_wlan_radio_t *radio_p = arg_p;

    if (likely(pkt_cnt))
    {
        crossbow_wlan_tx_transfer(radio_p);
    }
}

char *crossbow_wlan_tx_dev_name(int radio_index)
{
    crossbow_wlan_radio_t *radio_p = &crossbow_wlan_g.radio[radio_index];

    return radio_p->name;
}

/*******************************************************************
 *
 * WLAN Statistics
 *
 *******************************************************************/

void crossbow_wlan_stats(struct seq_file *s)
{
    int radio_index;

    for(radio_index=0; radio_index<CROSSBOW_WLAN_RADIO_MAX; ++radio_index)
    {
        crossbow_wlan_radio_t *radio_p = &crossbow_wlan_g.radio[radio_index];

        if(radio_p->valid)
        {
            unsigned int packets;
            unsigned int transfers;
            unsigned int prev_packets;
            unsigned int prev_transfers;
            unsigned int coalescing;
            unsigned int prev_coalescing;

            xbow_print(s, "WLAN[%u] %s\n", radio_index,
                       crossbow_wlan_tx_dev_name(radio_index));

            // Rx

            packets = radio_p->rx_stats.packets;
            transfers = radio_p->rx_stats.transfers;
            prev_packets = packets - radio_p->rx_stats.prev_packets;
            prev_transfers = transfers - radio_p->rx_stats.prev_transfers;
            coalescing = 0;
            prev_coalescing = 0;

            if(transfers)
            {
                coalescing = packets / transfers;
            }

            if(prev_transfers)
            {
                prev_coalescing = prev_packets / prev_transfers;
            }

            radio_p->rx_stats.prev_packets = packets;
            radio_p->rx_stats.prev_transfers = transfers;

            xbow_print(s, "\tRX Packets %u, Transfers %u, Coalescing %u/%u\n"
                       "\t   Discards %u\n",
                       packets, transfers, prev_coalescing, coalescing,
                       radio_p->rx_stats.discards);

            // Tx

            packets = radio_p->tx_stats.packets;
            transfers = radio_p->tx_stats.transfers;
            prev_packets = packets - radio_p->tx_stats.prev_packets;
            prev_transfers = transfers - radio_p->tx_stats.prev_transfers;
            coalescing = 0;
            prev_coalescing = 0;

            if(transfers)
            {
                coalescing = packets / transfers;
            }

            if(prev_transfers)
            {
                prev_coalescing = prev_packets / prev_transfers;
            }

            radio_p->tx_stats.prev_packets = packets;
            radio_p->tx_stats.prev_transfers = transfers;

            xbow_print(s, "\tTX Packets %u, Transfers %u, Coalescing %u/%u\n"
                       "\t   Discards [nobuf %u, credit %u]\n",
                       packets, transfers, prev_coalescing, coalescing,
                       radio_p->tx_stats.discards_nobuf,
                       radio_p->tx_stats.fc_discards_credit);
        }
    }
}

static int crossbow_wlan_pktlist_context_keymap(uint32_t radio_index, uint16_t * key,
                                                uint16_t * flowid, uint16_t prio, bool k2f)
{
    __logError("Not supported");

    return 0;
}

/*******************************************************************
 *
 * WLAN radio index mapping
 *
 * Maps driver radio index to fw socket index. Index is allocated based
 * on wlan driver interface enumeration sequence and DHD interfaces are always
 * enumerated first. So DHD always gets lower indices needed by FW
 *
 * WLAN DHD interfaes create mapping during dhd_offload_attach() and WLAN NIC
 * interfaces create map during wfd_bind()
 *
 *******************************************************************/

int crossbow_wlan_fw_index(int drv_index)
{
    int fw_index = drv_index;

    if (unlikely(drv_index >= CROSSBOW_WLAN_RADIO_MAX))
    {
        __logError("Invalid driver index (%d)", drv_index);
        return fw_index;
    }

#if defined(CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING)
    fw_index = crossbow_wlan_g.radio_idx_map[drv_index].fw_index;
#endif /* CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING */

    return fw_index;
}

int crossbow_wlan_drv_index(int fw_index)
{
    int drv_index = fw_index;

    if (unlikely(fw_index >= CROSSBOW_WLAN_RADIO_MAX))
    {
        __logError("Invalid f/w index (%d)", fw_index);
        return drv_index;
    }

#if defined(CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING)
    drv_index = crossbow_wlan_g.radio_idx_map[fw_index].drv_index;
#endif /* CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING */

    return drv_index;
}

int crossbow_wlan_fw_index_alloc(int drv_index)
{
    int fw_index = drv_index;

#if defined(CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING)
    crossbow_wlan_radio_idx_map_t *map = crossbow_wlan_g.radio_idx_map;

    if (map[drv_index].fw_index >= CROSSBOW_WLAN_RADIO_MAX)
    {
        for (fw_index = 0; fw_index < CROSSBOW_WLAN_RADIO_MAX; fw_index++)
           {
            if (map[fw_index].drv_index >= CROSSBOW_WLAN_RADIO_MAX) {
                map[fw_index].drv_index = drv_index;
                map[drv_index].fw_index = fw_index;
                break;
            }
        }
    }

    fw_index = map[drv_index].fw_index;
#endif /* CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING */

    bcm_print("%s(%d) = %d\n", __FUNCTION__, drv_index, fw_index);

    return fw_index;
}

static int crossbow_wlan_int_radio_index_hook(void *void_p)
{
    int drv_index = *((int*)void_p);

    return crossbow_wlan_fw_index_alloc(drv_index);
}

/*******************************************************************
 *
 * WLAN Transmit API
 *
 *******************************************************************/

static int crossbow_wlan_bind_hook(void *void_p)
{
    archer_wlan_bind_arg_t *arg_p = void_p;
    crossbow_wlan_radio_rx_miss_t rx_miss;
    crossbow_wlan_radio_t *radio_p;
    int ret;
    int fw_index;
    bool spc_capable = false;

    if(arg_p->wl_pktlist_context == PKTLIST_CONTEXT_NULL)
    {
        __logError("Invalid wl_pktlist_context (NULL)");

        return WFD_FAILURE;
    }

    if(arg_p->wl_completeHook == NULL)
    {
        __logError("Invalid wl_completeHook (NULL)");

        return WFD_FAILURE;
    }

    if(arg_p->mode >= ARCHER_WLAN_RADIO_MODE_MAX)
    {
        __logError("Invalid mode %d", arg_p->mode);

        return WFD_FAILURE;
    }

    if(arg_p->wl_radio_idx < 0 || arg_p->wl_radio_idx >= CROSSBOW_WLAN_RADIO_MAX)
    {
        bcm_print("Invalid radio_index %d, maximum %u radios",
                  arg_p->wl_radio_idx, CROSSBOW_WLAN_RADIO_MAX);

        return WFD_NOT_SUPPORTED;
    }

    radio_p = &crossbow_wlan_g.radio[arg_p->wl_radio_idx];

    if(radio_p->valid)
    {
        __logError("Radio %d is already in use", arg_p->wl_radio_idx);

        return WFD_FAILURE;
    }

    fw_index = crossbow_wlan_fw_index_alloc(arg_p->wl_radio_idx);
    if (fw_index >= CROSSBOW_WLAN_RADIO_MAX)
    {
        __logError("internal radio index %d range exceeded, max %d",
            fw_index, CROSSBOW_WLAN_RADIO_MAX);
    }

    rx_miss = radio_p->rx_miss;

    memset(radio_p, 0, sizeof(crossbow_wlan_radio_t));

    radio_p->rx_miss = rx_miss;

    radio_p->radio_index = arg_p->wl_radio_idx;
    radio_p->socket_id = CROSSBOW_SOCKET_ID_WLAN_0 + fw_index;
    strscpy(radio_p->name, arg_p->dev_p->name, IFNAMSIZ);
    radio_p->mode = arg_p->mode;

    ret = crossbow_socket_attach(radio_p->socket_id,
                                 crossbow_wlan_miss_packet,
                                 crossbow_wlan_miss_done,
                                 NULL,
                                 crossbow_wlan_forward_packet,
                                 crossbow_wlan_forward_done,
                                 radio_p, CROSSBOW_FWQ_BUFFER_TYPE_MPM,
                                 (arg_p->wl_pktlist_context->wlan_oper_mode ==
                                  PKTLIST_CONTEXT_WLAN_OPER_MODE_DHD) ? 1 : 0);
    if(ret)
    {
        return WFD_FAILURE;
    }

    ret = crossbow_socket_budget(radio_p->socket_id,
                                 CROSSBOW_WLAN_SOCKET_BUDGET_FWQ, 1);
    if(ret)
    {
        return WFD_FAILURE;
    }

    /* SKB | WKB */
    if (ARCHER_WLAN_RADIO_MODE_FKB != radio_p->mode)
    {

#if defined(CC_CROSSBOW_WLAN_BPM_SKB)
        if (ARCHER_WLAN_RADIO_MODE_SKB == radio_p->mode)
            crossbow_socket_shinfo_reset_config(radio_p->socket_id, 1);
#endif /* CC_CROSSBOW_WLAN_BPM_SKB */

#if defined(CC_CROSSBOW_SOCKET_BPM_FREE)
        crossbow_socket_bpm_free_config(radio_p->socket_id, 1);
#endif

#if IS_ENABLED(CONFIG_BCM_SPC_RX) || defined(BCM_WKB)
        ret = crossbow_socket_rxq_config(radio_p->socket_id,
                CROSSBOW_WLAN_SOCKET_RXQ_MAX_PKTS, CROSSBOW_WLAN_SOCKET_BUDGET_RXQ);
#endif /* CONFIG_BCM_SPC_RX || BCM_WKB */
    }

    radio_p->pktlist_context = pktlist_context_init(arg_p->wl_pktlist_context,
                                                    (pktlist_context_xfer_fn_t)(void *)
                                                    (arg_p->wl_completeHook),
                                                    crossbow_wlan_pktlist_context_keymap,
                                                    radio_p, "CROSSBOW_WLAN",
                                                    radio_p->radio_index);

    if(radio_p->pktlist_context == PKTLIST_CONTEXT_NULL)
    {
        __logError("Could not pktlist_context_init, radio_index %d",
                   radio_p->radio_index);
        return WFD_FAILURE;
    }

    radio_p->pktlist_context->wlan_oper_mode = arg_p->wl_pktlist_context->wlan_oper_mode;
#if defined(CC_AWL_FLCTL)
#if defined(BCM_PKTFWD_SPC)
    radio_p->pktlist_context->spc_capable = arg_p->wl_pktlist_context->spc_capable;
    spc_capable = radio_p->pktlist_context->spc_capable;
#endif /* BCM_PKTFWD_SPC */

    /* Supported only for WLAN NIC mode */
    if (radio_p->pktlist_context->wlan_oper_mode == PKTLIST_CONTEXT_WLAN_OPER_MODE_NIC)
    {
        crossbow_wlan_pktfwd_flctl_init(radio_p, arg_p->wl_pktlist_context);
    }
#endif /* CC_AWL_FLCTL */

    crossbow_wlan_llcsnap_init(radio_p, arg_p->wl_pktlist_context);

    radio_p->valid = 1;

    bcm_print(CLRb "Crossbow WLAN Bind: %s, radio_index %d, radio mode %s oper mode %s SPC %s" CLRnl,
        radio_p->name, radio_p->radio_index,
        (radio_p->mode == ARCHER_WLAN_RADIO_MODE_SKB) ? "SKB" :
        ((radio_p->mode == ARCHER_WLAN_RADIO_MODE_FKB) ? "FKB" : "WKB"),
        (radio_p->pktlist_context->wlan_oper_mode == PKTLIST_CONTEXT_WLAN_OPER_MODE_DHD) ? "DHD" : "NIC",
        spc_capable ? "YES" : "NO");

    return radio_p->radio_index;
}

static int crossbow_wlan_unbind_hook(void *void_p)
{
    archer_wlan_unbind_arg_t *arg_p = void_p;
    int radio_index = arg_p->radio_index;
    crossbow_wlan_radio_t *radio_p;
    int ret;

    if(radio_index < 0 || radio_index >= CROSSBOW_WLAN_RADIO_MAX)
    {
        __logError("Invalid radio_index %d", radio_index);

        return WFD_FAILURE;
    }
    radio_p = &crossbow_wlan_g.radio[radio_index];  

    if(!radio_p->valid)
    {
        __logError("radio_index %d not bound", radio_index);

        return WFD_FAILURE;
    }

    radio_p->valid = 0;


    // FIXME: Flush FWQ and STQ here
    msleep(100);


    if(radio_p->pktlist_context)
    {
        pktlist_context_dump(radio_p->pktlist_context, true, true);

        pktlist_context_fini(radio_p->pktlist_context);
    }

    ret = crossbow_socket_detach(radio_p->socket_id);
    if(ret)
    {
        return WFD_FAILURE;
    }

    bcm_print(CLRb "Crossbow WLAN Unbind: %s, radio_index %d, mode %s" CLRnl,
              radio_p->name, radio_index,
              (radio_p->mode == ARCHER_WLAN_RADIO_MODE_SKB) ? "SKB" :
              ((radio_p->mode == ARCHER_WLAN_RADIO_MODE_FKB) ? "FKB" : "WKB"));

    return WFD_SUCCESS;
}

/*******************************************************************
 *
 * Initialization
 *
 *******************************************************************/

int crossbow_wlan_construct(void)
{

    memset(&crossbow_wlan_g, 0, sizeof(crossbow_wlan_t));

#if defined(CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING)
    {
        int index;

        crossbow_wlan_radio_idx_map_t *map = crossbow_wlan_g.radio_idx_map;
        for (index = 0; index < CROSSBOW_WLAN_RADIO_MAX; index++)
        {
            /* set the mapping to uninitialized */
            map[index].fw_index = CROSSBOW_WLAN_RADIO_MAX;
            map[index].drv_index = CROSSBOW_WLAN_RADIO_MAX;
        }
    }
#endif /* CC_CROSSBOW_WLAN_RADIO_INDEX_MAPPING */

    bcmFun_reg(BCM_FUN_ID_ARCHER_WLAN_RX_REGISTER, crossbow_wlan_rx_register_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_WLAN_RX_SEND, crossbow_wlan_rx_send_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_WLAN_BIND, crossbow_wlan_bind_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_WLAN_UNBIND, crossbow_wlan_unbind_hook);
    bcmFun_reg(BCM_FUN_ID_ARCHER_WLAN_INT_RADIO_INDEX, crossbow_wlan_int_radio_index_hook);

#if defined(CC_AWL_FLCTL)
    /* Initialize WLAN flow control proc interface */
    if (wlan_flctl_proc_init() != 0) {
        __logError("Failed to initialize WLAN flow control proc interface\n");
    }
#endif /* CC_AWL_FLCTL */

#if defined(BCM_PKTFWD_SPC)
    /* Initialize SPC capability proc interface */
    if (pktfwd_spc_proc_init() != 0) {
        __logError("Failed to initialize SPC capability proc interface\n");
    }
#endif /* BCM_PKTFWD_SPC */

    bcm_print("Crossbow WLAN Interface Initialized\n");

    return 0;
}

void crossbow_wlan_destruct(void)
{
#if defined(CC_AWL_FLCTL)
    /* Cleanup WLAN flow control proc interface */
    wlan_flctl_proc_exit();
#endif /* CC_AWL_FLCTL */

#if defined(BCM_PKTFWD_SPC)
    /* Cleanup SPC capability proc interface */
    pktfwd_spc_proc_exit();
#endif /* BCM_PKTFWD_SPC */

    bcm_print("Crossbow WLAN Interface Deinitialized\n");
}
