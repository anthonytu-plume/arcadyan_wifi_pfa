/*
   Copyright (c) 2014 Broadcom
   All Rights Reserved

    <:label-BRCM:2014:DUAL/GPL:standard
    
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

#ifndef _DATA_PATH_INIT_
#define _DATA_PATH_INIT_

#ifdef __cplusplus 
extern "C" {
#endif

/* includes */
#include "rdpa_types.h"
#include "access_macros.h"
#include "packing.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_bbh_rx.h"
#include "bdmf_data_types.h"
#include "rdp_common.h"

/* default value for DISPATCHER */
#define DISP_REOR_XRDP_VIQ_EN(viq_num)      ((((1 << viq_num) - 1) & ~(1 << BBH_ID_PON)) & ~(1 << (BBH_ID_PON + BBH_ID_NUM)))
#define DISP_REOR_WAN_BBH_VIQ_EN(viq_en)    ((viq_en | (1 << BBH_ID_PON)) | (1 << (BBH_ID_PON + BBH_ID_NUM)))

/* default value for BBH-RX */
#define SOP_OFFSET 0
#define MIN_ETH_PKT_SIZE  64
#define BBH_RX_FLOWS_32_255_GROUP_DIVIDER 255

/* Common to both BBH-RX and SDMA */
#define BBH_RX_TOTAL_BUFFER_NUM  32
#define BBH_TX_TOTAL_BUFFER_NUM  64
#define RNR0 0
#define RNR1 1

/* BBH TX thresholds */
#define BBH_TX_DATA_FIFO_SRAM_SIZE 0x11E
#define BBH_TX_DATA_FIFO_DDR_SIZE  0x19F
#define BBH_TX_DATA_FIFO_SRAM_BASE 0x1A0
#define BBH_TX_NUM_OF_LAN_QUEUES 8
#define BBH_TX_NUM_OF_LAN_QUEUES_PAIRS  (BBH_TX_NUM_OF_LAN_QUEUES / 2)

/* BBH TX 0 - QM COPY. Not used in uboot */

/* BBH TX 1 - lan0 */
#define BBH_TX_LAN0_FE_FIFO_SIZE_0 999 
#define BBH_TX_LAN0_FE_FIFO_SIZE_1 1199 
#define BBH_TX_LAN0_FE_FIFO_SIZE_2 999 
#define BBH_TX_LAN0_FE_FIFO_SIZE_3 0
#define BBH_TX_LAN0_FE_FIFO_SIZE_4 0
#define BBH_TX_LAN0_FE_FIFO_SIZE_5 0
#define BBH_TX_LAN0_FE_FIFO_SIZE_6 0
#define BBH_TX_LAN0_FE_FIFO_SIZE_7 0
#define BBH_TX_LAN0_FE_FIFO_BASE_0 0
#define BBH_TX_LAN0_FE_FIFO_BASE_1 (BBH_TX_LAN0_FE_FIFO_BASE_0 + BBH_TX_LAN0_FE_FIFO_SIZE_0 + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_2 (BBH_TX_LAN0_FE_FIFO_BASE_1 + BBH_TX_LAN0_FE_FIFO_SIZE_1 + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_3 (BBH_TX_LAN0_FE_FIFO_BASE_2 + BBH_TX_LAN0_FE_FIFO_SIZE_2 + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_4 (BBH_TX_LAN0_FE_FIFO_BASE_3 + BBH_TX_LAN0_FE_FIFO_SIZE_3 + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_5 (BBH_TX_LAN0_FE_FIFO_BASE_4 + BBH_TX_LAN0_FE_FIFO_SIZE_4 + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_6 (BBH_TX_LAN0_FE_FIFO_BASE_5 + BBH_TX_LAN0_FE_FIFO_SIZE_5 + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_7 (BBH_TX_LAN0_FE_FIFO_BASE_6 + BBH_TX_LAN0_FE_FIFO_SIZE_6 + 1)

#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_0 99
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_1 199
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_2 99
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_3 0
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_4 0
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_5 0
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_6 0
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE_7 0
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_0 0
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_1 (BBH_TX_LAN0_FE_PD_FIFO_BASE_0 + BBH_TX_LAN0_FE_PD_FIFO_SIZE_0 + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_2 (BBH_TX_LAN0_FE_PD_FIFO_BASE_1 + BBH_TX_LAN0_FE_PD_FIFO_SIZE_1 + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_3 (BBH_TX_LAN0_FE_PD_FIFO_BASE_2 + BBH_TX_LAN0_FE_PD_FIFO_SIZE_2 + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_4 (BBH_TX_LAN0_FE_PD_FIFO_BASE_3 + BBH_TX_LAN0_FE_PD_FIFO_SIZE_3 + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_5 (BBH_TX_LAN0_FE_PD_FIFO_BASE_4 + BBH_TX_LAN0_FE_PD_FIFO_SIZE_4 + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_6 (BBH_TX_LAN0_FE_PD_FIFO_BASE_5 + BBH_TX_LAN0_FE_PD_FIFO_SIZE_5 + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_7 (BBH_TX_LAN0_FE_PD_FIFO_BASE_6 + BBH_TX_LAN0_FE_PD_FIFO_SIZE_6 + 1)

#define BBH_TX_LAN0_TX_TH_0 950
#define BBH_TX_LAN0_TX_TH_1 1100
#define BBH_TX_LAN0_TX_TH_2 950
#define BBH_TX_LAN0_TX_TH_3 0
#define BBH_TX_LAN0_TX_TH_4 0
#define BBH_TX_LAN0_TX_TH_5 0
#define BBH_TX_LAN0_TX_TH_6 0
#define BBH_TX_LAN0_TX_TH_7 0

/* BBH TX 2 - lan1 */
#define BBH_TX_LAN1_FE_FIFO_SIZE_0 1499 
#define BBH_TX_LAN1_FE_FIFO_SIZE_1 1499
#define BBH_TX_LAN1_FE_FIFO_SIZE_2 0
#define BBH_TX_LAN1_FE_FIFO_SIZE_3 0 
#define BBH_TX_LAN1_FE_FIFO_SIZE_4 0 
#define BBH_TX_LAN1_FE_FIFO_SIZE_5 0 
#define BBH_TX_LAN1_FE_FIFO_SIZE_6 0
#define BBH_TX_LAN1_FE_FIFO_SIZE_7 0
#define BBH_TX_LAN1_FE_FIFO_BASE_0 0
#define BBH_TX_LAN1_FE_FIFO_BASE_1 (BBH_TX_LAN1_FE_FIFO_BASE_0 + BBH_TX_LAN1_FE_FIFO_SIZE_0 + 1)
#define BBH_TX_LAN1_FE_FIFO_BASE_2 (BBH_TX_LAN1_FE_FIFO_BASE_1 + BBH_TX_LAN1_FE_FIFO_SIZE_1 + 1)
#define BBH_TX_LAN1_FE_FIFO_BASE_3 (BBH_TX_LAN1_FE_FIFO_BASE_2 + BBH_TX_LAN1_FE_FIFO_SIZE_2 + 1)
#define BBH_TX_LAN1_FE_FIFO_BASE_4 (BBH_TX_LAN1_FE_FIFO_BASE_3 + BBH_TX_LAN1_FE_FIFO_SIZE_3 + 1)
#define BBH_TX_LAN1_FE_FIFO_BASE_5 (BBH_TX_LAN1_FE_FIFO_BASE_4 + BBH_TX_LAN1_FE_FIFO_SIZE_4 + 1)
#define BBH_TX_LAN1_FE_FIFO_BASE_6 (BBH_TX_LAN1_FE_FIFO_BASE_5 + BBH_TX_LAN1_FE_FIFO_SIZE_5 + 1)
#define BBH_TX_LAN1_FE_FIFO_BASE_7 (BBH_TX_LAN1_FE_FIFO_BASE_6 + BBH_TX_LAN1_FE_FIFO_SIZE_6 + 1)

#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_0 199 
#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_1 199
#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_2 0
#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_3 0
#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_4 0
#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_5 0
#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_6 0
#define BBH_TX_LAN1_FE_PD_FIFO_SIZE_7 0

#define BBH_TX_LAN1_FE_PD_FIFO_BASE_0 0
#define BBH_TX_LAN1_FE_PD_FIFO_BASE_1 (BBH_TX_LAN1_FE_PD_FIFO_BASE_0 + BBH_TX_LAN1_FE_PD_FIFO_SIZE_0+ 1)
#define BBH_TX_LAN1_FE_PD_FIFO_BASE_2 (BBH_TX_LAN1_FE_PD_FIFO_BASE_1 + BBH_TX_LAN1_FE_PD_FIFO_SIZE_1+ 1)
#define BBH_TX_LAN1_FE_PD_FIFO_BASE_3 (BBH_TX_LAN1_FE_PD_FIFO_BASE_2 + BBH_TX_LAN1_FE_PD_FIFO_SIZE_2+ 1)
#define BBH_TX_LAN1_FE_PD_FIFO_BASE_4 (BBH_TX_LAN1_FE_PD_FIFO_BASE_3 + BBH_TX_LAN1_FE_PD_FIFO_SIZE_3+ 1)
#define BBH_TX_LAN1_FE_PD_FIFO_BASE_5 (BBH_TX_LAN1_FE_PD_FIFO_BASE_4 + BBH_TX_LAN1_FE_PD_FIFO_SIZE_4+ 1)
#define BBH_TX_LAN1_FE_PD_FIFO_BASE_6 (BBH_TX_LAN1_FE_PD_FIFO_BASE_5 + BBH_TX_LAN1_FE_PD_FIFO_SIZE_5+ 1)
#define BBH_TX_LAN1_FE_PD_FIFO_BASE_7 (BBH_TX_LAN1_FE_PD_FIFO_BASE_6 + BBH_TX_LAN1_FE_PD_FIFO_SIZE_6+ 1)

#define BBH_TX_LAN1_TX_TH_0 1250
#define BBH_TX_LAN1_TX_TH_1 1250
#define BBH_TX_LAN1_TX_TH_2 0
#define BBH_TX_LAN1_TX_TH_3 0
#define BBH_TX_LAN1_TX_TH_4 0
#define BBH_TX_LAN1_TX_TH_5 0
#define BBH_TX_LAN1_TX_TH_6 0
#define BBH_TX_LAN1_TX_TH_7 0

/* BBH TX 3 - lan2 */
#define BBH_TX_LAN2_FE_FIFO_SIZE_0 1499
#define BBH_TX_LAN2_FE_FIFO_SIZE_1 1499
#define BBH_TX_LAN2_FE_FIFO_SIZE_2 0
#define BBH_TX_LAN2_FE_FIFO_SIZE_3 0 
#define BBH_TX_LAN2_FE_FIFO_SIZE_4 0
#define BBH_TX_LAN2_FE_FIFO_SIZE_5 0
#define BBH_TX_LAN2_FE_FIFO_SIZE_6 0
#define BBH_TX_LAN2_FE_FIFO_SIZE_7 0
#define BBH_TX_LAN2_FE_FIFO_BASE_0 0
#define BBH_TX_LAN2_FE_FIFO_BASE_1 (BBH_TX_LAN2_FE_FIFO_BASE_0 + BBH_TX_LAN2_FE_FIFO_SIZE_0 + 1)
#define BBH_TX_LAN2_FE_FIFO_BASE_2 (BBH_TX_LAN2_FE_FIFO_BASE_1 + BBH_TX_LAN2_FE_FIFO_SIZE_1 + 1)
#define BBH_TX_LAN2_FE_FIFO_BASE_3 (BBH_TX_LAN2_FE_FIFO_BASE_2 + BBH_TX_LAN2_FE_FIFO_SIZE_2 + 1)
#define BBH_TX_LAN2_FE_FIFO_BASE_4 (BBH_TX_LAN2_FE_FIFO_BASE_3 + BBH_TX_LAN2_FE_FIFO_SIZE_3 + 1)
#define BBH_TX_LAN2_FE_FIFO_BASE_5 (BBH_TX_LAN2_FE_FIFO_BASE_4 + BBH_TX_LAN2_FE_FIFO_SIZE_4 + 1)
#define BBH_TX_LAN2_FE_FIFO_BASE_6 (BBH_TX_LAN2_FE_FIFO_BASE_5 + BBH_TX_LAN2_FE_FIFO_SIZE_5 + 1)
#define BBH_TX_LAN2_FE_FIFO_BASE_7 (BBH_TX_LAN2_FE_FIFO_BASE_6 + BBH_TX_LAN2_FE_FIFO_SIZE_6 + 1)

#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_0 199
#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_1 199
#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_2 0
#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_3 0
#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_4 0 
#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_5 0
#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_6 0
#define BBH_TX_LAN2_FE_PD_FIFO_SIZE_7 0
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_0 0
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_1 (BBH_TX_LAN2_FE_PD_FIFO_BASE_0 + BBH_TX_LAN2_FE_PD_FIFO_SIZE_0 + 1)
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_2 (BBH_TX_LAN2_FE_PD_FIFO_BASE_1 + BBH_TX_LAN2_FE_PD_FIFO_SIZE_1 + 1)
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_3 (BBH_TX_LAN2_FE_PD_FIFO_BASE_2 + BBH_TX_LAN2_FE_PD_FIFO_SIZE_2 + 1)
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_4 (BBH_TX_LAN2_FE_PD_FIFO_BASE_3 + BBH_TX_LAN2_FE_PD_FIFO_SIZE_3 + 1)
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_5 (BBH_TX_LAN2_FE_PD_FIFO_BASE_4 + BBH_TX_LAN2_FE_PD_FIFO_SIZE_4 + 1)
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_6 (BBH_TX_LAN2_FE_PD_FIFO_BASE_5 + BBH_TX_LAN2_FE_PD_FIFO_SIZE_5 + 1)
#define BBH_TX_LAN2_FE_PD_FIFO_BASE_7 (BBH_TX_LAN2_FE_PD_FIFO_BASE_6 + BBH_TX_LAN2_FE_PD_FIFO_SIZE_6 + 1)
#define BBH_TX_LAN2_TX_TH_0 1250
#define BBH_TX_LAN2_TX_TH_1 1250
#define BBH_TX_LAN2_TX_TH_2 0
#define BBH_TX_LAN2_TX_TH_3 0
#define BBH_TX_LAN2_TX_TH_4 0
#define BBH_TX_LAN2_TX_TH_5 0
#define BBH_TX_LAN2_TX_TH_6 0
#define BBH_TX_LAN2_TX_TH_7 0

/* profiles */

#define UBUS_SLV_VPB_BASE_ADDR 0x82700000
#define UBUS_SLV_APB_BASE_ADDR 0x82900000
#define UBUS_SLV_VPB_BASE_MASK 0x82900000
#define UBUS_SLV_APB_BASE_MASK 0x82A00000
#define UBUS_SLV_DEVICE_0_BASE_ADDR 0x82a00000
#define UBUS_SLV_DEVICE_0_BASE_MASK 0x82c00000
#define UBUS_SLV_DEVICE_1_BASE_ADDR 0x82c00000
#define UBUS_SLV_DEVICE_1_BASE_MASK 0x82c80000
#define UBUS_SLV_DEVICE_2_BASE_ADDR 0x82c80000
#define UBUS_SLV_DEVICE_2_BASE_MASK 0x82d00000

#define XRDP_UBUS_SLAVE_IDX 0x14

#define DECODE_CFG_REG_MST_PORT_NODE_B53_Window0_31_0  0x83020a10
#define DECODE_CFG_REG_MST_PORT_NODE_B53_Window0_63_32 0x83020a14
#define DECODE_CFG_REG_MST_PORT_NODE_B53_Window0_95_64 0x83020a18
#define DECODE_CFG_REG_MST_PORT_NODE_B53_Window1_31_0  0x83020a1c
#define DECODE_CFG_REG_MST_PORT_NODE_B53_Window1_63_32 0x83020a20
#define DECODE_CFG_REG_MST_PORT_NODE_B53_Window1_95_64 0x83020a24

#define UBUS_MSTR_ID_0        0
#define UBUS_MSTR_ID_1        1
#define UBUS_MSTR_ID_2        2
#define UBUS_MSTR_CMD_SPCAE   2
#define UBUS_MSTR_DATA_SPCAE  2

/* RNR */
#define RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD  2

/* QM */
#define US_DDR_COPY_ENABLE    1
#define DS_DDR_COPY_ENABLE    0
#define DS_AGG_DISABLE        0

#define QM_WRED_PROFILE_CPU_RX                 13
/* DQM cannot host exactly 64K PDs, b/c some of the space is usef for it's internal logic ('next-pointers').
 * So actual max size PDs is 65024. In addition, 192 PD entries required by QM copy machine before they are actually
 * pushed to DQM, leave us with max PDs = 64000. To avoid some corner cases, we also reserve few more. */
#define DEF_QM_PD_CONGESTION_CONTROL_THRESHOLD 64000

#define QM_COPY_DEC_PROFILE_LOW                0
#define QM_COPY_DEC_PROFILE_HIGH               1

#define QM_COPY_DEC_MAX_QUEUE_OCCUPANCY        10240

#define QM_BBHTX_REQ_ADDR 0
#define QM_BBHTX_REQ_OTF 16

/* SBPM */
#define SBPM_INIT_POLL_SLEEP_TIME              200

/* DMA */
#define DMA_DDR_CREDITS   7
#define DMA_PSRAM_CREDITS 8
#define DMA_DDR_BYTES_OTF  3000
#define DMA_PSRAM_BYTES_OTF  0xffff
#define PERIPHERALS_PER_DMA 8

/* dma 0 (copy) */
#define DMA_DDR_CREDITS_0   0
#define DMA_PSRAM_CREDITS_0 12

/*  dma 1 */
#define DMA_DDR_CREDITS_1   12
#define DMA_PSRAM_CREDITS_1 10

/*  dma 2 */
#define DMA_DDR_CREDITS_2   8
#define DMA_PSRAM_CREDITS_2 12

/*  dma 3 */
#define DMA_DDR_CREDITS_3   8
#define DMA_PSRAM_CREDITS_3 10

/*  runner credits */
#define RUNNER_PSRAM_CREDITS_0 12
#define RUNNER_PSRAM_CREDITS_1 12

typedef struct
{
    bbh_rx_sdma_chunks_cfg_t bbh_rx_sdma_chunks_config[BBH_ID_NUM];
} bbh_rx_sdma_profile_t;

typedef struct
{
    bbh_tx_bbh_dma_cfg bbh_tx_dma_cfg[BBH_ID_NUM];
} bbh_tx_dma_profile_t;

typedef struct
{
    bbh_tx_bbh_sdma_cfg bbh_tx_sdma_cfg[BBH_ID_NUM];
} bbh_tx_sdma_profile_t;

typedef struct
{
    bbh_tx_bbh_ddr_cfg bbh_tx_ddr_cfg[BBH_ID_NUM];
} bbh_tx_ddr_profile_t;

typedef enum natc_tbl_idx_e
{
    tuple_lkp_ds_tbl = 0,
    tuple_lkp_us_tbl = 1,
    natc_tbls_num,
} natc_tbl_idx_t;

#define NATC_TABLE_BASE_SIZE_SIZE      8192

/* functions */
int data_path_init(dpi_params_t *dpi_params);
int data_path_init_basic(dpi_params_t *dpi_params);
uint32_t data_path_init_fiber(int wan_bbh);
uint32_t data_path_init_gbe(rdpa_emac wan_emac);
int set_fpm_budget(int resource_num, int add);

#ifdef __cplusplus 
}
#endif
#endif

