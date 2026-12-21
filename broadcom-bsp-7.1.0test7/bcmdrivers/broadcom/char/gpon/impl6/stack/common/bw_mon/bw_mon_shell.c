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
#include "bdmf_data_types.h"
#include "pon_sm_common.h"
#include "bdmf_shell.h"
#include "gpon_logger.h"

static char *evt_detect_mode_str[] = {
    "None",
    "Queue Drop",
    "Queue Occupancy"
};

extern PON_BW_MON_GL  gl_bw_mon;

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_display                                                           */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Print internal vars of BW monitor                                         */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Display global and per-tcont variables of BW monitor                     */
/*                                                                            */
/* Input:                                                                     */
/*   session                                                                  */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
void bw_mon_display (bdmf_session_handle session)
{
    PON_BW_MON_GL *data_p = NULL;
    int i;

    bw_mon_get_status (&data_p);

    bdmf_session_print(session, "\nUpstream BW Monitor current state\n");
    bdmf_session_print(session, "===================================\n");
    bdmf_session_print(session, "Sampling period           %d (microseconds)\n", data_p->sampling_period);
    bdmf_session_print(session, "Holdoff time              %d (in # of sampling periods)\n", data_p->holdoff_time_in_ticks);
    bdmf_session_print(session, "Records to print          %d\n", data_p->num_rec_to_print);
    bdmf_session_print(session, "Event detection mode      %s\n", 
        evt_detect_mode_str[ (data_p->evt_detect_mode < PON_BW_LAST) ? data_p->evt_detect_mode : 0]);
    if (data_p->evt_detect_mode == PON_BW_QOCC)
    {
        bdmf_session_print(session, "Threshold          %d (bytes)\n", data_p->context.threshold);    
    }

    bdmf_session_print(session, "Counter to TCONT map\n CNT#1-TCONT#%d\n CNT#2-TCONT#%d\n CNT#3-TCONT#%d\n CNT#4-TCONT#%d\n", 
        data_p->cnt_2_tcont_map[0], data_p->cnt_2_tcont_map[1], data_p->cnt_2_tcont_map[2], data_p->cnt_2_tcont_map[3]); 
    bdmf_session_print(session, "                    \n CNT#5-TCONT#%d\n CNT#6-TCONT#%d\n CNT#7-TCONT#%d\n CNT#8-TCONT#%d\n", 
        data_p->cnt_2_tcont_map[4], data_p->cnt_2_tcont_map[5], data_p->cnt_2_tcont_map[6], data_p->cnt_2_tcont_map[7]); 

    for (i=0; i<gl_bw_mon.tcont_bw_mon_num; i++)
    {
        bdmf_session_print(session, "\nCounter               %d\n", i);
        bdmf_session_print(session, "===================================\n");
        bdmf_session_print(session, "TCONT Id              %d\n", data_p->tcont_mon[i].tcont_id);
        bdmf_session_print(session, "Enabled               %s\n", 
            (atomic_read(&data_p->tcont_mon[i].enabled))? "YES" : "NO");
        bdmf_session_print(session, "Stat rec index        %d\n", atomic_read(&data_p->tcont_mon[i].curr_stat_rec_idx));
        bdmf_session_print(session, "Holdoff counter       %d\n", data_p->tcont_mon[i].holdoff_cnt);
    }
}

/******************************************************************************/
/*                                                                            */
/* Name:                                                                      */
/*                                                                            */
/*   bw_mon_stat_display                                                      */
/*                                                                            */
/* Title:                                                                     */
/*                                                                            */
/*  Print statistics records                                                  */
/*                                                                            */
/* Abstract:                                                                  */
/*                                                                            */
/*   Print required number of stat records                                    */
/*                                                                            */
/* Input:                                                                     */
/*   session                                                                  */
/*   tcont_id                                                                 */
/*   from_record   (num of record to start, relative to current)              */
/*   to_rec        (last rec num, relative to current)                        */
/*                                                                            */
/* Output:                                                                    */
/*    N/A                                                                     */
/*                                                                            */
/******************************************************************************/
void bw_mon_stat_display (bdmf_session_handle session, uint32_t tcont_id,
    uint32_t from_rec, uint32_t to_rec)
{
   int rc = 0;
   int i;
   PON_BW_MON_STAT_REC *stat_rec_p = NULL;
   uint32_t hours, minutes, sec, usec;

   rc = bw_mon_start_stat_rec_display (tcont_id);

   if (rc == 0)
   {
        /* skip up to 1st record to display */
        for (i=0; i<from_rec; i++)
        {
            bw_mon_get_next_stat_rec_4_display (tcont_id, &stat_rec_p);
        }

        /* display records */
        bdmf_session_print(session, "\nT-CONT %d\n", tcont_id);
        for (i=from_rec; i<to_rec; i++)
        {
            bw_mon_get_next_stat_rec_4_display (tcont_id, &stat_rec_p);


            hours = ((unsigned int)stat_rec_p->ts.tv_sec / 3600) % (24);
            minutes = ((unsigned int)stat_rec_p->ts.tv_sec / 60) % (60);
            sec = (unsigned int)stat_rec_p->ts.tv_sec % 60;
            usec = stat_rec_p->ts.tv_nsec / 1000;

            if (bw_mon_gpon_mode())  
            {
                /* 
                    average alloc size cannot be computed for GPON MAC - it doesn't count
                    number of allocations
                */
                bdmf_session_print(session,
                    ">> Time: %.2u:%.2u:%.2u:%.6u" 
                    " timestamp  %lld, avg us rate %lld bit/s above threshold/dropped %lld packets %lld total occ\n", 
                    hours, minutes, sec, usec, 
                    stat_rec_p->timestamp,
                    stat_rec_p->avg_us_rate,
                    stat_rec_p->above_thr_or_dropped_pkt,
                    stat_rec_p->queue_occ);  
            }
            else
            {
                bdmf_session_print(session, 
                    ">> Time: %.2u:%.2u:%.2u:%.6u" 
                    " timestamp  %lld, avg us rate %lld bit/s avg alloc size %lld  num of allocs %d above threshold/dropped %lld packets %lld total occ\n", 
                    hours, minutes, sec, usec, 
                    stat_rec_p->timestamp,
                    stat_rec_p->avg_us_rate,
                    stat_rec_p->avg_alloc_size,
                    stat_rec_p->num_of_allocs,
                    stat_rec_p->above_thr_or_dropped_pkt,
                    stat_rec_p->queue_occ);  
            }            
        }


        bw_mon_stop_stat_rec_display (tcont_id);
   }
   else
   {
        bdmf_session_print(session, "Failed to create statistics snapshot. exiting...\n\r");    
   }
}
