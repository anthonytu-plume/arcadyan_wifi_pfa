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

#ifndef TM_QUEUE_H
#define TM_QUEUE_H

#include "drv_tm_common.h"
#include "rdp_platform.h"

#define  get_qm_id(queueList,queueIdx)                                          (((queueIdx) < (queueList)->nbQueueInt[0]) ? QM_DS : QM_US)
#define  tm_queue_idx_to_local_qm_q_idx(queueList,queueIdx)                     (((queueIdx) < (queueList)->nbQueueInt[0]) ? (queueIdx) : ((queueIdx) - (queueList)->nbQueueInt[QM_DS]))
#define  tm_queue_convert_idx(queueList,queueIdx,dst_queueList)                 (((queueIdx) < (queueList)->nbQueueInt[0]) ? (queueIdx) : ((dst_queueList)->nbQueueInt[QM_DS] + ((queueIdx) - (queueList)->nbQueueInt[QM_DS])))
#define  tm_queue_local_qm_q_idx_to_idx(queueList,local_qm_q_idx,qm_id)         (((qm_id == QM_DS) ? 0 : (queueList)->nbQueueInt[QM_DS]) +  (local_qm_q_idx))
#define  tm_queue_local_qm_q_idx_to_hw_idx(queueList,local_qm_q_idx,qm_id)      (((qm_id == QM_DS) ? 0 : (queueList)->nbQueueMax[QM_DS]) +  (local_qm_q_idx))
#define  tm_queue_idx_to_hw_idx(queueList,queueIdx)                             (((queueIdx  ) < (queueList)->nbQueueInt[0]) ? (queueIdx  ) : ((queueList)->nbQueueMax[QM_DS] + ((queueIdx  ) - (queueList)->nbQueueInt[QM_DS])))
#define  tm_queue_hw_idx_to_idx(queueList,queueIdxHw)                           (((queueIdxHw) < (queueList)->nbQueueMax[0]) ? (( (queueIdxHw)                                   < (queueList)->nbQueueInt[0]) ? (queueIdxHw)                                                                       : NO_DATA) : \
                                                                                                                               ((((queueIdxHw) - (queueList)->nbQueueMax[QM_DS]) < (queueList)->nbQueueInt[1]) ? ((queueList)->nbQueueInt[QM_DS] + ((queueIdxHw) - (queueList)->nbQueueMax[QM_DS])) : NO_DATA))

uint16_t get_free_segment_ptr(tm_queue_list *queueList, int qm_id, int length);
uint16_t findQueueIdx(tm_queue_list *queueList, uint32_t db_queueId, int *qm_id, uint16_t *freeIdx);
void     saveQueueData(tm_queue_list *queueList, uint16_t queueIdx, tm_queue *queue);
int      create_queue_data(tm_queue_list *queueList, uint32_t db_queueId, int qm_id, uint16_t queue_set_cfg, uint8_t state, uint16_t *queueIdx, tm_queue *queue, uint16_t *local_qm_q_idx, tm_object_list *object_list);
#ifdef ONU
int      tm_queue_getParentNodeIdx(uint32_t parent_db_node_id, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect);
#else
int      tm_queue_getParentNodeIdx(const bcmolt_rdp_tm_queue_key_ext *rdp_queue_key_ext, const bcmolt_rdp_tm_queue_cfg_data *rdp_queue_cfg, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect);
#endif
uint8_t  tm_queue_get_wred_aqm_cfg(tm_queue_config *queue_cfg, int l4s);

#endif
