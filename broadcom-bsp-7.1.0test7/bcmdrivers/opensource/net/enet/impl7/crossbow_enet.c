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
 *  Implementation of enetxapi and data structures for enet driver using Crossbow Queues
 */

#include <linux/nbuff.h>
#include <linux/kthread.h>
#include <linux/bcm_log.h>
#include <linux/bcm_skb_defines.h>
#include <linux/seq_file.h>

#include "enet.h"
#include "enet_types.h"

#include "crossbow_gpl.h"
#if !IS_ENABLED(CONFIG_BCM_ARCHER)
#include "crossbow_gpl_hooks.h"
#endif

#define CC_CROSSBOW_ENET_DEBUG

// FIXME: Which CPU ID?
#define CROSSBOW_ENET_RXQ_ISR_CPU_ID  0

// FIXME: Which CPU ID?
#define CROSSBOW_ENET_RCQ_ISR_CPU_ID  0

#define CROSSBOW_ENET_RECYCLE_BUDGET  256

#define CROSSBOW_ENET_NAPI_WEIGHT     32

extern int enetx_weight_budget;
extern int chan_thread_handler(void *data);

#if defined(CONFIG_BCM_CROSSBOW_TDMA_GSO) && defined(CONFIG_BCM_SW_GSO)
/* Software segmentation for GSO skbs the offload cannot express. The classic
 * entry point segments inline rather than through the GSO thread, keeping the
 * packet on the transmit path it is already on. Segments are emitted through
 * ___enet_xmit(), the same callback enet_xmit() passes when SW GSO owns the
 * port outright. */
extern int bcm_sw_gso_xmit_classic(struct sk_buff *skb, struct net_device *txdev,
                                   HardStartXmitFuncP xmit_fn);
extern netdev_tx_t ___enet_xmit(pNBuff_t pNBuff, struct net_device *dev);
#endif

static int crossbow_enet_recycle_thread(void *arg);

static int crossbow_enet_host_bind(void);

/**********************************************************************************
 *
 * enetxapi
 *
 **********************************************************************************/

#define CROSSBOW_ENET_RXQ_PRIO_HIGH  0
#define CROSSBOW_ENET_RXQ_PRIO_LOW   1

#define CROSSBOW_ENET_TX_LOCK()                           \
    spin_lock_bh(&crossbow_enet_g.tx_lock)

#define CROSSBOW_ENET_TX_UNLOCK()                         \
    spin_unlock_bh(&crossbow_enet_g.tx_lock)

#define CROSSBOW_ENET_FKB_FREE_LOCK()                            \
    spin_lock_bh(&crossbow_enet_g.fkb_free_lock)

#define CROSSBOW_ENET_FKB_FREE_UNLOCK()                          \
    spin_unlock_bh(&crossbow_enet_g.fkb_free_lock)

typedef struct {
    uint32_t rxq_reads[CROSSBOW_RXQ_MAX];
    uint32_t txq_writes;
    uint32_t txq_discards;
    uint32_t rcq_reads;
#if defined(CONFIG_BCM_CROSSBOW_TDMA_GSO)
    /* RCQ entries by type. The pnbuff/tdma_hdr/dummy split shows how many
     * completions each SG chain actually produces, which is what determines
     * whether ST=2'b11 suppression is taking effect. */
    uint32_t rcq_reads_pnbuff;
    uint32_t rcq_reads_tdma_hdr;
    uint32_t rcq_reads_dummy;
    /* GSO skbs the offload could not express, segmented in software instead,
     * and how many of those the software path also could not send. */
    uint32_t txq_sw_gso;
    uint32_t txq_sw_gso_fail;
#endif
} crossbow_enet_stats_t;

typedef struct {
    volatile unsigned long work_avail;
    wait_queue_head_t thread_wqh;
    struct task_struct *thread;
} crossbow_enet_recycle_t;

typedef struct {
    enetx_channel *chanp;
    spinlock_t tx_lock;
    spinlock_t fkb_free_lock;
    crossbow_enet_recycle_t recycle;
    crossbow_enet_stats_t stats;
} crossbow_enet_t;

static crossbow_enet_t crossbow_enet_g;

static bcm_recycle_key_t crossbow_enet_recycle_key = BCM_NULL_RECYCLE_KEY;
static void crossbow_enet_recycle_handler(pNBuff_t pNBuff, unsigned long context, uint32_t flags);

void enetxapi_queue_int_enable(enetx_channel *chan, int q_id)
{
    crossbow_gpl_rxq_intr_enable(chan->rx_q[q_id]);
}

void enetxapi_queue_int_disable(enetx_channel *chan, int q_id)
{
    crossbow_gpl_rxq_intr_disable(chan->rx_q[q_id]);

    crossbow_gpl_rxq_intr_clear(chan->rx_q[q_id]);
}

int enetxapi_queues_init(enetx_channel ** _chan)
{
    enetx_channel *chan;
    int ret;

    memset(&crossbow_enet_g, 0, sizeof(crossbow_enet_t));

    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF, NULL, NULL, crossbow_enet_recycle_handler, &crossbow_enet_recycle_key);

    ret = crossbow_enet_host_bind();
    if(ret)
    {
        return ret;
    }

    // Enet Channel
    chan = kzalloc(sizeof(enetx_channel), GFP_KERNEL);
    if(!chan)
    {
        return -1;
    }

    chan->rx_q_count = CROSSBOW_RXQ_MAX;
    chan->rx_q[0] = CROSSBOW_ENET_RXQ_PRIO_HIGH;
    chan->rx_q[1] = CROSSBOW_ENET_RXQ_PRIO_LOW;

    // FIXME: Is this a bug? (stack variable)
    *_chan = chan;

    init_waitqueue_head (&chan->rxq_wqh);
    chan->rx_thread = kthread_run(chan_thread_handler, chan, "bcmsw_rx");

    crossbow_enet_g.chanp = chan;

    // only 1 channel for now
    chan->next = NULL;

    enetx_weight_budget = CROSSBOW_ENET_NAPI_WEIGHT;

    // Tx and Recycle spinlocks
    spin_lock_init(&crossbow_enet_g.tx_lock);
    spin_lock_init(&crossbow_enet_g.fkb_free_lock);

    // Recycle Thread
    init_waitqueue_head(&crossbow_enet_g.recycle.thread_wqh);
    crossbow_enet_g.recycle.thread = kthread_create(crossbow_enet_recycle_thread,
                                                    NULL, "bcmsw_recycle");
    wake_up_process(crossbow_enet_g.recycle.thread);

    // Enable Recycle Queue Interrupts
    crossbow_gpl_rcq_intr_enable();

    return 0;
}


int enetxapi_queues_uninit(enetx_channel **_chan)
{
    enetx_channel * chan = *_chan;

    if(chan->next)
    {
        enet_err("only one channel is supported now\n");

        return -1;
    }

    if(chan->rx_thread)
    {
        kthread_stop (chan->rx_thread);

        chan->rx_thread = NULL;
    }

    return 0;
}

static inline void crossbow_enet_buf_free(void *pStart)
{
    CROSSBOW_ENET_FKB_FREE_LOCK();

    crossbow_gpl_rcq_buf_free(pStart);

    CROSSBOW_ENET_FKB_FREE_UNLOCK();
}

void enetxapi_pNBuff_recycle(pNBuff_t pNBuff, unsigned long context, uint32_t flags)
{
#if defined(CC_CROSSBOW_ENET_DEBUG)
    if(flags & SKB_RECYCLE)
    {
        bcm_print("\n\tERROR: enetxapi_pNBuff_recycle: SKB_RECYCLE flag is set\n\n");
    }
#endif

    if (unlikely(IS_SKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF))) {
        ETH_GBPM_TRACK_SKB(PNBUFF_2_SKBUFF(pNBuff), GBPM_VAL_RECYCLE, 0);
    } else {
        void *pStart;
        bcm_recycle_get_buf_info(pNBuff, flags, &pStart);
        ETH_GBPM_TRACK_BUF(pStart, GBPM_VAL_RECYCLE, 0);
    }

    crossbow_enet_recycle_handler(pNBuff, context, flags);
}

static void crossbow_enet_recycle_handler(pNBuff_t pNBuff, unsigned long context,
                                                 uint32_t flags)
{
    void *pStart;

    bcm_recycle_get_buf_info(pNBuff, flags, &pStart);

    if (unlikely(IS_SKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF)))
    {
        if(likely(flags & SKB_DATA_RECYCLE))
        {
            crossbow_enet_buf_free(pStart);
        }
#if defined(CC_CROSSBOW_ENET_DEBUG)
        else
        {
            bcm_print("%s: Error only DATA recycle is supported\n", __FUNCTION__);
        }
#endif
    }
    else
    {
        /* Transmit driver is expected to perform cache invalidations */
        crossbow_enet_buf_free(pStart);
    }
}

int enetxapi_rx_pkt(int q_id, FkBuff_t **fkb, enetx_rx_info_t *rx_info)
{
    crossbow_gpl_rxq_entry_t entry;
    int ret;

    ret = crossbow_gpl_rxq_read(q_id, &entry);
    if(likely(!ret))
    {
        *fkb = fkb_init(entry.pData, BCM_PKT_HEADROOM, entry.pData, entry.data_len);
        bcm_set_recycle_key(*fkb, crossbow_enet_recycle_key);
        (*fkb)->recycle_context = 0;
#if defined(CONFIG_BCM_CSO)
        (*fkb)->rx_csum_verified = entry.rx_csum_verified;
#endif
        rx_info->src_port = entry.ingress_port;
        rx_info->extra_skb_flags = 0;
        rx_info->data_offset = 0;
        rx_info->is_group_fwd_exception = entry.group_fwd_exception;

        crossbow_enet_g.stats.rxq_reads[q_id]++;
    }

    return ret;
}

int enetxapi_queue_need_reschedule (enetx_channel *chan, int q_id)
{
    return crossbow_gpl_rxq_not_empty(q_id);
}

static irqreturn_t crossbow_enet_rxq_isr(int irq, void *param)
{
    /* wake up enet rx thread */
    enetx_rx_isr(crossbow_enet_g.chanp);

    return IRQ_HANDLED;
}

void enetxapi_fkb_databuf_recycle(FkBuff_t *fkb)
{
    crossbow_enet_buf_free(BCM_PFKBUFF_TO_PSTART(fkb));
}


static inline int _cpu_queues_tx_send(int tx_type, dispatch_info_t *dispatch_info)
{
    crossbow_gpl_txq_entry_t entry;
    int ret;

    entry.pNBuff = dispatch_info->pNBuff;
    entry.egress_port = dispatch_info->port->n.blog_chnl;
    entry.egress_queue = dispatch_info->egress_queue;

    ret = crossbow_gpl_txq_write(&entry);

    if(likely(!ret))
    {
        crossbow_enet_g.stats.txq_writes++;
    }
    else
    {
        nbuff_free(dispatch_info->pNBuff);

        crossbow_enet_g.stats.txq_discards++;
    }

    return ret;
}

/* For transmitting dg (dying gasp) pkts we won't take any lock */
int cpu_queues_tx_send_dg(int tx_type, dispatch_info_t *dispatch_info);

int cpu_queues_tx_send_dg(int tx_type, dispatch_info_t *dispatch_info)
{
    return _cpu_queues_tx_send(tx_type, dispatch_info);
}

int cpu_queues_tx_send(int tx_type, dispatch_info_t *dispatch_info);

int cpu_queues_tx_send(int tx_type, dispatch_info_t *dispatch_info)
{
    int ret;

#if defined(CONFIG_BCM_CROSSBOW_TDMA_GSO)
    if (IS_SKBUFF_PTR(dispatch_info->pNBuff)) {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(dispatch_info->pNBuff);

        if (skb_is_gso(skb) || skb_is_nonlinear(skb) || skb->ip_summed == CHECKSUM_PARTIAL) {
            if (crossbow_enet_tdma_sg_supported()) {
                if (skb_is_gso(skb)) {
                    ret = crossbow_gpl_tdma_gso_xmit_skb(skb, dispatch_info->port->n.blog_chnl, dispatch_info->egress_queue);
                } else {
                    ret = crossbow_gpl_tdma_sg_csum_xmit_skb(skb, dispatch_info->port->n.blog_chnl, dispatch_info->egress_queue);
                }

                if (likely(!ret)) {
                    crossbow_enet_g.stats.txq_writes++;
                    return ret;
                }

                /*
                 * An error leaves the skb with us, untouched.
                 *
                 * -EOPNOTSUPP means a shape the offload cannot express - too
                 * many segments, headers too big, an unhandled gso_type - so
                 * software segmentation produces the same bytes. Other codes are
                 * a transient shortage or a malformed packet; neither improves.
                 *
                 * Only the GSO path returns -EOPNOTSUPP; skb_is_gso() keeps that
                 * true at runtime, since bcm_sw_gso() drops a non-GSO skb rather
                 * than sending it.
                 */
#if defined(CONFIG_BCM_SW_GSO)
                if (ret == -EOPNOTSUPP && skb_is_gso(skb)) {
                    crossbow_enet_g.stats.txq_sw_gso++;

                    ret = bcm_sw_gso_xmit_classic(skb, dispatch_info->port->dev,
                                                  (HardStartXmitFuncP)___enet_xmit);
                    if (ret) {
                        /* Counted separately because bcm_sw_gso enforces the same
                         * 64-segment ceiling as the offload: a too_many_segs
                         * packet is dropped here too, having consumed the skb. */
                        crossbow_enet_g.stats.txq_sw_gso_fail++;
                    }

                    return ret;
                }
#endif

                nbuff_free(dispatch_info->pNBuff);
                crossbow_enet_g.stats.txq_discards++;

                return ret;
            } else {
                /* Without SG stitching there is no way to split a GSO skb here,
                 * and linearizing one produces a single frame whose length does
                 * not fit the 14-bit descriptor field. SW GSO is meant to have
                 * consumed it upstream, so reaching this point means the feature
                 * advertisement and the TX path disagree. */
                if (unlikely(skb_is_gso(skb))) {
                    printk_ratelimited(KERN_ERR "crossbow_enet: GSO skb (len=%u gso_size=%u) "
                                       "on a port with no segmentation path\n",
                                       skb->len, skb_shinfo(skb)->gso_size);
                    nbuff_free(dispatch_info->pNBuff);
                    crossbow_enet_g.stats.txq_discards++;
                    return -EINVAL;
                }

                if (skb_linearize(skb)) {
                    nbuff_free(dispatch_info->pNBuff);
                    crossbow_enet_g.stats.txq_discards++;
                    return -ENOMEM;
                }
                if (skb->ip_summed == CHECKSUM_PARTIAL) {
                    if (skb_checksum_help(skb)) {
                        nbuff_free(dispatch_info->pNBuff);
                        crossbow_enet_g.stats.txq_discards++;
                        return -EINVAL;
                    }
                }
            }
        }
    }
#endif

    CROSSBOW_ENET_TX_LOCK();
    ret = _cpu_queues_tx_send(tx_type, dispatch_info);
    CROSSBOW_ENET_TX_UNLOCK();
    return ret;
}

static int crossbow_enet_recycle_thread(void *arg)
{
    crossbow_gpl_rcq_entry_t rcq_entry;
    int rcq_not_empty;
    int budget;

    bcm_print("Ethernet Recycle Thread Initialized\n");

    while(1)
    {
        wait_event_interruptible(crossbow_enet_g.recycle.thread_wqh,
                                 crossbow_enet_g.recycle.work_avail);
        if(kthread_should_stop())
        {
            printk(KERN_INFO "killing bcmsw_recycle\n");

            break;
        }

        CROSSBOW_ENET_TX_LOCK();

        budget = CROSSBOW_ENET_RECYCLE_BUDGET;

        while(likely(budget-- && !crossbow_gpl_rcq_read(&rcq_entry)))
        {
            if (likely(rcq_entry.type == CROSSBOW_RCQ_TYPE_PNBUFF)) {
                nbuff_free(rcq_entry.pNBuff);
#if defined(CONFIG_BCM_CROSSBOW_TDMA_GSO)
                crossbow_enet_g.stats.rcq_reads_pnbuff++;
#endif
            }
#if defined(CONFIG_BCM_CROSSBOW_TDMA_GSO)
            else if (rcq_entry.type == CROSSBOW_RCQ_TYPE_TDMA_HDR) {
                crossbow_gpl_tdma_gso_hdr_recycle(rcq_entry.tdma.ctx);

                /* Drop this segment's reference on the master; the skb is freed
                 * when the last outstanding chain completes. */
                if (rcq_entry.tdma.pNBuff) {
                    nbuff_free(rcq_entry.tdma.pNBuff);
                }

                crossbow_enet_g.stats.rcq_reads_tdma_hdr++;
            }
            else if (rcq_entry.type == CROSSBOW_RCQ_TYPE_DUMMY) {
                /* A non-EOP fragment completion, or a completion for the
                 * reserved buffer ID 0: nothing to release. */
                crossbow_enet_g.stats.rcq_reads_dummy++;
            }
#endif

            crossbow_enet_g.stats.rcq_reads++;
        }

        rcq_not_empty = crossbow_gpl_rcq_not_empty();

        CROSSBOW_ENET_TX_UNLOCK();

        if(rcq_not_empty)
        {
            schedule();
        }
        else
        {
            clear_bit(0, &crossbow_enet_g.recycle.work_avail);

            crossbow_gpl_rcq_intr_enable();
        }
    }

    return 0;
}

static irqreturn_t crossbow_enet_rcq_isr(int irq, void *param)
{
    crossbow_gpl_rcq_intr_disable();

    crossbow_gpl_rcq_intr_clear();

    set_bit(0, &crossbow_enet_g.recycle.work_avail);

    wake_up_interruptible(&crossbow_enet_g.recycle.thread_wqh);

    return IRQ_HANDLED;
}

static void crossbow_enet_stats_dump(struct seq_file *s)
{
    crossbow_gpl_enet_stats_t stats;
    crossbow_enet_stats_t snap;
    int i;

    crossbow_gpl_enet_stats_get(&stats);

    /* The recycle thread updates the rcq_reads* counters under tx_lock, so read
     * them under it. The whole struct is copied in the same critical section,
     * and printing happens from the copy so no seq_file output is done with the
     * lock held. */
    CROSSBOW_ENET_TX_LOCK();
    snap = crossbow_enet_g.stats;
    CROSSBOW_ENET_TX_UNLOCK();

    xbow_print(s, "ENET\n");

    for(i=0; i<CROSSBOW_RXQ_MAX; i++)
    {
        crossbow_gpl_rxq_stats_t *rxq_stats = &stats.rxq[i];

        xbow_print(s, "\tRXQ[%d]: Level %u/%u, Packets %u, Discards %u\n",
                   i, rxq_stats->level, rxq_stats->size,
                   snap.rxq_reads[i], rxq_stats->discards);
    }

    /* txq_writes counts dispatch calls, and one SG or GSO call places several
     * descriptors, so it is not comparable with the per-descriptor rcq_reads.
     * The in-flight figure derived from the buffer table is printed by
     * crossbow_txq_sg_stats_dump() instead. */
    xbow_print(s, "\tTXQ: Level %u/%u, Packets %u, Discards %u\n",
               stats.txq.level, stats.txq.size,
               snap.txq_writes,
               snap.txq_discards);

    xbow_print(s, "\tRCQ: Level %u/%u, Packets %u, Backpressure %u\n",
               stats.rcq.level, stats.rcq.size,
               snap.rcq_reads, stats.rcq.bp_count);

#if defined(CONFIG_BCM_CROSSBOW_TDMA_GSO)
    xbow_print(s, "\tRCQ by type: pNBuff %u, TDMA header %u, dummy %u\n",
               snap.rcq_reads_pnbuff,
               snap.rcq_reads_tdma_hdr,
               snap.rcq_reads_dummy);

    xbow_print(s, "\tGSO segmented in software: %u (failed %u)\n",
               snap.txq_sw_gso,
               snap.txq_sw_gso_fail);
#endif
}

#if defined(CONFIG_BCM_CROSSBOW_TDMA_GSO)
/*
 * Cached once rather than queried per packet, and reachable from enet.c which
 * does not include the crossbow headers.
 */
static int crossbow_enet_sg_supported_cached = -1;

int crossbow_enet_tdma_sg_supported(void)
{
    if (unlikely(crossbow_enet_sg_supported_cached < 0))
    {
        crossbow_enet_sg_supported_cached = crossbow_gpl_tdma_sg_supported();
    }

    return crossbow_enet_sg_supported_cached;
}
#endif

static void crossbow_enet_txq_lock(void)
{
    CROSSBOW_ENET_TX_LOCK();
}

static void crossbow_enet_txq_unlock(void)
{
    CROSSBOW_ENET_TX_UNLOCK();
}

static int crossbow_enet_host_bind(void)
{
    /* Zero-initialized: the crossbow side copies named fields out of this struct
     * and tests some of them for presence, so an unset hook must read as NULL. */
#if IS_ENABLED(CONFIG_BCM_ARCHER)
    crossbow_enet_hooks_t hooks = { };
#else
    crossbow_gpl_enet_hooks_t hooks = { };
#endif
    int rc;

    hooks.rxq_isr = crossbow_enet_rxq_isr;
    hooks.rxq_isr_cpu_id = CROSSBOW_ENET_RXQ_ISR_CPU_ID;
    hooks.rcq_isr = crossbow_enet_rcq_isr;
    hooks.rcq_isr_cpu_id = CROSSBOW_ENET_RCQ_ISR_CPU_ID;
    hooks.stats_dump = crossbow_enet_stats_dump;
    hooks.txq_lock = crossbow_enet_txq_lock;
    hooks.txq_unlock = crossbow_enet_txq_unlock;

    rc = crossbow_gpl_enet_bind(&hooks);
    if(rc)
    {
        enet_err("Could not bind to Archer\n");
    }

    return rc;
}

int enetxapi_rx_pkt_dump_on_demux_err(enetx_rx_info_t *rx_info)
{
    return 1;
}
