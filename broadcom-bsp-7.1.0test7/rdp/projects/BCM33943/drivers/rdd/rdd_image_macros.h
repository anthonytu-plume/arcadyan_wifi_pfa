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

#ifndef _RDD_IMAGE_MACROS_H
#define _RDD_IMAGE_MACROS_H

#include "rdd.h"
#include "rdd_map_auto.h"
#include "rdd_runner_defs_auto.h"

/* two TM images: LAN (IMAGE_8) and WAN + CPU_RX + service queues + reprocessing (IMAGE_9) */
#define IMAGE_TM_LAN        0
#define IMAGE_TM_WAN        1
#define IMAGE_TM_REPROC     1
#define IMAGE_TM_SERVICE    1

#define CPU_RX_CSO_TBL_IDX 2

extern uint16_t UPDATE_FIFO_TASK_DESC_ADDRS[];
extern uint16_t UPDATE_FIFO_TABLE_ADDRS[];
extern uint16_t UPDATE_FIFO_TASK_STACK_ADDRS[];
extern uint16_t TRANSMIT_TASK_DESC_ADDRS[];
extern uint16_t TRANSMIT_MIRROR_PORT_INFO_ADDRS[];
extern uint16_t GSU_TX_STATUS_ADDRS[];
extern uint16_t PD_FROM_GSU_ADDRS[];
extern uint16_t BBHTX_WAKE_UP_ADDRS[];
extern uint16_t PTR_UPDATE_TO_MIRRNR[];
extern uint16_t PTR_UPDATE_FROM_MIRRNR[];
extern uint16_t TX_TASK_STACK_ADDRS[];
extern uint16_t TRANSMIT_NOGSU_TASK_DESC_ADDRS[];
extern uint16_t TRANSMIT_NOGSU_TASK_STACK_ADDRS[];
extern uint16_t NOGSU_PD_FIFO_TABLE_ADDRS[];
extern uint16_t RL_UPDATE_TASK_DESC_ADDRS[];
extern uint16_t GSU_UPDATE_RL_STATUS_ADDRS[];
extern uint16_t GSU_UPDATE_AQM_STATUS_ADDRS[];
extern uint16_t AQM_PROBABILITY_CALC_DESC_ADDRS[];
extern uint16_t AQM_Q_DESC_ADDRS[];
extern uint16_t AQM_STATS_TABLE_ADDRS[];
extern uint16_t GSU_FLUSH_STATUS_ADDRS[];
extern uint16_t GSU_SETTING_TABLE_ADDRS[];
extern uint16_t UPDATE_MIRROR_DESC_ADDRS[];
extern uint16_t UPDATE_MIRROR_WAKE_UP_ADDRS[];
extern uint16_t UPDATE_MIRROR_STACK_ADDRS[];
extern uint16_t PTR_UPDATE_FROM_SCHRNR[];

extern uint16_t NUM_GSU_PER_RNR[];

extern uint16_t UPDATE_FIFO_TASK_IDS[];
extern uint16_t UPDATE_RL_TASK_IDS[];
extern uint16_t UPDATE_AQM_TASK_IDS[];
extern uint16_t TRANSMIT_TASK_TASK_IDS[];
extern uint16_t TRANSMIT_NOGSU_TASK_IDS[];
extern uint16_t DRIVER_SERVICE_TASK_IDS[];
extern uint16_t UPDATE_MIRROR_TASK_IDS[];

/* Keep qm_idx to have the same signature as on depot_rdp/dev-lotus. */
#define GET_OFFSET_AQM_STATS_TABLE(image_idx, qm_idx, gsu_idx)          AQM_STATS_TABLE_ADDRS[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_UPDATE_FIFO_TASK_DESC(image_idx, qm_idx, gsu_idx)    UPDATE_FIFO_TASK_DESC_ADDRS[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_UPDATE_FIFO_TABLE(image_idx, qm_idx, gsu_idx)        UPDATE_FIFO_TABLE_ADDRS[(image_idx)*5 + (gsu_idx)]   
#define GET_OFFSET_UPDATE_FIFO_STACK(image_idx, qm_idx, gsu_idx)        UPDATE_FIFO_TASK_STACK_ADDRS[(image_idx)*5 + (gsu_idx)]   

#define GET_OFFSET_TRANSMIT_TASK_DESC(image_idx, gsu_idx)               TRANSMIT_TASK_DESC_ADDRS[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_GSU_TX_STATUS(image_idx, gsu_idx)                    GSU_TX_STATUS_ADDRS[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_PD_FROM_GSU(image_idx, gsu_idx)                      PD_FROM_GSU_ADDRS[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_BBHTX_WAKE_UP(image_idx, gsu_idx)                    BBHTX_WAKE_UP_ADDRS[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_PTR_UPDATE_TO_MIRRNR(image_idx, gsu_idx)             PTR_UPDATE_TO_MIRRNR[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_PTR_UPDATE_FROM_MIRRNR(image_idx, gsu_idx)           PTR_UPDATE_FROM_MIRRNR[(image_idx)*5 + (gsu_idx)]

#define GET_OFFSET_RL_UPDATE_TASK_DESC(image_idx)                       RL_UPDATE_TASK_DESC_ADDRS[(image_idx)]
#define GET_OFFSET_GSU_UPDATE_RL_STATUS(image_idx, gsu_idx)             GSU_UPDATE_RL_STATUS_ADDRS[(image_idx)*5 + gsu_idx]

#define GET_OFFSET_GSU_UPDATE_AQM_STATUS(image_idx, gsu_idx)            GSU_UPDATE_AQM_STATUS_ADDRS[(image_idx)*5 + gsu_idx]

#define GET_OFFSET_AQM_PROBABILITY_CALC_DESC(image_idx)                 AQM_PROBABILITY_CALC_DESC_ADDRS[(image_idx)]
#define GET_OFFSET_AQM_Q_DESC(image_idx)                                AQM_Q_DESC_ADDRS[(image_idx)]
#define GET_OFFSET_GSU_FLUSH_STATUS(image_idx)                          GSU_FLUSH_STATUS_ADDRS[(image_idx)]
#define GET_OFFSET_GSU_SETTING_TABLE(image_idx)                         GSU_SETTING_TABLE_ADDRS[(image_idx)]

#define GET_OFFSET_UPDATE_MIRROR_DESC(mirport_idx)                      UPDATE_MIRROR_DESC_ADDRS[mirport_idx]
#define GET_OFFSET_UPDATE_MIRROR_WAKE_UP(mirport_idx)                   UPDATE_MIRROR_WAKE_UP_ADDRS[mirport_idx]
#define GET_OFFSET_PTR_UPDATE_FROM_SCHRNR(mirport_idx)                  PTR_UPDATE_FROM_SCHRNR[mirport_idx]
#define GET_OFFSET_MIRRNR_PD_FIFO(mirport_idx)                          (IMAGE_8_MIRRNR_PD_FIFO_ADDRESS + CRDP_TM_DEFS_MIRROR_PORT_PD_FIFO_SIZE*8*mirport_idx)
#define GET_OFFSET_UPDATE_MIRROR_STACK(update_mirror_task_idx)          UPDATE_MIRROR_STACK_ADDRS[update_mirror_task_idx]

#define GET_AQM_QUEUE_TABLE_SIZE(image_idx)                             CRDP_TM_DEFS_MAX_NUM_QUEUES_PER_RNR

#define GET_OFFSET_TRANSMIT_MIRROR_PORT_INFO(image_idx, gsu_idx)        TRANSMIT_MIRROR_PORT_INFO_ADDRS[(image_idx)*5 + (gsu_idx)]
#define GET_OFFSET_TX_STACK(image_idx, gsu_idx)                         TX_TASK_STACK_ADDRS[(image_idx)*5 + (gsu_idx)]

#define GET_OFFSET_TRANSMIT_NOGSU_TASK_DESC(reproc_idx)                 TRANSMIT_NOGSU_TASK_DESC_ADDRS[(reproc_idx)]
#define GET_OFFSET_TX_NOGSU_STACK(reproc_idx)                           TRANSMIT_NOGSU_TASK_STACK_ADDRS[(reproc_idx)]
#define GET_OFFSET_NOGSU_PD_FIFO_TABLE(reproc_idx)                      NOGSU_PD_FIFO_TABLE_ADDRS[(reproc_idx)]
#define NOGSU_PD_FIFO_TABLE_LOG2_SIZE                                   RDD_IMAGE_9_REPROC0_NOGSU_PD_FIFO_TABLE_LOG2_SIZE

#define GET_UPDATE_FIFO_TASK_ID(image_idx, qm_idx, gsu_idx)             UPDATE_FIFO_TASK_IDS[(image_idx)*5 + gsu_idx]
#define GET_UPDATE_RL_TASK_ID(image_idx)                                UPDATE_RL_TASK_IDS[(image_idx)]
#define GET_UPDATE_AQM_TASK_ID(image_idx)                               UPDATE_AQM_TASK_IDS[(image_idx)]
#define GET_TRANSMIT_TASK_ID(image_idx, gsu_idx)                        TRANSMIT_TASK_TASK_IDS[(image_idx)*5 + gsu_idx]
#define GET_TRANSMIT_NOGSU_TASK_ID(reproc_idx)                          TRANSMIT_NOGSU_TASK_IDS[reproc_idx]
#define GET_DRIVER_SERVICE_TASK_ID(image_idx)                           DRIVER_SERVICE_TASK_IDS[(image_idx)]
#define GET_UPDATE_MIRROR_TASK_ID(mirport_idx)                          UPDATE_MIRROR_TASK_IDS[mirport_idx]

#define GET_TM_RUNNER_IMAGE(runner_idx)                                 (rdp_core_to_image_map[runner_idx+NUM_OF_PROCESSING_RUNNERS]-tm0_lan_runner_image)

#endif
