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

#ifndef TM_SCHED_H
#define TM_SCHED_H

#include "drv_tm_common.h"
#include "drv_tm_sched_mem_mgmt.h"
#include "drv_tm_inp_info_mem_mgmt.h"

#define TM_SCHED_OUTPUT_CONNECT_PORT            0x8000          /* MSB (b[15] means port connection b[14:0] = portId */

/* Scheduler node Rate Limiter macro */
#define TM_SCHED_RL_ENABLE                      0x80

/* Regular scheduler node input pointer inp_info_ptr[1] macro's */
#define INP_PTR1_SIZE_SHIFT                     4
#define INP_PTR1_SIZE_MASK                      0x3
#define INP_PTR1_UNASSIGNED                     0
#define INP_PTR1_4P                             1
#define INP_PTR1_12P                            2
#define INP_PTR1_28P                            3

#define maxNbNodeInputs(type)   ((((type)&TYPE_MASK) == REDUCED_NODE) ? MAX(1,(((type)>>INP_PTR1_SIZE_SHIFT)&INP_PTR1_SIZE_MASK)) : \
                                ((((type)&TYPE_MASK) == REGULAR_NODE) ? (4<<(((type)>>INP_PTR1_SIZE_SHIFT)&INP_PTR1_SIZE_MASK))   : \
                                ((((type)&TYPE_MASK) == WIDE_NODE   ) ? (16+256)                                                  : \
                                                                        (16+512))))

extern uint8_t  segLength[];
extern uint16_t sched_dwrrNbInputs[];

uint16_t   calcSchedulerHpNum(tm_sched *node, uint16_t num_hp_inputs);
void       initSchedulerGroupOffset(tm_sched *node, tm_input_group_cfg *cfg);
int        tm_sched_get_max_inpIdxHw(tm_sched *node, tm_priority priority);
int        getInputInfoSegPtr(tm_sched *node, tm_tree_inp_info_ptr_tlb *inputInfoPtr, uint8_t type, int inpIdx, uint16_t* *segPtr, uint8_t *segType, int *segIdx, tm_extra_inp_info_ptr_state *extra_ptr_state, int createPtrList);

int        create_scheduler_node(tm_sched_list *schedulerList, tm_tree_schedulerMem_status *schedulerMemStatus, uint32_t db_nodeId, uint8_t type, uint8_t state, uint16_t *nodeIdx, tm_sched *node, tm_object_list *object_list);
#ifdef GENERIC_SCHEDULER_V2
int        duplicate_scheduler_node(tm_sched *node, uint8_t new_type, tm_tree_schedulerMem_status *schedulerMemStatus, tm_input_info_list *inputInfoList, tm_object_list *int_object_list);
#endif
int        remove_scheduler_node(tm_sched_list *schedulerList, tm_tree_schedulerMem_status *schedulerMemStatus, uint32_t db_nodeId              , uint16_t *nodeIdx, tm_sched *node, tm_object_list *object_list);
void       loadSchedulerNodeContext(tm_sched_list *schedulerList, uint16_t nodeIdx, tm_sched *node);
void       saveSchedulerNodeContext(tm_sched_list *schedulerList, tm_tree_schedulerMem_status *schedulerMemStatus, uint16_t node_idx, tm_sched *node, tm_object_list *object_list);
void       saveInputInfoEntry(tm_input_info_list *inputInfoList, uint16_t inpInfoIdx, tm_input_info *input_info, int nb);

#ifdef ONU
int        tm_sched_getParentNodeIdx(tm_sched_config *sched_cfg, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect);
#else
int        tm_sched_getParentNodeIdx(const bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect);
#endif
bcmos_bool tm_sched_is_rl_update_needed(tm_sched *node, uint32_t input_rl_enable);
uint8_t    tm_sched_get_node_mask(tm_sched *node, uint32_t input_rl_enable, int action);
void       tm_sched_get_rate(tm_sched *node, int inp_idx_hw, uint32_t *rate);
void       validate_rl_cfg_change (tm_shaping *shaping, tm_output_cfg *out_cfg, uint8_t output_connection, uint32_t *set_rl_bitmap, uint32_t *unset_rl_bitmap);
uint32_t   convertTmShapingToRlCfg(tm_shaping *shaping, tm_rate_limit_cfg *rlCfg, int rlUpPerSec, uint32_t max_aggr_size, uint8_t output_connection, int packet_shaping);
int        get_dwrr_group_index(tm_sched *node, int inp_idx_hw);
#ifdef GENERIC_SCHEDULER_V2_DBG
void       tm_sched_get_state_and_group_labels(tm_sched *node, char* *level_label, char* *group_label);
#endif
#endif
