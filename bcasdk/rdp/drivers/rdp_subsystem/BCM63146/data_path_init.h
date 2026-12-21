/*
* <:copyright-BRCM:2015:proprietary:standard
* 
*    Copyright (c) 2015 Broadcom 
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
#include "rdd_natc.h"
#include "data_path_init_common.h"

/* default value for DISPATCHER */
#define DISP_REOR_XRDP_VIQ_EN(viq_num)      ((1 << viq_num) - 1)
#define FPM_RES_WLAN                        1

/* default value for BBH-RX */
#define SOP_OFFSET 18
#define MIN_ETH_PKT_SIZE  64
#define MIN_WAN_PKT_SIZE  4
#define MIN_OMCI_PKT_SIZE 14
#define MAX_OMCI_PKT_SIZE 1980
#define BBH_RX_FLOWS_32_255_GROUP_DIVIDER 255
#define EPON_CONTROL_PATTERN_MSB        0
#define EPON_CONTROL_PATTERN_LSB        0x88080000
#define EPON_CONTROL_PATTERN_MASK_MSB   0
#define EPON_CONTROL_PATTERN_MASK_LSB   0xfffe0000

/* Common to both BBH-RX and SDMA */
#define RNR0 0
#define RNR1 1
#define MAX_OTF_READ_REQUEST_DEFAULT_DMA0  12
#define MAX_OTF_READ_REQUEST_DEFAULT_DMA1  16
#define DMA_DDR_CREDITS   8
#define DMA_PSRAM_CREDITS 8
#define DMA_PSRAM_BYTES_OTF  0xffff
#define DMA_DDR_BYTES_OTF  1500 
#define PERIPHERALS_PER_DMA 8

/* BBH TX thresholds */
#define BBH_TX_DATA_FIFO_SRAM_SIZE 0x5E
#define BBH_TX_DATA_FIFO_DDR_SIZE  0x11F
#define BBH_TX_DATA_FIFO_SRAM_BASE 0x120
#define BBH_TX_NUM_OF_LAN_QUEUES 8
#define BBH_TX_NUM_OF_LAN_QUEUES_PAIRS  (BBH_TX_NUM_OF_LAN_QUEUES / 2)

/* RNR */
#define RNR_QUAD_DMA_ARB_CONJEST_THRESHOLD  2

/* profiles */
#define TOTAL_BUFFERS_WEIGHT 32

#define UBUS_SLV_VPB_BASE_ADDR 0x82700000
#define UBUS_SLV_APB_BASE_ADDR 0x82900000
#define UBUS_SLV_VPB_BASE_MASK 0x82900000
#define UBUS_SLV_APB_BASE_MASK 0x82A00000
#define UBUS_SLV_DEVICE_0_BASE_ADDR 0x82a00000
#define UBUS_SLV_DEVICE_0_BASE_MASK 0x82c00000
#define UBUS_SLV_DEVICE_1_BASE_ADDR 0x82C00000
#define UBUS_SLV_DEVICE_1_BASE_MASK 0x82C80000
#define UBUS_SLV_DEVICE_2_BASE_ADDR 0x82C80000
#define UBUS_SLV_DEVICE_2_BASE_MASK 0x82D00000

#define XRDP_UBUS_SLAVE_IDX 0x14

#define UBUS_MSTR_ID_0        0
#define UBUS_MSTR_ID_1        1
#define UBUS_MSTR_CMD_SPACE   2
#define UBUS_MSTR_DATA_SPACE  2


#define qm_1588_multicast_contradictio          qm_1588_multicast_contradiction

/* Project Specific BBH TX FIFO Definitions */

/* size of each one of FIFOs 0-7 is 2.5K - value is /8 */
#define BBH_TX_LAN0_FE_FIFO_SIZE 279
#define BBH_TX_LAN0_FE_FIFO_BASE_0 0
#define BBH_TX_LAN0_FE_FIFO_BASE_1 (BBH_TX_LAN0_FE_FIFO_BASE_0 + BBH_TX_LAN0_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_2 (BBH_TX_LAN0_FE_FIFO_BASE_1 + BBH_TX_LAN0_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_3 (BBH_TX_LAN0_FE_FIFO_BASE_2 + BBH_TX_LAN0_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_4 (BBH_TX_LAN0_FE_FIFO_BASE_3 + BBH_TX_LAN0_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_5 (BBH_TX_LAN0_FE_FIFO_BASE_4 + BBH_TX_LAN0_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_6 (BBH_TX_LAN0_FE_FIFO_BASE_5 + BBH_TX_LAN0_FE_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_FIFO_BASE_7 (BBH_TX_LAN0_FE_FIFO_BASE_6 + BBH_TX_LAN0_FE_FIFO_SIZE + 1)

/* size of each one of FIFOs 0-7 is 40 PDs */
#define BBH_TX_LAN0_FE_PD_FIFO_SIZE 34
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_0 0
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_1 (BBH_TX_LAN0_FE_PD_FIFO_BASE_0 + BBH_TX_LAN0_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_2 (BBH_TX_LAN0_FE_PD_FIFO_BASE_1 + BBH_TX_LAN0_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_3 (BBH_TX_LAN0_FE_PD_FIFO_BASE_2 + BBH_TX_LAN0_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_4 (BBH_TX_LAN0_FE_PD_FIFO_BASE_3 + BBH_TX_LAN0_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_5 (BBH_TX_LAN0_FE_PD_FIFO_BASE_4 + BBH_TX_LAN0_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_6 (BBH_TX_LAN0_FE_PD_FIFO_BASE_5 + BBH_TX_LAN0_FE_PD_FIFO_SIZE + 1)
#define BBH_TX_LAN0_FE_PD_FIFO_BASE_7 (BBH_TX_LAN0_FE_PD_FIFO_BASE_6 + BBH_TX_LAN0_FE_PD_FIFO_SIZE + 1)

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

/* functions */
uint32_t data_path_init_fiber(int wan_bbh, rdpa_speed_type speed);
uint32_t data_path_init_gbe(rdpa_emac wan_emac);
uint32_t data_path_init_dsl(int wan_bbh);

int8_t us_core_get(void);
int8_t ds_core_get(void);

#ifdef __cplusplus
}
#endif
#endif

