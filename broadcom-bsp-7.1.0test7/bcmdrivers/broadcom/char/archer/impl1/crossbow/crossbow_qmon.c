/*
* <:copyright-BRCM:2023:proprietary:standard
* 
*    Copyright (c) 2023 Broadcom 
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

/*
*******************************************************************************
* File Name  : crossbow_qmon.c
*
* Description: Crossbow Queue Monitoring - packet latency, queue depth histogram
*
*******************************************************************************
*/

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/bcm_log.h>
#include <linux/nbuff.h>

#include "crossbow_gpl.h"
#include "archer_gpl.h"

#include "crossbow_driver.h"

#include "bcm_timer.h"

#define __logError(fmt, arg...)   BCM_LOG_ERROR(BCM_LOG_ID_ARCHER, fmt, ##arg)

/**********************************************************************************
 * crossbow queue latency monitoring currently support fwq
 **********************************************************************************/

#define QMON_TIMER_PERIOD_uSEC      100  // 0.1msec per slot
#define QMON_TIMER_JIFFIES          (QMON_TIMER_PERIOD_uSEC / BCM_TIMER_PERIOD_uSEC)
// adjust period as necessary 10G speed 14.88Mpps, so 1488 pkts per 100usec  <  FWQ size is 4096
// period too small result in unnecessary computation, (min 50usec)
// period too big potentially can miss queue wrap around

#define HISTOGRAM_BINS              (50+1)

#define QDPETH_BINS_SIZE            16

#define HISTORY_SZ                  64   // historical data on how many pkts, how long ago (multiple of 2)
#define HISTORY_SZ_MASK             (HISTORY_SZ-1)

typedef enum {
    QMON_STATE_DISABLE,
    QMON_STATE_FWQ,
    QMON_STATE_MAX
} qmon_state_t;

typedef struct {
    uint16_t cnt;           // inc by wr and dec by rd
    uint16_t tick_stamp;
} history_rec_t;

// (PR) producer write to Q    (CN) consumer read from Q
typedef struct {
    volatile uint32_t   *CN_PR_INDEX;
    uint16_t            prev_cn_ndx, prev_pr_ndx;
    
    history_rec_t       history[HISTORY_SZ];
    uint16_t            history_cn_ndx, history_pr_ndx;
        
    uint32_t            histogram_bins[HISTOGRAM_BINS];
    uint16_t            qdepth_bins[QDPETH_BINS_SIZE];
    uint16_t            qdepth_max;
    uint16_t            latency_max;

    uint8_t             dbg_cnt_history_too_short;
    uint8_t             dbg_cnt_not_enough_histogram_bins;
    uint32_t            dbg_pr_cnt, dbg_cn_cnt, dbg_bin_cnt;
    uint32_t            dbg_his_oor;  // out of range
} qmon_q_data_t;

typedef struct {
    qmon_state_t        state;
    uint8_t             qmap;                   // for example there are 7 fwq
    uint16_t            tick;
    bcm_timer_user_t    timer;

    qmon_q_data_t       q[CROSSBOW_FWQ_MAX];
} qmon_data_t;

static qmon_data_t *qmon_g;

static inline void _qmon_update_histogram(qmon_q_data_t *q_data, uint16_t cnt, uint16_t elapsed)
{
    if (elapsed>=HISTOGRAM_BINS)
    {
        q_data->histogram_bins[HISTOGRAM_BINS-1] += cnt;
        q_data->dbg_cnt_not_enough_histogram_bins++;
        if (q_data->latency_max < elapsed)
            q_data->latency_max = elapsed;
    }
    else
        q_data->histogram_bins[elapsed] += cnt;
}

static void crossbow_qmon_q_refresh(qmon_q_data_t *q_data)
{
    uint32_t hw_index;
    uint16_t cur_cn_ndx, cur_pr_ndx;
    uint16_t cur_cn_cnt, cur_pr_cnt;
    uint16_t cur_qdepth;
    
    hw_index = (*q_data->CN_PR_INDEX);
    cur_cn_ndx = hw_index >> 16;
    cur_pr_ndx = hw_index & 0xffff;
    cur_cn_cnt = cur_cn_ndx - q_data->prev_cn_ndx;
    cur_pr_cnt = cur_pr_ndx - q_data->prev_pr_ndx;
    cur_qdepth = cur_pr_ndx - cur_cn_ndx;

    if (cur_qdepth)
    {
        int ndx;
        if (q_data->qdepth_max < cur_qdepth)
            q_data->qdepth_max = cur_qdepth;

        for(ndx=0,cur_qdepth>>=1;cur_qdepth; ndx++, cur_qdepth>>=1);
        q_data->qdepth_bins[ndx]++; 
    }
    if (cur_pr_cnt)
    {   // record current wr index, and tick
        history_rec_t *rec = &q_data->history[q_data->history_pr_ndx & HISTORY_SZ_MASK];

        rec->cnt += cur_pr_cnt;     // bump up pkt count
        rec->tick_stamp = qmon_g->tick;

        if ((q_data->history_pr_ndx - q_data->history_cn_ndx) < HISTORY_SZ-2)
            q_data->history_pr_ndx++;
        else
            q_data->dbg_cnt_history_too_short++;    // no space, reuse current entry

        q_data->prev_pr_ndx = cur_pr_ndx;
        q_data->dbg_pr_cnt += cur_pr_cnt;
    }
    if (cur_cn_cnt)
    {
        q_data->dbg_cn_cnt += cur_cn_cnt;
        do {
            history_rec_t *rec = &q_data->history[q_data->history_cn_ndx & HISTORY_SZ_MASK];

            if (cur_cn_cnt < rec->cnt)
            {   // current read slot still has left over
                _qmon_update_histogram(q_data, cur_cn_cnt, qmon_g->tick - rec->tick_stamp);
                rec->cnt -= cur_cn_cnt;
                cur_cn_cnt = 0;
            }
            else if (rec->cnt) // read slot is empty, move to next
            {  
                _qmon_update_histogram(q_data, rec->cnt, qmon_g->tick - rec->tick_stamp);
                cur_cn_cnt -= rec->cnt;
                rec->cnt = 0;
                q_data->history_cn_ndx ++;
            }
            else
            {
                q_data->dbg_his_oor++;
                q_data->dbg_cn_cnt -= cur_cn_cnt;
                break;
            }
        } while (cur_cn_cnt);
        
        q_data->prev_cn_ndx = cur_cn_ndx;
    }
}

static void crossbow_qmon_refresh(void *arg_p)
{
    int ndx;
    
    if (!qmon_g || qmon_g->state == QMON_STATE_DISABLE)
        return;
        
    for (ndx=0; ndx < CROSSBOW_FWQ_MAX; ndx++)
        if (qmon_g->qmap & (1<<ndx))
            crossbow_qmon_q_refresh(&qmon_g->q[ndx]);

    qmon_g->tick++;
}

static int crossbow_qmon_enable(qmon_state_t state, int qmap, int print)
{
    int ndx;
    uint32_t hw_index;

    // QMON_STATE_FWQ
    for (ndx=0; ndx < CROSSBOW_FWQ_MAX; ndx++)
    {
        qmon_q_data_t *q_data;
        if (!(qmap & (1<<ndx))) continue;

        q_data = &qmon_g->q[ndx];
        q_data->CN_PR_INDEX = crossbow_driver_reg_ptr(PFR_FWQ_DDR_RING_PRODUCER_INDEX_i_ARRAY_BASE, ndx);
        hw_index = (*q_data->CN_PR_INDEX);
        q_data->prev_cn_ndx = hw_index >> 16;
        q_data->prev_pr_ndx = hw_index & 0xffff;
    }

    bcm_timer_init(&qmon_g->timer, BCM_TIMER_MODE_PERIODIC, QMON_TIMER_JIFFIES, crossbow_qmon_refresh, NULL );
    bcm_timer_add(&qmon_g->timer, bcm_timer_jiffies() + QMON_TIMER_JIFFIES);

    qmon_g->state = state;
    qmon_g->qmap = qmap;
    if (print) bcm_print("crossbow QMON enabled\n");
    return 0;
}
 
int crossbow_qmon_fwq(int qmap)
{
    if (qmap >=  1 << CROSSBOW_FWQ_MAX)
    {
        __logError("crossbow FWQ max index is %d", CROSSBOW_FWQ_MAX-1);
        return -1;
    }
    if (qmap == 0)
        return crossbow_qmon_disable();

    if (qmon_g && qmon_g->state != QMON_STATE_DISABLE)
        crossbow_qmon_disable();

    qmon_g = kzalloc(sizeof(qmon_data_t), GFP_KERNEL);
    if (!qmon_g)
    {
        __logError("can't allocate qmon structure\n");
        return -1;
    }
    return crossbow_qmon_enable(QMON_STATE_FWQ, qmap, 1);
}

#define QMON_QDATA_PRINT(prompt, format, element, tail) \
    bcm_print(prompt);                                  \
    for (qndx=0; qndx < CROSSBOW_FWQ_MAX; qndx++)       \
        if (qmon_g->qmap & (1<<qndx))                    \
            bcm_print(format, element);                 \
    bcm_print(tail)
#define QMON_QDATA_SET(element, val)                    \
    for (qndx=0; qndx < CROSSBOW_FWQ_MAX; qndx++)       \
        if (qmon_g->qmap & (1<<qndx))                    \
            element = val
#define QMON_QDATA_ADD(element, val)                    \
    for (qndx=0; qndx < CROSSBOW_FWQ_MAX; qndx++)       \
        if (qmon_g->qmap & (1<<qndx))                    \
            element += val

int crossbow_qmon_stats(void)
{
    uint16_t ndx, qndx;
    if (!qmon_g || qmon_g->state == QMON_STATE_DISABLE)
    {
        bcm_print("crossbow QMON is disabled\n");
        return 0;
    }

    bcm_timer_delete(&qmon_g->timer);  // stop updating
    
    bcm_print("crossbow QMON fwq_map=0x%x period & buckets:%dusec x %d tick=%d\n\n", qmon_g->qmap, QMON_TIMER_PERIOD_uSEC, HISTOGRAM_BINS, qmon_g->tick);

    bcm_print("qdepth histogram:\n");
    QMON_QDATA_PRINT("  <= N pkts ","|      q%d", qndx, "\n");

    for (ndx=0; ndx<QDPETH_BINS_SIZE; ndx++)
    {
        bcm_print("      %5d ", 2<<ndx); QMON_QDATA_PRINT("","| %7d", qmon_g->q[qndx].qdepth_bins[ndx], "\n");
    }
    QMON_QDATA_PRINT("  max qdepth","| %7d", qmon_g->q[qndx].qdepth_max, "\n\n");

    bcm_print("pkt latency histogram:\n");
    QMON_QDATA_PRINT("  < N usec ","|      q%d", qndx, "\n");
    QMON_QDATA_SET(qmon_g->q[qndx].dbg_bin_cnt, 0);
    for (ndx=0; ndx<HISTOGRAM_BINS-1; ndx++)
    {
        bcm_print("      %4d ", (ndx+1)*QMON_TIMER_PERIOD_uSEC);
        QMON_QDATA_PRINT("","| %7d", qmon_g->q[qndx].histogram_bins[ndx], "\n");
        QMON_QDATA_ADD(qmon_g->q[qndx].dbg_bin_cnt, qmon_g->q[qndx].histogram_bins[ndx]);
    }
    QMON_QDATA_PRINT("     above ","| %7d",  qmon_g->q[qndx].histogram_bins[HISTOGRAM_BINS-1], "\n");
    QMON_QDATA_PRINT("  max(usec)","| %7d",  qmon_g->q[qndx].latency_max * QMON_TIMER_PERIOD_uSEC, "\n");
    QMON_QDATA_ADD(qmon_g->q[qndx].dbg_bin_cnt, qmon_g->q[qndx].histogram_bins[HISTOGRAM_BINS-1]);
    QMON_QDATA_PRINT("     total ","| %7d",  qmon_g->q[qndx].dbg_bin_cnt, "\n\n");

    QMON_QDATA_PRINT("producerCnt","| %7d",  qmon_g->q[qndx].dbg_pr_cnt, "\n");
    QMON_QDATA_PRINT("consumerCnt","| %7d",  qmon_g->q[qndx].dbg_cn_cnt, "\n");
    QMON_QDATA_PRINT("hisToShort ","| %7d",  qmon_g->q[qndx].dbg_cnt_history_too_short, "\n");
    QMON_QDATA_PRINT("NeedMoreBin","| %7d",  qmon_g->q[qndx].dbg_cnt_not_enough_histogram_bins, "\n");
    QMON_QDATA_PRINT("dbgHisOOR  ","| %7d",  qmon_g->q[qndx].dbg_his_oor, "\n");
    bcm_print("qmon_data_sz=%d bytes\n", sizeof(qmon_data_t));

    { // restart updating
        int qmap = qmon_g->qmap;
        memset(qmon_g, 0, sizeof(qmon_data_t));
        crossbow_qmon_enable(QMON_STATE_FWQ, qmap,0);
    }
    return 0;
}

int crossbow_qmon_disable(void)
{
    if (qmon_g && qmon_g->state != QMON_STATE_DISABLE)
    {
        bcm_timer_delete(&qmon_g->timer);
        qmon_g->state = QMON_STATE_DISABLE;
        udelay(200);
        kfree(qmon_g);
        qmon_g = NULL;
        bcm_print("crossbow QMON disabled\n");
    }
    return 0;
}
