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
* File Name  : crossbow_socket.c
*
* Description: Crossbow Socket Layer Implementation
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/kthread.h>
#include <linux/bcm_log.h>
#include <linux/seq_file.h>
#include <linux/proc_fs.h>
#include <linux/version.h>

#include "crossbow_driver.h"
#include "blog_net.h"
#include "crossbow_rsb.h"
#include "crossbow_classifier.h"

#include "crossbow_socket.h"
#include "bcm_prefetch.h"
#include "bcm_pktfwd.h"

#include "mpm.h"

#define CROSSBOW_SOCKET_MPM_FREE_RING_SIZE_LOG2  6

#define CROSSBOW_SOCKET_BUDGET_FWQ  64
#define CROSSBOW_SOCKET_BUDGET_STQ  128
/* Make sure we have room for at least 2 AMPDU worth of packets
 * With BA256 and 8-in-1 AMSDU , one AMPDU can accommodate 2K packets
 */
#define CROSSBOW_SOCKET_RXQ_MAX_PKTS    8192

/* Forward declarations for proc interface functions */
static int socket_budget_proc_init(void);
static void socket_budget_proc_exit(void);
static int socket_rxq_proc_init(void);
static void socket_rxq_proc_exit(void);

#define CROSSBOW_SOCKET_LOCK(_user_p)           \
    spin_lock_bh(&(_user_p)->lock)

#define CROSSBOW_SOCKET_UNLOCK(_user_p)         \
    spin_unlock_bh(&(_user_p)->lock)

#define CROSSBOW_SOCKET_RXQ_LOCK(_user_p)               \
    spin_lock_bh(&(_user_p)->rxq_lock)

#define CROSSBOW_SOCKET_RXQ_UNLOCK(_user_p)             \
    spin_unlock_bh(&(_user_p)->rxq_lock)

#define CROSSBOW_SOCKET_RECYCLE_LOCK()                            \
    spin_lock_bh(&crossbow_socket_g.recycle_lock)

#define CROSSBOW_SOCKET_RECYCLE_UNLOCK()                          \
    spin_unlock_bh(&crossbow_socket_g.recycle_lock)

const char *crossbow_socket_id_name[CROSSBOW_SOCKET_MAX] =
{ [0] = "WLAN_0",
  [1] = "WLAN_1",
  [2] = "WLAN_2",
  [3] = "GDX",
  [4] = "CRYPTO",
  [5] = "TELEMETRY",
  [6] = "UNASSIGNED",
  [7] = "UNASSIGNED",
  [8] = "UNASSIGNED",
  [9] = "UNASSIGNED",
  [10] = "UNASSIGNED",
  [11] = "UNASSIGNED",
  [12] = "DOX_0",
  [13] = "DOX_1",
  [14] = "DOX_2" };

static const char *crossbow_socket_id_name_low[CROSSBOW_SOCKET_MAX] =
{ [0] = "wlan_0",
  [1] = "wlan_1",
  [2] = "wlan_2",
  [3] = "gdx",
  [4] = "crypto",
  [5] = "telemetry",
  [6] = "unassigned",
  [7] = "unassigned",
  [8] = "unassigned",
  [9] = "unassigned",
  [10] = "unassigned",
  [11] = "unassigned",
  [12] = "dox_0",
  [13] = "dox_1",
  [14] = "dox_2" };

#if defined(CC_CROSSBOW_SOCKET_BPM_FREE)

#include <linux/gbpm.h>
#include "bpm.h"

#define CROSSBOW_SOCKET_BPM_FREE_MAX  42

typedef struct {
    struct sk_buff *head_p;
    struct sk_buff *tail_p;
    int length;
} crossbow_socket_bpm_skb_free_list_t;

#endif /* CC_CROSSBOW_SOCKET_BPM_FREE */

typedef enum {
    CROSSBOW_SOCKET_THREAD_STQ = 0,
    CROSSBOW_SOCKET_THREAD_FWQ,
    CROSSBOW_SOCKET_THREAD_MAX
} crossbow_socket_user_thread_type_t;

typedef struct {
    uint32_t fwq_reads;
    uint32_t acq_writes;
    uint32_t acq_discards;
    uint32_t acq_write_fails;
    uint32_t stq_reads;
    uint32_t spc_head;
    uint32_t spc_frags;
} crossbow_socket_user_stats_t;

typedef struct {
    volatile unsigned long work_avail;
    wait_queue_head_t thread_wqh;
    struct task_struct *thread;
} crossbow_socket_user_thread_t;

/*
 * Per-socket buffer table.
 *
 * crossbow_socket_user_t is shared by sockets of every kind, but different
 * kinds need different entry types in their buffer table (pNBuff_t today;
 * GDX / GSO descriptors planned). Rather than maintain a separate user
 * struct per kind, we hold a union of all supported typed tables here.
 *
 * Each DEFINE_BUFFER_TABLE_TYPE[_PTR] instantiation produces a header
 * struct of the same fixed shape -- index pool + a pointer to a heap-
 * allocated entry array + counters -- so the union size is independent of
 * the entry types it covers. The large per-entry storage lives behind
 * mem_p, allocated by _construct() to the size of the kind actually in
 * use.
 *
 * Each socket uses exactly one arm. The arm is determined statically by
 * the socket-handling code path (e.g. nbuff handlers touch .nbuff, GSO
 * handlers will touch .gso); there is no per-call runtime dispatch on the
 * hot path. Wrong-arm access at a call site is a compile error.
 *
 * To add a new kind (e.g. GSO):
 *   1. Define the entry type:
 *        typedef struct { ... } crossbow_gso_entry_t;
 *   2. Instantiate the table family at file scope in crossbow_lib.h
 *      (next to the existing DEFINE_BUFFER_TABLE_TYPE_PTR(nbuff, ...)):
 *        DEFINE_BUFFER_TABLE_TYPE(gso, crossbow_gso_entry_t);
 *   3. Add an arm to this union:
 *        crossbow_lib_buffer_table_gso_t gso;
 *   4. In the GSO-specific socket handlers, call the typed accessors
 *      directly on the .gso arm:
 *        crossbow_lib_buffer_table_gso_try_write(&user_p->buffer_table.gso,
 *                                                e_in, &idx);
 *        e_out = crossbow_lib_buffer_table_gso_read (&user_p->buffer_table.gso,
 *                                                    idx);
 */
typedef union {
    crossbow_lib_buffer_table_nbuff_t nbuff;
    /* Add additional arms here when new kinds land, e.g.:
     *   crossbow_lib_buffer_table_gdx_t gdx;
     *   crossbow_lib_buffer_table_gso_t gso;
     */
} crossbow_socket_buffer_table_t;

typedef struct crossbow_socket_user {
    crossbow_socket_user_thread_t thread[CROSSBOW_SOCKET_THREAD_MAX];
    crossbow_socket_buffer_table_t buffer_table;
    crossbow_socket_user_stats_t stats;
    crossbow_socket_id_t socket_id;
    spinlock_t lock;
    socket_miss_packet_handler_t miss_packet_handler;
    socket_miss_done_handler_t miss_done_handler;
    socket_forward_prep_handler_t forward_prep_handler;
    socket_forward_packet_handler_t forward_packet_handler;
    socket_forward_done_handler_t forward_done_handler;
    void *forward_arg_p;
    crossbow_fwq_packet_type_t forward_type;
#if defined(CC_CROSSBOW_SOCKET_BPM_FREE)
    void (* stq_free)(struct crossbow_socket_user *user_p, pNBuff_t pNBuff);
    crossbow_socket_bpm_skb_free_list_t bpm_skb_free_list;
#if IS_ENABLED(CONFIG_BCM_SPC_RX) || defined(BCM_WKB)
    void *bpm_fkb_free_arr[CROSSBOW_SOCKET_BPM_FREE_MAX];
    uint32_t bpm_fkb_free_arr_cnt;
#endif /* CONFIG_BCM_SPC_RX || BCM_WKB */
#endif /* CC_CROSSBOW_SOCKET_BPM_FREE */
    crossbow_socket_pktlist_t  rxq_pktlist;
    spinlock_t rxq_lock;
    uint32_t rxq_max_pkts;
    uint32_t rxq_intransit_cnt;
    uint32_t rxq_budget;
    uint32_t stq_budget;
    uint32_t fwq_budget;
} crossbow_socket_user_t;

#if defined(CC_CROSSBOW_SOCKET_SHINFO_RESET)
typedef struct {
    struct skb_shared_info skb_shinfo;
    int size;
    int offset;
} crossbow_socket_skb_shinfo_t;
#endif

typedef struct {
    crossbow_socket_user_t user[CROSSBOW_SOCKET_ID_MAX];
    mpm_ring_index_t free_ring_index;
    spinlock_t recycle_lock;
#if defined(CC_CROSSBOW_SOCKET_SHINFO_RESET)
    crossbow_socket_skb_shinfo_t skb_shinfo;
#endif
} crossbow_socket_t;

bcm_recycle_key_t crossbow_socket_recycle_key;
void *crossbow_socket_recycle_key_ptr = &crossbow_socket_recycle_key;

static crossbow_socket_t crossbow_socket_g;

void crossbow_socket_stq_schedule(int socket_id);

#define CROSSBOW_SOCKET_BUFFER_TABLE_SIZE_LOG2  15

static void crossbow_socket_miss_packet_handler_default(crossbow_socket_id_t socket_id,
                                                        pNBuff_t pNBuff)
{
    nbuff_free(pNBuff);
}

static void crossbow_socket_miss_done_handler_default(crossbow_socket_id_t socket_id)
{
}

static void crossbow_socket_forward_packet_handler_default(void *forward_arg_p,
                                                           crossbow_fwq_packet_t *packet_p)
{
    pNBuff_t pNBuff;
    uint32_t user_value;

    crossbow_socket_packet_to_nbuff(packet_p, &pNBuff, &user_value);

    nbuff_free(pNBuff);
}

static void crossbow_socket_forward_prep_handler_default(void *forward_arg_p)
{
}

static void crossbow_socket_forward_done_handler_default(void *forward_arg_p, int pkt_cnt)
{
}

pNBuff_t crossbow_socket_receive_nbuff(crossbow_socket_id_t socket_id,
                                       crossbow_lib_buffer_index_t buffer_index)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];
    pNBuff_t pNBuff;

    CROSSBOW_SOCKET_LOCK(user_p);

    pNBuff = crossbow_lib_buffer_table_nbuff_read(&user_p->buffer_table.nbuff,
                                                  buffer_index);

    CROSSBOW_SOCKET_UNLOCK(user_p);

    return pNBuff;
}

void crossbow_socket_receive_lock(crossbow_socket_id_t socket_id)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];

    CROSSBOW_SOCKET_LOCK(user_p);
}

void crossbow_socket_receive_unlock(crossbow_socket_id_t socket_id)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];

    CROSSBOW_SOCKET_UNLOCK(user_p);
}

/* Tranfer the packets from producer (WLAN) to CROSSBOW RxQ list and
 * schedule the STQ thread to forward packets to HW queues
 */
int crossbow_socket_receive_enqueue(crossbow_socket_id_t socket_id,
                                    crossbow_socket_pktlist_t *pktlist_p)
{
    crossbow_socket_user_t      *user_p = &crossbow_socket_g.user[socket_id];
    crossbow_socket_pktlist_t   *rxq_pktlist = &user_p->rxq_pktlist;
    int ret;

    CROSSBOW_SOCKET_RXQ_LOCK(user_p);

    /* Sum of packets in RXQ, In-transit and new request should not exceed max limit */
    if ((rxq_pktlist->len + user_p->rxq_intransit_cnt + pktlist_p->len) <=
        user_p->rxq_max_pkts)
    {
        /* Append new list to the RXQ pktlist */
        if (rxq_pktlist->len)
        {
#if defined(BCM_WKB)
            if (IS_WKBUFF_PTR(pktlist_p->head))
            {
                wkb_set_link(PNBUFF_2_WKBUFF(rxq_pktlist->tail),
                    pktlist_p->head);
            } else
#endif /* BCM_WKB */
            {
                PNBUFF_2_SKBUFF(rxq_pktlist->tail)->prev = pktlist_p->head;
            }
        }
        else
        {
            rxq_pktlist->head = pktlist_p->head;
        }

        rxq_pktlist->tail    = pktlist_p->tail;
        rxq_pktlist->len     += pktlist_p->len;

        ret = 0;
    }
    else
    {
        /* If there is no room for new pkts then caller will own the pktlist */
        ret = -1;
    }

    CROSSBOW_SOCKET_RXQ_UNLOCK(user_p);

    crossbow_socket_stq_schedule(socket_id);

    return ret;
}

int __crossbow_socket_receive(crossbow_socket_id_t socket_id, pNBuff_t pNBuff,
                              uint32_t *user_value_p)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];

    if(crossbow_acq_not_full(socket_id))
    {
        crossbow_lib_buffer_index_t buffer_index;
        int ret;

        ret = crossbow_lib_buffer_table_nbuff_try_write(
                  &user_p->buffer_table.nbuff, pNBuff, &buffer_index);
        if(likely(!ret))
        {
            crossbow_acq_write(socket_id, pNBuff, buffer_index, user_value_p);

            user_p->stats.acq_writes++;

            return 0;
        }
        else 
        {
            user_p->stats.acq_write_fails++;

            return -1;
        }
    }

    user_p->stats.acq_discards++;

    return -1;
}

int crossbow_socket_receive_prepare(crossbow_socket_id_t socket_id, pNBuff_t pNBuff,
                                    crossbow_lib_buffer_index_t *buffer_index_p)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];

    if(crossbow_acq_not_full(socket_id))
    {
        int ret;

        ret = crossbow_lib_buffer_table_nbuff_try_write(
                  &user_p->buffer_table.nbuff, pNBuff, buffer_index_p);
        if(likely(!ret))
        {
            user_p->stats.acq_writes++;

            return 0;
        }
        else 
        {
            user_p->stats.acq_write_fails++;

            return -1;
        }
    }

    user_p->stats.acq_discards++;

    return -1;
}

#if IS_ENABLED(CONFIG_BCM_SPC_RX)
/* With SPC_RX, shinfo frags will contain databuffers, not skb or fkb.
 * But today crossbow accepts either skb or fkb. So converting those
 * databuffers to fkb before giving it to crossbow.
 */
static void *
crossbow_socket_attach_fkb(void *data, uint32_t offset, uint32_t len)
{
    FkBuff_t *fkb;

    fkb = fkb_init(data, offset, data, len);
    BCM_ASSERT(fkb);

    bcm_set_recycle_key(fkb, g_gbpm_recycle_pNBuff_key);

    return FKBUFF_2_PNBUFF(fkb);
} /* crossbow_socket_attach_fkb */
#endif /* CONFIG_BCM_SPC_RX */

#if defined(BCM_WKB)
/* Translate WKB and its fragments to FKBs and handoff them to ACQ */
static int
crossbow_socket_receive_wkb(crossbow_socket_user_t *user_p, wkbuff_t *wkb)
{
    pNBuff_t    pNBuff;
    pNBuff_t    pNBuff_link;
    int         pktcnt = 0;

    WKB_PTRACE("WKB " WKB_ADDR_FMT " data " WKB_ADDR_FMT " len %d prio %d wl %x\n"
        "\tfrag: num %d flags %x tot_len %d\n",
        WKB_ADDR_VAL(wkb), WKB_ADDR_VAL(wkb_data(wkb)), wkb_len(wkb),
        wkb_prio(wkb), wkb->wl.u32, wkb->frag_num, wkb->frag_flags,
        wkb->frag_totlen);

    /**
     * CROSSBOW HW doesn't support WKBs yet so translate WKB fragments
     * to FKBs and handoff FKBs to ACQ
     */
    pNBuff = nbuff_xlate_to_fkb(WKBUFF_2_PNBUFF(wkb));

    /* Handoff FKBs to ACQ */
    while (pNBuff)
    {
        pNBuff_link = PKTLIST_PKT_SLL(pNBuff, FKBUFF_PTR);
        PKTLIST_PKT_SET_SLL(pNBuff, NULL, FKBUFF_PTR);

        if (unlikely(crossbow_socket_receive(user_p->socket_id, pNBuff)))
        {
            nbuff_free(pNBuff);
        }

        pktcnt++;

        pNBuff = pNBuff_link;
    }

    user_p->stats.spc_head++;
    user_p->stats.spc_frags += (pktcnt - 1);

    return pktcnt;
} /* crossbow_socket_receive_wkb() */
#endif /* BCM_WKB */

/* Dispatch packets pending in RXQ to CROSS HW */
static int crossbow_socket_rxq_process(crossbow_socket_id_t socket_id)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];
    crossbow_socket_pktlist_t *rxq_pktlist = &user_p->rxq_pktlist;
    crossbow_socket_pktlist_t transit_pktlist;
    struct sk_buff *skb;
    pNBuff_t pNBuff;
    int     budget;
    int     rxq_schedule = 0;

    if (rxq_pktlist->len == 0)
    {
        return rxq_schedule;
    }

    /* Move all packets from RXQ pktlist to a temporary in-transit list
     * and release the RXQ LOCK
     */
    CROSSBOW_SOCKET_RXQ_LOCK(user_p);

    *(&transit_pktlist) = *rxq_pktlist;

    user_p->rxq_intransit_cnt = rxq_pktlist->len;
    rxq_pktlist->head   = NULL;
    rxq_pktlist->tail   = NULL;
    rxq_pktlist->len    = 0;

    CROSSBOW_SOCKET_RXQ_UNLOCK(user_p);

    budget = user_p->rxq_budget;

#if defined(BCM_WKB)
    WKB_TRACE("Transit pktlist len %d budget %d\n", transit_pktlist.len, budget);
#endif /* BCM_WKB */

    /* Forward packets from in-transit list (bounded) to CROSSBOW HW */
    CROSSBOW_SOCKET_LOCK(user_p);

    while(likely(budget > 0))
    {
        if (transit_pktlist.len == 0)
        {
            break;
        }

#if defined(BCM_WKB)
        if (IS_WKBUFF_PTR(transit_pktlist.head))
        {
            wkbuff_t    *wkb;

            wkb = PNBUFF_2_WKBUFF(transit_pktlist.head);
            transit_pktlist.head = wkb_link(wkb);
            transit_pktlist.len--;

            wkb_set_link(wkb, NULL);

            budget -= crossbow_socket_receive_wkb(user_p, wkb);

            continue;
        }
#endif /* BCM_WKB */

        skb = PNBUFF_2_SKBUFF(transit_pktlist.head);
        transit_pktlist.head = SKBUFF_2_PNBUFF(skb->prev);
        transit_pktlist.len--;

        skb->prev = NULL;
        budget--;

#if IS_ENABLED(CONFIG_BCM_SPC_RX)
        if (skb->is_spc == true)
        {
            int         frag_idx;
            int         nr_frags = skb_shinfo(skb)->nr_frags;
            skb_frag_t  frags[MAX_SKB_FRAGS];
            wlFlowInf_t wlFlowInf;

            memcpy(frags, skb_shinfo(skb)->frags, (sizeof(skb_frag_t) * nr_frags));
            wlFlowInf = skb->wl;

            /* Clear shinfo of the head frame */
            skb_shinfo(skb)->nr_frags = 0;
            skb_shinfo(skb)->frag_list = NULL;
            skb->spc_tot_len = 0;
            skb->is_spc = false;

            user_p->stats.spc_head++;

            for (frag_idx = 0; frag_idx < nr_frags; frag_idx++)
            {
                void *pHead = frags[frag_idx].data - skb_frag_off(&frags[frag_idx]);
                bcm_prefetch(BCM_PHEAD_TO_PFKBUFF(pHead));
            }

            /* Transmit spc head skb */
            pNBuff = SKBUFF_2_PNBUFF(skb);
            if(unlikely(crossbow_socket_receive(socket_id, pNBuff)))
            {
                nbuff_free(pNBuff);
            }

            /* Transmit spc frags fkb */
            /* We may end up releasing more than budget no of
             * packets because of this loop
             */
            for (frag_idx = 0; frag_idx < nr_frags; frag_idx++)
            {
                pNBuff = crossbow_socket_attach_fkb(frags[frag_idx].data,
                        skb_frag_off(&frags[frag_idx]), skb_frag_size(&frags[frag_idx]));

                BCM_ASSERT(IS_FKBUFF_PTR(pNBuff));
                PNBUFF_2_FKBUFF(pNBuff)->wl = wlFlowInf;

                budget--;
                user_p->stats.spc_frags++;

                if(unlikely(crossbow_socket_receive(socket_id, pNBuff)))
                {
                    nbuff_free(pNBuff);
                }
            }
        }
        else
#endif /* CONFIG_BCM_SPC_RX */
        {
            pNBuff = SKBUFF_2_PNBUFF(skb);

            if(unlikely(crossbow_socket_receive(socket_id, pNBuff)))
            {
                nbuff_free(pNBuff);
            }
        }
    }

    CROSSBOW_SOCKET_UNLOCK(user_p);

    crossbow_socket_receive_update(socket_id);

    /* Prepend remaining (if any) packets from in-transit list back to RXQ pktlist */
    CROSSBOW_SOCKET_RXQ_LOCK(user_p);

    if (transit_pktlist.len)
    {
            if (rxq_pktlist->len == 0)
            {
                rxq_pktlist->tail = transit_pktlist.tail;
            }
            else
            {
#if defined(BCM_WKB)
                if (IS_WKBUFF_PTR(rxq_pktlist->head))
                {
                    wkb_set_link(PNBUFF_2_WKBUFF(transit_pktlist.tail),
                        rxq_pktlist->head);
                } else
#endif /* BCM_WKB */
                {
                    PNBUFF_2_SKBUFF(transit_pktlist.tail)->prev =
                        rxq_pktlist->head;
                }
            }

            rxq_pktlist->head   = transit_pktlist.head;
            rxq_pktlist->len    += transit_pktlist.len;

            user_p->rxq_intransit_cnt = 0;
            rxq_schedule  = 1;
    }

    CROSSBOW_SOCKET_RXQ_UNLOCK(user_p);

    return rxq_schedule;
}

#if defined(CC_CROSSBOW_SOCKET_BPM_FREE)

static void crossbow_socket_bpm_nbuff_free(crossbow_socket_user_t *user_p,
                                         pNBuff_t pNBuff)
{
#if IS_ENABLED(CONFIG_BCM_SPC_RX) || defined(BCM_WKB)
    if (IS_FKBUFF_PTR(pNBuff))
    {
        void **bpm_fkb_free_arr = user_p->bpm_fkb_free_arr;

        bpm_fkb_free_arr[user_p->bpm_fkb_free_arr_cnt] =
            BCM_PFKBUFF_TO_PDATA(PNBUFF_2_FKBUFF(pNBuff));

        if (++user_p->bpm_fkb_free_arr_cnt == CROSSBOW_SOCKET_BPM_FREE_MAX)
        {
            gbpm_free_mult_buf(user_p->bpm_fkb_free_arr_cnt, bpm_fkb_free_arr);
            user_p->bpm_fkb_free_arr_cnt = 0;
        }

    } else
#endif /* CONFIG_BCM_SPC_RX || BCM_WKB */
    {
        crossbow_socket_bpm_skb_free_list_t *list_p = &user_p->bpm_skb_free_list;
        struct sk_buff *skb;

#if defined(BCM_WKB)
        WKB_ASSERT(IS_SKBUFF_PTR(pNBuff));
#endif /* BCM_WKB */

        skb = PNBUFF_2_SKBUFF(pNBuff);

        if ((skb->recycle_flags & CROSSBOW_SKB_RECYCLE_FLAGS_FAST) !=
            CROSSBOW_SKB_RECYCLE_FLAGS_FAST)
        {
            nbuff_free(pNBuff);
            return;
        }

        if(unlikely(!list_p->length))
        {
            list_p->head_p = skb;
        }
        else
        {
            list_p->tail_p->next = skb;
        }

        list_p->tail_p = skb;

        skb->next = NULL;

        if(unlikely(++list_p->length == CROSSBOW_SOCKET_BPM_FREE_MAX))
        {
            gbpm_free_mult_skb_and_buf(list_p->head_p, list_p->length);

            list_p->length = 0;
        }
    }
}

static void crossbow_socket_nbuff_free(crossbow_socket_user_t *user_p,
                                       pNBuff_t pNBuff)
{
    nbuff_free(pNBuff);
}

int crossbow_socket_bpm_free_config(crossbow_socket_id_t socket_id, int enable)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];

    if(socket_id >= CROSSBOW_SOCKET_ID_MAX)
    {
        __logError("Invalid Socket ID %u (max %u)",
                   socket_id, CROSSBOW_SOCKET_ID_MAX);
        return -1;
    }

    CROSSBOW_SOCKET_LOCK(user_p);

    if(enable)
    {
        user_p->stq_free = crossbow_socket_bpm_nbuff_free;
    }
    else
    {
        user_p->stq_free = crossbow_socket_nbuff_free;
    }

    CROSSBOW_SOCKET_UNLOCK(user_p);

    return 0;
}

#endif /* CC_CROSSBOW_SOCKET_BPM_FREE */

#define crossbow_socket_stq_read  crossbow_stq_read
#define crossbow_socket_stq_not_empty    crossbow_stq_not_empty
#define crossbow_socket_fwq_read    crossbow_fwq_read
#define crossbow_socket_fwq_not_empty    crossbow_fwq_not_empty

static int crossbow_socket_stq_thread(void *arg)
{
    crossbow_socket_user_t *user_p = (crossbow_socket_user_t *)arg;
    crossbow_socket_user_thread_t *thread_p =
        &user_p->thread[CROSSBOW_SOCKET_THREAD_STQ];
    int socket_id = user_p->socket_id;
    int packets_available;
    int packet_count;
    int budget;
    int rxq_schedule = 0;

    bcm_print("Crossbow STQ[%u] Ready\n", socket_id);

    while(1)
    {
        wait_event_interruptible(thread_p->thread_wqh, thread_p->work_avail);

        if(kthread_should_stop())
        {
            printk(KERN_INFO "Killing STQ[%u] Thread\n", socket_id);

            break;
        }

        rxq_schedule = crossbow_socket_rxq_process(socket_id);

        packet_count = 0;

        budget = user_p->stq_budget;

        CROSSBOW_SOCKET_LOCK(user_p);

        while(likely(budget--))
        {
            int csum_verified;
            int buffer_id;
            crossbow_stq_action_t action =
                crossbow_socket_stq_read(socket_id, &buffer_id, &csum_verified);

            pNBuff_t pNBuff;

            if(unlikely(CROSSBOW_STQ_ACTION_NO_MORE == action))
            {
                break;
            }

            pNBuff = crossbow_lib_buffer_table_nbuff_read(
                         &user_p->buffer_table.nbuff, buffer_id);

            if(CROSSBOW_STQ_ACTION_FREE == action ||
               CROSSBOW_STQ_ACTION_DROP == action ||
               CROSSBOW_STQ_ACTION_HOST_DROP == action)
            {
#if defined(CC_CROSSBOW_SOCKET_BPM_FREE)
                user_p->stq_free(user_p, pNBuff);
#else
                nbuff_free(pNBuff);
#endif
            }
            else if(CROSSBOW_STQ_ACTION_RECEIVE == action)
            {
                // Receive packet in Linux

                crossbow_socket_cso(pNBuff, csum_verified);

                user_p->miss_packet_handler(socket_id, pNBuff);

                packet_count++;
            }
            // else if CROSSBOW_STQ_ACTION_RELEASE, do nothing

            user_p->stats.stq_reads++;
        }

        CROSSBOW_SOCKET_UNLOCK(user_p);

        crossbow_stq_update(socket_id);

        if(likely(packet_count))
        {
            user_p->miss_done_handler(socket_id);
        }

        packets_available = crossbow_socket_stq_not_empty(socket_id);

        if(!packets_available)
        {
            crossbow_stq_intr_clear(socket_id);

            packets_available = crossbow_socket_stq_not_empty(socket_id);
        }

        if(packets_available || rxq_schedule)
        {
            schedule();
        }
        else
        {
            clear_bit(0, &thread_p->work_avail);

            crossbow_stq_intr_enable(socket_id);
        }
    }

    return 0;
}

void crossbow_socket_stq_schedule(int socket_id)
{
    crossbow_socket_user_t *user_p =
        &crossbow_socket_g.user[socket_id];
    crossbow_socket_user_thread_t *thread_p =
        &user_p->thread[CROSSBOW_SOCKET_THREAD_STQ];

    set_bit(0, &thread_p->work_avail);

    wake_up_interruptible(&thread_p->thread_wqh);
}

static int crossbow_socket_fwq_thread(void *arg)
{
    crossbow_socket_user_t *user_p = (crossbow_socket_user_t *)arg;
    crossbow_socket_user_thread_t *thread_p =
        &user_p->thread[CROSSBOW_SOCKET_THREAD_FWQ];
    int socket_id = user_p->socket_id;
    crossbow_fwq_packet_t packet;
    int packet_count;
    int packets_available;
    int budget;

    bcm_print("Crossbow FWQ[%u] Ready\n", socket_id);

    while(1)
    {
        wait_event_interruptible(thread_p->thread_wqh, thread_p->work_avail);

        if(kthread_should_stop())
        {
            printk(KERN_INFO "Killing FWQ[%u] Thread\n", socket_id);

            break;
        }

        packet_count = 0;

        budget = user_p->fwq_budget;

        packet.type = user_p->forward_type;

        user_p->forward_prep_handler(user_p->forward_arg_p);

        while(likely(budget-- && !crossbow_socket_fwq_read(socket_id, &packet)))
        {
            user_p->forward_packet_handler(user_p->forward_arg_p, &packet);

            packet.type = user_p->forward_type;

            packet_count++;

            user_p->stats.fwq_reads++;
        }

        crossbow_fwq_update(socket_id);

        user_p->forward_done_handler(user_p->forward_arg_p, packet_count);

        packets_available = crossbow_socket_fwq_not_empty(socket_id);

        if(!packets_available)
        {
            crossbow_fwq_intr_clear(socket_id);

            packets_available = crossbow_socket_fwq_not_empty(socket_id);
        }

        if(packets_available)
        {
            schedule();
        }
        else
        {
            clear_bit(0, &thread_p->work_avail);

            crossbow_fwq_intr_enable(socket_id);
        }
    }

    return 0;
}

void crossbow_socket_fwq_schedule(int socket_id)
{
    crossbow_socket_user_t *user_p =
        &crossbow_socket_g.user[socket_id];
    crossbow_socket_user_thread_t *thread_p =
        &user_p->thread[CROSSBOW_SOCKET_THREAD_FWQ];

    set_bit(0, &thread_p->work_avail);

    wake_up_interruptible(&thread_p->thread_wqh);
}

static inline void __crossbow_socket_buf_free(void *pStart)
{
    int retry_count = 1000;

    CROSSBOW_SOCKET_RECYCLE_LOCK();

    while(mpm_free_buf(crossbow_socket_g.free_ring_index, pStart)
          && --retry_count);

    if(unlikely(!retry_count))
    {
        __logError("Could not mpm_free_buf");
    }

    CROSSBOW_SOCKET_RECYCLE_UNLOCK();
}

void crossbow_socket_buf_free(void *pStart)
{
    __crossbow_socket_buf_free(pStart);
}

void crossbow_socket_fkb_free(FkBuff_t *fkb)
{
    crossbow_socket_buf_free(BCM_PFKBUFF_TO_PSTART(fkb));
}

void crossbow_socket_recycle_handler(pNBuff_t pNBuff,
                                     unsigned long context,
                                     uint32_t flags)
{
    void *pStart;

    bcm_recycle_get_buf_info(pNBuff, flags, &pStart);

    if (unlikely(IS_SKBUFF_PTR(pNBuff) && !(flags & BCM_RECYCLE_RAW_BUF)))
    {
        if(likely(flags & SKB_DATA_RECYCLE))
        {
            __crossbow_socket_buf_free(pStart);
        }
    }
    else
    {
        __crossbow_socket_buf_free(pStart);
    }
}

#if defined(CC_CROSSBOW_SOCKET_SHINFO_RESET)

int crossbow_socket_shinfo_reset_config(crossbow_socket_id_t socket_id, int enable)
{
    if(socket_id >= CROSSBOW_SOCKET_ID_MAX)
    {
        __logError("Invalid Socket ID %u (max %u)",
                   socket_id, CROSSBOW_SOCKET_ID_MAX);
        return -1;
    }

    return crossbow_fwq_shinfo_reset_config(socket_id, enable,
                                            &crossbow_socket_g.skb_shinfo.skb_shinfo,
                                            crossbow_socket_g.skb_shinfo.size,
                                            crossbow_socket_g.skb_shinfo.offset);
}

static void crossbow_socket_shinfo_reset_construct(void)
{
    skb_shinforeset(&crossbow_socket_g.skb_shinfo.skb_shinfo);

    crossbow_socket_g.skb_shinfo.size = (offsetof(struct skb_shared_info, dataref) +
                                         member_sizeof(struct skb_shared_info, dataref));

    crossbow_socket_g.skb_shinfo.offset = mpm_data_shinfo_offset();

    bcm_print("Socket SHINFO Reset: size %u, offset %u\n",
              crossbow_socket_g.skb_shinfo.size,
              crossbow_socket_g.skb_shinfo.offset);
}

#endif /* CC_CROSSBOW_SOCKET_SHINFO_RESET */

int crossbow_socket_attach(crossbow_socket_id_t socket_id,
                           socket_miss_packet_handler_t miss_packet_handler,
                           socket_miss_done_handler_t miss_done_handler,
                           socket_forward_prep_handler_t forward_prep_handler,
                           socket_forward_packet_handler_t forward_packet_handler,
                           socket_forward_done_handler_t forward_done_handler,
                           void *forward_arg_p, crossbow_fwq_packet_type_t forward_type,
                           int is_dhd)
{
    crossbow_socket_user_t *user_p;

    if(socket_id >= CROSSBOW_SOCKET_ID_MAX)
    {
        __logError("Invalid Socket ID %u (max %u)",
                   socket_id, CROSSBOW_SOCKET_ID_MAX);
        return -1;
    }

    user_p = &crossbow_socket_g.user[socket_id];

    if(!miss_packet_handler ||
       !miss_done_handler ||
       !forward_packet_handler ||
       !forward_done_handler)
    {
        __logError("Socket ID %u: NULL Handlers", socket_id);

        return -1;
    }

    user_p->miss_packet_handler = miss_packet_handler;
    user_p->miss_done_handler = miss_done_handler;

    user_p->forward_packet_handler = forward_packet_handler;
    if (forward_prep_handler != NULL)
    {
        user_p->forward_prep_handler = forward_prep_handler;
    }
    else
    {
        user_p->forward_prep_handler = crossbow_socket_forward_prep_handler_default;
    }
    user_p->forward_done_handler = forward_done_handler;
    user_p->forward_arg_p = forward_arg_p;
    user_p->forward_type = forward_type;

    if(socket_id < CROSSBOW_SOCKET_WLAN_MAX)
    {
        int ret;

        ret = crossbow_hw_wlan_socket_enable(socket_id, is_dhd);
        if(ret)
        {
            __logError("Could not crossbow_hw_wlan_socket_enable socket_id %u",
                       socket_id);
            return ret;
        }
    }

    return 0;
}

int crossbow_socket_detach(crossbow_socket_id_t socket_id)
{
    crossbow_socket_user_t *user_p;

    if(socket_id >= CROSSBOW_SOCKET_ID_MAX)
    {
        __logError("Invalid Socket ID %u (max %u)",
                   socket_id, CROSSBOW_SOCKET_ID_MAX);
        return -1;
    }

    user_p = &crossbow_socket_g.user[socket_id];

    user_p->miss_packet_handler = crossbow_socket_miss_packet_handler_default;
    user_p->miss_done_handler = crossbow_socket_miss_done_handler_default;

    user_p->forward_prep_handler = crossbow_socket_forward_prep_handler_default;
    user_p->forward_packet_handler = crossbow_socket_forward_packet_handler_default;
    user_p->forward_done_handler = crossbow_socket_forward_done_handler_default;
    user_p->forward_arg_p = NULL;
    user_p->forward_type = CROSSBOW_FWQ_BUFFER_TYPE_NBUFF;

    return 0;
}

static void crossbow_socket_stats_dump(struct seq_file *s,
                                       crossbow_socket_id_t socket_id)
{
    crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];

    xbow_print(s, "SOCKET[%u] %s\n", socket_id, crossbow_socket_id_name[socket_id]);

    xbow_print(s, "\tFWQ: Level %u/%u, Packets %u, Discards %u\n",
               crossbow_fwq_level(socket_id), CROSSBOW_FWQ_SIZE,
               user_p->stats.fwq_reads, crossbow_fwq_discards(socket_id));

    xbow_print(s, "\tACQ: Level %u/%u, Packets %u, Discards %u, Fails %u, In Flight %u\n",
               crossbow_acq_level(socket_id), CROSSBOW_ACQ_SIZE,
               user_p->stats.acq_writes, user_p->stats.acq_discards,
               user_p->stats.acq_write_fails,
               user_p->stats.acq_writes - user_p->stats.stq_reads);

    xbow_print(s, "\tSTQ: Level %u/%u, Packets %u, Stalls %u\n",
               crossbow_stq_level(socket_id), CROSSBOW_STQ_SIZE,
               user_p->stats.stq_reads, crossbow_stq_stalls(socket_id));

    xbow_print(s, "\tSPC: Head frame %u Frags %u\n",
               user_p->stats.spc_head, user_p->stats.spc_frags);

    xbow_print(s, "\tBUFFER TABLE: %d/%d, wr %u, rd %u\n",
               crossbow_lib_buffer_table_level(&user_p->buffer_table.nbuff),
               crossbow_lib_buffer_table_size(&user_p->buffer_table.nbuff),
               user_p->buffer_table.nbuff.writes,
               user_p->buffer_table.nbuff.reads);
}

void crossbow_socket_budget_dump(struct seq_file *s)
{
    int socket_id;

    for(socket_id=0; socket_id<CROSSBOW_SOCKET_ID_MAX; ++socket_id)
    {
        crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];
        xbow_print(s, "Socket %d:\n", socket_id);
        xbow_print(s, "  fwq_budget: %d\n", user_p->fwq_budget);
        xbow_print(s, "  stq_budget: %d\n", user_p->stq_budget);
        xbow_print(s, "  rxq_budget: %d\n", user_p->rxq_budget);
        xbow_print(s, "\n");
    }
}

int crossbow_socket_budget(int socket, int budget, uint8_t fwq)
{
    crossbow_socket_user_t *user_p;

    if(socket == -1)
    {
        crossbow_socket_budget_dump(NULL);
        return 0;
    }

    if(socket < 0 || socket >= CROSSBOW_SOCKET_ID_MAX)
    {
        __logError("Invalid Socket ID %u (max %u)",
                   socket, CROSSBOW_SOCKET_ID_MAX);
        return -1;
    }

    user_p = &crossbow_socket_g.user[socket];

    if(fwq)
    {
        user_p->fwq_budget = budget;
    }
    else
    {
        /* Maintain same budget for both STQ and RXQ lists as both these
         * works will be scheduled in same STQ thread
         */
        user_p->stq_budget = budget;
        user_p->rxq_budget = budget;
    }

#if !defined(CONFIG_BRCM_IKOS)
    bcm_print("Socket: %d, %s budget %d\n", socket, fwq ? "fwq" : "stq", budget);
#endif
    return 0;
}

void crossbow_socket_stats_dump_all(struct seq_file *s)
{
    crossbow_socket_stats_dump(s, CROSSBOW_SOCKET_ID_WLAN_0);
    crossbow_socket_stats_dump(s, CROSSBOW_SOCKET_ID_WLAN_1);
    crossbow_socket_stats_dump(s, CROSSBOW_SOCKET_ID_WLAN_2);
    crossbow_socket_stats_dump(s, CROSSBOW_SOCKET_ID_GDX);
    crossbow_socket_stats_dump(s, CROSSBOW_SOCKET_ID_CRYPTO);
    crossbow_socket_stats_dump(s, CROSSBOW_SOCKET_ID_TELEMETRY);
}

static void crossbow_socket_rxq_dump(struct seq_file *s)
{
    int socket_id;

    for(socket_id=0; socket_id<CROSSBOW_SOCKET_ID_MAX; ++socket_id)
    {
        crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];
        xbow_print(s, "Socket %d:\n", socket_id);
        xbow_print(s, "  max_pkts: %d\n", user_p->rxq_max_pkts);
        xbow_print(s, "  budget: %d\n", user_p->rxq_budget);
        xbow_print(s, "\n");
    }
}

int crossbow_socket_rxq_config(int socket, int max_pkts, int budget)
{
    crossbow_socket_user_t *user_p;

    if(socket == -1)
    {
        crossbow_socket_rxq_dump(NULL);
        return 0;
    }

    if(socket < 0 || socket >= CROSSBOW_SOCKET_ID_MAX)
    {
        __logError("Invalid Socket ID %u (max %u)",
                   socket, CROSSBOW_SOCKET_ID_MAX);
        return -1;
    }

    user_p = &crossbow_socket_g.user[socket];

    user_p->rxq_max_pkts = max_pkts;
    user_p->rxq_budget = budget;

    bcm_print("Socket: %d, rxq max_pkts %d budget %d\n", socket, max_pkts, budget);
    return 0;
}

int crossbow_socket_construct(void)
{
    int socket_id;
    int ret;

    memset(&crossbow_socket_g, 0, sizeof(crossbow_socket_t));

    bcm_register_buff_ctxt(BCM_BUF_LAYOUT_BCM_PKTBUF,
        NULL, NULL, crossbow_socket_recycle_handler, &crossbow_socket_recycle_key);

    spin_lock_init(&crossbow_socket_g.recycle_lock);

    ret = mpm_free_ring_alloc(CROSSBOW_SOCKET_MPM_FREE_RING_SIZE_LOG2,
                              &crossbow_socket_g.free_ring_index);
    if(ret)
    {
        __logError("Could not mpm_free_ring_alloc");

        return ret;
    }

    for(socket_id=0; socket_id<CROSSBOW_SOCKET_ID_MAX; ++socket_id)
    {
        crossbow_socket_user_t *user_p = &crossbow_socket_g.user[socket_id];
        int thread_id;

        crossbow_lib_buffer_table_nbuff_construct(
            &user_p->buffer_table.nbuff,
            CROSSBOW_SOCKET_BUFFER_TABLE_SIZE_LOG2);

        crossbow_socket_isr_bind(socket_id, crossbow_socket_stq_schedule,
                                 crossbow_socket_fwq_schedule);

        user_p->socket_id = socket_id;

        ret = crossbow_socket_budget(socket_id, CROSSBOW_SOCKET_BUDGET_FWQ, 1);

        if(ret)
        {
            __logError("could not initialize fwq socket budget for %d", socket_id);

            return ret;
        }

        ret = crossbow_socket_budget(socket_id, CROSSBOW_SOCKET_BUDGET_STQ, 0);

        if(ret)
        {
            __logError("could not initialize stq socket budget for %d", socket_id);

            return ret;
        }

        ret = crossbow_socket_rxq_config(socket_id, CROSSBOW_SOCKET_RXQ_MAX_PKTS, CROSSBOW_SOCKET_BUDGET_STQ);

        if(ret)
        {
            __logError("could not configure rxq for socket %d", socket_id);

            return ret;
        }
 
        spin_lock_init(&user_p->lock);
        spin_lock_init(&user_p->rxq_lock);

        crossbow_socket_detach(socket_id);

#if defined(CC_CROSSBOW_SOCKET_BPM_FREE)
        crossbow_socket_bpm_free_config(socket_id, 0);
#endif
        for(thread_id=0; thread_id<CROSSBOW_SOCKET_THREAD_MAX; ++thread_id)
        {
            crossbow_socket_user_thread_t *thread_p = &user_p->thread[thread_id];
            char thread_name[32];

            init_waitqueue_head(&thread_p->thread_wqh);

            if(CROSSBOW_SOCKET_THREAD_STQ == thread_id)
            {
                snprintf(thread_name, 32, "xbow_%s_stq",
                         crossbow_socket_id_name_low[socket_id]);

                // Initialize and Wakeup Thread
                thread_p->thread = kthread_create(crossbow_socket_stq_thread,
                                                  user_p, thread_name);
                wake_up_process(thread_p->thread);

                // Enable Interrupts
                crossbow_stq_intr_clear(socket_id);
                crossbow_stq_intr_enable(socket_id);
            }
            else
            {
                snprintf(thread_name, 32, "xbow_%s_fwq",
                         crossbow_socket_id_name_low[socket_id]);

                // Initialize and Wakeup Thread
                thread_p->thread = kthread_create(crossbow_socket_fwq_thread,
                                                  user_p, thread_name);
                wake_up_process(thread_p->thread);

                // Enable Interrupts
                
                crossbow_fwq_intr_clear(socket_id);
                crossbow_fwq_intr_enable(socket_id);
            }
        }
    }

#if defined(CC_CROSSBOW_SOCKET_SHINFO_RESET)
    crossbow_socket_shinfo_reset_construct();
#endif

    /* Initialize socket budget proc interface */
    if (socket_budget_proc_init() != 0) {
        __logError("Failed to initialize socket budget proc interface\n");
    }

    /* Initialize socket RXQ config proc interface */
    if (socket_rxq_proc_init() != 0) {
        __logError("Failed to initialize socket RXQ config proc interface\n");
    }

    bcm_print("Crossbow Socket Initialized (MPM Free Ring %u)\n",
              crossbow_socket_g.free_ring_index);

    return 0;
}

/*
 *******************************************************************************
 * Proc File System Interface for Socket Budget Configuration
 *******************************************************************************
 */

/* Global proc entry */
static struct proc_dir_entry *socket_budget_proc_entry;

/*
 * Show function to display current socket budget status (read operation)
 */
static int socket_budget_proc_show(struct seq_file *s, void *v)
{
    seq_printf(s, "Socket Budget Status\n");
    seq_printf(s, "====================\n\n");

    crossbow_socket_budget_dump(s);

    return 0;
}

/*
 * Open function for unified socket_budget proc file
 */
static int socket_budget_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, socket_budget_proc_show, NULL);
}

/*
 * Write function for unified socket_budget proc file - handles both configuration and help
 */
static ssize_t socket_budget_proc_write(struct file *file, 
                                         const char __user *buffer,
                                         size_t count, loff_t *ppos)
{
    char buf[128];
    archer_socket_budget_ioctl_t budget_ioctl;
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
        bcm_print("Socket Budget Configuration Help\n");
        bcm_print("================================\n\n");
        bcm_print("Usage:\n");
        bcm_print("  echo \"socket budget fwq\" > /proc/crossbow/socket_budget\n");
        bcm_print("  echo \"?\" > /proc/crossbow/socket_budget  (show this help)\n");
        bcm_print("\nWhere:\n");
        bcm_print("  socket: 0-%d (socket index)\n", CROSSBOW_SOCKET_ID_MAX-1);
        bcm_print("  budget: budget value (integer)\n");
        bcm_print("  fwq: 0 (STQ/RXQ budget) or 1 (FWQ budget)\n");
        bcm_print("\nExamples:\n");
        bcm_print("  echo \"0 32 1\" > /proc/crossbow/socket_budget  # Set FWQ budget for socket 0\n");
        bcm_print("  echo \"1 16 0\" > /proc/crossbow/socket_budget  # Set STQ/RXQ budget for socket 1\n");
        return count;
    }

    /* Parse input: socket budget fwq */
    ret = sscanf(buf, "%d %d %hhu", &budget_ioctl.socket, &budget_ioctl.budget, &budget_ioctl.fwq);
    if (ret != 3) {
        bcm_print("Invalid format. Usage: echo \"socket budget fwq\" > /proc/crossbow/socket_budget\n");
        bcm_print("For help, use: echo ? > /proc/crossbow/socket_budget\n");
        return -EINVAL;
    }

    /* Call the socket budget function */
    ret = crossbow_socket_budget(budget_ioctl.socket, budget_ioctl.budget, budget_ioctl.fwq);
    if (ret) {
        bcm_print("Failed to set socket budget config: %d\n", ret);
        return ret;
    }

    bcm_print("Socket budget config set: socket=%d budget=%d fwq=%u\n", 
              budget_ioctl.socket, budget_ioctl.budget, budget_ioctl.fwq);

    return count;
}

/*
 * File operations for unified socket_budget proc file (read/write)
 */
static const struct proc_ops socket_budget_proc_fops = {
    .proc_open    = socket_budget_proc_open,
    .proc_read    = seq_read,
    .proc_write   = socket_budget_proc_write,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

/*
 * Initialize socket budget proc interface
 */
static int socket_budget_proc_init(void)
{
    /* Verify that proc directory exists */
    if (!crossbow_proc_dir) {
        __logError("/proc/crossbow directory not available\n");
        return -ENOENT;
    }

    /* Create unified file /proc/crossbow/socket_budget (read/write) */
    socket_budget_proc_entry = proc_create("socket_budget", 0644,
                                           crossbow_proc_dir,
                                           &socket_budget_proc_fops);
    if (!socket_budget_proc_entry) {
        __logError("Failed to create /proc/crossbow/socket_budget\n");
        return -ENOMEM;
    }

    __logInfo("Created /proc/crossbow/socket_budget\n");

    return 0;
}

/*
 * Cleanup socket budget proc interface
 */
static void socket_budget_proc_exit(void)
{
    if (socket_budget_proc_entry) {
        remove_proc_entry("socket_budget", crossbow_proc_dir);
        socket_budget_proc_entry = NULL;
        __logInfo("Removed /proc/crossbow/socket_budget\n");
    }
}

/*
 *******************************************************************************
 * Proc File System Interface for Socket RXQ Configuration
 *******************************************************************************
 */

/* Global proc entries for socket RXQ config */
static struct proc_dir_entry *socket_rxq_proc_entry;

/*
 * Show function to display current socket RXQ status (read operation)
 */
static int socket_rxq_proc_show(struct seq_file *s, void *v)
{
    seq_printf(s, "Socket RXQ Configuration Status\n");
    seq_printf(s, "===============================\n\n");

    crossbow_socket_rxq_dump(s);

    return 0;
}

/*
 * Open function for unified socket_rxq proc file
 */
static int socket_rxq_proc_open(struct inode *inode, struct file *file)
{
    return single_open(file, socket_rxq_proc_show, NULL);
}

/*
 * Write function for unified socket_rxq proc file - handles both configuration and help
 */
static ssize_t socket_rxq_proc_write(struct file *file, 
                                      const char __user *buffer,
                                      size_t count, loff_t *ppos)
{
    char buf[128];
    int socket, max_pkts, budget;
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
        bcm_print("Socket RXQ Configuration Help\n");
        bcm_print("=============================\n\n");
        bcm_print("Usage:\n");
        bcm_print("  echo \"socket max_pkts budget\" > /proc/crossbow/socket_rxq\n");
        bcm_print("  echo \"?\" > /proc/crossbow/socket_rxq  (show this help)\n");
        bcm_print("\nWhere:\n");
        bcm_print("  socket: 0-%d (socket ID)\n", CROSSBOW_SOCKET_ID_MAX-1);
        bcm_print("  max_pkts: maximum packets in RX queue\n");
        bcm_print("  budget: RX budget for the socket\n");
        bcm_print("\nExamples:\n");
        bcm_print("  echo \"0 8192 21\" > /proc/crossbow/socket_rxq\n");
        bcm_print("  echo \"1 4096 15\" > /proc/crossbow/socket_rxq\n");
        return count;
    }

    /* Parse input: socket max_pkts budget */
    ret = sscanf(buf, "%d %d %d", &socket, &max_pkts, &budget);
    if (ret != 3) {
        bcm_print("Invalid format. Usage: echo \"socket max_pkts budget\" > /proc/crossbow/socket_rxq\n");
        bcm_print("For help, use: echo ? > /proc/crossbow/socket_rxq\n");
        return -EINVAL;
    }

    /* Call the socket RXQ config function */
    ret = crossbow_socket_rxq_config(socket, max_pkts, budget);
    if (ret) {
        bcm_print("Failed to set socket RXQ config: %d\n", ret);
        return ret;
    }

    bcm_print("Socket RXQ config set: socket=%d max_pkts=%d budget=%d\n", 
              socket, max_pkts, budget);

    return count;
}

/*
 * File operations for unified socket_rxq proc file (read/write)
 */
static const struct proc_ops socket_rxq_proc_fops = {
    .proc_open    = socket_rxq_proc_open,
    .proc_read    = seq_read,
    .proc_write   = socket_rxq_proc_write,
    .proc_lseek   = seq_lseek,
    .proc_release = single_release,
};

/*
 * Initialize socket RXQ config proc interface
 */
static int socket_rxq_proc_init(void)
{
    /* Verify that proc directory exists */
    if (!crossbow_proc_dir) {
        __logError("/proc/crossbow directory not available\n");
        return -ENOENT;
    }

    /* Create unified file /proc/crossbow/socket_rxq (read/write) */
    socket_rxq_proc_entry = proc_create("socket_rxq", 0644,
                                        crossbow_proc_dir,
                                        &socket_rxq_proc_fops);
    if (!socket_rxq_proc_entry) {
        __logError("Failed to create /proc/crossbow/socket_rxq\n");
        return -ENOMEM;
    }

    __logInfo("Created /proc/crossbow/socket_rxq\n");

    return 0;
}

/*
 * Cleanup socket RXQ config proc interface
 */
static void socket_rxq_proc_exit(void)
{
    if (socket_rxq_proc_entry) {
        remove_proc_entry("socket_rxq", crossbow_proc_dir);
        socket_rxq_proc_entry = NULL;
        __logInfo("Removed /proc/crossbow/socket_rxq\n");
    }
}

void crossbow_socket_destruct(void)
{
    /* Cleanup socket budget proc interface */
    socket_budget_proc_exit();

    /* Cleanup socket RXQ config proc interface */
    socket_rxq_proc_exit();

    bcm_print("Crossbow Socket Deinitialized\n");
}
