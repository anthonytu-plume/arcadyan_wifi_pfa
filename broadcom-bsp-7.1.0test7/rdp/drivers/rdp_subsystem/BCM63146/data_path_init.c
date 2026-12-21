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
#include "xrdp_drv_bac_if_ag.h"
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
#if !defined(RDP_SIM)
#if defined(RUNNER_MPM_SUPPORT)
#include "mpm.h"
#endif
#endif
#include "rdp_drv_dqm.h"

#if defined(CONFIG_BRCM_QEMU)
/* Used for QEMU to/from Emulator Communications.  */
/* Addresses are the last 32 bytes of Instruction Memory of Runner Core 0 */
volatile uint32_t * dpi_psimtime = (uint32_t*) 0xffffff8009717FF0;
volatile uint32_t * dpi_trigger  = (uint32_t*) 0xffffff8009717FE0;
#endif

dpi_params_t *p_dpi_cfg;
extern uint32_t total_length_bytes[];

FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;
bbh_rx_sdma_profile_t *g_bbh_rx_sdma_profile;
bbh_tx_dma_profile_t *g_bbh_tx_dma_profile;
bbh_tx_sdma_profile_t *g_bbh_tx_sdma_profile;
bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile;

queue_to_rnr_t g_bbhtx_lan_queue_profile[LAN_QUEUE_PAIRS] = { {0,0}, {0,0}, {0,0}, {0,0} };
queue_to_rnr_t g_bbhtx_qm_queue_profile[LAN_QUEUE_PAIRS] = { {1,0}, {0,0}, {0,0}, {0,0} }; //1 is for indicating that this bbh lan queue is for QM not runner
queue_to_rnr_t g_bbhtx_lan_qm_q[LAN_QUEUE_PAIRS] = { {0,0}, {0,0}, {0,0}, {0,0} };
queue_to_rnr_t g_qm_lan_qm_q[LAN_QUEUE_PAIRS] = { {1,0}, {0,0}, {0,0}, {0,0} };            //1 is for indicating that this bbh lan queue is for QM not runner

pd_wkup_threshold_t g_lan_pd_wkup_threshold[2] = { {0, 0}, {0, 0} };
pd_fifo_size_t g_lan_pd_fifo_size[LAN_QUEUE_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1} };

#ifdef TM_CORE_LOAD_BALANCING
/* 1. emac#0-4 are 1G, #5 is RGMII (1G), #6 is 2.5G, #7 is 5G.
 * 2. DSL is fixed to RNR1, and we consider this as 4G.
 * 3. Only 1 of #6 or #7 can be present, it is the same serdes
 * 4. Assuming most of time emac#0-4 are present.
 * => We have #6 and #7 put on RNR0, while one is used the QM resource for
 * this other one can be used for service queue.
 * => In the usual DSL + 5 1G port setup, we will have 3Gbps loading on RNR0,
 * while 2G + DSL (usually under 2G) = 4Gbps on RNR1 */

/* speed is in the unit of 100mbps. i.e., 10 = 1Gbps. */
uint8_t emac_max_speed[BBH_TX_NUM_OF_LAN_QUEUES] = {10, 10, 10, 10, 10, 10, 25, 50};
rdpa_emac emac_speed_rank[BBH_TX_NUM_OF_LAN_QUEUES] = {rdpa_emac7, rdpa_emac6,
        rdpa_emac0, rdpa_emac1, rdpa_emac2, rdpa_emac3, rdpa_emac4, rdpa_emac5};

queue_to_rnr_t g_lan_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0, RNR1}, {RNR0, RNR1}, {RNR0, RNR1}, {RNR0, RNR0} };
#else
queue_to_rnr_t g_lan_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0} };
#endif

pd_bytes_threshold_t g_lan_pd_bytes_threshold[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
    {DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE},
    {DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE},
    {DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE},
    {DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE} };

pd_fifo_base_t g_lan_fe_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_FIFO_BASE_0, BBH_TX_LAN0_FE_FIFO_BASE_1}, {BBH_TX_LAN0_FE_FIFO_BASE_2, BBH_TX_LAN0_FE_FIFO_BASE_3},
          {BBH_TX_LAN0_FE_FIFO_BASE_4, BBH_TX_LAN0_FE_FIFO_BASE_5}, {BBH_TX_LAN0_FE_FIFO_BASE_6, BBH_TX_LAN0_FE_FIFO_BASE_7} };

pd_fifo_size_t g_lan_fe_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_FIFO_SIZE, BBH_TX_LAN0_FE_FIFO_SIZE}, {BBH_TX_LAN0_FE_FIFO_SIZE, BBH_TX_LAN0_FE_FIFO_SIZE},
          {BBH_TX_LAN0_FE_FIFO_SIZE, BBH_TX_LAN0_FE_FIFO_SIZE}, {BBH_TX_LAN0_FE_FIFO_SIZE, BBH_TX_LAN0_FE_FIFO_SIZE} };

pd_fifo_base_t g_lan_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_PD_FIFO_BASE_0, BBH_TX_LAN0_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN0_FE_PD_FIFO_BASE_2, BBH_TX_LAN0_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN0_FE_PD_FIFO_BASE_4, BBH_TX_LAN0_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN0_FE_PD_FIFO_BASE_6, BBH_TX_LAN0_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_PD_FIFO_SIZE, BBH_TX_LAN0_FE_PD_FIFO_SIZE}, {BBH_TX_LAN0_FE_PD_FIFO_SIZE, BBH_TX_LAN0_FE_PD_FIFO_SIZE},
          {BBH_TX_LAN0_FE_PD_FIFO_SIZE, BBH_TX_LAN0_FE_PD_FIFO_SIZE}, {BBH_TX_LAN0_FE_PD_FIFO_SIZE, BBH_TX_LAN0_FE_PD_FIFO_SIZE} };

// TBD63146. BCM63146 chip data_path_init.c: pd_fifo_size_t g_lan_pd_size_base[1] = {{7,15}}; //the fw needs to be changed (in ds_dual_tx_task.uc, look for: alu emac_packet_counter emac_packet_counter - x)
pd_fifo_size_t g_lan_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0} };

queue_to_rnr_t g_wan_queue_to_rnr[TX_QEUEU_PAIRS] = {
          {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0},
          {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0}, {RNR0, RNR0} };
queue_to_rnr_t g_wan_queue_profile[TX_QEUEU_PAIRS] = {
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0},
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}};
queue_to_rnr_t g_wan_qm_q[TX_QEUEU_PAIRS] = {
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0},
          {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}, {0,0}};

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


// BCM63146 has 8 BBH RXs and 3 BBH TXs. The QM and WAN share the same DMA.  BBH TXs can DMA to/from both PSRAM and DDR.
// The BBH RXs only dma to/from PSRAM.  There are two DMAs.  One is used by LAN BBHs and one is used by WAN (DSL) BBH
// and QM BBH.  At the BBH level, there is no "Ethernet WAN".

// BBH Rx
uint8_t g_bbh_rx_sdma_bb_id_per_bbhrx[BBH_ID_NUM] =
    {BB_ID_SDMA0, BB_ID_SDMA0, BB_ID_SDMA0, BB_ID_SDMA0, BB_ID_SDMA0, BB_ID_SDMA0, BB_ID_SDMA0, BB_ID_SDMA0, BB_ID_SDMA1};
uint8_t g_bbh_rx_buffers_offset[BBH_ID_NUM] = {0, 4, 8, 12, 16, 20, 24, 28, 0};
uint8_t g_bbh_rx_buffers_num[BBH_ID_NUM] = {4, 4, 4, 4, 4, 4, 4, 4, 12};
uint8_t g_bbh_rx_buffers_num_index[DMA_NUM][PERIPHERALS_PER_DMA] = {{0, 1, 2, 3, 4, 5, 6, 7}, {8, 0, 0, 0, 0, 0, 0, 0}};

// BBH Tx {{lan_dma, qm_dma, wan_dma}, {lan_sdma, qm_sdma, wan_sdma}}. qm+wan share the same dma
uint8_t g_bbh_tx_sdma_bb_id_per_bbhtx[DMA_TARGET_NUM][BBH_TX_ID_NUM] =
    {{BB_ID_SDMA0, BB_ID_SDMA1, BB_ID_SDMA1}, {BB_ID_SDMA0, BB_ID_SDMA1, BB_ID_SDMA1}};
uint8_t g_bbh_tx_buffers_offset[DMA_TARGET_NUM][BBH_TX_ID_NUM] = {{0, 0, 32}, {16, 16, 48}};
uint8_t g_bbh_tx_buffers_num[DMA_TARGET_NUM][BBH_TX_ID_NUM] = {{16, 16, 16}, {16, 16, 16}};

// DMA
uint8_t g_bbhrx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA] = {{1, 1, 1, 1, 1, 1, 1, 1}, {1, 0, 0, 0, 0, 0, 0, 0}};
uint8_t g_bbhtx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA] = {{1, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 0, 0, 0, 0, 0, 0}};

bb_source_t g_dma_bb_source[DMA_NUM][PERIPHERALS_PER_DMA] =  /* DMA0, DMA1.   each entry is {rx,  tx} */
    {{{BB_ID_RX_BBH_0, BB_ID_TX_LAN},
      {BB_ID_RX_BBH_1, BB_ID_TX_LAN},
      {BB_ID_RX_BBH_2, 0},
      {BB_ID_RX_BBH_3, 0},
      {BB_ID_RX_BBH_4, 0},
      {BB_ID_RX_BBH_5, 0},
      {BB_ID_RX_BBH_6, 0},
      {BB_ID_RX_BBH_7, 0}},

     {{BB_ID_RX_DSL, BB_ID_TX_COPY},
      {0, BB_ID_TX_COPY},
      {0, BB_ID_TX_DSL},
      {0, BB_ID_TX_DSL},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0}}};

urgent_threhold_t g_dma_urgent_threshold[DMA_NUM][PERIPHERALS_PER_DMA] =
    {{{SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
      {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
      {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
      {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
      {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
      {SDMA_U_THRESH_IN_BBH_LAN_VALUE, SDMA_U_THRESH_OUT_BBH_LAN_VALUE},
      {SDMA_U_THRESH_IN_BBH_2P5G_VALUE, SDMA_U_THRESH_OUT_BBH_2P5G_VALUE},
      {SDMA_U_THRESH_IN_BBH_5G_VALUE, SDMA_U_THRESH_OUT_BBH_5G_VALUE}},

     {{SDMA_U_THRESH_IN_BBH_DSL_VALUE, SDMA_U_THRESH_OUT_BBH_DSL_VALUE},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0},
      {0, 0}}};

strict_priority_t g_dma_strict_priority[DMA_NUM][PERIPHERALS_PER_DMA] =
    {{{SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
      {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, DMA_STRICT_PRI_TX_BBH_LAN_VALUE},
      {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, 0},
      {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, 0},
      {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, 0},
      {SDMA_STRICT_PRI_RX_BBH_LAN_VALUE, 0},
      {SDMA_STRICT_PRI_RX_BBH_5G_VALUE, 0},
      {SDMA_STRICT_PRI_RX_BBH_2P5G_VALUE, 0}},

     {{SDMA_STRICT_PRI_RX_BBH_DSL_VALUE, DMA_STRICT_PRI_TX_BBH_COPY_VALUE},
      {0, DMA_STRICT_PRI_TX_BBH_COPY_VALUE},
      {0, DMA_STRICT_PRI_TX_BBH_DSL_VALUE},
      {0, DMA_STRICT_PRI_TX_BBH_DSL_VALUE},
      {0, 0},
      {0, 0}}};

rr_weight_t g_dma_rr_weight[DMA_NUM][PERIPHERALS_PER_DMA] =
    {{{SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
      {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, DMA_RR_WEIGHT_TX_BBH_LAN_VALUE},
      {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, 0},
      {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, 0},
      {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, 0},
      {SDMA_RR_WEIGHT_RX_BBH_LAN_VALUE, 0},
      {SDMA_RR_WEIGHT_RX_BBH_5G_VALUE, 0},
      {SDMA_RR_WEIGHT_RX_BBH_2P5G_VALUE, 0}},

     {{SDMA_RR_WEIGHT_RX_BBH_DSL_VALUE, DMA_RR_WEIGHT_TX_BBH_COPY_VALUE},
      {0, DMA_RR_WEIGHT_TX_BBH_COPY_VALUE},
      {0, DMA_RR_WEIGHT_TX_BBH_DSL_VALUE},
      {0, DMA_RR_WEIGHT_TX_BBH_DSL_VALUE},
      {0, 0},
      {0, 0}}};

uint8_t g_max_otf_reads[BBH_ID_NUM] = {MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0,
                                       MAX_OTF_READ_REQUEST_DEFAULT_DMA0};

port_mapping_t emac_port_mapping[]=
    /* bb_rx_id       / bbh_tx_id    / bb_tx_id    / bbh_queue / tx_runner_core      / viq /tm ds / TM  / TM       / port name */
    /*                /              / bb_tx_id    /           / modified dynamicaly /     /idx   / idx / Identify /           */
    {{BB_ID_RX_BBH_0, BBH_TX_ID_LAN, BB_ID_TX_LAN,   0,          4,                    0,   0,      0,    1,         "NAME-0"},
    {BB_ID_RX_BBH_1,  BBH_TX_ID_LAN, BB_ID_TX_LAN,   1,          3,                    0,   0,      1,    1,         "NAME-1"},
    {BB_ID_RX_BBH_2,  BBH_TX_ID_LAN, BB_ID_TX_LAN,   2,          4,                    0,   0,      0,    1,         "NAME-2"},
    {BB_ID_RX_BBH_3,  BBH_TX_ID_LAN, BB_ID_TX_LAN,   3,          3,                    0,   0,      1,    1,         "NAME-3"},
    {BB_ID_RX_BBH_4,  BBH_TX_ID_LAN, BB_ID_TX_LAN,   4,          4,                    0,   0,      0,    1,         "NAME-4"},
    {BB_ID_RX_BBH_5,  BBH_TX_ID_LAN, BB_ID_TX_LAN,   5,          3,                    0,   0,      1,    1,         "NAME-5"},
    {BB_ID_RX_BBH_6,  BBH_TX_ID_LAN, BB_ID_TX_LAN,   6,          4,                    0,   0,      0,    1,         "NAME-6"},
    {BB_ID_RX_BBH_7,  BBH_TX_ID_LAN, BB_ID_TX_LAN,   7,          4,                    0,   0,      0,    1,         "NAME-7"},
    };

port_mapping_t dsl_port_mapping[]=
   /*bb_rx_id         /bbh_tx_id       /bb_tx_id     /bbh_queue /tx_runner /viq /tm ds /TM  /TM       /port name*/
   /*                 /                /             /          /core      /    /idx   /idx /Identity /         */
   {{BB_ID_RX_DSL,    BBH_TX_ID_DSL,   BB_ID_TX_DSL,  0,         3,         0,   0,      1,  0,         "DSL"}
   };

uint32_t port_vport_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                                {[rdpa_port_emac][rdpa_emac0] = RDD_LAN0_VPORT,
                                [rdpa_port_emac][rdpa_emac1] = RDD_LAN1_VPORT,
                                [rdpa_port_emac][rdpa_emac2] = RDD_LAN2_VPORT,
                                [rdpa_port_emac][rdpa_emac3] = RDD_LAN3_VPORT,
                                [rdpa_port_emac][rdpa_emac4] = RDD_LAN4_VPORT,
                                [rdpa_port_emac][rdpa_emac5] = RDD_LAN5_VPORT,
                                [rdpa_port_emac][rdpa_emac6] = RDD_LAN6_VPORT,
                                [rdpa_port_emac][rdpa_emac7] = RDD_LAN7_VPORT};

bbh_id_e port_bbh_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS] =
                                {[rdpa_port_emac][rdpa_emac0] = BBH_ID_0,
                                [rdpa_port_emac][rdpa_emac1] = BBH_ID_1,
                                [rdpa_port_emac][rdpa_emac2] = BBH_ID_2,
                                [rdpa_port_emac][rdpa_emac3] = BBH_ID_3,
                                [rdpa_port_emac][rdpa_emac4] = BBH_ID_4,
                                [rdpa_port_emac][rdpa_emac5] = BBH_ID_5,
                                [rdpa_port_emac][rdpa_emac6] = BBH_ID_6_2P5G,
                                [rdpa_port_emac][rdpa_emac7] = BBH_ID_7_5G,
                                [rdpa_port_gpon][0] = BBH_ID_PON,
                                [rdpa_port_dsl][0] = BBH_ID_DSL,
                                [rdpa_port_xgpon][0] = BBH_ID_PON,
                                [rdpa_port_epon][0] = BBH_ID_PON,
                                [rdpa_port_xepon][0] = BBH_ID_PON};

static void bbh_rx_profiles_init(void)
{
    uint8_t rx_bbh_id;
    bbh_rx_sdma_chunks_cfg_t *bbh_rx_sdma_cfg;

    g_bbh_rx_sdma_profile = (bbh_rx_sdma_profile_t *) xrdp_alloc(sizeof(bbh_rx_sdma_profile_t));
    for (rx_bbh_id = 0; rx_bbh_id < BBH_ID_NUM; rx_bbh_id++)
    {
        bbh_rx_sdma_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[rx_bbh_id]);
        bbh_rx_sdma_cfg->sdma_bb_id = g_bbh_rx_sdma_bb_id_per_bbhrx[rx_bbh_id];
        bbh_rx_sdma_cfg->first_chunk_idx = g_bbh_rx_buffers_offset[rx_bbh_id];
        bbh_rx_sdma_cfg->sdma_chunks = g_bbh_rx_buffers_num[rx_bbh_id];
    }
}

static void bbh_tx_profiles_init(void)
{
    uint8_t tx_bbh_id;
    bbh_tx_bbh_dma_cfg *bbh_tx_dma_cfg;
    bbh_tx_bbh_sdma_cfg *bbh_tx_sdma_cfg;
    bbh_tx_bbh_ddr_cfg *bbh_tx_ddr_cfg;

    g_bbh_tx_dma_profile = (bbh_tx_dma_profile_t *) xrdp_alloc(sizeof(bbh_tx_dma_profile_t));
    g_bbh_tx_sdma_profile = (bbh_tx_sdma_profile_t *) xrdp_alloc(sizeof(bbh_tx_sdma_profile_t));
    g_bbh_tx_ddr_profile = (bbh_tx_ddr_profile_t *) xrdp_alloc(sizeof(bbh_tx_ddr_profile_t));

    for (tx_bbh_id = BBH_TX_ID_FIRST; tx_bbh_id <= BBH_TX_ID_LAST; tx_bbh_id++)
    {
        bbh_tx_dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[tx_bbh_id]);
        bbh_tx_dma_cfg->dmasrc =  g_bbh_tx_sdma_bb_id_per_bbhtx[DMA_TARGET_DMA][tx_bbh_id];
        bbh_tx_dma_cfg->descbase = g_bbh_tx_buffers_offset[DMA_TARGET_DMA][tx_bbh_id];
        bbh_tx_dma_cfg->descsize = g_bbh_tx_buffers_num[DMA_TARGET_DMA][tx_bbh_id];

        bbh_tx_sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[tx_bbh_id]);
        bbh_tx_sdma_cfg->sdmasrc = g_bbh_tx_sdma_bb_id_per_bbhtx[DMA_TARGET_SDMA][tx_bbh_id];
        bbh_tx_sdma_cfg->descbase = g_bbh_tx_buffers_offset[DMA_TARGET_SDMA][tx_bbh_id];
        bbh_tx_sdma_cfg->descsize = g_bbh_tx_buffers_num[DMA_TARGET_SDMA][tx_bbh_id];

        bbh_tx_ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[tx_bbh_id]);
        lookup_bbh_tx_bufsz_by_fpm_bufsz(&p_dpi_cfg->fpm_buf_size, &bbh_tx_ddr_cfg->bufsize);
        bbh_tx_ddr_cfg->byteresul = RES_1B;
        bbh_tx_ddr_cfg->ddrtxoffset = 0;

        /* MIN size = 0x4 - MAX size = 0x40  where to check values?*/
        bbh_tx_ddr_cfg->hnsize0 = 0x20;
        bbh_tx_ddr_cfg->hnsize1 = 0x20;
    }
}

static int skip_bbh_rx_init_dsl_check(bbh_id_e bbh_id)
{
    if (bbh_id == BBH_ID_DSL)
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

    /* TBD63146. Should some BBH, such as DSL have an exclusive viq? */
    cfg.excl_viq = bbh_id;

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

    // enable qm flow control
    rc = ag_drv_bbh_rx_flow_ctrl_qm_en_set(bbh_id, 1);

    rc = rc ? rc : drv_bbh_rx_configuration_set(bbh_id, &cfg);
    rc = rc ? rc : drv_bbh_rx_min_max_pkt_sel_flow_init(bbh_id);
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
    ag_drv_ubus_slv_device_0_base_set(UBUS_SLV_DEVICE_0_BASE_ADDR);
    ag_drv_ubus_slv_device_0_mask_set(UBUS_SLV_DEVICE_0_BASE_MASK);
    ag_drv_ubus_slv_device_1_base_set(UBUS_SLV_DEVICE_1_BASE_ADDR);
    ag_drv_ubus_slv_device_1_mask_set(UBUS_SLV_DEVICE_1_BASE_MASK);
    ag_drv_ubus_slv_device_2_base_set(UBUS_SLV_DEVICE_2_BASE_ADDR);
    ag_drv_ubus_slv_device_2_mask_set(UBUS_SLV_DEVICE_2_BASE_MASK);

    ag_drv_ubus_slv_vpb_base_set(UBUS_SLV_VPB_BASE_ADDR);
    ag_drv_ubus_slv_vpb_mask_set(UBUS_SLV_VPB_BASE_MASK);
    ag_drv_ubus_slv_apb_base_set(UBUS_SLV_APB_BASE_ADDR);
    ag_drv_ubus_slv_apb_mask_set(UBUS_SLV_APB_BASE_MASK);
    ag_drv_ubus_mstr_hyst_ctrl_set(0, 2, 2); // ubus_mstr_id, cmd_space, data_space
    ag_drv_ubus_mstr_hyst_ctrl_set(1, 2, 2); // ubus_mstr_id, cmd_space, data_space

//     ag_drv_ubus_mstr_hyst_ctrl_set(UBUS_MSTR_ID_1, UBUS_MSTR_CMD_SPACE, UBUS_MSTR_DATA_SPACE);
}

static int fpm_init(void)
{
    bdmf_error_t rc;
    bdmf_boolean old_task_num, alc_fre_arb_rr, alc_fst_ack;

#ifdef RUNNER_MPM_SUPPORT
    rc = drv_fpm_data_path_mpm_init(p_dpi_cfg);
#else /* FPM case */
    uint16_t timeout = 0;
    bdmf_boolean reset_req = 1;
    fpm_pool2_intr_sts interrupt_status = FPM_INTERRUPT_STATUS;
    fpm_pool2_intr_msk interrupt_mask = FPM_INTERRUPT_MASK;
    fpm_pool_cfg pool_cfg = {};

    /* pool configurations */
    pool_cfg.fpm_buf_size = FPM_BUF_SIZE_DEFAULT == FPM_BASIC_TOKEN_SIZE_512 ? 0 : 1;
    pool_cfg.pool_base_address = FPM_POOL_BASE_ADDRESS;
    pool_cfg.pool_base_address_pool2 = 0;

    rc = ag_drv_fpm_pool1_xon_xoff_cfg_set(drv_xpm_xon_thld(p_dpi_cfg->fpm_buf_size) / 2,
                                           drv_xpm_xoff_thld(p_dpi_cfg->fpm_buf_size) / 2);

    DPI_TRACE("%d\n", rc);
    rc = rc ? rc : ag_drv_fpm_init_mem_set(1);

    DPI_TRACE("%d\n", rc);
    /* polling until reset is finished */
    while (!rc && reset_req && timeout <= FPM_INIT_TIMEOUT)
    {
        rc = rc ? rc : ag_drv_fpm_init_mem_get(&reset_req);
        xrdp_usleep(FPM_POLL_SLEEP_TIME);
        timeout++;
    }
    if (timeout == FPM_INIT_TIMEOUT)
        rc = BDMF_ERR_INTERNAL;

    DPI_TRACE("%d\n", rc);
    /* enable the fpm pool */
    rc = rc ? rc : ag_drv_fpm_pool1_en_set(1);

    DPI_TRACE("%d\n", rc);
    /* fpm configurations */
    rc = rc ? rc : ag_drv_fpm_pool_cfg_set(&pool_cfg);

    DPI_TRACE("%d\n", rc);
    /* fpm interrupts */
    rc = rc ? rc : ag_drv_fpm_pool1_intr_sts_set(&interrupt_status);
    rc = rc ? rc : ag_drv_fpm_pool1_intr_msk_set(&interrupt_mask);

    /* FPM Driver initialization + Token adjustment */
    rc = rc ? rc : drv_fpm_init(p_dpi_cfg);
#endif

    rc = rc ? rc : ag_drv_fpm_fpm_bb_misc_get(&old_task_num, &alc_fre_arb_rr, &alc_fst_ack);
    old_task_num = 0;

    rc = rc ? rc : ag_drv_fpm_fpm_bb_misc_set(old_task_num, alc_fre_arb_rr, alc_fst_ack);

    DPI_TRACE("%d\n", rc);
    if (rc)
        BDMF_TRACE_ERR("Failed to initialize fpm driver\n");

    return rc;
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

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize sbpm driver\n");

    return rc;
}


static int bbh_tx_lan_init(bbh_id_e bbh_id)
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
    config.rnr_cfg[0].skb_addr = IMAGE_4_DS_TM_BBH_TX_ABS_COUNTER_TABLE_ADDRESS >> 3;
    config.rnr_cfg[0].rnr_src_id = get_runner_idx(ds_tm_runner_image);
    config.rnr_cfg[0].tcont_addr = IMAGE_4_DS_TM_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >>3;
    config.rnr_cfg[0].task_number = IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER;
    config.rnr_cfg[0].ptr_addr = IMAGE_4_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

    config.rnr_cfg[1].skb_addr = IMAGE_3_US_TM_BBH_TX_ABS_COUNTER_TABLE_ADDRESS >> 3;
    config.rnr_cfg[1].rnr_src_id = get_runner_idx(us_tm_runner_image);
    config.rnr_cfg[1].tcont_addr = IMAGE_3_US_TM_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS >>3;
    config.rnr_cfg[1].task_number = IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.rnr_cfg[1].ptr_addr = IMAGE_3_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;

    /* enable per queue task number */
    config.per_q_task.task0 = (g_lan_queue_to_rnr[0].q0 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.per_q_task.task1 = (g_lan_queue_to_rnr[0].q1 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.per_q_task.task2 = (g_lan_queue_to_rnr[1].q0 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.per_q_task.task3 = (g_lan_queue_to_rnr[1].q1 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.per_q_task.task4 = (g_lan_queue_to_rnr[2].q0 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.per_q_task.task5 = (g_lan_queue_to_rnr[2].q1 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.per_q_task.task6 = (g_lan_queue_to_rnr[3].q0 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;
    config.per_q_task.task7 = (g_lan_queue_to_rnr[3].q1 == RNR0) ? IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER : IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER;

    config.lan_queue_cfg.queue_to_rnr = g_lan_queue_to_rnr;
    config.lan_queue_cfg.queue_profile = (bbh_id == BBH_ID_QM_COPY) ? g_bbhtx_qm_queue_profile : g_bbhtx_lan_queue_profile;
    config.lan_queue_cfg.qm_q = (bbh_id == BBH_ID_QM_COPY) ? g_qm_lan_qm_q : g_bbhtx_lan_qm_q;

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

#ifdef RUNNER_MPM_SUPPORT
    config.src_id.fpmsrc = BB_ID_MPM;
#else
    config.src_id.fpmsrc = BB_ID_FPM;
#endif
    config.src_id.sbpmsrc = BB_ID_SBPM;

    config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[bbh_id]);
    config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[bbh_id]);
    config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[bbh_id]);

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

    config.base_addr_low.addr[1] = 0;
    config.base_addr_high.addr[1] = 0;

    rc = drv_bbh_tx_configuration_set(bbh_id, &config);
    max_on_the_fly_reads = (g_max_otf_reads[bbh_id] > config.dma_cfg->descsize) ? config.dma_cfg->descsize : g_max_otf_reads[bbh_id];
    rc = rc ? rc : ag_drv_bbh_tx_dma_max_otf_read_request_set(bbh_id, max_on_the_fly_reads);
    max_on_the_fly_reads = (g_max_otf_reads[bbh_id] > config.sdma_cfg->descsize) ? config.sdma_cfg->descsize : g_max_otf_reads[bbh_id];
    rc = rc ? rc : ag_drv_bbh_tx_sdma_max_otf_read_request_set(bbh_id, max_on_the_fly_reads);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(bbh_id, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE, 0);

#ifdef TM_CORE_LOAD_BALANCING
    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES_PAIRS; i++)
    {
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_q2rnr_set(BBH_TX_ID_LAN, i, g_lan_queue_to_rnr[i].q0, g_lan_queue_to_rnr[i].q1);
    }
#endif

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize bbh_tx driver");

    return rc;
}

#if IS_ENABLED(CONFIG_BCM_XTMCFG)
static int bbh_tx_wan_init(void)
{
    extern int pmc_dsl_power_up(void);
    bbh_tx_config config;
    uint8_t i, max_on_the_fly_reads;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc = BDMF_ERR_OK;
    pd_fifo_base_t dsl_pd_fifo_base[TX_QEUEU_PAIRS] = {};
    bbh_id_e bbh_id;
    uint16_t thread_number, tcont_addr, ptr_addr, skb_addr;

    rc = pmc_dsl_power_up();

    /* init fifo base arrays */
    dsl_pd_fifo_base[0].base0 = 0;
    dsl_pd_fifo_base[0].base1 = dsl_pd_fifo_base[0].base0 + g_dsl_pd_fifo_size[0].size0 + 1;

    for (i = 1; i < TX_QEUEU_PAIRS; i++)
    {
        dsl_pd_fifo_base[i].base0 = dsl_pd_fifo_base[i-1].base1 + g_dsl_pd_fifo_size[i-1].size1 + 1;
        dsl_pd_fifo_base[i].base1 = dsl_pd_fifo_base[i].base0 + g_dsl_pd_fifo_size[i].size0 + 1;
    }

    xrdp_memset(&config, 0, sizeof(bbh_tx_config));
    bbh_id = BBH_TX_ID_DSL;

    config.mac_type = MAC_TYPE_DSL;

    thread_number = IMAGE_3_IMAGE_3_TX_TASK_US_1_THREAD_NUMBER;
    tcont_addr = (IMAGE_3_US_TM_BBH_TX_WAKE_UP_DATA_TABLE_ADDRESS + sizeof(BBH_TX_WAKE_UP_DATA_ENTRY_STRUCT));
    ptr_addr = (IMAGE_3_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS + sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT));
    skb_addr = IMAGE_3_US_TM_DSL_BBH_TX_ABS_COUNTER_TABLE_ADDRESS;

    /* cores which sending PDs */
    config.rnr_cfg[0].rnr_src_id  = get_runner_idx(us_tm_runner_image);
    config.rnr_cfg[0].tcont_addr  = tcont_addr >> 3;
    config.rnr_cfg[0].skb_addr    = skb_addr >> 3;
    config.rnr_cfg[0].task_number = thread_number;
    config.rnr_cfg[0].ptr_addr    = ptr_addr >> 3;

    config.src_id.stsrnrsrc = get_runner_idx(us_tm_runner_image);

    /* priority for transmitting Q */
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_arb_cfg_set(bbh_id, 1);

    config.wan_queue_cfg.pd_fifo_base = dsl_pd_fifo_base;
    config.wan_queue_cfg.pd_fifo_size = g_dsl_pd_fifo_size;
    config.wan_queue_cfg.pd_wkup_threshold = g_dsl_pd_wkup_threshold;

    config.wan_queue_cfg.queue_to_rnr  = g_wan_queue_to_rnr;
    config.wan_queue_cfg.queue_profile = g_wan_queue_profile;
    config.wan_queue_cfg.qm_q          = g_wan_qm_q;
    config.wan_queue_cfg.pd_bytes_threshold_en = 0;
    config.wan_queue_cfg.pd_bytes_threshold = g_lan_pd_bytes_threshold;
    config.wan_queue_cfg.pd_empty_threshold = 1;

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
#ifdef RUNNER_MPM_SUPPORT
    config.src_id.fpmsrc = BB_ID_MPM;
#else
    config.src_id.fpmsrc = BB_ID_FPM;
#endif
    config.src_id.sbpmsrc = BB_ID_SBPM;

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
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_dfifoctrl_set(bbh_id, BBH_TX_DATA_FIFO_SRAM_SIZE, BBH_TX_DATA_FIFO_DDR_SIZE, BBH_TX_DATA_FIFO_SRAM_BASE, 0);

#ifdef AGGREGATION_640
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_general_cfg_set(bbh_id, 1, 1);  /* dsdma , agg640 */
#endif

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize wantype in bbh_tx driver");

    return rc;
}
#endif

static int dma_sdma_init(void)
{
    int dma_id, peripheral_id;
    bdmf_error_t rc = BDMF_ERR_OK;

    for (dma_id = 0; dma_id < DMA_NUM; dma_id++)
    {
        for (peripheral_id = 0; peripheral_id < PERIPHERALS_PER_DMA; peripheral_id++)
        {
            if (g_bbhrx_to_dma[dma_id][peripheral_id])
            {
                rc = rc ? rc : ag_drv_dma_config_num_of_writes_set(dma_id, peripheral_id,
                    g_bbh_rx_buffers_num[g_bbh_rx_buffers_num_index[dma_id][peripheral_id]]);
            }

            if (g_bbhtx_to_dma[dma_id][peripheral_id])
            {
                //  each DMA "sees" each BBH TX twice. one as PSRAM BBH and one as DDR BBH
                rc = rc ? rc :ag_drv_dma_config_target_mem_set(dma_id, peripheral_id * 2, 1, 0);
                rc = rc ? rc :ag_drv_dma_config_target_mem_set(dma_id, peripheral_id * 2 + 1, 1, 1);

                rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, peripheral_id * 2, g_bbh_tx_buffers_num[DMA_TARGET_DMA][peripheral_id]);
                rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, peripheral_id * 2 + 1, g_bbh_tx_buffers_num[DMA_TARGET_SDMA][peripheral_id]);
            }

            rc = rc ? rc : ag_drv_dma_config_u_thresh_set(dma_id, peripheral_id, g_dma_urgent_threshold[dma_id][peripheral_id].into_urgent_threshold,
                g_dma_urgent_threshold[dma_id][peripheral_id].out_of_urgent_threshold);

            rc = rc ? rc : ag_drv_dma_config_pri_set(dma_id, peripheral_id, g_dma_strict_priority[dma_id][peripheral_id].rx_side,
                g_dma_strict_priority[dma_id][peripheral_id].tx_side);
            rc = rc ? rc : ag_drv_dma_config_weight_set(dma_id, peripheral_id, g_dma_rr_weight[dma_id][peripheral_id].rx_side, g_dma_rr_weight[dma_id][peripheral_id].tx_side);
            rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, peripheral_id, g_dma_bb_source[dma_id][peripheral_id].rx_side, g_dma_bb_source[dma_id][peripheral_id].tx_side);
        }

        rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, DMA_DDR_CREDITS, DMA_PSRAM_CREDITS, 1, 1);
        rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id, DMA_DDR_CREDITS, DMA_PSRAM_CREDITS, 0, 0);
        rc = rc ? rc :ag_drv_dma_config_max_otf_set(dma_id, DMA_DDR_BYTES_OTF, DMA_PSRAM_BYTES_OTF);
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
    rnr_regs_cfg_gen_cfg cfg_gen_cfg;
    rnr_quad_general_config_dma_arb_cfg general_config_dma_arb_cfg;
    runner_common_init_cfg_t common_cfg = {};

    drv_rnr_cores_addr_init();

    DPI_TRACE("%d\n", rc);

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
        cfg_gen_cfg.zero_data_mem = 1;
        cfg_gen_cfg.zero_context_mem = 1;
        ag_drv_rnr_regs_cfg_gen_cfg_set(core_index, &cfg_gen_cfg);
    }

    runner_core_mem_finalize();

    drv_qm_update_queue_tables();
    drv_rnr_load_microcode();
    drv_rnr_load_prediction();

    /* scheduler configuration */
    drv_rnr_set_sch_cfg();
    /* image 0, core 0 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_0_runner_image), DRV_RNR_8SP_8RR);
    /* image 1, core 1 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_1_runner_image), DRV_RNR_8SP_8RR);
    /* image 2, core 2 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_2_runner_image), DRV_RNR_8SP_8RR);
    /* image 3, core 3 */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_3_runner_image), DRV_RNR_8SP_8RR);
    /* image 4, core 4 */
    /* Note: core_4 doesn't have processing task, hence use 16SP */
    ag_drv_rnr_regs_cfg_sch_cfg_set(get_runner_idx(image_4_runner_image), DRV_RNR_16SP);

    common_cfg.is_basic = is_basic;
    common_cfg.hnsize0 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[0].hnsize0;
    common_cfg.hnsize1 = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[1].hnsize1;
    common_cfg.rnr_freq = RNR_FREQ_IN_MHZ;
    common_cfg.parser_has_prop_tag = 0;
    common_cfg.psram_dma_base_phys_addr = xrdp_virt2phys(&RU_BLK(PSRAM), 0) + RU_REG_OFFSET(PSRAM, MEMORY_DATA);
    rc = data_path_runner_common_init(&common_cfg, p_dpi_cfg);

    DPI_TRACE("%d\n", rc);
    if (rc)
        return rc;

    for (quad_idx = 0; quad_idx < NUM_OF_RNR_QUAD; quad_idx++)
    {
        drv_rnr_quad_profiling_quad_init(quad_idx);

        /* change dynamic clock threshold in each quad */
        rc = ag_drv_rnr_quad_general_config_dma_arb_cfg_get(quad_idx, &general_config_dma_arb_cfg);
        general_config_dma_arb_cfg.ddr_congest_threshold   = RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD;
        general_config_dma_arb_cfg.psram_congest_threshold = RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD;
        rc = rc ? rc : ag_drv_rnr_quad_general_config_dma_arb_cfg_set(quad_idx, &general_config_dma_arb_cfg);

        /* extend PSRAM slave tokens to 8 */
        for (ubus_slave_idx = 16; ubus_slave_idx < 20; ubus_slave_idx++)
        {
            rc = rc ? rc : ag_drv_rnr_quad_ext_flowctrl_config_token_val_set(quad_idx, ubus_slave_idx, 8);
        }

        if (rc)
            break;
    }
    DPI_TRACE("%d\n", rc);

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

    xrdp_memset(&cfg, 0, sizeof(dsptchr_config));

    /* reset dispatcher credit for all queues */
    for (i = 0; i < DSPTCHR_VIRTUAL_QUEUE_NUM; ++i)
        rc = rc ? rc : ag_drv_dsptchr_credit_cnt_set(i, 0);

    if (rc)
        return rc;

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

    /* normal VIQs for bbh-rx LAN3 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_3, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX3_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx LAN4 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_4, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX4_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx LAN5 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_5, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX5_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx LAN6 2P5G */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_6, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX6_2P5G_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx LAN7 5G */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_BBH_7, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_LAN_RX7_5G_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* normal VIQs for bbh-rx DSL */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, BB_ID_RX_DSL, dsptchr_viq_bbh_target_addr_normal,
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_BBH_DSL_RX_NORMAL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);

    /* All normal VIQs for BBH_RX should be added before exclusive VIQ, because the dispatcher_runner_group setting assume normal
     * VIQs for BBH_RX are grouped contiguously.
     */
    /* TBD63146 - no exclusive VIQs currently defined */

    /* VIQ for CPU_TX egress */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_1_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_1_IMAGE_1_CPU_TX_0_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_EGRESS, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for CPU_TX forward */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_tx_runner_image),
        (IMAGE_1_CPU_TX_INGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_1_IMAGE_1_CPU_TX_1_THREAD_NUMBER << 12), dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_TX_FORWARD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for TX Mirroring - Initialized for US */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(us_tm_runner_image),
        ((IMAGE_3_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_IMAGE_3_TX_TASK_US_0_THREAD_NUMBER << 12)), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING_US, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for mirroring TX DS */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(ds_tm_runner_image),
        (IMAGE_4_TX_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_4_IMAGE_4_TX_TASK_DS_0_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_TX_MIRRORING_DS, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#if !defined(CONFIG_CPU_RX_FROM_XPM)
    /* VIQ for CPU_RX_copy */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_rx_runner_image),
        (IMAGE_4_CPU_RX_COPY_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_4_IMAGE_4_CPU_RX_COPY_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_RX_COPY, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#else
    /* VIQ for CPU_RX_CSO */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(cpu_rx_runner_image),
        (IMAGE_4_CPU_RX_CSO_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_4_IMAGE_4_CPU_RX_CSO_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
        dsptchr_viq_delayed, DISP_REOR_VIQ_CPU_RX_CSO, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif

    /* VIQ for MULTICAST */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(reprocessing_mcast_runner_image),
        (IMAGE_0_REPROCESSING_MCAST_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_0_IMAGE_0_REPROCESSING_MCAST_THREAD_NUMBER << 12), dsptchr_viq_dest_disp,
        dsptchr_viq_delayed, DISP_REOR_VIQ_REPROCESSING_MCAST, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_EXCLUS_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
    
    /* VIQ for DHD_RX_COMPLETE_ALL */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        (IMAGE_3_DHD_RX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_IMAGE_3_DHD_RX_COMPLETE_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_RX_COMPLETE_ALL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* All Rx Complete tasks shares the same DHD_RX_COMPLETE_ALL*/

    /* Common VIQ for DHD Mirroring */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_tx_post_runner_image),
        (IMAGE_2_DHD_MIRRORING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_2_IMAGE_2_DHD_TX_POST_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_MIRRORING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for DHD_TX_COMPLETE_ALL */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(dhd_complete_runner_image),
        (IMAGE_3_DHD_TX_COMPLETE_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_3_IMAGE_3_DHD_TX_COMPLETE_0_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_DHD_TX_COMPLETE_ALL, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* All Tx Complete tasks shares the same DHD_TX_COMPLETE_ALL*/

    if (p_dpi_cfg->number_of_service_queues)
    {
        /* VIQ for SERVICE QUEUES */
        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(service_queues_runner_image),
            (IMAGE_0_SQ_TM_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_0_IMAGE_0_SERVICE_QUEUES_THREAD_NUMBER << 12), dsptchr_viq_dest_reor,
            dsptchr_viq_delayed, DISP_REOR_VIQ_SERVICE_QUEUES, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(service_queues_runner_image),
            IMAGE_0_SERVICE_QUEUES_AQM_TIMER_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_0_IMAGE_0_GENERAL_TIMER_THREAD_NUMBER << 12, dsptchr_viq_dest_reor,
            dsptchr_viq_delayed, DISP_REOR_VIQ_SERVICE_QUEUES_AQM_TIMER, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ, DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
    }

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* VIQ for Speed Test TX - UDP Generator (iperf3 TX / udp_spdt send / spdsvc generator) */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(spdsvc_gen_runner_image),
        (IMAGE_4_SPDSVC_GEN_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3) | (IMAGE_4_IMAGE_4_SPDSVC_GEN_THREAD_NUMBER << 12),
        dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_SPDSVC_GEN, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

#ifdef TCP_SPDTEST_C_CODE
    /* VIQ for TCPSPDTEST Upload  */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_upload_engine_runner_image),
      (IMAGE_4_TCPSPDTEST_UPLOAD_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_THREAD_NUMBER << 12),
    dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TCPSPDTEST_UPLOAD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* VIQ for TCPSPDTEST Download  */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_download_engine_runner_image),
      (IMAGE_4_TCPSPDTEST_DOWNLOAD_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER << 12),
    dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TCPSPDTEST_DOWNLOAD, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#else
    /* VIQ for TCPSPDTEST Download  */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_engine_runner_image),
      (IMAGE_4_TCPSPDTEST_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_TCPSPDTEST_THREAD_NUMBER << 12),
    dsptchr_viq_dest_reor, dsptchr_viq_delayed, DISP_REOR_VIQ_TCPSPDTEST, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);
#endif
#endif

    /* VIQ for COMMON_REPROCESSING (currently in use for TCP/UDP Speed test and AQM) */
    /* VIQ destination is dispatcher */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init, &egress_congs_init, get_runner_idx(tcpspdtest_engine_runner_image),
        (IMAGE_4_COMMON_REPROCESSING_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 | IMAGE_4_IMAGE_4_COMMON_REPROCESSING_THREAD_NUMBER << 12),
        dsptchr_viq_dest_disp, dsptchr_viq_delayed, DISP_REOR_VIQ_COMMON_REPROCESSING, DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
        DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* configure all rnr groups */
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        /* setting group 0 - processing */
        if (IS_PROCESSING_RUNNER_IMAGE(core_index))
        {
            uint32_t number_of_processing_tasks_mask[] = {
                (1 << RDD_IMAGE_0_PROCESSING_7_TASKS_PACKET_BUFFER_SIZE) - 1, (1 << RDD_IMAGE_1_PROCESSING_8_TASKS_PACKET_BUFFER_SIZE) - 1,
                (1 << RDD_IMAGE_2_PROCESSING_8_TASKS_PACKET_BUFFER_SIZE) - 1, (1 << RDD_IMAGE_3_PROCESSING_4_TASKS_PACKET_BUFFER_SIZE) - 1,
                0 };

            /* base address should stay 0 - packet buffer placed manually to 8*sizeof(PACKET_BUFFER_STRUCT) */
            rc = drv_dis_reor_rnr_group_init(&cfg, 0, core_index,
                                             number_of_processing_tasks_mask[core_index] << 8,
                                             offsetof(PACKET_BUFFER_STRUCT, processing_rx_descriptor) >> 3,
                                             sizeof(PACKET_BUFFER_STRUCT) >> 3);
            if (rc)
                return rc;
        }
        /* setting group 1 - multicast */
        if (rdp_core_to_image_map[core_index] == processing_mcast_runner_image)
        {
            rc = drv_dis_reor_rnr_group_init(&cfg, 1, core_index, (1<< IMAGE_0_IMAGE_0_MULTICAST0_THREAD_NUMBER) | (1<< IMAGE_0_IMAGE_0_MULTICAST1_THREAD_NUMBER),
                offsetof(PACKET_BUFFER_STRUCT, processing_rx_descriptor) >> 3, sizeof(PACKET_BUFFER_STRUCT) >> 3);
            if (rc)
                return rc;
        }
    }

    /* mapping viq to rnr group */
    cfg.rnr_grp_num = 2;
    cfg.dsptchr_rnr_group_list[0].queues_mask = ((1 << BBH_ID_NUM) - 1) | (1 << DISP_REOR_VIQ_CPU_TX_FORWARD);

    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_COMMON_REPROCESSING);
    cfg.dsptchr_rnr_group_list[0].queues_mask |= (1 << DISP_REOR_VIQ_DHD_RX_COMPLETE_ALL);
    cfg.dsptchr_rnr_group_list[1].queues_mask |= (1 << DISP_REOR_VIQ_REPROCESSING_MCAST);

    // TBD63146/4912 cfg.dsptchr_rnr_group_list[1].queues_mask = (1 << DISP_REOR_VIQ_BBH_DSL_RX_NORMAL); /* should be changed to a PFC VIQ */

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

static int qm_init(void)
{
    uint32_t addr_hi, addr_lo;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc;
    qm_rnr_group_cfg rnr_group_cfg = {};
    qm_q_context queue_cfg = {};
    uint32_t idx = 0;
    qm_drop_counters_ctrl drop_ctrl = {};
    uint32_t masks[4] = {};
    uint8_t bb_ids[] = {BB_ID_RX_BBH_0, BB_ID_RX_BBH_1, BB_ID_RX_BBH_2, BB_ID_RX_BBH_3,
                        BB_ID_RX_BBH_4, BB_ID_RX_BBH_5, BB_ID_RX_BBH_6, BB_ID_RX_BBH_7};

    qm_init_cfg init_cfg =
    {
        .is_close_agg_disable = 0,     /* TRUE=close aggregation timers are disable */
        .is_counters_read_clear = 1,   /* TRUE=read-clear counter access mode */
        .is_drop_counters_enable = 1,  /* TRUE=drop counters enable. FALSE=max occupancy holder */
        .ddr_sop_offset = {RDD_DDR_SOP_OFFSET0, RDD_DDR_SOP_OFFSET1}      /* DDR SoP offsets profile0 - everything except multicast , profile1 - for multicast, */
    };

    ag_drv_qm_qm_ddr_spare_room_set(0, RDD_DDR_SOP_OFFSET0, 0);
    ag_drv_qm_qm_ddr_spare_room_set(1, RDD_DDR_SOP_OFFSET1, 0);
#if defined(CONFIG_CPU_RX_FROM_XPM)
    ag_drv_qm_qm_ddr_spare_room_set(2, BCM_DCACHE_ALIGN(BCM_PKT_PYLD_OFFSET), BCM_PKT_TAILROOM);
#endif

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);

    init_cfg.fpm_base = (addr_hi << 24) | (addr_lo >> 8); /* in 256B resolution */
    init_cfg.fpm_buf_size = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_ID_FIRST].bufsize - RDD_BUF_SIZE_0;

#if defined(POOLNUM_ENHANCEMENT)
    init_cfg.token_size = p_dpi_cfg->fpm_buf_size;

    init_cfg.pool_token_num[0] = drv_xpm_get_token_num_by_pool(0);
    init_cfg.pool_token_num[1] = drv_xpm_get_token_num_by_pool(1);
    init_cfg.pool_token_num[2] = drv_xpm_get_token_num_by_pool(2);
    init_cfg.pool_token_num[3] = drv_xpm_get_token_num_by_pool(3);
#endif

    rc = drv_qm_init(&init_cfg);
    rc = rc ? rc : drv_qm_system_init(p_dpi_cfg);

    // enable ingress port X flow control
    for (idx = 0; idx < sizeof(bb_ids); idx++)
        rc = rc ? rc : ag_drv_qm_port_cfg_set(idx, 1, 0, bb_ids[idx]);

    // enable all US DS queues for flow control (128bit span across 4 dword in reverse dword order)
    for (idx = drv_qm_get_us_start(); idx < drv_qm_get_sq_start(); idx++ )
        masks[3-((idx>>5)&3)] |= 1UL << (idx & 0x1f);
    for (idx = 0; idx < 4; idx++)
        rc = rc ? rc : ag_drv_qm_fc_queue_mask_set(idx, masks[idx]);

    rc = rc ? rc : qm_basic_config_init();

    /* Initializing DQM before any of QM's queues */
    rc = rc ? rc : dqm_init(p_dpi_cfg, g_bbh_tx_ddr_profile);

    queue_cfg.wred_profile = 1;        /* WRED profile */
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_WAN; /* Copy decision profile */
    /* TODO! See if we need to adjust usergroup setting */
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
    queue_cfg.spare_room_0 = 0;        /* uses this headroom/tailroom profile if PD SOP=0 */
    queue_cfg.spare_room_1 = 1;        /* uses this headroom/tailroom profile if PD SOP=1 */

    /* Initialize US queues */
    for (idx = drv_qm_get_us_start(); idx <= drv_qm_get_us_end(); idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
    }

    /* Initialize DS queues */
    /* TODO! See if we need to adjust usergroup setting */
    queue_cfg.fpm_ug = FPM_DS_UG;      /* FPM UG */
    /* set disable copy_to_ddr and enable aggregation by default. */
    queue_cfg.copy_to_ddr = 0;         /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = 0; /* TRUE=Disable aggregation */
    for (idx = drv_qm_get_ds_start(0); idx <= drv_qm_get_ds_end(0); idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
    }

    if (p_dpi_cfg->number_of_service_queues)
    {
        rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_get(&drop_ctrl);
        drop_ctrl.same_sec_lvl_bit_agg_en = 1;
        rc = rc ? rc : ag_drv_qm_drop_counters_ctrl_set(&drop_ctrl);

        queue_cfg.copy_to_ddr = 0;                      /* TRUE=Force copy to DDR */
        queue_cfg.aggregation_disable = 0;              /* TRUE=Disable aggregation */

        for (idx = drv_qm_get_sq_start(); idx <= drv_qm_get_sq_end(); idx++)
        {
#if defined(CONFIG_CPU_RX_FROM_XPM)
            queue_cfg.spare_room_0 = 0; /* use profile 0 for non CPU */
            queue_cfg.spare_room_1 = 2; /* use profile 2 for CPU_RX */
#endif
            rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
        }
    }

    queue_cfg.spare_room_1 = 1;
    queue_cfg.fpm_ug = FPM_ALL_PASS_UG;  /* FPM UG */
    queue_cfg.wred_profile = 0;
    queue_cfg.copy_to_ddr = 0;           /* TRUE=Force copy to DDR */
    queue_cfg.aggregation_disable = 1;   /* TRUE=Disable aggregation */
    for (idx = QM_QUEUE_MAX_DYNAMIC_QUANTITY; idx <= QM_QUEUE_LAST; idx++)
    {
        if (data_path_if_skip_qm_cfg(idx))
        {
            continue;
        }
        rc = rc ? rc : drv_qm_queue_config(idx, &queue_cfg);
        rc = rc ? rc : drv_qm_queue_enable(idx);
    }

    /* configure params for DHD_TX_POST queue - DHD CPU queues are standard and configured above*/
    queue_cfg.copy_to_ddr = 1;
    queue_cfg.fpm_ug = FPM_WLAN_UG;
    queue_cfg.exclusive_priority = 1;

    queue_cfg.spare_room_0 = 0;
    queue_cfg.spare_room_1 = 1;

    for (idx = 0; idx < 3; idx++)
    {
        rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_DHD_TX_POST_0 + idx, &queue_cfg);
        rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_DHD_TX_POST_0 + idx);
    }

    queue_cfg.fpm_ug = FPM_ALL_PASS_UG;       /* FPM UG */
    queue_cfg.copy_to_ddr = 0;           /* TRUE=Force copy to DDR */
    queue_cfg.ddr_copy_disable = 0;
    queue_cfg.spare_room_0 = 0;
    queue_cfg.spare_room_1 = 1;
    /* -------------------------------- */

    /* configure WRED profile for CPU_RX queue */
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 1;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW;
    queue_cfg.ddr_copy_disable = 0;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX);

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
    queue_cfg.ddr_copy_disable = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_NORMAL, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_NORMAL);

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
    queue_cfg.ddr_copy_disable = 0;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_EXCLUSIVE, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_EXCLUSIVE);

    queue_cfg.exclusive_priority = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_CPU_RX_COPY_GDX, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_CPU_RX_COPY_GDX);
    queue_cfg.exclusive_priority = 0;
#else
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW;
    queue_cfg.ddr_copy_disable = 0;
    rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_NORMAL, queue_cfg, 2, 2, 0);

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 1;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_LOW;
    queue_cfg.ddr_copy_disable = 0;
    rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_EXCLUSIVE, queue_cfg, 2, 2, 0);
    rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_GDX, queue_cfg, 2, 2, 0);

    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
    queue_cfg.ddr_copy_disable = 1;
    rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_CSO_NORMAL, queue_cfg, 2, 2, 1);

    queue_cfg.exclusive_priority = 1;
    rc = rc ? rc : drv_qm_set_cpu_rx_from_xpm(QM_QUEUE_CPU_RX_CSO_GDX, queue_cfg, 2, 2, 1);
    queue_cfg.exclusive_priority = 0;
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
    queue_cfg.fpm_ug = FPM_ALL_PASS_UG; /* Unlimited FPM UG, as we assume that pktgen tasks won't work in parallel with
                                           other tasks */
    queue_cfg.copy_to_ddr = 0;
    queue_cfg.aggregation_disable = 1;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.ddr_copy_disable = 1;
#ifndef TCP_SPDTEST_C_CODE
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_TCPSPDTEST, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_TCPSPDTEST);
#else
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_TCPSPDTEST_DOWNLOAD, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_TCPSPDTEST_DOWNLOAD);

    queue_cfg.aggregation_disable = 1;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.ddr_copy_disable = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_TCPSPDTEST_UPLOAD, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_TCPSPDTEST_UPLOAD);
#endif
    queue_cfg.copy_to_ddr = 1;
    queue_cfg.ddr_copy_disable = 0;
    queue_cfg.aggregation_disable = 1;
    queue_cfg.wred_profile = 0; /* WRED profile irrelevant in case queue has exclusive_priority */
    queue_cfg.exclusive_priority = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_PKTGEN_REPROCESSING, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_PKTGEN_REPROCESSING);

    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_to_ddr = 0;
    queue_cfg.ddr_copy_disable = 1;
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_SPDSVC_ANALYZER, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_SPDSVC_ANALYZER);
#endif
    queue_cfg.wred_profile = QM_WRED_PROFILE_CPU_RX;
    queue_cfg.ddr_copy_disable = 1;
    queue_cfg.exclusive_priority = 0;
    queue_cfg.copy_dec_profile = QM_COPY_DEC_PROFILE_HIGH;
    queue_cfg.aggregation_disable = 1;
    rc = rc ? rc : drv_qm_queue_config(QM_QUEUE_REPROC_IPTV, &queue_cfg);
    rc = rc ? rc : drv_qm_queue_enable(QM_QUEUE_REPROC_IPTV);

    /* ds group 0 */
    rnr_group_cfg.start_queue = drv_qm_get_ds_start(0);
    rnr_group_cfg.end_queue = drv_qm_get_ds_end(0);
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_DS_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(ds_tm_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_0, &rnr_group_cfg);

    /* us - group 1 (update fifo task) */
    rnr_group_cfg.start_queue = drv_qm_get_us_start();
    rnr_group_cfg.end_queue = drv_qm_get_us_end();
    rnr_group_cfg.pd_fifo_base = (IMAGE_3_US_TM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_3_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(us_tm_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_3_IMAGE_3_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_1, &rnr_group_cfg);

    /* Multicast reprocessing - group 4 */
    rnr_group_cfg.start_queue = QM_QUEUE_REPROC_IPTV;
    rnr_group_cfg.end_queue = QM_QUEUE_REPROC_IPTV;
    rnr_group_cfg.pd_fifo_base = (IMAGE_0_REPROCESSING_MCAST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_0_IMAGE_0_REPROCESSING_MCAST_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_0_REPROCESSING_MCAST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(reprocessing_mcast_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_4, &rnr_group_cfg);
    
#if defined(SCORE_SUPPORT)
    rnr_group_cfg.start_queue = QM_QUEUE_DATA_TRACE;
    rnr_group_cfg.end_queue = QM_QUEUE_DATA_TRACE;
    rnr_group_cfg.pd_fifo_base = (IMAGE_1_DATA_TRACE_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_1_IMAGE_1_DATA_TRACE_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_1_DATA_TRACE_UPDATE_FIFO_TABLE_ADDRESS >> 3);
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
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_CPU_RX_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_CPU_RX_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_CPU_RX_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_3, &rnr_group_cfg);

    /* cpu - group 6 (cpu_rx_copy fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX_COPY_NORMAL; /* 3 queues for CPU RX COPY*/
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX_COPY_GDX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_CPU_RX_COPY_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_CPU_RX_COPY_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_CPU_RX_COPY_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_6, &rnr_group_cfg);
#else
    /* cpu - group 3 (cpu_rx_cso fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX_CSO_NORMAL; /* 3 queues for CPU RX COPY*/
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX_CSO_GDX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_CPU_RX_CSO_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_CPU_RX_CSO_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_CPU_RX_CSO_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_3, &rnr_group_cfg);

    /* cpu - group 6 (cpu_rx fifo task) TODO: will rename queues names ones the cpu_rx_copy task will be obsolete */
    rnr_group_cfg.start_queue = QM_QUEUE_CPU_RX_NORMAL; /* 3 queues for CPU RX */
    rnr_group_cfg.end_queue = QM_QUEUE_CPU_RX_GDX;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_CPU_RX_XPM_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_CPU_RX_THREAD_NUMBER;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_CPU_RX_XPM_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(cpu_rx_runner_image);
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_6, &rnr_group_cfg);
#endif

    /* dhd tx post - group 7 (dhd tx post and cpu tx post fifo task) */
    rnr_group_cfg.start_queue = QM_QUEUE_DHD_TX_POST_0; /* DHD TX group */
    rnr_group_cfg.end_queue = QM_QUEUE_DHD_TX_POST_2;
    rnr_group_cfg.pd_fifo_base = (IMAGE_2_DHD_TX_POST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_2_DHD_TX_POST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(dhd_tx_post_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_2_IMAGE_2_DHD_TX_POST_UPDATE_FIFO_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_7, &rnr_group_cfg);

    /* Recycle buffers transmitted from ABS address and discarded by QM.
     * This feature is supported for speed service and for AQM.
     * Note: Re-evaluate when CPU TX from ABS address is implemented.
     */
    rnr_group_cfg.start_queue = QM_QUEUE_TX_ABS_RECYCLE;
    rnr_group_cfg.end_queue = QM_QUEUE_PKTGEN_REPROCESSING;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_COMMON_REPROCESSING_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_COMMON_REPROCESSING_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(common_reprocessing_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_COMMON_REPROCESSING_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_10, &rnr_group_cfg);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* Spdsvc analyzer fifo task - group 8 */
    rnr_group_cfg.start_queue = QM_QUEUE_SPDSVC_ANALYZER;
    rnr_group_cfg.end_queue = QM_QUEUE_SPDSVC_ANALYZER;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_SPDSVC_ANALYZER_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(spdsvc_analyzer_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_SPDSVC_ANALYZER_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_8, &rnr_group_cfg);

#ifdef TCP_SPDTEST_C_CODE
     /* Spdtst download update fifo task - group 11 */
    rnr_group_cfg.start_queue = QM_QUEUE_TCPSPDTEST_DOWNLOAD;
    rnr_group_cfg.end_queue = QM_QUEUE_TCPSPDTEST_DOWNLOAD;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(tcpspdtest_download_engine_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_11, &rnr_group_cfg);

     /* Spdtst upload update fifo task - group 15 qm_rnr_group_15  Group number 15. Is it correct ? */     
    rnr_group_cfg.start_queue = QM_QUEUE_TCPSPDTEST_UPLOAD;
    rnr_group_cfg.end_queue = QM_QUEUE_TCPSPDTEST_UPLOAD;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(tcpspdtest_upload_engine_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_15, &rnr_group_cfg); 
#else     /* Spdtst update fifo task - group 11 */
     /* Spdtst fifo task - group 11 */
    rnr_group_cfg.start_queue = QM_QUEUE_TCPSPDTEST;
    rnr_group_cfg.end_queue = QM_QUEUE_TCPSPDTEST;
    rnr_group_cfg.pd_fifo_base = (IMAGE_4_TCPSPDTEST_PD_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_4;
    rnr_group_cfg.upd_fifo_base = (IMAGE_4_TCPSPDTEST_UPDATE_FIFO_TABLE_ADDRESS >> 3);
    rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
    rnr_group_cfg.rnr_bb_id = get_runner_idx(tcpspdtest_engine_runner_image);
    rnr_group_cfg.rnr_task = IMAGE_4_IMAGE_4_TCPSPDTEST_THREAD_NUMBER;
    rnr_group_cfg.rnr_enable = 1;
    rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_11, &rnr_group_cfg);
#endif
#endif

    /* Provision QM to re-queue discarded ABS PDs to QM_QUEUE_TX_ABS_RECYCLE queue */
    rc = rc ? rc : ag_drv_qm_global_cfg_abs_drop_queue_set(QM_QUEUE_TX_ABS_RECYCLE, 1);

    /* service queues */
    if (p_dpi_cfg->number_of_service_queues)
    {
        rnr_group_cfg.start_queue = drv_qm_get_sq_start();
        rnr_group_cfg.end_queue = drv_qm_get_sq_end();
        rnr_group_cfg.pd_fifo_base = (IMAGE_0_SQ_TM_PD_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.pd_fifo_size = qm_pd_fifo_size_2;
        rnr_group_cfg.upd_fifo_base = (IMAGE_0_SQ_TM_UPDATE_FIFO_TABLE_ADDRESS >> 3);
        rnr_group_cfg.upd_fifo_size = qm_update_fifo_size_8;
        rnr_group_cfg.rnr_bb_id = get_runner_idx(service_queues_runner_image);
        rnr_group_cfg.rnr_task = IMAGE_0_IMAGE_0_SERVICE_QUEUES_THREAD_NUMBER;
        rnr_group_cfg.rnr_enable = 1;
        rc = rc ? rc : ag_drv_qm_rnr_group_cfg_set(qm_rnr_group_9, &rnr_group_cfg);
    }

    /* Asaf indicated this is necessary for CPU RX COPY. Need to understand better. */
    rc = rc ? rc : ag_drv_qm_global_cfg2_bbhtx_fifo_addr_set(0, 8);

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
    unimac_rdp_control my_unimac_rdp_control;

    for (idx = XUMAC0_ID; idx <= XUMAC_ID_LAST; idx++)
    {
        ag_drv_unimac_rdp_control_get(idx, &my_unimac_rdp_control);
        my_unimac_rdp_control.xib_tx_en = 1;
        my_unimac_rdp_control.xib_rx_en = 1;
        ag_drv_unimac_rdp_control_set(idx, &my_unimac_rdp_control);
    }

    for (idx = 0; idx < UNIMAC_ID_NUM; idx++)
    {
        rc = rc ? rc : ag_drv_unimac_misc_unimac_top_unimac_misc_unimac_ext_cfg1_get(idx, &max_pkt_size, &rxfifo_congestion_threshold);
        rc = rc ? rc : ag_drv_unimac_misc_unimac_top_unimac_misc_unimac_ext_cfg1_set(idx, p_dpi_cfg->max_pkt_size, rxfifo_congestion_threshold);
        rc = rc ? rc : ag_drv_unimac_rdp_frm_length_set(idx, p_dpi_cfg->max_pkt_size);
    }

    return rc;
}




#ifdef CONFIG_BRCM_QEMU
#define RC_APPEND( args... ) { if (!rc) rc = args ; }

static int clock_gate_en(void)
{
  uint8_t i;
  uint8_t my_index;
  int rc = 0;

  bac_if_bacif_block_bacif_configurations_clk_gate_cntrl  bacif_clk_gate_cntrl;
  bbh_rx_general_configuration_clk_gate_cntrl             bbh_rx_clk_gate_cntrl;
  bbh_tx_common_configurations_clk_gate_cntrl             bbh_tx_clk_gate_cntrl;
  dsptchr_reorder_cfg_clk_gate_cntrl                      dsp_clk_gate_cntrl;
  dma_config_clk_gate_cntrl                               dma_clk_gate_cntrl;
//  psram_configurations_clk_gate_cntrl                     psram_clk_gate_cntrl;
//  sbpm_regs_sbpm_clk_gate_cntrl                           sbpm_clk_gate_cntrl;
//  qm_dma_qm_dma_config_clk_gate_cntrl dma_qm_dma_config_clk_gate_cntrl;
//  qm_bbh_tx_qm_bbhtx_common_configurations_clk_gate_cntrl bbh_tx_qm_bbhtx_common_configurations_clk_gate_cntrl;
//  qm_clk_gate_clk_gate_cntrl                              qm_clk_gate_clk_gate_cntrl_inst;
  int rand_timer_val;


  for (i = 0; i < BACIF_ID_NUM; i++) {
    rand_timer_val = 8675309;
    rand_timer_val = rand_timer_val & 0xff;
    if (rand_timer_val<20) { rand_timer_val = rand_timer_val + 20; }   // min size is 20 clocks
    DPI_TRACE("BACIF rand_timer_val= %d \n",rand_timer_val);

    RC_APPEND(ag_drv_bac_if_bacif_block_bacif_configurations_clk_gate_cntrl_get(i, &bacif_clk_gate_cntrl));
    bacif_clk_gate_cntrl.bypass_clk_gate = 0;
    bacif_clk_gate_cntrl.timer_val        = rand_timer_val;
    RC_APPEND(ag_drv_bac_if_bacif_block_bacif_configurations_clk_gate_cntrl_set(i, &bacif_clk_gate_cntrl));
  }


  for (i = 0; i < BBH_ID_NUM-1; i++) {

    my_index = i;

    DPI_TRACE("bbh_rx clock_gate_en : my_index = %d \n",my_index);
//    if (my_index == BBH_ID_5 || my_index == BBH_ID_6 || my_index == BBH_ID_7) {
//        DPI_TRACE("skip bbh_rx clock_gate for port %d \n",i);
//        continue;
//    } // port5 does not exist in 660

//   if (my_index > BBH_ID_5) { my_index = my_index -3; }  // beause of the skip

    rand_timer_val = 0x98675309;
    rand_timer_val = rand_timer_val & 0xff;
    if (rand_timer_val<20) { rand_timer_val = rand_timer_val + 20; }   // min size is 20 clocks
    DPI_TRACE("BBHRx rand_timer_val= %d \n",rand_timer_val);

    RC_APPEND(ag_drv_bbh_rx_general_configuration_clk_gate_cntrl_get(my_index, &bbh_rx_clk_gate_cntrl));
    bbh_rx_clk_gate_cntrl.bypass_clk_gate = 0;
    bbh_rx_clk_gate_cntrl.timer_val       = rand_timer_val;
    RC_APPEND(ag_drv_bbh_rx_general_configuration_clk_gate_cntrl_set(my_index, &bbh_rx_clk_gate_cntrl));
  }




  for (i = 0; i < BBH_TX_ID_NUM-1; i++) {
    rand_timer_val = 0x78675309;
    rand_timer_val = rand_timer_val & 0xff;
    if (rand_timer_val<20) { rand_timer_val = rand_timer_val + 20; }   // min size is 20 clocks
    DPI_TRACE("BBHTX rand_timer_val= %d \n",rand_timer_val);

    RC_APPEND(ag_drv_bbh_tx_common_configurations_clk_gate_cntrl_get(i, &bbh_tx_clk_gate_cntrl));
    bbh_tx_clk_gate_cntrl.bypass_clk_gate = 0;
    bbh_tx_clk_gate_cntrl.timer_val       = rand_timer_val;
    RC_APPEND(ag_drv_bbh_tx_common_configurations_clk_gate_cntrl_set(i, &bbh_tx_clk_gate_cntrl));
  }




  rand_timer_val = 0x58675309;
  rand_timer_val = rand_timer_val & 0xff;
  if (rand_timer_val<20) { rand_timer_val = rand_timer_val + 20; }   // min size is 20 clocks
  DPI_TRACE("DISP rand_timer_val= %d \n",rand_timer_val);

  RC_APPEND(ag_drv_dsptchr_reorder_cfg_clk_gate_cntrl_get(&dsp_clk_gate_cntrl));
  dsp_clk_gate_cntrl.bypass_clk_gate  = 0;
  dsp_clk_gate_cntrl.timer_val        = rand_timer_val;
  RC_APPEND(ag_drv_dsptchr_reorder_cfg_clk_gate_cntrl_set(&dsp_clk_gate_cntrl));




  for (i = 0; i < DMA_NUM; i++) {
    rand_timer_val = 0x38675309;
    rand_timer_val = rand_timer_val & 0xff;
    if (rand_timer_val<20) { rand_timer_val = rand_timer_val + 20; }   // min size is 20 clocks
    DPI_TRACE("DMA rand_timer_val= %d \n",rand_timer_val);

    RC_APPEND(ag_drv_dma_config_clk_gate_cntrl_get(i, &dma_clk_gate_cntrl));
    dma_clk_gate_cntrl.bypass_clk_gate  = 0;
    dma_clk_gate_cntrl.timer_val        = rand_timer_val;
    RC_APPEND(ag_drv_dma_config_clk_gate_cntrl_set(i, &dma_clk_gate_cntrl));
  }

  return rc;
}

#endif



static void rdp_block_enable(void)
{
#if defined(CONFIG_BRCM_QEMU)
    unimac_rdp_command_config cmd;
    uint8_t idx;
#endif
    qm_enable_ctrl qm_enable = {
        .fpm_prefetch_enable = 1,
        .reorder_credit_enable = 1,
        .dqm_pop_enable = 1,
        .rmt_fixed_arb_enable = 1,
        .dqm_push_fixed_arb_enable = 1
    };

    dsptchr_reorder_cfg_dsptchr_reordr_cfg reorder;

    bdmf_error_t rc = BDMF_ERR_OK;
#ifndef RDP_SIM
#if !defined(CONFIG_BRCM_QEMU)
    bdmf_boolean rdy = 0;
    bdmf_boolean bsy = 0;
    uint16_t init_offset = 0;
    uint16_t base_addr = 0;

    DPI_TRACE("%d\n", rc);
    /* enable BBH_RX */
    while ((rc == BDMF_ERR_OK) && (rdy == 0))
    {
        rc = ag_drv_sbpm_regs_init_free_list_get(&base_addr, &init_offset, &bsy, &rdy);
        /* hopefully 200usec sleep is good enough for SBPM list init */
        xrdp_usleep(200);
    }
#endif
#endif

    DPI_TRACE("%d\n", rc);
    /* enable DISP_REOR */
    /* coverity[dead_error_line:SUPPRESS] */
    rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_get(&reorder);
    reorder.disp_enable = 1;
    reorder.auto_init_en = 1;
    reorder.tsk_free_num_place = 1;

    reorder.dsptch_sm_enh_mod = 1;
    rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_set(&reorder);

#if !defined(RDP_SIM)
    /* wait for auto init to complete */
    do
    {
        rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_get(&reorder);
    } while (!rc && reorder.auto_init_en == 1);
#endif

#if defined(CONFIG_BRCM_QEMU)
    DPI_TRACE("%d\n", rc);
    for (idx = 0; idx < UNIMAC_ID_NUM; idx++)
    {
        rc = rc ? rc : ag_drv_unimac_rdp_command_config_get(idx, &cmd);
        cmd.rx_ena = 1;
        cmd.tx_ena = 1;
        cmd.cntl_frm_ena = 1;
        cmd.runt_filter_dis = 1;
        rc = rc ? rc : ag_drv_unimac_rdp_command_config_set(idx, &cmd);
    }
#endif

    DPI_TRACE("%d\n", rc);
    /* enable QM */
    rc = rc ? rc : ag_drv_qm_enable_ctrl_set(&qm_enable);
    rc = rc ? rc : ag_drv_ubus_mstr_en_set(0, 1);
    rc = rc ? rc : ag_drv_ubus_mstr_en_set(1, 1);

    DPI_TRACE("%d\n", rc);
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

    DPI_TRACE("%d\n", rc);
    if (rc)
        BDMF_TRACE_ERR("Failed to enable rdp blocks\n");
}

uint32_t data_path_init_fiber(int wan_bbh, rdpa_speed_type speed)
{
    return -1;
}

uint32_t data_path_init_gbe(rdpa_emac wan_emac)
{
    return 0;
}

uint32_t data_path_init_dsl(int wan_bbh)
{
    int rc;

    /* BBH-RX mactype init */
    rc = bbh_rx_dsl_init(wan_bbh);

    /* FIXME!! TODO!! if PD_FIFO#0-7 and PD_FIFO#8-15 have different sizes,
     * it will cause issue!!! */
    /* configure bbh-tx fifo size */
    rc = rc ? rc : rdd_ag_us_tm_wan_0_bbh_tx_fifo_size_set(BBH_TX_DSL_PD_FIFO_SIZE_0_7);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize drivers for wantype %d", wan_bbh);

    return rc;
}

#ifdef TM_CORE_LOAD_BALANCING
int8_t us_core_get(void)
{
    uint8_t core_index;
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        if (IS_US_TM_RUNNER_IMAGE(core_index))
            return core_index;
    }
    return -1;
}

int8_t ds_core_get(void)
{
    uint8_t core_index;
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        if (IS_DS_TM_RUNNER_IMAGE(core_index))
            return core_index;
    }
    return -1;
}

static void tm_core_load_balance(void)
{
    /* rnr0 maps to tm_0/runner_core_4, rnr1 maps to tm_1/runner_core_3 */
    int i, rnr0_port = 0, rnr1_port = 0;
    int left_over_queue;
    rdpa_emac curr_emac;
#ifndef RDP_SIM
    int rnr0_load = 0, rnr1_load = 40;
    bdmf_boolean tm_rnr;

    /* we only adjust the TM core based on enabled EMAC on system build,
     * not on UT build */
    /* rnr1 starts with a fixed DSL on it, so we assume there is 4Gbps load */

    /* logic here: check the emac with the highest max speed and try to
     * add the load to the core with less load */
    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES; i++)
    {
        curr_emac = emac_speed_rank[i];
        if ((1 << curr_emac) & p_dpi_cfg->tm_core_emac_map.enabled_map)
        {
            if (!p_dpi_cfg->tm_core_emac_map.tm_core_port_map_enable)
            {
                /* use port speed for load balancing */
                if (rnr0_load <= rnr1_load)
                {
                    rnr0_port++;
                    tm_rnr = RNR0;
                    rnr0_load += emac_max_speed[curr_emac];
                }
                else
                {
                    rnr1_port++;
                    tm_rnr = RNR1;
                    rnr1_load += emac_max_speed[curr_emac];
                }
            }
            else
            {
                /* use PSP configuration for load balancing */
                if (!((1 << curr_emac) & p_dpi_cfg->tm_core_emac_map.core_map))
                {
                    rnr0_port++;
                    tm_rnr = RNR0;
                }
                else
                {
                    rnr1_port++;
                    tm_rnr = RNR1;
                }
            }

            if (curr_emac & 0x1)
                g_lan_queue_to_rnr[curr_emac >> 1].q1 = tm_rnr;
            else
                g_lan_queue_to_rnr[curr_emac >> 1].q0 = tm_rnr;

            port_mapping_tm_index_set(rdpa_port_emac, curr_emac, tm_rnr);
            if (tm_rnr == 0)
            {
                port_mapping_tx_runner_core_set(rdpa_port_emac, curr_emac, ds_core_get());
                port_mapping_tm_identity_set(rdpa_port_emac, curr_emac, TM_ETH_START);
            }
            else
            {
                port_mapping_tx_runner_core_set(rdpa_port_emac, curr_emac, us_core_get());
                port_mapping_tm_identity_set(rdpa_port_emac, curr_emac, TM_PON_DSL_AE);
            }

        }
        else
            emac_max_speed[curr_emac] = 0;
    }
#else
    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES_PAIRS; i++)
    {
        curr_emac = (i << 1);
        if (emac_max_speed[curr_emac] != 0)
        {
            if (g_lan_queue_to_rnr[i].q0 == RNR0)
            {
                rnr0_port++;
                port_mapping_tx_runner_core_set(rdpa_port_emac, curr_emac, ds_core_get());
                port_mapping_tm_identity_set(rdpa_port_emac, curr_emac, TM_ETH_START);
                port_mapping_tm_index_set(rdpa_port_emac, curr_emac, RNR0);
            }
            else
            {
                rnr1_port++;
                port_mapping_tx_runner_core_set(rdpa_port_emac, curr_emac, us_core_get());
                port_mapping_tm_identity_set(rdpa_port_emac, curr_emac, TM_PON_DSL_AE);
                port_mapping_tm_index_set(rdpa_port_emac, curr_emac, RNR1);
            }
        }

        curr_emac = (i << 1) + 1;
        if (emac_max_speed[curr_emac] != 0)
        {
            if (g_lan_queue_to_rnr[i].q1 == RNR0)
            {
                rnr0_port++;
                port_mapping_tx_runner_core_set(rdpa_port_emac, curr_emac, ds_core_get());
                port_mapping_tm_identity_set(rdpa_port_emac, curr_emac, TM_ETH_START);
                port_mapping_tm_index_set(rdpa_port_emac, curr_emac, RNR0);
            }
            else
            {
                rnr1_port++;
                port_mapping_tx_runner_core_set(rdpa_port_emac, curr_emac, us_core_get());
                port_mapping_tm_identity_set(rdpa_port_emac, curr_emac, TM_PON_DSL_AE);
                port_mapping_tm_index_set(rdpa_port_emac, curr_emac, RNR1);
            }
        }
    }
#endif

    bdmf_trace("%s:%d:Runner0 EMAC: ", __func__, __LINE__);
    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES_PAIRS; i++)
    {
        if ((g_lan_queue_to_rnr[i].q0 == RNR0) &&
            (emac_max_speed[(i << 1)] != 0))
            bdmf_trace("%d ", (i << 1));
        if ((g_lan_queue_to_rnr[i].q1 == RNR0) &&
            (emac_max_speed[(i << 1) + 1] != 0))
            bdmf_trace("%d ", (i << 1) + 1);
    }
    bdmf_trace("\n%s:%d:Runner1 EMAC: ", __func__, __LINE__);
    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES_PAIRS; i++)
    {
        if ((g_lan_queue_to_rnr[i].q0 == RNR1) &&
            (emac_max_speed[(i << 1)] != 0))
            bdmf_trace("%d ", (i << 1));
        if ((g_lan_queue_to_rnr[i].q1 == RNR1) &&
            (emac_max_speed[(i << 1) + 1] != 0))
            bdmf_trace("%d ", (i << 1) + 1);
    }
    bdmf_trace("\n");

    p_dpi_cfg->number_of_ds_queues = rnr0_port * 8;
    p_dpi_cfg->number_of_us_queues = rnr1_port * 8 + QM_QUEUE_DSL_Q_DEFAULT_QUANTITY;
#if IS_ENABLED(CONFIG_BCM_DPI)
    p_dpi_cfg->number_of_ds_queues += 4;
    p_dpi_cfg->number_of_us_queues += 4;
#endif

    /* the minimum queue reservation should be 1 */
    if (unlikely(p_dpi_cfg->number_of_ds_queues == 0))
        p_dpi_cfg->number_of_ds_queues = 1;
    if (unlikely(p_dpi_cfg->number_of_us_queues == 0))
        p_dpi_cfg->number_of_us_queues = 1;

    /* evenly split the left over reserved queue to both TM cores */
    left_over_queue = QM_QUEUE_MAX_DYNAMIC_QUANTITY - p_dpi_cfg->number_of_ds_queues -
                      p_dpi_cfg->number_of_us_queues - p_dpi_cfg->number_of_service_queues;
    if (left_over_queue > 0) {
        int ds_queues = MIN(RDD_DS_TM_SCHEDULING_QUEUE_TABLE_SIZE, p_dpi_cfg->number_of_ds_queues + (left_over_queue >> 1));

        left_over_queue -= (ds_queues - p_dpi_cfg->number_of_ds_queues);
        p_dpi_cfg->number_of_ds_queues = ds_queues;
        p_dpi_cfg->number_of_us_queues = MIN(RDD_US_TM_SCHEDULING_QUEUE_TABLE_SIZE , p_dpi_cfg->number_of_us_queues + left_over_queue);
    } else if (left_over_queue < 0) {
        /* in the extreme case that we might need total of 120 QM queues,
         * the most possible in 63146 case, left_over_queue will be -8.
         * We are taking 8 queues away from US TM core, because even though
         * DSL is reserving 16.  The chance of using all 16 is low, it only
         * applies in certain configuration. */
        bdmf_trace("%s:%d:extreme case, QM queue resource is short by %d queue."
                   "  Amount of US Queues is changed from %d to %d\n",
                   __func__, __LINE__, (left_over_queue * -1),
                   p_dpi_cfg->number_of_us_queues,
                   p_dpi_cfg->number_of_us_queues + left_over_queue);
        p_dpi_cfg->number_of_us_queues += left_over_queue;
    }

    bdmf_trace("%s:%d:ds_queue = %d, us_queue = %d\n", __func__, __LINE__,
               p_dpi_cfg->number_of_ds_queues, p_dpi_cfg->number_of_us_queues);
}
#endif

static int _data_path_init(dpi_params_t *dpi_params, int is_basic)
{
    bdmf_error_t rc;
#if defined(CONFIG_BRCM_QEMU)
    int i;
#endif
    p_dpi_cfg = dpi_params;

#if defined(CONFIG_BRCM_QEMU)
    bdmf_trace("Data Path Init - Dump dpi_params:\n");
    bdmf_trace("    max_pkt_size                    %d\n", dpi_params->max_pkt_size);
    bdmf_trace("    headroom_size                   %d\n", dpi_params->headroom_size);
    bdmf_trace("    bcmsw_tag                       %d\n", dpi_params->bcmsw_tag);
    bdmf_trace("    rdp_phy_ddr_rnr_tables_base.hi  0x%08X\n", dpi_params->rdp_phy_ddr_rnr_tables_base.high);
    bdmf_trace("    rdp_phy_ddr_rnr_tables_base.lo  0x%08X\n", dpi_params->rdp_phy_ddr_rnr_tables_base.low);
    bdmf_trace("    rdp_ddr_rnr_tables_base_virt    %px\n", dpi_params->rdp_ddr_rnr_tables_base_virt);
    bdmf_trace("    rdp_ddr_rnr_tables_base_phys    0x%08llX\n", (unsigned long long)dpi_params->rdp_ddr_rnr_tables_base_phys);
    bdmf_trace("    rnr_tables_mem_size             %d\n", dpi_params->rnr_tables_mem_size);
    bdmf_trace("    rdp_ddr_pkt_base_virt           %px\n", dpi_params->rdp_ddr_pkt_base_virt);
    bdmf_trace("    rdp_ddr_pkt_base_phys           0x%08llX\n", (unsigned long long)dpi_params->rdp_ddr_pkt_base_phys);
    for (i = 0; i < BBH_ID_NUM; i++)
        bdmf_trace("port = %d enable=%d\n", i, ((1 << i) & p_dpi_cfg->tm_core_emac_map.enabled_map) ? 1: 0);
    bdmf_trace("    fpm_buf_size                    %d\n", dpi_params->fpm_buf_size);
    bdmf_trace("    xfi_port                        %d\n", dpi_params->xfi_port);
    bdmf_trace("    bbh_id_gbe_wan                  %d\n", dpi_params->bbh_id_gbe_wan);
    bdmf_trace("    number_of_ds_queues             %d\n", dpi_params->number_of_ds_queues);
    bdmf_trace("    number_of_us_queues             %d\n", dpi_params->number_of_us_queues);
    bdmf_trace("    number_of_service_queues        %d\n", dpi_params->number_of_service_queues);
    // fpm_token_allocation_t us_fpm_tokens_allocation; /**< define the max number of fpm tokens assigned to US */
    // fpm_token_allocation_t ds_fpm_tokens_allocation; /**< define the max number of fpm tokens assigned to DS */
    // fpm_token_allocation_t wlan_fpm_tokens_allocation; /**< define the max number of fpm tokens assigned to WLAN */
    // bdmf_boolean fpm_token_allocation_user_mode; /**< use user mode UG*/
    // tbl_size_e iptv_table_size;
    // tbl_size_e arl_table_size;
    bdmf_trace("\n\n");

    bdmf_trace("Data Path Init - QEMU Coms:\n");
    bdmf_trace("dpi_psimtime:  %p   VALUE:  0x%08X\n", dpi_psimtime, *dpi_psimtime);
    bdmf_trace("dpi_trigger:   %p   VALUE:  0x%08X\n", dpi_trigger, *dpi_trigger);
#endif

    BDMF_TRACE_INFO("INFO: %s#%d: Start.\n", __FUNCTION__, __LINE__);
    ubus_bridge_init();

    bbh_rx_profiles_init();
    bbh_tx_profiles_init();

    BDMF_TRACE_INFO("INFO: %s#%d: Driver init.\n", __FUNCTION__, __LINE__);

    rc = fpm_init();
    DPI_TRACE("%d\n", rc);

#ifdef TM_CORE_LOAD_BALANCING
    tm_core_load_balance();
    DPI_TRACE("%d\n", rc);
#endif

    rc = rc ? rc : qm_init();
    DPI_TRACE("%d\n", rc);

    /* drv_cnpl_data_path_init should be before runner_init as runner_init uses counter dynamics offset */
    rc = rc ? rc : drv_cnpl_data_path_init(CNPL_POLICER_COLOR_AWARE_ENABLE, 0);
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : runner_init(is_basic);
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : sbpm_init();
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : bbh_rx_init(BBH_ID_FIRST, BBH_ID_NUM, skip_bbh_rx_init_dsl_check, NULL);
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : bbh_tx_lan_init(BBH_TX_ID_LAN);
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_eee_set(BBH_TX_ID_LAN, 0x3f);
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : bbh_tx_lan_init(BBH_ID_QM_COPY);
    DPI_TRACE("%d\n", rc);

#if IS_ENABLED(CONFIG_BCM_XTMCFG)
    rc = rc ? rc : bbh_tx_wan_init();
    DPI_TRACE("%d\n", rc);
#endif

    rc = rc ? rc : dma_sdma_init();
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : dispatcher_reorder_init();
    DPI_TRACE("%d\n", rc);

    dpi_params->xpe_prog_addr = image_3_dynamic_code_section;
    dpi_params->xpe_prog_size = image_3_dynamic_code_section_proc1 - image_3_dynamic_code_section_proc0;
    rc = rc ? rc : data_path_natc_init(dpi_params);
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : rdp_hash_init();
    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : unimac_init();
    DPI_TRACE("%d\n", rc);

#ifdef CONFIG_BRCM_QEMU
    // RAL - We should probably enable this for power savings when the blocks are idle.
    // However, we should have a stable system before enabling, and then carefuly check that
    // a system with clock gating enabled behaves as expected after enabled.
    rc = rc ? rc : clock_gate_en();
    DPI_TRACE("%d\n", rc);
#endif

    if (rc)
    {
        BDMF_TRACE_ERR("Error: rc = %d, End.\n", rc);
        return rc;
    }

    BDMF_TRACE_INFO("INFO: %s#%d: Enable Accelerators.\n", __FUNCTION__, __LINE__);
    rdp_block_enable();
    BDMF_TRACE_INFO("INFO: %s#%d: End.\n", __FUNCTION__, __LINE__);

    DPI_TRACE("DATA PATH INIT DONE!!!  rc=%d\n", rc);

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
