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

#ifdef __UBOOT__
#include "linux/delay.h"
#include <common.h>
#include "bdmf_interface.h"
#define xrdp_memset memset
#define xrdp_memcpy memcpy
#define xrdp_alloc(_a) malloc(_a)
#define xrdp_usleep(_a) udelay(_a)
#define BDMF_TRACE_ERR printf
#elif defined(_CFE_)
#include "lib_types.h"
#include "lib_malloc.h"
#include "lib_printf.h"
#include "lib_string.h"
#define xrdp_memset lib_memset
#define xrdp_memcpy lib_memcpy
extern void cfe_usleep(int);
#define xrdp_alloc(_a) KMALLOC(_a, 32)
#define xrdp_usleep(_a) cfe_usleep(_a)
#define BDMF_TRACE_ERR xprintf
#define bdmf_ioremap(_a, _b) _a
#endif

#include "rdd.h"
#include "rdd_defs.h"
#include "data_path_init.h"
#include "rdd_init.h"
#ifndef __UBOOT__
#include "rdd_cpu_rx.h"
#endif
#include "rdp_platform.h"

#include "rdp_drv_sbpm.h"
#include "xrdp_drv_psram_ag.h"

#include "rdp_common.h"
#include "rdp_drv_dma.h"
#include "rdp_drv_rnr.h"

#include "rdp_drv_dis_reor.h"
#include "rdp_drv_bbh_tx.h"

#include "xrdp_drv_drivers_common_ag.h"
#include "xrdp_drv_ubus_requ_ag.h"
#include "xrdp_drv_ubus_resp_ag.h"
#include "xrdp_drv_xlif_xrdp0_ag.h"
#include "xrdp_drv_xlif_xrdp1_ag.h"
#include "rdp_drv_qm.h"
#include "bdmf_data_types.h"



dpi_params_t *p_dpi_cfg;

extern uint32_t total_length_bytes[];

bbh_rx_sdma_profile_t *g_bbh_rx_sdma_profile;
bbh_tx_dma_profile_t *g_bbh_tx_dma_profile;
bbh_tx_sdma_profile_t *g_bbh_tx_sdma_profile;
bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile;
pd_wkup_threshold_t g_lan_pd_wkup_threshold[2] = { {0, 0}, {0, 0} };
pd_fifo_size_t g_lan_pd_fifo_size[LAN_QUEUE_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_1} };

queue_to_rnr_t g_bbhtx_lan_queue_profile[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {0,0}, {0,0}, {0,0}, {0,0} };

queue_to_rnr_t g_lan_queue_to_rnr[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0}, {RNR0,RNR0} };
queue_to_rnr_t g_bbhtx_lan_qm_q[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {0,0}, {0,0}, {0,0}, {0,0} }; //1 is for indicating that this bbh lan queue is for QM not runner

pd_bytes_threshold_t g_lan_pd_bytes_threshold[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = { {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN}, {BBH_TX_FIFO_BYTES_THRESHOLD_LAN,BBH_TX_FIFO_BYTES_THRESHOLD_LAN} };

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


pd_fifo_base_t g_lan0_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_PD_FIFO_BASE_0, BBH_TX_LAN0_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN0_FE_PD_FIFO_BASE_2, BBH_TX_LAN0_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN0_FE_PD_FIFO_BASE_4, BBH_TX_LAN0_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN0_FE_PD_FIFO_BASE_6, BBH_TX_LAN0_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan0_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_FE_PD_FIFO_SIZE_0, BBH_TX_LAN0_FE_PD_FIFO_SIZE_1}, {BBH_TX_LAN0_FE_PD_FIFO_SIZE_2, BBH_TX_LAN0_FE_PD_FIFO_SIZE_3},
          {BBH_TX_LAN0_FE_PD_FIFO_SIZE_4, BBH_TX_LAN0_FE_PD_FIFO_SIZE_5}, {BBH_TX_LAN0_FE_PD_FIFO_SIZE_6, BBH_TX_LAN0_FE_PD_FIFO_SIZE_7} };

#if 0
pd_fifo_size_t g_lan0_tx_th[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN0_TX_TH_0, BBH_TX_LAN0_TX_TH_1}, {BBH_TX_LAN0_TX_TH_2, BBH_TX_LAN0_TX_TH_3},
          {BBH_TX_LAN0_TX_TH_4, BBH_TX_LAN0_TX_TH_5}, {BBH_TX_LAN0_TX_TH_6, BBH_TX_LAN0_TX_TH_7} };
#endif

pd_fifo_base_t g_lan1_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_FE_PD_FIFO_BASE_0, BBH_TX_LAN1_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN1_FE_PD_FIFO_BASE_2, BBH_TX_LAN1_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN1_FE_PD_FIFO_BASE_4, BBH_TX_LAN1_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN1_FE_PD_FIFO_BASE_6, BBH_TX_LAN1_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan1_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_FE_PD_FIFO_SIZE_0, BBH_TX_LAN1_FE_PD_FIFO_SIZE_1}, {BBH_TX_LAN1_FE_PD_FIFO_SIZE_2, BBH_TX_LAN1_FE_PD_FIFO_SIZE_3},
          {BBH_TX_LAN1_FE_PD_FIFO_SIZE_4, BBH_TX_LAN1_FE_PD_FIFO_SIZE_5}, {BBH_TX_LAN1_FE_PD_FIFO_SIZE_6, BBH_TX_LAN1_FE_PD_FIFO_SIZE_7} };

#if 0
pd_fifo_size_t g_lan1_tx_th[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN1_TX_TH_0, BBH_TX_LAN1_TX_TH_1}, {BBH_TX_LAN1_TX_TH_2, BBH_TX_LAN1_TX_TH_3},
          {BBH_TX_LAN1_TX_TH_4, BBH_TX_LAN1_TX_TH_5}, {BBH_TX_LAN1_TX_TH_6, BBH_TX_LAN1_TX_TH_7} };
#endif

pd_fifo_base_t g_lan2_fe_pd_fifo_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_FE_PD_FIFO_BASE_0, BBH_TX_LAN2_FE_PD_FIFO_BASE_1}, {BBH_TX_LAN2_FE_PD_FIFO_BASE_2, BBH_TX_LAN2_FE_PD_FIFO_BASE_3},
          {BBH_TX_LAN2_FE_PD_FIFO_BASE_4, BBH_TX_LAN2_FE_PD_FIFO_BASE_5}, {BBH_TX_LAN2_FE_PD_FIFO_BASE_6, BBH_TX_LAN2_FE_PD_FIFO_BASE_7} };

pd_fifo_size_t g_lan2_fe_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_FE_PD_FIFO_SIZE_0, BBH_TX_LAN2_FE_PD_FIFO_SIZE_1}, {BBH_TX_LAN2_FE_PD_FIFO_SIZE_2, BBH_TX_LAN2_FE_PD_FIFO_SIZE_3},
          {BBH_TX_LAN2_FE_PD_FIFO_SIZE_4, BBH_TX_LAN2_FE_PD_FIFO_SIZE_5}, {BBH_TX_LAN2_FE_PD_FIFO_SIZE_6, BBH_TX_LAN2_FE_PD_FIFO_SIZE_7} };

#if 0
pd_fifo_size_t g_lan2_tx_th[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_LAN2_TX_TH_0, BBH_TX_LAN2_TX_TH_1}, {BBH_TX_LAN2_TX_TH_2, BBH_TX_LAN2_TX_TH_3},
          {BBH_TX_LAN2_TX_TH_4, BBH_TX_LAN2_TX_TH_5}, {BBH_TX_LAN2_TX_TH_6, BBH_TX_LAN2_TX_TH_7} };
#endif

pd_fifo_size_t g_lan_pd_size_base[BBH_TX_NUM_OF_LAN_QUEUES_PAIRS] = {
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0},
          {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0}, {BBH_TX_DS_PD_FIFO_SIZE_0, BBH_TX_DS_PD_FIFO_SIZE_0} };


// Gen6 non-PON XRDP has 8 BBH RXs and 3 BBH TXs. Each BBH TX has its own DMA.  BBH TXs can DMA to/from both PSRAM and DDR.
// The BBH RXs only dma to/from PSRAM.  At the BBH level, there is no "Ethernet WAN".

// BBH RX
uint8_t g_bbh_rx_sdma_bb_id_per_bbhrx[BBH_ID_NUM] =
            {BB_ID_SDMA3,BB_ID_SDMA1,BB_ID_SDMA2, BB_ID_SDMA1,
             BB_ID_SDMA1, BB_ID_SDMA3};

int g_bbh_rx_buffers_offset[NUM_OF_PERIPHERALS_PER_DMA] = {0, 0, 0, 36, 12, 24};
int g_bbh_rx_buffers_num[NUM_OF_PERIPHERALS_PER_DMA] = {24, 12, 24, 12, 24, 24};
int g_dma_rx_buffers_num[NUM_OF_PERIPHERALS_PER_DMA] = {12, 24, 12, 24, 24, 24,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int dma_into_urgent_threshold[NUM_OF_PERIPHERALS_PER_DMA] = {9, 15, 9, 15, 15,
        15, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
int dma_out_urgent_threshold[NUM_OF_PERIPHERALS_PER_DMA] = {6, 9, 6, 9, 9, 9,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

// BBH TX
uint8_t g_bbh_tx_sdma_bb_id_per_bbhtx[NUM_OF_PERIPHERALS_PER_DMA] = 
            {BB_ID_SDMA_COPY, BB_ID_SDMA_COPY, BB_ID_SDMA1, BB_ID_SDMA1,
             BB_ID_SDMA2, BB_ID_SDMA2, BB_ID_SDMA3, BB_ID_SDMA3, 0, 0, 0,
             0, 0, 0, 0, 0, 0};

int g_bbh_tx_buffers_offset[NUM_OF_PERIPHERALS_PER_DMA] =
            {0, 32, 0, 24, 0, 24, 0, 32, 0, 0, 0, 0, 0, 0, 0, 0, 0}; //this is used by TX BBH order
int g_bbh_tx_buffers_num[NUM_OF_PERIPHERALS_PER_DMA] =
            {32, 32, 24, 12, 24, 12, 32, 24, 0, 0, 0, 0, 0, 0, 0, 0, 0};  // this is used by BBHTX order

// DMA
uint8_t dma__num_of_bbhrx_per_dma[DMA_NUM] = {0, 3, 1, 2};
uint8_t dma__num_of_bbhtx_per_dma[DMA_NUM] = {1, 1, 1, 1};
uint8_t g_bbhrx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA] =
    {{0, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 1, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}, {1, 1, 0, 0, 0, 0, 0, 0}};
uint8_t g_bbhtx_to_dma[DMA_NUM][PERIPHERALS_PER_DMA] =
    {{1, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}};

uint8_t dma_bb_source_rx_new[NUM_OF_PERIPHERALS_PER_DMA] = {
            BB_ID_RX_BBH_1, BB_ID_RX_BBH_4, BB_ID_RX_BBH_3, BB_ID_RX_BBH_2,
            BB_ID_RX_BBH_0, BB_ID_RX_BBH_5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

uint8_t dma_bb_source_tx_new[NUM_OF_PERIPHERALS_PER_DMA] = {
            BB_ID_TX_COPY, BB_ID_TX_COPY, BB_ID_TX_LAN, BB_ID_TX_LAN,
            BB_ID_TX_LAN_1, BB_ID_TX_LAN_1, BB_ID_TX_LAN_2, BB_ID_TX_LAN_2,
            0, 0, 0, 0, 0, 0, 0, 0, 0};

uint8_t dma_strict_priority_rx_new[NUM_OF_PERIPHERALS_PER_DMA] = {
            4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4};
uint8_t dma_strict_priority_tx_new[NUM_OF_PERIPHERALS_PER_DMA] = {
            8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8};
uint8_t dma_rr_weight_rx_new[NUM_OF_PERIPHERALS_PER_DMA] = {
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
uint8_t dma_rr_weight_tx_new[NUM_OF_PERIPHERALS_PER_DMA] = {
            0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};


static void bbh_rx_profiles_init(void)
{
    uint8_t bbh_id;
    bbh_rx_sdma_chunks_cfg_t *bbh_rx_sdma_cfg;

    g_bbh_rx_sdma_profile = (bbh_rx_sdma_profile_t *)xrdp_alloc(sizeof(bbh_rx_sdma_profile_t));

    for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
    {
        bbh_rx_sdma_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[bbh_id]);
        bbh_rx_sdma_cfg->sdma_bb_id = g_bbh_rx_sdma_bb_id_per_bbhrx[bbh_id];
        bbh_rx_sdma_cfg->first_chunk_idx = g_bbh_rx_buffers_offset[bbh_id];
        bbh_rx_sdma_cfg->sdma_chunks = g_bbh_rx_buffers_num[bbh_id];
    }
}

static void bbh_tx_profiles_init(void)
{
    uint8_t tx_bbh_id;
    bbh_tx_bbh_dma_cfg *bbh_tx_dma_cfg;
    bbh_tx_bbh_sdma_cfg *bbh_tx_sdma_cfg;
    bbh_tx_bbh_ddr_cfg *bbh_tx_ddr_cfg;

    g_bbh_tx_dma_profile = (bbh_tx_dma_profile_t *)xrdp_alloc(sizeof(bbh_tx_dma_profile_t));
    g_bbh_tx_sdma_profile = (bbh_tx_sdma_profile_t *)xrdp_alloc(sizeof(bbh_tx_sdma_profile_t));
    g_bbh_tx_ddr_profile = (bbh_tx_ddr_profile_t *)xrdp_alloc(sizeof(bbh_tx_ddr_profile_t));

    for (tx_bbh_id = BBH_TX_ID_FIRST; tx_bbh_id < BBH_TX_ID_NUM; tx_bbh_id++)
    {
        bbh_tx_dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[tx_bbh_id]);
        bbh_tx_dma_cfg->dmasrc = g_bbh_tx_sdma_bb_id_per_bbhtx[(tx_bbh_id * 2) + 1];
        bbh_tx_dma_cfg->descbase = g_bbh_tx_buffers_offset[tx_bbh_id * 2];
        bbh_tx_dma_cfg->descsize = g_bbh_tx_buffers_num[tx_bbh_id * 2];

        bbh_tx_sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[tx_bbh_id]);
        bbh_tx_sdma_cfg->sdmasrc = g_bbh_tx_sdma_bb_id_per_bbhtx[tx_bbh_id * 2];
        bbh_tx_sdma_cfg->descbase = g_bbh_tx_buffers_offset[tx_bbh_id * 2 + 1];
        bbh_tx_sdma_cfg->descsize = g_bbh_tx_buffers_num[tx_bbh_id * 2 + 1];

        bbh_tx_ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[tx_bbh_id]);
        bbh_tx_ddr_cfg->byteresul = RES_1B;
        bbh_tx_ddr_cfg->ddrtxoffset = 0;
        /* MIN size = 0x4 - MAX size = 0x40  where to check values?*/
        bbh_tx_ddr_cfg->hnsize0 = 0x20;
        bbh_tx_ddr_cfg->hnsize1 = 0x20;

#if 0   /* the following is in the main version of data_path_init */
        lookup_bbh_tx_bufsz_by_fpm_bufsz(&dpi_params->fpm_buf_size, &bbh_tx_ddr_cfg->bufsize);
#endif
    }
    return;
}


static int bbh_rx_cfg(bbh_id_e bbh_id)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    int i;
    bbh_rx_config cfg;

    xrdp_memset(&cfg, 0, sizeof(bbh_rx_config));

    cfg.sdma_chunks_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[bbh_id]);
    cfg.disp_bb_id = BB_ID_DISPATCHER_REORDER;
    cfg.sbpm_bb_id = BB_ID_SBPM;

    /* TODO: should match other blocks configurations (runner) */
    /* TODO: should it be a profile as well ? */
    cfg.normal_viq = bbh_id;
    cfg.excl_viq = bbh_id;

    cfg.min_pkt_size[0] = MIN_ETH_PKT_SIZE;
    cfg.max_pkt_size[0] = p_dpi_cfg->max_pkt_size;

    cfg.crc_omit_dis = 0;
    cfg.sop_offset = SOP_OFFSET;
    cfg.per_flow_th = BBH_RX_FLOWS_32_255_GROUP_DIVIDER;
    cfg.max_otf_sbpm = DRV_BBH_RX_MAXIMUM_OTF_SBPM_REQUESTS_DEFAULT_VAL;

    rc = rc ? rc : drv_bbh_rx_configuration_set(bbh_id, &cfg);
    /* initialize all flows (including the 2 groups) */
    for (i = 0; !rc && i < DRV_BBH_RX_FLOW_INDEX_FOR_PER_FLOW_CONFIGURATION_GROUP_0 / 2; i++)
    {
        rc = ag_drv_bbh_rx_min_pkt_sel_flows_0_15_set(bbh_id, i, 0);
        rc = rc ? rc : ag_drv_bbh_rx_max_pkt_sel_flows_0_15_set(bbh_id, i, 0);
        rc = rc ? rc : ag_drv_bbh_rx_min_pkt_sel_flows_16_31_set(bbh_id, i, 0);
        rc = rc ? rc : ag_drv_bbh_rx_max_pkt_sel_flows_16_31_set(bbh_id, i, 0);
    }

    rc = rc ? rc : ag_drv_bbh_rx_pkt_sel_group_0_set(bbh_id, 0, 0);
    rc = rc ? rc : ag_drv_bbh_rx_pkt_sel_group_1_set(bbh_id, 0, 0);

    return rc;
}


static int bbh_rx_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    bbh_id_e bbh_id;

    for (bbh_id = BBH_ID_FIRST; bbh_id < BBH_ID_NUM; bbh_id++)
    {
        rc = ag_drv_bbh_rx_mac_flow_set(bbh_id, bbh_id);
        rc = rc ? rc : bbh_rx_cfg(bbh_id);

        if (rc)
        {
            BDMF_TRACE_ERR("Error whlie configuring bbh_rx %d\n", bbh_id);
            return rc;
        }
    }
    return rc;
}

static void ubus_bridge_init(void)
{
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(0, 2, 2); // ubus_requ_id, cmd_space, data_space 1
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(1, 2, 2); // ubus_requ_id, cmd_space, data_space 3
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(2, 2, 2); // ubus_requ_id, cmd_space, data_space 3
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(3, 2, 2); // ubus_requ_id, cmd_space, data_space 4
}

static int sbpm_init(void)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint16_t base_addr;
    uint16_t init_offset;
    sbpm_thr_ug thr_ug = {};

    /* base address and offset */
    base_addr = SBPM_BASE_ADDRESS;
    init_offset = SBPM_INIT_OFFSET;

    rc = rc ? rc : ag_drv_sbpm_regs_init_free_list_set(base_addr, init_offset, 0, 0);

    rc = rc ? rc : drv_sbpm_thr_ug0_get(&thr_ug);
    thr_ug.bn_thr = SBPM_UG0_BN_THRESHOLD;
    rc = rc ? rc : drv_sbpm_thr_ug0_set(&thr_ug);

    /* this is needed for the Runner Core#0 to allocate egress SBPM */
    rc = rc ? rc : drv_sbpm_runner_sp_set(get_runner_idx(cfe_core_runner_image), 1);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize sbpm driver\n");

    return rc;
}

/* note. since XRDP_CFE2 does not need to initialize BBH_ID_QM_COPY, those codes
 * are not implemented in this variation */
static int bbh_tx_init(bbh_id_e bbh_id)
{
    bbh_tx_config config;
    bdmf_phys_addr_t fpm_base_phys_addr;
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t i, init;
    uint16_t min_data, min_pd;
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
    config.rnr_cfg[0].skb_addr = 0;

    config.rnr_cfg[0].rnr_src_id = get_runner_idx(cfe_core_runner_image);
    config.rnr_cfg[0].tcont_addr = 0;
    config.rnr_cfg[0].task_number = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;

    config.per_q_task.task0 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;
    config.per_q_task.task1 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;
    config.per_q_task.task2 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;
    config.per_q_task.task3 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;
    config.per_q_task.task4 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;
    config.per_q_task.task5 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;
    config.per_q_task.task6 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;
    config.per_q_task.task7 = IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER;

    switch (bbh_id)
    {
    case BBH_TX_ID_LAN0:
        config.lan_queue_cfg.fe_fifo_base = g_lan0_fe_fifo_base;
        config.lan_queue_cfg.fe_fifo_size = g_lan0_fe_size_base;
        config.lan_queue_cfg.fe_pd_fifo_base = g_lan0_fe_pd_fifo_base;
        config.lan_queue_cfg.fe_pd_fifo_size = g_lan0_fe_pd_size_base;
        config.rnr_cfg[0].ptr_addr = IMAGE_0_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS >> 3;
        break;

    case BBH_TX_ID_LAN1:
        config.lan_queue_cfg.fe_fifo_base = g_lan1_fe_fifo_base;
        config.lan_queue_cfg.fe_fifo_size = g_lan1_fe_size_base;
        config.lan_queue_cfg.fe_pd_fifo_base = g_lan1_fe_pd_fifo_base;
        config.lan_queue_cfg.fe_pd_fifo_size = g_lan1_fe_pd_size_base;
        config.rnr_cfg[0].ptr_addr = IMAGE_0_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE1_ADDRESS >> 3;
        break;

    case BBH_TX_ID_LAN2:
        config.lan_queue_cfg.fe_fifo_base = g_lan2_fe_fifo_base;
        config.lan_queue_cfg.fe_fifo_size = g_lan2_fe_size_base;
        config.lan_queue_cfg.fe_pd_fifo_base = g_lan2_fe_pd_fifo_base;
        config.lan_queue_cfg.fe_pd_fifo_size = g_lan2_fe_pd_size_base;
        config.rnr_cfg[0].ptr_addr = IMAGE_0_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE2_ADDRESS >> 3;
        break;

    default:
        BDMF_TRACE_ERR("Failed to Configure bbh_tx driver. Unknown BBH_ID : %d", bbh_id);
        return -1;
    }

    /* CHECK : how many queues to set (q2rnr)?*/
    config.lan_queue_cfg.queue_to_rnr = g_lan_queue_to_rnr;
    config.lan_queue_cfg.queue_profile = g_bbhtx_lan_queue_profile;
    config.lan_queue_cfg.qm_q = g_bbhtx_lan_qm_q;

    /* For Ethernet port working in MDU mode, PD FIFO size should be configured to 4 (and not 8). */
    config.lan_queue_cfg.pd_fifo_base = lan_pd_fifo_base;
    config.lan_queue_cfg.pd_fifo_size = g_lan_pd_size_base;
    /* For both BBH_TX, even though they support different speed per queue, in uboot,
     * throughput is not that important, so we are applying the same configurations
     * on all queues */

    /* why it says in the regge it is used for epon */
    config.lan_queue_cfg.pd_wkup_threshold = g_lan_pd_wkup_threshold;
    config.lan_queue_cfg.pd_bytes_threshold = g_lan_pd_bytes_threshold;

    /* pd_prefetch_byte_threshold feature is irrelevant in EMAC (since there is only one FIFO) */
    config.lan_queue_cfg.pd_bytes_threshold_en = 0;
    config.lan_queue_cfg.pd_empty_threshold = 1;

    config.src_id.fpmsrc = BB_ID_FPM;
    config.src_id.sbpmsrc = BB_ID_SBPM;

    config.dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[bbh_id]);
    config.sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[bbh_id]);
    config.ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[bbh_id]);

    fpm_base_phys_addr = RDD_RSV_VIRT_TO_PHYS(p_dpi_cfg->rdp_ddr_pkt_base_virt);
    GET_ADDR_HIGH_LOW(config.base_addr_high.addr[0], config.base_addr_low.addr[0], fpm_base_phys_addr);

    config.base_addr_low.addr[1] = 0;
    config.base_addr_high.addr[1] = 0;

    rc = rc ? rc : drv_bbh_tx_configuration_set(bbh_id, &config);
    rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_eee_set(bbh_id, 0xff);

    ag_drv_bbh_tx_unified_configurations_fe_credits_get(bbh_id, &init, &min_pd, &min_data, &use_buf_rdy);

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

static int dma_sdma_init(void)
{
    uint8_t dma_id, peripheral_id;
    bdmf_error_t rc = BDMF_ERR_OK;
    int rx_start_index_in_array = 0;
    int tx_start_index_in_array = 0;
    int array_index;
    uint8_t rxsource, txsource;
    dma_config_ubus_credits config_ubus_credits = {0,0,0,0,0,0};

    for (dma_id = 0; dma_id < DMA_NUM; dma_id++)
    {
        for (peripheral_id = 0; peripheral_id < PERIPHERALS_PER_DMA; peripheral_id++)
        {
            if (g_bbhrx_to_dma[dma_id][peripheral_id])
            {
                array_index = peripheral_id + rx_start_index_in_array;
                if (array_index >= NUM_OF_PERIPHERALS_PER_DMA)
                    continue;

                rc = rc ? rc : ag_drv_dma_config_num_of_writes_set(dma_id, peripheral_id,
                    g_dma_rx_buffers_num[array_index]);

                rc = rc ? rc : ag_drv_dma_config_u_thresh_set(dma_id, peripheral_id,
                    dma_into_urgent_threshold[array_index],
                    dma_out_urgent_threshold[array_index]);

                rc = rc ? rc : ag_drv_dma_config_pri_set(dma_id, peripheral_id,
                    dma_strict_priority_rx_new[array_index],
                    dma_strict_priority_tx_new[array_index]);

                rc = rc ? rc : ag_drv_dma_config_weight_set(dma_id, peripheral_id,
                    dma_rr_weight_rx_new[array_index],
                    dma_rr_weight_tx_new[array_index]);

                rc = rc ? rc :ag_drv_dma_config_periph_source_get(dma_id, peripheral_id, &rxsource, &txsource);
                rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, peripheral_id,
                    dma_bb_source_rx_new[array_index], txsource);
            }

            if (g_bbhtx_to_dma[dma_id][peripheral_id])
            {
                array_index = peripheral_id * 2 + tx_start_index_in_array * 2;
                if ((array_index + 1) >= NUM_OF_PERIPHERALS_PER_DMA)
                    continue;

                /* each DMA "sees" each BBH TX twice. one as PSRAM BBH and one as DDR BBH */
                rc = rc ? rc :ag_drv_dma_config_target_mem_set(dma_id, peripheral_id * 2, 1, 0);
                rc = rc ? rc :ag_drv_dma_config_target_mem_set(dma_id, peripheral_id * 2 + 1, 1, 1);
                rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, peripheral_id * 2,
                    g_bbh_tx_buffers_num[array_index]);
                rc = rc ? rc : ag_drv_dma_config_num_of_reads_set(dma_id, peripheral_id * 2 + 1,
                    g_bbh_tx_buffers_num[array_index + 1]);

                rc = rc ? rc :ag_drv_dma_config_periph_source_get(dma_id, peripheral_id * 2, &rxsource, &txsource);
                rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, peripheral_id * 2, rxsource,
                    dma_bb_source_tx_new[array_index]);

                rc = rc ? rc :ag_drv_dma_config_periph_source_get(dma_id, (peripheral_id * 2) + 1, &rxsource,
                    &txsource);
                rc = rc ? rc : ag_drv_dma_config_periph_source_set(dma_id, (peripheral_id * 2) + 1, rxsource,
                    dma_bb_source_tx_new[array_index + 1]);
            }
        }
        ag_drv_dma_config_ubus_credits_get(dma_id, &config_ubus_credits);

        switch (dma_id) {
        case DMA_COPY_ID:
            config_ubus_credits.ddr = DMA_DDR_CREDITS_0;
            config_ubus_credits.sram = DMA_PSRAM_CREDITS_0;
            break;
        case DMA1_ID:
            config_ubus_credits.ddr = DMA_DDR_CREDITS_1;
            config_ubus_credits.sram = DMA_PSRAM_CREDITS_1;
            break;
        case DMA2_ID:
            config_ubus_credits.ddr = DMA_DDR_CREDITS_2;
            config_ubus_credits.sram = DMA_PSRAM_CREDITS_2;
            break;
        case DMA3_ID:
            config_ubus_credits.ddr = DMA_DDR_CREDITS_3;
            config_ubus_credits.sram = DMA_PSRAM_CREDITS_3;
            break;
        default:
            break;
        }

        config_ubus_credits.ddr_set = 1;
        config_ubus_credits.sram_set = 1;
        rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id,
                    &config_ubus_credits);
        config_ubus_credits.ddr_set = 0;
        config_ubus_credits.sram_set = 0;
        rc = rc ? rc :ag_drv_dma_config_ubus_credits_set(dma_id,
                    &config_ubus_credits);


        rc = rc ? rc :ag_drv_dma_config_max_otf_bytes_set(dma_id, DMA_DDR_BYTES_OTF, DMA_PSRAM_BYTES_OTF);

        rx_start_index_in_array += dma__num_of_bbhrx_per_dma[dma_id];
        tx_start_index_in_array += dma__num_of_bbhtx_per_dma[dma_id];
    }

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize dma_sdma driver\n");

    return rc;
}


static int rnr_frequency_set(uint16_t freq)
{
    uint8_t rnr_idx;
    int rc = BDMF_ERR_OK;

    for (rnr_idx = 0; rnr_idx <= NUM_OF_RNR_QUAD; rnr_idx++)
    {
        rc = rc ? rc : ag_drv_rnr_regs_rnr_freq_set(rnr_idx, (freq-1));
    }
    return rc;
}

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

static int runner_init(int is_basic)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    rnr_dma_regs_cfg_t rnr_dma_cfg;
    uint8_t quad_idx;
    uint32_t addr_hi, addr_lo;
    bdmf_phys_addr_t fpm_base_phys_addr;
    rdd_init_params_t rdd_init_params = {0};
    rnr_regs_cfg_gen_cfg cfg_gen_cfg;
#ifndef CONFIG_BRCM_IKOS
    uint32_t poll_mask = 0;
    unsigned long *poll_addr;
#endif

    drv_rnr_cores_addr_init();

    /* Disable dma old flow control
     * DMA will not check read FIFO occupancy when issuing READ requests,
     * relying instead on DMA backpressure mechanism vs read dispatcher block */
#ifndef CONFIG_BRCM_IKOS
    /* zero out data mem and context mem */
    ag_drv_rnr_regs_cfg_gen_cfg_get(0, &cfg_gen_cfg);
    cfg_gen_cfg.disable_dma_old_flow_control = 1;
    cfg_gen_cfg.zero_data_mem = 1;
    cfg_gen_cfg.zero_context_mem = 1;
    ag_drv_rnr_regs_cfg_gen_cfg_set(0, &cfg_gen_cfg);

#if 0 /* below logic is implemented via ACCESS_LOG_POLL */
    do {
        ag_drv_rnr_regs_cfg_gen_cfg_get(0, &cfg_gen_cfg);
    } while (!cfg_gen_cfg.zero_data_mem_done || !cfg_gen_cfg.zero_context_mem_done);
#endif

    poll_addr = (unsigned long *)RU_REG_ADDR(RNR_REGS, 0, CFG_GEN_CFG);
    poll_mask = RU_FIELD_SET(rnr_id, RNR_REGS, CFG_GEN_CFG, ZERO_DATA_MEM_DONE, poll_mask, 1);
    poll_mask = RU_FIELD_SET(rnr_id, RNR_REGS, CFG_GEN_CFG, ZERO_CONTEXT_MEM_DONE, poll_mask, 1);

    ACCESS_LOG_POLL(poll_addr, poll_mask, ACCESS_LOG_POLL_MODE_SET);
#endif

    drv_rnr_load_microcode();

    ag_drv_rnr_regs_cfg_gen_cfg_get(0, &cfg_gen_cfg);
    cfg_gen_cfg.disable_dma_old_flow_control = 1;
    cfg_gen_cfg.test_fit_fail = 0;
    cfg_gen_cfg.chicken_enable_dma_old_mode = 1;
    ag_drv_rnr_regs_cfg_gen_cfg_set(0, &cfg_gen_cfg);

    /* scheduler configuration */
    ag_drv_rnr_regs_cfg_sch_cfg_set(0, DRV_RNR_16SP);

    fpm_base_phys_addr = RDD_RSV_VIRT_TO_PHYS(p_dpi_cfg->rdp_ddr_pkt_base_virt);
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);

    rnr_dma_cfg.ddr.dma_base = (addr_hi << 12) | (addr_lo >> 20);
    rnr_dma_cfg.ddr.dma_static_offset = 0;

    rnr_dma_cfg.psram.dma_base = ((unsigned long)RU_BLK(PSRAM_MEM).addr[0][0] + RU_REG_OFFSET(PSRAM_MEM, MEMORY_DATA)) >> 20;
    rnr_dma_cfg.psram.dma_buf_size = DMA_BUFSIZE_128;
    rnr_dma_cfg.psram.dma_static_offset = 0;

    rc = drv_rnr_dma_cfg(&rnr_dma_cfg);
    if (rc)
    {
        BDMF_TRACE_ERR("drv_rnr_dma_cfg failed, rc %d\n", rc);
        return rc;
    }

    /* ToDo: fill rdd_init_params */

    rdd_init_params.is_basic = is_basic;

    rc = rc ? rc : rdd_data_structures_init(&rdd_init_params);
    rc = rc ? rc : rnr_frequency_set(RNR_FREQ_IN_MHZ / 2);

    if (rc)
        return rc;

    for (quad_idx = 0; quad_idx < NUM_OF_RNR_QUAD; quad_idx++)
    {

        rnr_quad_general_config_dma_arb_cfg general_config_dma_arb_cfg;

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

        /* configure runner credits */
        rc = rc ? rc : ag_drv_rnr_quad_ext_flowctrl_config_token_val_set(quad_idx, UBUS_ID_PSRAM1, RUNNER_PSRAM_CREDITS_0);
        rc = rc ? rc : ag_drv_rnr_quad_ext_flowctrl_config2_token_val_2_set(quad_idx, UBUS_ID_PSRAM1, RUNNER_PSRAM_CREDITS_1);

        if (rc)
            return rc;
    }

    return rc;
}

static uint32_t g_viq_enable_vec;

static inline void dispatcher_reorder_viq_init(dsptchr_config *cfg,
        dsptchr_cngs_params *ingress_congs_init,
        dsptchr_cngs_params *egress_congs_init, uint8_t bb_id,
        uint32_t target_address, bdmf_boolean dest, bdmf_boolean delayed,
        uint8_t viq_num, uint8_t guaranteed_limit, uint16_t common_max_limit,
        bdmf_boolean is_bbh_queue)
{
    cfg->dsptchr_viq_list[viq_num].wakeup_thrs = DSPTCHR_WAKEUP_THRS;
    cfg->dsptchr_viq_list[viq_num].bb_id = bb_id;
    cfg->dsptchr_viq_list[viq_num].bbh_target_address = target_address; /* for BBH - 2 is normal, 3 is exclusive */
    cfg->dsptchr_viq_list[viq_num].queue_dest = dest; /* 0-disp, 1-reor */
    cfg->dsptchr_viq_list[viq_num].delayed_queue = delayed; /* 0-non delayed, 1-delayed */
    cfg->dsptchr_viq_list[viq_num].common_max_limit = common_max_limit;
    cfg->dsptchr_viq_list[viq_num].guaranteed_max_limit = guaranteed_limit;
    cfg->dsptchr_viq_list[viq_num].coherency_en = is_bbh_queue;
    cfg->dsptchr_viq_list[viq_num].coherency_ctr = 0;
    xrdp_memcpy(&(cfg->dsptchr_viq_list[viq_num].ingress_cngs), ingress_congs_init, sizeof(dsptchr_cngs_params));
    xrdp_memcpy(&(cfg->dsptchr_viq_list[viq_num].egress_cngs), egress_congs_init, sizeof(dsptchr_cngs_params));

    cfg->total_viq_guaranteed_buf += guaranteed_limit;
    g_viq_enable_vec |= (1 << viq_num);
    cfg->viq_num++;
}

static inline void dispatcher_reorder_rnr_group_init(dsptchr_config *cfg,
        uint8_t grp_idx, uint8_t core_index, uint32_t task_mask,
        uint32_t base_addr, uint32_t offset)
{
    cfg->dsptchr_rnr_group_list[grp_idx].tasks_mask.task_mask[core_index/2] |= (task_mask << ((core_index & 1) << 4));
    cfg->rg_available_tasks[grp_idx] += asserted_bits_count_get(task_mask);
    cfg->dsptchr_rnr_cfg[core_index].rnr_num = core_index;
    cfg->dsptchr_rnr_cfg[core_index].rnr_addr_cfg.base_add = base_addr;
    cfg->dsptchr_rnr_cfg[core_index].rnr_addr_cfg.offset_add = offset;
    cfg->rnr_disp_en_vector |= (1 << core_index);
}

static int dispatcher_reorder_init(void)
{
    dsptchr_config cfg = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t bbh_id, core_index, i;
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

    /* configure all viq for bbh-rx LAN */
    for (bbh_id = BBH_ID_FIRST; bbh_id <= BBH_ID_LAST; bbh_id++)
    {
        /* normal viq for bbh-rx */
        dispatcher_reorder_viq_init(&cfg, &ingress_congs_init,
                    &egress_congs_init, BB_ID_RX_BBH_0 + (2 * bbh_id),
                    dsptchr_viq_bbh_target_addr_normal, dsptchr_viq_dest_disp,
                    dsptchr_viq_delayed, bbh_id,
                    DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                    DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 1);
    }

    /* VIQ for CPU_TX egress - 12 */
    dispatcher_reorder_viq_init(&cfg, &ingress_congs_init,
                &egress_congs_init, get_runner_idx(cfe_core_runner_image),
                (IMAGE_0_CPU_TX_EGRESS_DISPATCHER_CREDIT_TABLE_ADDRESS >> 3 |
                 IMAGE_0_CFE_CORE_CPU_TX_THREAD_NUMBER << 12),
                dsptchr_viq_dest_reor, dsptchr_viq_delayed,
                DISP_REOR_VIQ_CPU_TX_EGRESS,
                DSPTCHR_GUARANTEED_MAX_LIMIT_PER_NORMAL_VIQ,
                DSPTCHR_COMMON_MAX_LIMIT_PER_VIQ, 0);

    /* configure all rnr groups */
    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        /* setting group 1 - wan direct */
        if (rdp_core_to_image_map[core_index] == cfe_core_runner_image)
        {
            dispatcher_reorder_rnr_group_init(&cfg, 1, core_index,
                    (1<< IMAGE_0_CFE_CORE_CPU_RX_THREAD_NUMBER),
                    (IMAGE_0_DIRECT_PROCESSING_PD_TABLE_ADDRESS >> 3), 0);
        }
    }

    /* mapping viq to rnr group */
    /* send all traffic via "direct flow" */
    cfg.rnr_grp_num = 2;
    cfg.dsptchr_rnr_group_list[0].queues_mask = 0x0;
    cfg.dsptchr_rnr_group_list[1].queues_mask = ((1 << BBH_ID_NUM) - 1);

    /* set up pools limits */
    cfg.pools_limits.grnted_pool_lmt = cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.grnted_pool_size = cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.cmn_pool_lmt = DSPTCHR_CONG_PARAM_GLOBAL - cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.cmn_pool_size = DSPTCHR_CONG_PARAM_GLOBAL - cfg.total_viq_guaranteed_buf;
    cfg.pools_limits.mcast_pool_lmt = 0;
    cfg.pools_limits.mcast_pool_size = 0;
    cfg.pools_limits.rnr_pool_lmt = 0; /* runners multicast prefetch limit */
    cfg.pools_limits.rnr_pool_size = 0; /* current in processing for multicast */
    cfg.pools_limits.processing_pool_size = 0; /* current in processing */

    cfg.queue_en_vec = g_viq_enable_vec;

    rc = drv_dis_reor_queues_init();
    rc = rc ? rc : drv_dis_reor_tasks_to_rg_init();
    rc = rc ? rc : drv_dis_reor_free_linked_list_init();
    rc = rc ? rc : drv_dis_reor_cfg(&cfg);
    rc = rc ? rc : ag_drv_dsptchr_load_balancing_lb_cfg_set(1, 4); /*set strict task priority mode in dispatcher*/

    return rc;
}

static int qm_init(void)
{
    return 0;
}

static void xlif_init(void)
{
    int channel;
    for (channel = 0; channel < XLIF0_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp0_channel_xlif_tx_if_tx_threshold_set(channel, 3);
        ag_drv_xlif_xrdp0_channel_xlif_tx_if_tdm_mode_set(channel, 1);
    }

    for (channel = 0; channel < XLIF1_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp1_channel_xlif_tx_if_tx_threshold_set(channel, 3);
        ag_drv_xlif_xrdp1_channel_xlif_tx_if_tdm_mode_set(channel, 1);
    }
  }

static void xlif_enable(void)
{

    int channel;
    for (channel = 0; channel < XLIF0_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp0_channel_xlif_rx_if_if_dis_set(channel, 0);
        ag_drv_xlif_xrdp0_channel_xlif_tx_if_if_enable_set(channel, 0, 0);
    }

    for (channel = 0; channel < XLIF1_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp1_channel_xlif_rx_if_if_dis_set(channel, 0);
        ag_drv_xlif_xrdp1_channel_xlif_tx_if_if_enable_set(channel, 0, 0);
    }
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

    bdmf_error_t rc = BDMF_ERR_OK;
    dsptchr_reorder_cfg_dsptchr_reordr_cfg reorder_cfg_dsptchr_reordr_cfg = {1, 1, 0, 0, 0};
    bdmf_boolean rdy = 0;
    bdmf_boolean bsy = 0;
    uint16_t init_offset = 0;
    uint16_t base_addr = 0;

    /* enable BBH_RX */
    rc = ag_drv_sbpm_regs_init_free_list_get(&base_addr, &init_offset, &bsy, &rdy);
    while ((rc == BDMF_ERR_OK) && (rdy == 0))
    {
        xrdp_usleep(SBPM_INIT_POLL_SLEEP_TIME);
        rc = ag_drv_sbpm_regs_init_free_list_get(&base_addr, &init_offset, &bsy, &rdy);
    }

    xlif_enable();

    for (idx = BBH_ID_FIRST; idx < BBH_ID_NUM; idx++)
    {
        rc = rc ? rc : ag_drv_bbh_rx_general_configuration_enable_set(idx, 1, 1);
    }

    /* enable DISP_REOR */
    rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_set(&reorder_cfg_dsptchr_reordr_cfg);

    /* enable QM */
    rc = rc ? rc : ag_drv_qm_enable_ctrl_set(&qm_enable);
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(0, 1);
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(1, 1);
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(2, 1);
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(3, 1);

    /* enable RNR */
    rc = rc ? rc : ag_drv_rnr_regs_rnr_enable_set(0, 1);

    if (rc)
        BDMF_TRACE_ERR("Failed to enable rdp blocks\n");
}


static int _data_path_init(dpi_params_t *dpi_params, int is_basic)
{
    bdmf_error_t rc;
    p_dpi_cfg = dpi_params;


    bdmf_trace("INFO: %s#%d: Start.\n", __FUNCTION__, __LINE__);
    ubus_bridge_init();

    bbh_rx_profiles_init();
    bbh_tx_profiles_init();

    bdmf_trace("INFO: %s#%d: Driver init.\n", __FUNCTION__, __LINE__);

    rc = qm_init();
    rc = rc ? rc : runner_init(is_basic);
    rc = rc ? rc : bbh_rx_init();
    rc = rc ? rc : bbh_tx_init(BBH_TX_ID_LAN0);
    rc = rc ? rc : bbh_tx_init(BBH_TX_ID_LAN1);
    rc = rc ? rc : bbh_tx_init(BBH_TX_ID_LAN2);
    rc = rc ? rc : sbpm_init();
    rc = rc ? rc : dma_sdma_init();
    rc = rc ? rc : dispatcher_reorder_init();
    xlif_init();
    if (rc)
    {
        bdmf_trace("Error: %s#%d: rc = %d, End.\n", __FUNCTION__, __LINE__, rc);
        return rc;
    }
    bdmf_trace("INFO: %s#%d: Enable Accelerators.\n", __FUNCTION__, __LINE__);
    rdp_block_enable();
    bdmf_trace("INFO: %s#%d: End.\n", __FUNCTION__, __LINE__);
    return rc;
}

int data_path_init(dpi_params_t *dpi_params)
{
#if defined(CONFIG_BCM_UBUS_DECODE_REMAP)
    int rc;
    rc = drv_rnr_quad_ubus_decode_wnd_cfg(0, 0, g_board_size_power_of_2, UBUS_PORT_ID_BIU, IS_DDR_COHERENT);
    if (rc < 0)
    {
        printk("Error %s line[%d] size[%d]: \n",__FILE__, __LINE__, g_board_size_power_of_2);
        return rc;
    }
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

