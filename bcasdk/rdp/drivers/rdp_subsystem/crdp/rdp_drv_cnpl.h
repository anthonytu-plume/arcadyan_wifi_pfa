/*
    <:copyright-BRCM:2015:DUAL/GPL:standard

       Copyright (c) 2015 Broadcom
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
#ifndef _RDP_DRV_CNPL_H_
#define _RDP_DRV_CNPL_H_

#include "xrdp_autogens.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* CNPL block*/
typedef enum 
{
    CNPL_ACC = 0,
    CNPL_ING,
    CNPL_EGR,
    CNPL_DS_CMN,
    CNPL_BLOCKS_NUM
} cnpl_block_e;

/* cnpl ACC instances*/
typedef enum
{
   CNPL_ACC_HW_BLOCK_ID_POLICER,
   CNPL_ACC_HW_BLOCK_ID_POLICER_COLORS,
   CNPL_ACC_HW_BLOCK_ID_COUNTER,
   CNPL_ACC_HW_BLOCK_ID_NUM_OF,
} cnpl_acc_block_id_e;

/* cnpl ing instances*/
typedef enum
{
   CNPL_ING_HW_BLOCK_ID_PON_GEM_COUNTER,
   CNPL_ING_HW_BLOCK_ID_NUM_OF,
} cnpl_ing_block_id_e;

/* cnpl egr instances*/
typedef enum
{
   CNPL_EGR_HW_BLOCK_ID_BBH_TX_0_COUNTER,
   CNPL_EGR_HW_BLOCK_ID_BBH_TX_1_COUNTER,
   CNPL_EGR_HW_BLOCK_ID_BBH_TX_2_COUNTER,
   CNPL_EGR_HW_BLOCK_ID_NUM_OF,
} cnpl_egr_block_id_e;

/* cnpl ds_cmn instances*/
typedef enum
{
   CNPL_DS_CMN_HW_BLOCK_ID_DROP_COUNTER,
   CNPL_DS_CMN_HW_BLOCK_ID_EGRESS_COUNTER,
   CNPL_DS_CMN_HW_BLOCK_ID_NUM_OF,
} cnpl_ds_cmn_block_id_e;

/* >>>CNPL_OVFLOW_FIFO_POP_STRUCT */
typedef union
    {
    uint8_t word_8[4];
    uint16_t word_16[2];
    uint32_t word_32[1];
        struct {
#ifndef FIRMWARE_LITTLE_ENDIAN
        uint32_t	valid        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	resered      	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	packet_of    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bytes_of     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	counter_group	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint16_t	counter_index	;
#else
        uint16_t	counter_index	;
        uint32_t	counter_group	:4	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	bytes_of     	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	packet_of    	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	resered      	:9	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
        uint32_t	valid        	:1	__PACKING_ATTRIBUTE_FIELD_LEVEL__;
#endif
    } __PACKING_ATTRIBUTE_STRUCT_END__ ;
    } __attribute__((aligned(4))) CNPL_OVFLOW_FIFO_POP_STRUCT;


#define CNPL_MAX_INSTANCES_PER_BLOCK 3

#define CNPL_GLB_CTRL_MODE_NORMAL               0 /* normal counter: 16-bit inc fields from BBH RX/TX */
#define CNPL_GLB_CTRL_MODE_QM_COUNTERS          1 /* QM counters: wider field extraction for queue management */
#define CNPL_GLB_CTRL_MODE_QM_WATERMARK         2 /* QM watermark counters */

#define CNPL_SECOND_TO_US                       1000000
#define POLICER_TIMER_PERIOD                    (CNPL_SECOND_TO_US / CNPL_PERIODIC_UPDATE_US)
#define BUCKET_SIZE_RATE_MULT_MAX               15

#define CNPL_READ_DONE                          0
#define CNPL_READ_PROCESS                       1
#define CNPL_READ_TIMEOUT                       0xffff
#define CNPL_READ_COUNTER_BUFFER                8
#define CNPL_READ_POLICER_BUFFER                2

#define CNPL_MAX_COUNTER_GROUPS                 16
#define CNPL_MAX_COUNTER_INDEX                  16384
#define CNPL_MAX_POLICER_INDEX                  96
#define CNPL_MAX_BUFMNG_INDEX                   32

#define CNPL_COMMAND_OFFSET                     28
#define CNPL_COUNTER_READ_COMMAND_GROUP_OFFSET  24
#define CNPL_COUNTER_READ_COMMAND_START_OFFSET  8
#define CNPL_COUNTER_READ_COMMAND_SIZE_OFFSET   0
#define CNPL_COUNTER_READ_COMMAND               1

#define CNPL_MAX_POLICER_GROUPS                 4
#define CNPL_POLICER_POLICE_COMMAND             2
#define CNPL_POLICER_COMMAND_GROUP_OFFSET       28
#define CNPL_POLICER_COMMAND_START_OFFSET       20
#define CNPL_POLICER_COMMAND_PACKET_LEN_OFFSET  4
#define CNPL_POLICER_READ_COMMAND               3
#define CNPL_POLICER_COMMAND_CLEAR_OFFSET       19

#define CNPL_POLICER_COLOR_AWARE_ENABLE         1
#define CNPL_POLICER_COLOR_AWARE_DISABLE        0

#define POLICERS_COLORS_RED_OFFSET 0
#define POLICERS_COLORS_YELLOW_OFFSET 0x100
#define POLICERS_COLORS_GREEN_OFFSET 0x200
#define POLICERS_COLORS_FC_OFFSET 0x1F000



bdmf_error_t drv_cnpl_data_path_init(cnpl_block_e block_id, uint8_t cnpl_id,
    bdmf_boolean en_color_aware, bdmf_boolean reset_arb_prm, bdmf_boolean config_default_group, uint8_t glb_ctrl_mode);
uint8_t drv_cnpl_periodic_update_us_to_n_get(uint32_t microseconds);
bdmf_error_t drv_cnpl_memory_data_init(cnpl_block_e block_id, uint8_t cnpl_id);
bdmf_error_t drv_cnpl_counter_cfg_set(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, const cnpl_counter_cfg *cfg);
bdmf_error_t drv_cnpl_counter_read_command_set(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, uint16_t start_counter, uint8_t num_of_counters);
bdmf_error_t drv_cnpl_counter_read_command_get(cnpl_block_e block_id, uint8_t cnpl_id, uint64_t *counters, uint8_t num_of_counters, bdmf_boolean cn_double, uint8_t cn0_byts, uint32_t start_counter);
bdmf_error_t drv_cnpl_policer_police_command_set(uint8_t group, uint8_t policer_num, uint16_t packet_len);
bdmf_error_t drv_cnpl_policer_read_command_get(void *policers, uint8_t num_of_policers, bdmf_boolean single);
bdmf_error_t drv_cnpl_policer_police(uint8_t *result, uint8_t group, uint8_t policer_num, uint16_t packet_len);
bdmf_error_t drv_cnpl_policer_read_command_set(uint8_t group, uint8_t policer_num, bdmf_boolean reset_after_read);
bdmf_error_t drv_cnpl_policer_read(void *policers, uint8_t group, uint8_t num_of_policers, bdmf_boolean reset);



bdmf_error_t drv_cnpl_counter_read(cnpl_block_e block_id, uint8_t cnpl_id, uint64_t *counters, uint8_t group, uint16_t start_counter, uint8_t num_of_counters);
bdmf_error_t drv_cnpl_counter_clr(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, uint32_t cntr_id);
bdmf_error_t drv_cnpl_counter_set(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t group, uint32_t cntr_id, uint32_t value);
int drv_cnpl_cli_bufmng_sanity_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
void drv_cnpl_handle_overflow(cnpl_block_e block_id, uint8_t cnpl_id);
void drv_cnpl_default_group_init(cnpl_block_e block_id, uint8_t cnpl_id, uint8_t glb_ctrl_mode);
void drv_cnpl_policer_color_group_init(void);

#define ag_drv_cnpl_cnpl_stat_order_get                              ag_drv_bufmng_counters_cfg_stat_ordr_get
#define ag_drv_cnpl_cnpl_stat_order_set                              ag_drv_bufmng_counters_cfg_stat_ordr_set
#define ag_drv_cnpl_cnpl_stat_max_thr_get                            ag_drv_bufmng_counters_cfg_stat_max_thr_get
#define ag_drv_cnpl_cnpl_stat_max_thr_set                            ag_drv_bufmng_counters_cfg_stat_max_thr_set
#define ag_drv_cnpl_cnpl_stat_rsrv_thr_get                           ag_drv_bufmng_counters_cfg_stat_rsrv_thr_get
#define ag_drv_cnpl_cnpl_stat_rsrv_thr_set                           ag_drv_bufmng_counters_cfg_stat_rsrv_thr_set
#define ag_drv_cnpl_cnpl_stat_hipri_thr_get                          ag_drv_bufmng_counters_cfg_stat_hipri_thr_get
#define ag_drv_cnpl_cnpl_stat_hipri_thr_set                          ag_drv_bufmng_counters_cfg_stat_hipri_thr_set
#define ag_drv_cnpl_cnpl_stat_ctrs_val_get                           ag_drv_bufmng_counters_cfg_stat_ctrs_val_get
#define ag_drv_cnpl_cnpl_stat_ctrs_val_set                           ag_drv_bufmng_counters_cfg_stat_ctrs_val_set
#define ag_drv_cnpl_buf_mng_counters_cfg_stat_cntr_init_set          ag_drv_bufmng_counters_cfg_stat_cntr_init_set
#define ag_drv_cnpl_buf_mng_counters_cfg_stat_hi_wmrk_cfg_set        ag_drv_bufmng_counters_cfg_stat_hi_wmrk_cfg_set
#define ag_drv_cnpl_buf_mng_counters_cfg_stat_cntr_neg_st_get        ag_drv_bufmng_counters_cfg_stat_cntr_neg_st_get
#define ag_drv_cnpl_cnpl_stat_neg_cap_cnt_get                        ag_drv_bufmng_counters_cfg_stat_cnt_neg_cap_cnt_get
#define ag_drv_cnpl_buf_mng_counters_cfg_stat_cnt_neg_cap_cmd_get    ag_drv_bufmng_counters_cfg_stat_cnt_neg_cap_cmd_get

#ifdef USE_BDMF_SHELL
int drv_cnpl_cli_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
int drv_cnpl_cli_bufmng_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms);
void drv_cnpl_cli_init(bdmfmon_handle_t driver_dir);
void drv_cnpl_cli_exit(bdmfmon_handle_t driver_dir);
#endif

#define MAX_NUM_OF_COUNTERS_PER_READ   6

#ifdef __cplusplus
}
#endif

#endif
