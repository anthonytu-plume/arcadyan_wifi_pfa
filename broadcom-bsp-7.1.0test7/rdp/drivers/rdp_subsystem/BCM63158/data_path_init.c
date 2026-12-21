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
#include "rdd_basic_scheduler.h"
#include "rdp_drv_sbpm.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "xrdp_drv_psram_ag.h"
#include "xrdp_drv_fpm_ag.h"
#include "rdp_common.h"
#include "rdp_drv_dma.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_dqm.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_natc.h"
#include "rdp_drv_tcam.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_hash.h"
#include "rdp_drv_bkpt.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_drv_ubus_mstr_ag.h"
#include "xrdp_drv_ubus_slv_ag.h"
#include "xrdp_drv_bac_if_ag.h"
#include "rdp_drv_qm.h"
#include "bdmf_data_types.h"
#include "rdd_scheduling.h"
#include "rdd_ghost_reporting.h"
#include "xrdp_drv_unimac_rdp_ag.h"
#include "xrdp_drv_unimac_misc_ag.h"
#include "rdd_ag_ds_tm.h"
#include "rdd_ag_us_tm.h"
#include "xrdp_drv_xlif_rx_if_ag.h"
#include "xrdp_drv_xlif_tx_if_ag.h"
#include "rdd_multicast_whitelist.h"
#ifdef BUFFER_CONGESTION_MGT
#include "rdd_buffer_congestion_mgt.h"
#endif

extern bdmf_boolean rdpa_is_epon_ae_mode(void);

rdd_mac_type rdpa_emac_to_bbh_mac_type_tx[rdpa_emac__num_of] = {
    MAC_TYPE_EMAC,
    MAC_TYPE_EMAC,
    MAC_TYPE_EMAC,
    MAC_TYPE_GPON,
    MAC_TYPE_AE10G,
    MAC_TYPE_AE2P5,
    MAC_TYPE_DSL
};

rdd_mac_type bbh_tx_id_to_mac_type[BBH_TX_ID_NUM] = {
    MAC_TYPE_EMAC,
    MAC_TYPE_GPON,
    MAC_TYPE_EMAC, // MAC_TYPE_AE10G, apparently this configuration doesn't matter in BBHTX block
    MAC_TYPE_EMAC, // MAC_TYPE_AE2P5, apparently this configuration doesn't matter in BBHTX block
    MAC_TYPE_GPON  // MAC_TYPE_DSL, apparently this configuration doesn't matter in BBHTX block
};

dpi_params_t *p_dpi_cfg;
extern uint32_t total_length_bytes[];

FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;
extern void *natc_mem_end_addr;
extern int32_t natc_mem_available_size;
bbh_rx_sdma_profile_t *g_bbh_rx_sdma_profile;
bbh_tx_dma_profile_t *g_bbh_tx_dma_profile;
bbh_tx_sdma_profile_t *g_bbh_tx_sdma_profile;
bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile;

pd_wkup_threshold_t g_lan_pd_wkup_threshold[LAN_QUEUE_PAIRS] = {[0 ... LAN_QUEUE_PAIRS-1]= {0,0} };
pd_fifo_size_t g_lan_pd_fifo_size[LAN_QUEUE_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1} };
queue_to_rnr_t g_lan_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0} };
pd_bytes_threshold_t g_lan_pd_bytes_threshold[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {0,0}, {0,0}, {0,0}, {0,0} };

pd_fifo_base_t g_lan_fe_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN_FE_FIFO_BASE_0, BBH_TX_LAN_FE_FIFO_BASE_1}, {BBH_TX_LAN_FE_FIFO_BASE_2, BBH_TX_LAN_FE_FIFO_BASE_3},
          {BBH_TX_LAN_FE_FIFO_BASE_4, BBH_TX_LAN_FE_FIFO_BASE_5}, {BBH_TX_LAN_FE_FIFO_BASE_6, BBH_TX_LAN_FE_FIFO_BASE_7} };

pd_fifo_size_t g_lan_fe_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN_FE_FIFO_SIZE, BBH_TX_LAN_FE_FIFO_SIZE}, {BBH_TX_LAN_FE_FIFO_SIZE, BBH_TX_LAN_FE_FIFO_SIZE},
          {BBH_TX_LAN_FE_FIFO_SIZE, BBH_TX_LAN_FE_FIFO_SIZE}, {BBH_TX_LAN_FE_FIFO_SIZE, BBH_TX_LAN_FE_FIFO_SIZE} };

pd_fifo_base_t g_lan_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN_FE_PD_FIFO_BASE_0, BBH_TX_LAN_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN_FE_PD_FIFO_BASE_2, BBH_TX_LAN_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN_FE_PD_FIFO_BASE_4, BBH_TX_LAN_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN_FE_PD_FIFO_BASE_6, BBH_TX_LAN_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN_FE_PD_FIFO_SIZE, BBH_TX_LAN_FE_PD_FIFO_SIZE}, {BBH_TX_LAN_FE_PD_FIFO_SIZE, BBH_TX_LAN_FE_PD_FIFO_SIZE},
          {BBH_TX_LAN_FE_PD_FIFO_SIZE, BBH_TX_LAN_FE_PD_FIFO_SIZE}, {BBH_TX_LAN_FE_PD_FIFO_SIZE, BBH_TX_LAN_FE_PD_FIFO_SIZE} };

pd_fifo_size_t g_lan_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0} };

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
          {BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_GPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_GPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_GPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_GPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1},
          {BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_GPON_PD_FIFO_SIZE_32_39 - 1} };

pd_fifo_size_t g_dsl_pd_fifo_size[TX_QEUEU_PAIRS] = {
          {BBH_TX_DSL_PD_FIFO_SIZE_0_7, BBH_TX_DSL_PD_FIFO_SIZE_0_7}, {BBH_TX_DSL_PD_FIFO_SIZE_0_7, BBH_TX_DSL_PD_FIFO_SIZE_0_7},
          {BBH_TX_DSL_PD_FIFO_SIZE_0_7, BBH_TX_DSL_PD_FIFO_SIZE_0_7}, {BBH_TX_DSL_PD_FIFO_SIZE_0_7, BBH_TX_DSL_PD_FIFO_SIZE_0_7},
          {BBH_TX_DSL_PD_FIFO_SIZE_8_15, BBH_TX_DSL_PD_FIFO_SIZE_8_15}, {BBH_TX_DSL_PD_FIFO_SIZE_8_15, BBH_TX_DSL_PD_FIFO_SIZE_8_15},
          {BBH_TX_DSL_PD_FIFO_SIZE_8_15, BBH_TX_DSL_PD_FIFO_SIZE_8_15}, {BBH_TX_DSL_PD_FIFO_SIZE_8_15, BBH_TX_DSL_PD_FIFO_SIZE_8_15},
          {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23}, {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23},
          {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23}, {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23},
          {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31}, {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31},
          {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31}, {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31},
          {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39}, {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39},
          {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39}, {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39} };

pd_wkup_threshold_t g_dsl_pd_wkup_threshold[TX_QEUEU_PAIRS] = {
          {BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1, BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1, BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1, BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1, BBH_TX_DSL_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1, BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1, BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1, BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1, BBH_TX_DSL_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23}, {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23},
          {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23}, {BBH_TX_DSL_PD_FIFO_SIZE_16_23, BBH_TX_DSL_PD_FIFO_SIZE_16_23},
          {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31}, {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31},
          {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31}, {BBH_TX_DSL_PD_FIFO_SIZE_24_31, BBH_TX_DSL_PD_FIFO_SIZE_24_31},
          {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39}, {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39},
          {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39}, {BBH_TX_DSL_PD_FIFO_SIZE_32_39, BBH_TX_DSL_PD_FIFO_SIZE_32_39} };


bbh_to_dma_x_t  g_bbh_rx_to_dma_x[BBH_ID_NUM] = {
                                             {BBH_ID_0, DMA0_ID},
                                             {BBH_ID_1, DMA0_ID},
                                             {BBH_ID_2, DMA0_ID},
                                             {BBH_ID_PON, DMA0_ID},
                                             {BBH_ID_AE10, DMA0_ID},
                                             {BBH_ID_AE2P5, DMA0_ID},
                                             {BBH_ID_DSL, DMA0_ID}};

bbh_to_dma_x_t  g_bbh_rx_to_sdma_x[BBH_ID_NUM] = {
                                             {BBH_ID_0, SDMA0_ID},
                                             {BBH_ID_1, SDMA0_ID},
                                             {BBH_ID_2, SDMA0_ID},
                                             {BBH_ID_PON, SDMA0_ID},
                                             {BBH_ID_AE10, SDMA1_ID},
                                             {BBH_ID_AE2P5, SDMA1_ID},
                                             {BBH_ID_DSL, SDMA1_ID}};

bbh_id_e g_dma_to_bbh_rx_x[NUM_OF_DMA][NUM_OF_PERIPHERALS_PER_DMA] = {
  {BBH_ID_0, BBH_ID_1, BBH_ID_2, BBH_ID_PON, BBH_ID_AE10, BBH_ID_AE2P5, BBH_ID_DSL}};

bbh_id_e g_sdma_to_bbh_rx_x[NUM_OF_SDMA][NUM_OF_PERIPHERALS_PER_DMA] = {
  {BBH_ID_0, BBH_ID_1, BBH_ID_2, BBH_ID_PON, BBH_ID_NULL, BBH_ID_NULL, BBH_ID_NULL},
  {BBH_ID_AE10, BBH_ID_AE2P5, BBH_ID_DSL, BBH_ID_NULL, BBH_ID_NULL, BBH_ID_NULL, BBH_ID_NULL}};

bbh_to_dma_x_t  g_bbh_tx_to_dma_x[BBH_ID_NUM] = {
                                             {BBH_TX_ID_0, DMA0_ID},
                                             {BBH_TX_ID_PON, DMA0_ID},
                                             {BBH_TX_ID_AE10, DMA0_ID},
                                             {BBH_TX_ID_AE2P5, DMA0_ID},
                                             {BBH_TX_ID_DSL, DMA0_ID}};

bbh_to_dma_x_t  g_bbh_tx_to_sdma_x[BBH_ID_NUM] = {
                                             {BBH_TX_ID_0, SDMA0_ID},
                                             {BBH_TX_ID_PON, SDMA0_ID},
                                             {BBH_TX_ID_AE10, SDMA1_ID},
                                             {BBH_TX_ID_AE2P5, SDMA1_ID},
                                             {BBH_TX_ID_DSL, SDMA1_ID}};

bbh_id_e g_dma_to_bbh_tx_x[NUM_OF_DMA][NUM_OF_PERIPHERALS_PER_DMA] = {
  {BBH_TX_ID_0, BBH_TX_ID_PON, BBH_TX_ID_AE10, BBH_TX_ID_AE2P5, BBH_TX_ID_DSL, BBH_TX_ID_NULL, BBH_TX_ID_NULL}};

bbh_id_e g_sdma_to_bbh_tx_x[NUM_OF_SDMA][NUM_OF_PERIPHERALS_PER_DMA] = {
  {BBH_TX_ID_0, BBH_TX_ID_PON, BBH_TX_ID_NULL, BBH_TX_ID_NULL, BBH_TX_ID_NULL, BBH_TX_ID_NULL, BBH_TX_ID_NULL},
  {BBH_TX_ID_AE10, BBH_TX_ID_AE2P5, BBH_TX_ID_DSL, BBH_TX_ID_NULL, BBH_TX_ID_NULL, BBH_TX_ID_NULL, BBH_TX_ID_NULL} };

/* array desription:
      - this array describe the buffers weight according to g_dma_to_bbhX array.
      - total 48 for rx, 64 for tx for each DMA */
uint8_t g_bbh_sdma_rx_buff_num[NUM_OF_SDMA][NUM_OF_PERIPHERALS_PER_DMA] = {{8, 8, 8, 24, 0, 0, 0}, {24, 12, 12, 0, 0, 0, 0}};

uint8_t g_bbh_dma_tx_buff_num[NUM_OF_DMA][NUM_OF_PERIPHERALS_PER_DMA] = {{12, 12, 12, 12, 12, 0, 0}};
uint8_t g_bbh_sdma_tx_buff_num[NUM_OF_SDMA][NUM_OF_PERIPHERALS_PER_DMA] = {{32, 32, 0, 0, 0, 0, 0}, {32, 16, 16, 0, 0, 0, 0}};

bb_source_t g_dma_bb_source[DMA_NUM][BBH_ID_NUM] = {  /* DMA, SDMA0, SDMA1.   each entry is {rx,  tx} */
          {{0, BB_ID_TX_LAN},
           {0, BB_ID_TX_PON},
           {0, BB_ID_TX_10G},
           {0, BB_ID_TX_2P5},
           {0, BB_ID_TX_DSL},
           {0, 0},
           {0, 0}},

          {{BB_ID_RX_BBH_0, BB_ID_TX_LAN},
           {BB_ID_RX_BBH_1, BB_ID_TX_PON},
           {BB_ID_RX_BBH_2, 0},
           {BB_ID_RX_PON, 0},
           {0, 0},
           {0, 0},
           {0, 0}},

          {{BB_ID_RX_10G, BB_ID_TX_10G},
           {BB_ID_RX_2P5, BB_ID_TX_2P5},
           {BB_ID_RX_DSL, BB_ID_TX_DSL},
           {0, 0},
           {0, 0},
           {0, 0},
           {0, 0}}};

urgent_threhold_t g_dma_urgent_threshold[DMA_NUM][BBH_ID_NUM] = {
          {{DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {DMA_U_THRESH_IN_BBH_PON_VALUE, DMA_U_THRESH_OUT_BBH_PON_VALUE},
           {DMA_U_THRESH_IN_BBH_XPORT10G_VALUE, DMA_U_THRESH_OUT_BBH_XPORT10G_VALUE},
           {DMA_U_THRESH_IN_BBH_XPORT2P5G_VALUE, DMA_U_THRESH_OUT_BBH_XPORT2P5G_VALUE},
           {DMA_U_THRESH_IN_BBH_DSL_VALUE, DMA_U_THRESH_OUT_BBH_DSL_VALUE}},

          {{SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_PON_VALUE, SDMA_U_THRESH_OUT_BBH_PON_VALUE},
           {0, 0},
           {0, 0},
           {0, 0}},

          {{SDMA_U_THRESH_IN_BBH_XPORT10G_VALUE, SDMA_U_THRESH_OUT_BBH_XPORT10G_VALUE},
           {SDMA_U_THRESH_IN_BBH_XPORT2P5G_VALUE, SDMA_U_THRESH_OUT_BBH_XPORT2P5G_VALUE},
           {SDMA_U_THRESH_IN_BBH_DSL_VALUE, SDMA_U_THRESH_OUT_BBH_DSL_VALUE},
           {0, 0},
           {0, 0},
           {0, 0},
           {0, 0}}};

strict_priority_t g_dma_strict_priority[DMA_NUM][BBH_ID_NUM] = {
          {{DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {DMA_STRICT_PRI_RX_BBH_PON_VALUE, DMA_STRICT_PRI_TX_BBH_PON_VALUE},
           {DMA_STRICT_PRI_RX_BBH_XPORT10G_VALUE, DMA_STRICT_PRI_TX_BBH_XPORT10G_VALUE},
           {DMA_STRICT_PRI_RX_BBH_XPORT2P5G_VALUE, DMA_STRICT_PRI_TX_BBH_XPORT2P5G_VALUE},
           {DMA_STRICT_PRI_RX_BBH_DSL_VALUE, DMA_STRICT_PRI_TX_BBH_DSL_VALUE}},

          {{SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_PON_VALUE, SDMA_STRICT_PRI_TX_BBH_PON_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_XPORT10G_VALUE, SDMA_STRICT_PRI_TX_BBH_XPORT10G_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_XPORT2P5G_VALUE, SDMA_STRICT_PRI_TX_BBH_XPORT2P5G_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_DSL_VALUE, SDMA_STRICT_PRI_TX_BBH_DSL_VALUE}},

          {{SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_PON_VALUE, SDMA_STRICT_PRI_TX_BBH_PON_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_XPORT10G_VALUE, SDMA_STRICT_PRI_TX_BBH_XPORT10G_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_XPORT2P5G_VALUE, SDMA_STRICT_PRI_TX_BBH_XPORT2P5G_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_DSL_VALUE, SDMA_STRICT_PRI_TX_BBH_DSL_VALUE}}};

rr_weight_t g_dma_rr_weight[DMA_NUM][BBH_ID_NUM] = {
          {{DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {DMA_RR_WEIGHT_RX_BBH_PON_VALUE, DMA_RR_WEIGHT_TX_BBH_PON_VALUE},
           {DMA_RR_WEIGHT_RX_BBH_XPORT10G_VALUE, DMA_RR_WEIGHT_TX_BBH_XPORT10G_VALUE},
           {DMA_RR_WEIGHT_RX_BBH_XPORT2P5G_VALUE, DMA_RR_WEIGHT_TX_BBH_XPORT2P5G_VALUE},
           {DMA_RR_WEIGHT_RX_BBH_DSL_VALUE, DMA_RR_WEIGHT_TX_BBH_DSL_VALUE}},

          {{SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_PON_VALUE, SDMA_RR_WEIGHT_TX_BBH_PON_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_XPORT10G_VALUE, SDMA_RR_WEIGHT_TX_BBH_XPORT10G_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_XPORT2P5G_VALUE, SDMA_RR_WEIGHT_TX_BBH_XPORT2P5G_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_DSL_VALUE, SDMA_RR_WEIGHT_TX_BBH_DSL_VALUE}},

          {{SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_PON_VALUE, SDMA_RR_WEIGHT_TX_BBH_PON_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_XPORT10G_VALUE, SDMA_RR_WEIGHT_TX_BBH_XPORT10G_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_XPORT2P5G_VALUE, SDMA_RR_WEIGHT_TX_BBH_XPORT2P5G_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_DSL_VALUE, SDMA_RR_WEIGHT_TX_BBH_DSL_VALUE}}};

uint8_t g_max_otf_reads[BBH_ID_NUM] = {MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0};

rdd_bb_id rdpa_emac_to_bb_id_rx[rdpa_emac__num_of] = {
    BB_ID_RX_BBH_0,
    BB_ID_RX_BBH_1,
    BB_ID_RX_BBH_2,
    BB_ID_RX_PON,
    BB_ID_RX_10G,
    BB_ID_RX_2P5,
    BB_ID_RX_DSL,
    BB_ID_LAST,
};

port_mapping_t emac_port_mapping[]=
   /*bb_rx_id         /bbh_tx_id       /bb_tx_id     /bbh_queue                   /tx_runner /viq /dma /TM   /port name*/
   /*                 /                /             /                            /core      /    /idx /idx /         */
   {{BB_RX_ID_NOT_VALID, /* not used */},
    {BB_RX_ID_NOT_VALID, /* not used */},
    {BB_RX_ID_NOT_VALID, /* not used */},
    {BB_RX_ID_NOT_VALID, /* not used */},
    {BB_ID_RX_10G,    BBH_TX_ID_AE10,  BB_ID_TX_10G, RDD_US_CHANNEL_OFFSET_AE10,  1,         0,   0,   1,      "NAME-3"},
    {BB_ID_RX_2P5,    BBH_TX_ID_AE2P5, BB_ID_TX_2P5, RDD_US_CHANNEL_OFFSET_AE2P5, 1,         0,   0,   1,      "NAME-4"},
   };


port_mapping_t sf2_emac_port_mapping[]=
   /*bb_rx_id         /bbh_tx_id       /bb_tx_id     /bbh_queue                   /tx_runner /viq /dma /TM   /port name*/
   /*                 /                /             /                            /core      /    /idx /idx  /         */
   {{BB_ID_RX_BBH_1,  BBH_TX_LAN,      BB_ID_TX_LAN, 0,                           0,         0,   0,   0,      "NAME-0"},
    {BB_ID_RX_BBH_1,  BBH_TX_LAN,      BB_ID_TX_LAN, 1,                           0,         0,   0,   0,      "NAME-1"},
    {BB_ID_RX_BBH_1,  BBH_TX_LAN,      BB_ID_TX_LAN, 2,                           0,         0,   0,   0,      "NAME-2"},
    {BB_ID_RX_BBH_2,  BBH_TX_LAN,      BB_ID_TX_LAN, 3,                           0,         0,   0,   0,      "NAME-3"},
    {BB_ID_RX_BBH_2,  BBH_TX_LAN,      BB_ID_TX_LAN, 4,                           0,         0,   0,   0,      "NAME-4"},
    {},
    {BB_ID_RX_BBH_0,  BBH_TX_LAN,      BB_ID_TX_LAN, 5,                           0,         0,   0,   0,      "NAME-5"},
   };

port_mapping_t dsl_port_mapping[]=
   /*bb_rx_id         /bbh_tx_id       /bb_tx_id     /bbh_queue                   /tx_runner /viq /dma /TM   /port name*/
   /*                 /                /             /                            /core      /    /idx /idx  /         */
   {{BB_ID_RX_DSL,    BBH_TX_ID_DSL,   BB_ID_TX_DSL, RDD_US_CHANNEL_OFFSET_DSL,   1,         0,   0,   1,      "DSL"}
   };

port_mapping_t pon_port_mapping[]=
   /*bb_rx_id         /bbh_tx_id       /bb_tx_id     /bbh_queue                   /tx_runner /viq /dma /TM   /port name*/
   /*                 /                /             /                            /core      /    /idx /idx  /         */
   {{BB_ID_RX_PON,    BBH_TX_ID_PON,   BB_ID_TX_PON, RDD_US_CHANNEL_OFFSET_TCONT, 1,         0,   0,   1,      "PON"}
   };

uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] = 
                               {[rdpa_port_sf2_emac][rdpa_emac0] = RDD_LAN0_VPORT,
                                [rdpa_port_sf2_emac][rdpa_emac1] = RDD_LAN1_VPORT,
                                [rdpa_port_sf2_emac][rdpa_emac2] = RDD_LAN2_VPORT,
                                [rdpa_port_sf2_emac][rdpa_emac3] = RDD_LAN3_VPORT,
                                [rdpa_port_sf2_emac][rdpa_emac4] = RDD_LAN4_VPORT,
                                [rdpa_port_sf2_emac][rdpa_emac5] = 0xffffffff,
                                [rdpa_port_sf2_emac][rdpa_emac6] = RDD_LAN5_VPORT,
                                [rdpa_port_emac][rdpa_emac0] = 0xffffffff,
                                [rdpa_port_emac][rdpa_emac1] = 0xffffffff,
                                [rdpa_port_emac][rdpa_emac2] = 0xffffffff,
                                [rdpa_port_emac][rdpa_emac3] = 0xffffffff,
                                [rdpa_port_emac][rdpa_emac4] = RDD_ETH_WAN_VPORT,
                                [rdpa_port_emac][rdpa_emac5] = RDD_ETH_WAN_VPORT,
                                [rdpa_port_emac][rdpa_emac6] = 0xffffffff,
                                [rdpa_port_emac][rdpa_emac7] = 0xffffffff};

bbh_id_e port_bbh_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                               {[rdpa_port_sf2_emac][rdpa_emac0] = BBH_ID_1,
                                [rdpa_port_sf2_emac][rdpa_emac1] = BBH_ID_1,
                                [rdpa_port_sf2_emac][rdpa_emac2] = BBH_ID_1,
                                [rdpa_port_sf2_emac][rdpa_emac3] = BBH_ID_2,
                                [rdpa_port_sf2_emac][rdpa_emac4] = BBH_ID_2,
                                [rdpa_port_sf2_emac][rdpa_emac5] = BBH_ID_0,
                                [rdpa_port_emac][rdpa_emac0] = BBH_ID_0,
                                [rdpa_port_emac][rdpa_emac1] = BBH_ID_1,
                                [rdpa_port_emac][rdpa_emac2] = BBH_ID_2,
                                [rdpa_port_emac][rdpa_emac4] = BBH_ID_AE10,
                                [rdpa_port_emac][rdpa_emac5] = BBH_ID_AE2P5,
                                [rdpa_port_gpon][0] = BBH_ID_PON,
                                [rdpa_port_epon][0] = BBH_ID_PON,
                                [rdpa_port_dsl][0] = BBH_ID_DSL};


static uint8_t calculate_buffers_offset(uint8_t dma_num, uint8_t periphreal_num, uint8_t bbh_buff_num[][NUM_OF_PERIPHERALS_PER_DMA])
{
    uint8_t j, offset = 0;

    for (j = 0; j < periphreal_num; j++)
    {
       offset = offset + bbh_buff_num[dma_num][j];
    }
    return offset;
}

static void bbh_rx_profiles_init(void)
{
    uint8_t i, j, bbh_id;
    bbh_rx_sdma_chunks_cfg_t *bbh_rx_sdma_cfg;

    g_bbh_rx_sdma_profile = (bbh_rx_sdma_profile_t *)xrdp_alloc(sizeof(bbh_rx_sdma_profile_t));

    for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
    {
        /* serach BBH_ID in DMA/SDMA array*/
        for (i = 0; i < NUM_OF_SDMA; i++)
        {
            for (j = 0; j < NUM_OF_PERIPHERALS_PER_DMA; j++)
            {
                if (g_bbh_rx_to_sdma_x[bbh_id].bbh_id == g_sdma_to_bbh_rx_x[i][j])
				{
                    goto bbh_rx_profiles_init_exit;
                }
            }
        }

        continue;

bbh_rx_profiles_init_exit:

        bbh_rx_sdma_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[g_bbh_rx_to_sdma_x[bbh_id].bbh_id]);
        bbh_rx_sdma_cfg->sdma_bb_id = (g_bbh_rx_to_sdma_x[bbh_id].dma_id == SDMA0_ID)? BB_ID_SDMA0 : BB_ID_SDMA1;
        bbh_rx_sdma_cfg->first_chunk_idx = calculate_buffers_offset(i, j, g_bbh_sdma_rx_buff_num);
        bbh_rx_sdma_cfg->sdma_chunks = g_bbh_sdma_rx_buff_num[i][j];
    }
}

static void bbh_tx_profiles_init(void)
{
    uint8_t i, j, bbh_id;
    bbh_tx_bbh_dma_cfg *bbh_tx_dma_cfg;
    bbh_tx_bbh_sdma_cfg *bbh_tx_sdma_cfg;
    bbh_tx_bbh_ddr_cfg *bbh_tx_ddr_cfg;

    g_bbh_tx_dma_profile = (bbh_tx_dma_profile_t *)xrdp_alloc(sizeof(bbh_tx_dma_profile_t));
    g_bbh_tx_sdma_profile = (bbh_tx_sdma_profile_t *)xrdp_alloc(sizeof(bbh_tx_sdma_profile_t));
    g_bbh_tx_ddr_profile = (bbh_tx_ddr_profile_t *)xrdp_alloc(sizeof(bbh_tx_ddr_profile_t));

    for (bbh_id = BBH_TX_ID_FIRST; bbh_id < BBH_TX_ID_NUM; bbh_id++)
    {
        /* serach BBH_ID in DMA array */
        for (i = 0; i < NUM_OF_DMA; i++)
        {
            for (j = 0; j < NUM_OF_PERIPHERALS_PER_DMA; j++)
            {
                if (g_bbh_tx_to_dma_x[bbh_id].bbh_id == g_dma_to_bbh_tx_x[i][j])
                {
                    goto bbh_dma_tx_profiles_init_exit;
                }
            }
        }
        continue;

bbh_dma_tx_profiles_init_exit:

        bbh_tx_dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[g_bbh_tx_to_dma_x[bbh_id].bbh_id]);
        bbh_tx_dma_cfg->dmasrc =  BB_ID_DMA0;
        bbh_tx_dma_cfg->descbase = calculate_buffers_offset(i, j, g_bbh_dma_tx_buff_num);
        bbh_tx_dma_cfg->descsize = g_bbh_dma_tx_buff_num[i][j];

        bbh_tx_ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[g_bbh_tx_to_dma_x[bbh_id].bbh_id]);

        lookup_bbh_tx_bufsz_by_fpm_bufsz(&p_dpi_cfg->fpm_buf_size, &bbh_tx_ddr_cfg->bufsize);

        bbh_tx_ddr_cfg->byteresul = RES_1B;
        bbh_tx_ddr_cfg->ddrtxoffset = 0;
        /* MIN size = 0x4 - MAX size = 0x40  where to check values?*/
        bbh_tx_ddr_cfg->hnsize0 = 0x40;
        bbh_tx_ddr_cfg->hnsize1 = 0x40;
    }

    for (bbh_id = BBH_TX_ID_FIRST; bbh_id < BBH_TX_ID_NUM; bbh_id++)
    {
        /* serach BBH_ID in SDMA array */
        for (i = 0; i < NUM_OF_SDMA; i++)
        {
            for (j = 0; j < NUM_OF_PERIPHERALS_PER_DMA; j++)
            {
                if (g_bbh_tx_to_sdma_x[bbh_id].bbh_id == g_sdma_to_bbh_tx_x[i][j])
                {
                    goto bbh_sdma_tx_profiles_init_exit;
                }
            }
        }
        continue;

bbh_sdma_tx_profiles_init_exit:

        bbh_tx_sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[g_bbh_tx_to_sdma_x[bbh_id].bbh_id]);
        bbh_tx_sdma_cfg->sdmasrc = (g_bbh_tx_to_sdma_x[bbh_id].dma_id == SDMA0_ID)? BB_ID_SDMA0 :BB_ID_SDMA1 ;
        bbh_tx_sdma_cfg->descbase = calculate_buffers_offset(i, j, g_bbh_sdma_tx_buff_num);
        bbh_tx_sdma_cfg->descsize = g_bbh_sdma_tx_buff_num[i][j];
    }
    return;
}

static int skip_bbh_rx_init_dsl_or_pon_check(bbh_id_e bbh_id)
{
    if (bbh_id == BBH_ID_DSL || bbh_id == BBH_ID_PON)
        return 1;
    return 0;
}

int bbh_rx_cfg(bbh_id_e bbh_id, ports_profile_t *port_profiles)
{
    bdmf_error_t rc;
    bbh_rx_config cfg;

    xrdp_memset(&cfg, 0, sizeof(bbh_rx_config));

    cfg.sdma_chunks_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[bbh_id]);
    cfg.disp_bb_id = BB_ID_DISPATCHER_REORDER;
    cfg.sbpm_bb_id = BB_ID_SBPM;

    /* TODO: should match other blocks configurations (runner) */
    /* TODO: should it be a profile as well ? */
    cfg.normal_viq = bbh_id;
    switch (bbh_id)
    {
        case BBH_ID_PON:
            cfg.excl_viq = DISP_REOR_VIQ_BBH_PON_RX_EXCL;
            cfg.excl_cfg.exc_en = 1;
            break;
        case BBH_ID_AE10:
        case BBH_ID_AE2P5:
            cfg.excl_viq = (bbh_id == BBH_ID_AE10) ? DISP_REOR_VIQ_BBH_AE10_RX_EXCL : DISP_REOR_VIQ_BBH_AE2P5_RX_EXCL;
            break;
        default:
            cfg.excl_viq = bbh_id;
    }

    if (IS_WAN_RX_PORT(bbh_id))
    {
        if (bbh_id == BBH_ID_DSL)
        {
            cfg.min_pkt_size[0] = MIN_DSL_PKT_SIZE;
        }
        else
        {
            cfg.min_pkt_size[0] = MIN_WAN_PKT_SIZE;
        }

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

static int bbh_rx_pon_init(int wan_bbh)
{
    bdmf_error_t rc;
    bbh_rx_pattern_recog pattern_recog = {};

    /* BBH-RX mactype init */
    rc = ag_drv_bbh_rx_mac_mode_set(BBH_ID_PON, (wan_bbh == MAC_TYPE_EPON || wan_bbh == MAC_TYPE_XEPON),
        (wan_bbh == MAC_TYPE_XGPON || wan_bbh == MAC_TYPE_XEPON), 0);

    if (wan_bbh == MAC_TYPE_GPON || wan_bbh == MAC_TYPE_XGPON)
    {
        rc = rc ? rc : ag_drv_bbh_rx_ploam_en_set(BBH_ID_PON, 1);
        rc = rc ? rc : ag_drv_bbh_rx_user_priority3_en_set(BBH_ID_PON, 1);
    }

    rc = rc ? rc : bbh_rx_cfg(BBH_ID_PON, NULL);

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
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_enable_set(BBH_ID_PON, 1, 1);

    return rc;
}

static int bbh_rx_dsl_init(int wan_bbh)
{
    bdmf_error_t rc;
    bbh_rx_flow_ctrl_drops_config  flow_ctrl;

    rc = bbh_rx_cfg(BBH_ID_DSL, NULL);

    if (rc)
    {
        BDMF_TRACE_ERR("Error whlie configuring wan bbh_rx %d\n", BBH_ID_DSL);
        return rc;
    }

    /* BBH-RX mactype init */
    rc = ag_drv_bbh_rx_mac_mode_set(BBH_ID_DSL, 0, 0, 1) ;

    /* Set flow ctrl towards SAR & DSL in case of runner congestion scenarios
    ** instead of dropping the data in XRDP.
    ** Useful in case of G.inp/G.fast bursty scenarios when runner is congested so as to utilize the internal
    ** buffers in SAR and DSL and in some selective cases, the backpressure can be signalled towards CO through PHY protocol mechanisms.
    **/

    flow_ctrl.dispdropdis = 1; /* Disable dropping packets due to no space in the Dispatcher. */
    flow_ctrl.sdmadropdis = 1; /* Disable dropping packets due to no space in the SDMA. */
    flow_ctrl.sbpmdropdis = 1; /* Disable dropping packets due to no space in the SBPM. */
    rc = rc ? rc : ag_drv_bbh_rx_flow_ctrl_drops_config_set(BBH_ID_DSL,  &flow_ctrl);

    /* Disable CRC omit functionality as it is controlled at DSL SAR based on
    ** DSL modes.
    **/
    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_crcomitdis_set(BBH_ID_DSL, 1);

    rc = rc ? rc : ag_drv_bbh_rx_general_configuration_enable_set(BBH_ID_DSL, 1, 1);

    return rc;
}

static void ubus_bridge_init(void)
{
    ag_drv_ubus_slv_vpb_base_set(UBUS_SLV_VPB_BASE_ADDR);
    ag_drv_ubus_slv_vpb_mask_set(UBUS_SLV_MASK);
    ag_drv_ubus_slv_apb_base_set(UBUS_SLV_APB_BASE_ADDR);
    ag_drv_ubus_slv_apb_mask_set(UBUS_SLV_MASK);

    ag_drv_ubus_mstr_hyst_ctrl_set(UBUS_MSTR_ID_0, UBUS_MSTR_CMD_SPCAE, UBUS_MSTR_DATA_SPCAE);
    // TBD verify ag_drv_ubus_mstr_hyst_ctrl_set(0, 2, 2);  ubus_mstr_id, cmd_space, data_space
}

static int fpm_init(void)
{
    fpm_pool_cfg pool_cfg = {};

     /* pool configurations */
    pool_cfg.fpm_buf_size = FPM_BUF_SIZE_DEFAULT == FPM_BUF_SIZE_512 ? 0 : 1;
    pool_cfg.pool_base_address = FPM_POOL_BASE_ADDRESS;
    pool_cfg.pool_base_address_pool2 = 0;

    return drv_fpm_data_path_init(p_dpi_cfg, &pool_cfg, 1);
}

static int rdp_hash_init(void)
{
    hash_config_t hash_cfg = {};

    hash_cfg.tbl_num = HASH_TABLE_LAST;

    /* IPTV table configuration */
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].tbl_size = p_dpi_cfg->iptv_table_size;
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].cam_en = 1;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].int_ctx_size = 3;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].ext_ctx_size = 0;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].search_depth_per_engine = 4;
    /* 32 bit key */
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].maskl = 0xFFFFFFFF;
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].maskh = 0x000FFFF;

    /* reset hash memory */
    return drv_hash_init(&hash_cfg);
}


static int sbpm_init(void)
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
    rc = rc ? rc : drv_sbpm_thr_ug0_set(&thr_ug);

    rc = rc ? rc : drv_sbpm_thr_ug1_get(&thr_ug);
    thr_ug.bn_thr = SBPM_UG1_BN_THRESHOLD;
    thr_ug.excl_low_thr = SBPM_UG1_EXCL_LOW_THRESHOLD;
    thr_ug.excl_high_thr = SBPM_UG1_EXCL_HIGH_THRESHOLD;
    thr_ug.excl_low_hyst = SBPM_UG1_EXCL_LOW_HIST;
    rc = rc ? rc : drv_sbpm_thr_ug1_set(&thr_ug);

    /* the following is for BBH_TX_XTM workaround, where US_TM core will
     * allocate from UG#1 */
    rc = rc ? rc : drv_sbpm_runner_sp_set(get_runner_idx(us_tm_runner_image), 1);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize sbpm driver\n");

    return rc;
}


static int bbh_tx_lan_init(void)
{
    bbh_tx_config config;
    uint8_t i, max_on_the_fly_reads;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc;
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
    config.rnr_cfg[0].skb_addr = IMAGE_0_DS_TM_BBH_TX_ABS_COUNTER_TABLE_ADDRESS >> 3;
    config.rnr_cfg[0].rnr_src_id = get_runner_idx(ds_tm_runner_image);
    config.rnr_cfg[0].tcont_addr = IMAGE_0_DS_TM_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
    config.rnr_cfg[0].task_number = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.rnr_cfg[0].ptr_addr = IMAGE_0_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

    /* enable per queue task number */
    config.per_q_task.task0 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.per_q_task.task1 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.per_q_task.task2 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.per_q_task.task3 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.per_q_task.task4 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.per_q_task.task5 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.per_q_task.task6 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;
    config.per_q_task.task7 = IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER;

    /* CHECK : how many queues to set (q2rnr)?*/
    config.lan_queue_cfg.queue_to_rnr = g_lan_queue_to_rnr;
    /* For Ethernet port working in MDU mode, PD FIFO size should be configured to 4 (and not 8). */
    config.lan_queue_cfg.pd_fifo_base = lan_pd_fifo_base;
    config.lan_queue_cfg.pd_fifo_size = g_lan_pd_size_base;
    config.lan_queue_cfg.fe_fifo_base = g_lan_fe_fifo_base;
    config.lan_queue_cfg.fe_fifo_size = g_lan_fe_size_base;
    config.lan_queue_cfg.fe_pd_fifo_base = g_lan_fe_pd_fifo_base;
    config.lan_queue_cfg.fe_pd_fifo_size = g_lan_fe_pd_size_base;
    /* why it says in the regge it is used for epon */
    config.lan_queue_cfg.pd_wkup_threshold = g_lan_pd_wkup_threshold;
    config.lan_queue_cfg.pd_bytes_threshold = g_lan_pd_bytes_threshold;
    /* pd_prefetch_byte_threshold feature is irrelevant in EMAC (since there is only one FIFO) */
    config.lan_queue_cfg.pd_bytes_threshold_en = 0;
    config.lan_queue_cfg.pd_empty_threshold = 1;

    config.src_id.fpmsrc = BB_ID_FPM;
    config.src_id.sbpmsrc = BB_ID_SBPM;

    config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[BBH_TX_ID_FIRST]);
    config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[BBH_TX_ID_FIRST]);
    config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_ID_FIRST]);

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

    config.base_addr_low.addr[1] = 0;
    config.base_addr_high.addr[1] = 0;

    rc = drv_bbh_tx_configuration_set(BBH_TX_ID_FIRST, &config);
    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_ID_FIRST] > config.dma_cfg->descsize) ? config.dma_cfg->descsize : g_max_otf_reads[BBH_TX_ID_FIRST];
    rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(BBH_TX_ID_FIRST, max_on_the_fly_reads);
    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_ID_FIRST] > config.sdma_cfg->descsize) ? config.sdma_cfg->descsize : g_max_otf_reads[BBH_TX_ID_FIRST];
    rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(BBH_TX_ID_FIRST, max_on_the_fly_reads);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(BBH_TX_ID_FIRST, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize bbh_tx driver");

    return rc;
}

static int bbh_tx_wan_init(void)
{
    bbh_tx_config config;
    uint8_t i, max_on_the_fly_reads;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc = BDMF_ERR_OK;
    pd_fifo_base_t ethwan_pd_fifo_base[TX_QEUEU_PAIRS] = {};
    pd_fifo_base_t dsl_pd_fifo_base[TX_QEUEU_PAIRS] = {};
    bbh_id_e bbh_id;
    uint16_t thread_number, tcont_addr, ptr_addr, skb_addr;

    /* TBD. Using same array for GPON / DSL and Ethernet LAN (bbh_tx_lan_init) / EThernet WAN
     * Is this correct?
     */

    /* init fifo base arrays */
    ethwan_pd_fifo_base[0].base0 = 0;
    ethwan_pd_fifo_base[0].base1 = ethwan_pd_fifo_base[0].base0 + g_lan_pd_fifo_size[0].size0 + 1;

    for (i = 1; i < LAN_QUEUE_PAIRS; ++i)
    {
        ethwan_pd_fifo_base[i].base0 = ethwan_pd_fifo_base[i-1].base1 + g_lan_pd_fifo_size[i-1].size1 + 1;
        ethwan_pd_fifo_base[i].base1 = ethwan_pd_fifo_base[i].base0 + g_lan_pd_fifo_size[i].size0 + 1;
    }

    dsl_pd_fifo_base[0].base0 = 0;
    dsl_pd_fifo_base[0].base1 = dsl_pd_fifo_base[0].base0 + g_dsl_pd_fifo_size[0].size0 + 1;

    for (i = 1; i < TX_QEUEU_PAIRS; i++)
    {
        dsl_pd_fifo_base[i].base0 = dsl_pd_fifo_base[i-1].base1 + g_dsl_pd_fifo_size[i-1].size1 + 1;
        dsl_pd_fifo_base[i].base1 = dsl_pd_fifo_base[i].base0 + g_dsl_pd_fifo_size[i].size0 + 1;
    }

    xrdp_memset(&config, 0, sizeof(bbh_tx_config));

    for (bbh_id = BBH_TX_ID_AE10; bbh_id < BBH_TX_ID_NUM; bbh_id++)
    {
        if (bbh_id == BBH_TX_ID_PON) continue;  /* Skip PON. It has its own */

        /* the following mac type doesn't seem to have any effect */
        config.mac_type = bbh_tx_id_to_mac_type[bbh_id];

        if (bbh_id == BBH_TX_ID_AE2P5)
        {
            thread_number = IMAGE_3_US_TM_WAN_AE2P5_THREAD_NUMBER;
            tcont_addr = IMAGE_3_US_TM_AE2P5_BBH_TX_QUEUE_ID_TABLE_ADDRESS;
            ptr_addr = IMAGE_3_US_TM_AE2P5_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS;
            skb_addr = IMAGE_3_US_TM_AE2P5_BBH_TX_ABS_COUNTER_TABLE_ADDRESS;
            ag_drv_bbh_tx_lan_configurations_eee_set(bbh_id, 1);
        }
        else if (bbh_id == BBH_TX_ID_AE10)
        {
            thread_number = IMAGE_3_US_TM_WAN_AE10_THREAD_NUMBER;
            tcont_addr = IMAGE_3_US_TM_AE10_BBH_TX_QUEUE_ID_TABLE_ADDRESS;
            ptr_addr = IMAGE_3_US_TM_AE10_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS;
            skb_addr = IMAGE_3_US_TM_AE10_BBH_TX_ABS_COUNTER_TABLE_ADDRESS;
            ag_drv_bbh_tx_lan_configurations_txthresh_set(bbh_id, BBH_TX_AE10_LAN_DDR_THRESHOLD, BBH_TX_AE10_LAN_SRAM_THRESHOLD);
            ag_drv_bbh_tx_lan_configurations_eee_set(bbh_id, 1);
        }
        else /* if (bbh_id == BBH_TX_ID_DSL) */
        {
            thread_number = IMAGE_3_US_TM_WAN_DSL_THREAD_NUMBER;
            tcont_addr = IMAGE_3_US_TM_DSL_BBH_TX_QUEUE_ID_TABLE_ADDRESS;
            ptr_addr = IMAGE_3_US_TM_DSL_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS;
            skb_addr = IMAGE_3_US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_ADDRESS;
        }
        /* cores which sending PDs */
        config.rnr_cfg[0].rnr_src_id  = get_runner_idx(us_tm_runner_image);
        config.rnr_cfg[0].tcont_addr  = tcont_addr >> 3;
        config.rnr_cfg[0].skb_addr    = skb_addr >> 3;
        config.rnr_cfg[0].task_number = thread_number;
        config.rnr_cfg[0].ptr_addr    = ptr_addr >> 3;

        config.src_id.stsrnrsrc = get_runner_idx(us_tm_runner_image);

        /* priority for transmitting Q */
        rc = rc ? rc : ag_drv_bbh_tx_common_configurations_arb_cfg_set(bbh_id, 1);

        if (bbh_id == BBH_TX_ID_DSL)
        {
            config.wan_queue_cfg.pd_fifo_base = dsl_pd_fifo_base;
            config.wan_queue_cfg.pd_fifo_size = g_dsl_pd_fifo_size;
            config.wan_queue_cfg.pd_wkup_threshold = g_dsl_pd_wkup_threshold;

            config.wan_queue_cfg.queue_to_rnr = g_wan_queue_to_rnr;
            config.wan_queue_cfg.pd_bytes_threshold_en = 0;
            config.wan_queue_cfg.pd_empty_threshold = 1;
        }
        else
        {
            config.lan_queue_cfg.pd_fifo_base = ethwan_pd_fifo_base;
            config.lan_queue_cfg.pd_fifo_size = g_lan_pd_fifo_size;
            config.lan_queue_cfg.fe_fifo_base = g_lan_fe_fifo_base;
            config.lan_queue_cfg.fe_fifo_size = g_lan_fe_size_base;
            config.lan_queue_cfg.fe_pd_fifo_base = g_lan_fe_pd_fifo_base;
            config.lan_queue_cfg.fe_pd_fifo_size = g_lan_fe_pd_size_base;
            config.lan_queue_cfg.pd_wkup_threshold = g_lan_pd_wkup_threshold;
            config.lan_queue_cfg.pd_bytes_threshold = g_lan_pd_bytes_threshold;

            config.lan_queue_cfg.queue_to_rnr = g_lan_queue_to_rnr;
            config.lan_queue_cfg.pd_bytes_threshold_en = 0;
            config.lan_queue_cfg.pd_empty_threshold = 1;
        }

        /* enable per queue task number */
        config.per_q_task.task0 = thread_number;
        config.per_q_task.task1 = thread_number;
        config.per_q_task.task2 = thread_number;
        config.per_q_task.task3 = thread_number;
        config.per_q_task.task4 = thread_number;
        config.per_q_task.task5 = thread_number;
        config.per_q_task.task6 = thread_number;
        config.per_q_task.task7 = thread_number;

        /* configurations for reporting core (DBR\GHOST) */
#if 0   /* TODO! check if the following is needed for ETH/DSL BBH TX, or else they are using GPON's resource */
        config.msg_rnr_cfg[0].tcont_addr = IMAGE_0_REPORT_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
        config.msg_rnr_cfg[0].ptr_addr = IMAGE_0_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_ADDRESS >> 3;
        config.msg_rnr_cfg[0].task_number = IMAGE_0_US_TM_REPORTING_THREAD_NUMBER;
#endif
        config.src_id.fpmsrc = BB_ID_FPM;
        config.src_id.sbpmsrc = BB_ID_SBPM;
        config.src_id.msgrnrsrc = get_runner_idx(reporting_runner_image);

        config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[bbh_id]);
        config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[bbh_id]);
        config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[bbh_id]);

        fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
        GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

        rc = rc ? rc : drv_bbh_tx_configuration_set(bbh_id, &config);
        max_on_the_fly_reads = (g_max_otf_reads[bbh_id] > config.dma_cfg->descsize) ? config.dma_cfg->descsize : g_max_otf_reads[bbh_id];
        rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(bbh_id, max_on_the_fly_reads);
        max_on_the_fly_reads = (g_max_otf_reads[bbh_id] > config.sdma_cfg->descsize) ? config.sdma_cfg->descsize : g_max_otf_reads[bbh_id];
        rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(bbh_id, max_on_the_fly_reads);
        rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(bbh_id, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE);

        if (rc)
            BDMF_TRACE_ERR("Failed to initialize wantype in bbh_tx driver");
    }

    return rc;
}


static int bbh_tx_pon_init(int wantype)
{
    bbh_tx_config config;
    uint8_t i, max_on_the_fly_reads;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc = BDMF_ERR_OK;
    pd_fifo_base_t gpon_pd_fifo_base[TX_QEUEU_PAIRS] = {};

    gpon_pd_fifo_base[0].base0 = 0;
    gpon_pd_fifo_base[0].base1 = gpon_pd_fifo_base[0].base0 + g_gpon_pd_fifo_size[0].size0 + 1;

    for (i = 1; i < TX_QEUEU_PAIRS; i++)
    {
        gpon_pd_fifo_base[i].base0 = gpon_pd_fifo_base[i-1].base1 + g_gpon_pd_fifo_size[i-1].size1 + 1;
        gpon_pd_fifo_base[i].base1 = gpon_pd_fifo_base[i].base0 + g_gpon_pd_fifo_size[i].size0 + 1;
    }

    xrdp_memset(&config, 0, sizeof(bbh_tx_config));

    config.mac_type = wantype;

    /* cores which sending PDs */
    config.rnr_cfg[0].rnr_src_id = get_runner_idx(us_tm_runner_image);
    config.rnr_cfg[0].skb_addr = IMAGE_3_US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_ADDRESS >> 3;
    config.rnr_cfg[1].skb_addr = IMAGE_3_US_TM_PON_BBH_TX_ABS_COUNTER_TABLE_ADDRESS >> 3;
    config.src_id.stsrnrsrc = get_runner_idx(us_tm_runner_image);

    if (wantype == MAC_TYPE_EPON || wantype == MAC_TYPE_XEPON)
    {
        /* EPON mode requires 2 level scheduling, so it has to have 2 additional tasks
         * 1 more set of "update_fifo + tx_task" to deal with this 2 level scheduling. */
        if (wantype == MAC_TYPE_EPON)
        {
            config.rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_EPON_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
            config.rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.rnr_cfg[0].ptr_addr = IMAGE_3_BBH_TX_EPON_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

            /* only one core runner for EPON sts */
            config.sts_rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_PON_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
            config.sts_rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.sts_rnr_cfg[0].ptr_addr = IMAGE_3_US_TM_PON_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

            /* enable per queue task number */
            config.per_q_task.task0 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.per_q_task.task1 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.per_q_task.task2 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.per_q_task.task3 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.per_q_task.task4 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.per_q_task.task5 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.per_q_task.task6 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.per_q_task.task7 = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
        }
        else /* wantype == MAC_TYPE_XEPON */
        {
            config.rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_PON_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
            config.rnr_cfg[0].ptr_addr = IMAGE_3_US_TM_PON_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;
            config.rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;

            /* need to initialize although it is not used by runner */
            config.sts_rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_EPON_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
            config.sts_rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.sts_rnr_cfg[0].ptr_addr = IMAGE_3_BBH_TX_EPON_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

            /* enable per queue task number */
            config.per_q_task.task0 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.per_q_task.task1 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.per_q_task.task2 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.per_q_task.task3 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.per_q_task.task4 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.per_q_task.task5 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.per_q_task.task6 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
            config.per_q_task.task7 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        }

        /* TODO! PON team has defined different PD FIFO/Threshold for different PON.
         * Also configure pd_bytes_threshold.  If this change is required, we need to
         * work on PD memory reservation. */
        config.wan_queue_cfg.pd_fifo_base = gpon_pd_fifo_base;
        config.wan_queue_cfg.pd_fifo_size = g_gpon_pd_fifo_size;
        config.wan_queue_cfg.pd_wkup_threshold = g_gpon_pd_wkup_threshold;

        rc = ag_drv_bbh_tx_dma_epon_urgent_set(BBH_TX_ID_PON, EPON_URGENT_REQUEST_ENABLE);
        rc = rc ? rc : ag_drv_bbh_tx_sdma_epon_urgent_set(BBH_TX_ID_PON, EPON_URGENT_REQUEST_ENABLE);
    }
    else /* GPON/XGPON */
    {
        config.rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_PON_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].ptr_addr = IMAGE_3_US_TM_PON_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;

        /* TODO! PON team has defined different PD FIFO/Threshold for GPON vs XGPON.
         * Also configure pd_bytes_threshold */
        config.wan_queue_cfg.pd_fifo_base = gpon_pd_fifo_base;
        config.wan_queue_cfg.pd_fifo_size = g_gpon_pd_fifo_size;
        config.wan_queue_cfg.pd_wkup_threshold = g_gpon_pd_wkup_threshold;

        /* enable per queue task number */
        config.per_q_task.task0 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        config.per_q_task.task1 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        config.per_q_task.task2 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        config.per_q_task.task3 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        config.per_q_task.task4 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        config.per_q_task.task5 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        config.per_q_task.task6 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
        config.per_q_task.task7 = IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER;
    }

    /* configurations for reporting core (DBR\GHOST) */
    config.msg_rnr_cfg[0].tcont_addr = IMAGE_0_REPORT_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
    config.msg_rnr_cfg[0].ptr_addr = IMAGE_0_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_ADDRESS >> 3;
    config.msg_rnr_cfg[0].task_number = IMAGE_0_DS_TM_REPORTING_THREAD_NUMBER;

    /* priority for transmitting Q */
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_arb_cfg_set(BBH_TX_ID_PON, 1);

    config.wan_queue_cfg.queue_to_rnr = g_wan_queue_to_rnr;
    config.wan_queue_cfg.pd_bytes_threshold_en = 0;
    config.wan_queue_cfg.pd_empty_threshold = 1;

    config.src_id.fpmsrc = BB_ID_FPM;
    config.src_id.sbpmsrc = BB_ID_SBPM;
    config.src_id.msgrnrsrc = get_runner_idx(reporting_runner_image);

    config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[BBH_TX_ID_PON]);
    config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[BBH_TX_ID_PON]);
    config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_ID_PON]);

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

    rc = rc ? rc : drv_bbh_tx_configuration_set(BBH_TX_ID_PON, &config);
    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_ID_PON] > config.dma_cfg->descsize) ? config.dma_cfg->descsize : g_max_otf_reads[BBH_TX_ID_PON];
    rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(BBH_TX_ID_PON, max_on_the_fly_reads);
    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_ID_PON] > config.sdma_cfg->descsize) ? config.sdma_cfg->descsize : g_max_otf_reads[BBH_TX_ID_PON];
    rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(BBH_TX_ID_PON, max_on_the_fly_reads);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(BBH_TX_ID_PON, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize wantype in bbh_tx driver");

    return rc;
}

static int dma_sdma_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t dma_id, bbh_id, max_read_on_the_fly;
    uint32_t sdma_to_bbh_rx, dma_to_bbh_tx, sdma_to_bbh_tx;

    for (dma_id = DMA_ID_FIRST; dma_id < DMA_NUM; dma_id++)
    {
        max_read_on_the_fly = IS_SDMA(dma_id) ? SDMA_MAX_READ_ON_THE_FLY : DMA_MAX_READ_ON_THE_FLY;
        rc = rc ? rc : ag_drv_dma_config_max_otf_set(dma_id, max_read_on_the_fly);

        for (bbh_id = BBH_ID_FIRST; bbh_id < BBH_ID_NUM; bbh_id++)
        {
            if (IS_SDMA(dma_id))
            {
                sdma_to_bbh_rx = g_sdma_to_bbh_rx_x[dma_id - SDMA0_ID][bbh_id];
                if (sdma_to_bbh_rx <= BBH_ID_LAST)
                {
                    rc = rc ? rc : ag_drv_dma_config_num_of_writes_set(dma_id, bbh_id, g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[sdma_to_bbh_rx].sdma_chunks);
                }
            }

            if (bbh_id < BBH_TX_BLOCK_COUNT)
            {
                if (IS_DMA(dma_id))
                {
                    dma_to_bbh_tx = g_dma_to_bbh_tx_x[dma_id][bbh_id];
                    if (dma_to_bbh_tx <= BBH_TX_ID_LAST)
                    {
                        rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, bbh_id, g_bbh_tx_dma_profile->bbh_tx_dma_cfg[dma_to_bbh_tx].descsize);
                    }
                }
                else
                {
                    sdma_to_bbh_tx = g_sdma_to_bbh_tx_x[dma_id - SDMA0_ID][bbh_id];
                    if (sdma_to_bbh_tx <= BBH_TX_ID_LAST)
                    {
                        rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, bbh_id, g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[sdma_to_bbh_tx].descsize);
                    }
                }
            }

            rc = rc ? rc : ag_drv_dma_config_u_thresh_set(dma_id, bbh_id, g_dma_urgent_threshold[dma_id][bbh_id].into_urgent_threshold,
                g_dma_urgent_threshold[dma_id][bbh_id].out_of_urgent_threshold);
            rc = rc ? rc : ag_drv_dma_config_pri_set(dma_id, bbh_id, g_dma_strict_priority[dma_id][bbh_id].rx_side,
                g_dma_strict_priority[dma_id][bbh_id].tx_side);
            rc = rc ? rc : ag_drv_dma_config_weight_set(dma_id, bbh_id, g_dma_rr_weight[dma_id][bbh_id].rx_side, g_dma_rr_weight[dma_id][bbh_id].tx_side);
            rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, bbh_id, g_dma_bb_source[dma_id][bbh_id].rx_side, g_dma_bb_source[dma_id][bbh_id].tx_side);

            if (rc)
                break;
        }
    }

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize dma_sdma driver\n");

    return rc;
}

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

static int runner_init(int is_basic)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t ubus_slave_idx, quad_idx, core_index;
    runner_common_init_cfg_t common_cfg = {};

    drv_rnr_cores_addr_init();
    drv_rnr_mem_init();
    drv_qm_update_queue_tables();
    drv_rnr_load_microcode();
    drv_rnr_load_prediction();

    /* Disable dma old flow control
    DMA will not check read FIFO occupancy when issuing READ requests,
    relying instead on DMA backpressure mechanism vs read dispatcher block */
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
         ag_drv_rnr_regs_cfg_gen_cfg_set(core_index, 1, 0);

    /* scheduler configuration */
    drv_rnr_set_sch_cfg();
#if 0
    /* image 0, core 0 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_0_runner_image), DRV_RNR_4SP_12RR);
    /* image 1, core 3 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_1_runner_image), DRV_RNR_8SP_8RR);
    /* image 2, core 2 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_2_runner_image), DRV_RNR_2SP_14RR);
    /* image 3, core 1 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_3_runner_image), DRV_RNR_4SP_12RR);
    /* image 4, core 4 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_4_runner_image), DRV_RNR_16RR);
    /* image 5, core 5 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_5_runner_image), DRV_RNR_8SP_8RR);
#endif
    /* image 0, core 0 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_0_runner_image), DRV_RNR_4SP_12RR);
    /* image 1, core 3 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_1_runner_image), DRV_RNR_16RR);
    /* image 2, core 2 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_2_runner_image), DRV_RNR_4SP_12RR);
    /* image 3, core 1 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_3_runner_image), DRV_RNR_4SP_12RR);
    /* image 4, core 4 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_4_runner_image), DRV_RNR_8SP_8RR);
    /* image 5, core 5 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_5_runner_image), DRV_RNR_16RR);

    common_cfg.is_basic = is_basic;
    common_cfg.hnsize0 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[0].hnsize0;
    common_cfg.hnsize1 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[1].hnsize1;
    /* NOTE! because of limitation of RCQ_CORE_REGS_RCQ_CFG->Global_CTRL->
     * MICRO_SEC_VAL field is 10-bit only, we purposely configure rnr_freq
     * as half of the speed. */
    common_cfg.rnr_freq = RNR_FREQ_IN_MHZ / 2;
    common_cfg.parser_has_prop_tag = 0;
    common_cfg.psram_dma_base_phys_addr = xrdp_virt2phys(&RU_BLK(PSRAM), 0) + RU_REG_OFFSET(PSRAM, MEMORY_DATA);
    rc = data_path_runner_common_init(&common_cfg, p_dpi_cfg);

    if (rc)
        return rc;

    for (quad_idx = 0; quad_idx < NUM_OF_RNR_QUAD; quad_idx++)
    {
       drv_rnr_quad_profiling_quad_init(quad_idx);

        /* change dynamic clock threshold in each quad */
        rc = rc ? rc : ag_drv_rnr_quad_general_config_dma_arb_cfg_set(quad_idx, 0, 0, 0, RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD);

        /* extend PSRAM slave tokens to 8 */
        for (ubus_slave_idx = 16; ubus_slave_idx < 20; ubus_slave_idx++)
        {
            rc = rc ? rc : ag_drv_rnr_quad_ext_flowctrl_config_token_val_set(quad_idx, ubus_slave_idx, 8);
        }

        if (rc)
            break;
    }

    return rc;
}

static int dispatcher_reorder_init(void)
{
    dsptchr_config cfg = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t core_index, i;
    dsptchr_cngs_params ingress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_INGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};
    dsptchr_cngs_params egress_congs_init = {
            .frst_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .scnd_lvl = DSPTCHR_CONG_PARAM_EGRESS_NORMAL,
            .hyst_thrs = DSPTCHR_CONG_PARAM_HYST};

    /* reset dispatcher credit for all queues */
    for (i = 0; i < DSPTCHR_VIRTUAL_QUEUE_NUM; ++i)
        rc = rc ? rc : ag_drv_dsptchr_credit_cnt_set(i, 0);

    /* normal VIQs for bbh-rx LAN0 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_0, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX0_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx LAN1 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_1, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX1_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx LAN2 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_2, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX2_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx PON */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_PON, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_PON_RX_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx AE10 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_10G, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_AE10_RX_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx AE2P5 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_2P5, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_AE2P5_RX_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx DSL */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_DSL, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_DSL_RX_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* All normal VIQs for BBH_RX should be added before exclusive VIQ, because the dispatcher_runner_group setting assume normal
     * VIQs for BBH_RX are grouped contiguously.
     */

    /* exclusive VIQs for bbh-rx PON */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_PON, dsptchr_viq_bbh_target_addr_excl,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_PON_RX_EXCL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* exclusive VIQs for bbh-rx AE10 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_10G, dsptchr_viq_bbh_target_addr_excl,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_AE10_RX_EXCL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* exclusive VIQs for bbh-rx AE2P5 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_2P5, dsptchr_viq_bbh_target_addr_excl,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_AE2P5_RX_EXCL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* VIQ for CPU_TX egress */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_2_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_2_IMAGE_2_CPU_TX_0_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_EGRESS, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for CPU_TX forward */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_2_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_2_IMAGE_2_CPU_TX_1_THREAD_NUMBER << 12), dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_FORWARD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for flush US */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        (IMAGE_3_US_TM_FLUSH_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_FLUSH_THREAD_NUMBER << 12), dsptchr_viq_dest_reor, dsptchr_viq_delayed,
        DISP_REOR_VIQ_US_TM_FLUSH, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for flush DS */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(ds_tm_runner_image),
        (IMAGE_0_DS_TM_FLUSH_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_0_DS_TM_FLUSH_THREAD_NUMBER << 12), dsptchr_viq_dest_reor, dsptchr_viq_delayed,
        DISP_REOR_VIQ_DS_TM_FLUSH, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for TX Mirroring - Initialized for US */
    /* FIXME!! see if we want to do TX mirror for other WAN.. right now set it to 2P5 only */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        ((IMAGE_3_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_WAN_AE2P5_THREAD_NUMBER << 12)), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for CPU_RX_copy */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_rx_runner_image),
        (IMAGE_1_CPU_RX_COPY_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_1_IMAGE_1_CPU_RX_COPY_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_RX_COPY, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for WAN TX DDR READ DDR prefetch */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        (IMAGE_3_WAN_TX_DDR_READ_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_WAN_TX_DDR_READ_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_WAN_TX_DDR_READ, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for WAN TX PSRAM WRITE DDR prefetch */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        (IMAGE_3_WAN_TX_PSRAM_WRITE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_WAN_TX_PSRAM_WRITE_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_WAN_TX_PSRAM_WRITE, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_RX_COMPLETE_0 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        (IMAGE_5_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_5_PROCESSING_DHD_RX_COMPLETE_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_0, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_RX_COMPLETE_1 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        ((IMAGE_5_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 16) >> 3) | (IMAGE_5_PROCESSING_DHD_RX_COMPLETE_1_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_1, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_RX_COMPLETE_2 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        ((IMAGE_5_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 32) >> 3) | (IMAGE_5_PROCESSING_DHD_RX_COMPLETE_2_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_2, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* Common VIQ for DHD Mirroring */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_tx_post_runner_image),
	    (IMAGE_4_DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_DHD_TX_POST_0_THREAD_NUMBER << 12),
		dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_MIRRORING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_0 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        (IMAGE_5_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_5_PROCESSING_DHD_TX_COMPLETE_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_0, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_1 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        ((IMAGE_5_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 16) >> 3) | (IMAGE_5_PROCESSING_DHD_TX_COMPLETE_1_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_1, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_2 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        ((IMAGE_5_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 32) >> 3) | (IMAGE_5_PROCESSING_DHD_TX_COMPLETE_2_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_2, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    if (p_dpi_cfg->number_of_service_queues)
    {
        /* VIQ for SERVICE QUEUES */
        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(service_queues_runner_image),
            (IMAGE_2_SERVICE_QUEUES_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_2_IMAGE_2_SERVICE_QUEUES_TX_THREAD_NUMBER << 12),
            dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SERVICE_QUEUES, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
            DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(service_queues_runner_image),
            (IMAGE_2_SERVICE_QUEUES_FLUSH_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_2_IMAGE_2_SERVICE_QUEUES_FLUSH_THREAD_NUMBER << 12),
            dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SERVICE_QUEUES_FLUSH, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
            DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
    }

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* VIQ for SPDSVC */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(spdsvc_gen_runner_image),
        (IMAGE_1_SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_1_IMAGE_1_SPDSVC_GEN_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SPDSVC, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif

    /* VIQ for COMMON_REPROCESSING (currently in use for TCP/UDP Speed test only) */
    /* VIQ destination is dispatcher */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_engine_runner_image),
        (IMAGE_1_COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_1_IMAGE_1_COMMON_REPROCESSING_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_COMMON_REPROCESSING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#ifdef EPON
    /* VIQ for epon tm  */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        (IMAGE_3_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_WAN_PON_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_non_delayed, DISP_REOR_VIQ_EPON_TM, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif

    /* configure all rnr groups */
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        /* setting group 0 - processing */
        if (IS_PROCESSING_RUNNER_IMAGE(core_index))
        {
            /* base address should stay 0 - packet buffer placed manually to 8*sizeof(PACKET_BUFFER_STRUCT) */
            drv_dis_reor_rnr_group_init(&cfg, 0, core_index, 0xFF00, offsetof(PACKET_BUFFER_STRUCT, pd) >> 3,
                                        sizeof(PACKET_BUFFER_STRUCT) >> 3);
        }

        /* setting group 1 - wan direct */
        if (rdp_core_to_image_map[core_index] == direct_flow_runner_image)
        {
            drv_dis_reor_rnr_group_init(&cfg, 1, core_index, (1<< IMAGE_3_US_TM_DIRECT_FLOW_THREAD_NUMBER), (IMAGE_3_DIRECT_FLOW_PD_TABLE_ADDRESS >> 3), 0);
        }
    }

    /* mapping viq to rnr group */
    cfg.rnr_grp_num = 2;
    cfg.dsptchr_rnr_group_list[0].queues_mask = ((1 << BBH_ID_NUM) - 1) | /* all bbh viq except wan-bbh exclusive viq */
        (1 << DISP_REOR_VIQ_CPU_TX_FORWARD);

    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_COMMON_REPROCESSING);

    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_0) | (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_1) | (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_2);
    cfg.dsptchr_rnr_group_list[1].queues_mask = (1 << DISP_REOR_VIQ_BBH_PON_RX_EXCL);
    cfg.dsptchr_rnr_group_list[1].queues_mask |= (1 << DISP_REOR_VIQ_BBH_AE10_RX_EXCL) | (1 << DISP_REOR_VIQ_BBH_AE2P5_RX_EXCL);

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
    cfg.glbl_egress_congs_init.frst_lvl = DSPTCHR_CONG_PARAM_EGRESS_GLOBAL - NUM_OF_PROCESSING_TASKS;
    cfg.glbl_egress_congs_init.scnd_lvl = DSPTCHR_CONG_PARAM_EGRESS_GLOBAL;
    cfg.glbl_egress_congs_init.hyst_thrs = DSPTCHR_CONG_PARAM_HYST;

    /* enable active viqs */
    cfg.queue_en_vec =  bbh_rx_get_viq_en();

    /* set strict task priority mode in dispatcher */
    cfg.lb_cfg_mode = 1;
    cfg.lb_cfg_sp_thrshld = 2;

    rc = drv_dis_reor_queues_init();
    rc = rc ? rc : drv_dis_reor_tasks_to_rg_init();
    rc = rc ? rc : drv_dis_reor_free_linked_list_init();
    rc = rc ? rc : drv_dis_reor_cfg(&cfg);

    return rc;
}

static int natc_init(void)
{
    int rc = BDMF_ERR_OK;
    int tbl_idx;
    uint32_t natc_tbls_avail_mem;
    void *tbl_start_addr;
    natc_config_t cfg;
    natc_table_cfg_t tbl_cfg;
    natc_ddr_cfg_natc_ddr_size ddr_size; /* Filled and returned from ddr_size database */
    uint32_t tbl_en_mask = data_path_init_natc_tbl_en_mask_get();
    /* natc_ddr_cfg_total_len struct = tbl7 ... tbl0 */
    natc_ddr_cfg_total_len total_len =
                                    {.total_len_tbl0 = total_len_144B,
                                     .total_len_tbl1 = total_len_144B,
                                     .total_len_tbl2 = total_len_144B,
                                     .total_len_tbl3 = total_len_80B,
                                     .total_len_tbl4 = total_len_def,
                                     .total_len_tbl5 = total_len_def,
                                     .total_len_tbl6 = total_len_def,
                                     .total_len_tbl7 = total_len_def};

    drv_natc_basic_cfg_init(NATC_0, &cfg, tbl_en_mask);

    /* Memory for DHD-Offload Backup Queues comes from Runner-Tables-Memory */
    natc_tbls_avail_mem = p_dpi_cfg->rnr_tables_mem_size - RDD_DHD_BACKUP_QUEUE_MEM_SIZE;
    if (drv_natc_tbl_database_get_tbl_size(&ddr_size, &total_len, cfg.tbl_en_mask, natc_tbls_avail_mem))
    {
        return BDMF_ERR_NOMEM;
    }

    /* Assign the start address for the first table */
    tbl_start_addr = p_dpi_cfg->rdp_ddr_rnr_tables_base_virt;

    for (tbl_idx = 0; tbl_idx < natc_tbls_num; tbl_idx++)
    {
        /* Setup default configuration */
        tbl_cfg.key_len = key_len_16B;
#if defined(USE_NATC_VAR_CONTEXT_LEN)
        tbl_cfg.var_cntx = 1;
#else
        tbl_cfg.var_cntx = 0;
#endif
        tbl_cfg.non_cacheable = 0;
        tbl_cfg.mask = NATC_16BYTE_KEY_MASK;
        tbl_cfg.tbl_size = _natc_tbl_ddr_size_enum(tbl_idx, &ddr_size);
        tbl_cfg.bins = NATC_DEFAULT_BIN_SIZE;
        tbl_cfg.total_entry_len = _natc_tbl_entry_size_enum(tbl_idx, &total_len);
        tbl_cfg.tbl_base_addr = tbl_start_addr;

        /* Table specific exceptions */
        switch (tbl_idx)
        {
            case NATC_TBL_IDX_DS:
            case NATC_TBL_IDX_US:
                break;

            case NATC_TBL_IDX_MCAST:
                tbl_cfg.mask = NATC_16BYTE_KEY_MASK_FOR_MCAST;
                break;

            case NATC_TBL_IDX_MCAST_WHITELIST:
                /* not used */
                break;

            default:
                /* Error */
                BDMF_TRACE_ERR("Invalid NATC table %d\n",tbl_idx);
                return BDMF_ERR_INTERNAL;
                break;
        }
        /* Build the table configuration */
        drv_natc_init_build_table_cfg(&cfg, tbl_idx, &tbl_cfg, p_dpi_cfg);
        /* Update table start address for next table */
        tbl_start_addr = (uint8_t*)tbl_start_addr + cfg.tbl_cfg[tbl_idx].key_tbl_size + cfg.tbl_cfg[tbl_idx].res_tbl_size;

        bdmf_trace("Flow table[%d]:\t\tkey(size@phy_addr) = %d@0x%px, res(size@phy_addr) = %d@0x%px\n",
                   tbl_idx, cfg.tbl_cfg[tbl_idx].key_tbl_size,
                   (void *)cfg.tbl_cfg[tbl_idx].phy_addr.key,
                   cfg.tbl_cfg[tbl_idx].res_tbl_size,
                   (void *)cfg.tbl_cfg[tbl_idx].phy_addr.res);
    }

    /* marks end of NATC memory */
    natc_mem_end_addr = tbl_start_addr;
    natc_mem_available_size = p_dpi_cfg->rnr_tables_mem_size - (int)(natc_mem_end_addr - p_dpi_cfg->rdp_ddr_rnr_tables_base_virt);

    bdmf_trace("%s:%d:natc_mem_available_size = %d\n", __func__, __LINE__, natc_mem_available_size);
    if (natc_mem_available_size < 0)
        return BDMF_ERR_NOMEM;

    /* DHD backup fifo starting addr is (natc_mem_end_addr + 0x1000) & !0xfff
     * so there are some padding used in between NATC table and that table */
    p_dpi_cfg->rnr_tables_mem_used = (int32_t)((((uintptr_t)natc_mem_end_addr + 0x1000) & ~0xfff) - (uintptr_t)p_dpi_cfg->rdp_ddr_rnr_tables_base_virt);
    if (natc_mem_available_size > RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT)
        p_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT;
    else
        p_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE;

    rc = rc ? rc : ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_0_set(NATC_0, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_1_set(NATC_0, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_natc_ddr_size_set(NATC_0, &ddr_size);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_total_len_set(NATC_0, &total_len);
    rc = rc ? rc : ag_drv_natc_key_mask_tbl_key_mask_set(NATC_TBL_IDX_DS, NATC_16BYTE_KEY_MASK);
    rc = rc ? rc : ag_drv_natc_key_mask_tbl_key_mask_set(NATC_TBL_IDX_US, NATC_16BYTE_KEY_MASK);
    rc = rc ? rc : ag_drv_natc_key_mask_tbl_key_mask_set(NATC_TBL_IDX_MCAST, NATC_16BYTE_KEY_MASK_FOR_MCAST);

    return (rc ? rc : drv_natc_init(NATC_0, &cfg));
}

static int qm_wantype_init(int wantype, rdpa_speed_type speed)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t idx = 0;
    qm_q_context queue_cfg = {};

    /* 1G EPON FEC setting init */
    if (wantype == MAC_TYPE_EPON)
    {
        /* setting up the EPON 2nd stage queues */
        queue_cfg.wred_profile = 0; /* WRED profile irrelevant in case queue has exclusive_priority */
        queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* Copy decision profile */
        queue_cfg.fpm_ug = FPM_US_UG;      /* FPM UG */
        queue_cfg.ddr_copy_disable = 0;    /* TRUE=never copy to DDR */
        /* this group on EPON queues have to force copy_to_ddr and disable
         * aggregation. */
        queue_cfg.copy_to_ddr = 1;         /* TRUE=Force copy to DDR */
        queue_cfg.aggregation_disable = 1; /* TRUE=Disable aggregation */
        queue_cfg.exclusive_priority = 1;  /* TRUE=exclusive priority for 2nd stage epon queues */
        queue_cfg.q_802_1ae = 0;           /* TRUE=802.1AE */
        queue_cfg.sci = 0;                 /* TRUE=SCI */
        queue_cfg.fec_enable = 0;          /* TRUE=enable FEC */
        queue_cfg.res_profile = 0;         /* Profile=0 : no minimum buffer reservation */
        for (idx = drv_qm_get_us_epon_start(); !rc && idx <= drv_qm_get_us_epon_end(); idx++)
        {
            rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
            rc = rc ? rc : drv_qm_queue_enable(idx);
        }
    }

    rc = rc ? rc : drv_qm_dbr_counters_init(wantype, speed);

    return rc;
}

static int qm_adjust_reservation(void)
{
    uint32_t idx = 0;
    bdmf_error_t rc = BDMF_ERR_OK;
    qm_q_context queue_cfg = {};
    qm_rnr_group_cfg rnr_group_cfg = {};

    if (drv_qm_get_us_epon_start() == QM_ILLEGAL_QUEUE)
        return rc;

    /* change the existing EPON queue configuration to match with default US
     * queue configuraiton */
    queue_cfg.wred_profile = 1;        /* WRED profile */
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* Copy decision profile */
    queue_cfg.fpm_ug = FPM_US_UG;      /* FPM UG */
    queue_cfg.ddr_copy_disable = 0;    /* TRUE=never copy to DDR */
    /* set disable copy_to_ddr and enable aggregation by default.  At the queue
     * allocation time, it will be adjusted based on wan_type. */
    queue_cfg.copy_to_ddr = 0;         /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = 0; /* TRUE=Disable aggregation */
    queue_cfg.exclusive_priority = 0;  /* TRUE=exclusive priority */
    queue_cfg.q_802_1ae = 0;           /* TRUE=802.1AE */
    queue_cfg.sci = 0;                 /* TRUE=SCI */
    queue_cfg.fec_enable = 0;          /* TRUE=enable FEC */
    queue_cfg.res_profile = 0;         /* Profile=0 : no minimum buffer reservation */

    /* Initialize US queues */
    for (idx = drv_qm_get_us_epon_start(); idx <= drv_qm_get_us_epon_end(); idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
    }

    rc = rc ? rc : drv_qm_merge_us_epon_queue_reservation();
    if (rc == BDMF_ERR_OK)
    {
        p_dpi_cfg->number_of_us_queues += QM_QUEUE_DYNAMIC_EPON;
    }

    /* update QM Runner Group CFG for group#1 */
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_get(qm_rnr_group_1, &rnr_group_cfg);
    rnr_group_cfg.end_queue = drv_qm_get_us_end();
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_1, &rnr_group_cfg);

#ifdef EPON
    /* disable QM Runner Group CFG for group#2 */
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_get(qm_rnr_group_2, &rnr_group_cfg);
    rnr_group_cfg.rnr_enable = 0;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_2, &rnr_group_cfg);
#endif
    return rc;
}

static int dqm_init(void)
{
    bdmf_error_t rc;
    bdmf_phys_addr_t fpm_base_phys_addr;
    uint32_t addr_hi, addr_lo, buf_size;

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);
    buf_size = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_ID_FIRST].bufsize;

    rc = ag_drv_dqm_fpm_addr_set(xrdp_virt2phys(&RU_BLK(FPM), 0) + RU_REG_OFFSET(FPM, POOL1_ALLOC_DEALLOC));
    rc = rc ? rc : ag_drv_dqm_buf_base_set((addr_hi << 24) | (addr_lo >> 8));
    rc = rc ? rc : ag_drv_dqm_buf_size_set(buf_size);

    return rc;
}

static int qm_init(void)
{
    uint32_t addr_hi, addr_lo;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc;
    qm_rnr_group_cfg rnr_group_cfg = {};
    qm_q_context queue_cfg = {};
    uint32_t idx = 0;
    qm_drop_counters_ctrl drop_ctrl = {};

    qm_init_cfg init_cfg =
    {
        .is_close_agg_disable = 1,     /* TRUE=close aggregation timers are disable */
        .is_counters_read_clear = 1,   /* TRUE=read-clear counter access mode */
        .is_drop_counters_enable = 1,  /* TRUE=drop counters enable. FALSE=max occupancy holder */
        .ddr_sop_offset = {RDD_DDR_SOP_OFFSET0, RDD_DDR_SOP_OFFSET1}      /* DDR SoP offsets profile0 - everything except multicast , profile1 - for multicast, */
    };

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);

    init_cfg.fpm_base = (addr_hi << 24) | (addr_lo >> 8); /* in 256B resolution */
    init_cfg.fpm_buf_size = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_ID_FIRST].bufsize;

    rc = drv_qm_init(&init_cfg);
    rc = rc ? rc : drv_qm_system_init(p_dpi_cfg);

    rc = rc ? rc : ag_drv_qm_qm_pd_cong_ctrl_set(DEF_QM_PD_CONGESTION_CONTROL_THRESHOLD);

    ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_LOW, QM_COPY_DEC_MAX_QUEUE_OCCUPANCY , 0);
    ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_HIGH, QM_COPY_DEC_MAX_QUEUE_OCCUPANCY , 1);

    /* Initializing DQM before any of QM's queues */
    rc = rc ? rc : dqm_init();

    /* setup 1 queue, if there is change in US QM Queue configuration, please
     * apply the same to the queue configuration in "qm_adjust_reservation"  */
    queue_cfg.wred_profile = 1;        /* WRED profile */
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* Copy decision profile */
    queue_cfg.fpm_ug = FPM_US_UG;      /* FPM UG */
    queue_cfg.ddr_copy_disable = 0;    /* TRUE=never copy to DDR */
    /* set disable copy_to_ddr and enable aggregation by default.  At the queue
     * allocation time, it will be adjusted based on wan_type. */
    queue_cfg.copy_to_ddr = 0;         /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = 0; /* TRUE=Disable aggregation */
    queue_cfg.exclusive_priority = 0;  /* TRUE=exclusive priority */
    queue_cfg.q_802_1ae = 0;           /* TRUE=802.1AE */
    queue_cfg.sci = 0;                 /* TRUE=SCI */
    queue_cfg.fec_enable = 0;          /* TRUE=enable FEC */
    queue_cfg.res_profile = 0;         /* Profile=0 : no minimum buffer reservation */

    /* Initialize US queues */
    for (idx = drv_qm_get_us_start(); idx <= drv_qm_get_us_end(); idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
    }

    /* Initialize DS queues */
    queue_cfg.fpm_ug = FPM_DS_UG;      /* FPM UG */
    /* set disable copy_to_ddr and enable aggregation by default. */
    queue_cfg.copy_to_ddr = 0;         /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = 0; /* TRUE=Disable aggregation */
    for (idx = drv_qm_get_ds_start(0); idx <= drv_qm_get_ds_end(0); idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
    }

    /* Initialize the Service queues */
    if (p_dpi_cfg->number_of_service_queues)
    {
        queue_cfg.copy_to_ddr = 0;                      /* TRUE=Force copy to DDR */
        queue_cfg.aggregation_disable = 0;              /* FALSE=Enable aggregation */
        for (idx = drv_qm_get_sq_start(); idx <= drv_qm_get_sq_end(); idx++)
        {
            rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
        }
    }

    queue_cfg.fpm_ug = FPM_ALL_PASS_UG;  /* FPM UG */
    queue_cfg.wred_profile = 0;
    queue_cfg.copy_to_ddr = 0;           /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = 1;   /* TRUE=Disable aggregation */
    for (idx = QM_QUEUE_MAX_DYNAMIC_QUANTITY; idx <= QM_QUEUE_LAST; idx++)
    {
        if ((idx == QM_QUEUE_CPU_RX)  || (idx == QM_QUEUE_CPU_RX_COPY_NORMAL) || (idx == QM_QUEUE_CPU_RX_COPY_EXCLUSIVE))
            continue;
        if ((idx == QM_QUEUE_DHD_TX_POST_0)  || (idx == QM_QUEUE_DHD_TX_POST_1)  || (idx == QM_QUEUE_DHD_TX_POST_2))
            continue;
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
        if (idx == QM_QUEUE_PKTGEN_REPROCESSING)
            continue;
#endif
        if (idx == QM_QUEUE_DROP_PACKET)
            continue;
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
        rc = rc ? rc : drv_qm_queue_enable(idx);
    }

    /* configure params for DHD_TX_POST queue - DHD CPU queues are standard and configured above*/
    queue_cfg.copy_to_ddr = 1;
    queue_cfg.fpm_ug = FPM_WLAN_UG;
    queue_cfg.exclusive_priority = 1;

    for (idx = 0; idx < 3; idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_DHD_TX_POST_0 + idx, &queue_cfg);
        rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_DHD_TX_POST_0 + idx);
    }

    queue_cfg.fpm_ug = FPM_ALL_PASS_UG;       /* FPM UG */
    queue_cfg.copy_to_ddr = 0;           /* TRUE=Force copy to DDR */
    queue_cfg.ddr_copy_disable = 0;
    /* -------------------------------- */

    /* configure WRED profile for CPU_RX queue */
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 1;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX);

    queue_cfg.exclusive_priority = 0;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
    queue_cfg.ddr_copy_disable = 1;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_NORMAL, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_NORMAL);

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.ddr_copy_disable = 0;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_EXCLUSIVE, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_EXCLUSIVE);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    queue_cfg.fpm_ug = FPM_ALL_PASS_UG; /* Unlimited FPM UG, as we assume that pktgen tasks won't work in parallel with
                                           other tasks */
    queue_cfg.copy_to_ddr = 1;
    queue_cfg.aggregation_disable = 1;
    queue_cfg.wred_profile = 0; /* WRED profile irrelevant in case queue has exclusive_priority */
    queue_cfg.exclusive_priority = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_PKTGEN_REPROCESSING, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_PKTGEN_REPROCESSING);
    queue_cfg.exclusive_priority = 0;
#endif

    /* ds group 0 */
    rnr_group_cfg.start_queue = drv_qm_get_ds_start(0);
    rnr_group_cfg.end_queue = drv_qm_get_ds_end(0);
    rnr_group_cfg.pd_fifo_base = (IMAGE_0_DS_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_0_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(ds_tm_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_0_DS_TM_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_0, &rnr_group_cfg);

    /* us - group 1 (update fifo task) */
    rnr_group_cfg.start_queue = drv_qm_get_us_start();
    rnr_group_cfg.end_queue = drv_qm_get_us_end();
    rnr_group_cfg.pd_fifo_base = (IMAGE_3_US_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_3_US_TM_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_3_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_1, &rnr_group_cfg);

#ifdef EPON
    /* us - group 2 (epon update fifo task) */
    rnr_group_cfg.start_queue =  drv_qm_get_us_epon_start();
    rnr_group_cfg.end_queue =  drv_qm_get_us_epon_end();
    rnr_group_cfg.pd_fifo_base = (IMAGE_3_US_TM_PD_FIFO_TABLE_ADDRESS >> 3) +  drv_qm_get_us_epon_start() * 2 * 2;
    rnr_group_cfg.rnr_task = IMAGE_3_US_TM_EPON_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_3_EPON_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_2, &rnr_group_cfg);
#endif

    /* cpu - group 3 (cpu_rx fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX; /* single queue for CPU RX */
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_1_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_1_IMAGE_1_CPU_RX_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_1_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_3, &rnr_group_cfg);

    /* cpu - group 6 (cpu_rx_copy fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX_COPY_NORMAL; /* 2 queues for CPU RX COPY*/
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX_COPY_EXCLUSIVE;
    rnr_group_cfg.pd_fifo_base = (IMAGE_1_CPU_RX_COPY_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_1_IMAGE_1_CPU_RX_COPY_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_1_CPU_RX_COPY_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_6, &rnr_group_cfg);

    /* dhd tx post - group 7 (dhd tx post and cpu tx post fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_DHD_TX_POST_0; /* DHD CPU and TX group */
    rnr_group_cfg.end_queue = QM_QUEUE_DHD_TX_POST_2;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_DHD_TX_POST_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_DHD_TX_POST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(dhd_tx_post_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_7, &rnr_group_cfg);

    /* Recycle buffers transmitted from ABS address and discarded by QM.
     * For now this feature is only supported for speed service and AQM. It will need
     * to be re-evaluated when CPU TX from ABS address is implemented
     */
    rnr_group_cfg.start_queue = QM_QUEUE_TX_ABS_RECYCLE;

    rnr_group_cfg.end_queue = QM_QUEUE_PKTGEN_REPROCESSING;
    rnr_group_cfg.pd_fifo_base = (IMAGE_1_COMMON_REPROCESSING_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_1_IMAGE_1_COMMON_REPROCESSING_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_1_COMMON_REPROCESSING_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(common_reprocessing_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_9, &rnr_group_cfg);

    /* Provision QM to re-queue discarded ABS PDs to QM_QUEUE_TX_ABS_RECYCLE queue */
    rc = rc ? rc : ag_drv_qm_global_cfg_abs_drop_queue_set(QM_QUEUE_TX_ABS_RECYCLE, 1);

    /* service queues */
    if (p_dpi_cfg->number_of_service_queues)
    {
        rnr_group_cfg.start_queue = drv_qm_get_sq_start();
        rnr_group_cfg.end_queue = drv_qm_get_sq_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_2_SERVICE_QUEUES_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_base = (IMAGE_2_SERVICE_QUEUES_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(service_queues_runner_image);
        rnr_group_cfg.rnr_task = IMAGE_2_IMAGE_2_SERVICE_QUEUES_UPDATE_FIFO_THREAD_NUMBER;
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_10, &rnr_group_cfg);
    }

    /* Cancel drop qm counters accumulation in HW */
    /* counters accumulation is done in SW */
    rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_get(&drop_ctrl);
    drop_ctrl.read_clear_bytes = 1;
    drop_ctrl.read_clear_pkts = 1;
    rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_set(&drop_ctrl);

    return rc;
}



static int unimac_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t idx;
    uint16_t max_pkt_size;
    uint16_t rxfifo_congestion_threshold;

    for (idx = 0; idx < NUM_OF_UNIMAC; idx++)
    {
        rc = rc ? rc : ag_drv_unimac_misc_unimac_top_unimac_misc_unimac_ext_cfg1_get(idx, &max_pkt_size, &rxfifo_congestion_threshold);
        rc = rc ? rc : ag_drv_unimac_misc_unimac_top_unimac_misc_unimac_ext_cfg1_set(idx, p_dpi_cfg->max_pkt_size, rxfifo_congestion_threshold);
        rc = rc ? rc : ag_drv_unimac_rdp_rx_max_pkt_size_set(idx, p_dpi_cfg->max_pkt_size);
        rc = rc ? rc : ag_drv_unimac_rdp_frm_len_set(idx, p_dpi_cfg->max_pkt_size);
    }

    return rc;
}

static int xlif_init(rdpa_emac wan_emac, int enable)
{
    // Channel 0 is AE10
    // Channel 1 is AE2p5
    int disable = !enable;

    if (rdpa_emac_to_bb_id_rx[wan_emac] == BB_ID_RX_10G)
    {
        ag_drv_xlif_tx_if_if_enable_set(0, disable,  disable);
        ag_drv_xlif_tx_if_urun_port_enable_set(0, 0);
        ag_drv_xlif_tx_if_tx_threshold_set(0, 0x0C);
        ag_drv_xlif_rx_if_if_dis_set(0, disable);   // Channel 0 disabled?
    }
    else if (rdpa_emac_to_bb_id_rx[wan_emac] == BB_ID_RX_2P5)
    {
        ag_drv_xlif_tx_if_if_enable_set(1, disable, disable);
        ag_drv_xlif_tx_if_urun_port_enable_set(1, 0);
        ag_drv_xlif_tx_if_tx_threshold_set(1, 0x0C);
        ag_drv_xlif_rx_if_if_dis_set(1, disable);  // Channel 1 !disabled
    }

    // Channel 2 & 3 are not connected in 63158
    ag_drv_xlif_rx_if_if_dis_set(2, 1);  // Channel 2 disabled
    ag_drv_xlif_rx_if_if_dis_set(3, 1);  // Channel 3 disabled

    return BDMF_ERR_OK;
}


static void rdp_block_enable(void)
{
#if defined(CONFIG_BRCM_QEMU)
    unimac_rdp_cmd cmd;
    uint8_t idx;
#endif
    qm_enable_ctrl qm_enable = {
        .fpm_prefetch_enable = 1,
        .reorder_credit_enable = 1,
        .dqm_pop_enable = 1,
        .rmt_fixed_arb_enable = 1,
        .dqm_push_fixed_arb_enable = 1
    };

    dsptchr_reorder_cfg_dsptchr_reordr_cfg reorder = {1, 0, 1, 0, 1};

    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_boolean rdy = 0;
    bdmf_boolean bsy = 0;
    uint16_t init_offset = 0;
    uint16_t base_addr = 0;

    while ((rc == BDMF_ERR_OK) && (rdy == 0))
    {
        rc = ag_drv_sbpm_regs_init_free_list_get(&base_addr, &init_offset, &bsy, &rdy);
        xrdp_usleep(FPM_POLL_SLEEP_TIME);
    }

#if defined(CONFIG_BRCM_QEMU)
    for (idx = 0; idx < UNIMAC_ID_NUM; idx++)
    {
        rc = rc ? rc : ag_drv_unimac_rdp_cmd_get(idx, &cmd);
        cmd.rx_ena = 1;
        cmd.tx_ena = 1;
        cmd.cntl_frm_ena = 1;
        cmd.runt_filter_dis = 1;
        rc = rc ? rc : ag_drv_unimac_rdp_cmd_set(idx, &cmd);
    }
#endif

    /* enable DISP_REOR */
    rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_set(&reorder);

    /* enable QM */
    rc = rc ? rc : ag_drv_qm_enable_ctrl_set(&qm_enable);
    rc = rc ? rc : ag_drv_ubus_mstr_en_set(0, 1);

    /* enable TCAM */
    rc = rc ? rc : ag_drv_tcam_op_set(TCAM_CMD_INVALIDATE);

#if defined(BUFFER_CONGESTION_MGT)
    rc = rdd_buffer_congestion_mgt_init(FPM_DS_UG);
    rc = rc ? rc : rdd_buffer_congestion_mgt_init(FPM_US_UG);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to initialize buffer congestion management\n");
    }
#endif

    /* for US flush task, sets up the default queue vector */
    rc = rc ? rc : rdd_scheduling_flush_us_queue_vector_update((drv_qm_get_us_end() - drv_qm_get_us_start() + 8) / 8);

    if (rc)
        BDMF_TRACE_ERR("Failed to enable rdp blocks\n");
}

/* Note that wan_bbh is actually rdd_mac_type */
uint32_t data_path_init_fiber(int actual_wan_bbh, rdpa_speed_type speed)
{
    int wan_bbh = (actual_wan_bbh == MAC_TYPE_XEPON_AE) ? (MAC_TYPE_XEPON) : (actual_wan_bbh);
    int rc;

    /* RUNNER mactype init, */
    BUG_ON(wan_bbh == MAC_TYPE_EMAC);

    /* used for direct mode - XGPON ignore ploam CRC */
    rdd_mac_type_cfg(wan_bbh);

    /* BBH-RX mactype init */
    rc = bbh_rx_pon_init(wan_bbh);

    /* BBH-TX mactype init */
    rc = rc ? rc : bbh_tx_pon_init(wan_bbh);

    /* DISPATCHER mactype init */
    rc = rc ? rc : dispatcher_reorder_wantype_init(DISP_REOR_VIQ_BBH_PON_RX_NORMAL, DISP_REOR_VIQ_BBH_PON_RX_EXCL,
        INVALID_VIQ);

    /* QM mactype init */
    rc = rc ? rc : qm_wantype_init(wan_bbh, speed);

    /* configure bbh-tx fifo size */
    rc = rc ? rc : rdd_ag_us_tm_pon_bbh_tx_fifo_size_set(BBH_TX_GPON_PD_FIFO_SIZE_0_7);

    /* Enable ghost\dbr reporting */
    rdd_ghost_reporting_mac_type_init(actual_wan_bbh);

    if (wan_bbh != MAC_TYPE_EPON)
        rc = rc ? rc : qm_adjust_reservation();

    /* update the last QM queue before setting the timer */
    rdd_ghost_reporting_last_queue_init(drv_qm_get_us_end());
    rc = rc ? rc : rdd_scheduling_flush_us_queue_vector_update((drv_qm_get_us_end() - drv_qm_get_us_start() + 8) / 8);

    rc = rc ? rc : rdd_ghost_reporting_timer_set();

    if (wan_bbh == MAC_TYPE_EPON)
        rc = rc ? rc : rdd_tm_epon_cfg();

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize drivers for wantype %d", wan_bbh);
    return rc;
}

uint32_t data_path_init_gbe(rdpa_emac wan_emac)
{
    int rc = 0;

    /* configure bbh-tx fifo size */
    rc = rc ? rc : rdd_ag_us_tm_eth_bbh_tx_fifo_size_set(BBH_TX_DS_PD_FIFO_SIZE_0);

    xlif_init(wan_emac, 1);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize drivers for GBE, wan_emac %d", wan_emac);

    return rc;
}

uint32_t data_path_init_dsl(int wan_bbh)
{
    int rc;

    /* BBH-RX mactype init */
    rc = bbh_rx_dsl_init(wan_bbh);

    /* FIXME!! TODO!! if PD_FIFO#0-7 and PD_FIFO#8-15 have different sizes,
     * it will cause issue!!! */
    /* configure bbh-tx fifo size */
    rc = rc ? rc : rdd_ag_us_tm_dsl_bbh_tx_fifo_size_set(BBH_TX_DSL_PD_FIFO_SIZE_0_7);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize drivers for wantype %d", wan_bbh);

    return rc;
}

static int _data_path_init(dpi_params_t *dpi_params, int is_basic)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    p_dpi_cfg = dpi_params;

    BDMF_TRACE_INFO("INFO: %s#%d: Start.\n", __FUNCTION__, __LINE__);
    ubus_bridge_init();

    bbh_rx_profiles_init();
    bbh_tx_profiles_init();

    BDMF_TRACE_INFO("INFO: %s#%d: Driver init.\n", __FUNCTION__, __LINE__);

    rc = rc ? rc : fpm_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : qm_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    /* drv_cnpl_data_path_init should be before runner_init as runner_init uses counter dynamics offset */
    rc = rc ? rc : drv_cnpl_data_path_init(CNPL_POLICER_COLOR_AWARE_DISABLE, 0);
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : runner_init(is_basic);
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : sbpm_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : bbh_rx_init(BBH_ID_FIRST, BBH_ID_NUM, skip_bbh_rx_init_dsl_or_pon_check, NULL);
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : bbh_tx_lan_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : bbh_tx_wan_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : dma_sdma_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : dispatcher_reorder_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : natc_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : rdp_hash_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    rc = rc ? rc : unimac_init();
    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    xlif_init(rdpa_emac4, 0);
    xlif_init(rdpa_emac5, 0);

    BDMF_TRACE_INFO("%s  %d  %d\n", __FUNCTION__, __LINE__, rc);

    if (rc)
    {
        bdmf_trace("Error: %s#%d: rc = %d, End.\n", __FUNCTION__, __LINE__, rc);
        return rc;
    }

    BDMF_TRACE_INFO("INFO: %s#%d: Enable Accelerators.\n", __FUNCTION__, __LINE__);
    rdp_block_enable();
    BDMF_TRACE_INFO("INFO: %s#%d: End.\n", __FUNCTION__, __LINE__);

    return rc;
}

int data_path_init(dpi_params_t *dpi_params)
{
    return _data_path_init(dpi_params, 0);
}

int data_path_init_basic(dpi_params_t *dpi_params)
{
    int rc;

    /* Basic data path */
    rc = _data_path_init(dpi_params, 1);

    if (rc)
        bdmf_trace("%s failed, error %d\n", __FUNCTION__, rc);

    return rc;
}

