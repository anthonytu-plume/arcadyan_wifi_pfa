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


/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/
/* #include <string.h> */
#include "drv_tm_sched.h"
#include "drv_tm_util.h"

uint16_t sched_maxNbInputs[NB_NODE_TYPE]  = {  2, 32,272,528};
uint16_t sched_dwrrNbInputs[NB_NODE_TYPE] = {  2,  8,128,256};

extern dev_log_id drv_tm_sched_log_id;

#ifndef ONU
static inline void       _parse_parent_type(const bcmolt_rdp_tm_parent *parent, uint16_t *portId, uint32_t *db_nodeId);
#endif
static inline bcmos_bool _is_rl_update_needed(tm_rate_limit_cfg *rl_cfg);
static        void       _reset_scheduler_node(tm_sched *node);

static void _reset_scheduler_node(tm_sched *node)
{
    memset(node,0,sizeof(tm_sched));
    node->db_nodeId            = NO_DATA;
    node->nodeId               = NO_DATA;
    node->next_nodeIdx         = NO_DATA;
    node->next_nodeId          = NO_DATA;
    node->inp_info_ptr[0]      = NO_DATA;
    node->inp_info_ptr[1]      = NO_DATA;
    node->cir_cfg.inp_info_ptr = NO_DATA;
    node->cir_cfg.next_inp_idx = NO_DATA;
    node->eir_cfg.inp_info_ptr = NO_DATA;
    node->eir_cfg.next_inp_idx = NO_DATA;
} 

uint16_t findSchedulerNodeIdx(tm_sched_list *schedulerList, uint32_t db_nodeId, uint32_t mask, uint16_t start_idx, uint16_t *freeIdx)
{
    /**********************************************************************************/
    /* Look for the idx in the *schedulerList list of the first scheduler satisfying: */
    /*     (schedulerNode[i].db_nodeId & mask) == (db_nodeId & mask)                  */
    /* The search in the list starts from index <start_idx>                           */
    /* It also returns in <*freeIdx> the first index of a free location in the list   */
    /**********************************************************************************/
    tm_sched *schedulerNode = schedulerList->schedulerNode;
    int       nbNode        = schedulerList->nbNode;
    int       nbEntry       = 0;
    int       stopIdx       = schedulerList->nbNodeMax;
    uint16_t  nodeIdx       = NO_DATA;
    int       found         = 0;
    int       i             = start_idx;

    *freeIdx   = NO_DATA;
    db_nodeId &= mask;

    while ((found!=0x3) && (i < stopIdx))
    {
        if (schedulerNode[i].db_nodeId == NO_DATA)
        {
            if ((found&0x1) == 0)
                *freeIdx = i;
            found |= 0x1;
        }
        else
        {
            if (!(found & 0x2) && ((schedulerNode[i].db_nodeId & mask) == db_nodeId))
            {
                nodeIdx = i;
                found |= 0x2;
            }
            nbEntry++;
            if (nbEntry == nbNode)
                found |= 0x2;           /* <db_nodeId> is perhaps not found but all available nodes have been scanned. ==> No need to continue searching for that node */
        }
        i++;
    }

    return nodeIdx;
}

uint16_t calcSchedulerHpNum(tm_sched *node, uint16_t num_hp_inputs)
{
    uint8_t type   = node->type;
    int     hp_num;

    if ((type & TYPE_MASK) == REDUCED_NODE)
    {
        hp_num = (type>>INP_PTR1_SIZE_SHIFT)&INP_PTR1_SIZE_MASK;
        return (uint16_t)MAX(0,hp_num-1);
    }
    else
    {
        bcmos_bool keep_color = ((node->config & TM_SCHED_CONFIG_CIR_EIR_KEEP_PRIORITY) != 0);

        if ((type & TYPE_MASK) == REGULAR_NODE)
        {
            if ((node->config & TM_SCHED_CONFIG_GROUP_MASK) == TM_SCHED_CONFIG_GROUP_STATIC)
                hp_num = node->hp_num + 1;                      /* Group config static   confirmed                                                   ==> No hp_num modification */
            else
            {
                hp_num = node->group_cfg.dwrr1_end;
                if (((node->config & TM_SCHED_CONFIG_GROUP_MASK) == TM_SCHED_CONFIG_GROUP_NO_SELECTION) && (num_hp_inputs != TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT))
                {
                    hp_num = MIN(num_hp_inputs,hp_num);         /* Group config mode not confirmed (so static per default)                           ==>  Set provided not default hp_num */

                    /* Confirm scheduler group config to static */
                    node->config = TM_SCHED_CONFIG_GROUP_STATIC | (node->config & ~TM_SCHED_CONFIG_GROUP_MASK);
                }
                else if (keep_color)
                    hp_num = node->group_cfg.sp1_offset;        /* Group config compact  confirmed or not confirmed with default hp_num requirement  ==> Set default hp_num such that CIR inputs (SP0 & DWRR0) go to CIR output and EIR inputs (SP1 & DWRR1) go to EIR outputs */
            }
            return (uint16_t)MAX(0,hp_num-1);
        }
        else /* wide/ultrawide */
        {
            return (keep_color ? 1 : 0);
        }
    }
}

#ifdef GENERIC_SCHEDULER_V2_DBG
void tm_sched_get_state_and_group_labels(tm_sched *node, char* *level_label, char* *group_label)
{
    uint8_t node_group = node->config & TM_SCHED_CONFIG_GROUP_MASK;
    uint8_t node_state = node->state  & TM_OBJECT_STATE_LEVEL_MASK;
    int     group_id;
    int     level_id;

    if      (node_group == TM_SCHED_CONFIG_GROUP_NO_SELECTION)
        group_id = GROUP_NO_SELECTION_ID;
    else if (node_group == TM_SCHED_CONFIG_GROUP_STATIC)
        group_id = GROUP_STATIC_ID;
    else if (node_group == TM_SCHED_CONFIG_GROUP_COMPACT)
        group_id = GROUP_COMPACT_ID;
    else
        group_id = GROUP_ERROR_ID;

    if      (node_state == TM_OBJECT_STATE_UNKNOWN_LEVEL)
        level_id = LEVEL_UNKNOWN_ID;
    else if (node_state == TM_OBJECT_STATE_USER_LEVEL)
        level_id = LEVEL_USER_ID;
    else if (node_state == TM_OBJECT_STATE_AGGREGATE_LEVEL)
        level_id = LEVEL_AGGREGATE_ID;
    else
        level_id = LEVEL_ERROR_ID;

    *group_label = group_clabel[group_id];
    *level_label = state_level[level_id];
}
#endif

void initSchedulerGroupOffset(tm_sched *node, tm_input_group_cfg *cfg)
{
    tm_input_group_cfg *group_cfg = &node->group_cfg;
    uint8_t             type      = node->type & TYPE_MASK;

    if (type == REDUCED_NODE)
    {
        if (((node->type >> INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK) == 1)
            *group_cfg = TM_INPUT_GROUP_CFG_REDUCED_1_INPUT;
        else
            *group_cfg = TM_INPUT_GROUP_CFG_REDUCED_2_INPUTS;
    }
    else if ((type == REGULAR_NODE)
             && ((node->config & TM_SCHED_CONFIG_GROUP_MASK) != TM_SCHED_CONFIG_GROUP_COMPACT)
            )
    {
        if (cfg && (cfg->dwrr0_offset != -1))
            *group_cfg = *cfg;
        else
        {
            group_cfg->dwrr0_offset =  8;
            group_cfg->sp1_offset   = 16;
            group_cfg->dwrr1_offset = 24;
            group_cfg->dwrr1_end    = 32;
        }
    }
    else if (type == WIDE_NODE)
    {
        group_cfg->sp1_offset   =   8;
        group_cfg->dwrr0_offset =  16;
        group_cfg->dwrr1_offset = 144;
        group_cfg->dwrr1_end    = 272;
    }
    else if (type == ULTRAWIDE_NODE)
    {
        group_cfg->sp1_offset   =   8;
        group_cfg->dwrr0_offset =  16;
        group_cfg->dwrr1_offset = 272;
        group_cfg->dwrr1_end    = 528;
    }
    else
    {
        group_cfg->dwrr0_offset = 0;
        group_cfg->dwrr1_offset = 0;
        group_cfg->sp1_offset   = 0;
        group_cfg->dwrr1_end    = 0;
    }

#ifdef GENERIC_SCHEDULER_V2_DBG
    if (type == REGULAR_NODE)
    {
        char *level_label;
        char *group_label;
        tm_sched_get_state_and_group_labels(node, &level_label, &group_label);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "initSchedulerGroupOffset      : Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ]  offset[dw0:sp1:dw1:end] = [ %2d %2d %2d %2d ]  config:state = 0x%2x 0x%2x - lvl:group = %s %s\n",
                   node->db_nodeId, node->type, node->nodeId, group_cfg->dwrr0_offset, group_cfg->sp1_offset, group_cfg->dwrr1_offset, group_cfg->dwrr1_end, node->config, node->state, level_label, group_label);
    }
#endif
}

int tm_sched_get_max_inpIdxHw(tm_sched *node, tm_priority priority)
{
    uint8_t             type         =  node->type & TYPE_MASK;
    tm_input_group_cfg *group_cfg    = &node->group_cfg;
    int                 max_inpIdxHw = -1;

    if (priority != RDP_TM_SCHED_PRIORITY_NO_CONNECT)
    {
        if (type == REDUCED_NODE)
            max_inpIdxHw = sched_maxNbInputs[type] - 1;
        else
        {
            if ((priority == RDP_TM_SCHED_PRIORITY_DWRR0) || (priority == RDP_TM_SCHED_PRIORITY_DWRR1))
            {
                if (priority == RDP_TM_SCHED_PRIORITY_DWRR0)
                    max_inpIdxHw = ((type == REGULAR_NODE) ? group_cfg->sp1_offset : group_cfg->dwrr1_offset) - 1;
                else
                    max_inpIdxHw  = group_cfg->dwrr1_end - 1;
            }
            else
                max_inpIdxHw = (priority < RDP_TM_SCHED_PRIORITY_DWRR0) ? ((int)priority - RDP_TM_SCHED_PRIORITY_SP0_BASE) : (group_cfg->sp1_offset + ((int)priority - RDP_TM_SCHED_PRIORITY_SP1_BASE));
        }
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "tm_sched_get_max_inpIdxHw     : node->type = 0x%2x - priority = %4d - max_inpIdxHw = %3d - group_cfg = [ %2d %2d %2d %2d ]\n",
        node->type, priority, max_inpIdxHw, group_cfg->dwrr0_offset, group_cfg->sp1_offset, group_cfg->dwrr1_offset, group_cfg->dwrr1_end); */

    return max_inpIdxHw;
}

#ifndef ONU
void loadSchedulerNodeContext(tm_sched_list *schedulerList, uint16_t nodeIdx, tm_sched *node)
{
    tm_sched *srcNode = &schedulerList->schedulerNode[nodeIdx];   /* Location in the internal data structure where to load the node */

    if (srcNode != node)
        memcpy(node,srcNode,sizeof(tm_sched));
}
#endif

void saveSchedulerNodeContext(tm_sched_list *schedulerList, tm_tree_schedulerMem_status *schedulerMemStatus, uint16_t node_idx, tm_sched *node, tm_object_list *object_list)
{
    /****************************************************************************************************************************************************/
    /* Save a scheduler node context at node_idx location in the internal data structure and, if needed, to the HW scheduler context memory space       */
    /* Let's name:                                                                                                                                      */
    /*    old_node_id: The node_id of the scheduler currently present at node_idx location in the internale data structure (=NO_DATA if location empty) */
    /*                 = schedulerList->schedulerNode[node_idx].nodeId                                                                                  */
    /*    new_node_id: The node_id of the scheduler to be saved in the internal data structure (=NO_DATA if node removal)                               */
    /*                 = node->nodeId                                                                                                                   */
    /*                                                                                                                                                  */
    /* Only the 3 following situations are supported:                                                                                                   */
    /*    1) Node creation    : (old_node_id == NO_DATA) && (new_node_id != NO_DATA)                                                                    */
    /*    2) Node deletion    : (old_node_id != NO_DATA) && (new_node_id == NO_DATA)                                                                    */
    /*    3) Node modification: (old_node_id != NO_DATA) && (new_node_id != NO_DATA) && (old_node_id == new_node_id)                                    */
    /*                          Current and new nodes must have same node_id and same type!                                                             */
    /*                                                                                                                                                  */
    /* The 2 following situations are forbiden:                                                                                                         */
    /*    1) NOP case                           : (old_node_id == new_node_id == NO_DATA)                                                               */
    /*    2) Combined node deletion and creation: (old_node_id != NO_DATA) && (new_node_id != NO_DATA) && (old_node_id != new_node_id)                  */
    /****************************************************************************************************************************************************/
    if (node_idx != NO_DATA)
    {
        tm_sched  *dst_node        = &schedulerList->schedulerNode[node_idx];   /* Location in the internal data structure where to save the node */
        uint16_t   node_id         =  dst_node->nodeId;
        int        delta_nbNode;
        int        nodeLength;
        int        mark;

        if (node && (node != dst_node))
        {
            if (node->db_nodeId != NO_DATA)
            {
                /* Protection against unsupported situation */
                assert((node_id == NO_DATA) || (node_id == node->nodeId));

                /* Node creation or modification */
                delta_nbNode = (node_id == NO_DATA) ? 1 : 0;
                node_id      = node->nodeId;
                nodeLength   = nodeSize[node->type & TYPE_MASK];
                mark         = 1;
            }
            else
            {
                /* Protection against NOP situation */
                if (node_id == NO_DATA)
                     return;

                /* Node removal */
                delta_nbNode = -1;
                nodeLength   = nodeSize[dst_node->type & TYPE_MASK];
                mark         = 0;
            }

            /* Copy scheduler node context and update status variables */
            memcpy(dst_node, node, sizeof(tm_sched));
            if (delta_nbNode)
            {
                schedulerList->nbNode += delta_nbNode;
                markSchedulerMemory(schedulerMemStatus, node_id, nodeLength, mark, object_list);        /* Update Scheduler Context memory utilisation */
            }
        }

        /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "saveSchedulerNodeContext      : Node [idx:dnId:type:nId] = [ %5d 0x%6x 0x%2x %4d ] - nodeMask[%5d] = 0x%2x\n",
                   node_idx,node->db_nodeId,node->type,node->nodeId,dst_node->nodeId,(dst_node->nodeId!=NO_DATA)?nodeMask[dst_node->nodeId]:NO_DATA);*/
    }
}

void saveInputInfoEntry(tm_input_info_list *inputInfoList, uint16_t inpInfoIdx, tm_input_info *input_info, int nb)
{
    /*******************************************************************************************************/
    /* Copy <*input_info> in the internal input_info list to the <nb> locations starting from <inpInfoIdx> */
    /*******************************************************************************************************/
    int i;

    if (input_info && (inpInfoIdx!=NO_DATA))
    {
        tm_input_info *dst_input_info = &inputInfoList->inputInfo[inpInfoIdx];

        for (i = 0; i < nb; i++)
        {
            if (dst_input_info != input_info)
            {
                /* Copy InputInfo entry */
                if      ((dst_input_info->object_idx == NO_DATA) && (input_info->object_idx != NO_DATA))
                {
                    inputInfoList->nbInput++;
                    /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "saveInputInfoEntry            : InputInfo entry    create - #entry = %4d  -  inputInfo[%4d][object_idx:dwrr_inc]  = [ %1d|%5d : %5d]\n",inputInfoList->nbInput,inpInfoIdx,((input_info->object_idx>>14)&0x3),(input_info->object_idx&TM_INPUT_INFO_IDX_MASK),input_info->dwrr_delta_inc);*/
                }
                else if ((dst_input_info->object_idx != NO_DATA) && (input_info->object_idx == NO_DATA))
                {
                    /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "saveInputInfoEntry            : InputInfo entry    remove - #entry = %4d  -  inputInfo[%4d][object_idx:dwrr_inc]  = [ %1d|%5d : %5d]\n",inputInfoList->nbInput,inpInfoIdx,((dst_input_info->object_idx>>14)&0x3),(dst_input_info->object_idx&TM_INPUT_INFO_IDX_MASK),dst_input_info->dwrr_delta_inc);*/
                    inputInfoList->nbInput--;
                }

                memcpy(dst_input_info, input_info, sizeof(tm_input_info));
            }
            dst_input_info++;
        }
    }
}

int create_scheduler_node(tm_sched_list *schedulerList, tm_tree_schedulerMem_status *schedulerMemStatus, uint32_t db_nodeId, uint8_t type, uint8_t state, uint16_t *nodeIdx, tm_sched *node, tm_object_list *object_list)
{
    /******************************************************************************************************************************************************/
    /* Created node is initialized in structure pointed by <*node> which is a scratch structure for later copy into the internal tm_sched_list structure. */
    /******************************************************************************************************************************************************/
    tm_sched *schedulerNode = schedulerList->schedulerNode;
    uint16_t  usedIdx;
    uint16_t  nodeId;

    /* Check node does not already exist and get index where to store it in the schedulerNode table */
    usedIdx = findSchedulerNodeIdx(schedulerList,db_nodeId,MAX_UINT32,0,nodeIdx);

    /* Sanity check - Verify that node does not yet exist */
    if (usedIdx != NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "create_scheduler_node         : Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x      ]  Request  -  Node already exists! [idx:dnId:type:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  ALARM\n",db_nodeId,type,usedIdx,schedulerNode[usedIdx].db_nodeId,schedulerNode[usedIdx].type,schedulerNode[usedIdx].nodeId);
        return TM_SCHED_ID_ASSIGNED_ERROR;
    }

    if (*nodeIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "create_scheduler_node         : Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x      ]  Request  -  No place anymore in scheduler memory  -  ALARM\n",db_nodeId,type);
        return TM_SCHED_NO_MEMORY_ERROR;
    }
  
    /* Instantiate the scheduler */
    nodeId = create_scheduler_nodeId(schedulerMemStatus, type, (node?0:1), object_list);

    if (nodeId == NODE_ID_UNASSIGNED)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "create_scheduler_node         : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ]  Request  -  Scheduler node unassigned  -  ALARM\n",*nodeIdx,db_nodeId,type);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }
    else
    {
        /* Create the scheduler node context - Reset it and make default assignment */
        if (node == NULL)
        {
            node = &schedulerNode[*nodeIdx];
            schedulerList->nbNode++;
        }
        _reset_scheduler_node(node);
        node->state                = state;
        node->db_nodeId            = db_nodeId;
        node->nodeId               = nodeId;
        node->type                 = type;

#ifdef DRV_TM_SCHED_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "create_scheduler_node         : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - inp_info_ptr[0:1] = [ %5d : %5d ]\n",*nodeIdx,db_nodeId,node->type,node->nodeId,node->inp_info_ptr[0],node->inp_info_ptr[1]);
#endif
    }

    return TM_SCHED_NO_ERROR;
}

#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
int duplicate_scheduler_node(tm_sched *node, uint8_t new_type, tm_tree_schedulerMem_status *schedulerMemStatus, tm_input_info_list *inputInfoList, tm_object_list *int_object_list)
{
    /****************************************************************************************************************************/
    /* <node> is a pointer to a copy of the scheduler to be duplicated. <tm_sched> field modifications can thus occur in-place. */
    /* The duplication implies the following modifications:                                                                     */
    /*     * node_id: New scheduler location in the HW scheduler context                                                        */
    /*     * type   : Scheduler type is change - the only supported change are: regular-->ultrawide and ultrawide-->regular     */
    /*     * All input related fields are resetted except <group_cfg> which is evaluated from state of the original scheduler   */
    /* All other scheduler fields are kept from the original scheduler.                                                         */
    /****************************************************************************************************************************/
    tm_input_group_cfg *group_cfg     = &node->group_cfg;
    uint8_t             old_type      = node->type & TYPE_MASK;
    uint16_t            node_id;
    uint8_t             inp_ptr1_type;
    bcmos_bool          keep_color    = ((node->config & TM_SCHED_CONFIG_CIR_EIR_KEEP_PRIORITY) != 0);
    int                 sp_inp_max[2] = {-1, -1};
    int                 hp_num;
    int                 i, j;
    
    assert(   ((old_type == REGULAR_NODE  ) && (new_type == ULTRAWIDE_NODE))
           || ((old_type == ULTRAWIDE_NODE) && (new_type == REGULAR_NODE  )));

    if (old_type == REGULAR_NODE)
    {
        hp_num = keep_color ? group_cfg->sp1_offset : group_cfg->dwrr1_end;
        if (node->hp_num != MAX(0,hp_num-1))
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "duplicate_scheduler_node      : Node [    dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - off[dw0:sp1:dw1:end] [ %2d %2d %2d %2d ] - hp_num(=%d) != %d  Incompatible for scheduler type change  -  ALARM\n",
                       node->db_nodeId, node->type, node->nodeId, group_cfg->dwrr0_offset, group_cfg->sp1_offset, group_cfg->dwrr1_offset, group_cfg->dwrr1_end, node->hp_num, MAX(0,hp_num-1));
            return TM_SCHED_STATE_ERROR;
        }
    }

    node_id = create_scheduler_nodeId(schedulerMemStatus, new_type, 0, int_object_list);        /* Instantiate the scheduler */

    if (node_id == NODE_ID_UNASSIGNED)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "duplicate_scheduler_node      : Node [    dnId:typ:nId] = [       0x%7x 0x%2x      ]  Request  -  Scheduler node unassigned  -  ALARM\n",node->db_nodeId,new_type);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }

    node->type    = new_type;
    node->nodeId  = node_id;
    node->config &= ~TM_SCHED_CONFIG_GROUP_MASK;        /* Reset group cfg bits */
    if (new_type == REGULAR_NODE)
        node->config |= (node->state & TM_OBJECT_STATE_USER_LEVEL) ? TM_SCHED_CONFIG_GROUP_COMPACT : TM_SCHED_CONFIG_GROUP_STATIC;

    /* Init group_cfg to default values */
    initSchedulerGroupOffset(node, NULL);

    /* Specific configuration in case of regular node */
    if (new_type == REGULAR_NODE)
    {
        /* Update group cfg in case of compact node */
        if (node->config & TM_SCHED_CONFIG_GROUP_COMPACT)
        {
            /* Original scheduler is ultrawide; duplicated is regular. */
            if (node->inp_info_ptr[0] != NO_DATA)
            {
                tm_input_info *input_info = &inputInfoList->inputInfo[node->inp_info_ptr[0]];
                for (i = 0; i < 2; i++)
                    for (j = 0; j < 8; j++)
                    {
                        if (input_info->object_idx != NO_DATA)
                            sp_inp_max[i] = j;
                        input_info++;
                    }
            }

            /* Update group cfg */
            group_cfg->dwrr0_offset = (sp_inp_max[0] + 1);
            group_cfg->sp1_offset   = group_cfg->dwrr0_offset + node->dwrr_inp_count[0];
            group_cfg->dwrr1_offset = group_cfg->sp1_offset   + (sp_inp_max[1] + 1);
            group_cfg->dwrr1_end    = group_cfg->dwrr1_offset + node->dwrr_inp_count[1];
        }

        /* Defining the length of the second input_info segment, so indirectly the total number of inputs supported */
        inp_ptr1_type = INP_PTR1_UNASSIGNED;
        while (group_cfg->dwrr1_end > (4 << inp_ptr1_type))
                inp_ptr1_type++;
        node->type |= (inp_ptr1_type << INP_PTR1_SIZE_SHIFT);

        hp_num       = keep_color ? group_cfg->sp1_offset : group_cfg->dwrr1_end;
        node->hp_num = MAX(0,hp_num-1);
    }
    else
        node->hp_num = keep_color ? 1 : 0;

    /* Reset scheduler node context input related fields */
    node->inp_info_ptr[0]   = NO_DATA;
    node->inp_info_ptr[1]   = NO_DATA;
    node->input_type        = 0;
    node->input_rl_enable   = 0;
    node->dwrr_inp_count[0] = 0;
    node->dwrr_inp_count[1] = 0;
    node->dwrr_queue_inp[0] = 0;
    node->dwrr_queue_inp[1] = 0;

#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "duplicate_scheduler_node      : Node [    dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - off[dw0:sp1:dw1:end] [ %2d %2d %2d %2d ] - hp_num = %d\n",
               node->db_nodeId, node->type, node->nodeId, node->group_cfg.dwrr0_offset, node->group_cfg.sp1_offset, node->group_cfg.dwrr1_offset, node->group_cfg.dwrr1_end, node->hp_num);
#endif

    return TM_SCHED_NO_ERROR;
}
#endif

static inline void _parse_parent_type(const bcmolt_rdp_tm_parent *parent, uint16_t *portId, uint32_t *db_nodeId)
{
    uint8_t node_id_ext = 0;    /* Currently hidden scheduler (node_id_ext!=0) are only connected to queues */

    *portId    = (parent->parent_type == BCMOLT_RDP_TM_PARENT_TYPE_PORT    ) ? (uint32_t)0                                                                                     : NO_DATA;
    *db_nodeId = (parent->parent_type == BCMOLT_RDP_TM_PARENT_TYPE_TM_SCHED) ? TM_SCHED_GET_DB_NODE_ID(node_id_ext, parent->u.tm_sched.node_id, parent->u.tm_sched.subnode_id) : NO_DATA;
}
#endif

static inline bcmos_bool _is_rl_update_needed(tm_rate_limit_cfg *rl_cfg)
{
    return (((rl_cfg->enable_exp & 0x80) && (rl_cfg->max > 0)) ? BCMOS_TRUE : BCMOS_FALSE);
}

bcmos_bool tm_sched_is_rl_update_needed(tm_sched *node, uint32_t input_rl_enable)
{
    return (_is_rl_update_needed(&node->cir_cfg.rl_cfg) || _is_rl_update_needed(&node->eir_cfg.rl_cfg) || input_rl_enable);
}

uint8_t tm_sched_get_node_mask(tm_sched *node, uint32_t input_rl_enable, int action)
{
    uint8_t node_mask = 0;

    if ((action != TM_OBJECT_RESET) && (node->nodeId != NO_DATA))
    {
        node_mask  = ((uint8_t)1 << BIT_ID_NODE_MASK);
        node_mask |= (tm_sched_is_rl_update_needed(node, input_rl_enable)) ? ((uint8_t)1 << BIT_ID_RL_NODE_MASK ) : 0;
        node_mask |= (node->config & TM_SCHED_CONFIG_PFC_ENABLE          ) ? ((uint8_t)1 << BIT_ID_PFC_NODE_MASK) : 0;
    }

    return node_mask;
}

void tm_sched_get_rate(tm_sched *node, int inp_idx_hw, uint32_t *rate)
{
    /*******************************************************************************************/
    /* Given a specific input from a specific node, evaluate the reference rate for that input */
    /*******************************************************************************************/
    uint8_t    type      = node->type & TYPE_MASK;
    uint16_t   hp_num    = node->hp_num;
    uint32_t  *ref_rate  = &node->rate[RATE_REF ][0];
    uint32_t  *peak_rate = &node->rate[RATE_PEAK][0];
    int        inp_idx   = inp_idx_hw;

    if (type >= WIDE_NODE)
    {
        hp_num = (hp_num ? (sched_maxNbInputs[type] >> 1) : sched_maxNbInputs[type]);
        hp_num--;
        
        if ((inp_idx >= node->group_cfg.sp1_offset) && (inp_idx < node->group_cfg.dwrr1_offset))
            inp_idx += ((inp_idx < node->group_cfg.dwrr0_offset) ? node->group_cfg.dwrr1_offset : node->group_cfg.sp1_offset) - node->group_cfg.dwrr0_offset;
    }

    if (inp_idx <= hp_num)
    {
        rate[RATE_REF ] = ref_rate[0];
        rate[RATE_PEAK] = peak_rate[0];

        if (node->cir_cfg.rl_cfg.enable_exp)
        {
            if (ref_rate[0] < ref_rate[1])
                rate[RATE_REF ] = ref_rate[0] ? MIN(ref_rate[0] << DWRR_CYCLE_PER_WINDOW_LOG2,ref_rate[1]) : ref_rate[1];
            rate[RATE_PEAK] = peak_rate[0] + peak_rate[1];
        }
    }
    else
    {
        rate[RATE_REF ] = ref_rate[1];
        rate[RATE_PEAK] = peak_rate[1];
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "tm_sched_get_rate             : Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - [inp_idx:hp_num] = [%3d:%3d] ref = [ %d %d ] - peak = [ %d %d ] -  rate[ref:peak] = [ %d %d ]\n",
        node->db_nodeId,node->type,node->nodeId,inp_idx,hp_num,ref_rate[0],ref_rate[1],peak_rate[0],peak_rate[1],rate[RATE_REF],rate[RATE_PEAK]); */
}

#ifdef A0_TM_WORKAROUND
#define MIN_RL_BURST_SIZE_A0 (2048) /*make sure the RL_min clamp in A0 GSU doesn't affect RL */
#endif

void validate_rl_cfg_change(tm_shaping *shaping, tm_output_cfg *out_cfg, uint8_t output_connection, uint32_t *set_rl_bitmap, uint32_t *unset_rl_bitmap)
{
    /*****************************************************************************************************/
    /* RL delta increment maximization needed only in case of toggling from a RL enable to disable state */
    /*****************************************************************************************************/
    bcmos_bool enable_rl = !output_connection || shaping->enable;

    if (( (out_cfg->rl_cfg.enable_exp & 0x80) && !enable_rl) ||
        (!(out_cfg->rl_cfg.enable_exp & 0x80) &&  enable_rl)
       )
    {
        /* RL enable state toggle */
        if (enable_rl)
            *set_rl_bitmap   |= (1 << out_cfg->next_inp_idx);
        else
        {
            *unset_rl_bitmap |= (1 << out_cfg->next_inp_idx);
            out_cfg->rl_cfg.enable_exp = 0x80 | TM_RL_SHIFT_MAX;
            out_cfg->rl_cfg.max        = TM_RL_RANGE_MAX - 1;
            out_cfg->rl_cfg.delta_inc  = TM_RL_RANGE_MAX - 1;
        }
    }
}

#define MAX_BURST_DURATION_US   10000   /* [us] - Default maximum burst duration at RL rate limit */

uint32_t convertTmShapingToRlCfg(tm_shaping *shaping, tm_rate_limit_cfg *rlCfg, int rlUpPerSec, uint32_t max_aggr_size, uint8_t output_connection, int packet_shaping)
{
    /***************************************************************************************************************/
    /* Compute the Rate Limiting HW parameters to be programmed based on the provided configuration                */
    /* output_connection: 0 if the output is not connected - CIR_OUTPUT/EIR_OUTPUT otherwise                       */
    /* Note             : If the output is not connected (output_connection == 0), Rate Limiting                   */
    /*                    HW parameters are initialized such to guarantee no PD will be directed to that output    */
    /*                    ==> rlCfg->enable_exp = 0x80 ; rlCfg->max = 0; rlCfg->delta_inc = 0;                     */
    /*                    ==> RL is enabled independently on provided config but RL counter max value is set to 0. */
    /*                    ==> If RL is enabled and RL max = 0, RLnodeMask bit won't be set in order to save cycle. */
    /*                        Indeed RL update with this setting is useless.                                       */
    /***************************************************************************************************************/
    uint32_t rl_rate;
    uint64_t burst_size;
    uint64_t rlMax  = 0;
    uint64_t rlInc  = 0;
    uint64_t tmp;
    int32_t  shift  = 0;
    int32_t  shRate = 0;
    int32_t  sh_min = 0;
    int32_t  sh_max = 0;
    int32_t  burstDuration_us = MAX_BURST_DURATION_US;  /* [us] - Maximum burst duration at <shaping_rate> rate ==> = 10 ms */

    uint32_t shaping_rate       = shaping->rate;        /* [kbps] */
    uint32_t shaping_burst_size = shaping->burst_size;  /* [byte] */

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg       : shaping[enable:rate:burst_size] = [ %1d %6d %6d ] - packet_shaping = %1d\n", shaping->enable, shaping->rate, shaping->burst_size, packet_shaping); */

    /* (shaping->burst_size == 0) : Meaning dependent on target */
    if (shaping_burst_size == 0)
#ifdef ONU
        shaping_burst_size = TM_SHAPING_BURST_SIZE_DEFAULT;
#else
        shaping_rate = 0;
#endif

    if (packet_shaping)
    {
        /* Convert packet shaping to byte shaping */
        shaping_rate       = ((shaping_rate << (6 + 3)) + 500) / 1000;
        shaping_burst_size = (shaping_burst_size << 6);
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg       : shaping[enable:rate:burst_size] = [ %1d %6d %6d ] - packet_shaping = %1d\n", shaping->enable, shaping_rate, shaping_burst_size, packet_shaping); */
    }

    if (output_connection && shaping->enable)
    {
        /* Rate limiter enabled */
        rl_rate = shaping_rate;

        /* Optimize shaping_rate dynamic for better computation accuracy */
        rlInc  = (uint64_t)shaping_rate;
        while (rlInc && ((rlInc&0xC0000000)==0))
        {
            rlInc<<=1;
            shRate++;
        }

        /* Validate burst_size value [byte] - Default burst_size corresponds to a burst at <shaping_rate> rate during <burstDuration_us> us */
        burst_size = (shaping_burst_size == TM_SHAPING_BURST_SIZE_DEFAULT) ? (((125*rlInc*burstDuration_us + 500000)/1000000 + (1 << (shRate ? (shRate - 1) : 0))) >> shRate) : (uint64_t)shaping_burst_size;

        /* Validate rlInc value - *1000 as shaping_rate in [kbps] ==> rlInc: bit per (1/rlUpPerSec) second */
        rlInc = (rlInc*1000+(rlUpPerSec>>1))/rlUpPerSec;
#ifdef DRV_TM_SCHED_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg   dbg : [rate:rlUpPerSec:shRate:rlInc:burst] = [%d:%d:%d:%ld:%ld]\n",shaping_rate,rlUpPerSec,shRate,rlInc,burst_size);
#endif

#ifdef A0_TM_WORKAROUND
        burst_size = MAX(burst_size, MAX(MIN(4095 /* avoid 4096 causes minimum exp of 1 */, max_aggr_size), MIN_RL_BURST_SIZE_A0));
#endif

        /* Define RL right shift */
        tmp = (burst_size<<(3+TM_RL_RANGE_MARGIN))>>TM_RL_RANGE_MAX_LOG2;
        while (tmp)
        {
            shift++;
            tmp>>=1;
        }
        shift = MIN(shift,TM_RL_SHIFT_MAX);

        /* Evaluate the required minimum right shift */
        tmp = (TM_RL_PCK_SIZE_MAX >> (TM_RL_RANGE_MAX_LOG2 - 3));
        while (tmp)
        {
            sh_min++;
            tmp>>=1;
        }

        tmp = (shaping_rate>>(TM_RL_RANGE_MAX_LOG2-TM_RL_RANGE_MARGIN-10))/rlUpPerSec;
        tmp >>= sh_min;
        while (tmp)
        {
            sh_min++;
            tmp>>=1;
        }
        sh_min = MIN(sh_min,TM_RL_SHIFT_MAX);

        /* Evaluate maximum shift to guarantee a regulation precision of +/-1.56% */
        sh_max = shRate;
        while ((rlInc >> (sh_max + 1)) >= (1 << 5))
            sh_max++;
        sh_max -= shRate;

        shift = MAX(sh_min, MIN(shift, sh_max));

        /* Compute RL increment */
        shRate += shift;
        if (shRate > 0)
            rlInc = (rlInc+((uint64_t)1<<(shRate-1))) >> shRate;

        /* Compute RL maximum value */
        rlMax = (uint64_t)burst_size << 3;
        if (shift > 0)
            rlMax = (rlMax+(1<<(shift-1))) >> shift;
        rlMax = MAX(rlInc, rlMax);

        /* Set RL configuration */
        rlCfg->enable_exp = 0x80 | (shift&0x0F);
        rlCfg->max        = (rlMax >= TM_RL_RANGE_MAX) ? (TM_RL_RANGE_MAX-1) : rlMax;
        rlCfg->delta_inc  = (rlInc >= TM_RL_RANGE_MAX) ? (TM_RL_RANGE_MAX-1) : rlInc;

        shaping->actual_rate       = 10*((uint32_t)rlCfg->delta_inc << (shift&0x0F));
        shaping->actual_burst_size = ((uint32_t)rlCfg->max << (shift&0x0F)) >> 3;
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg       : rlCfg[en_exp:max:delta] = [ 0x%2x %6d %6d ] - actual[rate:burst_size] = [ %6d %6d ]\n",
            rlCfg->enable_exp, rlCfg->max, rlCfg->delta_inc, shaping->actual_rate, shaping->actual_burst_size); */
    }
    else
    {
        /* Rate limiting disabled or forced to block flow if output not connected */
        if (output_connection)
        {
            rl_rate           = MAX_REF_RATE;
            rlCfg->enable_exp = TM_RL_SHIFT_MAX;
            rlCfg->max        = TM_RL_RANGE_MAX - 1;
            rlCfg->delta_inc  = TM_RL_RANGE_MAX - 1;
        }
        else
        {
            rl_rate           = 0;
            rlCfg->enable_exp = 0x80;
            rlCfg->max        = 0;
            rlCfg->delta_inc  = 0;
        }

        shaping->actual_rate       = 0;
        shaping->actual_burst_size = 0;
    }

    if (packet_shaping)
    {
        /* Re-convert back to packet shaping - Consider packet_size = 64 bytes in packet_shaping mode [kbps] --> [pck/s] */
        rl_rate                    = (uint32_t)((((uint64_t)(rl_rate             ) * 125) + (1 << 5)) >> 6);    /* [pck/s] */
        shaping->actual_rate       = (uint32_t)((((uint64_t)(shaping->actual_rate) * 125) + (1 << 5)) >> 6);    /* [pck/s] */
        shaping->actual_burst_size = (shaping->actual_burst_size + (1 << 5)) >> 6;                              /* [pck]   */
    }

#ifdef DRV_TM_SCHED_DBG
    if (packet_shaping)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg       : TM shaping[en:rate[pck/s]:burst[pck]] = [ %1d : %9d [pck/s]: %9d [pck ]] - RlCfg[en_exp:max:delta] = [ 0x%2x %6d %6d ] - rlUpPerSec = %8d\n",
            shaping->enable,shaping->rate,shaping->burst_size,rlCfg->enable_exp,rlCfg->max,rlCfg->delta_inc,rlUpPerSec);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg       : TM shaping[en:rate[pck/s]:burst[pck]] = [ %1d : %9d [pck/s]: %9d [pck ]] - RlCfg[en_exp:max:delta] = [ 0x%2x %6d %6d ] - actual[rate:burst_size] = [ %6d %6d ]\n",
            shaping->enable,shaping->rate,shaping->burst_size,rlCfg->enable_exp, rlCfg->max, rlCfg->delta_inc, shaping->actual_rate, shaping->actual_burst_size);
    }
    else
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg       : TM shaping[en:rate[kbps]:burst[byte]] = [ %1d : %9d [kbps ]: %9d [byte]] - RlCfg[en_exp:max:delta] = [ 0x%2x %6d %6d ] - rlUpPerSec = %8d\n",
            shaping->enable, shaping->rate, shaping->burst_size, rlCfg->enable_exp, rlCfg->max, rlCfg->delta_inc, rlUpPerSec);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "convertTmShapingToRlCfg       : TM shaping[en:rate[kbps]:burst[byte]] = [ %1d : %9d [kbps ]: %9d [byte]] - RlCfg[en_exp:max:delta] = [ 0x%2x %6d %6d ] - actual[rate:burst_size] = [ %6d %6d ]\n",
            shaping->enable, shaping->rate, shaping->burst_size, rlCfg->enable_exp, rlCfg->max, rlCfg->delta_inc, shaping->actual_rate, shaping->actual_burst_size);
    }
#endif

    return rl_rate;
}

#ifdef ONU
int tm_sched_getParentNodeIdx(tm_sched_config *sched_cfg, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect)
#else
int tm_sched_getParentNodeIdx(const bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_parent *parent[2] = {&rdp_sched_cfg->parent, &rdp_sched_cfg->eir_parent};
#endif

    uint16_t portId[2]      = { NO_DATA   , NO_DATA};
    uint32_t db_nodeId[2]   = { NO_DATA   , NO_DATA};
    uint32_t parent_db_nodeId;
    uint8_t  output_port[2] = { CIR_OUTPUT, EIR_OUTPUT};
    uint16_t freeIdx;
    int      error_code     = TM_SCHED_NO_ERROR;
    int      i;

    /* Default assignements */
    parent_db_nodeId = NO_DATA;
    *nodeIdx         = NO_DATA;
    *outputConnect   = 0x0;

    /* Parent scheduler validation */
#ifndef ONU
    _parse_parent_type(parent[0],&portId[0],&db_nodeId[0]);
    _parse_parent_type(parent[1],&portId[1],&db_nodeId[1]);
#else
    if (sched_cfg->parent_db_node_id == NO_DATA)
    {
        portId[0] = sched_cfg->root_id;
        portId[1] = sched_cfg->root_id;
    }
    db_nodeId[0] = (sched_cfg->sched_params[0].priority != (tm_priority)RDP_TM_SCHED_PRIORITY_NO_CONNECT) ? sched_cfg->parent_db_node_id : NO_DATA;
    db_nodeId[1] = (sched_cfg->sched_params[1].priority != (tm_priority)RDP_TM_SCHED_PRIORITY_NO_CONNECT) ? sched_cfg->parent_db_node_id : NO_DATA;
#endif
#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "tm_sched_getParentNodeIdx     : dnId = [ 0x%7x 0x%7x ]  portId = [ %5d : %5d ]\n",db_nodeId[0],db_nodeId[1],portId[0],portId[1]);
#endif

    if ((((portId[0]    == NO_DATA) && (portId[1]    == NO_DATA)) && ((db_nodeId[0] == NO_DATA) && (db_nodeId[1] == NO_DATA))) ||       /* No CIR/EIR connection ==> Error - Prevent creation of a floating scheduler node.             */
        (((portId[0]    != NO_DATA) || (portId[1]    != NO_DATA)) && ((db_nodeId[0] != NO_DATA) || (db_nodeId[1] != NO_DATA))) ||       /* Last node: If an output is connected to a port, the other one can not be connected to a node */
        ( (portId[0]    != NO_DATA) && (portId[1]    != NO_DATA)  &&  (portId[0]    != portId[1]   ))                          ||       /* If CIR and EIR are connected to a port, it must be the same port                             */
        ( (db_nodeId[0] != NO_DATA) && (db_nodeId[1] != NO_DATA)  &&  (db_nodeId[0] != db_nodeId[1]))                                   /* If CIR and EIR are connected to a node, it must be the same node                             */
       )
        return TM_SCHED_PARENT_ERROR;

    /* Check if source scheduler is final node */
    for (i = 0; i < 2; i++)
    {
        if (portId[i] != NO_DATA)
        {
            *outputConnect |= output_port[i];
            *nodeIdx        = TM_SCHED_OUTPUT_CONNECT_PORT | portId[i];
        }
    }
    if (*outputConnect)
    {
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "tm_sched_getParentNodeIdx     : nodeIdx = 0x%8x outputConnect = 0x%2x\n", *nodeIdx, *outputConnect); */
        return TM_SCHED_NO_ERROR;
    }

    /* Look for child scheduler */
    for (i = 0; i < 2; i++)
    {
        if (db_nodeId[i] != NO_DATA)
        {
            *outputConnect  |= output_port[i];
            parent_db_nodeId = db_nodeId[i];
        }
    }
    *nodeIdx = findSchedulerNodeIdx(schedulerList,parent_db_nodeId,MAX_UINT32,0,&freeIdx);
    if (*nodeIdx == NO_DATA)
        error_code = TM_SCHED_PARENT_ERROR;

    return error_code;
}

int remove_scheduler_node(tm_sched_list *schedulerList, tm_tree_schedulerMem_status *schedulerMemStatus, uint32_t db_nodeId, uint16_t *nodeIdx, tm_sched *node, tm_object_list *object_list)
{
    tm_sched *schedulerNode = schedulerList->schedulerNode;
    int       mark          = 0;
    uint16_t  freeIdx;

    if (node == NULL)
    {
        /* Check node exists and get its index in the schedulerNode table */
        *nodeIdx = findSchedulerNodeIdx(schedulerList, db_nodeId, MAX_UINT32, 0, &freeIdx);

        /* Sanity check - Verify that node exists */
        if (*nodeIdx == NO_DATA)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "remove_scheduler_node         : Request    [idx:dnId:type:nId]     = [      0x%6x           ]  -  Node does not exist!  -  ALARM\n",db_nodeId);
            return TM_SCHED_ID_UNASSIGNED_ERROR;
        }

        node = &schedulerNode[*nodeIdx];
        mark = 1;
        schedulerList->nbNode--;
    }
    else
    {
        if (node->db_nodeId != db_nodeId)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "remove_scheduler_node         : Request    [idx:dnId:type:nId]     = [      0x%6x 0x%2x %4d ]  -  db_nodeId != 0x%6x  -  ALARM\n",node->db_nodeId,node->type,node->nodeId,db_nodeId);
            return TM_SCHED_ID_ASSIGNED_ERROR;
        }
    }

    /* Remove the scheduler */
    remove_scheduler_nodeId(schedulerMemStatus, node->type, node->nodeId, mark, object_list);
#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "remove_scheduler_node         : Node [idx:dnId:type:nId]     = [ %5d 0x%6x 0x%2x %4d ]  -  inp_info_ptr[0:1] = [ %5d : %5d ]\n",*nodeIdx,db_nodeId,node->type,node->nodeId,node->inp_info_ptr[0],node->inp_info_ptr[1]);
#endif

    /* Reset the node */
    _reset_scheduler_node(node);

    return TM_SCHED_NO_ERROR;
}

int getInputInfoSegPtr(tm_sched *node, tm_tree_inp_info_ptr_tlb *inputInfoPtr, uint8_t type, int inpIdx, uint16_t* *segPtr, uint8_t *segType, int *segIdx, tm_extra_inp_info_ptr_state *extra_ptr_state, int createPtrList)
{
    /************************************************************************************************************************************************************************************************/
    /* The function returns the location (uint16_t* *segPtr) of a pointer in tm_sched or tm_tree_inp_info_ptr_tlb structure where to store the start location of the inputInfo segment of interest. */
    /* If the segment is already instantiated, pointed value *(*segPtr) is already allocated                                                                                                        */
    /* If the segment is not yet instantiated, pointed value *(*segPtr) equals NO_DATA                                                                                                              */
    /* Return pointer can be (*segPtr=NULL) in one single case:                                                                                                                                     */
    /*    createPtrList == 0 : *segPtr should point to inputInfoPtr table (Wide and Ultra-Wide nodes) but no list has been generated in the table (node->inp_info_ptr[1] == NO_DATA)                */
    /* Error is returned if:                                                                                                                                                                        */
    /*    Incoherency between inpIdx, maxInput and node type                                                                                                                                        */
    /*    createPtrList == 1 : *segPtr should point to inputInfoPtr table (Wide and Ultra-Wide nodes) but there is no place anymore in the table to create a list.                                  */
    /************************************************************************************************************************************************************************************************/

    int       nodeType     = (node->type & TYPE_MASK);
    int       inputType    = (node->type>>INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK;
    int       reqInpType   = (type      >>INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK;
    int       inpInfo32Ptr;               /* Pointer index [0:63] to the relevant 32-entry segment in the inputInfoPtr->inp_info_ptr table      */
    int       inpInfo32Idx;               /* Entry index in the relevant 32-entry segment to be connected                                       */
    int       ptrIdx;                     /* Index of the 16-inp segment containing inpIdx entry (Wide and Ultra-Wide nodes only)               */
    int       maxInput;
    int       reqMaxInput;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "getInputInfoSegPtr : Node [dnId:type] = [ 0x%6x 0x%2x ]  -  [type:inpIdx] = [ 0x%2x : %3d ]  [*segPtr : *segType : *segIdx] = [ %4d : %1d : %3d ]  -  Begin\n",node->db_nodeId,node->type,type,inpIdx,*segPtr,*segType,*segIdx); */

    /* Default values */
    *segPtr = NULL;
    extra_ptr_state->inp_info_ptr_idx = NO_DATA;

    /******************************************************************************************************************************/
    /* Estimate the characteristics of the input segment corresponding to the requested node inpIdx                               */
    /*   segPtr  : Pointer to pointer to the memory space containing the start pointer value of the InputInfo segment of interest */
    /*   segType : Segment type - Type {0:NB_INP4_SEG_TYPE-1} corresponding to segLength {1,2,4,12,28,16}                         */
    /*   segIdx  : Index in the segment of interest corresponding to the requested node inpIdx                                    */
    /******************************************************************************************************************************/

    if (inpIdx < 0)
        return TM_SCHED_INPUT_IDX_ERROR;

    switch (nodeType)
    {
        case REDUCED_NODE:
            maxInput    = inputType;
            reqMaxInput = reqInpType;
            if (maxInput && reqMaxInput && (maxInput!=reqMaxInput))
                return TM_SCHED_INPUT_IDX_ERROR;
            maxInput = MAX(maxInput,reqMaxInput);
            if ((maxInput > 2) || (inpIdx >= maxInput))
                return TM_SCHED_INPUT_IDX_ERROR;
            *segType = maxInput-1;
            *segIdx  = inpIdx;
            *segPtr  = &node->inp_info_ptr[0];
            break;
        case REGULAR_NODE:
            maxInput    = 4<<inputType;
            reqMaxInput = 4<<reqInpType;
            if ((maxInput>4) && (reqMaxInput>4) && (maxInput!=reqMaxInput))
                return TM_SCHED_INPUT_IDX_ERROR;
            maxInput = MAX(maxInput,reqMaxInput);
            if (inpIdx >= maxInput)
                return TM_SCHED_INPUT_IDX_ERROR;
            if (inpIdx < 4)
            {
                *segType = INP4_SEG_IDX;
                *segIdx  = inpIdx;
                *segPtr  = &node->inp_info_ptr[0];
            }
            else
            {
                *segType = (maxInput<=8) ? INP4_SEG_IDX : ((maxInput<=16) ? INP12_SEG_IDX : INP28_SEG_IDX);
                *segIdx  = inpIdx-4;
                *segPtr  = &node->inp_info_ptr[1];
            }
            break;
        case WIDE_NODE:
        case ULTRAWIDE_NODE:
            maxInput = (nodeType==WIDE_NODE) ? (16+256) : (16+512);
            if (inpIdx >= maxInput)
                return TM_SCHED_INPUT_IDX_ERROR;
            *segType = INP16_SEG_IDX;
            *segIdx  = inpIdx & 0xF;
            ptrIdx   = inpIdx >> 4;
            if (ptrIdx == 0)
            {
                *segPtr = &node->inp_info_ptr[0];
            }
            else
            {
                inpInfo32Ptr = node->inp_info_ptr[1];
                inpInfo32Idx = ptrIdx-1;
                if (inpInfo32Ptr == NO_DATA)
                {
                    /* 32-entry segment in inputInfoPtr->inp_info_ptr table not reserved */
                    if (createPtrList)
                    {
                        /* Make the reservation and allocation for the 32-entry segment in inputInfoPtr->inp_info_ptr table */
                        int      nb32InpPtrSeg = inputInfoPtr->nb32InpPtrSeg;
                        uint64_t occupancy     = inputInfoPtr->occupancy;
                        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "getInputInfoSegPtr            : nb32InpPtrSeg = %2d\n",nb32InpPtrSeg); */
                        inpInfo32Ptr = 0;
                        while (((occupancy&0x1)==1) && (inpInfo32Ptr<nb32InpPtrSeg))
                        {
                            occupancy >>= 1;
                            inpInfo32Ptr++;
                        }
                        if (inpInfo32Ptr>=nb32InpPtrSeg)
                        {
                            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_sched_log_id, "getInputInfoSegPtr            : [&node->inp_info_ptr[1]:inpInfo32Ptr:inpInfo32Idx] = [ 0x%8x : %5d : %2d ] -     occupancy = 0x%8x %8x  - createPtrList = %1d  -  ERROR TM_INP_INFO_NO_MEMORY_ERROR\n",(uint32_t)((uint64_t)(&node->inp_info_ptr[1])&0xFFFFFFFF),inpInfo32Ptr,inpInfo32Idx,(uint32_t)((inputInfoPtr->occupancy>>32)&0xFFFFFFFF),(uint32_t)(inputInfoPtr->occupancy&0xFFFFFFFF),createPtrList);
                            return TM_INP_INFO_NO_MEMORY_ERROR;  /* Memory complete error */
                        }
                        node->inp_info_ptr[1] = inpInfo32Ptr;
                    }
                    else
                        return TM_SCHED_NO_ERROR;           /* No segment allocated  - Not an error! */
                }
                *segPtr = &inputInfoPtr->inp_info_ptr[(inpInfo32Ptr<<5)+inpInfo32Idx];
                /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "getInputInfoSegPtr : Node [dnId:type] = [ 0x%6x 0x%2x ]  -  [type:inpIdx] = [ 0x%2x : %3d ]  [*segPtr : *segType : *segIdx] = [ %4d : %1d : %3d ]  -  **segPtr = %d  -  inpInfo32Ptr = %d inpInfo32Idx = %d\n",node->db_nodeId,node->type,type,inpIdx,*segPtr,*segType,*segIdx,**segPtr,inpInfo32Ptr,inpInfo32Idx); */
                /* Specify which one of the 32-entry of inputInfoPtr table contains the segPtr of interest and log current state prior to potential modification */
                extra_ptr_state->inp_info_ptr_idx = (inpInfo32Ptr << 5) + inpInfo32Idx;
                extra_ptr_state->inp_info_ptr     = **segPtr;
                extra_ptr_state->occupancy        = inputInfoPtr->occupancy;
            }
            break;
        default:
            return TM_SCHED_TYPE_ERROR;
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_sched_log_id, "getInputInfoSegPtr : Node [dnId:type] = [ 0x%6x 0x%2x ]  -  [type:inpIdx] = [ 0x%2x : %3d ]  [*segPtr : *segType : *segIdx] = [ %4d : %1d : %3d ]  -  End  \n",node->db_nodeId,node->type,type,inpIdx,*segPtr,*segType,*segIdx); */
    return TM_SCHED_NO_ERROR;
}

int get_dwrr_group_index(tm_sched *node, int inp_idx_hw)
{
    uint8_t type     = node->type & TYPE_MASK;
    int     dwrr_idx = NO_DWRR;
    int     start_inp_idx_hw;
    int     stop_inp_idx_hw;

    /* Define stop HW input index of DWRR0 group */
    stop_inp_idx_hw  = (type == REGULAR_NODE) ? node->group_cfg.sp1_offset : ((type==REDUCED_NODE) ? sched_dwrrNbInputs[type] : node->group_cfg.dwrr1_offset);

    if (inp_idx_hw < stop_inp_idx_hw)
    {
        start_inp_idx_hw = (type == REGULAR_NODE) ? node->group_cfg.dwrr0_offset : ((type==REDUCED_NODE) ? 0 : 16);
        if (inp_idx_hw >= start_inp_idx_hw)
            dwrr_idx =  0;
    }
    else
    {
        start_inp_idx_hw = (type == REGULAR_NODE) ? node->group_cfg.dwrr1_offset : stop_inp_idx_hw;
        if (inp_idx_hw >= start_inp_idx_hw)
            dwrr_idx =  1;
    }

    return dwrr_idx;
}
