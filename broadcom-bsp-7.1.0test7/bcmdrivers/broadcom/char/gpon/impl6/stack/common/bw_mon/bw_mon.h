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


#ifndef _BW_MON_H_
#define _BW_MON_H_

#include <linux/time.h>
#include <bdmf_system.h>
#include <bdmf_dev.h>
#include <linux/bcm_log.h>
#include <bcm_ext_timer.h>
#include "logger.h"

#define  TCONT_BW_MON_NUM_GPON    4
#define  TCONT_BW_MON_NUM_XGPON   8
#define  TCONT_BW_MON_NUM_MAX     TCONT_BW_MON_NUM_XGPON
#define  STAT_REC_PER_TCONT       1000
#define  NGPON_BURST_PROFILE_SIZE 4 /* [NGPON_BURST_PROFILE_INDEX_HIGH + 1], re-define here because cannot include ngpon_sm.h */


/* The common RollOverDiff for different counter length.
** 
** TODO: move to separate .h file (prefer to make them available in both kernelspace and userspace)
*/
//#define U8_MAX ((uint16_t)((1U << 8) - 1))
#define U10_MAX ((uint16_t)((1U << 10) - 1))
#define U28_MAX ((uint32_t)((1U << 28) - 1))
//#define U32_MAX ((uint32_t)~0U)
#define U36_MAX ((uint64_t)((1ULL << 36) - 1))
//#define U64_MAX ((uint64_t)~0ULL)
#define RollOverDiff(a, b, max) (((a) >= (b)) ? ((a) - (b)) : ((max) - (b) + (a) + 1))
#define RollOverDiff8(a, b)  RollOverDiff(a, b, U8_MAX)
#define RollOverDiff10(a, b) RollOverDiff(a, b, U10_MAX)
#define RollOverDiff28(a, b) RollOverDiff(a, b, U28_MAX)
#define RollOverDiff32(a, b) RollOverDiff(a, b, U32_MAX)
#define RollOverDiff36(a, b) RollOverDiff(a, b, U36_MAX)
#define RollOverDiff64(a, b) RollOverDiff(a, b, U64_MAX)

/* The specific RollOverDiff for rdpa stats counter,
** because the length of 'packets' and 'bytes' couter in FW may vary per platform.
** 
** TODO: move to separate rdpa .h file
*/
#if defined(CONFIG_BCM968880) || defined(CONFIG_BCM96837)
#define RDPA_EGRESS_TM_STATS_DIFF_PACKETS(a, b) RollOverDiff28(a, b)
#define RDPA_EGRESS_TM_STATS_DIFF_BYTES(a, b) RollOverDiff36(a, b)
#else
#define RDPA_EGRESS_TM_STATS_DIFF_PACKETS(a, b) RollOverDiff32(a, b)
#define RDPA_EGRESS_TM_STATS_DIFF_BYTES(a, b) RollOverDiff32(a, b)
#endif


typedef int (* tcont_to_cntr_map) (uint8_t map_cnt0, uint8_t map_cnt1, uint8_t map_cnt2, uint8_t map_cnt3); 
typedef int (* get_total_bw_cnt) (uint32_t  cntr_id, uint32_t *counter_p); 
typedef int (* get_total_alloc_num_cnt) (uint32_t  cntr_id, uint16_t *counter_p); 

/* For mon Link total BW */
typedef PON_ERROR_DTE (* start_bw_recording) (bdmf_boolean rcd_stop, uint32_t record_type, uint32_t alloc_id); 
typedef PON_ERROR_DTE (* stop_bw_recording) (void);
typedef PON_ERROR_DTE (* read_bw_record) (PON_ACCESS *record_data, int *const access_read_num, size_t len);
typedef PON_ERROR_DTE (* get_fec_from_burst_profile) (uint8_t *fec_ind, int size);

typedef struct 
{
    tcont_to_cntr_map           tcont_to_cnt_map_fp;
    get_total_bw_cnt            get_total_bw_cnt_fp;
    get_total_alloc_num_cnt     get_total_alloc_num_cnt_fp;

    start_bw_recording          start_bw_recording_fp;
    stop_bw_recording           stop_bw_recording_fp;
    read_bw_record              read_bw_record_fp;
    get_fec_from_burst_profile  get_fec_from_burst_profile_fp;    
}
PON_BW_MON_LL_ACC;

typedef struct 
{
    struct timespec64    ts;
    uint64_t           timestamp;
    uint64_t           avg_us_rate;
    uint64_t           avg_alloc_size;
    uint16_t           num_of_allocs;
    uint64_t           above_thr_or_dropped_pkt;
    uint64_t           queue_occ;
    int64_t            queue_occ_delta; /* can be negative */
    uint64_t           queue_pass_pkt;
    uint64_t           queue_pass_byte;
    uint64_t           queue_drop_pkt;
    uint64_t           queue_drop_byte;
}
PON_BW_MON_STAT_REC;

typedef enum {
    PON_BW_NONE=0,
    PON_BW_QDROP,
    PON_BW_QOCC,

    PON_BW_LAST
}
PON_BW_MON_EVENTS_DETECT_MODE;

typedef struct 
{
    uint32_t    threshold;
    uint32_t    thr_in_percents;
}
PON_BW_MON_EVT_CNT_CONTEXT;

typedef uint32_t (* bw_mon_evt_cnt) (bdmf_object_handle object, PON_BW_MON_EVT_CNT_CONTEXT *context_p);

typedef struct 
{
    atomic_t           enabled;
    PON_TCONT_ID_DTE   tcont_id;

    atomic_t           curr_stat_rec_idx;

    PON_BW_MON_STAT_REC *stat_rec_p;

    PON_BW_MON_STAT_REC *stat_rec_backup_p;
    uint32_t           first_disp_stat_rec_idx;        
    uint32_t           curr_disp_stat_rec_idx;
    uint32_t           holdoff_cnt;
    uint64_t           prev_queue_occ;
    uint32_t           prev_qpass_packets;
    uint64_t           prev_qpass_bytes;
    uint32_t           prev_qdrop_packets;
    uint64_t           prev_qdrop_bytes;

    bdmf_object_handle tcont_obj;
    bdmf_object_handle egress_tm_obj;

    bdmf_number        tcont_channel;
}
PON_BW_MON_TCONT;

typedef void (*bw_mon_event_cb)(PON_TCONT_ID_DTE tcont_id);

typedef enum {
    bw_mon_qdrop,
    bw_mon_q_occ
}
PON_BW_MON_REPORT_TYPE;

typedef struct 
{
    bdmf_boolean        is_enabled;
    uint32_t            sampling_period; /* us */
    uint32_t            holdoff_time_in_ticks;
    uint32_t            holdoff_time_in_usec;
    uint32_t            num_rec_to_print;
    uint8_t             cnt_2_tcont_map[TCONT_BW_MON_NUM_MAX];
    uint8_t             tcont_2_cnt_map[PON_TCONT_ID_DTE_HIGH+1];

    bdmf_boolean        is_gpon;
    uint8_t             tcont_bw_mon_num;

    bw_mon_evt_cnt      bw_mon_evt_cnt_fp;
    PON_BW_MON_EVT_CNT_CONTEXT context;
    PON_BW_MON_EVENTS_DETECT_MODE  
                        evt_detect_mode;

    PON_BW_MON_LL_ACC   access_funcs;

    EXT_TIMER_NUMBER    bw_mon_tmr;

    LOGGER_ITEM_ID      logger_item_id;

    struct tasklet_struct bw_mon_tasklet;

    bw_mon_event_cb     queue_occupancy_cb;

    bw_mon_event_cb     packets_drop_cb;

    PON_BW_MON_REPORT_TYPE report_type;

    PON_BW_MON_TCONT    tcont_mon[TCONT_BW_MON_NUM_MAX];    
}
PON_BW_MON_GL;

typedef struct 
{
    uint64_t total_bw_pure;  /* bps, pure data rate */
    uint64_t total_bw_mixed; /* bps, data + overhead(e.g. FEC) rate */
    uint32_t access_read_num;
    uint32_t ds_frame_num;
}
PON_BW_MON_LINK_STATS;

#if defined(CONFIG_BCM968565)
#define BW_MON_MAX_TCONT 9
#elif defined(CONFIG_BCM_XRDP) && !defined(CONFIG_BCM963158)
#define BW_MON_MAX_TCONT 33
#else
#define BW_MON_MAX_TCONT 32
#endif
#define TCONT_ID_TO_RDPA_WAN_FLOW(tcont_id) (tcont_id == (BW_MON_MAX_TCONT - 1))? 0 : tcont_id + 1

PON_ERROR_DTE bw_mon_set_tcont (PON_TCONT_ID_DTE tcont_id, bdmf_boolean collect_stat);
void bw_mon_set_qdrop_reporting (uint32_t holdoff_time_in_msec, uint32_t rec_to_print, bw_mon_event_cb cb);
void bw_mon_set_q_occ_reporting(uint32_t holdoff_time_in_msec, uint32_t rec_to_print, bw_mon_event_cb cb, 
    uint32_t thr_in_bytes, uint32_t thr_in_percents);
PON_ERROR_DTE bw_mon_destroy (void);
PON_ERROR_DTE bw_mon_init (uint32_t *period_in_msec, LOGGER_ITEM_ID log_item, bdmf_boolean is_gpon);
void bw_mon_low_level_setup (PON_BW_MON_LL_ACC *acc_p);
PON_ERROR_DTE bw_mon_start_stat_rec_display (PON_TCONT_ID_DTE tcont_id);
void bw_mon_stop_stat_rec_display (PON_TCONT_ID_DTE tcont_id);
PON_ERROR_DTE bw_mon_get_1st_stat_rec_4_display (PON_TCONT_ID_DTE tcont_id, PON_BW_MON_STAT_REC **stat_rec_p);
PON_ERROR_DTE bw_mon_get_next_stat_rec_4_display (PON_TCONT_ID_DTE tcont_id, PON_BW_MON_STAT_REC **stat_rec_p);
void bw_mon_get_status (PON_BW_MON_GL **data_p);

void bw_mon_display (bdmf_session_handle session);
void bw_mon_stat_display (bdmf_session_handle session, uint32_t tcont_id,
    uint32_t from_rec, uint32_t to_rec);
PON_ERROR_DTE bw_mon_get_stats (uint32_t tcont_id, uint64_t timestamp, uint32_t num_rec, 
    PON_BW_MON_STAT_REC *pRec, uint32_t *num_read_rec);
bdmf_boolean bw_mon_gpon_mode (void);
PON_ERROR_DTE bw_mon_link_start_bw_recording (bdmf_boolean stop_mode, uint32_t rcd_mode, uint16_t alloc_id);
PON_ERROR_DTE bw_mon_link_stop_bw_recording (void);
PON_ERROR_DTE bw_mon_link_get_stats (PON_MAC_MODE stack_mode, PON_BW_MON_LINK_STATS *stats);


#endif /* _BW_MON_H */

