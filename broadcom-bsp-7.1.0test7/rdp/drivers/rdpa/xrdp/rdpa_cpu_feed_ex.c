/*
* <:copyright-BRCM:2022:proprietary:standard
*
*    Copyright (c) 2022 Broadcom
*    All Rights Reserved
*
*  This program is the proprietary software of Broadcom and/or its
*  licensors, and may only be used, duplicated, modified or distributed pursuant
*  to the terms and conditions of a separate, written license agreement executed
*  between you and Broadcom (an "Authorized License").  Except as set forth in
*  an Authorized License, Broadcom grants no license (express or implied), right
*  to use, or waiver of any kind with respect to the Software, and Broadcom
*  expressly reserves all rights in and to the Software and all intellectual
*  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
*  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
*  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.
*
*  Except as expressly set forth in the Authorized License,
*
*  1. This program, including its structure, sequence and organization,
*     constitutes the valuable trade secrets of Broadcom, and you shall use
*     all reasonable efforts to protect the confidentiality thereof, and to
*     use this information only in connection with your use of Broadcom
*     integrated circuit products.
*
*  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
*     AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
*     WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
*     RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
*     ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
*     FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
*     COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
*     TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
*     PERFORMANCE OF THE SOFTWARE.
*
*  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
*     ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
*     INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
*     WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
*     IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
*     OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
*     SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
*     SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
*     LIMITED REMEDY.
* :>
*/

#if defined(CONFIG_RNR_FEED_RING)

#ifndef RDP_SIM
#include<linux/kthread.h>
#include <board.h>
#endif
#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdd.h"
#include "rdd_common.h"
#include "rdd_cpu_rx.h"
#include "rdpa_rdd_inline.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_cpu_feed_ex.h"
#include "rdp_cpu_ring.h"
#include "rdpa_platform.h"
#include "rdpa_cpu_ex.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_system.h"
#include "rdd_cpu_tx.h"
#include "data_path_init.h"
#include "bdmf_sysb_chain.h"
#include "rdp_cpu_ring_inline.h"
#include "rdp_cpu_feed_ring.h"

struct task_struct *feed_task_s = NULL;
int feed_ring_low_watermark;
uint32_t feed_ring_max_buffers = RECYCLE_RING_SIZE;

extern int rdpa_cpu_recycle_isr_wrapper(int irq, void *priv);

static int rdpa_get_feed_ring_size(uint32_t *feed_ring_size);

#if !defined(RDP_SIM) 
wait_queue_head_t feed_thread_wqh;
volatile uint32_t feed_wakeup;
#endif

#ifndef RDP_SIM
#if defined(CONFIG_RNR_FEED_RING)
static struct task_struct *rdpa_cpu_get_feed_task(void)
{
    return feed_task_s;
}
#endif
#endif

#if defined(CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC)
int refill_every = CONFIG_BCM_RUNNER_FEED_RING_REFILL_EVERY;
int feed_ring_low_threshold        = CONFIG_BCM_RUNNER_FEED_RING_ALLOC_START;
int feed_min_buffers_in_ring       = CONFIG_BCM_RUNNER_FEED_RING_SIZE;
atomic_t allocated_buffers = ATOMIC_INIT(0);
int max_allocated_buffers = 0;

static int _rdpa_feed_thread_handler(void *data)
{
    uint16_t read_idx, write_idx, num_entries;
    ring_descriptor_t *feed_ring_descr = &host_ring[FEED_RING_ID];

    while (1)
    {
        wait_event_interruptible(feed_thread_wqh, feed_wakeup);
        bdmf_fastlock_lock(&feed_ring_lock);

        rdp_cpu_get_read_idx(FEED_RING_ID, rdpa_ring_feed, &feed_ring_descr->shadow_read_idx);

        read_idx  = feed_ring_descr->shadow_read_idx;
        write_idx = feed_ring_descr->shadow_write_idx;
        num_entries = feed_ring_descr->num_of_entries;
        if (is_rdp_cpu_feed_ring_occupancy_below_threshold(read_idx, write_idx, num_entries))
        {
#if defined(CONFIG_BCM_RUNNER_FEED_RING_MAX_ALLOCATIONS)
            int allocated  = atomic_read(&allocated_buffers);

            if (allocated > CONFIG_BCM_RUNNER_FEED_RING_MAX_ALLOCATIONS)
                continue;
            else
#endif
            {
                refill_every = 1;
            }
            rdp_cpu_fill_feed_ring_burst();
        }
        else
        {
            if (refill_every < CONFIG_BCM_RUNNER_FEED_RING_REFILL_EVERY)
                refill_every *= 2;
        }

        bdmf_fastlock_unlock(&feed_ring_lock);
        feed_wakeup = 0;
        continue;
    }

    return 0;
}

void rdpa_feed_ring_refill_kick(void)
{
    feed_wakeup = 1;
    wake_up_interruptible(&feed_thread_wqh);
}
#endif

#if defined(RDP_SIM)
static int rdpa_get_feed_ring_size(uint32_t *feed_ring_size)
{
    *feed_ring_size = SIM_FEED_RING_SIZE;

    return BDMF_ERR_OK;
}
#else /* RDP_SIM */
static int rdpa_get_feed_ring_size(uint32_t *feed_ring_size)
{
    uint32_t bpm_avail_bufs;

#if IS_ENABLED(CONFIG_BCM_BPM)
#if !defined(CONFIG_BCM_BPM_DYNAMIC)
    bpm_avail_bufs = gbpm_get_avail_bufs();
#else
    bpm_avail_bufs = gbpm_get_max_dyn_bufs();
#endif
    if (FEED_RING_MIN_SIZE > bpm_avail_bufs)
    {
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "Not enough bpm buffers=%d for allocating minimum feed ring size=%d\n", bpm_avail_bufs, FEED_RING_MIN_SIZE);
        return -1;
    }
#else
    bpm_avail_bufs = FEED_RING_MIN_SIZE;
#endif /* IS_ENABLED(CONFIG_BCM_BPM) */

    if (bpm_avail_bufs > FEED_RING_MAX_SIZE)
        *feed_ring_size = FEED_RING_MAX_SIZE;
    else if (bpm_avail_bufs > FEED_RING_MID_SIZE)
        *feed_ring_size = FEED_RING_MID_SIZE;
    else
        *feed_ring_size = FEED_RING_MIN_SIZE;

    return BDMF_ERR_OK;
}
#endif /* RDP_SIM */
static rdpa_cpu_rxq_cfg_t feed_rcycle_rxq_cfg = {};
static rdpa_cpu_rxq_cfg_t feedq_cfg = {};
static int rdpa_cpu_rxq_feed_and_recycle_data_init(void)
{
    int rc = 0;

    /* For platfoms that have single recycle task, the feed recycle settings will be overwritten by tx recycle settings.
     * This should remain this way as both tasks are same except the fact that tx recycle also turns on timer for
     * coalescing. */


    /* Feed Recycle Ring */
    /* When dynamic Feed ring is enabled then we need to make sure the recycle
     * ring size is same as the maximum buffer allocations we will add. */
    rc = rdpa_get_feed_ring_size(&feed_ring_max_buffers);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "FEED/FEED_RCYCLE ring: can't create, no mem !\n");
    }
    feed_rcycle_rxq_cfg.size = feed_ring_max_buffers;
 #ifndef RDP_SIM
    if (num_online_cpus() > 1)
    {
        set_bit(num_online_cpus() - 1, &feed_rcycle_rxq_cfg.irq_affinity_mask);
    }
#endif

  
#if defined(CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC)
    feed_ring_low_threshold = feed_ring_low_threshold + total_feed_reservation(feed_min_buffers_in_ring);
    feedq_cfg.size = feed_min_buffers_in_ring;
#else /* CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC */
    rc = rdpa_get_feed_ring_size(&feedq_cfg.size);
    if (rc)
    {
        BDMF_TRACE_RET(rc, "FEED ring: can't create, no mem !\n");
    }
#endif /* CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC */
    feed_ring_low_watermark = FEED_RING_LOW_WATERMARK(feedq_cfg.size);

#if defined(CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC)
    atomic_add(feed_min_buffers_in_ring, &allocated_buffers);
    max_allocated_buffers = atomic_read(&allocated_buffers);
#endif

    return 0;
}

int rdpa_cpu_rxq_feed_and_recycle_init(void)
{
    int rc = 0;

    rdpa_cpu_rxq_feed_and_recycle_data_init();
    feed_rcycle_rxq_cfg.type = rdpa_ring_recycle;

    rc = rdpa_cpu_mgmt_ring_init(FEED_RCYCLE_RING_ID, &feed_rcycle_rxq_cfg, rdpa_cpu_recycle_isr_wrapper, BDMF_TRUE);
    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_NORES, "Recycle ring: can't create\n");
    }

    /* Initialize FEED ring */
#if defined(CONFIG_BCM_RUNNER_FEED_RING_DYNAMIC)
    init_waitqueue_head(&feed_thread_wqh);
    feed_task_s = kthread_create(&_rdpa_feed_thread_handler, NULL, "feed_sysb");
    wake_up_process(feed_task_s);
#endif

    feedq_cfg.type = rdpa_ring_feed;
    feedq_cfg.ring_prio = RING_HIGH_PRIO;
    rc = rdpa_cpu_mgmt_ring_init(FEED_RING_ID, &feedq_cfg, NULL, BDMF_FALSE);
    if (rc)
    {
        BDMF_TRACE_RET(BDMF_ERR_NORES, "FEED ring: can't create\n");
    }

    return 0;
}

void rdpa_cpu_rxq_feed_and_recycle_uninit(void)
{
    rdpa_cpu_mgmt_ring_uninit(FEED_RING_ID);
#ifndef RDP_SIM
#if defined(CONFIG_RNR_FEED_RING)
    {
        struct task_struct *feed_task_s = rdpa_cpu_get_feed_task();
        if (feed_task_s)
            kthread_stop(feed_task_s);
    }
#endif
#endif
    rdpa_cpu_mgmt_ring_uninit(FEED_RCYCLE_RING_ID);
}

#endif /* CONFIG_RNR_FEED_RING */
