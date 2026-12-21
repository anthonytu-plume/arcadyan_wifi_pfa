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
* File Name  : crossbow_telemetry.c
*
* Description: Telemetry consumer interface over the TDMA FHQ: notify
*              registration, batched reads and the hook table published to
*              GPL modules.  Ring access stays in crossbow_queue.c.
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/nbuff.h>
#include <linux/atomic.h>

#include "crossbow_driver.h"
#include "crossbow_queue.h"
#include "crossbow_telemetry.h"
#include "crossbow_fhq.h"
#include "crossbow_gpl_fhq.h"

/*******************************************************************
 *
 * FHQ
 *
 *******************************************************************/

static struct {
    crossbow_fhq_notify_fn fn;
    void *ctx;
    atomic_t in_isr;    /* ISRs between the fn load and the return from fn */
} crossbow_fhq_notify_g;

static void crossbow_fhq_notify_isr_handler(void)
{
    crossbow_fhq_notify_fn fn;

    /* Pairs with the smp_mb() in unregister: either fn is seen as NULL here,
     * or unregister sees in_isr and waits for fn to return. */
    atomic_inc(&crossbow_fhq_notify_g.in_isr);
    smp_mb__after_atomic();

    /* Acquire pairs with register's release, so ctx is the one stored with fn. */
    fn = smp_load_acquire(&crossbow_fhq_notify_g.fn);
    if(fn)
    {
        fn(crossbow_fhq_notify_g.ctx);
    }

    smp_mb__before_atomic();
    atomic_dec(&crossbow_fhq_notify_g.in_isr);
}

int crossbow_fhq_notify_register(crossbow_fhq_notify_fn fn, void *ctx)
{
    crossbow_tdma_telemetry_ts_t ts;
    int stale;
    int ret;

    if(!fn)
    {
        return -EINVAL;
    }

    if(READ_ONCE(crossbow_fhq_notify_g.fn))
    {
        return -EBUSY;
    }

    ret = crossbow_fhq_isr_handler_set(crossbow_fhq_notify_isr_handler);
    if(ret)
    {
        return ret;
    }

    /* Start from an empty ring: earlier records belong to no current consumer,
     * and a full ring gets room again.  The latch is cleared before the sync,
     * so a record landing after it re-fires the ISR on unmask. */
    crossbow_fhq_intr_clear();
    for(stale = crossbow_fhq_level(); stale; stale--)
    {
        crossbow_fhq_read(&ts);
    }
    crossbow_fhq_update();

    crossbow_fhq_notify_g.ctx = ctx;
    smp_store_release(&crossbow_fhq_notify_g.fn, fn);

    crossbow_fhq_intr_enable();

    return 0;
}

/* On return no ISR is still running fn, so the consumer may unload. */
int crossbow_fhq_notify_unregister(void)
{
    WRITE_ONCE(crossbow_fhq_notify_g.fn, NULL);

    smp_mb();

    while(atomic_read(&crossbow_fhq_notify_g.in_isr))
    {
        cpu_relax();
    }

    return 0;
}

int crossbow_fhq_read_inplace(int max_records, crossbow_fhq_rec_fn fn, void *ctx)
{
    int count = 0;
    int stopped = 0;

    /* crossbow_fhq.h stays self-contained, so its record mirrors the queue's
     * crossbow_tdma_telemetry_ts_t rather than including it; this keeps the
     * two layouts identical. */
    BUILD_BUG_ON(sizeof(crossbow_fhq_record_t) != sizeof(crossbow_tdma_telemetry_ts_t));
    BUILD_BUG_ON(offsetof(crossbow_fhq_record_t, flow_id) !=
                 offsetof(crossbow_tdma_telemetry_ts_t, flow_id));
    BUILD_BUG_ON(offsetof(crossbow_fhq_record_t, ts_arrival) !=
                 offsetof(crossbow_tdma_telemetry_ts_t, ts_arrival));
    BUILD_BUG_ON(offsetof(crossbow_fhq_record_t, ts_enqueue) !=
                 offsetof(crossbow_tdma_telemetry_ts_t, ts_enqueue));
    BUILD_BUG_ON(offsetof(crossbow_fhq_record_t, ts_departure) !=
                 offsetof(crossbow_tdma_telemetry_ts_t, ts_departure));

    for(;;)
    {
        while(count < max_records)
        {
            crossbow_tdma_telemetry_ts_t ts;
            crossbow_fhq_record_t rec;

            if(crossbow_fhq_read(&ts))
            {
                break;
            }

            rec.u64 = ts.u64;
            count++;

            if(fn(&rec, ctx))
            {
                stopped = 1;
                break;
            }
        }

        if(count)
        {
            crossbow_fhq_update();
        }

        if(count == max_records || stopped)
        {
            break;
        }

        /* Clear the latch before the emptiness test: a record landing after the
         * test re-latches it, and the unmask then re-fires the ISR. */
        crossbow_fhq_intr_clear();

        /* Records that landed during the drain are read now, so a short count
         * always means the ring was empty and the interrupt re-armed. */
        if(!crossbow_fhq_not_empty())
        {
            crossbow_fhq_intr_enable();
            break;
        }
    }

    return count;
}

/* SCORE (GPL) can't resolve a symbol from this proprietary module, so these
 * calls are published as a table in bcm_crossbow_gpl.ko (crossbow_gpl_fhq.h). */
static const crossbow_gpl_fhq_hooks_t crossbow_fhq_gpl_hooks = {
    .notify_register   = crossbow_fhq_notify_register,
    .notify_unregister = crossbow_fhq_notify_unregister,
    .read_inplace      = crossbow_fhq_read_inplace,
    .level             = crossbow_fhq_level,
    .drops             = crossbow_fhq_drops,
};

void crossbow_fhq_gpl_bind(void)
{
    crossbow_gpl_fhq_bind(&crossbow_fhq_gpl_hooks);
}

void crossbow_fhq_gpl_unbind(void)
{
    crossbow_gpl_fhq_bind(NULL);
}
