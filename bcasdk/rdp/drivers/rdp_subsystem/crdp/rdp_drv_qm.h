/*
* <:copyright-BRCM:2025:proprietary:standard
*
*    Copyright (c) 2025 Broadcom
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


#ifndef DRV_QM_H_INCLUDED
#define DRV_QM_H_INCLUDED

#ifdef __cplusplus
extern "C"
{
#endif

/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/
#include "xrdp_drv_qm_ag.h"
#include "rdp_subsystem_common.h"
#if defined(RDP_SIM)
#include "rdp_cpu_sim.h"
#endif
#include "data_path_init.h"
#include "dhd_defs.h"
#include "rdd_dhd_helper_basic.h"
#include "rdp_drv_xpm.h"


#define NUM_OF_FPM_POOLS        4
#define NUM_OF_FPM_UG           32


typedef struct
{
    uint32_t qm_wred_drop;
    uint32_t qm_fpm_prefetch_drop[NUM_OF_FPM_POOLS];
    uint32_t qm_fpm_cong_drop;
    uint32_t qm_fpm_grp_drop[NUM_OF_FPM_UG];
    uint32_t qm_ddr_pd_cong_drop;
    uint32_t qm_ddr_byte_cong_drop;
    uint32_t qm_pd_cong_drop;
    uint32_t qm_psram_egress_cong_drop;
    uint32_t aqm_drop;
} drv_qm_drop_cntr_t;



#include "rdp_drv_olt_cpe_compat.h"
#include "drv_tm_common_structs_and_defines.h"
#include "packing.h"
#include "rdd_data_structures_auto.h"
//#include "bcmolt_api_model_api_structs.h"  ==> external API type definition....
//#include <bcmcli.h>

/* PD fifo - prefetch size */
typedef enum qm_pd_fifo_size_e
{
    qm_pd_fifo_size_4 = 0,
    qm_pd_fifo_size_8 = 1,
    qm_pd_fifo_size_16 = 2,
    qm_pd_fifo_size_32 = 3,
    qm_pd_fifo_size_64 = 4
} qm_pd_fifo_size_t;

#define QM_PD_FIFO_SIZE(qm_pd_fifo_size) (1<<(qm_pd_fifo_size+2))

/* Update fifo - fifo size */
typedef enum qm_update_fifo_size_e
{
    qm_update_fifo_size_8 = 0,
    qm_update_fifo_size_16 = 1,
    qm_update_fifo_size_32 = 2,
    qm_update_fifo_size_64 = 3,
    qm_update_fifo_size_128 = 4,
    qm_update_fifo_size_4 = 5,
    qm_update_fifo_size_2 = 6,
    qm_update_fifo_size_1 = 7
} qm_update_fifo_size_t;

/* Update fifo - group id */
typedef enum qm_rnr_group_e
{
    qm_rnr_group_0 = 0, 
    qm_rnr_group_1 = 1,
    qm_rnr_group_2 = 2,
    qm_rnr_group_3 = 3,
    qm_rnr_group_4 = 4,
    qm_rnr_group_5 = 5,
    qm_rnr_group_6 = 6,
    qm_rnr_group_7 = 7,
    qm_rnr_group_8 = 8,
    qm_rnr_group_9 = 9,
    qm_rnr_group_10 = 10,
    qm_rnr_group_11 = 11,
    qm_rnr_group_12 = 12,
    qm_rnr_group_13 = 13,
    qm_rnr_group_14 = 14,
    qm_rnr_group_15 = 15,
    qm_rnr_group_16 = 16,
    qm_rnr_group_17 = 17,
    qm_rnr_group_18 = 18,
    qm_rnr_group_19 = 19,
    qm_rnr_group_20 = 20,
    qm_rnr_group_21 = 21,
    qm_rnr_group_22 = 22,
    qm_rnr_group_23 = 23,
    qm_rnr_group_24 = 24,
    qm_rnr_group_25 = 25,
    qm_rnr_group_26 = 26,
    qm_rnr_group_27 = 27,
    qm_rnr_group_28 = 28,
    qm_rnr_group_29 = 29,
    qm_rnr_group_30 = 30,
    qm_rnr_group_31 = 31,
    qm_rnr_group_32 = 32,
    qm_rnr_group_33 = 33,
    qm_rnr_group_34 = 34,
    qm_rnr_group_35 = 35,
    qm_rnr_group_36 = 36,
    qm_rnr_group_37 = 37,
    qm_rnr_group_38 = 38,
    qm_rnr_group_39 = 39,
    qm_rnr_group_40 = 40,
    qm_rnr_group_41 = 41,
    qm_rnr_group_42 = 42,
    qm_rnr_group_43 = 43,
    qm_rnr_group_44 = 44,
    qm_rnr_group_45 = 45,
    qm_rnr_group_46 = 46,
    qm_rnr_group_47 = 47,
    qm_rnr_group_48 = 48,
    qm_rnr_group_49 = 49,
    qm_rnr_group_50 = 50,
    qm_rnr_group_51 = 51,
    qm_rnr_group_52 = 52,
    qm_rnr_group_53 = 53,
    qm_rnr_group_54 = 54,
    qm_rnr_group_55 = 55,
    qm_rnr_group_56 = 56,
    qm_rnr_group_57 = 57,
    qm_rnr_group_58 = 58,
    qm_rnr_group_59 = 59,
    qm_rnr_group_60 = 60,
    qm_rnr_group_61 = 61,
    qm_rnr_group_62 = 62,
    qm_rnr_group_63 = 63,
    qm_rnr_group_num = 64
} qm_rnr_group_t;

#define DDR_SPARE_ROOM_PROFILE0 0
#define DDR_SPARE_ROOM_PROFILE1 1
#define DDR_SPARE_ROOM_PROFILE2 2
#define DDR_SPARE_ROOM_PROFILE3 3
#define DDR_SPARE_ROOM_PROFILE4 4
#define DDR_SPARE_ROOM_PROFILE5 5
#define DDR_SPARE_ROOM_PROFILE6 6
#define DDR_SPARE_ROOM_PROFILE7 7

#define DDR_SPARE_ROOM_DEFAULT  DDR_SPARE_ROOM_PROFILE0
#define DDR_SPARE_ROOM_DHD_TX   DDR_SPARE_ROOM_PROFILE1
#define DDR_SPARE_ROOM_SPU      DDR_SPARE_ROOM_PROFILE2
#define DDR_SPARE_ROOM_CPU_RX   DDR_SPARE_ROOM_PROFILE3
#define DDR_SPARE_ROOM_QSTAT    DDR_SPARE_ROOM_PROFILE4

typedef struct
{
    bcmos_bool _802_1ae_overhead;
    bcmos_bool sci_overhead;
    bcmos_bool fec_overhead;
} drv_qm_epon_overhead_cfg;
/* CRDP-TODO: The following default values are used in the QM queue context 
 * and in the TM Runner (LLID_QUEUE_DESCRIPTOR) until we support rdpa_llid on Redwood. SWBCACPE-71533*/
#define QM_EPON_802_1AE_OVERHEAD_DEFAULT    1
#define QM_EPON_SCI_OVERHEAD_DEFAULT        1
#define QM_EPON_FEC_OVERHEAD_DEFAULT        1

#define QM_WRED_PROFILE_CPU_RX         14
#define QM_WRED_PROFILE_DROP_ALL       15

#define QM_MAX_NUM_OF_WRED_PROFILES    16
#define QM_MAX_COPY_DECISION_PROFILE   8

#define QM_CNFG_G_DISABLE_COPY_TO_DDR_S 0
#define QM_CNFG_G_FORCE_COPY_TO_DDR_S   1
#define QM_CNFG_G_DISABLE_AGGREGATION_S 2

#define QM_WRED_PROFILE_CPU_RX_THR_MIN  8000
#define QM_WRED_PROFILE_CPU_RX_THR_MAX  24000
#define QM_WRED_PROFILE_SPDSVC_TEST_THR 0x3f000


#define QM_AGGR_PROFILE_NUM    8
#define QM_AGGR_MAX_SIZE    2048
#define QM_AGGR_MIN_GAP       64 /* minimum gap before closing aggeregation */
#define QM_AGGR_PROF_DISABLED QM_AGGR_PROFILE_NUM
typedef struct
{
    uint32_t short_queue_thr;
    uint32_t target_bytes_short_queue;
    uint32_t target_bytes_long_queue;
} drv_qm_aggr_profile_cfg;
#define MIN_AGGR_PEAK_RATE_THR 1000 /* no aggregation below this value [kbps] -> select profile 0 */

#define QM_COPY_DEC_PROFILE_NUM 7
typedef struct
{
    uint32_t max_queue_peak_rate; /* in kbps */
    uint32_t queue_occupancy_thr;
    uint32_t fadt_min_thr; /* in bytes */ 
    uint8_t fadt_adjust_factor; /* fadt shift factor */
} drv_qm_copy_dec_profile_cfg;
uint8_t drv_qm_get_copy_decision_profile_idx(uint32_t queue_peak_rate);

typedef enum
{
    BUFFER_MANAGER_INDEX_GLOBAL = 0,
    BUFFER_MANAGER_INDEX_MNGMNT = 1,
    BUFFER_MANAGER_INDEX_TRAP = 2,
    BUFFER_MANAGER_INDEX_REPROC = 3,
    BUFFER_MANAGER_INDEX_NNI_0 = 4,
    BUFFER_MANAGER_INDEX_NNI_1 = 5,
    BUFFER_MANAGER_INDEX_XFI = 6,
    BUFFER_MANAGER_INDEX_VNNI = 7,
    BUFFER_MANAGER_INDEX_PON_GRP_0 = 8,
    BUFFER_MANAGER_INDEX_PON_GRP_1 = 9,
    BUFFER_MANAGER_INDEX_PON_GRP_2 = 10,
    BUFFER_MANAGER_INDEX_PON_GRP_3 = 11,
    BUFFER_MANAGER_INDEX_PON_GRP_4 = 12,
    BUFFER_MANAGER_INDEX_PON_GRP_5 = 13,
    BUFFER_MANAGER_INDEX_PON_GRP_6 = 14,
    BUFFER_MANAGER_INDEX_PON_GRP_7 = 15,
    BUFFER_MANAGER_INDEX_NUM_OF
} qm_bufmng_counter_index_t;

#define BUFFER_MANAGER_INDEX_TAKEN_FROM_PORT 255

typedef struct
{
    uint32_t reservation_threshold;
    uint32_t high_priority_threshold; /* for now, no distinction between high and low priority packets */
    uint32_t max_threshold;
} drv_qm_bufmng_counters_cfg;


#define QM_AQM_CLK_COUNTER_CYCLE       UBUS_SLV_FREQ_IN_MHZ /* qm cycles - should be in line with AQM_COUNTER_CYCLE in io_defs.h */

/* Timestamp resolutions. Ref. Lotus TM Runner Firmware document
 * https://docs.google.com/document/d/1NAnMqO1IEorVAyWw65zYkWqbEWoyvF5PXbRefbTwJjQ */
#define QM_AQM_TS_RESOLUTION_128       7  /* 128 US */
#define QM_AQM_TS_RESOLUTION_256       8  /* 256 US */
#define QM_AQM_TS_RESOLUTION_1024      10 /* 1024 US */

#define MAX_QUEUE_DELAY_DEFAULT 65535

#define EXCESSIVE_DELAY_THRESHOLD_PI2   248000
#define EXCESSIVE_DELAY_THRESHOLD_LAQM  114000
#define EXCESSIVE_DELAY_THRESHOLD_NOAQM 248000

typedef enum
{
    qm_aqm_ts_profile_idx_128 = 0,
    qm_aqm_ts_profile_idx_256 = 1,
    qm_aqm_ts_profile_idx_1024 = 2,
} qm_aqm_ts_profile_idx_t;

extern uint16_t QM_AQM_TIMESTAMP_PROFILE[];
#define GET_TIMESTAMP_RESOLUTION(profile_idx) (QM_AQM_TIMESTAMP_PROFILE[profile_idx])
qm_aqm_ts_profile_idx_t drv_qm_get_timestamp_resolution_profile_idx(rdd_aqm_type aqm_type);
uint32_t drv_qm_convert_us_to_timestamp_ticks(uint32_t time_in_us, rdd_aqm_type aqm_type);
uint32_t drv_qm_convert_timestamp_ticks_to_us(uint32_t timestamp_ticks, rdd_aqm_type aqm_type);
uint32_t drv_qm_get_target_aggr_size_by_aggr_profile(uint8_t aggr_profile);

typedef enum
{
    QM_DDR_COPY_MODE_0 = 0, /* default: SRAM only */
    QM_DDR_COPY_MODE_1 = 1, /* DDR only */
    QM_DDR_COPY_MODE_2 = 2, /* MIX mode */
    QM_DDR_COPY_MODE_3 = 3, /* QM decision */
    QM_DDR_COPY_MODE_4 = 4, /* US: DDR only / DS : QM */
    QM_DDR_COPY_MODE_5 = 5, /* US: DDR only / DS : PSRAM */
    QM_DDR_COPY_MODE_6 = 6, /* US: DDR_only / DS: 75%DDR+25%QM_dec */
    QM_DDR_COPY_MODE_7 = 7, /* US: QM DECISON / DS : PSRAM */
} qm_ddr_copy_mode_t;

typedef struct
{
    uint64_t bytes   : 36;
    uint64_t packets : 28;
} qm_dual_counter;

typedef enum
{
    QM_DUAL_COUNTER_TYPE_DROP,  /* Bytes and packets dropped by the QM */
    QM_DUAL_COUNTER_TYPE_TX,    /* Bytes and packets transmitted from the queue */

    QM_DUAL_COUNTER_TYPE__NUM_OF
} qm_dual_counter_type_t;


#define FPM_POOL_RESOLUTION_NUM 5
#define FPM_POOL_RESOLUTION_BUF_SIZE_MODE 1
/* On Lotus 0=4kB, 1=8kB, 2=16kB
   On Redwod 0=>512B, 1=>1kB, 2=>2kB
*/

#define FPM_POOL_RESOLUTION_QM_BUFSIZE_REG_VAL_512  0 /* 0=4K; 1=8K; 2=16K */
#define FPM_POOL_RESOLUTION_QM_BUFSIZE_REG_VAL_1024 2 /* 0=1024; 1=2045; 2=1024; 3=2048 */
#define FPM_POOL_RESOLUTION_QM_BUFSIZE_REG_VAL_2048 3
#define FPM_POOL_RESOLUTION_QM_BUFSIZE_REG_VAL_FOR_JUMBO 3  /* 0=256; 1=512; 2=1024; 3=2048 */
#define FPM_POOL_RESOLUTION_QM_BUFSIZE_REG_VAL_FOR_JUMBO_OPTION_2 1  

#define FPM_POOL_0_SIZE_IN_TOKENS_VAL_512  0
#define FPM_POOL_0_SIZE_IN_TOKENS_VAL_1024 8
#define FPM_POOL_0_SIZE_IN_TOKENS_VAL_2048 8
#define FPM_POOL_0_SIZE_IN_TOKENS_FOR_JUMBO 8
#define FPM_POOL_0_SIZE_IN_TOKENS_FOR_JUMBO_OPTION_2 20

#define FPM_POOL_1_SIZE_IN_TOKENS_VAL_512  4
#define FPM_POOL_1_SIZE_IN_TOKENS_VAL_1024 4
#define FPM_POOL_1_SIZE_IN_TOKENS_VAL_2048 4
#define FPM_POOL_1_SIZE_IN_TOKENS_FOR_JUMBO 5
#define FPM_POOL_1_SIZE_IN_TOKENS_FOR_JUMBO_OPTION_2 8

#define FPM_POOL_2_SIZE_IN_TOKENS_VAL_512  2
#define FPM_POOL_2_SIZE_IN_TOKENS_VAL_1024 2
#define FPM_POOL_2_SIZE_IN_TOKENS_VAL_2048 2
#define FPM_POOL_2_SIZE_IN_TOKENS_FOR_JUMBO 2
#define FPM_POOL_2_SIZE_IN_TOKENS_FOR_JUMBO_OPTION_2 2

#define FPM_POOL_3_SIZE_IN_TOKENS_VAL_512  1
#define FPM_POOL_3_SIZE_IN_TOKENS_VAL_1024 1
#define FPM_POOL_3_SIZE_IN_TOKENS_VAL_2048 1
#define FPM_POOL_3_SIZE_IN_TOKENS_FOR_JUMBO 1
#define FPM_POOL_3_SIZE_IN_TOKENS_FOR_JUMBO_OPTION_2 1

#define FPM_POOL_RESOLUTION_INDEX_512   0 /* min_token=512 & max_agg=512 */
#define FPM_POOL_RESOLUTION_INDEX_1024  1 /* min_token=1K & max_agg=1K or less */
#define FPM_POOL_RESOLUTION_INDEX_2048  2 /* min_tpken=2K & max_agg==1K or less */
#define FPM_POOL_RESOLUTION_INDEX_JUMBO 3 /* jumbo (min_token=512 & max_agg=512) */ 
#define FPM_POOL_RESOLUTION_INDEX_JUMBO_SECOND_OPTION 4 /* jumbo 2nd (min_token=2K & max_agg=1K or less) */

#define FPM_POOL_FOR_640_MIN_TOKEN_512  3
#define FPM_POOL_FOR_640_MIN_TOKEN_1024 3
#define FPM_POOL_FOR_640_MIN_TOKEN_2048 3
#define FPM_POOL_FOR_NON640_MIN_TOKEN_512  3                             
#define FPM_POOL_FOR_NON640_MIN_TOKEN_1024 3
#define FPM_POOL_FOR_NON640_MIN_TOKEN_2048 3

#define QM_BBHTX_REQ_OTF  16
#define QM_BBHTX_REQ_ADDR  0

#define NUM_OF_QM_UBUS_REQUESTORS 8

#define QM_ILLEGAL_QUEUE                -1

#define IS_SERVICE_Q_FOR_DHD(local_service_q) (((local_service_q)%SERVICE_Q_QSET_SIZE >= SERVICE_Q_QSET_DHD_PORT_OFFSET) &&\
                                               ((local_service_q)%SERVICE_Q_QSET_SIZE < SERVICE_Q_QSET_CPU_PORT_OFFSET))
#define IS_SERVICE_Q_FOR_CPU(local_service_q)  ((local_service_q)%SERVICE_Q_QSET_SIZE == SERVICE_Q_QSET_CPU_PORT_OFFSET)


bdmf_error_t drv_qm_system_init(dpi_params_t *my_dpi_cfg);
int drv_qm_get_ds_start(void);
int drv_qm_get_ds_end(void);
int drv_qm_get_us_start(void);
int drv_qm_get_us_end(void);
int drv_qm_get_cpu_rx_gsu_start(void);
int drv_qm_get_cpu_rx_gsu_end(void);
int drv_qm_get_sq_start(void);
int drv_qm_get_sq_end(void);
void drv_qm_update_queue_tables(void);

void drv_qm_cli_init(bdmfmon_handle_t driver_dir);
bcmos_errno drv_qm_init(dpi_params_t *dpi_params, bcmos_bool no_ddr);
bcmos_errno drv_qm_init_rnr_group_cfg(tm_hw_info* hw_info, int gsu_idx, int num_queues_qm, int reset, uint8_t num_updatefifo_entries);
bcmos_errno drv_qm_init_rnr_group_cfg_nogsu(int32_t rnr_bb_id, int32_t rnr_task, int32_t first_queue_qm, int32_t last_queue_qm, int32_t pd_fifo_base, int32_t pd_fifo_log2_size, 
                                            int32_t upd_fifo_base, int32_t upd_fifo_size, int32_t rnr_group_idx, int32_t reset);
bcmos_errno drv_qm_init_q_context(uint16_t global_qm_q_idx, uint8_t wred_profile, rdd_aqm_type aqm_type, uint8_t aggr_profile, uint8_t copy_dec_profile, uint8_t res_profile, 
                                  uint8_t bufmng_counter_idx, uint8_t exclusive_priority, uint16_t spare_room_0, uint16_t spare_room_1, drv_qm_epon_overhead_cfg *epon_overhead_cfg);
bcmos_errno drv_qm_set_aqm_enable(uint16_t global_qm_q_idx, uint8_t aqm_enable);
bcmos_errno drv_qm_set_aqm_context(uint16_t global_qm_q_idx, uint8_t aqm_enable, rdd_aqm_type aqm_type);
bcmos_errno drv_qm_set_timestamp_res_profile(uint16_t global_qm_q_idx, rdd_aqm_type aqm_type);
bcmos_errno drv_qm_set_wred_profile(uint16_t global_qm_q_idx, uint8_t wred_profile_id);
bcmos_errno drv_qm_set_ddr_copy_disable(uint16_t global_qm_q_idx, uint8_t ddr_copy_disable);
bcmos_errno drv_qm_wait_empty_queue(uint16_t global_qm_q_idx);
bcmos_errno drv_qm_reset_pd_fifo_ptr(uint16_t global_qm_q_idx);
bcmos_errno drv_qm_set_queue_stats_mode(uint8_t drop_cnt_max_occupancy_select, uint8_t drop_cnt_wred_drops);
bcmos_errno drv_qm_get_queue_counters(uint16_t global_qm_q_idx, qm_dual_counter_type_t type, qm_dual_counter *counters);
bcmos_errno drv_qm_get_queue_occupancy(uint16_t global_qm_q_idx, uint32_t *total_valid_bytes_counter);
bcmos_errno drv_qm_get_queue_occupancy_ex(uint16_t global_qm_q_idx, uint32_t *pkt_cnt, uint32_t *byte_cnt);
bdmf_boolean is_qm_queue_aggregation_context_valid(uint16_t qm_queue);
bcmos_errno drv_qm_cli_sanity_get(bcmcli_session *session, const bcmcli_cmd_parm parm[], uint16_t nParms);
bcmos_errno rdp_drv_qm_debug_cli_init(void);
int drv_qm_cli_sanity_check(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
bdmf_error_t drv_qm_fpm_buffer_reservation_profile_cfg(uint8_t profile_id, uint16_t token_threshold);
    
void drv_qm_drop_counter_clr(void);
int drv_qm_drop_stat_get(drv_qm_drop_cntr_t *qm_drop_stat);
int drv_qm_get_max_dynamic_queue_number(void);
bdmf_error_t drv_qm_fpm_min_pool_get(uint16_t* fpm_min_pool_size);

int drv_qm_get_sq_end(void);
int drv_qm_get_sq_start(void);
bdmf_error_t update_fpm_budget(void);

// copy-paste from xrdp dir
int drv_qm_dbr_counters_init(int wantype, rdpa_speed_type speed);
#define QM_EPON_IPG_DEFAULT_LENGTH 0xa

/* minimum buffer reservation */
#define QM_MBR_PROFILE__NUM_OF              16           /* Number of QM minimum buffer reservation profiles */
#define QM_MBR_PROFILE_RESOLUTION           1



typedef struct {
    uint16_t token_threshold;              /* number of reserved tokens */
    uint16_t attached_ds_q_num;           /* DS queues using this minimum buffer reservation profile*/
    uint16_t attached_us_q_num;           /* US queues using this minimum buffer reservation profile*/
} qm_mbr_profile;


int drv_qm_get_number_of_extra_mbr(void);
bdmf_error_t drv_qm_fpm_buffer_global_res_set(bdmf_boolean enable);

#ifdef USE_BDMF_SHELL
int drv_qm_cli_debug_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
int drv_qm_cli_sanity_check(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
int drv_qm_cli_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
void drv_qm_cli_init(bdmfmon_handle_t driver_dir);
void drv_qm_cli_exit(bdmfmon_handle_t driver_dir);
#endif
#ifdef SCORE_SUPPORT
#define DDR_SPARE_ROOM_QSTAT_OR_DEFAULT    DDR_SPARE_ROOM_QSTAT
#else
#define DDR_SPARE_ROOM_QSTAT_OR_DEFAULT    DDR_SPARE_ROOM_DEFAULT
#endif



#ifdef __cplusplus
}
#endif

#endif
