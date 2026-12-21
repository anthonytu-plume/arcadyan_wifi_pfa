/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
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

#include "rdd.h"
#include "rdd_defs.h"
#include "data_path_init.h"
#include "rdd_init.h"
#include "rdd_cpu_rx.h"
#include "rdd_tcam_ic.h"
#include "rdp_platform.h"
#ifndef TM_C_CODE
#include "rdd_basic_scheduler.h"
#endif
#include "rdp_drv_sbpm.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "xrdp_drv_psram_ag.h"
#include "xrdp_drv_qm_ag.h"
#include "xrdp_drv_fpm_ag.h"
#include "rdp_common.h"
#include "rdp_drv_dma.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_dqm.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_hash.h"
#include "rdp_drv_bkpt.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_drv_ubus_requ_ag.h"
#include "xrdp_drv_ubus_resp_ag.h"
#include "xrdp_drv_bac_if_ag.h"
#include "rdp_drv_qm.h"
#include "bdmf_data_types.h"
#include "rdd_scheduling.h"
#include "rdd_ghost_reporting.h"
#include "xrdp_drv_xumac_rdp_ag.h"
#include "xrdp_drv_unimac_misc_ag.h"
#include "xrdp_drv_xlif_xrdp0_ag.h"
#include "xrdp_drv_xlif_xrdp1_ag.h"
#include "xrdp_drv_xlif_xrdp2_ag.h"
#ifdef DQM_MINI_FPM_MODE
#include "xrdp_drv_dqm_fpmini_ag.h"
#endif

#include "rdd_ag_ds_tm.h"
#include "rdd_ag_us_tm.h"

#ifdef BUFFER_CONGESTION_MGT
#include "rdd_buffer_congestion_mgt.h"
#endif
#include "xrdp_drv_fpm_fpmini_ag.h"
#include "rdp_drv_dqm.h"
#ifdef DCL_SUPPORT
#include "rdp_drv_dcl.h"
#endif

dpi_params_t *p_dpi_cfg;

extern uint32_t total_length_bytes[];

#if defined(CONFIG_BRCM_SMC_BASED) && defined(CONFIG_BRCM_SMC_BOOT)
extern int bcm_rpc_ba_notify_runner_load_sram_done(void);
#endif

extern DHD_HW_CONFIGURATION_STRUCT g_dhd_hw_config;

FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;
bbh_rx_sdma_profile_t *g_bbh_rx_sdma_profile;
bbh_tx_dma_profile_t *g_bbh_tx_dma_profile;
bbh_tx_sdma_profile_t *g_bbh_tx_sdma_profile;
bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile;
pd_wkup_threshold_t g_lan_pd_wkup_threshold[2] = { {0, 0}, {0, 0} };
pd_fifo_size_t g_lan_pd_fifo_size[LAN_QUEUE_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1} };

queue_to_rnr_t g_bbhtx_lan_queue_profile[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {0,0}, {0,0}, {0,0}, {0,0} };
queue_to_rnr_t g_bbhtx_qm_queue_profile[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {1,0}, {0,0}, {0,0}, {0,0} }; //1 is for indicating that this bbh lan queue is for QM not runner

/* note AE goes to RNR 1 - US core */
queue_to_rnr_t g_lan0_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0,RNR1}, {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0} };
queue_to_rnr_t g_lan1_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0} };
queue_to_rnr_t g_lan2_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0} };
queue_to_rnr_t g_qm_copy_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0} };

queue_to_rnr_t g_bbhtx_lan_qm_q[LAN_QUEUE_PAIRS] = { {0,0}, {0,0}, {0,0}, {0,0} };
queue_to_rnr_t g_qm_lan_qm_q[LAN_QUEUE_PAIRS] = { {1,0}, {0,0}, {0,0}, {0,0} };            //1 is for indicating that this bbh lan queue is for QM not runner


uint8_t dma__num_of_bbhtx_per_dma[DMA_NUM] = {1,2,1,1};
uint8_t dma__num_of_bbhrx_per_dma[DMA_NUM] = {0,4,6,7};
    // this var works in parallel to   bbh_tx_buff_num_new  &  calculate_buffers_offset_tx_new  below

uint8_t dma_bbh_tx_buff_num_new[NUM_OF_PERIPHERALS_PER_DMA] = {32,32,22,10,22,10,24,12,24,12,0,0,0,0,0,0,0};  // order of DMAs but uses  dma__num_of_bbhtx_per_dma

uint8_t dma_bb_source_rx_new[NUM_OF_PERIPHERALS_PER_DMA] = {BB_ID_RX_BBH_5, 0, BB_ID_RX_BBH_13, BB_ID_RX_PON, BB_ID_RX_BBH_4, BB_ID_RX_BBH_7, BB_ID_RX_BBH_8, BB_ID_RX_BBH_9, BB_ID_RX_BBH_10, BB_ID_RX_BBH_11, BB_ID_RX_BBH_0, BB_ID_RX_BBH_1, BB_ID_RX_BBH_2, BB_ID_RX_BBH_3, BB_ID_RX_BBH_12, BB_ID_RX_BBH_14, BB_ID_RX_BBH_15};
uint8_t dma_bb_source_tx_new[NUM_OF_PERIPHERALS_PER_DMA] = { BB_ID_TX_COPY, BB_ID_TX_COPY, BB_ID_TX_LAN, BB_ID_TX_LAN, BB_ID_TX_PON_ETH_PD, BB_ID_TX_PON_ETH_PD, BB_ID_TX_LAN_1, BB_ID_TX_LAN_1, BB_ID_TX_LAN_2, BB_ID_TX_LAN_2,0,0,0,0,0,0,0};

uint8_t dma_strict_priority_rx_new[NUM_OF_PERIPHERALS_PER_DMA] =      {4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4};
uint8_t dma_strict_priority_tx_new[NUM_OF_PERIPHERALS_PER_DMA] =      {8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8,8};
uint8_t dma_rr_weight_rx_new[NUM_OF_PERIPHERALS_PER_DMA] =            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
uint8_t dma_rr_weight_tx_new[NUM_OF_PERIPHERALS_PER_DMA] =            {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};

// DMA
uint8_t g_bbhrx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA] =
    {{0, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 1, 0, 0, 0, 0}, {1, 1, 1, 1, 1, 1, 0, 0}, {1, 1, 1, 1, 1, 1, 1, 0}};
uint8_t g_bbhtx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA] =
    {{1, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 0, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}};

pd_bytes_threshold_t g_lan_pd_bytes_threshold[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN} };
pd_bytes_threshold_t g_wan_pd_bytes_threshold_1g[1] = { {BBH_TX_FIFO_BYTES_THRESHOLD_WAN_1G, BBH_TX_FIFO_BYTES_THRESHOLD_WAN_1G} };
pd_bytes_threshold_t g_wan_pd_bytes_threshold_10g[1] = { {BBH_TX_FIFO_BYTES_THRESHOLD_WAN_10G, BBH_TX_FIFO_BYTES_THRESHOLD_WAN_10G} };
queue_to_rnr_t g_wan_queue_profile[TX_QEUEU_PAIRS] = {
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0},
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}};
queue_to_rnr_t g_wan_qm_q[TX_QEUEU_PAIRS] = {
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0},
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}};



pd_fifo_base_t g_qm_fe_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_QM_FE_FIFO_BASE_0, BBH_TX_QM_FE_FIFO_BASE_1}, {BBH_TX_QM_FE_FIFO_BASE_2, BBH_TX_QM_FE_FIFO_BASE_3},
          {BBH_TX_QM_FE_FIFO_BASE_4, BBH_TX_QM_FE_FIFO_BASE_5}, {BBH_TX_QM_FE_FIFO_BASE_6, BBH_TX_QM_FE_FIFO_BASE_7} };

pd_fifo_size_t g_qm_fe_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_QM_FE_FIFO_SIZE_0, BBH_TX_QM_FE_FIFO_SIZE_1}, {BBH_TX_QM_FE_FIFO_SIZE_2, BBH_TX_QM_FE_FIFO_SIZE_3},
          {BBH_TX_QM_FE_FIFO_SIZE_4, BBH_TX_QM_FE_FIFO_SIZE_5}, {BBH_TX_QM_FE_FIFO_SIZE_6, BBH_TX_QM_FE_FIFO_SIZE_7} };

pd_fifo_base_t g_lan0_fe_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_FIFO_BASE_0, BBH_TX_LAN0_FE_FIFO_BASE_1}, {BBH_TX_LAN0_FE_FIFO_BASE_2, BBH_TX_LAN0_FE_FIFO_BASE_3},
          {BBH_TX_LAN0_FE_FIFO_BASE_4, BBH_TX_LAN0_FE_FIFO_BASE_5}, {BBH_TX_LAN0_FE_FIFO_BASE_6, BBH_TX_LAN0_FE_FIFO_BASE_7} };

pd_fifo_size_t g_lan0_fe_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_FIFO_SIZE_0, BBH_TX_LAN0_FE_FIFO_SIZE_1}, {BBH_TX_LAN0_FE_FIFO_SIZE_2, BBH_TX_LAN0_FE_FIFO_SIZE_3},
          {BBH_TX_LAN0_FE_FIFO_SIZE_4, BBH_TX_LAN0_FE_FIFO_SIZE_5}, {BBH_TX_LAN0_FE_FIFO_SIZE_6, BBH_TX_LAN0_FE_FIFO_SIZE_7} };

pd_fifo_base_t g_lan1_fe_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_FE_FIFO_BASE_0, BBH_TX_LAN1_FE_FIFO_BASE_1}, {BBH_TX_LAN1_FE_FIFO_BASE_2, BBH_TX_LAN1_FE_FIFO_BASE_3},
          {BBH_TX_LAN1_FE_FIFO_BASE_4, BBH_TX_LAN1_FE_FIFO_BASE_5}, {BBH_TX_LAN1_FE_FIFO_BASE_6, BBH_TX_LAN1_FE_FIFO_BASE_7} };

pd_fifo_size_t g_lan1_fe_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_FE_FIFO_SIZE_0, BBH_TX_LAN1_FE_FIFO_SIZE_1}, {BBH_TX_LAN1_FE_FIFO_SIZE_2, BBH_TX_LAN1_FE_FIFO_SIZE_3},
          {BBH_TX_LAN1_FE_FIFO_SIZE_4, BBH_TX_LAN1_FE_FIFO_SIZE_5}, {BBH_TX_LAN1_FE_FIFO_SIZE_6, BBH_TX_LAN1_FE_FIFO_SIZE_7} };

pd_fifo_base_t g_lan2_fe_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_FE_FIFO_BASE_0, BBH_TX_LAN2_FE_FIFO_BASE_1}, {BBH_TX_LAN2_FE_FIFO_BASE_2, BBH_TX_LAN2_FE_FIFO_BASE_3},
          {BBH_TX_LAN2_FE_FIFO_BASE_4, BBH_TX_LAN2_FE_FIFO_BASE_5}, {BBH_TX_LAN2_FE_FIFO_BASE_6, BBH_TX_LAN2_FE_FIFO_BASE_7} };

pd_fifo_size_t g_lan2_fe_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_FE_FIFO_SIZE_0, BBH_TX_LAN2_FE_FIFO_SIZE_1}, {BBH_TX_LAN2_FE_FIFO_SIZE_2, BBH_TX_LAN2_FE_FIFO_SIZE_3},
          {BBH_TX_LAN2_FE_FIFO_SIZE_4, BBH_TX_LAN2_FE_FIFO_SIZE_5}, {BBH_TX_LAN2_FE_FIFO_SIZE_6, BBH_TX_LAN2_FE_FIFO_SIZE_7} };

pd_fifo_base_t g_qm_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_QM_FE_PD_FIFO_BASE_0, BBH_TX_QM_FE_PD_FIFO_BASE_1}, {BBH_TX_QM_FE_PD_FIFO_BASE_2, BBH_TX_QM_FE_PD_FIFO_BASE_3},
          {BBH_TX_QM_FE_PD_FIFO_BASE_4, BBH_TX_QM_FE_PD_FIFO_BASE_5}, {BBH_TX_QM_FE_PD_FIFO_BASE_6, BBH_TX_QM_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_qm_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_QM_FE_PD_FIFO_SIZE_0, BBH_TX_QM_FE_PD_FIFO_SIZE_1}, {BBH_TX_QM_FE_PD_FIFO_SIZE_2, BBH_TX_QM_FE_PD_FIFO_SIZE_3},
          {BBH_TX_QM_FE_PD_FIFO_SIZE_0, BBH_TX_QM_FE_PD_FIFO_SIZE_1}, {BBH_TX_QM_FE_PD_FIFO_SIZE_2, BBH_TX_QM_FE_PD_FIFO_SIZE_3} };

pd_fifo_base_t g_lan0_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_PD_FIFO_BASE_0, BBH_TX_LAN0_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN0_FE_PD_FIFO_BASE_2, BBH_TX_LAN0_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN0_FE_PD_FIFO_BASE_4, BBH_TX_LAN0_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN0_FE_PD_FIFO_BASE_6, BBH_TX_LAN0_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan0_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_PD_FIFO_SIZE_0, BBH_TX_LAN0_FE_PD_FIFO_SIZE_1}, {BBH_TX_LAN0_FE_PD_FIFO_SIZE_2, BBH_TX_LAN0_FE_PD_FIFO_SIZE_3},
          {BBH_TX_LAN0_FE_PD_FIFO_SIZE_4, BBH_TX_LAN0_FE_PD_FIFO_SIZE_5}, {BBH_TX_LAN0_FE_PD_FIFO_SIZE_6, BBH_TX_LAN0_FE_PD_FIFO_SIZE_7} };

pd_fifo_base_t g_lan1_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_FE_PD_FIFO_BASE_0, BBH_TX_LAN1_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN1_FE_PD_FIFO_BASE_2, BBH_TX_LAN1_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN1_FE_PD_FIFO_BASE_4, BBH_TX_LAN1_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN1_FE_PD_FIFO_BASE_6, BBH_TX_LAN1_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan1_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_FE_PD_FIFO_SIZE_0, BBH_TX_LAN1_FE_PD_FIFO_SIZE_1}, {BBH_TX_LAN1_FE_PD_FIFO_SIZE_2, BBH_TX_LAN1_FE_PD_FIFO_SIZE_3},
          {BBH_TX_LAN1_FE_PD_FIFO_SIZE_4, BBH_TX_LAN1_FE_PD_FIFO_SIZE_5}, {BBH_TX_LAN1_FE_PD_FIFO_SIZE_6, BBH_TX_LAN1_FE_PD_FIFO_SIZE_7} };

pd_fifo_base_t g_lan2_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_FE_PD_FIFO_BASE_0, BBH_TX_LAN2_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN2_FE_PD_FIFO_BASE_2, BBH_TX_LAN2_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN2_FE_PD_FIFO_BASE_4, BBH_TX_LAN2_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN2_FE_PD_FIFO_BASE_6, BBH_TX_LAN2_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan2_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_FE_PD_FIFO_SIZE_0, BBH_TX_LAN2_FE_PD_FIFO_SIZE_1}, {BBH_TX_LAN2_FE_PD_FIFO_SIZE_2, BBH_TX_LAN2_FE_PD_FIFO_SIZE_3},
          {BBH_TX_LAN2_FE_PD_FIFO_SIZE_4, BBH_TX_LAN2_FE_PD_FIFO_SIZE_5}, {BBH_TX_LAN2_FE_PD_FIFO_SIZE_6, BBH_TX_LAN2_FE_PD_FIFO_SIZE_7} };

pd_fifo_size_t g_qm_tx_th[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_QM_TX_TH_0, BBH_TX_QM_TX_TH_1}, {BBH_TX_QM_TX_TH_2, BBH_TX_QM_TX_TH_3},
          {BBH_TX_QM_TX_TH_4, BBH_TX_QM_TX_TH_5}, {BBH_TX_QM_TX_TH_6, BBH_TX_QM_TX_TH_7} };

pd_fifo_size_t g_lan0_tx_th[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_TX_TH_0, BBH_TX_LAN0_TX_TH_1}, {BBH_TX_LAN0_TX_TH_2, BBH_TX_LAN0_TX_TH_3},
          {BBH_TX_LAN0_TX_TH_4, BBH_TX_LAN0_TX_TH_5}, {BBH_TX_LAN0_TX_TH_6, BBH_TX_LAN0_TX_TH_7} };

pd_fifo_size_t g_lan1_tx_th[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_TX_TH_0, BBH_TX_LAN1_TX_TH_1}, {BBH_TX_LAN1_TX_TH_2, BBH_TX_LAN1_TX_TH_3},
          {BBH_TX_LAN1_TX_TH_4, BBH_TX_LAN1_TX_TH_5}, {BBH_TX_LAN1_TX_TH_6, BBH_TX_LAN1_TX_TH_7} };

pd_fifo_size_t g_lan2_tx_th[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_TX_TH_0, BBH_TX_LAN2_TX_TH_1}, {BBH_TX_LAN2_TX_TH_2, BBH_TX_LAN2_TX_TH_3},
          {BBH_TX_LAN2_TX_TH_4, BBH_TX_LAN2_TX_TH_5}, {BBH_TX_LAN2_TX_TH_6, BBH_TX_LAN2_TX_TH_7} };

pd_fifo_size_t g_lan_pd_size_base[1] = {{BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}};

queue_to_rnr_t g_wan_queue_to_rnr[TX_QEUEU_PAIRS] = {
          {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0},
          {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0} };

pd_fifo_size_t g_gpon_pd_fifo_size[TX_QEUEU_PAIRS] = {
          {BBH_TX_GPON_PD_FIFO_SIZE_0_7, BBH_TX_GPON_PD_FIFO_SIZE_0_7}, {BBH_TX_GPON_PD_FIFO_SIZE_0_7, BBH_TX_GPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_GPON_PD_FIFO_SIZE_0_7, BBH_TX_GPON_PD_FIFO_SIZE_0_7}, {BBH_TX_GPON_PD_FIFO_SIZE_0_7, BBH_TX_GPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_GPON_PD_FIFO_SIZE_8_15, BBH_TX_GPON_PD_FIFO_SIZE_8_15}, {BBH_TX_GPON_PD_FIFO_SIZE_8_15, BBH_TX_GPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_GPON_PD_FIFO_SIZE_8_15, BBH_TX_GPON_PD_FIFO_SIZE_8_15}, {BBH_TX_GPON_PD_FIFO_SIZE_8_15, BBH_TX_GPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_GPON_PD_FIFO_SIZE_16_23, BBH_TX_GPON_PD_FIFO_SIZE_16_23}, {BBH_TX_GPON_PD_FIFO_SIZE_16_23, BBH_TX_GPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_GPON_PD_FIFO_SIZE_16_23, BBH_TX_GPON_PD_FIFO_SIZE_16_23}, {BBH_TX_GPON_PD_FIFO_SIZE_16_23, BBH_TX_GPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_GPON_PD_FIFO_SIZE_24_31, BBH_TX_GPON_PD_FIFO_SIZE_24_31}, {BBH_TX_GPON_PD_FIFO_SIZE_24_31, BBH_TX_GPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_GPON_PD_FIFO_SIZE_24_31, BBH_TX_GPON_PD_FIFO_SIZE_24_31}, {BBH_TX_GPON_PD_FIFO_SIZE_24_31, BBH_TX_GPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_GPON_PD_FIFO_SIZE_32_39, BBH_TX_GPON_PD_FIFO_SIZE_32_39}, {BBH_TX_GPON_PD_FIFO_SIZE_32_39, BBH_TX_GPON_PD_FIFO_SIZE_32_39},
          {BBH_TX_GPON_PD_FIFO_SIZE_32_39, BBH_TX_GPON_PD_FIFO_SIZE_32_39}, {BBH_TX_GPON_PD_FIFO_SIZE_32_39, BBH_TX_GPON_PD_FIFO_SIZE_32_39} };

pd_wkup_threshold_t g_gpon_pd_wkup_threshold[TX_QEUEU_PAIRS] = {
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH},
          {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}, {BBH_TX_GPON_PD_WAKE_UP_TH, BBH_TX_GPON_PD_WAKE_UP_TH}};


pd_fifo_size_t g_epon_pd_fifo_size[TX_QEUEU_PAIRS] = {
          {BBH_TX_EPON_PD_FIFO_SIZE_0_7, BBH_TX_EPON_PD_FIFO_SIZE_0_7}, {BBH_TX_EPON_PD_FIFO_SIZE_0_7, BBH_TX_EPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_EPON_PD_FIFO_SIZE_0_7, BBH_TX_EPON_PD_FIFO_SIZE_0_7}, {BBH_TX_EPON_PD_FIFO_SIZE_0_7, BBH_TX_EPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_EPON_PD_FIFO_SIZE_8_15, BBH_TX_EPON_PD_FIFO_SIZE_8_15}, {BBH_TX_EPON_PD_FIFO_SIZE_8_15, BBH_TX_EPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_EPON_PD_FIFO_SIZE_8_15, BBH_TX_EPON_PD_FIFO_SIZE_8_15}, {BBH_TX_EPON_PD_FIFO_SIZE_8_15, BBH_TX_EPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_EPON_PD_FIFO_SIZE_16_23, BBH_TX_EPON_PD_FIFO_SIZE_16_23}, {BBH_TX_EPON_PD_FIFO_SIZE_16_23, BBH_TX_EPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_EPON_PD_FIFO_SIZE_16_23, BBH_TX_EPON_PD_FIFO_SIZE_16_23}, {BBH_TX_EPON_PD_FIFO_SIZE_16_23, BBH_TX_EPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_EPON_PD_FIFO_SIZE_24_31, BBH_TX_EPON_PD_FIFO_SIZE_24_31}, {BBH_TX_EPON_PD_FIFO_SIZE_24_31, BBH_TX_EPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_EPON_PD_FIFO_SIZE_24_31, BBH_TX_EPON_PD_FIFO_SIZE_24_31}, {BBH_TX_EPON_PD_FIFO_SIZE_24_31, BBH_TX_EPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_EPON_PD_FIFO_SIZE_32_39, BBH_TX_EPON_PD_FIFO_SIZE_32_39}, {BBH_TX_EPON_PD_FIFO_SIZE_32_39, BBH_TX_EPON_PD_FIFO_SIZE_32_39},
          {BBH_TX_EPON_PD_FIFO_SIZE_32_39, BBH_TX_EPON_PD_FIFO_SIZE_32_39}, {BBH_TX_EPON_PD_FIFO_SIZE_32_39, BBH_TX_EPON_PD_FIFO_SIZE_32_39} };

pd_wkup_threshold_t g_epon_pd_wkup_threshold[TX_QEUEU_PAIRS] = {
          {BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_EPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_EPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_EPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_EPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1},
          {BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_EPON_PD_FIFO_SIZE_32_39 - 1} };

uint8_t bbh_tx__sdma_bb_id_per_bbhtx[NUM_OF_PERIPHERALS_PER_DMA] = {BB_ID_SDMA_COPY,BB_ID_SDMA_COPY,BB_ID_SDMA1,BB_ID_SDMA1,BB_ID_SDMA2,BB_ID_SDMA2,BB_ID_SDMA3,BB_ID_SDMA3,BB_ID_SDMA1,BB_ID_SDMA1,0,0,0,0,0,0,0};//bbhtx_lan, bbhtx_copy,

uint8_t bbh_rx__sdma_bb_id_per_bbhrx[NUM_OF_PERIPHERALS_PER_DMA] = {BB_ID_SDMA3,BB_ID_SDMA3,BB_ID_SDMA3,BB_ID_SDMA3,BB_ID_SDMA2,BB_ID_SDMA1,BB_ID_SDMA1,BB_ID_SDMA2,BB_ID_SDMA2,BB_ID_SDMA2,BB_ID_SDMA2,BB_ID_SDMA2, BB_ID_SDMA3, BB_ID_SDMA1, BB_ID_SDMA3, BB_ID_SDMA3, BB_ID_SDMA1};

int bbh_rx_buff_chunks_profile[NUM_OF_PERIPHERALS_PER_DMA];
int bbh_rx_buff_offsets_profile[NUM_OF_PERIPHERALS_PER_DMA];
int dma_bbh_rx_buff_chunks_profile[NUM_OF_PERIPHERALS_PER_DMA];
int dma_into_urgent_threshold[NUM_OF_PERIPHERALS_PER_DMA];
int dma_out_urgent_threshold[NUM_OF_PERIPHERALS_PER_DMA];

uint8_t bbh_tx_buff_num_new[NUM_OF_PERIPHERALS_PER_DMA] = {32,32,22,10,24,12,24,12,22,10,0,0,0,0,0,0,0};  // this is used by BBHTX order
uint8_t calculate_buffers_offset_tx_new[NUM_OF_PERIPHERALS_PER_DMA] = {0,32,0,22,0,24,0,24,32,54,0,0,0,0,0,0,0}; //this is used byTX BBH order


port_mapping_t emac_port_mapping[]=
    /* bb_rx_id       / bbh_tx_id    / bb_tx_id    / port_index_map / tx_rnr / core  / viq /tm_ds/ TM / TM       / port name */
    /*                /              / bb_tx_id    / bbh_queue      / core   / index /     /idx  / idx/ identity /           */
    {{BB_ID_RX_BBH_0, BBH_TX_ID_LAN2, BB_ID_TX_LAN_2,  0,               12,    2,      0,   2,     0,     3,       "QGPHY0"},    //0
     {BB_ID_RX_BBH_1,  BBH_TX_ID_LAN2, BB_ID_TX_LAN_2, 1,               12,    2,      0,   2,     0,     3,       "QGPHY1"},    //1
     {BB_ID_RX_BBH_2,  BBH_TX_ID_LAN2, BB_ID_TX_LAN_2, 2,               12,    2,      0,   2,     0,     3,       "QGPHY2"},    //2
     {BB_ID_RX_BBH_3,  BBH_TX_ID_LAN2, BB_ID_TX_LAN_2, 3,               12,    2,      0,   2,     0,     3,       "QGPHY3"},    //3
     {BB_ID_RX_BBH_4,  BBH_TX_ID_LAN1, BB_ID_TX_LAN_1, 0,               11,    1,      0,   1,     0,     2,       "not suported"},  //4
     {BB_ID_RX_BBH_5,  BBH_TX_ID_LAN0, BB_ID_TX_LAN,   0,               10,    0,      0,   0,     0,     1,       "XLIF0-ch0"}, //5
     {BB_ID_RX_BBH_6,  BBH_TX_ID_LAN0, BB_ID_TX_LAN,   1,               13,    0,      0,   0,     1,     1,       "XLIF0-ch1"}, //6 - AE to US core
     {BB_ID_RX_BBH_7,  BBH_TX_ID_LAN1, BB_ID_TX_LAN_1, 1,               11,    1,      0,   1,     0,     2,       "XLIF0-ch2"}, //7
     {BB_ID_RX_BBH_8,  BBH_TX_ID_LAN1, BB_ID_TX_LAN_1, 2,               11,    1,      0,   1,     0,     2,       "XLIF1-ch0"}, //8
     {BB_ID_RX_BBH_9,  BBH_TX_ID_LAN1, BB_ID_TX_LAN_1, 3,               11,    1,      0,   1,     0,     2,       "XLIF1-ch1"}, //9
     {BB_ID_RX_BBH_10, BBH_TX_ID_LAN1, BB_ID_TX_LAN_1, 4,               11,    1,      0,   1,     0,     2,       "XLIF1-ch2"}, //10
     {BB_ID_RX_BBH_11, BBH_TX_ID_LAN1, BB_ID_TX_LAN_1, 5,               11,    1,      0,   1,     0,     2,       "XLIF1-ch3"}, //11
     {BB_ID_RX_BBH_12, BBH_TX_ID_LAN2, BB_ID_TX_LAN_2, 4,               12,    2,      0,   2,     0,     3,       "XLIF2-ch0"}, //12
     {BB_ID_RX_BBH_13, BBH_TX_ID_LAN0, BB_ID_TX_LAN,   2,               10,    0,      0,   0,     0,     1,       "XLIF2-ch1"}, //13
     {BB_ID_RX_BBH_14, BBH_TX_ID_LAN2, BB_ID_TX_LAN_2, 5,               12,    2,      0,   2,     0,     3,       "XLIF2-ch2"}, //14
     {BB_ID_RX_BBH_15, BBH_TX_ID_LAN2, BB_ID_TX_LAN_2, 6,               12,    2,      0,   2,     0,     3,       "XLIF2-ch3"}, //15
    };

port_mapping_t pon_port_mapping[]=
    {{BB_ID_RX_PON   , BBH_TX_ID_PON,  BB_ID_TX_PON_ETH_PD,  0,          13,   0,      0,   0,     1,     0,       "PON"}};       //16

uint8_t bbh_to_dma_index[] = {2, 2, 2, 2, 1, 0, 0, 1, 1, 1, 1, 1, 2, 0, 2, 2, 0};

uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                                {[rdpa_port_emac][rdpa_emac0] = RDD_LAN0_VPORT,
                                [rdpa_port_emac][rdpa_emac1] = RDD_LAN1_VPORT,
                                [rdpa_port_emac][rdpa_emac2] = RDD_LAN2_VPORT,
                                [rdpa_port_emac][rdpa_emac3] = RDD_LAN3_VPORT,
                                [rdpa_port_emac][rdpa_emac4] = RDD_LAN4_VPORT,
                                [rdpa_port_emac][rdpa_emac5] = RDD_LAN5_VPORT,
                                [rdpa_port_emac][rdpa_emac6] = RDD_LAN6_VPORT,
                                [rdpa_port_emac][rdpa_emac7] = RDD_LAN7_VPORT,
                                [rdpa_port_emac][rdpa_emac8] = RDD_LAN8_VPORT,
                                [rdpa_port_emac][rdpa_emac9] = RDD_LAN9_VPORT,
                                [rdpa_port_emac][rdpa_emac10] = RDD_LAN10_VPORT,
                                [rdpa_port_emac][rdpa_emac11] = RDD_LAN11_VPORT,
                                [rdpa_port_emac][rdpa_emac12] = RDD_LAN12_VPORT,
                                [rdpa_port_emac][rdpa_emac13] = RDD_LAN13_VPORT,
                                [rdpa_port_emac][rdpa_emac14] = RDD_LAN14_VPORT,
                                [rdpa_port_emac][rdpa_emac15] = RDD_LAN15_VPORT};

bbh_id_e port_bbh_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                                {[rdpa_port_emac][rdpa_emac0] = BBH_ID_0,
                                [rdpa_port_emac][rdpa_emac1] = BBH_ID_1,
                                [rdpa_port_emac][rdpa_emac2] = BBH_ID_2,
                                [rdpa_port_emac][rdpa_emac3] = BBH_ID_3,
                                [rdpa_port_emac][rdpa_emac4] = BBH_ID_4,
                                [rdpa_port_emac][rdpa_emac5] = BBH_ID_5,
                                [rdpa_port_emac][rdpa_emac6] = BBH_ID_6,
                                [rdpa_port_emac][rdpa_emac7] = BBH_ID_7,
                                [rdpa_port_emac][rdpa_emac8] = BBH_ID_8,
                                [rdpa_port_emac][rdpa_emac9] = BBH_ID_9,
                                [rdpa_port_emac][rdpa_emac10] = BBH_ID_10,
                                [rdpa_port_emac][rdpa_emac11] = BBH_ID_11,
                                [rdpa_port_emac][rdpa_emac12] = BBH_ID_12,
                                [rdpa_port_emac][rdpa_emac13] = BBH_ID_13,
                                [rdpa_port_emac][rdpa_emac14] = BBH_ID_14,
                                [rdpa_port_emac][rdpa_emac15] = BBH_ID_15,
                                [rdpa_port_gpon][0] = BBH_ID_PON,
                                [rdpa_port_xgpon][0] = BBH_ID_PON,
                                [rdpa_port_epon][0] = BBH_ID_PON,
                                [rdpa_port_epon_ae][0] = BBH_ID_PON,
                                [rdpa_port_xepon][0] = BBH_ID_PON};


int num_of_lan_cores_with_20g;
int lan_10_g_ports[3];
uint32_t active_ethernet_vic; /* need it for dynamic AE\PON */

static uint8_t _bbh_to_dma_index_get(uint8_t bbh_id)
{
    return bbh_to_dma_index[bbh_id];
}

int bbh_rx_prepare_profile(ports_profile_t *port_profiles)
{
    /* in DMA i dont configure DMA for copy and ignore it in all calculation for profile */

    int dma_avail_chunks[DMA_NUM -1]={DMA_AVAIL_CHUNKS, DMA_AVAIL_CHUNKS, DMA_AVAIL_CHUNKS};
    int dma_total_speed[DMA_NUM -1]={0, 0, 0};
    int dma_next_offset[DMA_NUM -1]={0, 0, 0};
    int chunks = 0;
    uint8_t bbh_id;
    uint8_t dma_index = 0;
    uint8_t dma_index_loop;
    int chunk_inedx = 0;
    num_of_lan_cores_with_20g = 0;
    lan_10_g_ports[0] = 0;
    lan_10_g_ports[1] = 0;
    lan_10_g_ports[2] = 0;


    /* first go over all active ports, give the basic chunks per bbh */
    for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
    {
        /* bbh_id 4 is not existin B0 */
        if (bbh_id == BBH_ID_4)
            continue;

        chunks = 0;
        if (port_profiles[bbh_id].port_enable)
        {
            dma_index = _bbh_to_dma_index_get(bbh_id);
            switch (port_profiles[bbh_id].port_speed)
            {
                case PORT_1_GB:
                    chunks = DMA_CHUNKS_1GB;
                    dma_total_speed[dma_index] += 10;
                break;

                case PORT_2_5_GB:
                    chunks = DMA_CHUNKS_2_5GB;
                    dma_total_speed[dma_index] += 25;
                break;

                case PORT_5_GB:
                    chunks = DMA_CHUNKS_5GB;
                    dma_total_speed[dma_index] += 50;
                break;

                case  PORT_10_GB:
                    chunks = DMA_CHUNKS_10GB;
                    dma_total_speed[dma_index] += 100;
                    lan_10_g_ports[dma_index]++;
                break;

                default:
                    chunks = DMA_CHUNKS_1GB;
                    dma_total_speed[dma_index] += 10;
                break;
            }

        }

        bbh_rx_buff_chunks_profile[bbh_id] = chunks;
        if (chunks > 0)
        {
            dma_avail_chunks[dma_index] -= chunks;
        }
    }

#ifdef DEBUG_PRINT_DMA_PROFILE
    drv_dma_data_path_allocs_dump("DMA allocation before checks");
#endif

    /*validate there are enough resources (up to 32 chunks per DMA and speed of 22.5*/
    for (dma_index_loop = 0; dma_index_loop < (DMA_NUM - 1); dma_index_loop++)
    {
        if (lan_10_g_ports[dma_index_loop] >= 2)
            num_of_lan_cores_with_20g++;

        if (dma_avail_chunks[dma_index_loop] < 0)
        {
            BDMF_TRACE_ERR("cant configure requested ports profile, too much DMA chunks are required for DMA=%d\n", dma_index_loop);
            return BDMF_ERR_NORES;
        }
        if (dma_total_speed[dma_index_loop] > DMA_MAX_SPEED_PER_DMA)
        {
            BDMF_TRACE_ERR("cant configure requested ports profile, requested speed is too high for DMA %d (%d)\n", dma_index_loop, dma_total_speed[dma_index_loop]);
            return BDMF_ERR_NORES;
        }
        if (dma_total_speed[0] + dma_total_speed[1] + dma_total_speed[2] > DMA_MAX_SPEED)
        {
            BDMF_TRACE_ERR("cant configure requested ports profile, requested speed is too high for all portys (> 52GB) (%d)\n", dma_total_speed[0] + dma_total_speed[1] + dma_total_speed[2]);
            return BDMF_ERR_NORES;
        }
    }

    /*give the rest of avail chunks from fastest port to slowlest */
    for (dma_index_loop = 0; dma_index_loop < (DMA_NUM - 1); dma_index_loop++)
    {
        while ((dma_avail_chunks[dma_index_loop] > 0) && (dma_avail_chunks[dma_index_loop] < DMA_AVAIL_CHUNKS)) /* active DMA that doesnt used all chunks */
        {
            for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
            {
                if ((port_profiles[bbh_id].port_enable) && (port_profiles[bbh_id].port_speed==PORT_10_GB) && (dma_avail_chunks[dma_index_loop] > 0) && (_bbh_to_dma_index_get(bbh_id) == dma_index_loop))
                {
                    bbh_rx_buff_chunks_profile[bbh_id] +=1;
                    dma_avail_chunks[dma_index_loop] -=1;
                }
            }

            for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
            {
                if ((port_profiles[bbh_id].port_enable) && (port_profiles[bbh_id].port_speed==PORT_5_GB) && (dma_avail_chunks[dma_index_loop] > 0) && (_bbh_to_dma_index_get(bbh_id) == dma_index_loop))
                {
                    bbh_rx_buff_chunks_profile[bbh_id] +=1;
                    dma_avail_chunks[dma_index_loop] -=1;
                }
            }

            for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
            {
                if ((port_profiles[bbh_id].port_enable) && (port_profiles[bbh_id].port_speed==PORT_2_5_GB) && (dma_avail_chunks[dma_index_loop] > 0) && (_bbh_to_dma_index_get(bbh_id) == dma_index_loop))
                {
                    bbh_rx_buff_chunks_profile[bbh_id] +=1;
                    dma_avail_chunks[dma_index_loop] -=1;
                }
            }

            for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
            {
                if ((port_profiles[bbh_id].port_enable) && (port_profiles[bbh_id].port_speed==PORT_1_GB) && (dma_avail_chunks[dma_index_loop] > 0) && (_bbh_to_dma_index_get(bbh_id) == dma_index_loop))
                {
                    bbh_rx_buff_chunks_profile[bbh_id] +=1;
                    dma_avail_chunks[dma_index_loop] -=1;
                }
            }
        }
    }

    /*chunks was configured, now configure offset per bbh*/
    for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
    {
        if (port_profiles[bbh_id].port_enable)
        {
            bbh_rx_buff_offsets_profile[bbh_id] = dma_next_offset[_bbh_to_dma_index_get(bbh_id)];
            dma_next_offset[_bbh_to_dma_index_get(bbh_id)] += bbh_rx_buff_chunks_profile[bbh_id];
        }
        else
            bbh_rx_buff_offsets_profile[bbh_id] = 0;
    }

    /* now configure chunks orginized by DMA0,WAN,DMA1,DMA2 */
    chunk_inedx = 0;
    for (bbh_id = 0; bbh_id < BBH_ID_NUM - 1; bbh_id++)
    {
        if (_bbh_to_dma_index_get(bbh_id) == 0)
        {
            dma_bbh_rx_buff_chunks_profile[chunk_inedx++] = bbh_rx_buff_chunks_profile[bbh_id];
        }
    }
    dma_bbh_rx_buff_chunks_profile[chunk_inedx++] = bbh_rx_buff_chunks_profile[BBH_ID_PON];

    for (bbh_id = 0; bbh_id < BBH_ID_NUM - 1; bbh_id++)
    {
        if (_bbh_to_dma_index_get(bbh_id) == 1)
        {
            dma_bbh_rx_buff_chunks_profile[chunk_inedx++] = bbh_rx_buff_chunks_profile[bbh_id];
        }
    }

    for (bbh_id = 0; bbh_id < BBH_ID_NUM - 1; bbh_id++)
    {
        if (_bbh_to_dma_index_get(bbh_id) == 2)
        {
            dma_bbh_rx_buff_chunks_profile[chunk_inedx++] = bbh_rx_buff_chunks_profile[bbh_id];
        }
    }

    /* now configure in out thresholds */
    for (bbh_id = 0; bbh_id < BBH_ID_NUM ; bbh_id++)
    {
        switch(dma_bbh_rx_buff_chunks_profile[bbh_id])
        {
            case 0:case 1:case 2: case 3:
                dma_into_urgent_threshold[bbh_id] = 0;
                dma_out_urgent_threshold[bbh_id] =  0;
            break;

            case 4: case 5:
                dma_into_urgent_threshold[bbh_id] = 2;
                dma_out_urgent_threshold[bbh_id] =  1;
            break;

            case 6: case 7:
                dma_into_urgent_threshold[bbh_id] = 4;
                dma_out_urgent_threshold[bbh_id] =  2;
            break;

            case 8: case 9:
                dma_into_urgent_threshold[bbh_id] = 5;
                dma_out_urgent_threshold[bbh_id] =  3;
            break;

            case 10: case 11:
                dma_into_urgent_threshold[bbh_id] = 6;
                dma_out_urgent_threshold[bbh_id] =  4;
            break;

            case 12: case 13:
                dma_into_urgent_threshold[bbh_id] = 8;
                dma_out_urgent_threshold[bbh_id] =  5;
            break;

            case 14: case 15:
                dma_into_urgent_threshold[bbh_id] = 9;
                dma_out_urgent_threshold[bbh_id] =  5;
            break;

            default:
                dma_into_urgent_threshold[bbh_id] = (dma_bbh_rx_buff_chunks_profile[bbh_id] * 7) / 10 ;
                dma_out_urgent_threshold[bbh_id] = ((dma_bbh_rx_buff_chunks_profile[bbh_id] * 3) / 10) + 1 ;
            break;
        }
    }

    /* AE get same as PON DMA configuration but it doesnt affect counting */
    bbh_rx_buff_chunks_profile[BBH_ID_AE] = bbh_rx_buff_chunks_profile[BBH_ID_PON];
    bbh_rx_buff_offsets_profile[BBH_ID_AE] = bbh_rx_buff_offsets_profile[BBH_ID_PON];

#ifdef DEBUG_PRINT_DMA_PROFILE
    drv_dma_data_path_allocs_dump("DMA allocation final");
#endif

    return BDMF_ERR_OK;
}


int bbh_rx_cfg(bbh_id_e bbh_id, ports_profile_t *port_profiles)
{
    uint8_t i, viq_num = 0;
    bdmf_error_t rc;
    bbh_rx_config cfg;

    xrdp_memset(&cfg, 0, sizeof(bbh_rx_config));

    cfg.sdma_chunks_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[bbh_id]);
    cfg.disp_bb_id = BB_ID_DISPATCHER_REORDER;
    cfg.sbpm_bb_id = BB_ID_SBPM;

    if (bbh_id == BBH_ID_PON)
        cfg.normal_viq = DISP_REOR_VIQ_BBH_PON_RX_NORMAL;
    else if (bbh_id == BBH_ID_AE)
    {
        viq_num = active_ethernet_vic;
        cfg.normal_viq = viq_num;
    }
    else
    {
        for (i = 0; i < bbh_id; i++)
        {
            BUG_ON(!port_profiles);
            if (port_profiles[i].port_enable)
                viq_num++;
        }
        cfg.normal_viq = viq_num;
    }

    /* There's no exclusive viqs for non PON BBHs, therefore, excl viq configuration of BBH RX is the same as normal VIQ*/
    cfg.excl_viq = (bbh_id == BBH_ID_PON) ? DISP_REOR_VIQ_BBH_PON_RX_EXCL : viq_num;
    cfg.excl_cfg.exc_en = (bbh_id == BBH_ID_PON);

    if (IS_WAN_RX_PORT(bbh_id))
    {
        cfg.min_pkt_size[0] = MIN_WAN_PKT_SIZE;

        cfg.min_pkt_size[1] = MIN_OMCI_PKT_SIZE;
        cfg.max_pkt_size[1] = MAX_OMCI_PKT_SIZE;
    }
    else
    {
        cfg.min_pkt_size[0] = MIN_ETH_PKT_SIZE;
    }

    cfg.max_pkt_size[0] = p_dpi_cfg->max_pkt_size;
    cfg.crc_omit_dis = 0;
    cfg.sop_offset = SOP_OFFSET;
    cfg.per_flow_th = BBH_RX_FLOWS_32_255_GROUP_DIVIDER;
    cfg.max_otf_sbpm = DRV_BBH_RX_MAXIMUM_OTF_SBPM_REQUESTS_DEFAULT_VAL;

    rc = drv_bbh_rx_configuration_set(bbh_id, &cfg);
    rc = rc ? rc : drv_bbh_rx_min_max_pkt_sel_flow_init(bbh_id);
    return rc;
}
int first_time_pon_init = 1;
int bbh_rx_pon_init(int wan_bbh)
{
    bdmf_error_t rc;
    bbh_rx_pattern_recog pattern_recog = {};
    bbh_rx_mac_mode mac_mode;
    bbh_rx_general_configuration_rxrstrst general_configuration_rxrstrst;
    mac_mode.macmode = (wan_bbh == MAC_TYPE_EPON || wan_bbh == MAC_TYPE_XEPON);
    mac_mode.gponmode = (wan_bbh == MAC_TYPE_XGPON);
    mac_mode.macvdsl = 0;
    mac_mode.maciswanen = 0;
    mac_mode.maciswan = 0;

    /* BBH-RX mactype init */
#ifdef CONFIG_BRCM_QEMU
    /* in qemu always use XGS */
    mac_mode.macmode = 0;
    mac_mode.gponmode = 1;
#endif
    rc = ag_drv_bbh_rx_mac_mode_set(BBH_ID_PON, &mac_mode);


    if (wan_bbh == MAC_TYPE_GPON || wan_bbh == MAC_TYPE_XGPON)
    {
        rc = rc ? rc : ag_drv_bbh_rx_ploam_en_set(BBH_ID_PON, 1);
        rc = rc ? rc : ag_drv_bbh_rx_user_priority3_en_set(BBH_ID_PON, 1);
    }

    rc = rc ? rc : bbh_rx_cfg(BBH_ID_PON, 0);
    /* next part required for dynamic AE\PON */

    rc = rc ? rc : rdd_ag_us_tm_wan_0_bb_destination_table_set(pon_port_mapping[0].bb_tx_id | (pon_port_mapping[0].bbh_queue << 6));

    dma_bb_source_rx_new[3] = BB_ID_RX_PON;
    drv_dma_data_path_sdma_init();
    /* if traffic pass need to reset DMA POINTERS_RESET (PTRRST) bit 3, BBH_RX.BBH_RX.BBHRX_General_configuration.RXRSTRST (bit 7)*/
    ag_drv_dma_config_ptrrst_set(1, 1<<3);
    ag_drv_dma_config_ptrrst_set(1, 0);

    ag_drv_bbh_rx_general_configuration_rxrstrst_get(BBH_ID_PON, &general_configuration_rxrstrst);
    general_configuration_rxrstrst.sdmarst = 1;
    ag_drv_bbh_rx_general_configuration_rxrstrst_set(BBH_ID_PON, &general_configuration_rxrstrst);
    general_configuration_rxrstrst.sdmarst = 0;
    ag_drv_bbh_rx_general_configuration_rxrstrst_set(BBH_ID_PON, &general_configuration_rxrstrst);

    /* end of dynamic AE\PON section */

    if (wan_bbh == MAC_TYPE_EPON || wan_bbh == MAC_TYPE_XEPON)
    {
        pattern_recog.patterndatamsb = EPON_CONTROL_PATTERN_MSB;
        pattern_recog.patterndatalsb = EPON_CONTROL_PATTERN_LSB;
        pattern_recog.patternmaskmsb = EPON_CONTROL_PATTERN_MASK_MSB;
        pattern_recog.patternmasklsb = EPON_CONTROL_PATTERN_MASK_LSB;
        pattern_recog.pattenoffset = 1;
        rc = rc ? rc : ag_drv_bbh_rx_pattern_recog_set(BBH_ID_PON, &pattern_recog);
        rc = rc ? rc : ag_drv_bbh_rx_pattern_en_set(BBH_ID_PON, 1);
    }
    if (rc)
    {
        BDMF_TRACE_ERR("Error whlie configuring wan bbh_rx %d\n", BBH_ID_PON);
        return rc;
    }
	
	if (first_time_pon_init == 1)
    {
        first_time_pon_init = 0;
        return rc;
    }
    rc = ag_drv_bbh_rx_general_configuration_enable_set(BBH_ID_PON, 1, 1);
	
    general_configuration_rxrstrst.dispnormal = 1;
    general_configuration_rxrstrst.dispcredit = DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ;
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_rxrstrst_set(BBH_ID_PON, &general_configuration_rxrstrst);

    general_configuration_rxrstrst.dispnormal = 0;
    general_configuration_rxrstrst.dispcredit = 0;
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_rxrstrst_set(BBH_ID_PON, &general_configuration_rxrstrst);

    general_configuration_rxrstrst.dispexclusive = 1;
    general_configuration_rxrstrst.dispcredit = DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ;
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_rxrstrst_set(BBH_ID_PON, &general_configuration_rxrstrst);

    general_configuration_rxrstrst.dispexclusive = 0;
    general_configuration_rxrstrst.dispcredit = 0;
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_rxrstrst_set(BBH_ID_PON, &general_configuration_rxrstrst);
    if (rc)
        BDMF_TRACE_ERR("Error 1 whlie configuring wan bbh_rx %d\n", BBH_ID_PON);
    return rc;
}

int skip_bbh_rx_init(bbh_id_e bbh_id)
{
    /* bbh_id 4 is not existin B0 */
    if (bbh_id == BBH_ID_4)
        return 1;

    /* ACTIVE_ETHERNET is enabled only when needed, not in general initlization */
    if (bbh_id == BBH_ID_AE)
        return 1;
    
    return 0;
}

int sbpm_init(void)
{
    bdmf_error_t rc;
    uint16_t base_addr;
    uint16_t init_offset;
    sbpm_thr_ug thr_ug = {};

    /* base address and offset */
    base_addr = SBPM_BASE_ADDRESS;
    init_offset = SBPM_INIT_OFFSET;

    rc = ag_drv_sbpm_regs_init_free_list_set(base_addr, init_offset, 0, 0);


    rc = rc ? rc : drv_sbpm_thr_ug0_get(&thr_ug);
    thr_ug.bn_thr = SBPM_UG0_BN_THRESHOLD;
    /* TODO : temporary : for primitive Ingress Qos implementation in FW */
    thr_ug.excl_low_thr = SBPM_UG0_EXCL_LOW_THRESHOLD;
    thr_ug.excl_low_hyst = SBPM_UG0_EXCL_LOW_HIST;

    thr_ug.excl_high_thr = SBPM_UG0_EXCL_HIGH_THRESHOLD;
    thr_ug.excl_high_hyst = SBPM_UG0_EXCL_HIGH_HIST;
    rc = rc ? rc : drv_sbpm_thr_ug0_set(&thr_ug);
    ag_drv_sbpm_regs_sbpm_ug0_trsh_set(SBPM_UG0_THRESHOLD, SBPM_UG0_HYSTERESIS);


    rc = rc ? rc : drv_sbpm_thr_ug1_get(&thr_ug);
    thr_ug.bn_thr = SBPM_UG1_BN_THRESHOLD;
    thr_ug.excl_low_thr = SBPM_UG1_EXCL_LOW_THRESHOLD;
    thr_ug.excl_low_hyst = SBPM_UG1_EXCL_LOW_HIST;
    thr_ug.excl_high_thr = SBPM_UG1_EXCL_HIGH_THRESHOLD;
    thr_ug.excl_high_hyst = SBPM_UG1_EXCL_HIGH_HIST;
    rc = rc ? rc : drv_sbpm_thr_ug1_set(&thr_ug);
    ag_drv_sbpm_regs_sbpm_bac_underrun_set(1);
    ag_drv_sbpm_regs_sbpm_ug1_trsh_set(SBPM_UG1_THRESHOLD, SBPM_UG1_HYSTERESIS);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize sbpm driver\n");

    return rc;
}

int bbh_tx_pon_init(int wantype)
{
    bbh_tx_config config;
    bbh_tx_wan_configurations_epncfg wan_configurations_epncfg;
    uint8_t i;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc;
    pd_fifo_base_t gpon_pd_fifo_base[TX_QEUEU_PAIRS] = {};
    pd_fifo_base_t epon_pd_fifo_base[TX_QEUEU_PAIRS] = {};
    pd_bytes_threshold_t *pd_bytes_threshold;
    bbh_tx_common_configurations_general_cfg cfg ={
            .dsdma = 1,
            .agg640 = 1,
            .pair256 = 1,
            .macdrop = 0,
            .embhdr = 1,
            .ecnrmrk = 1,
            .dblsop = 0,
            .fpmini = 1,
            .crdtfix = 0,
            .discopycrdt = 0
            };

    gpon_pd_fifo_base[0].base0 = 0;
    gpon_pd_fifo_base[0].base1 = gpon_pd_fifo_base[0].base0 + g_gpon_pd_fifo_size[0].size0 + 1;

    epon_pd_fifo_base[0].base0 = 0;
    epon_pd_fifo_base[0].base1 = epon_pd_fifo_base[0].base0 + g_epon_pd_fifo_size[0].size0 + 1;

    for (i = 1; i < TX_QEUEU_PAIRS; i++)
    {
        gpon_pd_fifo_base[i].base0 = gpon_pd_fifo_base[i-1].base1 + g_gpon_pd_fifo_size[i-1].size1 + 1;
        gpon_pd_fifo_base[i].base1 = gpon_pd_fifo_base[i].base0 + g_gpon_pd_fifo_size[i].size0 + 1;

        epon_pd_fifo_base[i].base0 = epon_pd_fifo_base[i-1].base1 + g_epon_pd_fifo_size[i-1].size1 + 1;
        epon_pd_fifo_base[i].base1 = epon_pd_fifo_base[i].base0 + g_epon_pd_fifo_size[i].size0 + 1;
    }

    xrdp_memset(&config, 0, sizeof(bbh_tx_config));

    config.mac_type = wantype;

    /* cores which sending PDs */
    config.rnr_cfg[0].rnr_src_id = get_runner_idx(us_tm_runner_image);
    config.src_id.stsrnrsrc = get_runner_idx(us_tm_runner_image);

    if (config.mac_type == MAC_TYPE_EPON)
    {
        rc = ag_drv_bbh_tx_dma_epon_urgent_set(BBH_TX_WAN_ID, EPON_URGENT_REQUEST_ENABLE);
        rc = rc ? rc : ag_drv_bbh_tx_sdma_epon_urgent_set(BBH_TX_WAN_ID, EPON_URGENT_REQUEST_DISABLE);
        rc = ag_drv_bbh_tx_common_configurations_arb_cfg_set(BBH_TX_WAN_ID, 0);

        config.wan_queue_cfg.pd_fifo_base = epon_pd_fifo_base;
        config.wan_queue_cfg.pd_fifo_size = g_epon_pd_fifo_size;
        config.wan_queue_cfg.pd_wkup_threshold = g_epon_pd_wkup_threshold;
        pd_bytes_threshold = g_wan_pd_bytes_threshold_1g;

        config.rnr_cfg[0].tcont_addr = IMAGE_13_BBH_TX_EPON_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].task_number = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.rnr_cfg[0].ptr_addr = IMAGE_13_BBH_TX_EPON_EGRESS_COUNTER_TABLE_ADDRESS >> 3;



        /* enable per queue task number */
        config.per_q_task.task0 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.per_q_task.task1 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.per_q_task.task2 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.per_q_task.task3 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.per_q_task.task4 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.per_q_task.task5 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.per_q_task.task6 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
        config.per_q_task.task7 = IMAGE_13_US_TM_WAN_EPON_THREAD_NUMBER;
    }
    else
    {
        rc = ag_drv_bbh_tx_dma_epon_urgent_set(BBH_TX_WAN_ID, EPON_URGENT_REQUEST_DISABLE);
        rc = rc ? rc : ag_drv_bbh_tx_sdma_epon_urgent_set(BBH_TX_WAN_ID, EPON_URGENT_REQUEST_DISABLE);
        /* priority for transmitting Q */
        rc = rc ? rc : ag_drv_bbh_tx_common_configurations_arb_cfg_set(BBH_TX_WAN_ID, 1);

        config.wan_queue_cfg.pd_fifo_base = gpon_pd_fifo_base;
        config.wan_queue_cfg.pd_fifo_size = g_gpon_pd_fifo_size;
        config.wan_queue_cfg.pd_wkup_threshold = g_gpon_pd_wkup_threshold;
        pd_bytes_threshold = g_wan_pd_bytes_threshold_10g;

        config.rnr_cfg[0].tcont_addr = IMAGE_13_US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].task_number = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.rnr_cfg[0].ptr_addr = IMAGE_13_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

        /* enable per queue task number */
        config.per_q_task.task0 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task1 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task2 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task3 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task4 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task5 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task6 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task7 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
    }

    if ((config.mac_type == MAC_TYPE_XEPON) || (config.mac_type == MAC_TYPE_EPON))
    {
        /*
        sendrdptr:
        => in xepon, the BBH generates the STS message from the PD
            so no need to send rd pointer to the runner, but we keep this option
            in case the runner would like to check that the STS fifo is not full before sending a PD.
        => In epon, this bit should be set anyway.
        */
        ag_drv_bbh_tx_wan_configurations_epncfg_get(BBH_TX_WAN_ID, &wan_configurations_epncfg);
        if (config.mac_type == MAC_TYPE_XEPON)
        {
            wan_configurations_epncfg.sendrdptr = 0;
        }
        else if (config.mac_type == MAC_TYPE_EPON)
        {
            wan_configurations_epncfg.sendrdptr = 1;
        }
        ag_drv_bbh_tx_wan_configurations_epncfg_set(BBH_TX_WAN_ID, &wan_configurations_epncfg);
        rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(BBH_TX_WAN_ID, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE, 0);
    }
    else
    {
        rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(BBH_TX_WAN_ID, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE, 1);
    }

    /* only one core runner for EPON sts */
    config.sts_rnr_cfg[0].tcont_addr = IMAGE_13_US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
    config.sts_rnr_cfg[0].task_number = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
    config.sts_rnr_cfg[0].ptr_addr = IMAGE_13_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;



    /* configurations for reporting core (DBR\GHOST) */
    config.msg_rnr_cfg[0].tcont_addr = IMAGE_13_REPORT_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
    config.msg_rnr_cfg[0].ptr_addr = IMAGE_13_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_ADDRESS >> 3;
    config.msg_rnr_cfg[0].task_number = REPORTING_THREAD_NUMBER;
    config.wan_queue_cfg.queue_to_rnr = g_wan_queue_to_rnr;
    config.wan_queue_cfg.queue_profile = g_wan_queue_profile;
    config.wan_queue_cfg.qm_q = g_wan_qm_q;
    config.wan_queue_cfg.pd_bytes_threshold_en = 1;
    config.wan_queue_cfg.pd_bytes_threshold = pd_bytes_threshold;
    config.wan_queue_cfg.pd_empty_threshold = 1;
    config.src_id.fpmsrc = BB_ID_FPM;
    config.src_id.sbpmsrc = BB_ID_SBPM;
    config.src_id.msgrnrsrc = get_runner_idx(reporting_runner_image);

    config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[BBH_TX_WAN_ID]);
    config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[BBH_TX_WAN_ID]);
    config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_WAN_ID]);

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

    config.base_addr_low.addr[1] = 0;
    config.base_addr_high.addr[1] = 0;

    config.rnr_cfg[0].skb_addr = IMAGE_13_US_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;
    config.rnr_cfg[1].skb_addr = IMAGE_13_US_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;

    rc = rc ? rc : drv_bbh_tx_configuration_set(BBH_TX_WAN_ID, &config);
    rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(BBH_TX_WAN_ID, config.dma_cfg->descsize);
    rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(BBH_TX_WAN_ID,  config.sdma_cfg->descsize);

    ag_drv_bbh_tx_wan_configurations_stssize_set(BBH_TX_WAN_ID, STSSIZE, STSSIZE);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize wantype in bbh_tx driver");


    /* init gem counters to reset */
    ag_drv_bbh_tx_wan_configurations_gemctrinit_set(BBH_TX_WAN_ID, 1, 0);
   
    /* bbh tx configuration */

    cfg.cntraddcrc = 1;

    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_general_cfg_set(BBH_TX_ID_PON, &cfg); 

    /* if traffic pass need to reset DMA POINTERS_RESET (PTRRST) bit 10 and 11*/
    ag_drv_dma_config_ptrrst_set(1, (1<<10 | 1<<11));
    ag_drv_dma_config_ptrrst_set(1, 0);
    return rc;
}

int bbh_tx_lan_init(bbh_id_e bbh_id)
{
    bbh_tx_config config;
    uint8_t i;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc;
    uint8_t init;
    uint16_t min_pd ;
    uint16_t min_data ;
    bdmf_boolean use_buf_rdy;
    pd_fifo_base_t lan_pd_fifo_base[LAN_QUEUE_PAIRS] = {};

    /* init fifo base arrays */
    lan_pd_fifo_base[0].base0 = 0;
    lan_pd_fifo_base[0].base1 = lan_pd_fifo_base[0].base0 + g_lan_pd_fifo_size[0].size0 + 1;

    for (i = 1; i < LAN_QUEUE_PAIRS; ++i)
    {
        lan_pd_fifo_base[i].base0 = lan_pd_fifo_base[i-1].base1 + g_lan_pd_fifo_size[i-1].size1 + 1;
        lan_pd_fifo_base[i].base1 = lan_pd_fifo_base[i].base0 + g_lan_pd_fifo_size[i].size0 + 1;
    }

    xrdp_memset(&config, 0, sizeof(bbh_tx_config));

    /* cores which sending PDs */
    config.mac_type = MAC_TYPE_GPON; /* The unified BBH TX is based on GPON BBH TX */

    switch (bbh_id)
    {
    case BBH_TX_ID_LAN0:
        config.lan_queue_cfg.fe_fifo_base = g_lan0_fe_fifo_base;
        config.lan_queue_cfg.fe_fifo_size = g_lan0_fe_size_base;
        config.lan_queue_cfg.fe_pd_fifo_base = g_lan0_fe_pd_fifo_base;
        config.lan_queue_cfg.fe_pd_fifo_size = g_lan0_fe_pd_size_base;
        config.lan_queue_cfg.lan_tx_th = g_lan0_tx_th;

        config.rnr_cfg[0].rnr_src_id = get_runner_idx(ds_tm_runner_image);
        config.rnr_cfg[0].tcont_addr = IMAGE_10_DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].task_number = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;
        config.rnr_cfg[0].ptr_addr = IMAGE_10_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

        /* enable per queue task number */
        config.per_q_task.task0 = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;
        

        /* AE to US core*/
        config.per_q_task.task1 = IMAGE_13_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task2 = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task3 = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task4 = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task5 = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task6 = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task7 = IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER;

        config.lan_queue_cfg.queue_to_rnr = g_lan0_queue_to_rnr;
        config.lan_queue_cfg.queue_profile = g_bbhtx_lan_queue_profile;
        config.lan_queue_cfg.qm_q = g_bbhtx_lan_qm_q;
        break;

    case BBH_TX_ID_LAN1:
        config.lan_queue_cfg.fe_fifo_base = g_lan1_fe_fifo_base;
        config.lan_queue_cfg.fe_fifo_size = g_lan1_fe_size_base;
        config.lan_queue_cfg.fe_pd_fifo_base = g_lan1_fe_pd_fifo_base;
        config.lan_queue_cfg.fe_pd_fifo_size = g_lan1_fe_pd_size_base;
        config.lan_queue_cfg.lan_tx_th = g_lan1_tx_th;
        config.rnr_cfg[0].rnr_src_id = get_runner_idx(ds_tm_1_runner_image);
        config.rnr_cfg[0].tcont_addr = IMAGE_11_DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].task_number = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
        config.rnr_cfg[0].ptr_addr = IMAGE_11_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

        /* enable per queue task number */

        config.per_q_task.task0 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task1 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task2 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task3 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task4 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task5 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
#if defined(CONFIG_RUNNER_CSUM_HW_OFFLOAD)
        config.per_q_task.task6 = IMAGE_3_IMAGE_3_CPU_TX_0_THREAD_NUMBER;
        config.per_q_task.task7 = IMAGE_3_IMAGE_3_CPU_TX_1_THREAD_NUMBER;
        /* GSO checksum offload, each task uses one bbh_tx channel */
        ag_drv_bbh_tx_unified_configurations_chksumq_set(bbh_id, 3 /* bbh_tx pair 3 */, 1 /* queue 6 */, 1 /* queue 7 */);
#else
        config.per_q_task.task6 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task7 = IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER;
#endif

        config.lan_queue_cfg.queue_to_rnr = g_lan1_queue_to_rnr;
        config.lan_queue_cfg.queue_profile = g_bbhtx_lan_queue_profile;
        config.lan_queue_cfg.qm_q = g_bbhtx_lan_qm_q;
        break;

    case BBH_TX_ID_LAN2:
        config.lan_queue_cfg.fe_fifo_base = g_lan2_fe_fifo_base;
        config.lan_queue_cfg.fe_fifo_size = g_lan2_fe_size_base;
        config.lan_queue_cfg.fe_pd_fifo_base = g_lan2_fe_pd_fifo_base;
        config.lan_queue_cfg.fe_pd_fifo_size = g_lan2_fe_pd_size_base;
        config.lan_queue_cfg.lan_tx_th = g_lan2_tx_th;
        config.rnr_cfg[0].rnr_src_id = get_runner_idx(ds_tm_2_runner_image);
        config.rnr_cfg[0].tcont_addr = IMAGE_12_DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].task_number = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
        config.rnr_cfg[0].ptr_addr = IMAGE_12_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

        /* enable per queue task number */
        config.per_q_task.task0 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task1 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task2 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task3 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task4 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task5 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
        config.per_q_task.task6 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
#if defined(CONFIG_RUNNER_CSUM_HW_OFFLOAD)
        /* CSO_BBH_TX_OFFLOAD_CHANNEL == task (queue) 7 ==> engine 3 == 7/2 */
#if !defined(CONFIG_CPU_RX_FROM_XPM)
        config.per_q_task.task7 = CPU_RX_COPY_THREAD_NUMBER;
#else
        config.per_q_task.task7 = CPU_RX_CSO_THREAD_NUMBER;
#endif
        ag_drv_bbh_tx_unified_configurations_chksumq_set(bbh_id, CSO_BBH_TX_OFFLOAD_CHANNEL/2, 0 /* queue 6 */, 1 /* queue 7 */);
#else
        config.per_q_task.task7 = IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER;
#endif

        config.lan_queue_cfg.queue_to_rnr = g_lan2_queue_to_rnr;
        config.lan_queue_cfg.queue_profile = g_bbhtx_lan_queue_profile;
        config.lan_queue_cfg.qm_q = g_bbhtx_lan_qm_q;
        break;

    case BBH_ID_QM_COPY:
        config.lan_queue_cfg.fe_fifo_base = g_qm_fe_fifo_base;
        config.lan_queue_cfg.fe_fifo_size = g_qm_fe_size_base;
        config.lan_queue_cfg.fe_pd_fifo_base = g_qm_fe_pd_fifo_base;
        config.lan_queue_cfg.fe_pd_fifo_size = g_qm_fe_pd_size_base;
        config.lan_queue_cfg.lan_tx_th = g_qm_tx_th;
        config.lan_queue_cfg.queue_to_rnr = g_qm_copy_queue_to_rnr;
        config.lan_queue_cfg.queue_profile = g_bbhtx_qm_queue_profile;
        config.lan_queue_cfg.qm_q = g_qm_lan_qm_q;
        break;

    default:
        BDMF_TRACE_ERR("Failed to Configure bbh_tx driver. Unknown BBH_ID : %d", bbh_id);
        return -1;
    }

    config.rnr_cfg[1].rnr_src_id = get_runner_idx(us_tm_runner_image);
    config.rnr_cfg[1].tcont_addr = IMAGE_13_US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
    config.rnr_cfg[1].ptr_addr = IMAGE_13_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;
    config.rnr_cfg[1].task_number = IMAGE_13_US_TM_WAN_THREAD_NUMBER;

    /* For Ethernet port working in MDU mode, PD FIFO size should be configured to 4 (and not 8). */
    config.lan_queue_cfg.pd_fifo_base = lan_pd_fifo_base;
    config.lan_queue_cfg.pd_fifo_size = g_lan_pd_size_base;

    /* why it says in the regge it is used for epon */
    config.lan_queue_cfg.pd_wkup_threshold = g_lan_pd_wkup_threshold;
    config.lan_queue_cfg.pd_bytes_threshold = g_lan_pd_bytes_threshold;

    /* pd_prefetch_byte_threshold feature not enabled */
    config.lan_queue_cfg.pd_bytes_threshold_en = 0;
    config.lan_queue_cfg.pd_empty_threshold = 1;

    config.src_id.fpmsrc = BB_ID_FPM;
    config.src_id.sbpmsrc = BB_ID_SBPM;

    config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[bbh_id]);
    config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[bbh_id]);
    config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[bbh_id]);

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

    config.base_addr_low.addr[1] = 0;
    config.base_addr_high.addr[1] = 0;

    config.rnr_cfg[0].skb_addr = IMAGE_12_DS_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;
    config.rnr_cfg[1].skb_addr = IMAGE_12_DS_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;

    rc = drv_bbh_tx_configuration_set(bbh_id, &config);
    rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_eee_set(bbh_id, 0xff);

    ag_drv_bbh_tx_unified_configurations_fe_credits_get(bbh_id, &init, &min_pd, &min_data, &use_buf_rdy);

    /*init the bbh credits , need to init for WAN ?*/
    ag_drv_bbh_tx_unified_configurations_fe_credits_set(bbh_id, 0xFF, min_pd, min_data, use_buf_rdy);
    ag_drv_bbh_tx_unified_configurations_fe_credits_set(bbh_id, 0, min_pd, min_data, use_buf_rdy);
    ag_drv_bbh_tx_unified_configurations_ts_set(bbh_id, 0xFF);

    rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(bbh_id, config.dma_cfg->descsize);
    rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(bbh_id, config.sdma_cfg->descsize);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(bbh_id, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE, 1);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize bbh_tx driver");

    return rc;
}

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

/* used to init sram from the system_object */
static void runner_sram_init(void)
{
    uint8_t core_index;
    rnr_regs_cfg_gen_cfg cfg_gen_cfg;

    drv_rnr_cores_addr_init();

    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
         ag_drv_rnr_regs_cfg_gen_cfg_get(core_index, &cfg_gen_cfg);

         cfg_gen_cfg.zero_data_mem = 1;
         cfg_gen_cfg.zero_context_mem = 1;
         ag_drv_rnr_regs_cfg_gen_cfg_set(core_index, &cfg_gen_cfg);
    }

    runner_core_mem_finalize();
}

int runner_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t quad_idx, core_index;
    rnr_regs_cfg_gen_cfg cfg_gen_cfg;
    rnr_quad_general_config_powersave_config general_config_powersave_config;
    runner_common_init_cfg_t common_cfg = {};
    qm_enable_ctrl qm_enable = {};

    runner_sram_init();

    /* Disable dma old flow control
    DMA will not check read FIFO occupancy when issuing READ requests,
    relying instead on DMA backpressure mechanism vs read dispatcher block */
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        ag_drv_rnr_regs_cfg_gen_cfg_get(core_index, &cfg_gen_cfg);
        cfg_gen_cfg.disable_dma_old_flow_control = 1;

        /* even cores go to BACIF 0 and odd cores to BACIF 1 */
        switch (core_index)
        {
            case 0: case 2: case 4: case 6: case 8: case 10: case 12:
                cfg_gen_cfg.bbtx_cnpl_dest_sel = 0;
                cfg_gen_cfg.bbtx_natc_dest_sel = 0;
                cfg_gen_cfg.bbtx_hash_dest_sel = 0;
                cfg_gen_cfg.bbtx_tcam_dest_sel = 0;
                break;
            case 1: case 3: case 5:case 7: case 9: case 11:case 13:
                cfg_gen_cfg.bbtx_cnpl_dest_sel = 1;
                cfg_gen_cfg.bbtx_natc_dest_sel = 1;
                cfg_gen_cfg.bbtx_hash_dest_sel = 1;
                cfg_gen_cfg.bbtx_tcam_dest_sel = 1;
                break;
            default:
                BDMF_TRACE_ERR("Invalid core_index %d\n", core_index);
                return BDMF_ERR_INTERNAL;
                break;
        }
        ag_drv_rnr_regs_cfg_gen_cfg_set(core_index, &cfg_gen_cfg);
    }

    ag_drv_rnr_quad_general_config_powersave_config_get(0, &general_config_powersave_config);
    general_config_powersave_config.time_counter = 2;
    general_config_powersave_config.enable_powersave_core_0 = 1;
    general_config_powersave_config.enable_powersave_core_1 = 1;
    general_config_powersave_config.enable_powersave_core_2 = 1;
    general_config_powersave_config.enable_powersave_core_3 = 1;
    general_config_powersave_config.enable_powersave_core_4 = 1;
    general_config_powersave_config.enable_powersave_core_5 = 1;
    general_config_powersave_config.enable_powersave_core_6 = 1;
    general_config_powersave_config.enable_powersave_core_7 = 1;
    general_config_powersave_config.enable_powersave_core_8 = 1;
    general_config_powersave_config.enable_powersave_core_9 = 1;
    general_config_powersave_config.enable_powersave_core_10 = 1;
    general_config_powersave_config.enable_powersave_core_11 = 1;
    general_config_powersave_config.enable_powersave_core_12 = 1;
    general_config_powersave_config.enable_powersave_core_13 = 1;
    general_config_powersave_config.enable_cpu_if_clk_gating = 1;
    general_config_powersave_config.enable_common_reg_clk_gating = 1;
    general_config_powersave_config.enable_ec_blocks_clk_gating = 1;
    ag_drv_rnr_quad_general_config_powersave_config_set(0, &general_config_powersave_config);

    drv_qm_update_queue_tables();
    drv_rnr_load_microcode();
#if !defined(CONFIG_BRCM_QEMU)
    drv_rnr_load_prediction();
#endif

    /* Disable dma old flow control
       DMA will not check read FIFO occupancy when issuing READ requests,
       relying instead on DMA backpressure mechanism vs read dispatcher block */

    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        /* exclude dynamic part from fit fail logic*/
        if (IS_PROCESSING_RUNNER_IMAGE(core_index))
            ag_drv_rnr_regs_cfg_fit_fail_cfg_set(core_index, get_dynamic_code_start_address(), get_dynamic_code_end_address());
            
        ag_drv_rnr_regs_cfg_gen_cfg_get(core_index, &cfg_gen_cfg);
        cfg_gen_cfg.disable_dma_old_flow_control = 1;
        cfg_gen_cfg.chicken_enable_dma_old_mode = 1;
        ag_drv_rnr_regs_cfg_gen_cfg_set(core_index, &cfg_gen_cfg);
    }

    /* scheduler configuration */
    ag_drv_rnr_regs_cfg_sch_cfg_set(0, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(1, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(2, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(3, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(4, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(5, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(6, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(7, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(8, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(9, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(10, DRV_RNR_8SP_8RR);

    ag_drv_rnr_regs_cfg_sch_cfg_set(11, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(12, DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(13, DRV_RNR_16SP);

    common_cfg.is_basic = 0;
    common_cfg.hnsize0 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[0].hnsize0;
    common_cfg.hnsize1 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[1].hnsize1;
    common_cfg.rnr_freq = RNR_FREQ_IN_MHZ;
    common_cfg.parser_has_prop_tag = 1;
    common_cfg.psram_dma_base_phys_addr = xrdp_virt2phys(&RU_BLK(PSRAM_MEM), 1) + RU_REG_OFFSET(PSRAM_MEM, MEMORY_DATA);
    rc = data_path_runner_common_init(&common_cfg, p_dpi_cfg);
    if (rc)
        return rc;
#if defined(CONFIG_BRCM_SMC_BASED) && defined(CONFIG_BRCM_SMC_BOOT)
    rc = bcm_rpc_ba_notify_runner_load_sram_done();
    if (rc)
        return rc;
#endif

    /* Make sure that AQM counter is not enabled in QM. Runner counter must be enabled first.
       AQM counters in QM will be (re)enabled at later stage */
    rc = ag_drv_qm_enable_ctrl_get(&qm_enable);
    qm_enable.aqm_clk_counter_enable = 0;
    qm_enable.aqm_timestamp_counter_enable = 0;
    qm_enable.aqm_timestamp_write_to_pd_enable = 0;
    rc = rc ? rc : ag_drv_qm_enable_ctrl_set(&qm_enable);

    for (quad_idx = 0; quad_idx < NUM_OF_RNR_QUAD; quad_idx++)
    {
        rnr_quad_general_config_dma_arb_cfg general_config_dma_arb_cfg = {};
        drv_rnr_quad_profiling_quad_init(quad_idx);

        /* change dynamic clock threshold in each quad */
        rc = rc ? rc : ag_drv_rnr_quad_general_config_dma_arb_cfg_get(quad_idx, &general_config_dma_arb_cfg);

        rc = rc ? rc : ag_drv_rnr_quad_general_config_dma_arb_cfg_get(quad_idx, &general_config_dma_arb_cfg);
        general_config_dma_arb_cfg.use_fifo_for_ddr_only   = 0;
        general_config_dma_arb_cfg.token_arbiter_is_rr     = 0;
        general_config_dma_arb_cfg.chicken_no_flowctrl     = 0;
        general_config_dma_arb_cfg.ddr_congest_threshold   = RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD;
        general_config_dma_arb_cfg.psram_congest_threshold = RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD;
        general_config_dma_arb_cfg.flow_ctrl_clear_token   = 0;
        general_config_dma_arb_cfg.enable_reply_threshold  = 0;

        /* change dynamic clock threshold in each quad */
        rc = rc ? rc : ag_drv_rnr_quad_general_config_dma_arb_cfg_set(quad_idx, &general_config_dma_arb_cfg);

        /* Enable AQM counter. It must be done before enabling AQM counters in the QM */
        rc = rc ? rc : ag_drv_rnr_quad_general_config_aqm_control_set(quad_idx, 1, 1);

        /* configure runner credits */
        rc = rc ? rc : ag_drv_rnr_quad_ext_flowctrl_config_token_val_set(quad_idx, UBUS_ID_PSRAM1, RUNNER_PSRAM_CREDITS_0);
        rc = rc ? rc : ag_drv_rnr_quad_ext_flowctrl_config2_token_val_2_set(quad_idx, UBUS_ID_PSRAM1, RUNNER_PSRAM_CREDITS_1);
        if (rc)
            break;
    }
	
#ifdef DEBUG_PD 
    RDD_BYTES_4_BITS_WRITE_G(0, RDD_RUNNER_PROFILING_TRACE_BUFFER_ADDRESS_ARR, 0);
    RDD_BYTES_4_BITS_WRITE_G(0, RDD_RUNNER_PROFILING_TRACE_BUFFER_ADDRESS_ARR, 1);
#endif    
    return rc;
}

int dispatcher_reorder_init(ports_profile_t *port_profiles)
{
    dsptchr_config cfg = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t core_index, i, bbh_rx_viq_num = 0;
    rdpa_port_type port_type;
    dsptchr_cngs_params ingress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};
    dsptchr_cngs_params egress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};

    xrdp_memset(&cfg, 0, sizeof(dsptchr_config));

    /* reset dispatcher credit for all queues */
    for (i = 0; i < DSPTCHR_VIRTUAL_QUEUE_NUM; ++i)
        rc = rc ? rc : ag_drv_dsptchr_credit_cnt_set(i, 0);

    if (rc)
        return rc;

    for (i = 0; i <= BBH_ID_LAST; ++i)
    {
        port_type = (i == BBH_ID_PON) ? rdpa_port_gpon : rdpa_port_emac;

        if (port_profiles[i].port_enable)
        {
            if (bbh_rx_viq_num > DISP_REOR_VIQ_BBH_RX_MAX_NUM)
            {
                BDMF_TRACE_ERR("Too many ports are enabled\n");
                return -1;
            }

            /* normal VIQs for bbh-rx */
            if (i == BBH_ID_PON)
            {
                bbh_rx_viq_num = DISP_REOR_VIQ_BBH_PON_RX_NORMAL;
            }
            else if (i == BBH_ID_AE)
            {
                active_ethernet_vic = bbh_rx_viq_num;
            }
            
            port_mapping_viq_set(port_type, i, bbh_rx_viq_num);
            
            dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, port_mapping_bb_rx_id_get(port_type, i), dsptchr_viq_bbh_target_addr_normal,
                dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX0_NORMAL + bbh_rx_viq_num, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

            if (i == BBH_ID_PON)
            {
                /* exclusive BB_ID_RX_PON for bbh-rx WAN */
                dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_PON, dsptchr_viq_bbh_target_addr_excl,
                    dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_PON_RX_EXCL,  DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ,
                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);
            }

            bbh_rx_viq_num++;
        }
    }

    /* VIQ for epon tm */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        ((IMAGE_13_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_13_US_TM_WAN_THREAD_NUMBER << 12)), dsptchr_viq_dest_reor, dsptchr_viq_non_delayed,
        DISP_REOR_VIQ_EPON_TM, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for CPU_TX egress */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_3_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_3_IMAGE_3_CPU_TX_0_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_EGRESS, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for CPU_TX forward */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_3_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_3_IMAGE_3_CPU_TX_0_THREAD_NUMBER << 12), dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_FORWARD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for TX Mirroring - Initialized for US */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        ((IMAGE_13_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_13_US_TM_WAN_THREAD_NUMBER << 12)), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING_US, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#if !defined(CONFIG_CPU_RX_FROM_XPM)
    /* VIQ for CPU_RX_copy */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_rx_runner_image),
        (IMAGE_2_CPU_RX_COPY_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_2_IMAGE_2_CPU_RX_COPY_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_RX_COPY, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#else
    /* VIQ for CPU_RX_CSO */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_rx_runner_image),
        (IMAGE_2_CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_2_IMAGE_2_CPU_RX_CSO_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_RX_CSO, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif

    /* VIQ for MULTICAST */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(reprocessing_mcast_runner_image),
        (IMAGE_9_REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_9_IMAGE_9_REPROCESSING_MCAST_THREAD_NUMBER << 12), dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_REPROCESSING_MCAST, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_RX_COMPLETE_0 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        (IMAGE_7_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_7_IMAGE_7_DHD_RX_COMPLETE_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_ALL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* All Rx Complete tasks shares the same DHD_RX_COMPLETE_ALL*/

    /* Common VIQ for DHD Mirroring */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_tx_post_runner_image),
	    (IMAGE_8_DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_8_IMAGE_8_DHD_TX_POST_0_THREAD_NUMBER << 12),
		dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_MIRRORING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_0 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        (IMAGE_7_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_7_IMAGE_7_DHD_TX_COMPLETE_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_ALL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* All Tx Complete tasks shares the same DHD_TX_COMPLETE_ALL*/

#ifdef CONFIG_RUNNER_SPU_OFFLOAD
    /* VIQ for SPU_RESPONSE */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(spu_response_runner_image),
        (IMAGE_9_SPU_RESPONSE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_9_IMAGE_9_SPU_RESPONSE_THREAD_NUMBER << 12), dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_SPU_RESPONSE, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif

    /* VIQ for mirroring TX */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(ds_tm_runner_image),
    	(IMAGE_10_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_10_DS_TM_TX_TASK_0_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING_DS_1, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(ds_tm_1_runner_image),
    	(IMAGE_11_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_11_DS_TM_1_TX_TASK_0_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING_DS_2, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(ds_tm_2_runner_image),
    	(IMAGE_12_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_12_DS_TM_2_TX_TASK_0_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING_DS_3, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* VIQ for Speed Test TX - UDP Generator (iperf3 TX / udp_spdt send / spdsvc generator) */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(spdsvc_gen_runner_image),
        (IMAGE_12_SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_12_DS_TM_2_SPDSVC_GEN_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SPDSVC_GEN, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#ifdef TCP_SPDTEST_C_CODE
    /* VIQ for TCPSPDTEST Upload  */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_upload_engine_runner_image),
      (IMAGE_12_TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_12_DS_TM_2_TCPSPDTEST_UPLOAD_THREAD_NUMBER << 12),
    dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TCPSPDTEST_UPLOAD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for TCPSPDTEST Download  */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_download_engine_runner_image),
      (IMAGE_12_TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_12_DS_TM_2_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER << 12),
    dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TCPSPDTEST_DOWNLOAD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#else
    /* VIQ for TCPSPDTEST Download  */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_engine_runner_image),
        (IMAGE_12_TCPSPDTEST_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_12_DS_TM_2_TCPSPDTEST_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TCPSPDTEST, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif
#endif

    /* VIQ for SERVICE QUEUES */
    if  (p_dpi_cfg->number_of_service_queues)
    {
        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(service_queues_runner_image),
        (IMAGE_4_SQ_TM_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_SERVICE_QUEUES_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_SERVICE_QUEUES, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
    }

    /* VIQ for COMMON_REPROCESSING, currently in use for TCP/UDP Speed test only */
#ifdef TCP_SPDTEST_C_CODE
    /* VIQ destination is dispatcher */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_upload_engine_runner_image),
        (IMAGE_12_COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_12_DS_TM_2_COMMON_REPROCESSING_THREAD_NUMBER << 12),
	    dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_COMMON_REPROCESSING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
	    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#else
    /* VIQ destination is dispatcher */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_engine_runner_image),
	    (IMAGE_12_COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_12_DS_TM_2_COMMON_REPROCESSING_THREAD_NUMBER << 12),
	    dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_COMMON_REPROCESSING_, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
	    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif

    /* configure all rnr groups */
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        /* setting group 0 - processing */
        if (IS_PROCESSING_RUNNER_IMAGE(core_index))
        {
            if (IS_DS_TM_RUNNER_IMAGE(core_index)) {

                if (lan_10_g_ports[core_index - get_runner_idx(ds_tm_runner_image)] < 2)
                {
                    rc = drv_dis_reor_rnr_group_init(&cfg, 0, core_index, 0x0F00, offsetof(PACKET_BUFFER_STRUCT, processing_rx_descriptor) >> 3, sizeof(PACKET_BUFFER_STRUCT) >> 3);
                    if (rc)
                        return rc;
                }
            }
            else
            {
                rc = drv_dis_reor_rnr_group_init(&cfg, 0, core_index, 0xFF00, offsetof(PACKET_BUFFER_STRUCT, processing_rx_descriptor) >> 3, sizeof(PACKET_BUFFER_STRUCT) >> 3);
                if (rc)
                    return rc;
            }
        }

        /* setting group 1 - direct flow, no processing in same core -> offset=0 */
        if (rdp_core_to_image_map[core_index] == direct_flow_runner_image)
        {
            rc = drv_dis_reor_rnr_group_init(&cfg, 1, core_index, (1<< IMAGE_12_DS_TM_2_DIRECT_FLOW_THREAD_NUMBER), offsetof(PACKET_BUFFER_STRUCT, processing_rx_descriptor) >> 3, 0);
            if (rc)
                return rc;
        }
        /* setting group 2 - multicast */
        if (rdp_core_to_image_map[core_index] == processing_mcast_runner_image)
        {
            rc = drv_dis_reor_rnr_group_init(&cfg, 2, core_index, (1<< IMAGE_9_IMAGE_9_MULTICAST0_THREAD_NUMBER) | (1<< IMAGE_9_IMAGE_9_MULTICAST1_THREAD_NUMBER),
                offsetof(PACKET_BUFFER_STRUCT, processing_rx_descriptor) >> 3, sizeof(PACKET_BUFFER_STRUCT) >> 3);
            if (rc)
                return rc;
        }
    }

    /* mapping viq to rnr group */
    cfg.rnr_grp_num = 3;

    /* all bbh viq except wan-bbh exclusive viq */
    cfg.dsptchr_rnr_group_list[0].queues_mask = ((1<<bbh_rx_viq_num) - 1) | (1 << DISP_REOR_VIQ_CPU_TX_FORWARD);

    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_COMMON_REPROCESSING);

    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_ALL);
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_SPU_RESPONSE);
#endif
    cfg.dsptchr_rnr_group_list[1].queues_mask = (1 << DISP_REOR_VIQ_BBH_PON_RX_EXCL); /* wan-bbh exclusive viq 11 */
    cfg.dsptchr_rnr_group_list[2].queues_mask = (1 << DISP_REOR_VIQ_REPROCESSING_MCAST);

    /* set up pools limits */
    cfg.pools_limits.grnted_pool_lmt = cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.grnted_pool_size = cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.cmn_pool_lmt = DSPTCHR_CONG_PARAM_GLOBAL - cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.cmn_pool_size = DSPTCHR_CONG_PARAM_GLOBAL - cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.mcast_pool_lmt = 0;
    cfg.pools_limits.mcast_pool_size = 0;
    cfg.pools_limits.rnr_pool_lmt = 0;         /* runners multicast prefetch limit */
    cfg.pools_limits.rnr_pool_size = 0;        /* current in processing for multicast */
    cfg.pools_limits.processing_pool_size = 0; /* current in processing */

    cfg.glbl_congs_init.frst_lvl = cfg.pools_limits.cmn_pool_size * 40 /100;
    cfg.glbl_congs_init.scnd_lvl = cfg.pools_limits.cmn_pool_size - DSPTCHR_RESERVED_PRIORITY_BUFF_NUM;
    cfg.glbl_congs_init.hyst_thrs = DSPTCHR_CONG_PARAM_HYST;
    cfg.glbl_egress_congs_init.frst_lvl = DSPTCHR_CONG_PARAM_EGRESS_GLOBAL - NUM_OF_PROCESSING_TASKS - (num_of_lan_cores_with_20g * 4);
    cfg.glbl_egress_congs_init.scnd_lvl = DSPTCHR_CONG_PARAM_EGRESS_GLOBAL;
    cfg.glbl_egress_congs_init.hyst_thrs = DSPTCHR_CONG_PARAM_HYST;

    /* enable active viqs */
    cfg.queue_en_vec =  bbh_rx_get_viq_en();
    /* set strict task priority mode in dispatcher */
    cfg.lb_cfg_mode = 1;
    cfg.lb_cfg_sp_thrshld = 4;

    rc = drv_dis_reor_queues_init();
    rc = rc ? rc : drv_dis_reor_tasks_to_rg_init();
    rc = rc ? rc : drv_dis_reor_free_linked_list_init();
    rc = rc ? rc : drv_dis_reor_cfg(&cfg);

    return rc;
}

int qm_wantype_init(int wantype, rdpa_speed_type speed)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    qm_q_context queue_cfg = {};
    qm_rnr_group_cfg rnr_group_cfg = {};
    uint32_t idx = 0;

    clear_wan_tm_scheduling_queue_table();

#ifdef DCL_SUPPORT
    if (wantype == MAC_TYPE_XEPON || wantype == MAC_TYPE_EPON)
        tm_dcl_set_xepon_support(1);
    else
        tm_dcl_set_xepon_support(0);
#endif

    /* No aggregation in EPON */
    if (wantype == MAC_TYPE_EPON)
    {
#ifdef DCL_SUPPORT
        tm_dcl_set_epon_support(1);
#endif
        if (drv_qm_get_us_epon_start() == QM_ILLEGAL_QUEUE)
        {
            //there are no empty queues for EPON
            BDMF_TRACE_ERR("there are not enough queues for EPON, please leave at least %d queues empty\n", QM_QUEUE_DYNAMIC_EPON);
            return BDMF_ERR_NORES;
        }
        /* setup 1 queue */
        queue_cfg.wred_profile = 0;                 /* WRED profile */

        if (US_DDR_COPY_ENABLE == 1)
            queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR; /* profile 7 -->Force copy to DDR */
        else
            queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_WAN; /* Copy decision profile */

#ifdef BUFMNG_HW_QM_SUPPORT
        queue_cfg.fpm_ug_or_bufmng = BUF_MNG_WIRED_GROUP_CNTR;
#else
        queue_cfg.fpm_ug_or_bufmng = FPM_US_UG;     /* FPM UG */
#endif
        queue_cfg.ddr_copy_disable = 0;             /* TRUE=never copy to DDR */

        queue_cfg.aggregation_disable = 1;          /* TRUE=Disable aggregation */
        queue_cfg.exclusive_priority = 0;           /* TRUE=exclusive priority */
        queue_cfg.q_802_1ae = 0;                    /* TRUE=802.1AE */
        queue_cfg.sci = 0;                          /* TRUE=SCI */
        queue_cfg.fec_enable = 0;                   /* TRUE=enable FEC */
        queue_cfg.res_profile = 0;                  /* Profile=0 : no minimum buffer reservation */

        for (idx = drv_qm_get_us_start(); !rc && idx <= drv_qm_get_us_end(); idx++)
        {
            rc = drv_qm_queue_config(idx, &queue_cfg);
        }

        queue_cfg.wred_profile = 0; /* WRED profile irrelevant in case queue has exclusive_priority */
        queue_cfg.exclusive_priority = 1;           /* TRUE=exclusive priority for 2nd stage epon queues */
        for (idx = drv_qm_get_us_epon_start(); !rc && idx <= drv_qm_get_us_epon_end(); idx++)
        {
            rc = drv_qm_queue_config(idx, &queue_cfg);
        }

        /* us - group 2 (update fifo task) */
        rnr_group_cfg.start_queue = drv_qm_get_us_start(); /* should be from dpi params */
        rnr_group_cfg.end_queue = drv_qm_get_us_end(); /* should be from dpi params */
        rnr_group_cfg.pd_fifo_base = (IMAGE_13_US_TM_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_base = (IMAGE_13_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
        rnr_group_cfg.rnr_task = IMAGE_13_US_TM_UPDATE_FIFO_THREAD_NUMBER;
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_1, &rnr_group_cfg);
        /* us - group 1 (epon update fifo task) */
        rnr_group_cfg.start_queue = drv_qm_get_us_epon_start();
        rnr_group_cfg.end_queue = drv_qm_get_us_epon_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_13_US_TM_PD_FIFO_TABLE_ADDRESS >> 3) + drv_qm_get_us_epon_start() * 2 * 2;
        rnr_group_cfg.rnr_task = IMAGE_13_US_TM_EPON_UPDATE_FIFO_THREAD_NUMBER;
        rnr_group_cfg.upd_fifo_base = (IMAGE_13_EPON_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_2, &rnr_group_cfg);
    }
    else
    {
#ifdef DCL_SUPPORT
        tm_dcl_set_epon_support(0);
#endif
        /* Disable group 2 when switching from EPON to GPON to prevent stale EPON configuration */
        memset(&rnr_group_cfg, 0, sizeof(rnr_group_cfg));
        rnr_group_cfg.rnr_enable = 0;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_2, &rnr_group_cfg);

        /* us - group 1 (update fifo task) */
        rnr_group_cfg.start_queue = drv_qm_get_us_start();
        rnr_group_cfg.end_queue = drv_qm_get_us_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_13_US_TM_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.rnr_task = IMAGE_13_US_TM_UPDATE_FIFO_THREAD_NUMBER;
        rnr_group_cfg.upd_fifo_base = (IMAGE_13_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
        rnr_group_cfg.rnr_enable = 1;
        rc = ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_1, &rnr_group_cfg);
    }

    rc = rc ? rc : drv_qm_dbr_counters_init(wantype, speed);

    return rc;
}



int qm_init(void)
{
    uint32_t addr_hi, addr_lo;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc;
    qm_rnr_group_cfg rnr_group_cfg = {};
    qm_q_context queue_cfg = {};
    qm_global_cfg_qm_general_ctrl2 global_cfg_qm_general_ctrl2={};
    uint32_t idx = 0;

    qm_init_cfg init_cfg =
    {
        .is_close_agg_disable = 0,     /* TRUE=close aggregation timers are disable */
        .is_counters_read_clear = 1,   /* TRUE=read-clear counter access mode */
        .is_drop_counters_enable = 1,  /* TRUE=drop counters enable. FALSE=max occupancy holder */
        .ddr_sop_offset = {RDD_DDR_SOP_OFFSET0, RDD_DDR_SOP_OFFSET1}     /* DDR SoP offsets profile0 - everything except multicast , profile1 - for multicast, TCP speed test*/
    };

    ag_drv_qm_qm_ddr_spare_room_set(0, RDD_DDR_SOP_OFFSET0, 0);
    ag_drv_qm_qm_ddr_spare_room_set(1, RDD_DDR_SOP_OFFSET1, 0);
#ifndef RDP_SIM
    ag_drv_qm_qm_ddr_spare_room_set(2, BCM_DCACHE_ALIGN(BCM_PKT_PYLD_OFFSET + SPU_OUTER_HDR_SIZE), BCM_PKT_TAILROOM);
#endif
#if defined(CONFIG_CPU_RX_FROM_XPM)
    ag_drv_qm_qm_ddr_spare_room_set(3, BCM_DCACHE_ALIGN(BCM_PKT_PYLD_OFFSET), BCM_PKT_TAILROOM);
#endif

    ag_drv_qm_global_cfg_qm_general_ctrl2_get(&global_cfg_qm_general_ctrl2);

#ifdef BUFMNG_HW_QM_SUPPORT
    global_cfg_qm_general_ctrl2.bufmng_en_or_ug_cntr = 1;
#else
    global_cfg_qm_general_ctrl2.bufmng_en_or_ug_cntr = 0;
#endif

#ifdef DQM_MINI_FPM_MODE
    global_cfg_qm_general_ctrl2.dqm_to_fpm_ubus_or_fpmini = 1;
#else
    global_cfg_qm_general_ctrl2.dqm_to_fpm_ubus_or_fpmini = 0;
#endif
    ag_drv_qm_global_cfg_qm_general_ctrl2_set(&global_cfg_qm_general_ctrl2);



    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);

    init_cfg.fpm_base = (addr_hi << 24) | (addr_lo >> 8); /* in 256B resolution */
    init_cfg.fpm_buf_size = lookup_short_fpm_buf_size(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_ID_FIRST].bufsize);

#if defined(POOLNUM_ENHANCEMENT)
    /* p_dpi_cfg->fpm_buf_size is in bytes */
    init_cfg.token_size = p_dpi_cfg->fpm_buf_size;

#ifndef RDP_SIM
    init_cfg.pool_token_num[0] = p_dpi_cfg->fpm_pool_size_tokens_set & 0xff;
    init_cfg.pool_token_num[1] = (p_dpi_cfg->fpm_pool_size_tokens_set >> 8) & 0xff;
    init_cfg.pool_token_num[2] = (p_dpi_cfg->fpm_pool_size_tokens_set >> 16) & 0xff;
    init_cfg.pool_token_num[3] = (p_dpi_cfg->fpm_pool_size_tokens_set >> 24) & 0xff;
#else
    /* TODO! Have to update Simulator to do more fancy MPM features */
    init_cfg.pool_token_num[0] = 8;
    init_cfg.pool_token_num[1] = 4;
    init_cfg.pool_token_num[2] = 2;
    init_cfg.pool_token_num[3] = 1;
#endif

#endif

    rc = drv_qm_init(&init_cfg);
    rc = rc ? rc : drv_qm_system_init(p_dpi_cfg);

    /* Aggregation timer (HW aggregation):
     * ------------------
     * prescaler_granularity    :  0 -> 10 bits (1024)
     * aggregation_timeout_value:  7
     * clock                    : 466Mhz (1 tick every 2.146ns)
     * timer:  prescaler_granularity * time_per_tick * aggregation_timeout_value =
     *          1024 * 2.146 * 7 = 15.382us
     */
    /*rc = rc ? rc : ag_drv_qm_global_cfg_qm_aggregation_timer_ctrl_set(0, 7);*/


    rc = rc ? rc : qm_basic_config_init();

    /* Initializing DQM before any of QM's queues */
    rc = rc ? rc : dqm_init(p_dpi_cfg, g_bbh_tx_ddr_profile);

    /* setup 1 queue */
    queue_cfg.spare_room_0 = 0;
    queue_cfg.spare_room_1 = 1;
    queue_cfg.wred_profile = 0;                 /* WRED profile */

#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_WIRED_GROUP_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_US_UG;     /* FPM UG */
#endif
    queue_cfg.ddr_copy_disable = 0;             /* TRUE=never copy to DDR */

    if (US_DDR_COPY_ENABLE == 1)
        queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR; /* profile 7 -->Force copy to DDR */
    else
        queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_WAN; /* Copy decision profile */

    queue_cfg.aggregation_disable = 0;          /* TRUE=Disable aggregation */
    queue_cfg.exclusive_priority = 0;           /* TRUE=exclusive priority */
    queue_cfg.q_802_1ae = 0;                    /* TRUE=802.1AE */
    queue_cfg.sci = 0;                          /* TRUE=SCI */
    queue_cfg.fec_enable = 0;                   /* TRUE=enable FEC */
    queue_cfg.res_profile = 0;                  /* Profile=0 : no minimum buffer reservation */

    /* Initialize US queues */
    for (idx = drv_qm_get_us_start(); idx <= drv_qm_get_us_end(); idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);

    }

    /* Initialize EPON 2'nd stage queues */
    if (drv_qm_get_us_epon_start() != QM_ILLEGAL_QUEUE)
    {
        queue_cfg.exclusive_priority = 1;           /* TRUE=exclusive priority for 2nd stage epon queues */
        for (idx = drv_qm_get_us_epon_start(); idx <= drv_qm_get_us_epon_end(); idx++)
        {
            rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
            rc = rc ? rc : drv_qm_queue_enable(idx);

        }
        queue_cfg.exclusive_priority = 0;           /* reset */
    }

#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_WIRED_GROUP_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_DS_UG;     /* FPM UG */
#endif

    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* stop copy to DDR */

    queue_cfg.aggregation_disable = DS_AGG_DISABLE;     /* TRUE=Disable aggregation */

    for (idx = QM_QUEUE_DS_START; idx <= QM_QUEUE_DS_END; idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
    }

    queue_cfg.aggregation_disable = 0;

    if  (p_dpi_cfg->number_of_service_queues)
    {

#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_BE1_GROUP_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_DS_UG;     /* FPM UG */
#endif

        for (idx = drv_qm_get_sq_start(); idx <= drv_qm_get_sq_end(); idx++)
        {
#if defined(CONFIG_CPU_RX_FROM_XPM)
            queue_cfg.spare_room_0  = 0; /* use profile 0 for non CPU */
            queue_cfg.spare_room_1  = 3; /* use profile 3 for CPU_RX */
#endif
            rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
        }
        bdmf_trace("INFO: configured service queues %d-%d. rc=%d\n", drv_qm_get_sq_start(), drv_qm_get_sq_end(), rc);
    }

#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_ALL_PASS_UG;
#endif

    queue_cfg.spare_room_0 = 0;
    queue_cfg.spare_room_1 = 1;
    queue_cfg.wred_profile = 0;
    queue_cfg.aggregation_disable = 1;   /* TRUE=Disable aggregation */
    for (idx =  QM_QUEUE_MAX_DYNAMIC_QUANTITY; idx <= QM_QUEUE_LAST; idx++)
    {
        if (data_path_if_skip_qm_cfg(idx) || data_path_if_4radio_skip_qm_cfg(idx))
        {
            continue;
        }
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
        rc = rc ? rc : drv_qm_queue_enable(idx);
    }

    /* configure params for DHD_TX_POST queue - DHD CPU queues are standard and configured above*/
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR; /* profile 7 -->Force copy to DDR */

    queue_cfg.spare_room_0 = 0;
    queue_cfg.spare_room_1 = 1;

    for (idx = 0; idx < RDPA_MAX_DHD_OFFL_RADIOS; idx++)
    {
        queue_cfg.exclusive_priority = 1;

#ifdef BUFMNG_HW_QM_SUPPORT
        queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
#else
        queue_cfg.fpm_ug_or_bufmng = FPM_WLAN_UG;
#endif

        rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_DHD_TX_POST_0 + idx, &queue_cfg);
        rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_DHD_TX_POST_0 + idx);
    }

    queue_cfg.exclusive_priority = 0;
    queue_cfg.spare_room_0 = 0;
    queue_cfg.spare_room_1 = 1;

#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_ALL_PASS_UG;
#endif
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* Copy decision profile, no copy to ddr */
    queue_cfg.ddr_copy_disable = 0;
/* -------------------------------- */

#if defined CONFIG_RUNNER_SPU_OFFLOAD
#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_WIRED_GROUP_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_US_UG;
#endif

    queue_cfg.spare_room_1 = 2;  /* use profile 2 for FPM headroom */
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR; /* profile 7 -->Force copy to DDR */
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_SPU_REQUEST, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_SPU_REQUEST);

    queue_cfg.ddr_copy_disable = 0;
    queue_cfg.spare_room_1 = 1;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* Copy decision profile, no copy to ddr */
#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_ALL_PASS_UG;
#endif

#endif

    /* configure WRED profile for CPU_RX queue */
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 1;
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX);
#endif

    queue_cfg.exclusive_priority = 0;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;

#if !defined(CONFIG_CPU_RX_FROM_XPM)
    queue_cfg.ddr_copy_disable = 1;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_NORMAL, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_NORMAL);

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.ddr_copy_disable = 0;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_EXCLUSIVE, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_EXCLUSIVE);
    queue_cfg.exclusive_priority = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_GDX, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_GDX);
    queue_cfg.exclusive_priority = 0;
#else
    {
#ifdef BUFMNG_HW_QM_SUPPORT
        queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
#else
        queue_cfg.fpm_ug_or_bufmng = FPM_ALL_PASS_UG;
#endif

        queue_cfg.ddr_copy_disable = 0;
        queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
        rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_NORMAL, queue_cfg, 3, 3, 0);
        
        queue_cfg.exclusive_priority = 1;
        rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_EXCLUSIVE, queue_cfg, 3, 3, 0);
        rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_GDX, queue_cfg, 3, 3, 0);
        queue_cfg.exclusive_priority = 0;
        queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
        queue_cfg.ddr_copy_disable = 1;
        rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_CSO_NORMAL, queue_cfg, 3, 3, 1);
        queue_cfg.exclusive_priority = 1;
        rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_CSO_GDX, queue_cfg, 3, 3, 1);
        queue_cfg.exclusive_priority = 0;
    }
#endif

#if defined(SCORE_SUPPORT)
    queue_cfg.aggregation_disable = 1;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 1;
    queue_cfg.ddr_copy_disable = 1;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_DATA_TRACE, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_DATA_TRACE);
#endif

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)

#ifdef BUFMNG_HW_QM_SUPPORT
    queue_cfg.fpm_ug_or_bufmng = BUF_MNG_ALL_PASS_CNTR;
#else
    queue_cfg.fpm_ug_or_bufmng = FPM_ALL_PASS_UG; /* Unlimited FPM UG, as we assume that pktgen tasks won't work in parallel with
                                           other tasks */
#endif

    queue_cfg.aggregation_disable = 1;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.ddr_copy_disable = 1;

#ifdef TCP_SPDTEST_C_CODE
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_TCPSPDTEST_DOWNLOAD, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_TCPSPDTEST_DOWNLOAD);
#else
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_TCPSPDTEST, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_TCPSPDTEST);
#endif

#ifdef TCP_SPDTEST_C_CODE
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.ddr_copy_disable = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_TCPSPDTEST_UPLOAD, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_TCPSPDTEST_UPLOAD);
#endif

    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
    queue_cfg.ddr_copy_disable = 1;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_SPDSVC_ANALYZER, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_SPDSVC_ANALYZER);

    queue_cfg.wred_profile = 0; /* WRED profile irrelevant in case queue has exclusive_priority */
    queue_cfg.exclusive_priority = 1;
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_COPY_TO_DDR;
    queue_cfg.ddr_copy_disable = 0;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_PKTGEN_REPROCESSING, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_PKTGEN_REPROCESSING);
#else
    {
        rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_PKTGEN_REPROCESSING, queue_cfg, 3, 3, 0);
    }
#endif
#endif

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.ddr_copy_disable = 1;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
    queue_cfg.aggregation_disable = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_REPROC_IPTV, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_REPROC_IPTV);

    /* ds group 0 */
    rnr_group_cfg.start_queue = QM_QUEUE_DS_TX_2_START;
    rnr_group_cfg.end_queue = QM_QUEUE_DS_TX_2_END;
    rnr_group_cfg.pd_fifo_base = (IMAGE_12_DS_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_12_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(ds_tm_2_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_12_DS_TM_2_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_0, &rnr_group_cfg);

    /* ds group 12 */
    rnr_group_cfg.start_queue = QM_QUEUE_DS_TX_1_START;
    rnr_group_cfg.end_queue = QM_QUEUE_DS_TX_1_END;
    rnr_group_cfg.pd_fifo_base = (IMAGE_11_DS_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_11_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(ds_tm_1_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_11_DS_TM_1_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_12, &rnr_group_cfg);

    /* ds group 13 */
    rnr_group_cfg.start_queue = QM_QUEUE_DS_TX_0_START;
    rnr_group_cfg.end_queue = QM_QUEUE_DS_TX_0_END;
    rnr_group_cfg.pd_fifo_base = (IMAGE_10_DS_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_10_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(ds_tm_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_10_DS_TM_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_13, &rnr_group_cfg);

#if defined(SCORE_SUPPORT)
    rnr_group_cfg.start_queue = QM_QUEUE_DATA_TRACE;
    rnr_group_cfg.end_queue = QM_QUEUE_DATA_TRACE;
    rnr_group_cfg.pd_fifo_base = (IMAGE_9_DATA_TRACE_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_9_IMAGE_9_DATA_TRACE_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_9_DATA_TRACE_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(data_trace_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_5, &rnr_group_cfg);
#endif

#if !defined(CONFIG_CPU_RX_FROM_XPM)
    /* cpu - group 3 (cpu_rx fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX; /* single queue for CPU RX */
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_2_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_2_IMAGE_2_CPU_RX_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_2_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_3, &rnr_group_cfg);

    /* cpu - group 6 (cpu_rx_copy fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX_COPY_NORMAL; /* 3 queues for CPU RX COPY*/
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX_COPY_GDX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_2_CPU_RX_COPY_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_2_IMAGE_2_CPU_RX_COPY_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_2_CPU_RX_COPY_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_6, &rnr_group_cfg);
#else
    /* do not set group params by default it disabled */
    /* cpu - group 3 (cpu_rx_cso fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX_CSO_NORMAL; /* 3 queues for CPU RX COPY*/
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX_CSO_GDX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_2_CPU_RX_CSO_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_2_IMAGE_2_CPU_RX_CSO_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_2_CPU_RX_CSO_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_3, &rnr_group_cfg);


    /* cpu - group 6 (cpu_rx fifo task) TODO: will rename queues names ones the cpu_rx_copy task will be obsolete */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX_NORMAL; /* 3 queues for CPU RX */
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX_GDX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_2_CPU_RX_XPM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = CPU_RX_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_2_CPU_RX_XPM_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_6, &rnr_group_cfg);
#endif


    /* dhd tx post - group 7 (dhd tx post and cpu tx post fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_DHD_TX_POST_0; /* DHD TX group */
    rnr_group_cfg.end_queue = QM_QUEUE_DHD_TX_POST_3;
    rnr_group_cfg.pd_fifo_base = (IMAGE_8_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_8_IMAGE_8_DHD_TX_POST_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_8_DHD_TX_POST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(dhd_tx_post_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_7, &rnr_group_cfg);

    /* service queues group 9 */
    if (p_dpi_cfg->number_of_service_queues)
    {
        rnr_group_cfg.start_queue = drv_qm_get_sq_start();
        rnr_group_cfg.end_queue = drv_qm_get_sq_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_4_SQ_TM_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_base = (IMAGE_4_SQ_TM_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(service_queues_runner_image);
        rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_SERVICE_QUEUES_THREAD_NUMBER;
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_9, &rnr_group_cfg);
    }

    /* Multicast reprocessing - group 4 */
    rnr_group_cfg.start_queue = QM_QUEUE_REPROC_IPTV;
    rnr_group_cfg.end_queue = QM_QUEUE_REPROC_IPTV;
    rnr_group_cfg.pd_fifo_base = (IMAGE_9_REPROCESSING_MCAST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_9_IMAGE_9_REPROCESSING_MCAST_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_9_REPROCESSING_MCAST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(reprocessing_mcast_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_4, &rnr_group_cfg);

    /* Recycle buffers transmitted from ABS address and discarded by QM.
     * For now this feature is only supported for speed service. It will need
     * to be re-evaluated when CPU TX from ABS address is implemented
     */
    rnr_group_cfg.start_queue = QM_QUEUE_TX_ABS_RECYCLE;
    rnr_group_cfg.end_queue = QM_QUEUE_PKTGEN_REPROCESSING;
    rnr_group_cfg.pd_fifo_base = (IMAGE_12_COMMON_REPROCESSING_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_12_DS_TM_2_COMMON_REPROCESSING_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_12_COMMON_REPROCESSING_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(common_reprocessing_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_10, &rnr_group_cfg);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
#ifdef TCP_SPDTEST_C_CODE
     /* Spdtst download update fifo task - group 11 */
    rnr_group_cfg.start_queue = QM_QUEUE_TCPSPDTEST_DOWNLOAD;
    rnr_group_cfg.end_queue = QM_QUEUE_TCPSPDTEST_DOWNLOAD;
    rnr_group_cfg.pd_fifo_base = (IMAGE_12_TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_12_TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(tcpspdtest_download_engine_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_12_DS_TM_2_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_11, &rnr_group_cfg);

     /* Spdtst upload update fifo task - group 15 */
    rnr_group_cfg.start_queue = QM_QUEUE_TCPSPDTEST_UPLOAD;
    rnr_group_cfg.end_queue = QM_QUEUE_TCPSPDTEST_UPLOAD;
    rnr_group_cfg.pd_fifo_base = (IMAGE_12_TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_12_TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(tcpspdtest_upload_engine_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_12_DS_TM_2_TCPSPDTEST_UPLOAD_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_15, &rnr_group_cfg); 
#else     /* Spdtst update fifo task - group 11 */
     /* Spdtst fifo task - group 11 */
    rnr_group_cfg.start_queue = QM_QUEUE_TCPSPDTEST;
    rnr_group_cfg.end_queue = QM_QUEUE_TCPSPDTEST;
    rnr_group_cfg.pd_fifo_base = (IMAGE_12_TCPSPDTEST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_12_TCPSPDTEST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(tcpspdtest_engine_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_12_DS_TM_2_TCPSPDTEST_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_11, &rnr_group_cfg);
#endif
#endif

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* Spdsvc analyzer fifo task - group 8 */
    rnr_group_cfg.start_queue = QM_QUEUE_SPDSVC_ANALYZER;
    rnr_group_cfg.end_queue = QM_QUEUE_SPDSVC_ANALYZER;
    rnr_group_cfg.pd_fifo_base = (IMAGE_12_SPDSVC_ANALYZER_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_12_SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(spdsvc_analyzer_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_12_DS_TM_2_SPDSVC_ANALYZER_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_8, &rnr_group_cfg);
#endif

#ifdef CONFIG_RUNNER_SPU_OFFLOAD
    /* spu_request task - group 14 */
    rnr_group_cfg.start_queue = QM_QUEUE_SPU_REQUEST;
    rnr_group_cfg.end_queue = QM_QUEUE_SPU_REQUEST;
    rnr_group_cfg.pd_fifo_base = (IMAGE_6_SPU_REQUEST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_6_SPU_REQUEST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(spu_request_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_6_IMAGE_6_SPU_REQUEST_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_14, &rnr_group_cfg);
#endif

    /* Provision QM to re-queue discarded ABS PDs to QM_QUEUE_TX_ABS_RECYCLE queue */
    rc = rc ? rc : ag_drv_qm_global_cfg_abs_drop_queue_set(QM_QUEUE_TX_ABS_RECYCLE, 1);

    rc = rc ? rc :ag_drv_qm_global_cfg_bbhtx_fifo_addr_set(QM_BBHTX_REQ_ADDR, QM_BBHTX_REQ_OTF);

    rc = rc ? rc : ag_drv_qm_global_cfg_aqm_clk_counter_cycle_set(UBUS_SLV_FREQ_IN_MHZ_DEFAULT);

    return rc;
}

int data_path_init(dpi_params_t *dpi_params)
{
    p_dpi_cfg = dpi_params;
    return xrdp_data_path_init(dpi_params);
}
