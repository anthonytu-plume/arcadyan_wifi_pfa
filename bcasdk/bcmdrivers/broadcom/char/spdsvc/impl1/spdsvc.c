/*
  <:copyright-BRCM:2015:proprietary:standard
  
     Copyright (c) 2015 Broadcom 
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
* File Name  : spdsvc.c
*
* Description: This file contains the Broadcom Speed Service Driver.
*
*******************************************************************************
*/

#include <linux/netdevice.h>
#include <linux/module.h>
#include <linux/jiffies.h>
#include <linux/delay.h>
#include <linux/skbuff.h>
#include <linux/kernel.h>
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,18,0))
#include <net/gso.h>
#endif /* #if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,18,0)) */
#include <linux/nbuff.h>
#include <linux/bcm_log.h>
#include <linux/kthread.h>
#include "bcm_ext_timer.h"
#include "spdsvc.h"
#include "spdsvc_tr471.h"
#include <linux/gbpm.h>
#include "spdsvc_procfs.h"
#include "bp3_license.h"

/* Global variables */

spdsvc_t spdsvc_g = { };

bcm_recycle_key_t spdsvc_buff_pool_recycle_key = BCM_NULL_RECYCLE_KEY;
bcm_recycle_key_t spdsvc_buff_release_key = BCM_NULL_RECYCLE_KEY;
/***************************************************************************
 * Speed Service Timer
 **************************************************************************/
/* Ext-timers not available in 6766, all used by SWBCACPE-57325 */
#if IS_ENABLED(CONFIG_BCM_EXT_TIMER) && !defined(CONFIG_BCM96766) && !defined(CONFIG_BCM_QEMU_SIM)

typedef struct {
    EXT_TIMER_NUMBER number;
    void *thread_param_p;
    struct task_struct *thread;
    wait_queue_head_t threadWqh;
    int workAvail;
} spdsvc_timer_t;

static spdsvc_timer_t spdsvc_timer_g;

static void spdsvc_timer_callback(unsigned long param)
{
    if (spdsvc_timer_g.workAvail == 0)
    {
        spdsvc_timer_g.workAvail = 1;

        wake_up_interruptible(&(spdsvc_timer_g.threadWqh));
    }
}

static int spdsvc_timer_thread(void *data)
{
    while (1)
    {
        wait_event_interruptible(spdsvc_timer_g.threadWqh,
                                 spdsvc_timer_g.workAvail);

        if (kthread_should_stop())
        {
            printk(KERN_INFO "kthread_should_stop detected on spdsvc_timer_thread\n");

            break;
        }

        /************ Do work ************/
        spdsvc_cpu_thread(spdsvc_timer_g.thread_param_p);

        spdsvc_timer_g.workAvail = 0;
    }

    return 0;
}

int spdsvc_timer_start(unsigned long period)
{
    int ret;

    /* Set the timer period */
    ret = ext_timer_set_period(spdsvc_timer_g.number, period);
    if (ret)
    {
        __logError("Could not ext_timer_set_period: %u usec", period);

        return ret;
    }

    ret = ext_timer_start(spdsvc_timer_g.number);
    if (ret)
    {
        __logError("Could not ext_timer_start EXT_TIMER %u", spdsvc_timer_g.number);

        return -1;
    }

    SPDSVCLOG_INFO("EXT_TIMER %u: START", spdsvc_timer_g.number);

    return 0;
}

void spdsvc_timer_stop(void)
{
    if (ext_timer_stop(spdsvc_timer_g.number))
    {
        __logError("Could not ext_timer_stop");
    }

    SPDSVCLOG_INFO("EXT_TIMER %u: STOP", spdsvc_timer_g.number);
}

static int __init spdsvc_timer_construct(void *thread_param_p)
{
    int ret;

    memset(&spdsvc_timer_g, 0, sizeof(spdsvc_timer_t));

    spdsvc_timer_g.thread_param_p = thread_param_p;

    /* Allocate and configure the Scheduler timer */

    spdsvc_timer_g.number = ext_timer_alloc_only(-1, spdsvc_timer_callback, 0);
    if (spdsvc_timer_g.number < 0)
    {
        __logError("Could not ext_timer_alloc_only");

        return -1;
    }

    __print("Allocated EXT_TIMER number %u\n", spdsvc_timer_g.number);

    /* Timer period also gets set whenever timer is started */
    ret = ext_timer_set_period(spdsvc_timer_g.number, SPDSVC_TIMER_PERIOD_uSEC);
    if (ret)
    {
        __logError("Could not ext_timer_set_period: %u usec", SPDSVC_TIMER_PERIOD_uSEC);

        return ret;
    }

    ret = ext_timer_set_mode(spdsvc_timer_g.number, EXT_TIMER_MODE_PERIODIC);
    if (ret)
    {
        __logError("Could not ext_timer_set_mode: EXT_TIMER_MODE_PERIODIC");

        return ret;
    }

    /* Setup the CPU Generator Thread */

    spdsvc_timer_g.workAvail = 0;

    init_waitqueue_head(&spdsvc_timer_g.threadWqh);

    spdsvc_timer_g.thread = kthread_create(spdsvc_timer_thread, NULL, "spdsvc_timer_th");
    if (spdsvc_timer_g.thread == NULL)
    {
        __logError("Could not kthread_create");

        return -1;
    }

    wake_up_process(spdsvc_timer_g.thread);

    return 0;
}

static void __exit spdsvc_timer_destruct(void)
{
    int ret;

    ret = ext_timer_free(spdsvc_timer_g.number);
    if (ret)
    {
        __logError("Could not ext_timer_free");
    }
}

#else

static int __init spdsvc_timer_construct(void *thread_param_p)
{
    return 0;
}

static void __exit spdsvc_timer_destruct(void)
{
}

int spdsvc_timer_start(unsigned long period)
{
    return 0;
}

void spdsvc_timer_stop(void)
{
}
#endif /* CONFIG_BCM_EXT_TIMER || CONFIG_BCM_EXT_TIMER_MODULE */


/***************************************************************************
 * Helper functions
 **************************************************************************/

int spdsvc_dev_xmit(pNBuff_t pNBuff, void *dev_p)
{
    struct net_device *net_dev = (struct net_device *)dev_p;

    return net_dev->netdev_ops->ndo_start_xmit(pNBuff, net_dev);
}

char* spdsvc_dev_name(void *dev_p)
{
    struct net_device *net_dev = (struct net_device *)dev_p;

    return net_dev->name;
}

extern void bcm_dev_put(void *dev);
extern void bcm_dev_hold(void *dev);

void spdsvc_dev_hold(void *dev_p)
{
    struct net_device *net_dev = (struct net_device *)dev_p;

    bcm_dev_hold(net_dev);
}

void spdsvc_dev_put(void *dev_p)
{
    struct net_device *net_dev = (struct net_device *)dev_p;

    bcm_dev_put(net_dev);
}

int spdsvc_devops_validchk(void *dev_p)
{
    int rc = 0;
    struct net_device *net_dev = (struct net_device *)dev_p;

    if (net_dev->netdev_ops)
        rc = 1;
    return rc;
}

/* Perform GSO and checksum computations on the given SKB, regardless of
 *  the advertised network interface features */
static int skb_bypass_hw_features(struct sk_buff *skb)
{
    netdev_features_t features;
    struct sk_buff *segs;

    features = netif_skb_features(skb);

    features &= ~(NETIF_F_SG |
                  NETIF_F_IP_CSUM |
                  NETIF_F_IPV6_CSUM |
                  NETIF_F_TSO |
                  NETIF_F_TSO6);

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
    features &= ~(NETIF_F_UFO);
#endif

    if (netif_needs_gso(skb, features))
    {
        segs = skb_gso_segment(skb, features);
        if (IS_ERR(segs))
            goto out_kfree_skb;
        else if (segs)
        {
            consume_skb(skb);
            skb = segs;
        }
    }
    else
    {
        if (skb_needs_linearize(skb, features) &&
            __skb_linearize(skb))
            goto out_kfree_skb;

        /* If packet is not checksummed and device does not
         * support checksumming for this protocol, complete
         * checksumming here.
         */
        if (skb->ip_summed == CHECKSUM_PARTIAL)
        {
            if (skb->encapsulation)
                skb_set_inner_transport_header(skb,
                                               skb_checksum_start_offset(skb));
            else
                skb_set_transport_header(skb,
                                         skb_checksum_start_offset(skb));
            if (skb_checksum_help(skb))
                goto out_kfree_skb;
        }
    }

    return 0;

out_kfree_skb:
    kfree_skb(skb);
    return -1;
}

int spdsvc_complete_packet(pNBuff_t pNBuff)
{
    if (IS_FKBUFF_PTR(pNBuff))
    {
        nbuff_free(pNBuff);

        return -1;
    }
    else
    {
        if (skb_bypass_hw_features(PNBUFF_2_SKBUFF(pNBuff)))
        {
            return -1;
        }

        if ((PNBUFF_2_SKBUFF(pNBuff))->next)
        {
            /* Multiple SKBs generated */

            nbuff_free(pNBuff);

            return -1;
        }
    }

    return 0;
}

void spdsvc_remove_brcm_tag(pNBuff_t pNBuff, uint32_t brcm_tag_length)
{
    if (IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = (struct sk_buff *)PNBUFF_2_PBUF(pNBuff);

        skb_pull(skb, brcm_tag_length);

        memmove(skb->data, skb->data - brcm_tag_length, 2 * ETH_ALEN);
    }
    else // fkb
    {
        FkBuff_t *fkb = (FkBuff_t *)PNBUFF_2_PBUF(pNBuff);

        fkb_pull(fkb, brcm_tag_length);

        memmove(fkb->data, fkb->data - brcm_tag_length, 2 * ETH_ALEN);
    }
}

pNBuff_t spdsvc_nbuff_clone(pNBuff_t pNBuff)
{
    pNBuff_t pClone;

    if (IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = (struct sk_buff *)PNBUFF_2_PBUF(pNBuff);

        pClone = skb_clone(skb, GFP_ATOMIC);
        if (pClone != NULL)
        {
            pClone = SKBUFF_2_PNBUFF(pClone);
        }
    }
    else // fkb
    {
        FkBuff_t *fkb = (FkBuff_t *)PNBUFF_2_PBUF(pNBuff);

        pClone = fkb_clone(fkb);
        if (pClone != NULL)
        {
            pClone = FKBUFF_2_PNBUFF(pClone);
        }
    }

    return pClone;
}

void* spdsvc_nbuff_get_context(pNBuff_t pNBuff, uint8_t **data_p, uint32_t *len_p)
{
    return nbuff_get_context(pNBuff, data_p, len_p);
}

void spdsvc_nbuff_free(pNBuff_t pNBuff)
{
    nbuff_free(pNBuff);
}

/***************************************************************************
 * SPDSVC Local Buffer Pool Functions
 **************************************************************************/

/*
 * Returns a buffer to the free pool. If the buff_pool_full_clean proc flag is
 * enabled, the entire packet data region [pdata, pdata+BCM_MAX_PKT_LEN) is
 * zeroed and cache-flushed before re-queuing — useful for debug / security. 
 * The flag is off by default to avoid the per-buffer overhead on
 * production data paths; flow-specific cleanup (SK Buff translated, SPU payload) is
 * handled as special cases for US tests.
 */
static void spdsvc_buff_pool_put_nbuff(int connindex, FkBuff_t *fkb_p)
{
    int                 idx;
    unsigned long       irq_flags;
    spdsvc_buff_pool_t  *spdsvc_buff_pool_p = &spdsvc_g.buff_pool;

    /* Lock */
    SPDSVC_POOL_LOCK(irq_flags);

    idx = spdsvc_buff_pool_p->free_idx + 1;
    if (idx < SPDSVC_BUF_POOL_MAX)
    {
        void *pdata;

        pdata = PFKBUFF_TO_PDATA(fkb_p, BCM_PKT_HEADROOM);
        if (spdsvc_buff_pool_full_clean) {
            memset(pdata, 0, BCM_MAX_PKT_LEN);
            SPDSVC_CACHE_FLUSH_LEN(pdata, BCM_MAX_PKT_LEN);
        }
        fkb_p = _fkb_init((uint8_t *)pdata, BCM_PKT_HEADROOM, pdata, 0);
        fkb_p->data_hw_recycle_capable = 0;
        bcm_set_recycle_key(fkb_p, spdsvc_buff_pool_recycle_key);
        fkb_p->recycle_context = 0;
        spdsvc_buff_pool_p->free_bufs[idx] = fkb_p;
        spdsvc_buff_pool_p->free_idx = idx;
        SPDSVCLOG_DEBUG("Free-bufpool: RH=%p, free_idx=%d\n", (fkb_p->recycle_key), spdsvc_buff_pool_p->free_idx);
        TR471_PROCFS_INC(connindex, pool_free);
    }
    else {
        fkb_p = NULL;
        __logError("TR471Err: buff_pool_free error. conn %d, idx %d\n", connindex, idx);
        TR471_PROCFS_INC(connindex, error_cnt);
    }

    SPDSVC_POOL_UNLOCK(irq_flags);
    /* Unlock */
}

static FkBuff_t* spdsvc_buff_pool_get_nbuff(int connindex)
{
    int                 idx;
    unsigned long       irq_flags;
    FkBuff_t            *fkb_p = NULL;
    spdsvc_buff_pool_t  *spdsvc_buff_pool_p = &spdsvc_g.buff_pool;

    /* Lock */
    SPDSVC_POOL_LOCK(irq_flags);

    idx = spdsvc_buff_pool_p->free_idx;
    if (idx >= 0)
    {
        fkb_p = spdsvc_buff_pool_p->free_bufs[idx];
        SPDSVCLOG_INFO("spdsvc_buff_pool_get_nbuff: free_idx=%d\n", idx);
        spdsvc_buff_pool_p->free_idx = idx - 1;
        TR471_PROCFS_INC(connindex, pool_alloc);
    }
    else
    {
        SPDSVCLOG_INFO("TR471: buff_pool_alloc error. conn %d, idx %d\n", connindex, idx);
        TR471_PROCFS_INC(connindex, error_cnt);
    }

    /* Unlock */
    SPDSVC_POOL_UNLOCK(irq_flags);

    return fkb_p;
}

static inline void *spdsvc_alloc_nbuff(void)
{
    FkBuff_t    *fkb_p;
    void        *pdata;

#if (defined(CONFIG_BCM_BPM) || defined(CONFIG_BCM_BPM_MODULE))
    pdata = gbpm_alloc_buf();
    if (!pdata)
        return NULL;
#else
    {
            void * pStart;
            if (!(pStart = kmalloc(BCM_PKTBUF_SIZE, GFP_ATOMIC)))
            {
                    __logError("Failed to allocate buffer\n");
                    return NULL;
            }

            pdata = BCM_PSTART_TO_PDATA(pStart);
    }
#endif

    fkb_p = BCM_PDATA_TO_PFKBUFF(pdata);

    memset(pdata, 0, BCM_MAX_PKT_LEN);
    // Make sure the HW visibility matches ours. Since we have cache
    // coherent platform, we do not need this. (to save cycles)
    SPDSVC_CACHE_FLUSH_LEN(pdata, BCM_MAX_PKT_LEN);

    fkb_p = _fkb_init((uint8_t *)pdata, BCM_PKT_HEADROOM, pdata, 0);
    return fkb_p;
}

static inline void spdsvc_release_nbuff(pNBuff_t pNBuff, uint32_t flags)
{
    void *pStart;
    FkBuff_t *fkb_p;

    /* If FKB got converted to SKB, make sure DATA_RECYCLE is set */
    if (unlikely(IS_SKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF)))
    {
        if (!(flags & SKB_DATA_RECYCLE))
        {
            /* Warn because only DATA recycle should be set if we are here */
            WARN_ON(1);
            return;
        }
    }

    bcm_recycle_get_buf_info(pNBuff, flags, &pStart);
    fkb_p = BCM_PSTART_TO_PFKBUFF(pStart);

#if (defined(CONFIG_BCM_BPM) || defined(CONFIG_BCM_BPM_MODULE))
    gbpm_free_buf(BCM_PFKBUFF_TO_PDATA(fkb_p));
#else
    kfree(BCM_PFKBUFF_TO_PSTART(fkb_p));
#endif
}

#if defined(CC_SPDSVC_DEBUG_ENABLE)
/*
 * Minimal scan — one log line per pass per recycled SKB when dirty bytes are found.
 *
 * Pass 1: [SPDSVC_MAX_TR471_PACKET_SIZE, pkt_len) via skb_copy_bits
 *         Detects in-packet corruption (should be silent in normal operation).
 * Pass 2: [pkt_len, BCM_MAX_PKT_LEN) via raw pdata pointer
 *         Detects WiFi/DHD writes beyond SKB length into the pool buffer.
 *
 * Format: "spdsvc raw_nz p<N>: pkt_len=X @off=0xval ..."
 */
static void spdsvc_dbg_buff_pool_recycle_skb_scan(struct sk_buff *skb_dbg,
    unsigned long context, uint32_t flags, FkBuff_t *fkb_p, uint32_t pkt_len)
{
    const unsigned int plen = skb_dbg->len;
    char line[192];
    int n;
    unsigned int off;

    /* --- Pass 1: [SPDSVC_MAX_TR471_PACKET_SIZE, pkt_len) via skb_copy_bits --- */
    n = 0;
    for (off = SPDSVC_MAX_TR471_PACKET_SIZE; off < plen; off++) {
        u8 b;

        if (skb_copy_bits(skb_dbg, (int)off, &b, 1) != 0)
            break;
        if (b == 0)
            continue;
        if (n == 0)
            n = scnprintf(line, sizeof(line), "raw_nz p1: pkt_len=%u ctx=%u",
                          pkt_len, (unsigned)context);
        if (n < (int)sizeof(line) - 16)
            n += scnprintf(line + n, sizeof(line) - (size_t)n,
                           " @%u=0x%02x", off, b);
    }
    if (n > 0)
        __logNotice("%s\n", line);

    /* --- Pass 2: [pkt_len, BCM_MAX_PKT_LEN) via raw pdata --- */
    if (fkb_p != NULL && pkt_len < (uint32_t)BCM_MAX_PKT_LEN) {
        const uint8_t *pdata = (const uint8_t *)PFKBUFF_TO_PDATA(fkb_p, BCM_PKT_HEADROOM);
        uint32_t raw_off;
        int p2_dirty = 0;

        n = 0;
        for (raw_off = pkt_len; raw_off < (uint32_t)BCM_MAX_PKT_LEN; raw_off++) {
            if (pdata[raw_off] == 0)
                continue;
            p2_dirty = 1;
            if (n == 0)
                n = scnprintf(line, sizeof(line), "raw_nz p2: pkt_len=%u ctx=%u",
                              pkt_len, (unsigned)context);
            if (n < (int)sizeof(line) - 16)
                n += scnprintf(line + n, sizeof(line) - (size_t)n,
                               " @%u=0x%02x", raw_off, pdata[raw_off]);
        }
        if (n > 0)
            __logNotice("%s\n", line);

        /*
         * shinfo check: when dirty bytes are found beyond pkt_len, print the
         * skb_shinfo offset from pdata and its first 4 bytes.
         * If shi_off matches the dirty offset and byte[0]=0x01, the dirty byte
         * is skb_shinfo->dataref (atomic_t = 1, little-endian: 01 00 00 00).
         */
        if (p2_dirty) {
            const uint8_t *shi = (const uint8_t *)skb_shinfo(skb_dbg);
            if (shi >= pdata) {
                uint32_t shi_off = (uint32_t)(shi - pdata);
                __logNotice("shinfo: pkt_len=%u shi_off=%u [%02x %02x %02x %02x]\n",
                            pkt_len, shi_off,
                            shi[0], shi[1], shi[2], shi[3]);
            }
        }
    }
}
#else /* !CC_SPDSVC_DEBUG_ENABLE */
/* No-op when debug is off; keeps call site unconditional. */
static inline void spdsvc_dbg_buff_pool_recycle_skb_scan(struct sk_buff *skb_dbg,
    unsigned long context, uint32_t flags, FkBuff_t *fkb_p, uint32_t pkt_len)
{
    (void)skb_dbg;
    (void)context;
    (void)flags;
    (void)fkb_p;
    (void)pkt_len;
}
#endif /* CC_SPDSVC_DEBUG_ENABLE */

void spdsvc_buff_pool_recycle(pNBuff_t pNBuff, unsigned long context, uint32_t flags)
{
    FkBuff_t *fkb_p;
    void *pStart;
    int ctx = (int)context;

    SPDSVCLOG_DEBUG("sbpr: %p context=%u, flags=0x%x\n", pNBuff, (unsigned int)context, flags);

    bcm_recycle_get_buf_info(pNBuff, flags, &pStart);

    /*
     * SPU upstream (common to SKB and FKB paths): IPSec in-place encryption
     * may dirty payload bytes beyond the fixed header region. Only the tail
     * [pdata+SPDSVC_MAX_TR471_PACKET_SIZE, pdata+nbuff_len) needs clearing —
     * the first SPDSVC_MAX_TR471_PACKET_SIZE bytes are overwritten by memcpy
     * at TX time and do not need to be zeroed here.
     */
    if (((unsigned)ctx < (unsigned)SPDSVC_MAX_CONN) &&
        (spdsvc_g.connctx[ctx].flow_type == SPDSVC_CONN_FLOW_TYPE_SPU_US))
    {
        uint32_t nbuff_len;
        void    *pdata;

        /* pdata is the current data position (skb->data/fkb->data), paired with nbuff_len. */
        if (IS_FKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF)) {
            FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);
            nbuff_len = fkb->len;
            pdata     = fkb->data;
#if defined(CONFIG_BCM_WKB)
        } else if (IS_WKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF)) {
            wkbuff_t *wkb = PNBUFF_2_WKBUFF(pNBuff);
            nbuff_len = wkb->len;
            pdata     = wkb_data(wkb);
#endif
        } else if (unlikely(IS_SKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF))) {
            struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);
            nbuff_len = skb->len;
            pdata     = skb->data;
        } else {
            /* RAW Buffer - No length available, zero the entire maximum payload area */
            nbuff_len = BCM_MAX_PKT_LEN;
            pdata     = BCM_PSTART_TO_PDATA(pStart);
        }

        if (nbuff_len > (uint32_t)SPDSVC_MAX_TR471_PACKET_SIZE)
        {
            uint32_t zero_len = nbuff_len - (uint32_t)SPDSVC_MAX_TR471_PACKET_SIZE;

            /* Clamp to the buffer's actual physical end (from pStart), not a flat offset from pdata. */
            {
                uint8_t *buf_end = (uint8_t *)BCM_PSTART_TO_PDATA(pStart) + BCM_MAX_PKT_LEN;
                long max_zero_len = buf_end - ((uint8_t *)pdata + SPDSVC_MAX_TR471_PACKET_SIZE);

                if (max_zero_len < 0) {
                    max_zero_len = 0;
                }
                if (zero_len > (uint32_t)max_zero_len) {
                    zero_len = (uint32_t)max_zero_len;
                }
            }

            SPDSVCLOG_DEBUG("sbpr: SPU_US zero pdata+%u len=%u\n",
                            SPDSVC_MAX_TR471_PACKET_SIZE, zero_len);
            memset((uint8_t *)pdata + SPDSVC_MAX_TR471_PACKET_SIZE, 0, zero_len);
            SPDSVC_CACHE_FLUSH_LEN((uint8_t *)pdata + SPDSVC_MAX_TR471_PACKET_SIZE, zero_len);
        }
    }

    if (unlikely(IS_SKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF)) && (flags & SKB_DATA_RECYCLE))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);
        /*
         * pNBuff is an SKB: locate the FKB (pool buffer) from skb->head.
         * fkb_p->len is not reliable in the SKB path; use skb->len for debug.
         */
        fkb_p = BCM_PSTART_TO_PFKBUFF(pStart);
        spdsvc_dbg_buff_pool_recycle_skb_scan(skb, context, flags, fkb_p, (uint32_t)skb->len);

        /*
         * TR471 upstream : the buffer could be translated to skbs (ex- wifi case). 
         * On recycle, scrub the entire SKB tail room
         * [skb->tail, skb->end) and the full skb_shared_info struct so the next
         * GET returns a fully clean buffer for burst TX as far as SPDSVC is concerned.
         */
        if ((spdsvc_g.mode == SPDSVC_MODE_TR471) && (spdsvc_g.dir == SPDSVC_DIRECTION_US))
        {
            /*
             * skb->tail/skb->end can be un-initialized data on some WLAN
             * NIC TX paths (SWBCACPE-76645), so derive the trailer data from
             * pStart + skb->len instead of skb_tail_pointer()/skb_shinfo().
             */
            uint8_t *pdata = (uint8_t *)BCM_PSTART_TO_PDATA(pStart);
            uint32_t len   = skb->len;

            if (unlikely(len > (uint32_t)BCM_MAX_PKT_LEN))
            {
                __logError("sbpr: TR471 US SKB len=%u exceeds pool buf max=%u, skip tail/shinfo clear\n",
                           len, (uint32_t)BCM_MAX_PKT_LEN);
            }
            else
            {
                uint8_t *tail_ptr = pdata + len;
                struct skb_shared_info *shinfo = BCM_PSTART_TO_PSHINFO(pStart);
                uint32_t tailroom = (uint32_t)((uint8_t *)shinfo - tail_ptr);

                if (tailroom > 0) {
                    memset(tail_ptr, 0, tailroom);
                    SPDSVC_CACHE_FLUSH_LEN(tail_ptr, tailroom);
                }
                memset(shinfo, 0, sizeof(struct skb_shared_info));
                SPDSVC_CACHE_FLUSH_LEN(shinfo, sizeof(struct skb_shared_info));
                SPDSVCLOG_DEBUG("sbpr: TR471 US SKB tail cleared: tailroom=%u shinfo=%zu\n",
                                tailroom, sizeof(struct skb_shared_info));
            }
        }
    } /* if (SKB) */
    else
    {
        fkb_p = BCM_PSTART_TO_PFKBUFF(pStart);
    } /* else (FKB/RAW) */

    spdsvc_buff_pool_put_nbuff(ctx, fkb_p);
}

static int spdsvc_buff_pool_construct(void)
{
    int                idx;
    FkBuff_t           *fkb_p;
    spdsvc_buff_pool_t *spdsvc_buff_pool_p = &spdsvc_g.buff_pool;

    memset(spdsvc_buff_pool_p, 0, sizeof(spdsvc_buff_pool_t));
    spdsvc_buff_pool_p->free_idx = -1; /* Empty pool */

    //__logError("spdsvc_buff_pool_construct: free_idx=%d\n", spdsvc_buff_pool_p->free_idx);
    spin_lock_init(&spdsvc_g.buff_pool_lock);

    for (idx = 0; idx < SPDSVC_BUF_POOL_MAX; idx++)
    {
        fkb_p = spdsvc_alloc_nbuff();
        if (!fkb_p)
        {
            /* release memory back */
            fkb_p = spdsvc_buff_pool_get_nbuff(0);
            while (fkb_p)
            {
                spdsvc_release_nbuff(FKBUFF_2_PNBUFF(fkb_p), 0);
                SPDSVC_PROCFS_INC(0, buf_free);
                fkb_p = spdsvc_buff_pool_get_nbuff(0);
            }
            return -1;
        }

        SPDSVC_PROCFS_INC(0, buf_alloc);
        bcm_set_recycle_key(fkb_p, spdsvc_buff_pool_recycle_key);
        fkb_p->recycle_context = 0;
        spdsvc_buff_pool_put_nbuff(0, fkb_p);
    } /* for (idx) */

    return 0;
}

static void spdsvc_buff_pool_destruct(void)
{
    FkBuff_t    *fkb_p;

    /* release memory back */
    fkb_p = spdsvc_buff_pool_get_nbuff(0);

    while (fkb_p)
    {
        spdsvc_release_nbuff(FKBUFF_2_PNBUFF(fkb_p), 0);
        SPDSVC_PROCFS_INC(0, buf_free);
        fkb_p = spdsvc_buff_pool_get_nbuff(0);
    }
}


void spdsvc_buff_release(pNBuff_t pNBuff, unsigned long context, uint32_t flags)
{
    SPDSVCLOG_DEBUG("sbr: %p\n", pNBuff);

    spdsvc_release_nbuff(pNBuff, flags);
    SPDSVC_PROCFS_INC(context, buf_free);
}

FkBuff_t* spdsvc_buff_alloc(int context)
{
    FkBuff_t *fkb_p;

    fkb_p = spdsvc_buff_pool_get_nbuff(context);

    if (!fkb_p)
    {
        /* No buffer in local pool */
        fkb_p = spdsvc_alloc_nbuff();
        if (fkb_p)
        {
            bcm_set_recycle_key(fkb_p, spdsvc_buff_release_key);
            fkb_p->recycle_context = 0;
            SPDSVC_PROCFS_INC(context, buf_alloc);
        }
    }

    //Skip cache flush, no data is copied to the buffer
    //SPDSVC_CACHE_FLUSH_LEN(fkb_p, BCM_PKTBUF_SIZE);

    SPDSVCLOG_DEBUG("sba: %p\n", fkb_p);
    return fkb_p;
}

/***************************************************************************
 * Helper functions to work with & without TR471 flow-based implementation
 **************************************************************************/
static inline int spdsvc_rxtx_hook_bypass(void)
{
    return (SPDSVC_MODE_TR471 == spdsvc_g.mode);
}

int spdsvc_hw_tr471_is_hw_cso_support(void)
{
    int support=0;

#if defined(CONFIG_RUNNER_FWD_FLOW_CSO)
    support = 1;
#endif

    return (support);
}

int spdsvc_hw_tr471_is_hw_support(int connindex)
{
    int support = 0;

 /* Due to Multi flows, only SW offload is supported for the streams exceeding SPDSVC_TR471_MAX_HW_CONN.
 ** */

#if defined(CC_TR471_HW_OFFLOAD_SUPPORT)
    if (TR471_HW_STREAM_IDX(connindex) < SPDSVC_TR471_MAX_HW_CONN)
        support = 1;
#endif
    SPDSVCLOG_DEBUG("tr471: hw support %d connindex:%d\n", support, connindex);
    return (support);
}

/***************************************************************************
 * Dummy functions if SPDSVC_HW is not defined
 **************************************************************************/
#if !defined(SPDSVC_HW)
int spdsvc_hw_analyzer_enable(spdsvc_socket_t *socket_p)
{
    return 0;
}

int spdsvc_hw_analyzer_disable(void)
{
    return 0;
}

int spdsvc_hw_generator_enable(spdsvc_generator_t *generator_p)
{
    return 0;
}

int spdsvc_hw_generator_disable(void)
{
    return 0;
}

int spdsvc_hw_get_result(spdsvc_result_t *result_p)
{
    memset(result_p, 0, sizeof(spdsvc_result_t));

    return 0;
}

int spdsvc_hw_tr471_generator_enable(void *param_p)
{
    return 0;
}

int spdsvc_hw_tr471_analyzer_disable(int connindex)
{
    return 0;
}

int __init spdsvc_hw_construct(void)
{
    return 0;
}

void __exit spdsvc_hw_destruct(void)
{
}
#endif /* !SPDSVC_HW */

/***************************************************************************
 * Public API
 **************************************************************************/

char* spdsvc_get_state(int connindex)
{
    switch (spdsvc_g.connctx[connindex].state)
    {
        case SPDSVC_STATE_OFF:
            return "OFF";

        case SPDSVC_STATE_GENERATOR_SETUP:
            return "GEN_SETUP";

        case SPDSVC_STATE_GENERATOR_FCWAIT:
            return "GEN_FCWAIT";

        case SPDSVC_STATE_GENERATOR_RUNNING_HW:
            return "GEN_RUNNING_HW";

        case SPDSVC_STATE_GENERATOR_RUNNING_SW:
            return "GEN_RUNNING_SW";

        case SPDSVC_STATE_GENERATOR_DONE:
            return "GEN_DONE";

        case SPDSVC_STATE_ANALYZER:
            return "ANALYZER";

        default:
            return "INVALID";
    }
}

char* spdsvc_get_mode(void)
{
    switch (spdsvc_g.mode)
    {
        case SPDSVC_MODE_STANDARD:
            return "STD";

        case SPDSVC_MODE_TR471:
            return "TR471";

        default:
            return "INVALID";
    }
}

int spdsvc_get_active_prev_conns(void)
{
    return (spdsvc_g.active_prev_conns);
}

int spdsvc_get_active_conns(void)
{
    return (spdsvc_g.active_conns);
}

static void spdsvc_update_active_conns(int update_flag, int connindex)
{
    if (update_flag == SPDSVC_ADD)
    {
        if (++spdsvc_g.active_conns == SPDSVC_ONLY_CONN)
            spdsvc_g.active_prev_conns = spdsvc_g.active_conns; /* reset */
        else
            spdsvc_g.active_prev_conns++;
    }
    else /* Delete */
    {
        spdsvc_g.active_conns--;
    }
}

/* Maps user connindex to local connindex.
 * local connindex - refers to the one used in the driver context.
 * udpst (for ex) uses 256 server connections, 64 client connections.
 *
 * Driver - 8/16 connections.
 *
 * HW (runner/archer/crossbow) - 4 connections.
 *
 * Due to the above discrepancies, mapping and unmapping is required.
 *
 * This function does one of the below.
 *  1) Quickly finds a premapped local connindex
 *  2) Finds a new mapping between User connindex & Local connindex
 *  3) Returns a valid local connindex (or) MAX_CONN (incase nothing could be
 *  mapped)
 */
static int spdsvc_map_u_l_connindex(int u_connindex, bool map)
{
    int connindex = SPDSVC_MAX_CONN;
    spdsvc_conn_t *conn_p;
    spdsvc_u_l_map_t *u_l_p;

    /* Index based on user connindex to fetch the premapped connections, if any */
    if ((u_connindex < SPDSVC_DEF_STD_CONN) || (u_connindex >= SPDSVC_TOTAL_CONNS))
    {
        __logError("TR471Err: Map Error. Invalid Conn(%d) \n", u_connindex);
        goto _Exit;
    }

    u_l_p = (spdsvc_u_l_map_t *)&spdsvc_g.u_l_map[SPDSVC_DEF_STD_CONN];
    if ((connindex = u_l_p[u_connindex].l_connindex) != SPDSVC_INVALID_CONN) /* Found a premapped one */
        goto _Exit;
    else
    {
        if (!map)
        {
            connindex = SPDSVC_MAX_CONN;
            goto _Exit;
        }
    }

    /* Lookup and/or map a new */
    for (connindex = SPDSVC_DEF_STD_CONN; connindex < SPDSVC_MAX_CONN; connindex++)
    {
        conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[connindex];
        if (conn_p->u_connindex == SPDSVC_INVALID_CONN) /* Found a free one */
            break;
    } /* for */

    if (connindex != SPDSVC_MAX_CONN)
    {
        /* Not an existing connection.Map a new connection */
        conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[connindex];
        conn_p->u_connindex = u_connindex;
        u_l_p[u_connindex].l_connindex = connindex;
    }

_Exit:
    SPDSVCLOG_DEBUG("\nSPDSVC: MAP connindex %d->%d \n", u_connindex, connindex);
    return (connindex);
}

/* This function assumes the premapped local connindex valid and returns back
 * to free pool thus unmapping user connindex and local connindex.
 */
static void spdsvc_unmap_u_l_connindex(int l_connindex)
{
    int           u_connindex;
    spdsvc_conn_t *conn_p;

    /* It is assumed the l_connindex is valid within range at this point, so we
     * optimize on not checking for sanity of it.
     */
    conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[l_connindex];

    SPDSVCLOG_DEBUG("\nSPDSVC: UN-MAP connindex %d->%d \n", l_connindex, conn_p->u_connindex);
    u_connindex = conn_p->u_connindex;
    conn_p->u_connindex = SPDSVC_INVALID_CONN;
    spdsvc_g.u_l_map[u_connindex].l_connindex = SPDSVC_INVALID_CONN;
}


int spdsvc_store_tuple(spdsvc_socket_t *socket_p, spdsvc_tuple_t *tuple_p)
{
    if (socket_p->local_ip_addr.family == SPDSVC_FAMILY_IPV4 &&
        socket_p->remote_ip_addr.family == SPDSVC_FAMILY_IPV4)
    {
        tuple_p->family = socket_p->local_ip_addr.family;
        tuple_p->source_ip_addr.ipv4.u32 = htonl(socket_p->remote_ip_addr.ipv4.u32);
        tuple_p->dest_ip_addr.ipv4.u32 = htonl(socket_p->local_ip_addr.ipv4.u32);
    }
    else if (socket_p->local_ip_addr.family == SPDSVC_FAMILY_IPV6 &&
             socket_p->remote_ip_addr.family == SPDSVC_FAMILY_IPV6)
    {
        tuple_p->family = socket_p->local_ip_addr.family;
        memcpy(tuple_p->source_ip_addr.ipv6.u8, socket_p->remote_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
        memcpy(tuple_p->dest_ip_addr.ipv6.u8, socket_p->local_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
        SPDSVCLOG_DEBUG("\nF - dest_ip_addr: p " IP6HEX " == t " IP6HEX "\n"
                "source_ip_addr: p " IP6HEX " == t " IP6HEX "\n",
                IP6(tuple_p->dest_ip_addr.ipv6.u8), IP6(socket_p->local_ip_addr.ipv6.u8),
                IP6(tuple_p->source_ip_addr.ipv6.u8), IP6(socket_p->remote_ip_addr.ipv6.u8));
    }
    else
    {
        __logError("Unsupported IP adress family: %u, %u",
                   socket_p->local_ip_addr.family, socket_p->remote_ip_addr.family);
        return -1;
    }
    tuple_p->udp_source_port = htons(socket_p->remote_port_nbr);
    tuple_p->udp_dest_port = htons(socket_p->local_port_nbr);
    return 0;
}

static int spdt_rnr_check(spdsvcHook_transmit_t *transmit_p)
{
    pNBuff_t *pNBuff = (pNBuff_t)transmit_p->pNBuff;
    bcmFun_t *spdt_rnr_checker;

    if (IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

        if (skb->recycle_and_rnr_flags & SKB_RNR_UDPSPDT_FLAGS)
            goto rnr_check;
    }
    else if (IS_FKBUFF_PTR(pNBuff))
    {
        FkBuff_t *fkb = PNBUFF_2_FKBUFF(pNBuff);

        if (fkb->spdtst)
            goto rnr_check;
    }

    return 0;

rnr_check:
    spdt_rnr_checker = bcmFun_get(BCM_FUN_ID_SPDT_RNR_TRANSMIT);
    if (spdt_rnr_checker)
        return spdt_rnr_checker(transmit_p);

    return 0;
}

static int spdsvcHook_transmit(void *arg_p)
{
    spdsvcHook_transmit_t *transmit_p = arg_p;
    int rc;
    spdsvc_conn_t *conn_p;

    /* Bypass transmit hook for Flow-based-TR471. 
     * */
    if (spdsvc_rxtx_hook_bypass())
        return 0;

    /* Its enough to check for first index to make this distinction as this is
     * Non-TR471 & hence no multi connections.
     */
    conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[SPDSVC_DEF_STD_CONN];

    conn_p->egress_type = transmit_p->egress_type;
    conn_p->transmit_helper = transmit_p->transmit_helper;
    conn_p->tag = transmit_p->tag;

    rc = spdsvc_parser(SPDSVC_DEF_STD_CONN, transmit_p->pNBuff, transmit_p->dev,
                       (uint32_t)transmit_p->header_type, &conn_p->tx_tuple,
                       transmit_p->phy_overhead, 1);

    if (likely(!rc)) /* Not a speed service packet */
        rc = spdt_rnr_check(transmit_p);

    return rc;
}

static int spdsvcHook_receive(void *arg_p)
{
    spdsvcHook_receive_t *receive_p = arg_p;
    spdsvc_conn_t *conn_p;

    /* Bypass receive hook for Flow-based-TR471.
     * Its enough to check for first index to make this distinction.
     */

    if (spdsvc_rxtx_hook_bypass())
        return 0;

    /* Its enough to check for first index to make this distinction as this is
     * Non-TR471 & hence no multi connections.
     */
    conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[SPDSVC_DEF_STD_CONN];

    return spdsvc_parser(SPDSVC_DEF_STD_CONN, receive_p->pNBuff, NULL,
                         (uint32_t)receive_p->header_type, &conn_p->rx_tuple,
                         receive_p->phy_overhead, 0);
}

/*******************************************************************************
 *
 * IOCTL Handlers
 *
 *******************************************************************************/
static int prev_pid = -1;

static inline void spdsvc_store_procfs_ipv4_tuple(spdsvc_procfs_socket_t *dst, spdsvc_tuple_t *src)
{
    /* Stored in network order */
    dst->local_ip_addr.ipv4.u32 = src->source_ip_addr.ipv4.u32; 
    dst->remote_ip_addr.ipv4.u32 = src->dest_ip_addr.ipv4.u32;  
    dst->local_port_nbr = src->udp_source_port; 
    dst->remote_port_nbr = src->udp_dest_port;
    dst->local_ip_addr.is_v6 = 0;
    dst->remote_ip_addr.is_v6 = 0;
}
static inline void spdsvc_store_procfs_ipv6_tuple(spdsvc_procfs_socket_t *dst, spdsvc_tuple_t *src)
{
    /* Stored in network order */
    memcpy(dst->local_ip_addr.ipv6.u8, src->source_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
    memcpy(dst->remote_ip_addr.ipv6.u8, src->dest_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
    dst->local_port_nbr = src->udp_source_port; 
    dst->remote_port_nbr = src->udp_dest_port;
    dst->local_ip_addr.is_v6 = 1;
    dst->remote_ip_addr.is_v6 = 1;
}

static inline void spdsvc_store_procfs_last_burst(spdsvc_procfs_burst_t *dst, spdsvc_config_tr471_t *src)
{
    dst->randPayload = src->randPayload;
    dst->firstBurst  = src->firstBurst;
    dst->totalburst  = src->totalburst; 
    dst->burstsize   = src->burstsize;
    dst->payload     = src->payload;
    dst->addon       = src->addon;
}

static int spdsvc_get_max_pktsize(int connindex, uint32_t *max_pkt_size_p)
{
    int ret = -1;
    spdsvc_conn_t *conn_p;

    if (connindex < 0 || connindex >= SPDSVC_MAX_CONN)
    {
        __logError("SpdSvc:invalid connection: %d \n", connindex);
        return (ret);
    }

    conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[connindex];

    if (conn_p->state != SPDSVC_STATE_OFF)
    {
        *max_pkt_size_p =  conn_p->rx_max_pktlen;
        ret = 0;
    }
    else
        *max_pkt_size_p =  0;

    return (ret); 
}

static int spdsvc_enable(spdsvc_config_t *config_p)
{
    int connindex, ret = -1;
    spdsvc_conn_t *conn_p;

#if defined(CONFIG_BCM96766)
    if (SPDSVC_MODE_TR471 != config_p->mode)
    {
        __logError("SpdSvc:Invalid mode (%u); Only TR471 is supported \n", config_p->mode);
        return (ret);
    }
#endif
    if (config_p->mode >= SPDSVC_MODE_MAX)
    {
        __logError("SpdSvc:Invalid mode: %u (max %u) \n", config_p->mode, SPDSVC_MODE_MAX);
        return (ret);
    }

    connindex = spdsvc_map_u_l_connindex(config_p->tr471.connindex, 1);
    if (connindex == SPDSVC_MAX_CONN)
    {
        __logError("SpdSvc:No free offload connection: %u \n", config_p->mode);
        return (ret);
    }

    config_p->tr471.connindex = connindex;

    SPDSVCLOG_DEBUG("\nSpeed Service: Enable connection %d \n", connindex);
    conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[connindex];

    if (conn_p->state != SPDSVC_STATE_OFF)
    {
        /* TR471 upstream burst -- error only if firstBurst
         * In future, we should start to separate out Enable/Disable with Burst-generation-start */
        /* TBD - Should the following check be 1) Either non-tr471 2) (or) US
         * first burst */
        if (SPDSVC_MODE_TR471 != spdsvc_g.mode || config_p->dir != SPDSVC_DIRECTION_US || config_p->tr471.firstBurst)
        {
            __logError("Already Enabled: Current State->%s", spdsvc_get_state(connindex));
            SPDSVCLOG_INFO("spdsvc: rejecting duplicate enable, returning EBUSY (conn %d)", connindex);
            config_p->tr471.connindex = conn_p->u_connindex;
            ret = -EBUSY;
            goto _Exit2;  /* Do not unmap: this connection belongs to the running test */
        }
    }
    /* DS (analyzer): reject only when a *different* process already has a DS session.
     * Same process (same pid) may enable multiple connections (e.g. -C 4). Use pid in
     * the connection context (tr471.pid) to detect the owning process. */
    if (config_p->dir == SPDSVC_DIRECTION_DS)
    {
        int i;
        int request_pid = config_p->tr471.pid;

        for (i = SPDSVC_DEF_STD_CONN; i < SPDSVC_MAX_CONN; i++)
        {
            if (spdsvc_g.connctx[i].state != SPDSVC_STATE_ANALYZER)
                continue;
            /* Found an existing DS session; reject only if owned by another process */
            if (spdsvc_g.connctx[i].tr471.pid != request_pid)
            {
                SPDSVCLOG_INFO("spdsvc: rejecting DS enable (conn %d), another process (pid %d) has DS session (conn %d)",
                               connindex, (int)spdsvc_g.connctx[i].tr471.pid, i);
                ret = -EBUSY;
                goto _Exit;  /* unmap the connindex we just mapped */
            }
            /* Same process (pid match): allow this connection to enable (e.g. -C 4 first test) */
        }
    }
    /* Start of upstream TR471 test for first connection */
    if (SPDSVC_MODE_TR471 != spdsvc_g.mode && 
        (SPDSVC_MODE_TR471 == config_p->mode && config_p->dir == SPDSVC_DIRECTION_US))
    {
        if (blog_get_host_dev_mac(spdsvc_g.host_mac.u8))
        {
            __logError("TR471 - failed to get local MAC %d", connindex);
            goto _Exit;
        }
    }
    spdsvc_g.mode = config_p->mode;

    if (SPDSVC_MODE_TR471 == spdsvc_g.mode)
    {
        conn_p->tr471_generator_is_supported = 0;

        conn_p->tr471 = config_p->tr471;

        if (conn_p->tr471.pid != prev_pid)
        {
            int ret;

            if (prev_pid != -1)
            {
                /* New userspace pid, clean up */
                ret = spdsvc_event_unregister_all();
                if (ret)
                {
                    __logError("Could not spdsvc_event_unregister_all");
                    goto _Exit;
                }
            }

            ret = spdsvc_event_register(SPDSVC_TR471_EVT_RX_QUEUE, conn_p->tr471.event_fd);
            if (ret)
            {
                __logError("Could not spdsvc_event_register");
                goto _Exit;
            }
            ret = spdsvc_event_register(SPDSVC_TR471_EVT_BURST_CMPL, conn_p->tr471.burst_cmpl_event_fd);
            if (ret)
            {
                __logError("Could not spdsvc_event_register");
                goto _Exit;
            }

            prev_pid = conn_p->tr471.pid;
        }
    } /* if TR471 mode */

    spdsvc_procfs_handle_enable(connindex);
    if (SPDSVC_MODE_TR471 == spdsvc_g.mode && config_p->dir == SPDSVC_DIRECTION_US)
    {
        spdsvc_g.active_us_connidx = connindex;
        spdsvc_record_time(tr471_times[connindex].tr471_burst_enable_time_ns);
    }

    /* TR471 upstream burst -- store only for first burst */
    if (SPDSVC_MODE_TR471 != spdsvc_g.mode || config_p->dir != SPDSVC_DIRECTION_US || config_p->tr471.firstBurst)
    {
        spdsvc_procfs_socket_t *procfs_conn_tuple_p = spdsvc_procfs_conn_tuple(connindex);
        switch (config_p->socket.local_ip_addr.family)
        {
            case SPDSVC_FAMILY_IPV4:
                conn_p->tx_tuple.family = config_p->socket.local_ip_addr.family;
                conn_p->tx_tuple.source_ip_addr.ipv4.u32 = htonl(config_p->socket.local_ip_addr.ipv4.u32);
                conn_p->tx_tuple.dest_ip_addr.ipv4.u32 = htonl(config_p->socket.remote_ip_addr.ipv4.u32);
                conn_p->tx_tuple.udp_source_port = htons(config_p->socket.local_port_nbr);
                conn_p->tx_tuple.udp_dest_port = htons(config_p->socket.remote_port_nbr);

                spdsvc_store_procfs_ipv4_tuple(procfs_conn_tuple_p, &conn_p->tx_tuple);

                break;

            case SPDSVC_FAMILY_IPV6:
                conn_p->tx_tuple.family = config_p->socket.local_ip_addr.family;
                memcpy(conn_p->tx_tuple.source_ip_addr.ipv6.u8, config_p->socket.local_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
                memcpy(conn_p->tx_tuple.dest_ip_addr.ipv6.u8, config_p->socket.remote_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
                conn_p->tx_tuple.udp_source_port = htons(config_p->socket.local_port_nbr);
                conn_p->tx_tuple.udp_dest_port = htons(config_p->socket.remote_port_nbr);

                spdsvc_store_procfs_ipv6_tuple(procfs_conn_tuple_p, &conn_p->tx_tuple);

                break;

            default:
                __logError("Invalid IP Address Family: %u", config_p->socket.local_ip_addr.family);
                goto _Exit;
        }
    }

    if (config_p->dir == SPDSVC_DIRECTION_DS)
    {
        int ret;

        if (SPDSVC_MODE_TR471 == spdsvc_g.mode)
        {
            spdsvc_update_active_conns(SPDSVC_ADD, connindex);
            ret = spdsvc_tr471_analyzer_enable(connindex, &config_p->socket, &config_p->tr471);
            if (ret)
            {
                __logError("Could not spdsvc_cpu_analyzer_enable");
                goto _Exit;
            }
        }
        else
        {
            /* Enable Analyzer */

            ret = spdsvc_cpu_analyzer_enable(connindex, &config_p->socket);
            if (ret)
            {
                __logError("Could not spdsvc_cpu_analyzer_enable");
                goto _Exit;
            }

            ret = spdsvc_hw_analyzer_enable(&config_p->socket);
            if (ret)
            {
                __logError("Could not spdsvc_hw_analyzer_enable");
                goto _Exit;
            }
        }

        conn_p->state = SPDSVC_STATE_ANALYZER;
    }
    else if (config_p->dir == SPDSVC_DIRECTION_US)
    {

        /* Enable Generator */
        if (SPDSVC_MODE_TR471 == spdsvc_g.mode)
        {
            spdsvc_procfs_burst_t *procfs_last_burst_p = spdsvc_procfs_last_burst(connindex);

            SPDSVCLOG_DEBUG("TR471 US test \n");

            /* Setup generator only for firstBurst */
            if (config_p->tr471.firstBurst)
            {
                spdsvc_update_active_conns(SPDSVC_ADD, connindex);
                spdsvc_tr471_generator_setup(connindex);
                conn_p->state = SPDSVC_STATE_GENERATOR_SETUP;
            }
            else
            {
                /* Subsequent Burst - store load header info and start burst generation  */
                if (spdsvc_tr471_update_ref_pkt_lHdr(connindex, &config_p->tr471.lHdr))
                {
                    __logError("TR471Err: update_ref_pkt conn %d\n", connindex);
                    TR471_PROCFS_INC(connindex, error_cnt);
                    spdsvc_tr471_generator_burst_cmpl(connindex);
                }
                else if (spdsvc_tr471_start_generator(connindex) <= 0) /* return 0 = no flow; -ve = error */
                {
                    /* This failure would happen if flow got deactivated after learning */
                    __logError("TR471Err: start_gen conn %d\n", connindex);
                    TR471_PROCFS_INC(connindex, error_no_flow);
                    /* Return enable-error to application, but do not unmap the connection */
                    goto _Exit2;
                }
            }
            spdsvc_store_procfs_last_burst(procfs_last_burst_p, &config_p->tr471);
        }
        else
        {
            conn_p->state = SPDSVC_STATE_GENERATOR_SETUP;
        }
    }
    else
    {
        __logError("Invalid Direction: %u", config_p->dir);
        goto _Exit;
    }

    spdsvc_g.dir = config_p->dir;
    ret = 0;

_Exit:
    config_p->tr471.connindex = conn_p->u_connindex; /* Restore it for the user */
    if (ret != 0)
    {
        /* TODO : We should be updating the active connections and state if we are unmapping the connIndex */
        //spdsvc_update_active_conns(SPDSVC_DELETE, connindex);
        //conn_p->state = SPDSVC_STATE_OFF;
        spdsvc_unmap_u_l_connindex(connindex);
    }
_Exit2:
    return (ret);
}

static int spdsvc_disable(int u_connindex)
{
    int connindex;
    spdsvc_conn_t *conn_p;

#if defined(CONFIG_BCM96766)
    if (SPDSVC_MODE_TR471 != spdsvc_g.mode)
    {
        __logError("SpdSvc:Invalid mode (%u); Only TR471 is supported \n", spdsvc_g.mode);
        return -1;
    }
#endif

    connindex = spdsvc_map_u_l_connindex(u_connindex, 0);
    if (connindex == SPDSVC_MAX_CONN)
    {
        __logError("SpdSvc:Invalid connection: %u:%u \n", u_connindex, connindex);
        return -1;
    }


    conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[connindex];

    SPDSVCLOG_DEBUG("\nSpeed Service: Disable connection %d state %d dir %d mode-%d\n", connindex, conn_p->state, spdsvc_g.dir, spdsvc_g.mode);
    if (conn_p->state == SPDSVC_STATE_OFF)
    {
       __logError("Already Disabled: %u:%u \n", u_connindex, connindex);

        return -1;
    }

    if (SPDSVC_MODE_TR471 == spdsvc_g.mode)
    {
        int ret = 0;

        if (spdsvc_g.dir == SPDSVC_DIRECTION_DS)
        {
            ret = spdsvc_tr471_analyzer_disable(connindex);
        }
        else
        {
            //__logNotice("\nSpeed Service: Disable C %d active_conns %d\n", connindex, spdsvc_g.active_conns);
            if ((conn_p->state == SPDSVC_STATE_GENERATOR_DONE) ||
                (conn_p->is_wait_and_disable_active)) {
                /* Upstream test complete -- reset everything */
                spdsvc_tr471_reset_state_machine(connindex);
                spdsvc_tr471_generator_disable(connindex);
                spdsvc_g.active_us_connidx = SPDSVC_DEF_TR471_CONN;
                conn_p->state = SPDSVC_STATE_OFF;
                conn_p->is_wait_and_disable_active = 0;
            }
            else {
                ret = -1;
                conn_p->is_wait_and_disable_active = 1;
                //__logNotice("Abnormal. Disable delayed conn %u:%u\n.", u_connindex, connindex);
                TR471_PROCFS_INC(connindex, error_cnt);
                goto _End;
            }
        }

        if (spdsvc_g.active_conns == SPDSVC_ONLY_CONN)
        {
            spdsvc_g.mode = SPDSVC_MODE_STANDARD;
            spdsvc_g.active_us_connidx = SPDSVC_DEF_STD_CONN;
        }
        spdsvc_update_active_conns(SPDSVC_DELETE, connindex);
        spdsvc_unmap_u_l_connindex(connindex);

        SPDSVCLOG_DEBUG("\nSpeed Service: Disable connection done %d", connindex);
_End:
        return ret;
    }
    else
    {
        //__logNotice("\nSpeed Service: Disable connection %d state %d dir %d mode-%d\n", connindex, conn_p->state, spdsvc_g.dir, spdsvc_g.mode);
        if (spdsvc_g.dir == SPDSVC_DIRECTION_DS)
        {
            spdsvc_cpu_analyzer_disable(connindex);

            spdsvc_hw_analyzer_disable();
        }
        else // SPDSVC_DIRECTION_US
        {
            if (conn_p->is_cpu_engine)
            {
                spdsvc_cpu_generator_disable(connindex);
            }
            else
            {
                spdsvc_hw_generator_disable();
            }
        }

        conn_p->state = SPDSVC_STATE_OFF;
        spdsvc_unmap_u_l_connindex(connindex);
        return 0;
    }
}

static inline int _spdsvc_cpu_get_result(int connindex, spdsvc_result_t *result_p)
{
    if (SPDSVC_MODE_TR471 == spdsvc_g.mode)
    {
        return spdsvc_tr471_get_result(connindex, result_p);
    }
    return spdsvc_cpu_get_result(connindex, result_p);
}

static int _spdsvc_get_l_connindex(int u_connindex)
{
    spdsvc_u_l_map_t *u_l_p;

    u_l_p = (spdsvc_u_l_map_t *)&spdsvc_g.u_l_map[SPDSVC_DEF_STD_CONN];
    return (u_l_p[u_connindex].l_connindex);
}

/*******************************************************************************
 *
 * Function: spdsvc_ioctl
 *
 * IOCTL interface to the Speed Service API.
 *
 *******************************************************************************/
static int spdsvc_ioctl_command(spdsvc_ioctl_t ioctlCmd, spdsvc_ioctl_arg_t *userSpdsvc_p)
{
    spdsvc_ioctl_arg_t spdsvc;
    int ret = 0, connindex;
    int l_connindex = SPDSVC_INVALID_CONN;
    spdsvc_conn_t *conn_p = NULL;

    if (copy_from_user(&spdsvc, userSpdsvc_p, sizeof(spdsvc_ioctl_arg_t)))
        return EFAULT;

    if (spdsvc.config.mode == SPDSVC_MODE_STANDARD)
        connindex = SPDSVC_DEF_STD_CONN;
    else
        connindex = spdsvc.config.tr471.connindex;

    /* Reject any value outside [0, SPDSVC_TOTAL_CONNS) before the first array 
     * dereference so that every switch-case below is covered by a single guard.
     */
    if (connindex < 0 || connindex >= SPDSVC_TOTAL_CONNS)
    {
        __logError("Invalid connindex: %d", connindex);
        return -EINVAL;
    }

    if (ioctlCmd != SPDSVC_IOCTL_ENABLE && ioctlCmd != SPDSVC_IOCTL_DISABLE)
    {
        l_connindex = _spdsvc_get_l_connindex(connindex);
        if (l_connindex < 0 || l_connindex >= SPDSVC_MAX_CONN)
        {
            __logError("Invalid mapped connindex: %d for user connindex %d", l_connindex, connindex);
            return -EINVAL;
        }
        conn_p = (spdsvc_conn_t *)&spdsvc_g.connctx[l_connindex];
    }

    switch (ioctlCmd)
    {
        case SPDSVC_IOCTL_ENABLE:
            {
                if (!spdsvc_g.spdsvc_license_verified)
                {
                    __logError("SPDSVC license not available\n");
                    return -1;
                }
                SPDSVCLOG_DEBUG("\nSpeed Service: Enable %d", connindex);
                ret = spdsvc_enable(&spdsvc.config);
                if (!ret)
                    SPDSVC_PROCFS_INC(_spdsvc_get_l_connindex(connindex), ioctl_enable_cnt);
            }
            break;

        case SPDSVC_IOCTL_GET_OVERHEAD:
            {
                SPDSVCLOG_DEBUG("Speed Service: Get Overhead");
                SPDSVC_PROCFS_INC(l_connindex, ioctl_ovrhd_cnt);

                if (copy_to_user(&userSpdsvc_p->overhead, &conn_p->overhead, sizeof(uint32_t)))
                    return -EFAULT;
            }
            break;

        case SPDSVC_IOCTL_GET_RESULT:
            {
                spdsvc_result_t cpu_result;

                SPDSVCLOG_DEBUG("Speed Service: Get Result");
                SPDSVC_PROCFS_INC(l_connindex, ioctl_result_cnt);

                ret = _spdsvc_cpu_get_result(l_connindex, &cpu_result);
                if (!ret)
                {
                    ret = spdsvc_hw_get_result(&spdsvc.result);
                    if (!ret)
                    {
                        spdsvc.result.running += cpu_result.running;
                        spdsvc.result.rx_packets += cpu_result.rx_packets;
                        spdsvc.result.rx_bytes += cpu_result.rx_bytes;
                        spdsvc.result.rx_time_usec += cpu_result.rx_time_usec;
                        spdsvc.result.tx_packets += cpu_result.tx_packets;
                        spdsvc.result.tx_discards += cpu_result.tx_discards;

                        spdsvc.result.tx_setup_done =
                            (SPDSVC_STATE_GENERATOR_SETUP == conn_p->state) ? 0 : 1;

                        spdsvc.result.tx_is_supported = conn_p->tr471_generator_is_supported;

                        if (copy_to_user(&userSpdsvc_p->result, &spdsvc.result, sizeof(spdsvc_result_t)))
                            return -EFAULT;
                    }
                }
            }
            break;

        case SPDSVC_IOCTL_DISABLE:
            {
                SPDSVCLOG_DEBUG("\nSpeed Service: Disable %d\n", connindex);
                l_connindex = _spdsvc_get_l_connindex(connindex);
                if (l_connindex >= 0 && l_connindex < SPDSVC_MAX_CONN)
                {
                    SPDSVC_PROCFS_INC(l_connindex, ioctl_disable_cnt);
                }
                ret = spdsvc_disable(connindex);
            }
            break;

        case SPDSVC_IOCTL_GET_MAX_PKT_SIZE:
            {
                uint32_t val;

                SPDSVCLOG_DEBUG("Speed Service: Get Max Pkt Size");
                ret = spdsvc_get_max_pktsize(l_connindex, &val);
                if (ret == 0 && copy_to_user(&userSpdsvc_p->max_pkt_size, &val, sizeof(uint32_t)))
                    return -EFAULT;
            }
            break;

        default:
            {
                __logError("Invalid IOCTL command: %d", ioctlCmd);

                ret = -1;
            }
    }

    return ret;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: spdsvc_construct
 * Description  : Function called when the module is loaded.
 * Returns      : None.
 *------------------------------------------------------------------------------
 */
static int __init spdsvc_construct(void)
{
    void *thread_param_p = NULL;
    int ret;
    int conn;
    spdsvc_u_l_map_t *u_l_p;

    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF, NULL, NULL, spdsvc_buff_pool_recycle, &spdsvc_buff_pool_recycle_key);
    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF, NULL, NULL, spdsvc_buff_release, &spdsvc_buff_release_key);

    /* Initialize the global state and mode to definite values. */
    spdsvc_g.mode  = SPDSVC_MODE_STANDARD;

    for (conn = SPDSVC_DEF_STD_CONN; conn < SPDSVC_MAX_CONN; conn++)
    {
        spdsvc_g.connctx[conn].state = SPDSVC_STATE_OFF;
        spdsvc_g.connctx[conn].u_connindex = SPDSVC_INVALID_CONN;
        spdsvc_g.connctx[conn].rx_max_pktlen = SPDSVC_TR471_DEF_L3_PACKET_LEN;
        spdsvc_procfs_set_conn_rx_max_pktlen(conn, SPDSVC_TR471_DEF_L3_PACKET_LEN);
    }

    for (conn = SPDSVC_DEF_STD_CONN; conn < SPDSVC_TOTAL_CONNS; conn++)
    {
        u_l_p = (spdsvc_u_l_map_t *)&spdsvc_g.u_l_map[conn];
        u_l_p->l_connindex = SPDSVC_INVALID_CONN;
    }

    spdsvc_procfs_construct();

    ret = spdsvc_buff_pool_construct();
    if(ret)
    {
        __logError("Cannot spdsvc_buff_pool_construct");

        return ret;
    }

    ret = spdsvc_cpu_construct(&thread_param_p);
    if (ret)
    {
        __logError("Cannot spdsvc_cpu_construct");

        return ret;
    }

    ret = spdsvc_timer_construct(thread_param_p);
    if (ret)
    {
        __logError("Cannot spdsvc_timer_construct");

        return ret;
    }

    ret = spdsvc_tr471_construct();
    if (ret)
    {
        __logError("Cannot spdsvc_tr471_construct");

        return ret;
    }

    ret = spdsvc_hw_construct();
    if (ret)
    {
        __logError("Cannot spdsvc_hw_construct");

        return ret;
    }

    ret = spdsvc_gpl_bind(spdsvc_ioctl_command);
    if (ret)
    {
        __logError("Cannot spdsvc_gpl_bind");

        return ret;
    }

    ret = bcm_license_check_msg(BP3_FEATURE_SPEED_SERVICE);
    if (ret > 0)
    {
        spdsvc_g.spdsvc_license_verified = 1;
    }

    /* Register hooks */
    bcmFun_reg(BCM_FUN_ID_SPDSVC_TRANSMIT, spdsvcHook_transmit);
    bcmFun_reg(BCM_FUN_ID_SPDSVC_RECEIVE, spdsvcHook_receive);

    __print("Speed Service Driver Initialized\n");

    return 0;
}

/*
 *------------------------------------------------------------------------------
 * Function Name: spdsvc_destruct
 * Description  : Function called when the module is unloaded.
 * Returns      : None.
 *------------------------------------------------------------------------------
 */
static void __exit spdsvc_destruct(void)
{
    /* Unregister hooks */
    bcmFun_dereg(BCM_FUN_ID_SPDSVC_TRANSMIT);
    bcmFun_dereg(BCM_FUN_ID_SPDSVC_RECEIVE);

    spdsvc_hw_destruct();

    spdsvc_timer_destruct();

    spdsvc_tr471_destruct();

    spdsvc_buff_pool_destruct();
}

module_init(spdsvc_construct);
module_exit(spdsvc_destruct);

MODULE_DESCRIPTION(SPDSVC_MODNAME);
MODULE_VERSION(SPDSVC_VERSION);
MODULE_LICENSE("Proprietary");
