/*
  <:copyright-BRCM:2026:proprietary:standard

  Copyright (c) 2026 Broadcom 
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
* File Name  : archer_gdx.c
*
* Description: Archer GDX Rx Interface
*
*              Accelerator side of the GDX (Generic Device Acceleration)
*              binding for SoCs running the Archer datapath rather than the
*              Crossbow Full Offload datapath (e.g. 6764). It implements the
*              same BCM_FUN_ID_HWACC_GDX_BIND/UNBIND contract as
*              crossbow/crossbow_gdx.c, but injects packets through an Archer
*              socket (archer_socket.c) instead of a Crossbow FWQ socket.
*
*              Scope is the GDX Rx path only, i.e. packets received on a GDX
*              Generic Device:
*
*                1. The GDX driver calls gdx_acc_send_pkt with the received
*                   SKB. It is queued and the Archer socket task is scheduled.
*                2. The task runs the packet through the SysPort classifier.
*                3. Flow hit  -> Archer forwards it out an ordinary egress port
*                   and calls back into free_skb_and_data to release the SKB.
*                4. Flow miss -> the packet is looped back to Linux through
*                   gdx_miss_pkt_handler_cb.
*
*              GDX Tx (accelerated flows egressing to a Generic Device) is NOT
*              supported: a Generic Device has no Archer egress port, so
*              archer_ucast.c rejects those flows and they stay in software.
*              Correspondingly, the GDX-side Archer backend
*              (bcmdrivers/broadcom/net/gdx/impl1/gdx_archer.h) never
*              publishes gdx_hit_pkt_handler_cb / gdx_fwd_pkt_* at bind time.
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/spinlock.h>
#include <linux/nbuff.h>
#include <linux/bcm_log.h>
#include <linux/blog.h>
#include <linux/gbpm.h>

#include "bpm.h"
#include "bcm_pkt_lengths.h"

#include "sysport_rsb.h"
#include "sysport_classifier.h"

#include "archer.h"
#include "archer_driver.h"
#include "archer_socket.h"
#include "archer_gdx.h"
#include "bcm_async_queue.h"

#define ARCHER_GDX_STATS_UPDATE(_counter)  ((_counter)++)

#define ARCHER_GDX_SOCKET_TX_QUEUE_SIZE    2048

typedef struct {
    struct sk_buff *skb_p;
} archer_gdx_socket_tx_queue_t;

typedef struct {
    archer_socket_index_t socket_index;
    int socket_allocated;

    spinlock_t tx_lock;
    bcm_async_queue_t tx_queue;

    /* Loopback handler published by the GDX driver at bind time. The
       gdx_fwd_pkt_* / gdx_hit_pkt_handler_cb callbacks are deliberately not
       stored: they belong to the GDX Tx path, which Archer does not support. */
    int (*miss_handler)(void *arg_p);

    /* Stats */
    uint32_t gdx_rx_cnt;
    uint32_t gdx_miss_cnt;
    uint32_t gdx_disc_cnt;
} archer_gdx_t;

static archer_gdx_t archer_gdx_g;

/*******************************************************************
 *
 * Buffer Management
 *
 *******************************************************************/

/* Same as archer_wlan_data_buffer_free() */
static inline void archer_gdx_data_buffer_free(void *data_p)
{
#if !defined(CONFIG_BCM_GLB_COHERENCY)
    cache_invalidate_len(data_p, archer_packet_length_max_g);
#endif
#if (defined(CONFIG_BCM_BPM) || defined(CONFIG_BCM_BPM_MODULE))
    /* BPM expects data buffer ptr offseted by FkBuff_t, archer_packet_headroom_g */
    gbpm_free_buf(data_p);
#else
    {
        void *pfkb = PDATA_TO_PFKBUFF(data_p, archer_packet_headroom_g);
        /* Get pStart from data_p which points start of packet payload */
        kfree((void *)BCM_PFKBUFF_TO_PSTART(pfkb));
    }
#endif
}

/*
 *------------------------------------------------------------------------------
 * Function   : archer_gdx_socket_free_skb_and_data
 * Description: Published to the Archer socket as free_skb_and_data. Called once
 *              Archer is done with an injected SKB, i.e. after the packet has
 *              been forwarded out of an Archer egress port on a flow hit.
 *------------------------------------------------------------------------------
 */
static void archer_gdx_socket_free_skb_and_data(void *skb_p)
{
    FkBuff_t *fkb_p = (FkBuff_t *)&((struct sk_buff *)skb_p)->fkbInSkb;

    fkb_p->flags = 0;

#if defined(CONFIG_BCM_GLB_COHERENCY)
    nbuff_free(SKBUFF_2_PNBUFF(skb_p));
#else
    nbuff_flushfree(SKBUFF_2_PNBUFF(skb_p));
#endif
}

/*******************************************************************
 *
 * Socket Tx Queue: Host -> Archer
 *
 *******************************************************************/

static int archer_gdx_socket_tx_queue_read(void **skb_pp, int *ingress_port_p)
{
    if(bcm_async_queue_not_empty(&archer_gdx_g.tx_queue))
    {
        archer_gdx_socket_tx_queue_t *entry_p = (archer_gdx_socket_tx_queue_t *)
            bcm_async_queue_entry_read(&archer_gdx_g.tx_queue);

        *skb_pp = READ_ONCE(entry_p->skb_p);
        *ingress_port_p = ARCHER_GDX_INGRESS_PORT;

        bcm_async_queue_entry_dequeue(&archer_gdx_g.tx_queue);

        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.tx_queue.stats.reads);

        return 0;
    }

    return -1;
}

static int archer_gdx_socket_tx_queue_not_empty(void)
{
    return bcm_async_queue_not_empty(&archer_gdx_g.tx_queue);
}

static void archer_gdx_socket_tx_queue_flush(void)
{
    spin_lock_bh(&archer_gdx_g.tx_lock);

    while(bcm_async_queue_not_empty(&archer_gdx_g.tx_queue))
    {
        archer_gdx_socket_tx_queue_t *entry_p = (archer_gdx_socket_tx_queue_t *)
            bcm_async_queue_entry_read(&archer_gdx_g.tx_queue);
        struct sk_buff *skb_p = READ_ONCE(entry_p->skb_p);

        bcm_async_queue_entry_dequeue(&archer_gdx_g.tx_queue);

        archer_gdx_socket_free_skb_and_data(skb_p);

        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.gdx_disc_cnt);
    }

    spin_unlock_bh(&archer_gdx_g.tx_lock);
}

/*
 *------------------------------------------------------------------------------
 * Function   : archer_gdx_rx_send_hook
 * Description: Published to the GDX driver as gdx_acc_send_pkt. Queues an SKB
 *              coming from Linux for classification by the Archer datapath.
 *              Ownership of the SKB is always taken, so 0 is returned even
 *              when the packet is discarded (matches crossbow_gdx.c).
 *------------------------------------------------------------------------------
 */
static int archer_gdx_rx_send_hook(void *void_p)
{
    pNBuff_t pNBuff = (pNBuff_t)void_p;
    struct sk_buff *skb_p;

    if(unlikely(!pNBuff))
    {
        return -1;
    }

    /* The GDX driver only ever sends SKBs (see _gdx_hwacc_crossbow_tx) */
    if(unlikely(!IS_SKBUFF_PTR(pNBuff)))
    {
        __logError("Unexpected FKB from GDX");

        nbuff_free(pNBuff);

        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.gdx_disc_cnt);

        return 0;
    }

    skb_p = PNBUFF_2_SKBUFF(pNBuff);

    /* archer_driver_skb_params() walks the SKB chain through skb->prev.
       GDX submits one SKB at a time, so terminate the chain explicitly. */
    skb_p->prev = NULL;

    spin_lock_bh(&archer_gdx_g.tx_lock);

    if(likely(bcm_async_queue_not_full(&archer_gdx_g.tx_queue)))
    {
        archer_gdx_socket_tx_queue_t *entry_p = (archer_gdx_socket_tx_queue_t *)
            bcm_async_queue_entry_write(&archer_gdx_g.tx_queue);

        WRITE_ONCE(entry_p->skb_p, skb_p);

        bcm_async_queue_entry_enqueue(&archer_gdx_g.tx_queue);

        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.tx_queue.stats.writes);
        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.gdx_rx_cnt);
    }
    else
    {
        spin_unlock_bh(&archer_gdx_g.tx_lock);

        archer_gdx_socket_free_skb_and_data(skb_p);

        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.tx_queue.stats.discards);
        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.gdx_disc_cnt);

        return 0;
    }

    spin_unlock_bh(&archer_gdx_g.tx_lock);

    archer_socket_run(archer_gdx_g.socket_index);

    return 0;
}

/*******************************************************************
 *
 * Socket Miss: Archer -> Host
 *
 *******************************************************************/

/*
 *------------------------------------------------------------------------------
 * Function   : archer_gdx_socket_miss_write
 * Description: Called by the Archer socket task for packets that did not match
 *              an accelerated flow. The GDX miss handler expects an SKB and
 *              takes ownership of it.
 *------------------------------------------------------------------------------
 */
static void archer_gdx_socket_miss_write(pNBuff_t pNBuff, int ingress_port, void *rx_skb_p)
{
    if(unlikely(IS_FKBUFF_PTR(pNBuff)))
    {
        /* Only reachable through the multicast forward-and-trap path, which
           is not supported by the Archer GDX ingress. */
        FkBuff_t *fkb_p = PNBUFF_2_FKBUFF(pNBuff);

        archer_gdx_data_buffer_free(PFKBUFF_TO_PDATA(fkb_p, archer_packet_headroom_g));

        ARCHER_GDX_STATS_UPDATE(archer_gdx_g.gdx_disc_cnt);

        return;
    }

    if(likely(archer_gdx_g.miss_handler))
    {
        archer_gdx_g.miss_handler(pNBuff);
    }
    else
    {
        archer_gdx_socket_free_skb_and_data(PNBUFF_2_SKBUFF(pNBuff));
    }

    ARCHER_GDX_STATS_UPDATE(archer_gdx_g.gdx_miss_cnt);
}

/*******************************************************************
 *
 * Archer <--> GDX Statistics
 *
 *******************************************************************/

void archer_gdx_stats(void)
{
    bcm_print("GDX\n");
    bcm_print("\tRx Packets %u, Loopback Packets %u, Discards %u\n",
              archer_gdx_g.gdx_rx_cnt, archer_gdx_g.gdx_miss_cnt,
              archer_gdx_g.gdx_disc_cnt);
    bcm_print("\tTx Queue: writes %u, reads %u, discards %u\n",
              archer_gdx_g.tx_queue.stats.writes,
              archer_gdx_g.tx_queue.stats.reads,
              archer_gdx_g.tx_queue.stats.discards);
}

/*******************************************************************
 *
 * Bind / Unbind
 *
 *******************************************************************/

static int archer_gdx_bind_hook(void *void_p)
{
    gdx_acc_bind_arg_t *bind_argp = (gdx_acc_bind_arg_t *)void_p;
    archer_socket_args_t args;
    int ret;

    if(!bind_argp)
    {
        __logError("Invalid bind argument (NULL)");
        return -1;
    }

    if(bind_argp->initialized || archer_gdx_g.socket_allocated)
    {
        __logError("Archer GDX binding already done");
        return -1;
    }

    /* Only the miss (loopback) handler is required. gdx_hit_pkt_handler_cb and
       the gdx_fwd_pkt_* brackets drive the GDX Tx path, which Archer does not
       support (archer_ucast.c rejects flows that egress to a Generic Device);
       gdx_archer.h never sets them, so they arrive NULL here. */
    if(!bind_argp->gdx_miss_pkt_handler_cb)
    {
        __logError("Invalid Miss packet handler (NULL)");
        return -1;
    }

    memset(&args, 0, sizeof(archer_socket_args_t));

    args.tx_queue_read = archer_gdx_socket_tx_queue_read;
    args.tx_queue_not_empty = archer_gdx_socket_tx_queue_not_empty;
    args.free_skb_and_data = archer_gdx_socket_free_skb_and_data;
    args.miss_write = archer_gdx_socket_miss_write;
    args.ingress_phy = SYSPORT_RSB_PHY_GDX;

    ret = archer_socket_alloc(&args, &archer_gdx_g.socket_index);
    if(ret)
    {
        __logError("Could not archer_socket_alloc");
        return ret;
    }

    archer_gdx_g.miss_handler = bind_argp->gdx_miss_pkt_handler_cb;
    archer_gdx_g.socket_allocated = 1;

    bind_argp->gdx_acc_send_pkt = archer_gdx_rx_send_hook;
    bind_argp->initialized = 1;

    bcm_print("Archer GDX binding done\n");

    return 0;
}

static int archer_gdx_unbind_hook(void *void_p)
{
    gdx_acc_bind_arg_t *bind_argp = (gdx_acc_bind_arg_t *)void_p;
    int ret;

    if(!bind_argp)
    {
        __logError("Invalid bind argument (NULL)");
        return -1;
    }

    /* The GDX driver passes an uninitialized bind_arg to unbind and copies
       gdx_acc_send_pkt back out unconditionally (_gdx_hwacc_crossbow_uninit),
       so these must be cleared before any early return. */
    bind_argp->gdx_acc_send_pkt = NULL;
    bind_argp->initialized = 0;

    if(!archer_gdx_g.socket_allocated)
    {
        __logError("Archer GDX is not bound");
        return -1;
    }

    /* Stop the loopback handler before releasing the socket so that any
       in-flight packet is dropped rather than handed to a stale callback. */
    archer_gdx_g.miss_handler = NULL;

    ret = archer_socket_free(archer_gdx_g.socket_index);
    if(ret)
    {
        __logError("Could not archer_socket_free");
        return ret;
    }

    archer_gdx_g.socket_allocated = 0;

    /* archer_socket_free() drops the task, so nothing will drain the Tx queue
       any more. Release whatever is still queued. */
    archer_gdx_socket_tx_queue_flush();

    bcm_print("Archer GDX unbinding done\n");

    return 0;
}

/*******************************************************************
 *
 * Initialization
 *
 *******************************************************************/

int archer_gdx_construct(void)
{
    int entry_size = ((sizeof(archer_gdx_socket_tx_queue_t) + 3) & ~3); // 32-bit aligned
    int ret;

    memset(&archer_gdx_g, 0, sizeof(archer_gdx_t));

    spin_lock_init(&archer_gdx_g.tx_lock);

    ret = bcm_async_queue_init(&archer_gdx_g.tx_queue,
                               ARCHER_GDX_SOCKET_TX_QUEUE_SIZE, entry_size);
    if(ret)
    {
        __logError("Could not bcm_async_queue_init");

        return -1;
    }

    bcmFun_reg(BCM_FUN_ID_HWACC_GDX_BIND, archer_gdx_bind_hook);
    bcmFun_reg(BCM_FUN_ID_HWACC_GDX_UNBIND, archer_gdx_unbind_hook);

    bcm_print("Archer GDX Interface Initialized\n");

    return 0;
}
