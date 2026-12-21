/*
 * <:copyright-BRCM:2018:proprietary:gpon
 * 
 *    Copyright (c) 2018 Broadcom 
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
#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_ag_egress_tm.h"

#include "pon_sm_common.h"
#include "gpon_logger.h"

#include <linux/bcm_log.h>

extern uint64_t f_default_microsec_timestamping(void);  /* exported from PON logger drv */

PON_BW_MON_GL  gl_bw_mon = {};


/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   tcont_id_2_mac_tcont_id                                                  */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  tcont_id to mac_tcont_id                                                  */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*                                                                            */
/*                                                                            */
/* Input:                                                                     */
/*   tcont_id -                                                               */
/*                                                                            */
/* Output:                                                                    */
/*    mac_tcont_id                                                            */
/*                                                                            */
/******************************************************************************/
static int tcont_id_2_mac_tcont_id (int tcont_id)
{
    return (tcont_id == 0) ? GPON_MAX_TCONT : tcont_id - 1;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   mac_tcont_id_2_tcont_id                                                  */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  mac_tcont_id to tcont_id                                                  */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*                                                                            */
/*                                                                            */
/* Input:                                                                     */
/*   mac_tcont_id -                                                           */
/*                                                                            */
/* Output:                                                                    */
/*    tcont_id                                                                */
/*                                                                            */
/******************************************************************************/
static int mac_tcont_id_2_tcont_id (int mac_tcont_id)
{
    return TCONT_ID_TO_RDPA_WAN_FLOW(mac_tcont_id);
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_egress_tm_stat                                                    */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get from egress_tm num of passed/discarded stats                          */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Get num of discarded stats from egress_tm queue                          */
/*                                                                            */
/* Input:                                                                     */
/*   egress_tm - object handler                                               */
/*   dropped - OUT, ptr to dropped rdpa_stat_t buffer                         */
/*                                                                            */
/* Output:                                                                    */
/*    0: Succ, Others: Fail                                                   */
/*                                                                            */
/******************************************************************************/
static int bw_mon_egress_tm_stat (bdmf_object_handle egress_tm, OUT rdpa_stat_t *passed, OUT rdpa_stat_t *dropped)
{
    rdpa_stat_1way_t stat;
    int rc;
    rdpa_stat_t total_passed = {.packets = 0, .bytes = 0};
    rdpa_stat_t total_dropped = {.packets = 0, .bytes = 0};
    uint8_t num_queues;
    int q_id;

    if (dropped == NULL)
    {
        return -1;
    }

    rc = rdpa_egress_tm_num_queues_get(egress_tm, &num_queues);
    if (rc != 0)
    {
        return -1;
    }

    for (q_id = 0; q_id < num_queues; q_id++)
    {
        rc = rdpa_egress_tm_queue_stat_get (egress_tm, q_id, &stat);
        if (rc == 0)
        {
            total_passed.packets += stat.passed.packets;
            total_passed.bytes += stat.passed.bytes;
            total_dropped.packets += stat.discarded.packets;
            total_dropped.bytes += stat.discarded.bytes;
        }
    }

    memcpy(passed, &total_passed, sizeof(rdpa_stat_t));
    memcpy(dropped, &total_dropped, sizeof(rdpa_stat_t));
    return 0;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_egress_tm_qdrop_fp                                                */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get from egress_tm num of discarded packets                               */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Get num of discarded packets from egress_tm queue                        */
/*                                                                            */
/* Input:                                                                     */
/*   egress_tm - object handler                                               */
/*   context_p - ptr to context information: queue index, threshold etc       */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
static uint32_t bw_mon_egress_tm_qdrop_fp (bdmf_object_handle egress_tm, PON_BW_MON_EVT_CNT_CONTEXT* context_p)
{
    rdpa_stat_t q_pass = {.packets = 0, .bytes = 0};
    rdpa_stat_t q_drop = {.packets = 0, .bytes = 0};

    bw_mon_egress_tm_stat(egress_tm, &q_pass, &q_drop);
    return q_drop.packets;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_egress_tm_q_occ                                                   */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get q occupancy from egress_tm                                            */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Get num of  packets over the threshold from egress_tm queue              */
/*                                                                            */
/* Input:                                                                     */
/*   egress_tm - object handler                                               */
/*   context_p - ptr to context information: threshold etc                    */
/*               if NULL - just return queue occupancy                        */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
static uint32_t bw_mon_egress_tm_q_occ (bdmf_object_handle egress_tm, PON_BW_MON_EVT_CNT_CONTEXT* context_p)
{
    rdpa_stat_t stat;
    int rc;
    uint32_t total = 0;
    uint8_t num_queues;
    rdpa_tm_queue_cfg_t queue_cfg;
    uint32_t threshold;
    int q_id;

    rc = rdpa_egress_tm_num_queues_get(egress_tm, &num_queues);
    if (rc != 0)
    {
        return 0;
    }

    for (q_id = 0; q_id < num_queues; q_id++)
    {
        rc = rdpa_egress_tm_queue_occupancy_get (egress_tm, q_id, &stat);
        if (rc == 0)
        {
            if (context_p)
            {
                if (context_p->thr_in_percents > 0)
                {
                    rdpa_egress_tm_queue_cfg_get(egress_tm, q_id, &queue_cfg);
                    threshold = 
                        (queue_cfg.drop_threshold * context_p->thr_in_percents) / 100;
                }
                else
                {
                    threshold = context_p->threshold;
                }           
                if (stat.bytes > threshold)
                {
                    total += (stat.bytes - threshold);
                }
            }
            else
            {
                total += stat.bytes;
            }
        }
    }
    return total;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_report_event                                                      */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Display stat records on qdrop                                             */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Display BW stat records if packets were discarded in egress_tm queue     */
/*                                                                            */
/* Input:                                                                     */
/*   idx - internal per TCONT state record index 0..3                         */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
static void bw_mon_report_event (int idx)
{
    int curr = atomic_read(&gl_bw_mon.tcont_mon[idx].curr_stat_rec_idx);
    int i;
    int rec_idx;
    struct timespec64 *ts_p;
    uint32_t hours, minutes, sec, usec;

    if (gl_bw_mon.num_rec_to_print > 0)
    {        
        for (i=gl_bw_mon.num_rec_to_print-1; i >= 0 ; i--)
        {
            if (curr >= i)
            {
                rec_idx = curr - i;
            }
            else
            {
                rec_idx = STAT_REC_PER_TCONT + curr - i;
            }
            ts_p = &gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].ts;

            hours = ((unsigned int)ts_p->tv_sec / 3600) % (24);
            minutes = ((unsigned int)ts_p->tv_sec / 60) % (60);
            sec = (unsigned int)ts_p->tv_sec % 60;
            usec = ts_p->tv_nsec / 1000;


            /*
             * The output below appears only if enabled by GPON MAC driver CLI
             * or via gponctl utility
             * so we could print it by printk() - no need to disable this output
             * by some mechanism
             */
            if (gl_bw_mon.is_gpon)  
            {
                /* 
                    average alloc size cannot be computed for GPON MAC - it doesn't count
                    number of allocations
                */
                printk (">> Time: %.2u:%.2u:%.2u:%.06u" 
                    " timestamp  %lld, avg us rate %lld bit/s above threshold %lld packets", 
                    hours, minutes, sec, usec, 
                    gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].timestamp,
                    gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].avg_us_rate,
                    gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].above_thr_or_dropped_pkt);  
            }
            else
            {
                printk(">> Time: %.2u:%.2u:%.2u:%.06u" 
                    " timestamp  %lld, avg us rate %lld bit/s avg alloc size %lld  above threshold %lld packets", 
                    hours, minutes, sec, usec, 
                    gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].timestamp,
                    gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].avg_us_rate,
                    gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].avg_alloc_size,
                    gl_bw_mon.tcont_mon[idx].stat_rec_p[rec_idx].above_thr_or_dropped_pkt);  
            }
        }
    }

    if ((gl_bw_mon.report_type == bw_mon_qdrop) && (gl_bw_mon.packets_drop_cb != NULL))
    {
        (*gl_bw_mon.packets_drop_cb) (mac_tcont_id_2_tcont_id(gl_bw_mon.cnt_2_tcont_map[idx]));
    }

    if ((gl_bw_mon.report_type == bw_mon_q_occ) && (gl_bw_mon.queue_occupancy_cb != NULL))
    {
        (*gl_bw_mon.queue_occupancy_cb) (mac_tcont_id_2_tcont_id(gl_bw_mon.cnt_2_tcont_map[idx]));
    }

}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_collect_cnt_for_tcont                                             */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Stat counters read                                                        */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   The function reads per TCONT counters and stores them in                 */
/*   stat record                                                              */
/*                                                                            */
/* Input:                                                                     */
/*   idx - internal per TCONT state record index 0..4                         */
/*                                                                            */
/* Output:                                                                    */
/*    PON_NO_ERROR  on success or                                             */
/*    PON_ERROR_DRIVER_ERROR in case of HAL function failure                  */
/*                                                                            */
/******************************************************************************/
static PON_ERROR_DTE bw_mon_collect_cnt_for_tcont (int idx)
{
    uint32_t  bw_cnt;
    uint16_t  num_allocs;
    uint64_t  avg_rate;
    uint64_t  avg_alloc_size;
    uint64_t  q_occ = 0;
    rdpa_stat_t q_pass = {.packets = 0, .bytes = 0};
    rdpa_stat_t q_drop = {.packets = 0, .bytes = 0};
    PON_ERROR_DTE rc;
    uint32_t curr_stat_rec_idx = atomic_read(&gl_bw_mon.tcont_mon[idx].curr_stat_rec_idx);
    PON_BW_MON_STAT_REC *curr_start_rec_p = &gl_bw_mon.tcont_mon[idx].stat_rec_p[curr_stat_rec_idx];

    rc = (*gl_bw_mon.access_funcs.get_total_bw_cnt_fp) (idx, &bw_cnt);

    if (rc != PON_NO_ERROR)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "UBM: Failed to read total_bw counter index=%d rc=%d\n", idx, rc);
        return PON_ERROR_DRIVER_ERROR;
    }
    rc = (*gl_bw_mon.access_funcs.get_total_alloc_num_cnt_fp) (idx, &num_allocs);
    if (rc != PON_NO_ERROR)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "UBM: Failed to read total_alloc_num counter index=%d rc=%d\n", idx, rc);
        return PON_ERROR_DRIVER_ERROR;
    }

    /* 1000000 for usec to sec(sampling_period), ULL for calculating in uint64_t */
    /* Note: multiply all before divide */
    avg_rate = div_u64(bw_cnt * 8 * 1000000ULL, gl_bw_mon.sampling_period); /* in bits/sec */

    if (num_allocs)
    {
        avg_alloc_size = bw_cnt / num_allocs;  /* in bytes */
    } /* GPON MAC doesn't support number of granted allocations counter */
    else
    {
        avg_alloc_size = 0;
    }

    ktime_get_real_ts64 (&(curr_start_rec_p->ts));
    curr_start_rec_p->num_of_allocs = num_allocs;
    curr_start_rec_p->timestamp = f_default_microsec_timestamping();
    curr_start_rec_p->avg_us_rate = avg_rate;
    curr_start_rec_p->avg_alloc_size = avg_alloc_size;

    if (gl_bw_mon.bw_mon_evt_cnt_fp)
    {
        curr_start_rec_p->above_thr_or_dropped_pkt = 
            (*gl_bw_mon.bw_mon_evt_cnt_fp) (gl_bw_mon.tcont_mon[idx].egress_tm_obj, &gl_bw_mon.context);
    }
    else
    {
        curr_start_rec_p->above_thr_or_dropped_pkt = 0;
    }

    if (curr_start_rec_p->above_thr_or_dropped_pkt)
    {
        if (gl_bw_mon.tcont_mon[idx].holdoff_cnt == 0)
        {
            bw_mon_report_event (idx);
            gl_bw_mon.tcont_mon[idx].holdoff_cnt =
                gl_bw_mon.holdoff_time_in_ticks;
        }
    }

    q_occ = bw_mon_egress_tm_q_occ (gl_bw_mon.tcont_mon[idx].egress_tm_obj, NULL);
    curr_start_rec_p->queue_occ = q_occ;

    bw_mon_egress_tm_stat (gl_bw_mon.tcont_mon[idx].egress_tm_obj, &q_pass, &q_drop);
    if ((gl_bw_mon.tcont_mon[idx].prev_qpass_packets == 0) && 
        (gl_bw_mon.tcont_mon[idx].prev_qpass_bytes == 0)) /* the first read */
    {
        curr_start_rec_p->queue_occ_delta = 0;
        curr_start_rec_p->queue_pass_pkt = 0;
        curr_start_rec_p->queue_pass_byte = 0;
        curr_start_rec_p->queue_drop_pkt = 0;
        curr_start_rec_p->queue_drop_byte = 0;
    }
    else
    {
        curr_start_rec_p->queue_occ_delta = q_occ - gl_bw_mon.tcont_mon[idx].prev_queue_occ;
        curr_start_rec_p->queue_pass_pkt = RDPA_EGRESS_TM_STATS_DIFF_PACKETS(q_pass.packets, gl_bw_mon.tcont_mon[idx].prev_qpass_packets);
        curr_start_rec_p->queue_pass_byte = RDPA_EGRESS_TM_STATS_DIFF_BYTES(q_pass.bytes, gl_bw_mon.tcont_mon[idx].prev_qpass_bytes);
        curr_start_rec_p->queue_drop_pkt = RDPA_EGRESS_TM_STATS_DIFF_PACKETS(q_drop.packets, gl_bw_mon.tcont_mon[idx].prev_qdrop_packets);
        curr_start_rec_p->queue_drop_byte = RDPA_EGRESS_TM_STATS_DIFF_BYTES(q_drop.bytes, gl_bw_mon.tcont_mon[idx].prev_qdrop_bytes);
    }

    gl_bw_mon.tcont_mon[idx].prev_queue_occ = q_occ;
    gl_bw_mon.tcont_mon[idx].prev_qpass_packets = q_pass.packets;
    gl_bw_mon.tcont_mon[idx].prev_qpass_bytes = q_pass.bytes;
    gl_bw_mon.tcont_mon[idx].prev_qdrop_packets = q_drop.packets;
    gl_bw_mon.tcont_mon[idx].prev_qdrop_bytes = q_drop.bytes;

    if (gl_bw_mon.tcont_mon[idx].holdoff_cnt)
    {
        gl_bw_mon.tcont_mon[idx].holdoff_cnt --;   
    }

    curr_stat_rec_idx++;

    if (curr_stat_rec_idx >= STAT_REC_PER_TCONT) /* reach end */
    {
        curr_stat_rec_idx = 0; /* back to start */
    }

    atomic_set(&gl_bw_mon.tcont_mon[idx].curr_stat_rec_idx, curr_stat_rec_idx);

    return PON_NO_ERROR;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_restart_timer                                                     */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Restart timer                                                             */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Restart UBM timer                                                        */
/*                                                                            */
/* Input:                                                                     */
/*   N/A                                                                      */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
static void bw_mon_restart_timer (void)
{
    ext_timer_set_period (gl_bw_mon.bw_mon_tmr, gl_bw_mon.sampling_period);
    ext_timer_start (gl_bw_mon.bw_mon_tmr);
}


/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_timer_cb                                                          */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Timer callback                                                            */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Starts tasklet                                                           */
/*                                                                            */
/* Input:                                                                     */
/*   parameter - internal per TCONT state record index 0..4                   */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
static void bw_mon_timer_cb (unsigned long parameter)
{
    tasklet_hi_schedule (&gl_bw_mon.bw_mon_tasklet);
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_tasklet_cb                                                          */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Tasklet callback                                                            */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Activated on timer expiration. Calls stats collection for each           */
/*   configured TCONT                                                         */
/*                                                                            */
/* Input:                                                                     */
/*   parameter - internal per TCONT state record index 0..4                   */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
static void bw_mon_tasklet_cb (unsigned long parameter)
{
    int idx;
    PON_ERROR_DTE rc;

    for (idx=0; idx<gl_bw_mon.tcont_bw_mon_num; idx++)
    {
        if (atomic_read(&gl_bw_mon.tcont_mon[idx].enabled))
        {
            rc = bw_mon_collect_cnt_for_tcont(idx);
            if (rc != PON_NO_ERROR)
            {
                break;
            }
        }
    }
    /*
        stop stat collection if error detected, otherwise restart timer
     */   
    if (rc == PON_NO_ERROR) 
    {
        bw_mon_restart_timer ();
    }
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_low_level_setup                                                   */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Set pointers to HAL functions                                             */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Set pointers to HAL functions                                            */
/*                                                                            */
/* Input:                                                                     */
/*   acc_p - ptr to struct with HAL functions ptrs                            */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
void bw_mon_low_level_setup (PON_BW_MON_LL_ACC *acc_p)
{
  memcpy (&gl_bw_mon.access_funcs, acc_p, sizeof(PON_BW_MON_LL_ACC));
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_init                                                              */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Init routine                                                              */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Initialize BW monitor statistics collection                              */
/*   stat record                                                              */
/*                                                                            */
/* Input/Output:                                                              */
/*   period_in_usec - stat collection period in usec                          */
/* Input:                                                                     */
/*   log_item       - GPON logger identifier to be used by BW Mon             */
/*   is_gpon        - BDMF_TRUE for GPON MAC                                  */
/*                                                                            */
/* Output:                                                                    */
/*    PON_NO_ERROR  on success or                                             */
/*    PON_ERROR_OS_ERROR in case of memory allocation failure                 */
/*    PON_ERROR_INVALID_STATE in case of double enable                        */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_init (uint32_t *period_in_usec, LOGGER_ITEM_ID log_item, 
    bdmf_boolean is_gpon)
{
    if (gl_bw_mon.is_enabled)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_GPON, "UBM: already enabled with period(%u usec)!, do nothing!\n", 
            gl_bw_mon.sampling_period);
        *period_in_usec = gl_bw_mon.sampling_period;
        return PON_ERROR_INVALID_STATE;
    }

    if (is_gpon)
    {
        gl_bw_mon.tcont_bw_mon_num = TCONT_BW_MON_NUM_GPON;
    }
    else
    {
        gl_bw_mon.tcont_bw_mon_num = TCONT_BW_MON_NUM_XGPON;
    }

    /* start statistics collection timer */
    tasklet_init(&gl_bw_mon.bw_mon_tasklet, bw_mon_tasklet_cb, (unsigned long)0);

    gl_bw_mon.bw_mon_tmr = ext_timer_alloc_only(-1, &bw_mon_timer_cb, 0);

    if (gl_bw_mon.bw_mon_tmr < 0)
    {
        return PON_HW_TIMER_IS_NOT_INITIALIZED;      
    }

    gl_bw_mon.sampling_period = *period_in_usec;
    gl_bw_mon.logger_item_id = log_item; 
    gl_bw_mon.is_gpon = is_gpon;
    gl_bw_mon.evt_detect_mode = PON_BW_NONE;

    bw_mon_restart_timer ();

    gl_bw_mon.is_enabled = BDMF_TRUE;

    return PON_NO_ERROR;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_destroy                                                           */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Shutdown                                                                  */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Stop BW monitor stat collection and cleanup                              */
/*                                                                            */
/* Input:                                                                     */
/*  N/A                                                                       */
/*                                                                            */
/* Output:                                                                    */
/*    PON_NO_ERROR  on success or                                             */
/*    PON_ERROR_INVALID_STATE in case of double disable                       */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_destroy (void)
{
    int i;

    if (!gl_bw_mon.is_enabled)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_GPON, "UBM: not enabled, do nothing!\n");
        return PON_ERROR_INVALID_STATE;
    }

    /* disable tcont_mon if it is still enabled */
    for (i = 0; i < gl_bw_mon.tcont_bw_mon_num; i++)
    {
        if (atomic_read(&gl_bw_mon.tcont_mon[i].enabled))
        {
            bw_mon_set_tcont (gl_bw_mon.tcont_mon[i].tcont_id, BDMF_FALSE);
        }
    }

    /* stop timer */
    ext_timer_stop (gl_bw_mon.bw_mon_tmr);
    ext_timer_free (gl_bw_mon.bw_mon_tmr);

    gl_bw_mon.sampling_period = 0;
    gl_bw_mon.holdoff_time_in_ticks = 0;
    gl_bw_mon.holdoff_time_in_usec = 0;
    gl_bw_mon.num_rec_to_print = 0;
    gl_bw_mon.is_enabled = BDMF_FALSE;

    return PON_NO_ERROR;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_set_qdrop_reporting                                               */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Print stat recs on qdrop                                                  */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Enable stat records print when packet drop in egress_tm queue            */
/*   is detected                                                              */
/*                                                                            */
/* Input:                                                                     */
/*  holdoff_time_in_usec - how much time not to print after single event      */
/*  rec_to_print - how many records to print                                  */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
void bw_mon_set_qdrop_reporting(uint32_t holdoff_time_in_usec, uint32_t rec_to_print,
    bw_mon_event_cb cb)
{
    if (!gl_bw_mon.is_enabled || gl_bw_mon.sampling_period == 0)
    {
        BCM_LOG_NOTICE(BCM_LOG_ID_GPON, "UBM: not enabled, do nothing!\n");
        return;
    }
    gl_bw_mon.holdoff_time_in_ticks = holdoff_time_in_usec / gl_bw_mon.sampling_period;
    gl_bw_mon.holdoff_time_in_usec = holdoff_time_in_usec;

    if (gl_bw_mon.holdoff_time_in_ticks > 0)
    {
        gl_bw_mon.bw_mon_evt_cnt_fp = bw_mon_egress_tm_qdrop_fp;
        gl_bw_mon.num_rec_to_print = rec_to_print;
        gl_bw_mon.packets_drop_cb = cb;
        gl_bw_mon.report_type = bw_mon_qdrop;
        gl_bw_mon.context.threshold = 0;  /* threshold is set to 0 - any drop event should be reported */
    }
    else
    {
        gl_bw_mon.bw_mon_evt_cnt_fp = NULL;
        gl_bw_mon.num_rec_to_print = 0;
        gl_bw_mon.packets_drop_cb = NULL;
    }
    gl_bw_mon.evt_detect_mode = PON_BW_QDROP;
}

/******************************************************************************/
/*                                                                            */
/* Name:  bw_mon_set_q_occ_reporting                                          */
/*                                                                            */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Print stat recs on qdrop                                                  */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Enable stat records print when packet drop in egress_tm queue            */
/*   is detected                                                              */
/*                                                                            */
/* Input:                                                                     */
/*  holdoff_time_in_usec - how much time not to print after single event      */
/*  rec_to_print - how many records to print                                  */
/*  thr_in_bytes - queue occupancy threshold in bytes                         */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
void bw_mon_set_q_occ_reporting(uint32_t holdoff_time_in_usec, uint32_t rec_to_print,
    bw_mon_event_cb cb, uint32_t thr_in_bytes, uint32_t thr_in_percents)
{
    gl_bw_mon.holdoff_time_in_ticks = holdoff_time_in_usec / gl_bw_mon.sampling_period;

    if (gl_bw_mon.holdoff_time_in_ticks > 0)
    {
        gl_bw_mon.bw_mon_evt_cnt_fp = bw_mon_egress_tm_q_occ;
        gl_bw_mon.num_rec_to_print = rec_to_print;
        gl_bw_mon.queue_occupancy_cb = cb;
        gl_bw_mon.report_type = bw_mon_q_occ;        
        gl_bw_mon.context.threshold = thr_in_bytes;  
        if (thr_in_percents > 0)
        {
            gl_bw_mon.context.thr_in_percents = thr_in_percents;
            gl_bw_mon.context.threshold = 0;
        }
    }
    else
    {
        gl_bw_mon.bw_mon_evt_cnt_fp = NULL;
        gl_bw_mon.num_rec_to_print = 0;
        gl_bw_mon.queue_occupancy_cb = NULL;
    }
    gl_bw_mon.evt_detect_mode = PON_BW_QOCC;
}

#define _tcont_chan_get(tcont_id, channel) \
    if (tcont_id > 0) \
        channel = tcont_id - 1; \
    else  \
        channel = RDPA_MAX_TCONT - 1;

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_set_tcont                                                         */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Enable/disable BW stats collection for TCONT                              */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Enable/disable BW stats collection for TCONT                             */
/*                                                                            */
/* Input:                                                                     */
/*  tcont_id - 0 .. 40                                                        */
/*  collect_stat - BDMF_TRUE - enable, BDMF_FALSE -disable                    */
/*                                                                            */
/*    Return code:                                                            */
/*    PON_NO_ERROR  on success or                                             */
/*    PON_ERROR_NOT_ENOUGH_MEMORY if configuring more than 4 T-CONTs          */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_set_tcont (PON_TCONT_ID_DTE tcont_id, bdmf_boolean collect_stat)
{
    /* find free counter */
    int i;
    int rc = PON_ERROR_NOT_ENOUGH_MEMORY;
    int mac_tcont_id = tcont_id_2_mac_tcont_id(tcont_id);

    if (!gl_bw_mon.is_enabled)   /* not initialized */
    {
        return PON_ERROR_SW_NOT_INITIALIZED;
    }

    if (gl_bw_mon.is_gpon)
    {
        /*
        * Look up free entry in counters map
        *
        * TCONT numbering in MAC differs from that of RDPA
        */

        for (i = 0; i < gl_bw_mon.tcont_bw_mon_num; i++)
        {
            if (collect_stat)  /* look for free entry to use */
            {
                if ((!atomic_read(&gl_bw_mon.tcont_mon[i].enabled)) ||
                    /* the T-CONT is already enabled */ 
                    (gl_bw_mon.tcont_mon[i].tcont_id == tcont_id)) 
                break;
            }
            else
            {
                /* look for tcont_id */
                if (gl_bw_mon.tcont_mon[i].tcont_id == tcont_id)
                {
                    break;
                }
            }
        }
    }
    else /* XGPON modes - direct mapping of TCONTs 0..7 to counters */
    {
        i = mac_tcont_id;
    }

    if (i >= gl_bw_mon.tcont_bw_mon_num) /* no such entry */
    {
        return rc;
    }

    /*
      Set BW Monitor for TCONT
    */
    if (collect_stat) /* enable stats collection */
    {
        /* already enabled, do nothing */
        if (atomic_read(&gl_bw_mon.tcont_mon[i].enabled))
        {
            BCM_LOG_NOTICE(BCM_LOG_ID_GPON, "UBM: already enabled on tcont_id(%d), do nothing!\n", tcont_id);
            return PON_NO_ERROR;
        }

        BCM_LOG_DEBUG(BCM_LOG_ID_GPON, "UBM: enable tcont_id(%d)\n", tcont_id);

        gl_bw_mon.tcont_mon[i].tcont_id = tcont_id ;  
        BUG_ON(gl_bw_mon.tcont_mon[i].stat_rec_p);
        gl_bw_mon.tcont_mon[i].stat_rec_p = kzalloc(sizeof(PON_BW_MON_STAT_REC) * STAT_REC_PER_TCONT, GFP_KERNEL);
        if (!gl_bw_mon.tcont_mon[i].stat_rec_p)
        {
            return PON_ERROR_NOT_ENOUGH_MEMORY;
        }

        atomic_set(&gl_bw_mon.tcont_mon[i].curr_stat_rec_idx, 0);
        gl_bw_mon.tcont_mon[i].prev_queue_occ = 0;
        gl_bw_mon.tcont_mon[i].prev_qpass_packets = 0;
        gl_bw_mon.tcont_mon[i].prev_qpass_bytes = 0;
        gl_bw_mon.tcont_mon[i].prev_qdrop_packets = 0;
        gl_bw_mon.tcont_mon[i].prev_qdrop_bytes = 0;
        gl_bw_mon.tcont_mon[i].holdoff_cnt = gl_bw_mon.holdoff_time_in_ticks;
        gl_bw_mon.cnt_2_tcont_map[i] = mac_tcont_id;
        gl_bw_mon.tcont_2_cnt_map[tcont_id] = i;
        
        rc = rdpa_tcont_get (tcont_id, &gl_bw_mon.tcont_mon[i].tcont_obj);
        if (rc < 0)
        {
            KFREE_AND_NULL(gl_bw_mon.tcont_mon[i].stat_rec_p);
            return rc;
        }
        rc = rdpa_tcont_egress_tm_get (gl_bw_mon.tcont_mon[i].tcont_obj, 
            &gl_bw_mon.tcont_mon[i].egress_tm_obj);  
        if (rc < 0)      
        {
            bdmf_put (gl_bw_mon.tcont_mon[i].tcont_obj);
            KFREE_AND_NULL(gl_bw_mon.tcont_mon[i].stat_rec_p);
            return rc;
        }

         _tcont_chan_get (tcont_id, gl_bw_mon.tcont_mon[i].tcont_channel);

         /* set enable at the end when everything is ready for bw_mon_tasklet_cb */
         atomic_set(&gl_bw_mon.tcont_mon[i].enabled, BDMF_TRUE);

    }
    else   /* disable stats collection */
    {
        /* already disabled, do nothing */
        if (!atomic_read(&gl_bw_mon.tcont_mon[i].enabled))
        {
            BCM_LOG_NOTICE(BCM_LOG_ID_GPON, "UBM: already disabled on tcont_id(%d), do nothing!\n", tcont_id);
            return PON_NO_ERROR;
        }

        BCM_LOG_DEBUG(BCM_LOG_ID_GPON, "UBM: disable tcont_id(%d)\n", tcont_id);

        /* set disable at the beginning before destroying anything for bw_mon_tasklet_cb */
        atomic_set(&gl_bw_mon.tcont_mon[i].enabled, BDMF_FALSE);

        gl_bw_mon.tcont_mon[i].tcont_id =  (PON_TCONT_ID_DTE) 0; 
        gl_bw_mon.cnt_2_tcont_map[i] = (PON_TCONT_ID_DTE) 0;
        gl_bw_mon.tcont_2_cnt_map[tcont_id] = -1;
        KFREE_AND_NULL(gl_bw_mon.tcont_mon[i].stat_rec_p);

        if (gl_bw_mon.tcont_mon[i].tcont_obj)
        {
            bdmf_put (gl_bw_mon.tcont_mon[i].tcont_obj);
            gl_bw_mon.tcont_mon[i].tcont_obj = NULL;
        }

        rc = PON_NO_ERROR;
    }
    /*
     * In HAL function that sets tcont --> counter mapping receives as parameters
     * four tcont_ids: tcont for counter set  #1, tcont for counter set  #2 ... 
     */
    (*gl_bw_mon.access_funcs.tcont_to_cnt_map_fp) (gl_bw_mon.cnt_2_tcont_map[0],
        gl_bw_mon.cnt_2_tcont_map[1], gl_bw_mon.cnt_2_tcont_map[2], gl_bw_mon.cnt_2_tcont_map[3]);

    return rc;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_start_stat_rec_display                                            */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Prepare for stat records display                                          */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Create snapshot of statistics database                                   */
/*                                                                            */
/* Input:                                                                     */
/*  tcont_id - 0 .. 40                                                        */
/*                                                                            */
/* Output:                                                                    */
/*    PON_NO_ERROR  on success or                                             */
/*    PON_ERROR_OS_ERROR in case of memory alloc failure                      */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_start_stat_rec_display(PON_TCONT_ID_DTE tcont_id)
{
    int cnt_id = gl_bw_mon.tcont_2_cnt_map[tcont_id];
    uint32_t curr_stat_rec_idx = atomic_read(&gl_bw_mon.tcont_mon[cnt_id].curr_stat_rec_idx);
    int stat_data_size = sizeof(PON_BW_MON_STAT_REC) * STAT_REC_PER_TCONT;

    if (!atomic_read(&gl_bw_mon.tcont_mon[cnt_id].enabled) || 
        (gl_bw_mon.tcont_mon[cnt_id].tcont_id != tcont_id))
    {
        return PON_ERROR_INVALID_OBJECT;
    }
    gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p = 
        kmalloc(stat_data_size, GFP_KERNEL);
    if (!gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p)
    {
        goto cleanup;
    }
    gl_bw_mon.tcont_mon[cnt_id].first_disp_stat_rec_idx = curr_stat_rec_idx;
    gl_bw_mon.tcont_mon[cnt_id].curr_disp_stat_rec_idx = curr_stat_rec_idx;
    memcpy (gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p, 
        gl_bw_mon.tcont_mon[cnt_id].stat_rec_p, stat_data_size);          

    return PON_NO_ERROR;

cleanup:    
    if (gl_bw_mon.tcont_mon[cnt_id].stat_rec_p)
    {
        kfree (gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p); 
    }
    return PON_ERROR_OS_ERROR; 
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_stop_stat_rec_display                                             */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Complete stat records display                                             */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Free memory used for stat records snapshot                               */
/*                                                                            */
/* Input:                                                                     */
/*  tcont_id - 0 .. 40                                                        */
/*                                                                            */
/* Output:                                                                    */
/*     N/A                                                                    */
/*                                                                            */
/******************************************************************************/
void bw_mon_stop_stat_rec_display(PON_TCONT_ID_DTE tcont_id)
{
    int cnt_id = gl_bw_mon.tcont_2_cnt_map[tcont_id];

    gl_bw_mon.tcont_mon[cnt_id].first_disp_stat_rec_idx = 0;
    gl_bw_mon.tcont_mon[cnt_id].curr_disp_stat_rec_idx = 0;

    kfree (gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p);
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_get_1st_stat_rec_4_display                                        */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get ptr to current stat record for disaplay                               */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Get ptr to current stat record for disaplay                              */
/*                                                                            */
/* Input:                                                                     */
/*  tcont_id - 0 .. 40                                                        */
/*  stat_rec_pp ptr to stat rec ptr                                           */
/*                                                                            */
/* Output:                                                                    */
/*    PON_NO_ERROR  on success or                                             */
/*    PON_ERROR_OS_ERROR - no snapshot allocated                              */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_get_1st_stat_rec_4_display(PON_TCONT_ID_DTE tcont_id, PON_BW_MON_STAT_REC **stat_rec_pp)
{
    int cnt_id = gl_bw_mon.tcont_2_cnt_map[tcont_id];

    if (gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p)
    {
        *stat_rec_pp = 
            &gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p[gl_bw_mon.tcont_mon[cnt_id].first_disp_stat_rec_idx];
        return PON_NO_ERROR;
    }
    else
    {
        *stat_rec_pp = NULL;
        return PON_ERROR_OS_ERROR;  
    }
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_get_next_stat_rec_4_display                                       */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get ptr to next stat record for disaplay                                  */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Get ptr for next stat record for disaplay                                */
/*                                                                            */
/* Input:                                                                     */
/*  tcont_id - 0 .. 40                                                        */
/*  stat_rec_p ptr to stat rec                                                */
/*                                                                            */
/* Output:                                                                    */
/*    PON_NO_ERROR  on success or                                             */
/*    PON_ERROR_OS_ERROR - no snapshot allocated                              */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_get_next_stat_rec_4_display(PON_TCONT_ID_DTE tcont_id, PON_BW_MON_STAT_REC **stat_rec_pp)
{
    int cnt_id = gl_bw_mon.tcont_2_cnt_map[tcont_id];

    if (gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p)
    {
        /* going back from current record */
        gl_bw_mon.tcont_mon[cnt_id].curr_disp_stat_rec_idx = (gl_bw_mon.tcont_mon[cnt_id].curr_disp_stat_rec_idx == 0)?
            STAT_REC_PER_TCONT - 1 : gl_bw_mon.tcont_mon[cnt_id].curr_disp_stat_rec_idx - 1 ;

        *stat_rec_pp = 
            &gl_bw_mon.tcont_mon[cnt_id].stat_rec_backup_p[gl_bw_mon.tcont_mon[cnt_id].curr_disp_stat_rec_idx];
        return PON_NO_ERROR;
    }
    else
    {
        *stat_rec_pp = NULL;
        return PON_ERROR_OS_ERROR;  
    }
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_get_status                                                        */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get ptr to global data                                                    */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   To be used by CLI commands                                               */
/*                                                                            */
/* Input:                                                                     */
/*                                                                            */
/* Output:                                                                    */
/*    gl_data_p - ptr to BW monitor global data                               */
/*                                                                            */
/******************************************************************************/
void bw_mon_get_status (PON_BW_MON_GL **gl_data_p)
{
  *gl_data_p = &gl_bw_mon;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_gpon_mode                                                         */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  accessor to is_gpon field                                                 */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*                                                                            */
/*                                                                            */
/* Input:                                                                     */
/*                                                                            */
/* Output:                                                                    */
/*    BDMF_TRUE if BW_MON operates at GPON_MAC, BDMF_FALSE otherwise          */
/*                                                                            */
/******************************************************************************/
bdmf_boolean bw_mon_gpon_mode (void)
{
    return gl_bw_mon.is_gpon;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_get_stats                                                         */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get stat recs up to current one                                           */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*                                                                            */
/*                                                                            */
/* Input:                                                                     */
/*                                                                            */
/* Output:                                                                    */
/*    return code                                                             */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_get_stats (uint32_t tcont_id,
    uint64_t timestamp, uint32_t num_rec, PON_BW_MON_STAT_REC *pRec,
    uint32_t *num_read_rec)
{
    int cnt_id = -1;
    PON_BW_MON_STAT_REC *rec_p = NULL;
    uint32_t curr_stat_rec_idx;
    uint32_t read_start;
    uint32_t num_to_read = num_rec;
    uint32_t num_read_1 = 0;
    uint32_t num_read_2 = 0;

    if (tcont_id > PON_TCONT_ID_DTE_HIGH)
    {
        return PON_ERROR_INVALID_OBJECT;
    }

    cnt_id = gl_bw_mon.tcont_2_cnt_map[tcont_id];

    if ((cnt_id == -1) || (cnt_id >= (int)gl_bw_mon.tcont_bw_mon_num))
    {
        return PON_ERROR_INVALID_OBJECT;
    }

    if ((atomic_read(&gl_bw_mon.tcont_mon[cnt_id].enabled) == BDMF_FALSE) ||
        (gl_bw_mon.tcont_mon[cnt_id].tcont_id != tcont_id) )
    {
        return PON_ERROR_INVALID_OBJECT;
    }

    if (num_to_read > STAT_REC_PER_TCONT)
    {
        num_to_read = STAT_REC_PER_TCONT;
    }

    curr_stat_rec_idx = atomic_read(&gl_bw_mon.tcont_mon[cnt_id].curr_stat_rec_idx);

    if (curr_stat_rec_idx >= num_to_read)
    {
        read_start = curr_stat_rec_idx - num_to_read;
    }
    else
    {
        rec_p = &gl_bw_mon.tcont_mon[cnt_id].stat_rec_p[curr_stat_rec_idx];

        /* 
        ** Case 1, all records in the buffer are valid
        ** Case 2, only part of records in buffer are valid. 
        ** For example, the records buffer size is 1000, in the FIRST round, only records with idx < curr_stat_rec_idx has been filled with valid UBM records, 
        ** records with idx >= curr_stat_rec_idx is still empty(invalid).
        */
        if (likely(rec_p->timestamp != 0) && likely(rec_p->ts.tv_sec != 0)) /* case 1, here the timestamp is re-used to check if the records is valid */
        {
            read_start = STAT_REC_PER_TCONT - (num_to_read - curr_stat_rec_idx);
        }
        else /* case 2 */
        {
            read_start = 0;
            num_to_read = curr_stat_rec_idx;
        }
    }

    /* filter old stat records out if last_timestamp is specified */
    if (timestamp != 0)
    {
        while (num_to_read > 0)
        {
            if (gl_bw_mon.tcont_mon[cnt_id].stat_rec_p[read_start].timestamp > timestamp)
            {
                break;
            }

            num_to_read--;
            read_start++;
            if (read_start >= STAT_REC_PER_TCONT) /* reach end */
            {
                read_start = 0; /* back to start */
            }
        }
    }

    if (num_to_read == 0)
    {
        goto exit;
    }

    if (read_start < curr_stat_rec_idx)
    {
         memcpy (pRec, &gl_bw_mon.tcont_mon[cnt_id].stat_rec_p[read_start],
            sizeof (PON_BW_MON_STAT_REC) * num_to_read);
    }
    else
    {
        num_read_1 = STAT_REC_PER_TCONT - read_start;
        num_read_2 = num_to_read - num_read_1;
        memcpy (pRec, &gl_bw_mon.tcont_mon[cnt_id].stat_rec_p[read_start], num_read_1 * sizeof (PON_BW_MON_STAT_REC));
        memcpy (pRec + num_read_1, &gl_bw_mon.tcont_mon[cnt_id].stat_rec_p[0], num_read_2 * sizeof (PON_BW_MON_STAT_REC));
    }    

exit:

    *num_read_rec = num_to_read;
    return PON_NO_ERROR;
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_link_start_bw_recording                                           */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Start routine                                                             */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Start Link BW monitor(BWmap recorder)                                    */
/*                                                                            */
/* Input:                                                                     */
/*   stop_mode -  0 - stop when memory is full, 1 - stop on map end           */
/*   rcd_mode  -  0 - all_accesses, 1 - onu_accesses, 2 - specific_access     */
/*   alloc_id  -  alloc id to be record in case rcdmode=specific_access       */
/*                                                                            */
/* Output:                                                                    */
/*   return code                                                              */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_link_start_bw_recording (bdmf_boolean stop_mode, uint32_t rcd_mode, uint16_t alloc_id)
{
    PON_ERROR_DTE rc;

    rc = (*gl_bw_mon.access_funcs.start_bw_recording_fp) (stop_mode, rcd_mode, alloc_id);

    return rc; 
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_link_stop_bw_recording                                            */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Stop routine                                                              */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Stop Link BW monitor(BWmap recorder)                                     */
/*                                                                            */
/* Input:                                                                     */
/*   N/A                                                                      */
/*                                                                            */
/* Output:                                                                    */
/*   return code                                                              */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_link_stop_bw_recording (void)
{
    PON_ERROR_DTE rc;

    rc = (*gl_bw_mon.access_funcs.stop_bw_recording_fp) ();

    return rc; 
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_link_get_stats                                                    */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Get BW mon Link stats routine                                             */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Estimate PON Link total BW according to BWmap scan records               */
/*                                                                            */
/* Input:                                                                     */
/*   stack_mode - PON_MAC_MODE                                                */
/*                                                                            */
/* Output:                                                                    */
/*    PON_NO_ERROR with PON_BW_MON_LINK_STATS on success or                   */
/*    PON_ERROR_INVALID_STATE in case of the scan not done or                 */
/*    Other error code                                                        */
/*                                                                            */
/******************************************************************************/
PON_ERROR_DTE bw_mon_link_get_stats (PON_MAC_MODE stack_mode, PON_BW_MON_LINK_STATS *stats)
{
#define GRANT_SIZE_TO_RATE(sz) div_u64((sz) * grant_size_unit * 8 * 1000000, ds_frame_num * 125)

    PON_ERROR_DTE rc;
    PON_ACCESS pon_access = {.gpon_access = NULL, .ngpon_access = NULL};
    int access_read_num;
    void *access_array = NULL;
    size_t len;
    uint64_t total_grant_size_pure = 0;
    uint64_t total_grant_size_mixed = 0;
    uint64_t grant_size_fec_on = 0;
    uint64_t grant_size_fec_off = 0;
    uint16_t data_percents;
    uint32_t ds_frame_num = 1;
    uint16_t grant_size_unit; /* bytes */
    int i, max;

    if (stats == NULL)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "UBM: NULL pointer\n");
        return PON_ERROR_INVALID_PARAMETER;
    }

    if (stack_mode == GPON_MODE)
    {
        len = GPON_NUMBER_OF_ACCESS_IN_MAP;
        access_array = kmalloc(len * sizeof(GPON_ACCESS), GFP_KERNEL);
        pon_access.gpon_access = access_array;
        grant_size_unit = 1;
    }
    else
    {
        len = NGPON_NUMBER_OF_ACCESS_IN_MAP;
        access_array = kmalloc(len * sizeof(NGPON_ACCESS), GFP_KERNEL);
        pon_access.ngpon_access = access_array;
        if ((stack_mode == NGPON_MODE_NGPON2_2_5G) || (stack_mode == NGPON_MODE_XGPON))
        {
            grant_size_unit = 4;
        }
        else
        {
            grant_size_unit = 16;
        }
    }

    if (access_array == NULL)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "UBM: Failed to alloc mem for records\n");
        return PON_ERROR_NOT_ENOUGH_MEMORY;
    }

    rc = (*gl_bw_mon.access_funcs.read_bw_record_fp) (&pon_access, &access_read_num, len);
    if (rc != PON_NO_ERROR)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "UBM: Failed to read bw records, rc=%d\n", rc);
        goto exit;
    }

    /* (access_read_num == 0) means HW is not ready(rcd_done), 
    ** so return PON_ERROR_INVALID_STATE to indicate caller to re-try later
    */
    if (access_read_num == 0)
    {
        rc = PON_ERROR_INVALID_STATE;
        goto exit;
    }

    max = MIN(access_read_num, len);
    if (stack_mode == GPON_MODE)
    {
        for (i = 0; i < max; i++)
        {
            uint16_t grantsize;

            grantsize = pon_access.gpon_access[i].map_fields.sstop - pon_access.gpon_access[i].map_fields.sstart;
            if (pon_access.gpon_access[i].map_fields.flag_fec)
            {
                grant_size_fec_on += grantsize;
            }
            else
            {
                grant_size_fec_off += grantsize;
            }

            if (i > 0)
            {
                ds_frame_num += RollOverDiff8(pon_access.gpon_access[i].map_fields.sf_counter,
                                    pon_access.gpon_access[i-1].map_fields.sf_counter);
            }
        }

        /* use RS(255,239) FEC,  overhead rate = (255 - 239) /255 = 0.06, data rate = 239 / 255 = 0.94 */
        data_percents = 94;
    }
    else
    {
        uint8_t  bprofile;
        uint8_t  fec_ind[NGPON_BURST_PROFILE_SIZE];

        /* get fec_ind from burst profile */
        rc = (*gl_bw_mon.access_funcs.get_fec_from_burst_profile_fp) (fec_ind, NGPON_BURST_PROFILE_SIZE);
        if (rc != PON_NO_ERROR)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_GPON, "UBM: Failed to get fec_ind, rc=%d\n", rc);
            goto exit;
        }

        for (i = 0; i < NGPON_BURST_PROFILE_SIZE; i++)
        {
            BCM_LOG_DEBUG(BCM_LOG_ID_GPON, "UBM: fec_ind[%d]=%d\n", i, fec_ind[i]);
        }

        for (i = 0; i < max; i++)
        {
            bprofile = pon_access.ngpon_access[i].bprofile;
            if ((bprofile < NGPON_BURST_PROFILE_SIZE) && fec_ind[bprofile])
            {
                grant_size_fec_on += pon_access.ngpon_access[i].grantsize;
            }
            else
            {
                grant_size_fec_off += pon_access.ngpon_access[i].grantsize;
            }
            if (i > 0)
            {
                ds_frame_num += RollOverDiff10(pon_access.ngpon_access[i].sfc_ls,
                                    pon_access.ngpon_access[i-1].sfc_ls);
            }
        }

        /* use RS(248, 216) FEC,  overhead rate = (248 - 216) /248 = 0.13, data rate = 216 / 248 = 0.87 */
        data_percents = 87;
    }

    if (ds_frame_num == 0)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_GPON, "UBM: Invalid ds_frame_num(%d)!\n", ds_frame_num);
        rc = PON_ERROR_DRIVER_ERROR;
        goto exit;
    }

    total_grant_size_pure = grant_size_fec_on + grant_size_fec_off;  
    total_grant_size_mixed = div_u64(grant_size_fec_on * 100, data_percents) + grant_size_fec_off;

    BCM_LOG_DEBUG(BCM_LOG_ID_GPON, "UBM: grant_size_fec, on=%lld, off=%lld\n", grant_size_fec_on, grant_size_fec_off);

    stats->total_bw_pure  = GRANT_SIZE_TO_RATE(total_grant_size_pure);
    stats->total_bw_mixed = GRANT_SIZE_TO_RATE(total_grant_size_mixed);
    stats->access_read_num = access_read_num;
    stats->ds_frame_num = ds_frame_num;

exit:
    if (access_array != NULL)
    {
        kfree(access_array);
        access_array = NULL;
        pon_access.gpon_access = NULL;
        pon_access.ngpon_access = NULL;
    }

    return rc;
}
