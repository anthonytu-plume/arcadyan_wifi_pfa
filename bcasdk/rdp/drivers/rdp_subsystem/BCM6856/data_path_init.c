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
#include "xrdp_drv_qm_ag.h"
#include "xrdp_drv_fpm_ag.h"
#include "rdp_common.h"
#include "rdp_drv_dma.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_dqm.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_tcam.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_hash.h"
#include "rdp_drv_bkpt.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_drv_ubus_mstr_ag.h"
#include "xrdp_drv_ubus_slv_ag.h"
#include "rdp_drv_qm.h"
#include "bdmf_data_types.h"
#include "rdd_scheduling.h"
#include "rdd_ghost_reporting.h"
#include "xrdp_drv_unimac_rdp_ag.h"
#include "xrdp_drv_unimac_misc_ag.h"
#include "rdd_ag_ds_tm.h"
#include "rdd_ag_us_tm.h"

#ifdef BUFFER_CONGESTION_MGT
#include "rdd_buffer_congestion_mgt.h"
#endif



extern bdmf_boolean rdpa_is_epon_ae_mode(void);
extern bdmf_boolean rdpa_is_bcm6836_chip(void);
dpi_params_t *p_dpi_cfg;

extern uint32_t total_length_bytes[];

FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;
bbh_rx_sdma_profile_t *g_bbh_rx_sdma_profile;
bbh_tx_dma_profile_t *g_bbh_tx_dma_profile;
bbh_tx_sdma_profile_t *g_bbh_tx_sdma_profile;
bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile;
pd_wkup_threshold_t g_lan_pd_wkup_threshold[LAN_QUEUE_PAIRS] = {[0 ... LAN_QUEUE_PAIRS-1]= {0,0} };
pd_fifo_size_t g_lan_pd_fifo_size[LAN_QUEUE_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1} };
queue_to_rnr_t g_lan_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0} };
pd_bytes_threshold_t g_lan_pd_bytes_threshold[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN} };
pd_bytes_threshold_t g_wan_pd_bytes_threshold_1g[1] = { {BBH_TX_FIFO_BYTES_THRESHOLD_WAN_1G, BBH_TX_FIFO_BYTES_THRESHOLD_WAN_1G} };
pd_bytes_threshold_t g_wan_pd_bytes_threshold_10g[1] = { {BBH_TX_FIFO_BYTES_THRESHOLD_WAN_10G, BBH_TX_FIFO_BYTES_THRESHOLD_WAN_10G} };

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

pd_fifo_size_t g_xgpon_pd_fifo_size[TX_QEUEU_PAIRS] = {
          {BBH_TX_XGPON_PD_FIFO_SIZE_0_7, BBH_TX_XGPON_PD_FIFO_SIZE_0_7}, {BBH_TX_XGPON_PD_FIFO_SIZE_0_7, BBH_TX_XGPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_XGPON_PD_FIFO_SIZE_0_7, BBH_TX_XGPON_PD_FIFO_SIZE_0_7}, {BBH_TX_XGPON_PD_FIFO_SIZE_0_7, BBH_TX_XGPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_XGPON_PD_FIFO_SIZE_8_15, BBH_TX_XGPON_PD_FIFO_SIZE_8_15}, {BBH_TX_XGPON_PD_FIFO_SIZE_8_15, BBH_TX_XGPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_XGPON_PD_FIFO_SIZE_8_15, BBH_TX_XGPON_PD_FIFO_SIZE_8_15}, {BBH_TX_XGPON_PD_FIFO_SIZE_8_15, BBH_TX_XGPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_XGPON_PD_FIFO_SIZE_16_23, BBH_TX_XGPON_PD_FIFO_SIZE_16_23}, {BBH_TX_XGPON_PD_FIFO_SIZE_16_23, BBH_TX_XGPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_XGPON_PD_FIFO_SIZE_16_23, BBH_TX_XGPON_PD_FIFO_SIZE_16_23}, {BBH_TX_XGPON_PD_FIFO_SIZE_16_23, BBH_TX_XGPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_XGPON_PD_FIFO_SIZE_24_31, BBH_TX_XGPON_PD_FIFO_SIZE_24_31}, {BBH_TX_XGPON_PD_FIFO_SIZE_24_31, BBH_TX_XGPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_XGPON_PD_FIFO_SIZE_24_31, BBH_TX_XGPON_PD_FIFO_SIZE_24_31}, {BBH_TX_XGPON_PD_FIFO_SIZE_24_31, BBH_TX_XGPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_XGPON_PD_FIFO_SIZE_32_39, BBH_TX_XGPON_PD_FIFO_SIZE_32_39}, {BBH_TX_XGPON_PD_FIFO_SIZE_32_39, BBH_TX_XGPON_PD_FIFO_SIZE_32_39},
          {BBH_TX_XGPON_PD_FIFO_SIZE_32_39, BBH_TX_XGPON_PD_FIFO_SIZE_32_39}, {BBH_TX_XGPON_PD_FIFO_SIZE_32_39, BBH_TX_XGPON_PD_FIFO_SIZE_32_39} };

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

pd_wkup_threshold_t g_xgpon_pd_wkup_threshold[TX_QEUEU_PAIRS] = {
          {BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1},
          {BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XGPON_PD_FIFO_SIZE_32_39 - 1} };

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

pd_fifo_size_t g_xepon_pd_fifo_size[TX_QEUEU_PAIRS] = {
          {BBH_TX_XEPON_PD_FIFO_SIZE_0_7, BBH_TX_XEPON_PD_FIFO_SIZE_0_7}, {BBH_TX_XEPON_PD_FIFO_SIZE_0_7, BBH_TX_XEPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_XEPON_PD_FIFO_SIZE_0_7, BBH_TX_XEPON_PD_FIFO_SIZE_0_7}, {BBH_TX_XEPON_PD_FIFO_SIZE_0_7, BBH_TX_XEPON_PD_FIFO_SIZE_0_7},
          {BBH_TX_XEPON_PD_FIFO_SIZE_8_15, BBH_TX_XEPON_PD_FIFO_SIZE_8_15}, {BBH_TX_XEPON_PD_FIFO_SIZE_8_15, BBH_TX_XEPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_XEPON_PD_FIFO_SIZE_8_15, BBH_TX_XEPON_PD_FIFO_SIZE_8_15}, {BBH_TX_XEPON_PD_FIFO_SIZE_8_15, BBH_TX_XEPON_PD_FIFO_SIZE_8_15},
          {BBH_TX_XEPON_PD_FIFO_SIZE_16_23, BBH_TX_XEPON_PD_FIFO_SIZE_16_23}, {BBH_TX_XEPON_PD_FIFO_SIZE_16_23, BBH_TX_XEPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_XEPON_PD_FIFO_SIZE_16_23, BBH_TX_XEPON_PD_FIFO_SIZE_16_23}, {BBH_TX_XEPON_PD_FIFO_SIZE_16_23, BBH_TX_XEPON_PD_FIFO_SIZE_16_23},
          {BBH_TX_XEPON_PD_FIFO_SIZE_24_31, BBH_TX_XEPON_PD_FIFO_SIZE_24_31}, {BBH_TX_XEPON_PD_FIFO_SIZE_24_31, BBH_TX_XEPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_XEPON_PD_FIFO_SIZE_24_31, BBH_TX_XEPON_PD_FIFO_SIZE_24_31}, {BBH_TX_XEPON_PD_FIFO_SIZE_24_31, BBH_TX_XEPON_PD_FIFO_SIZE_24_31},
          {BBH_TX_XEPON_PD_FIFO_SIZE_32_39, BBH_TX_XEPON_PD_FIFO_SIZE_32_39}, {BBH_TX_XEPON_PD_FIFO_SIZE_32_39, BBH_TX_XEPON_PD_FIFO_SIZE_32_39},
          {BBH_TX_XEPON_PD_FIFO_SIZE_32_39, BBH_TX_XEPON_PD_FIFO_SIZE_32_39}, {BBH_TX_XEPON_PD_FIFO_SIZE_32_39, BBH_TX_XEPON_PD_FIFO_SIZE_32_39} };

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

pd_wkup_threshold_t g_xepon_pd_wkup_threshold[TX_QEUEU_PAIRS] = {
          {BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_0_7 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_8_15 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_16_23 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_24_31 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1},
          {BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1}, {BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1, BBH_TX_XEPON_PD_FIFO_SIZE_32_39 - 1} };

bbh_to_dma_x_t  g_bbh_rx_to_dma_x[BBH_ID_NUM] = {
          {BBH_ID_0, DMA0_ID},
          {BBH_ID_1, DMA0_ID},
          {BBH_ID_2, DMA0_ID},
          {BBH_ID_3, DMA0_ID},
          {BBH_ID_4, DMA0_ID},
          {BBH_ID_5, DMA0_ID},
          {BBH_ID_PON, DMA1_ID} };

bbh_id_e g_dma_to_bbh_rx_x[NUM_OF_DMA][NUM_OF_PERIPHERALS_PER_DMA] = {
          {BBH_ID_0, BBH_ID_1, BBH_ID_2, BBH_ID_3, BBH_ID_4, BBH_ID_5,BBH_ID_NULL},
          {BBH_ID_PON,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL} };


/* in TX, only 2 BBHs approaches the DMA (BBH-Tx LAN -> DMA0,   BBH-Tx-WAN -> DMA1) */
bbh_to_dma_x_t  g_bbh_tx_to_dma_x[BBH_TX_ID_NUM] = {
          {BBH_ID_0, DMA0_ID},
          {BBH_ID_PON, DMA1_ID}};

bbh_id_e g_dma_to_bbh_tx_x[NUM_OF_DMA][NUM_OF_PERIPHERALS_PER_DMA] = {
          {BBH_ID_0, BBH_ID_1,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL ,BBH_ID_NULL},
          {BBH_ID_PON,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL,BBH_ID_NULL} };


/* array desription:
      - this array describe the buffers weight accroding to g_dma_to_bbh_X array.
      - total weight is 32 for each DMA (four BBH IDs) */
uint8_t g_bbh_rx_buff_num[NUM_OF_DMA][NUM_OF_PERIPHERALS_PER_DMA] = {{5, 5, 5, 5, 5, 7},{32}};
uint8_t g_bbh_tx_buff_num[NUM_OF_DMA][NUM_OF_PERIPHERALS_PER_DMA] = {{15},{15}};  // in tx, each DMA has 1 bbh that approach it

/* this array, per DMA, is needed because there are 2 BBHtx, that each approaches one DMA and one SDMA (only).
   The DMA know that for Tx, the FIRST  bb_id is either the TX_LAN  or  TX_PON
   (the rest of the sources are not important, since they will not access the DMA, anyway)
   this array is similar to g_dma_to_bbh_tx_x & g_dma_to_bbh_tx_x  that also has entry per DMA, telling it which BBH approaches it */
bb_source_t g_dma_bb_source[DMA_NUM][BBH_ID_NUM] = {  /* DAM0, DMA1, SDMA0, SDMA1.   each entry is {rx,  tx} */
          {{BB_ID_RX_BBH_0, BB_ID_TX_LAN},
           {BB_ID_RX_BBH_1, 0},
           {BB_ID_RX_BBH_2, 0},
           {BB_ID_RX_BBH_3, 0},
           {BB_ID_RX_BBH_4, 0},
           {BB_ID_RX_BBH_5, 0},
           {BB_ID_RX_PON,   0}},
          {{BB_ID_RX_BBH_0, BB_ID_TX_PON_ETH_PD},  // this is US DMA
           {BB_ID_RX_BBH_1, 0},
           {BB_ID_RX_BBH_2, 0},
           {BB_ID_RX_BBH_3, 0},
           {BB_ID_RX_BBH_4, 0},
           {BB_ID_RX_BBH_5, 0},
           {BB_ID_RX_PON,   0}},
          {{BB_ID_RX_BBH_0, BB_ID_TX_LAN},
           {BB_ID_RX_BBH_1, 0},
           {BB_ID_RX_BBH_2, 0},
           {BB_ID_RX_BBH_3, 0},
           {BB_ID_RX_BBH_4, 0},
           {BB_ID_RX_BBH_5, 0},
           {BB_ID_RX_PON,   0}},
          {{BB_ID_RX_BBH_0, BB_ID_TX_PON_ETH_PD},  // this is US SDMA
           {BB_ID_RX_BBH_1, 0},
           {BB_ID_RX_BBH_2, 0},
           {BB_ID_RX_BBH_3, 0},
           {BB_ID_RX_BBH_4, 0},
           {BB_ID_RX_BBH_5, 0},
           {BB_ID_RX_PON,   0}} };

uint8_t g_max_otf_reads[BBH_ID_NUM] =
         {MAX_OTF_READ_REQUEST_DEFAULT_DMA0, MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
          MAX_OTF_READ_REQUEST_DEFAULT_DMA0, MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
          MAX_OTF_READ_REQUEST_DEFAULT_DMA0, MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
          MAX_OTF_READ_REQUEST_DEFAULT_DMA1};

urgent_threhold_t g_dma_urgent_threshold[BBH_ID_NUM][2] = {
         { {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE} },
         { {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE} },
         { {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE} },
         { {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE} },
         { {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE} },
         { {DMA_U_THRESH_IN_BBH_LAN_VALUE, DMA_U_THRESH_OUT_BBH_LAN_VALUE},
           {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE} },
         { {DMA_U_THRESH_IN_BBH_PON_VALUE, DMA_U_THRESH_OUT_BBH_PON_VALUE},
           {SDMA_U_THRESH_IN_BBH_PON_VALUE, SDMA_U_THRESH_OUT_BBH_PON_VALUE} } };

strict_priority_t g_dma_strict_priority[BBH_ID_NUM][2] = {
         { {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE} },
         { {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE} },
         { {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE} },
         { {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE} },
         { {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE} },
         { {DMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, SDMA_STRICT_PRI_TX_BBH_LAN_VALUE} },
         { {DMA_STRICT_PRI_RX_BBH_PON_VALUE, DMA_STRICT_PRI_TX_BBH_PON_VALUE},
           {SDMA_STRICT_PRI_RX_BBH_PON_VALUE, SDMA_STRICT_PRI_TX_BBH_PON_VALUE} } };

rr_weight_t g_dma_rr_weight[BBH_ID_NUM][2] = {
         { {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE} },
         { {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE} },
         { {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE} },
         { {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE} },
         { {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE} },
         { {DMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, SDMA_RR_WEIGHT_TX_BBH_LAN_VALUE} },
         { {DMA_RR_WEIGHT_RX_BBH_PON_VALUE, DMA_RR_WEIGHT_TX_BBH_PON_VALUE},
           {SDMA_RR_WEIGHT_RX_BBH_PON_VALUE, SDMA_RR_WEIGHT_TX_BBH_PON_VALUE} } };

static uint8_t calculate_buffers_offset_rx(uint8_t dma_num, uint8_t periphreal_num)
{
    uint8_t j, offset = 0;

    for (j = 0; j < periphreal_num; j++)
    {
       offset = offset + g_bbh_rx_buff_num[dma_num][j];
    }
    return offset;
}

static uint8_t calculate_buffers_offset_tx(uint8_t dma_num, uint8_t periphreal_num)
{
    uint8_t j, offset = 0;

    for (j = 0; j < periphreal_num; j++)
    {
       offset = offset + g_bbh_tx_buff_num[dma_num][j];
    }
    return offset;
}

port_mapping_t emac_port_mapping[]=
    /* bb_rx_id       / bbh_tx_id    / bb_tx_id    / port_index_map / tx_runner_core / viq /dma/ TM  / port name */
    /*                /              / bb_tx_id    / bbh_queue      /                      /idx/ idx /           */
    {{BB_ID_RX_BBH_0, BBH_TX_ID_LAN, BB_ID_TX_LAN,        0,           0,               0,   0, 0,     "NAME-0"},
    {BB_ID_RX_BBH_1,  BBH_TX_ID_LAN, BB_ID_TX_LAN,        1,           0,               0,   0, 0,     "NAME-1"},
    {BB_ID_RX_BBH_2,  BBH_TX_ID_LAN, BB_ID_TX_LAN,        2,           0,               0,   0, 0,     "NAME-2"},
    {BB_ID_RX_BBH_3,  BBH_TX_ID_LAN, BB_ID_TX_LAN,        3,           0,               0,   0, 0,     "NAME-3"},
    {BB_ID_RX_BBH_4,  BBH_TX_ID_LAN, BB_ID_TX_LAN,        4,           0,               0,   0, 0,     "NAME-4"},
    {BB_ID_RX_BBH_5,  BBH_TX_ID_LAN, BB_ID_TX_LAN,        5,           0,               0,   0, 0,     "NAME-5"},
    };

port_mapping_t pon_port_mapping[]=
    {{BB_ID_RX_PON   , BBH_TX_ID_PON, BB_ID_TX_PON_ETH_PD, 0,           1,               0,   0, 1,     "PON"}};

uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] = 
                                {[rdpa_port_emac][rdpa_emac0] = RDD_LAN0_VPORT,
                                [rdpa_port_emac][rdpa_emac1] = RDD_LAN1_VPORT,
                                [rdpa_port_emac][rdpa_emac2] = RDD_LAN2_VPORT,
                                [rdpa_port_emac][rdpa_emac3] = RDD_LAN3_VPORT,
                                [rdpa_port_emac][rdpa_emac4] = RDD_LAN4_VPORT,
                                [rdpa_port_emac][rdpa_emac5] = RDD_LAN5_VPORT};

bbh_id_e port_bbh_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                                {[rdpa_port_emac][rdpa_emac0] = BBH_ID_0,
                                [rdpa_port_emac][rdpa_emac1] = BBH_ID_1,
                                [rdpa_port_emac][rdpa_emac2] = BBH_ID_2,
                                [rdpa_port_emac][rdpa_emac3] = BBH_ID_3,
                                [rdpa_port_emac][rdpa_emac4] = BBH_ID_4,
                                [rdpa_port_emac][rdpa_emac5] = BBH_ID_5,
                                [rdpa_port_gpon][0] = BBH_ID_PON,
                                [rdpa_port_xgpon][0] = BBH_ID_PON,
                                [rdpa_port_epon][0] = BBH_ID_PON,
                                [rdpa_port_epon_ae][0] = BBH_ID_PON,
                                [rdpa_port_xepon][0] = BBH_ID_PON};

static void bbh_rx_profiles_init(void)
{
    uint8_t i, j, bbh_id;
    bbh_rx_sdma_chunks_cfg_t *bbh_rx_sdma_cfg;

    g_bbh_rx_sdma_profile = (bbh_rx_sdma_profile_t *)xrdp_alloc(sizeof(bbh_rx_sdma_profile_t));

    for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
    {
        /* serach BBH_ID in DMA/SDMA array*/
        for (i = 0; i < NUM_OF_DMA; i++)
        {
            for (j = 0; j < NUM_OF_PERIPHERALS_PER_DMA; j++)
            {
                if (g_bbh_rx_to_dma_x[bbh_id].bbh_id == g_dma_to_bbh_rx_x[i][j])
				{
                    goto bbh_rx_profiles_init_exit;
                }
            }
        }

		continue;

bbh_rx_profiles_init_exit:

        bbh_rx_sdma_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[bbh_id]);
        bbh_rx_sdma_cfg->sdma_bb_id = (g_bbh_rx_to_dma_x[bbh_id].dma_id == DMA0_ID)? BB_ID_SDMA0 : BB_ID_SDMA1;
        bbh_rx_sdma_cfg->first_chunk_idx = calculate_buffers_offset_rx(i, j) * BBH_RX_TOTAL_BUFFER_NUM / TOTAL_BUFFERS_WEIGHT;
        bbh_rx_sdma_cfg->sdma_chunks = g_bbh_rx_buff_num[i][j] * BBH_RX_TOTAL_BUFFER_NUM / TOTAL_BUFFERS_WEIGHT;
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
        /* serach BBH_ID in DMA/SDMA array */
        for (i = 0; i < NUM_OF_DMA; i++)
        {
            for (j = 0; j < NUM_OF_PERIPHERALS_PER_DMA; j++)
            {
                if (g_bbh_tx_to_dma_x[bbh_id].bbh_id == g_dma_to_bbh_tx_x[i][j])
                {
                    goto bbh_tx_profiles_init_exit;
                }
            }
        }
        continue;

bbh_tx_profiles_init_exit:


        bbh_tx_dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[bbh_id]);
        bbh_tx_dma_cfg->dmasrc =  (g_bbh_tx_to_dma_x[bbh_id].dma_id == DMA0_ID)? BB_ID_DMA0 : BB_ID_DMA1;
        bbh_tx_dma_cfg->descbase = calculate_buffers_offset_tx(i, j) * BBH_TX_TOTAL_BUFFER_NUM / TOTAL_BUFFERS_WEIGHT;
        bbh_tx_dma_cfg->descsize = g_bbh_tx_buff_num[i][j] * BBH_TX_TOTAL_BUFFER_NUM / TOTAL_BUFFERS_WEIGHT;

        bbh_tx_sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[bbh_id]);
        bbh_tx_sdma_cfg->sdmasrc = (g_bbh_tx_to_dma_x[bbh_id].dma_id == DMA0_ID)? BB_ID_SDMA0 :BB_ID_SDMA1 ;
        bbh_tx_sdma_cfg->descbase = calculate_buffers_offset_tx(i, j) * BBH_TX_TOTAL_BUFFER_NUM / TOTAL_BUFFERS_WEIGHT;
        bbh_tx_sdma_cfg->descsize = g_bbh_tx_buff_num[i][j] * BBH_TX_TOTAL_BUFFER_NUM / TOTAL_BUFFERS_WEIGHT;

        bbh_tx_ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[bbh_id]);

        lookup_bbh_tx_bufsz_by_fpm_bufsz(&p_dpi_cfg->fpm_buf_size, &bbh_tx_ddr_cfg->bufsize);

        bbh_tx_ddr_cfg->byteresul = RES_1B;
        bbh_tx_ddr_cfg->ddrtxoffset = 0;
        /* MIN size = 0x4 - MAX size = 0x40  where to check values?*/
        bbh_tx_ddr_cfg->hnsize0 = 0x20;
        bbh_tx_ddr_cfg->hnsize1 = 0x20;
    }
    return;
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
    /* There's no exclusive viqs for non PON BBHs, therefore, excl viq configuration of BBH RX is the same as normal VIQ*/
    cfg.excl_viq = (bbh_id == BBH_ID_PON) ? (DISP_REOR_VIQ_BBH_PON_RX_EXCL) : bbh_id;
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

static int bbh_rx_pon_init(int wan_bbh)
{
    bdmf_error_t rc;
    bbh_rx_pattern_recog pattern_recog = {};

    /* BBH-RX mactype init */
    rc = ag_drv_bbh_rx_mac_mode_set(BBH_ID_PON, (wan_bbh == MAC_TYPE_EPON || wan_bbh == MAC_TYPE_XEPON),
        (wan_bbh == MAC_TYPE_XGPON || wan_bbh == MAC_TYPE_XEPON));

    if (wan_bbh == MAC_TYPE_GPON || wan_bbh == MAC_TYPE_XGPON)
    {
        rc = rc ? rc : ag_drv_bbh_rx_disable_normal_check_set(BBH_ID_PON, 1);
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
    return ag_drv_bbh_rx_general_configuration_enable_set(BBH_ID_PON, 1, 1);
}

static void ubus_bridge_init(void)
{
    ag_drv_ubus_slv_vpb_base_set(UBUS_SLV_VPB_BASE_ADDR);
    ag_drv_ubus_slv_vpb_mask_set(UBUS_SLV_MASK);
    ag_drv_ubus_slv_apb_base_set(UBUS_SLV_APB_BASE_ADDR);
    ag_drv_ubus_slv_apb_mask_set(UBUS_SLV_MASK);

    ag_drv_ubus_mstr_hyst_ctrl_set(UBUS_MSTR_ID_0, UBUS_MSTR_CMD_SPCAE, UBUS_MSTR_DATA_SPCAE);
    ag_drv_ubus_mstr_hyst_ctrl_set(UBUS_MSTR_ID_1, UBUS_MSTR_CMD_SPCAE, UBUS_MSTR_DATA_SPCAE);
}

static int rdp_hash_init(void)
{
    hash_config_t hash_cfg = {};

    hash_cfg.tbl_num = 1;

    /* IPTV table configuration */
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].tbl_size = p_dpi_cfg->iptv_table_size;
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].cam_en = 1;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].int_ctx_size = 3;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].ext_ctx_size = 0;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].search_depth_per_engine = 16;

    /* 32 bit key */
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].maskl = HASH_TABLE_IPTV_KEY_MASK_LO;
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].maskh = HASH_TABLE_IPTV_KEY_MASK_HI;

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
    thr_ug.excl_high_hyst = SBPM_UG0_EXCL_HIGH_HIST;
    rc = rc ? rc : drv_sbpm_thr_ug0_set(&thr_ug);

    rc = rc ? rc : drv_sbpm_thr_ug1_get(&thr_ug);
    thr_ug.bn_thr = SBPM_UG1_BN_THRESHOLD;
    thr_ug.excl_low_thr = SBPM_UG1_EXCL_LOW_THRESHOLD;
    thr_ug.excl_low_hyst = SBPM_UG1_EXCL_LOW_HIST;
    thr_ug.excl_high_thr = SBPM_UG1_EXCL_HIGH_THRESHOLD;
    thr_ug.excl_high_hyst = SBPM_UG1_EXCL_HIGH_HIST;

    rc = rc ? rc : drv_sbpm_thr_ug1_set(&thr_ug);
    rc = rc ? rc : ag_drv_sbpm_regs_sbpm_gl_trsh_set(PROJ_DEFS_SBPM_MAX_BUFFER_NUMBER, SBPM_GLOBAL_HIST);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize sbpm driver\n");

    return rc;
}

static int bbh_tx_pon_init(int wantype)
{
    bbh_tx_config config;
    uint8_t i, max_on_the_fly_reads;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc = BDMF_ERR_OK;
    pd_fifo_base_t gpon_pd_fifo_base[TX_QEUEU_PAIRS] = {};
    pd_fifo_base_t epon_pd_fifo_base[TX_QEUEU_PAIRS] = {};
    pd_fifo_size_t  *pd_fifo_size;
    pd_wkup_threshold_t *pd_wkup_threshold;
    pd_bytes_threshold_t *pd_bytes_threshold;

    xrdp_memset(&config, 0, sizeof(bbh_tx_config));

    config.mac_type = wantype;

    /* cores which sending PDs */
    config.rnr_cfg[0].rnr_src_id = get_runner_idx(us_tm_runner_image);

    if (wantype == MAC_TYPE_EPON || wantype == MAC_TYPE_XEPON)
    {
        config.src_id.stsrnrsrc = get_runner_idx(us_tm_runner_image);

        if (wantype == MAC_TYPE_EPON)
        {
            pd_fifo_size = g_epon_pd_fifo_size;
            pd_wkup_threshold = g_epon_pd_wkup_threshold;
            pd_bytes_threshold = g_wan_pd_bytes_threshold_1g;

            config.rnr_cfg[0].tcont_addr = IMAGE_3_BBH_TX_EPON_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
            config.rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.rnr_cfg[0].ptr_addr = IMAGE_3_BBH_TX_EPON_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

            /* only one core runner for EPON sts */
            config.sts_rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
            config.sts_rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.sts_rnr_cfg[0].ptr_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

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
            pd_fifo_size = g_xepon_pd_fifo_size;
            pd_wkup_threshold = g_xepon_pd_wkup_threshold;
            pd_bytes_threshold = g_wan_pd_bytes_threshold_10g;

            config.rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
            config.rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.rnr_cfg[0].ptr_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

            /* need to initialize although it is not used by runner */
            config.sts_rnr_cfg[0].tcont_addr = IMAGE_3_BBH_TX_EPON_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
            config.sts_rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_EPON_THREAD_NUMBER;
            config.sts_rnr_cfg[0].ptr_addr = IMAGE_3_BBH_TX_EPON_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

            /* enable per queue task number */
            config.per_q_task.task0 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.per_q_task.task1 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.per_q_task.task2 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.per_q_task.task3 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.per_q_task.task4 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.per_q_task.task5 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.per_q_task.task6 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
            config.per_q_task.task7 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        }

        epon_pd_fifo_base[0].base0 = 0;
        epon_pd_fifo_base[0].base1 = epon_pd_fifo_base[0].base0 + pd_fifo_size[0].size0 + 1;

        for (i = 1; i < TX_QEUEU_PAIRS; i++)
        {
            epon_pd_fifo_base[i].base0 = epon_pd_fifo_base[i-1].base1 + pd_fifo_size[i-1].size1 + 1;
            epon_pd_fifo_base[i].base1 = epon_pd_fifo_base[i].base0 + pd_fifo_size[i].size0 + 1;
        }

        rc = ag_drv_bbh_tx_dma_epon_urgent_set(BBH_TX_WAN_ID, EPON_URGENT_REQUEST_ENABLE);
        rc = rc ? rc : ag_drv_bbh_tx_sdma_epon_urgent_set(BBH_TX_WAN_ID, EPON_URGENT_REQUEST_ENABLE);

        config.wan_queue_cfg.pd_fifo_base = epon_pd_fifo_base;
        config.wan_queue_cfg.pd_fifo_size = pd_fifo_size;
        /*in EPON we must configure the wakeup threshold*/
        config.wan_queue_cfg.pd_wkup_threshold = pd_wkup_threshold;
        config.wan_queue_cfg.pd_bytes_threshold = pd_bytes_threshold;
    }
    else
    {
        if (wantype == MAC_TYPE_GPON)
        {
            pd_fifo_size = g_gpon_pd_fifo_size;
            pd_wkup_threshold = g_gpon_pd_wkup_threshold;
            pd_bytes_threshold = g_wan_pd_bytes_threshold_1g;
        }
        else
        {
            pd_fifo_size = g_xgpon_pd_fifo_size;
            pd_wkup_threshold = g_xgpon_pd_wkup_threshold;
            pd_bytes_threshold = g_wan_pd_bytes_threshold_10g;
        }

        gpon_pd_fifo_base[0].base0 = 0;
        gpon_pd_fifo_base[0].base1 = gpon_pd_fifo_base[0].base0 + pd_fifo_size[0].size0 + 1;

        for (i = 1; i < TX_QEUEU_PAIRS; i++)
        {
            gpon_pd_fifo_base[i].base0 = gpon_pd_fifo_base[i-1].base1 + pd_fifo_size[i-1].size1 + 1;
            gpon_pd_fifo_base[i].base1 = gpon_pd_fifo_base[i].base0 + pd_fifo_size[i].size0 + 1;
        }

        config.rnr_cfg[0].tcont_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
        config.rnr_cfg[0].task_number = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.rnr_cfg[0].ptr_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

        config.wan_queue_cfg.pd_fifo_base = gpon_pd_fifo_base;
        config.wan_queue_cfg.pd_fifo_size = pd_fifo_size;
        config.wan_queue_cfg.pd_wkup_threshold = pd_wkup_threshold;
        config.wan_queue_cfg.pd_bytes_threshold = pd_bytes_threshold;

        /* enable per queue task number */
        config.per_q_task.task0 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task1 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task2 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task3 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task4 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task5 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task6 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
        config.per_q_task.task7 = IMAGE_3_US_TM_WAN_THREAD_NUMBER;
    }

    /* configurations for reporting core (DBR\GHOST) */
    config.msg_rnr_cfg[0].tcont_addr = IMAGE_3_REPORT_BBH_TX_QUEUE_ID_TABLE_ADDRESS >> 3;
    config.msg_rnr_cfg[0].ptr_addr = IMAGE_3_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_ADDRESS >> 3;
    config.msg_rnr_cfg[0].task_number = IMAGE_3_US_TM_REPORTING_THREAD_NUMBER;

    /* priority for transmitting Q */
    if (!rc)
        rc = ag_drv_bbh_tx_common_configurations_arb_cfg_set(BBH_TX_WAN_ID, 1);

    config.wan_queue_cfg.queue_to_rnr = g_wan_queue_to_rnr;
    config.wan_queue_cfg.pd_bytes_threshold_en = 1;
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

    config.rnr_cfg[0].skb_addr = IMAGE_3_US_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;
    config.rnr_cfg[1].skb_addr = IMAGE_3_US_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;

    rc = rc ? rc : drv_bbh_tx_configuration_set(BBH_TX_WAN_ID, &config);

    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_WAN_ID] > config.dma_cfg->descsize) ? config.dma_cfg->descsize : g_max_otf_reads[BBH_TX_WAN_ID];
    rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(BBH_TX_WAN_ID, max_on_the_fly_reads);
    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_WAN_ID] > config.sdma_cfg->descsize) ? config.sdma_cfg->descsize : g_max_otf_reads[BBH_TX_WAN_ID];
    rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(BBH_TX_WAN_ID, max_on_the_fly_reads);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(BBH_TX_WAN_ID, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize wantype in bbh_tx driver");

    return rc;
}

static int bbh_tx_init(void)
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

    config.rnr_cfg[0].rnr_src_id = get_runner_idx(ds_tm_runner_image);
    config.rnr_cfg[0].tcont_addr = IMAGE_0_DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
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

    config.rnr_cfg[1].rnr_src_id = get_runner_idx(us_tm_runner_image);
    config.rnr_cfg[1].tcont_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >> 3;
    config.rnr_cfg[1].ptr_addr = IMAGE_3_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;
    config.rnr_cfg[1].task_number = IMAGE_3_US_TM_WAN_THREAD_NUMBER;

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

    /* pd_prefetch_byte_threshold feature not enabled */
    config.lan_queue_cfg.pd_bytes_threshold_en = 0;
    config.lan_queue_cfg.pd_empty_threshold = 1;

    config.src_id.fpmsrc = BB_ID_FPM;
    config.src_id.sbpmsrc = BB_ID_SBPM;

    config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[BBH_TX_DS_ID]);
    config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[BBH_TX_DS_ID]);
    config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_DS_ID]);

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

    config.base_addr_low.addr[1] = 0;
    config.base_addr_high.addr[1] = 0;

    config.rnr_cfg[0].skb_addr = IMAGE_0_DS_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;
    config.rnr_cfg[1].skb_addr = IMAGE_0_DS_TM_CPU_TX_ABS_COUNTERS_ADDRESS >> 3;

    rc = drv_bbh_tx_configuration_set(BBH_TX_DS_ID, &config);
    rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_eee_set(BBH_TX_DS_ID, 0x3f);

    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_DS_ID] > config.dma_cfg->descsize) ? config.dma_cfg->descsize : g_max_otf_reads[BBH_TX_DS_ID];
    rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(BBH_TX_DS_ID, max_on_the_fly_reads);
    max_on_the_fly_reads = (g_max_otf_reads[BBH_TX_DS_ID] > config.sdma_cfg->descsize) ? config.sdma_cfg->descsize : g_max_otf_reads[BBH_TX_DS_ID];
    rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(BBH_TX_DS_ID, max_on_the_fly_reads);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(BBH_TX_DS_ID, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize bbh_tx driver");

    return rc;
}

static int dma_sdma_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t dma_id, bbh_id, max_read_on_the_fly;

    for (dma_id = DMA_ID_FIRST; dma_id < DMA_NUM; dma_id++)
    {
        max_read_on_the_fly = IS_SDMA(dma_id) ? SDMA_MAX_READ_ON_THE_FLY : DMA_MAX_READ_ON_THE_FLY;
        rc = rc ? rc : ag_drv_dma_config_max_otf_set(dma_id, max_read_on_the_fly);
        for (bbh_id = BBH_ID_FIRST; bbh_id < BBH_ID_NUM; bbh_id++)
        {
            if (IS_SDMA(dma_id))
                rc = rc ? rc : ag_drv_dma_config_num_of_writes_set(dma_id, bbh_id, g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[bbh_id].sdma_chunks);

            if (bbh_id < BBH_TX_BLOCK_COUNT)
            {
                if (IS_DMA(dma_id))
                {
                    rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, bbh_id, g_bbh_tx_dma_profile->bbh_tx_dma_cfg[bbh_id].descsize);
                }
                else
                {
                    rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, bbh_id, g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[bbh_id].descsize);
                }
            }
            rc = rc ? rc : ag_drv_dma_config_u_thresh_set(dma_id, bbh_id, g_dma_urgent_threshold[bbh_id][dma_id%2].into_urgent_threshold,
                g_dma_urgent_threshold[bbh_id][dma_id%2].out_of_urgent_threshold);
            rc = rc ? rc : ag_drv_dma_config_pri_set(dma_id, bbh_id, g_dma_strict_priority[bbh_id][dma_id%2].rx_side,
                g_dma_strict_priority[bbh_id][dma_id%2].tx_side);
            rc = rc ? rc : ag_drv_dma_config_weight_set(dma_id, bbh_id, g_dma_rr_weight[bbh_id][dma_id%2].rx_side, g_dma_rr_weight[bbh_id][dma_id%2].tx_side);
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
    bdmf_error_t rc;
    uint8_t ubus_slave_idx, quad_idx, core_index;
    runner_common_init_cfg_t common_cfg = {};

    drv_rnr_cores_addr_init();
#ifndef CONFIG_BRCM_IKOS
    drv_rnr_mem_init();
#endif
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
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(ds_tm_runner_image), DRV_RNR_4SP_12RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_1_runner_image), DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_2_runner_image), DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(us_tm_runner_image), DRV_RNR_16SP);
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_4_runner_image), DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_5_runner_image), DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_6_runner_image), DRV_RNR_8SP_8RR);
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_7_runner_image), DRV_RNR_8SP_8RR);

    common_cfg.is_basic = is_basic;
    common_cfg.hnsize0 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[0].hnsize0;
    common_cfg.hnsize1 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[1].hnsize1;
    common_cfg.rnr_freq = RNR_FREQ_IN_MHZ;
    common_cfg.parser_has_prop_tag = 1;
    common_cfg.psram_dma_base_phys_addr = xrdp_virt2phys(&RU_BLK(PSRAM_MEM), 0) + RU_REG_OFFSET(PSRAM_MEM, MEMORY_DATA);
    rc = data_path_runner_common_init(&common_cfg, p_dpi_cfg);
    if (rc)
        return rc;

    for (quad_idx = 0; quad_idx < NUM_OF_RNR_QUAD; quad_idx++)
    {
        rnr_quad_general_config_dma_arb_cfg general_config_dma_arb_cfg = {0, 0, 0, RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD, RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD};

        drv_rnr_quad_profiling_quad_init(quad_idx);

        /* change dynamic clock threshold in each quad */
        rc = ag_drv_rnr_quad_general_config_dma_arb_cfg_set(quad_idx, &general_config_dma_arb_cfg);

        /* extend PSRAM slave tokens to 8 */
        for (ubus_slave_idx = 16; !rc && ubus_slave_idx < 20; ubus_slave_idx++)
            rc = ag_drv_rnr_quad_ext_flowctrl_config_token_val_set(quad_idx, ubus_slave_idx, 8);

        if (rc)
            break;
    }
	
    return rc;
}

static int dispatcher_reorder_init(void)
{
    dsptchr_config cfg = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t core_index, i, number_of_cores;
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


    /* normal VIQs for bbh-rx - 0*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_0, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX0_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx - 1*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_1, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX1_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx - 2*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_2, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX2_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx - 3*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_3, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX3_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx - 4*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_4, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX4_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx - 5*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_5, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX5_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal BB_ID_RX_PON for bbh-rx WAN - 6*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_PON, dsptchr_viq_bbh_target_addr_normal, dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_RX6_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* exclusive BB_ID_RX_PON for bbh-rx WAN - 7*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_PON, dsptchr_viq_bbh_target_addr_excl, dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_PON_RX_EXCL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* VIQ for epon tm - 8 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
    	((IMAGE_3_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_WAN_THREAD_NUMBER << 12)), dsptchr_viq_dest_reor,
		dsptchr_viq_non_delayed, DISP_REOR_VIQ_EPON_TM, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for cpu_tx_task (egress) 0, 1 - 9 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_2_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_2_IMAGE_2_CPU_TX_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_EGRESS, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for cpu_tx_task 0, 1 (ingress) - 10 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_2_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_2_IMAGE_2_CPU_TX_1_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_FORWARD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for flush US - 11 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
    	(IMAGE_3_US_TM_FLUSH_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_FLUSH_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
		dsptchr_viq_delayed, DISP_REOR_VIQ_US_TM_FLUSH, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for flush DS - 12 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(ds_tm_runner_image),
    	(IMAGE_0_DS_TM_FLUSH_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_0_DS_TM_FLUSH_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
		dsptchr_viq_delayed, DISP_REOR_VIQ_DS_TM_FLUSH, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for TX Mirroring - Initialized for US - 13 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        ((IMAGE_3_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_US_TM_WAN_THREAD_NUMBER << 12)),
         dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		 DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for CPU_RX_copy - 14 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_rx_runner_image),
    	(IMAGE_1_CPU_RX_COPY_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_1_IMAGE_1_CPU_RX_COPY_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
		dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_RX_COPY, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_RX_COMPLETE_0 - 15 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
    	(IMAGE_4_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_DHD_RX_COMPLETE_0_THREAD_NUMBER << 12),
		dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_0, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_RX_COMPLETE_1 - 16 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
    	((IMAGE_4_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 16) >> 3 | IMAGE_4_IMAGE_4_DHD_RX_COMPLETE_1_THREAD_NUMBER << 12),
		dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_1, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_RX_COMPLETE_2 - 17 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
    	((IMAGE_4_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 32) >> 3 | IMAGE_4_IMAGE_4_DHD_RX_COMPLETE_2_THREAD_NUMBER << 12),
		dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_2, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ 18 - not in use */

    /* Common VIQ for DHD Mirroring - 19 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_tx_post_runner_image),
	    (IMAGE_6_DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_6_IMAGE_6_DHD_TX_POST_0_THREAD_NUMBER << 12),
		dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_MIRRORING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_0 - 20 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
    	(IMAGE_4_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_DHD_TX_COMPLETE_0_THREAD_NUMBER << 12),
		dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_0, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_1 - 21 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
    	((IMAGE_4_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 16) >> 3 | IMAGE_4_IMAGE_4_DHD_TX_COMPLETE_1_THREAD_NUMBER << 12),
		dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_1, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_2 - 22 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
    	((IMAGE_4_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS + 32) >> 3 | IMAGE_4_IMAGE_4_DHD_TX_COMPLETE_2_THREAD_NUMBER << 12),
		dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_2, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* VIQ for SPDSVC - 23 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(spdsvc_gen_runner_image),
	    (IMAGE_0_SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | SPDSVC_GEN_THREAD_NUMBER << 12),
		dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SPDSVC, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for TCPSPDTEST*/
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_engine_runner_image),
      (IMAGE_0_TCPSPDTEST_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_0_DS_TM_TCPSPDTEST_THREAD_NUMBER << 12),
    dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TCPSPDTEST, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#endif

    /* VIQ for SERVICE QUEUES - 24 */
    if  (p_dpi_cfg->number_of_service_queues)
    {
        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(service_queues_runner_image),
           (IMAGE_5_SERVICE_QUEUES_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_5_PROCESSING_SERVICE_QUEUES_TX_THREAD_NUMBER << 12),
           dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SERVICE_QUEUES, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
           DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

        /* VIQ for flush service queues */
        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(service_queues_runner_image),
            (IMAGE_5_SERVICE_QUEUES_FLUSH_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_5_PROCESSING_SERVICE_QUEUES_FLUSH_THREAD_NUMBER << 12),
            dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SERVICE_QUEUES_FLUSH, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
            DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
    }

    /* VIQ for mirroring TX - 25 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(ds_tm_runner_image),
    	(IMAGE_0_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_0_DS_TM_TX_TASK_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING_DS, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for COMMON_REPROCESSING - 26, currently in use for TCP/UDP Speed test only */

    /* VIQ destination is dispatcher */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_engine_runner_image),
	    (IMAGE_0_COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_0_DS_TM_COMMON_REPROCESSING_THREAD_NUMBER << 12),
		dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_COMMON_REPROCESSING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
		DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* configure all rnr groups */
    if (rdpa_is_bcm6836_chip())
    	number_of_cores = NUM_OF_RUNNER_CORES - 2;
    else
    	number_of_cores = NUM_OF_RUNNER_CORES;

    for (core_index = 0; core_index < number_of_cores; core_index++)
    {
        /* setting group 0 - processing */
        if (IS_PROCESSING_RUNNER_IMAGE(core_index))
        {
            /* base address should stay 0 - packet buffer placed manually to 8*sizeof(PACKET_BUFFER_STRUCT) */
            drv_dis_reor_rnr_group_init(&cfg, 0, core_index, 0xFF00, offsetof(PACKET_BUFFER_STRUCT, pd) >> 3, sizeof(PACKET_BUFFER_STRUCT) >> 3);
        }

        /* setting group 1 - wan direct, no processing in same core -> offset=0 */
        if (rdp_core_to_image_map[core_index] == direct_flow_runner_image)
        {
            drv_dis_reor_rnr_group_init(&cfg, 1, core_index, (1<< IMAGE_3_US_TM_DIRECT_FLOW_THREAD_NUMBER), (IMAGE_3_DIRECT_FLOW_PD_TABLE_ADDRESS >> 3), 0);
        }
    }

    /* mapping viq to rnr group */
    cfg.rnr_grp_num = 2;
    cfg.dsptchr_rnr_group_list[0].queues_mask = ((1 << BBH_ID_NUM) - 1) | /* all bbh viq except wan-bbh exclusive viq */
        (1 << DISP_REOR_VIQ_CPU_TX_FORWARD) | (1 << DISP_REOR_VIQ_WAN_LOOPBACK);;

    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_COMMON_REPROCESSING);

    cfg.dsptchr_rnr_group_list[0].queues_mask |=  (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_0) | (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_1) | (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_2);
    cfg.dsptchr_rnr_group_list[1].queues_mask = (1 << DISP_REOR_VIQ_BBH_PON_RX_EXCL); /* wan-bbh exclusive viq */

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
    cfg.queue_en_vec = bbh_rx_get_viq_en();

    /* set strict task priority mode in dispatcher */
    cfg.lb_cfg_mode = 1;
    cfg.lb_cfg_sp_thrshld = 2;

    rc = drv_dis_reor_queues_init();
    rc = rc ? rc : drv_dis_reor_tasks_to_rg_init();
    rc = rc ? rc : drv_dis_reor_free_linked_list_init();
    rc = rc ? rc : drv_dis_reor_cfg(&cfg);
    return rc;
}

static int qm_wantype_init(int wantype, rdpa_speed_type speed)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    qm_q_context queue_cfg = {};
    qm_rnr_group_cfg rnr_group_cfg = {};
    uint32_t idx = 0;

    /* No aggregation in EPON */
    if (wantype == MAC_TYPE_EPON)
    {
        if (drv_qm_get_us_epon_start() == QM_ILLEGAL_QUEUE)
        {
            //there are no empty queues for EPON
             BDMF_TRACE_ERR("there are not enough queues for EPON, please leave at least %d queues empty\n", QM_QUEUE_DYNAMIC_EPON);
             return BDMF_ERR_NORES;
        }
        /* setup 1 queue */
        queue_cfg.wred_profile = 0;                 /* WRED profile */
        queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* Copy decision profile */
        queue_cfg.fpm_ug = FPM_US_UG;               /* FPM UG */
        queue_cfg.ddr_copy_disable = 0;             /* TRUE=never copy to DDR */
        queue_cfg.copy_to_ddr = US_DDR_COPY_ENABLE; /* TRUE=Force copy to DDR */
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
        rnr_group_cfg.start_queue = drv_qm_get_us_start();
        rnr_group_cfg.end_queue = drv_qm_get_us_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_3_US_TM_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_base = (IMAGE_3_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
        rnr_group_cfg.rnr_task = IMAGE_3_US_TM_UPDATE_FIFO_THREAD_NUMBER;
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_2, &rnr_group_cfg);

        /* us - group 1 (epon update fifo task) */
        rnr_group_cfg.start_queue =  drv_qm_get_us_epon_start();
        rnr_group_cfg.end_queue =  drv_qm_get_us_epon_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_3_US_TM_PD_FIFO_TABLE_ADDRESS >> 3) +  drv_qm_get_us_epon_start() * 2 * 2;
        rnr_group_cfg.rnr_task = IMAGE_3_US_TM_UPDATE_FIFO_EPON_THREAD_NUMBER;
        rnr_group_cfg.upd_fifo_base = (IMAGE_3_EPON_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_1, &rnr_group_cfg);
    }
    else
    {
        if (wantype == MAC_TYPE_XEPON)
        {
            if (rdpa_is_epon_ae_mode() && ((speed == rdpa_speed_1g) || (speed == rdpa_speed_2_5g)))
            {
                rc = drv_qm_queue_get_config(idx, &queue_cfg);
                queue_cfg.aggregation_disable = 1;

                for (idx = drv_qm_get_us_start(); !rc && idx <= drv_qm_get_us_end(); idx++)
                {
                    rc = drv_qm_queue_config(idx, &queue_cfg);
                }
            }
        }

        /* us - group 1 (update fifo task) */
        rnr_group_cfg.start_queue = drv_qm_get_us_start(); /* should be from dpi params */
        rnr_group_cfg.end_queue = drv_qm_get_us_end(); /* should be from dpi params */
        rnr_group_cfg.pd_fifo_base = (IMAGE_3_US_TM_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.rnr_task = IMAGE_3_US_TM_UPDATE_FIFO_THREAD_NUMBER;
        rnr_group_cfg.upd_fifo_base = (IMAGE_3_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
        rnr_group_cfg.rnr_enable = 1;
        rc = ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_1, &rnr_group_cfg);
    }

    rc = rc ? rc : drv_qm_dbr_counters_init(wantype, speed);;
    return rc;
}


static int dqm_init(void)
{
    bdmf_error_t rc = 0;
    bdmf_phys_addr_t fpm_base_phys_addr;
    uint32_t addr_hi, addr_lo, buf_size;

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);
    buf_size = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_ID_FIRST].bufsize;

    switch (buf_size)
    {
        case BUF_256:
        case BUF_512:
            rc = ag_drv_dqm_fpm_addr_set(xrdp_virt2phys(&RU_BLK(FPM), 0) + RU_REG_OFFSET(FPM, POOL1_ALLOC_DEALLOC));
            break;

        case BUF_1K:
        case BUF_2K:
        case BUF_4K:
            rc = ag_drv_dqm_fpm_addr_set(xrdp_virt2phys(&RU_BLK(FPM), 0) + RU_REG_OFFSET(FPM, POOL3_ALLOC_DEALLOC));
            break;
    }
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
        .ddr_sop_offset = {RDD_DDR_SOP_OFFSET0, RDD_DDR_SOP_OFFSET1}     /* DDR SoP offsets profile0 - everything except multicast , profile1 - for multicast, + TCP speed test */
    };

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);

    init_cfg.fpm_base = (addr_hi << 24) | (addr_lo >> 8); /* in 256B resolution */
    init_cfg.fpm_buf_size = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_ID_FIRST].bufsize;

    rc = drv_qm_init(&init_cfg);
    rc = rc ? rc : drv_qm_system_init(p_dpi_cfg);

    rc = rc ? rc : ag_drv_qm_qm_pd_cong_ctrl_set(DEF_QM_PD_CONGESTION_CONTROL_THRESHOLD);

    ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_LOW, QM_COPY_DEC_MAX_QUEUE_OCCUPANCY , 0);
    ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_HIGH, QM_COPY_DEC_MAX_QUEUE_OCCUPANCY , 1);

    /* Initializing DQM before any of QM's queues */
    rc = rc ? rc : dqm_init();

    /* setup 1 queue */
    queue_cfg.wred_profile = 0;                 /* WRED profile */
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW; /* Copy decision profile */
    queue_cfg.fpm_ug = FPM_US_UG;               /* FPM UG */
    queue_cfg.ddr_copy_disable = 0;             /* TRUE=never copy to DDR */
    queue_cfg.copy_to_ddr = US_DDR_COPY_ENABLE; /* TRUE=Force copy to DDR */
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

    queue_cfg.fpm_ug = FPM_DS_UG;                       /* FPM UG */
    queue_cfg.copy_to_ddr = DS_DDR_COPY_ENABLE;         /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = DS_AGG_DISABLE;     /* TRUE=Disable aggregation */
    for (idx = drv_qm_get_ds_start(0); idx <= drv_qm_get_ds_end(0); idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
    }

    if  (p_dpi_cfg->number_of_service_queues)
    {
        queue_cfg.copy_to_ddr = 0;                      /* TRUE=Force copy to DDR */
        queue_cfg.aggregation_disable = 0;              /* FALSE=Enable aggregation */
        for (idx = drv_qm_get_sq_start(); idx <= drv_qm_get_sq_end(); idx++)
        {
            rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
        }
    }

    queue_cfg.fpm_ug = FPM_ALL_PASS_UG;       /* FPM UG */
    queue_cfg.wred_profile = 0;
    queue_cfg.copy_to_ddr = 0;           /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = 1;   /* TRUE=Disable aggregation */
    for (idx = QM_QUEUE_MAX_DYNAMIC_QUANTITY; idx <= QM_QUEUE_LAST; idx++)
    {
        if ((idx == QM_QUEUE_CPU_RX)  || (idx == QM_QUEUE_CPU_RX_COPY_NORMAL) || (idx == QM_QUEUE_CPU_RX_COPY_EXCLUSIVE))
            continue;
       if ((idx == QM_QUEUE_DHD_TX_POST_0)  || (idx == QM_QUEUE_DHD_TX_POST_1)  || (idx == QM_QUEUE_DHD_TX_POST_2))
	        continue;
#
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
       if ((idx == QM_QUEUE_PKTGEN_REPROCESSING)  || (idx == QM_QUEUE_TCPSPDTEST))
	        continue;
#endif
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
        rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_DHD_TX_POST_0  + idx);
    }

    queue_cfg.exclusive_priority = 0;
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
    {
        qm_q_context queue_cfg_spdtst = {};

        queue_cfg_spdtst.fpm_ug = FPM_ALL_PASS_UG;
        queue_cfg_spdtst.exclusive_priority = 0;
        queue_cfg_spdtst.wred_profile = QM_WRED_PROFILE_CPU_RX;
        queue_cfg_spdtst.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
        queue_cfg_spdtst.ddr_copy_disable = 1;

        queue_cfg_spdtst.copy_to_ddr = 0;
        queue_cfg_spdtst.aggregation_disable = 1;

        rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_TCPSPDTEST, &queue_cfg_spdtst);
        rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_TCPSPDTEST);
    }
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

#if defined(SCORE_SUPPORT)
    queue_cfg.aggregation_disable = 1;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 1;
    queue_cfg.ddr_copy_disable = 1;
    queue_cfg.copy_to_ddr = 0;

    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_DATA_TRACE, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_DATA_TRACE);
#endif

    /* ds group 0 */
    rnr_group_cfg.start_queue = drv_qm_get_ds_start(0); /* should be from dpi params */
    rnr_group_cfg.end_queue = drv_qm_get_ds_end(0); /* should be from dpi params */
    rnr_group_cfg.pd_fifo_base = (IMAGE_0_DS_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_0_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(ds_tm_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_0_DS_TM_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_0, &rnr_group_cfg);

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
    rnr_group_cfg.pd_fifo_base = (IMAGE_6_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_6_IMAGE_6_DHD_TX_POST_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_6_DHD_TX_POST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(dhd_tx_post_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_7, &rnr_group_cfg);

    /* group 8 - not in use */

    /* service queues group 9 */
    if (p_dpi_cfg->number_of_service_queues)
    {
        rnr_group_cfg.start_queue = drv_qm_get_sq_start();
        rnr_group_cfg.end_queue = drv_qm_get_sq_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_5_SERVICE_QUEUES_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_base = (IMAGE_5_SERVICE_QUEUES_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(service_queues_runner_image);
        rnr_group_cfg.rnr_task = IMAGE_5_PROCESSING_SERVICE_QUEUES_UPDATE_FIFO_THREAD_NUMBER;
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_9, &rnr_group_cfg);
    }

    /* Recycle buffers transmitted from ABS address and discarded by QM.
     * For now this feature is only supported for speed service. It will need
     * to be re-evaluated when CPU TX from ABS address is implemented
     */
    rnr_group_cfg.start_queue = QM_QUEUE_TX_ABS_RECYCLE;

    rnr_group_cfg.end_queue = QM_QUEUE_PKTGEN_REPROCESSING;
    rnr_group_cfg.pd_fifo_base = (IMAGE_0_COMMON_REPROCESSING_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_0_DS_TM_COMMON_REPROCESSING_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_0_COMMON_REPROCESSING_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(common_reprocessing_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_10, &rnr_group_cfg);

    /* Provision QM to re-queue discarded ABS PDs to QM_QUEUE_TX_ABS_RECYCLE queue */
    rc = rc ? rc : ag_drv_qm_global_cfg_abs_drop_queue_set(QM_QUEUE_TX_ABS_RECYCLE, 1);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* Spdtst update fifo task - group 11 */
    rnr_group_cfg.start_queue = QM_QUEUE_TCPSPDTEST;
    rnr_group_cfg.end_queue = QM_QUEUE_TCPSPDTEST;
    rnr_group_cfg.pd_fifo_base = (IMAGE_0_TCPSPDTEST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_0_TCPSPDTEST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(tcpspdtest_engine_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_0_DS_TM_TCPSPDTEST_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_11, &rnr_group_cfg);
#endif

#if defined(SCORE_SUPPORT)
    rnr_group_cfg.start_queue = QM_QUEUE_DATA_TRACE;
    rnr_group_cfg.end_queue = QM_QUEUE_DATA_TRACE;
    rnr_group_cfg.pd_fifo_base = (IMAGE_0_DATA_TRACE_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_0_DS_TM_DATA_TRACE_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_0_DATA_TRACE_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(data_trace_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_12, &rnr_group_cfg);
#endif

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


static void rdp_block_enable(void)
{
    uint8_t idx;
    qm_enable_ctrl qm_enable = {
        .fpm_prefetch_enable = 1,
        .reorder_credit_enable = 1,
        .dqm_pop_enable = 1,
        .rmt_fixed_arb_enable = 1,
        .dqm_push_fixed_arb_enable = 1
    };
    dsptchr_reorder_cfg_dsptchr_reordr_cfg reorder_cfg_dsptchr_reordr_cfg = {1, 1, 0, 0, 0};
    bdmf_error_t rc = sbpm_free_list_init_wait_for_completion();

    for (idx = BBH_ID_FIRST; idx < BBH_ID_PON; idx++)
    {
        rc = rc ? rc : ag_drv_bbh_rx_general_configuration_enable_set(idx, 1, 1);
    }

    /* enable DISP_REOR */
    rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_set(&reorder_cfg_dsptchr_reordr_cfg);

    /* enable QM */
    rc = rc ? rc : ag_drv_qm_enable_ctrl_set(&qm_enable);
    rc = rc ? rc : ag_drv_ubus_mstr_en_set(0, 1);
    rc = rc ? rc : ag_drv_ubus_mstr_en_set(1, 1);

    /* enable TCAM */
    rc = rc ? rc : ag_drv_tcam_op_set(TCAM_CMD_INVALIDATE);

    if (rc)
        BDMF_TRACE_ERR("Failed to enable rdp blocks\n");
}


uint32_t data_path_init_fiber(int actual_wan_bbh, rdpa_speed_type speed)
{
    int wan_bbh = (actual_wan_bbh == MAC_TYPE_XEPON_AE) ? (MAC_TYPE_XEPON) : (actual_wan_bbh);
    int rc;

    /* used for direct mode - XGPON ignore ploam CRC */
    rdd_mac_type_cfg(wan_bbh);

    /* BBH-RX mactype init */
    rc = bbh_rx_pon_init(wan_bbh);

    /* BBH-TX mactype init */
    rc = rc ? rc : bbh_tx_pon_init(wan_bbh);

    /* DISPATCHER mactype init */
    rc = rc ? rc : dispatcher_reorder_wantype_init(BBH_ID_PON, DISP_REOR_VIQ_BBH_PON_RX_EXCL, INVALID_VIQ);

    /* QM mactype init */
    rc = rc ? rc : qm_wantype_init(wan_bbh, speed);

    /* RUNNER mactype init */
    BUG_ON(wan_bbh == MAC_TYPE_EMAC);


    /* Enable ghost\dbr reporting */
    rdd_ghost_reporting_mac_type_init(actual_wan_bbh);
    rc = rc ? rc : rdd_ghost_reporting_timer_set();

    if (wan_bbh == MAC_TYPE_EPON)
    {
        rc = rc ? rc : rdd_tm_epon_cfg();
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bb_destination_table_set(BB_ID_TX_PON_ETH_STAT);
    }
    else
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bb_destination_table_set(BB_ID_TX_PON_ETH_PD);

    /* configure bbh-tx fifo size */
    if (wan_bbh == MAC_TYPE_EPON)
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bbh_tx_fifo_size_set(BBH_TX_EPON_PD_FIFO_SIZE_0_7);
    else if (wan_bbh == MAC_TYPE_XEPON)
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bbh_tx_fifo_size_set(BBH_TX_XEPON_PD_FIFO_SIZE_0_7);
    else
    {
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bbh_tx_fifo_size_set(BBH_TX_GPON_PD_FIFO_SIZE_0_7);
    }
    if (wan_bbh == MAC_TYPE_EPON || wan_bbh == MAC_TYPE_GPON)
        rc = rc ? rc : rdd_ag_us_tm_bbh_tx_us_wan_0_fifo_bytes_threshold_set(BBH_TX_FIFO_BYTES_WAN_1G_LIMIT);
    else
        rc = rc ? rc : rdd_ag_us_tm_bbh_tx_us_wan_0_fifo_bytes_threshold_set(BBH_TX_FIFO_BYTES_WAN_10G_LIMIT);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to initialize drivers for wantype %d", wan_bbh);
        return rc;
    }

#ifdef BUFFER_CONGESTION_MGT
    rc = rdd_buffer_congestion_mgt_init(FPM_DS_UG);
    rc = rc ? rc : rdd_buffer_congestion_mgt_init(FPM_US_UG);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to initialize buffer congestion management\n");
    }
#endif

    return rc;
}

uint32_t data_path_init_gbe(rdpa_emac wan_emac)
{
    int rc = 0;

    /* QM mactype init */
    rc = qm_wantype_init(MAC_TYPE_EMAC, rdpa_speed_none);  /* Speed is ignored for EMAC when configuring QM mactype */

#ifdef BUFFER_CONGESTION_MGT
    rc = rdd_buffer_congestion_mgt_init(FPM_DS_UG);
    rc = rc ? rc : rdd_buffer_congestion_mgt_init(FPM_US_UG);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to initialize buffer congestion management\n");
    }
#endif

    return rc;
}

static int _data_path_init(dpi_params_t *dpi_params, int is_basic)
{
    bdmf_error_t rc;
    p_dpi_cfg = dpi_params;

    BDMF_TRACE_INFO("INFO: %s#%d: Start.\n", __FUNCTION__, __LINE__);
    ubus_bridge_init();

    bbh_rx_profiles_init();
    bbh_tx_profiles_init();

    BDMF_TRACE_INFO("INFO: %s#%d: Driver init.\n", __FUNCTION__, __LINE__);

    rc = drv_fpm_data_path_init(p_dpi_cfg, NULL, 1);
    rc = rc ? rc : qm_init();
    /* drv_cnpl_data_path_init should be before runner_init as runner_init uses counter dynamics offset */
    rc = rc ? rc : drv_cnpl_data_path_init(CNPL_POLICER_COLOR_AWARE_DISABLE, 0);
    rc = rc ? rc : runner_init(is_basic);
    rc = rc ? rc : bbh_rx_init(BBH_ID_FIRST, BBH_ID_PON, NULL, NULL);
    rc = rc ? rc : bbh_tx_init();
    rc = rc ? rc : sbpm_init();
    rc = rc ? rc : dma_sdma_init();
    rc = rc ? rc : dispatcher_reorder_init();
    rc = rc ? rc : data_path_natc_init(dpi_params);
    rc = rc ? rc : rdp_hash_init();

    rc = rc ? rc : unimac_init();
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
#ifndef RDP_SIM
#ifdef CONFIG_BCM_UBUS_DECODE_REMAP
    int rc;

    rc = drv_rnr_quad_ubus_decode_wnd_cfg(0, 0, g_board_size_power_of_2, UBUS_PORT_ID_BIU, IS_DDR_COHERENT);
    if (rc < 0)
    {
        printk("Error %s line[%d] size[%d]: \n",__FILE__, __LINE__, g_board_size_power_of_2);
        return rc;
    }
#endif
#endif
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
