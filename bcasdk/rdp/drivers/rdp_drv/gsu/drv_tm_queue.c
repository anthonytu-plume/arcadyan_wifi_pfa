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
#include "drv_tm_util.h"
#include "drv_tm_queue.h"

uint8_t queue_segment_size[NB_QUEUE_SEG_TYPE] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 1};

extern dev_log_id drv_tm_queue_log_id;

uint16_t get_free_segment_ptr(tm_queue_list *queueList, int qm_id, int length)
{
    tm_occupancy_state *occupancy_state      = &queueList->occupancy_state[qm_id];
    uint16_t           *free_segment_ptr     = &queueList->free_segment_ptr[qm_id][0];
    uint16_t           *largest_free_segment = &queueList->largest_free_segment[qm_id][0];
    uint32_t           *occupancy            = occupancy_state->occupancy;
    /* uint16_t            qm_start_idx         = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[QM_DS]; */
    int                 start_idx            = occupancy_state->first_free_idx;
    int                 stop_idx             = occupancy_state->first_all_free_idx;
    int                 segment_length       = occupancy_state->size + 1;
    int                 current_length;
    uint16_t            segment_ptr          = NO_DATA;

    if (length > 0)
    {
        if (length < NB_QUEUE_SEG_TYPE)
        {
            segment_ptr    = free_segment_ptr[length - 1];
            segment_length = length;
        }
        else if (length <= largest_free_segment[0])
        {
            while (start_idx < stop_idx)
            {
                /* Look for the first free memory segment */
                current_length = tm_find_first_segment(occupancy, &start_idx, stop_idx, 0);
                if (current_length <= 0)
                    break;

                if ((current_length >= length) && (current_length < segment_length))
                {
                    segment_ptr    = start_idx;
                    segment_length = current_length;
                }

                start_idx += current_length;
                if ((segment_length == length) || ((stop_idx - start_idx) < (length + 2)))
                    break;
            }
        }
        else if (length <= largest_free_segment[1])
        {
            segment_ptr    = occupancy_state->first_all_free_idx;
            segment_length = occupancy_state->size - segment_ptr;
        }
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_queue_log_id, "get_free_segment_ptr          : QueueData segment[start:stop|length] = [ %5d %5d | %3d ] - Request length = %3d\n",
        qm_start_idx + segment_ptr, qm_start_idx + segment_ptr + segment_length - 1, segment_length, length); */

    return segment_ptr;
}

uint16_t findQueueIdx(tm_queue_list *queueList, uint32_t db_queueId, int *qm_id, uint16_t *freeIdx)
{
    /* ***********************************************************************************************************/
    /* Return the queue index <queueIdx> in the <queueList> corresponding to the database queue ID <db_queueId>. */
    /* If the queue is not present in the list, return value is NO_DATA.                                         */
    /* Concurently, it looks for the first free location in <queueList> and assigns its index to <freeIdx>.      */
    /* If the <queueList> is full, it assigns NO_DATA to <freeIdx>.                                              */
    /* The function is used to find an already created queue and to create a new one.                            */
    /* ***********************************************************************************************************/
    tm_queue *queue    = queueList->queueData;
    uint16_t *nbQueue  = queueList->nbQueue;
    uint16_t *nbQM     = queueList->nbQueueInt;
    int       nbQueues;
    int       nbEntry;
    int       startIdx;
    int       stopIdx;
    uint16_t  queueIdx = NO_DATA;
    int       found    = 0;
    int       i;

    *freeIdx = NO_DATA;

    /* Define the queueList section where to run the function */
    startIdx = 0;
    stopIdx  = nbQM[0] + nbQM[1];
    nbQueues = nbQueue[0] + nbQueue[1];
    if (*qm_id == QM_DS)
    {
        stopIdx  = nbQM[0];
        nbQueues = nbQueue[0];
    }
    else if (*qm_id == QM_US)
    {
        startIdx = nbQM[0];
        nbQueues = nbQueue[1];
    }

    i = startIdx;
    nbEntry = 0;
    while ((found!=0x3) && (i < stopIdx))
    {
        if (queue[i].db_queueId == NO_DATA)
        {
            if ((found&0x1) == 0)
                *freeIdx = i;
            found |= 0x1;
        }
        else
        {
            if (queue[i].db_queueId == db_queueId)
            {
                queueIdx = i;
                found |= 0x2;
            }
            nbEntry++;
            if (nbEntry == nbQueues)
                found |= 0x2;           /* <db_queueId> is perhaps not found but all available queues have been scanned. ==> No need to continue searching for that queue */
        }
        i++;
    }

    if (queueIdx != NO_DATA)
        *qm_id = (queueIdx<nbQM[0]) ? QM_DS : QM_US;
    else if (*freeIdx != NO_DATA)
        *qm_id = (*freeIdx<nbQM[0]) ? QM_DS : QM_US;

    return queueIdx;
}

void saveQueueData(tm_queue_list *queueList, uint16_t queueIdx, tm_queue *queue)
{
    if (queue && (queueIdx != NO_DATA))
    {
        tm_queue *tgtQueue = &queueList->queueData[queueIdx];       /* Location in the internal data structure where to save the queue */

        if (tgtQueue != queue)
        {
            int qm_id = get_qm_id(queueList,queueIdx);

            /* Copy queue data and update queueList status */
            if      ((tgtQueue->db_queueId == NO_DATA) && (queue->db_queueId != NO_DATA))
                queueList->nbQueue[qm_id]++;
            else if ((tgtQueue->db_queueId != NO_DATA) && (queue->db_queueId == NO_DATA))
                queueList->nbQueue[qm_id]--;

            memcpy(tgtQueue,queue,sizeof(tm_queue));

            /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_queue_log_id, "saveQueueData                 : Queue[idx:dbqId:qmId]     = [ %5d : 0x%6x : %4d ]  -  nbQueue[qm0:qm1] = [ %4d : %4d ]\n",queueIdx,tgtQueue->db_queueId,qm_id,queueList->nbQueue[0],queueList->nbQueue[1]);*/
        }
    }
}

int create_queue_data(tm_queue_list *queueList, uint32_t db_queueId, int qm_id, uint16_t queue_set_cfg, uint8_t state, uint16_t *queueIdx, tm_queue *queue, uint16_t *local_qm_q_idx, tm_object_list *object_list)
{
    tm_queue           *queueData        =  queueList->queueData;
    uint16_t            qm_start_idx     = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[QM_DS];
    uint16_t            rel_idx          = (queue_set_cfg >> 8) & 0xFF;
    int                 queue_set_length = (queue_set_cfg     ) & 0xFF;
    uint16_t            usedIdx;

    /* Check queue does not already exist and get index where to store it in the queueData table */
    usedIdx = findQueueIdx(queueList,db_queueId,&qm_id,queueIdx);
    /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_queue_log_id, "create_queue_data             : Queue[idx:dqId     ]    = [       0x%7x           ] - [usedIdx:queueIdx] = [ %5d : %5d ]  -  qm_id = %1d\n",db_queueId,usedIdx,*queueIdx,qm_id);*/

    /* Sanity check - Verify that queue does not yet exist */
    if (usedIdx != NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_queue_log_id, "create_queue_data             : Queue[idx:dqId     ]    = [       0x%7x           ] - Queue already exists! [idx:dbqId] = [ %4d : 0x%6x ]  -  ALARM\n",db_queueId,usedIdx,queueData[usedIdx].db_queueId);
        return TM_QUEUE_ID_ASSIGNED_ERROR;
    }

    /* Queue set length validation */
    if ((queue_set_length < 1) || (queue_set_length > NB_QUEUE_ID_EXT))
          return TM_QUEUE_QUEUE_SET_ERROR;

    if (*local_qm_q_idx == NO_DATA)
    {
        *queueIdx = get_free_segment_ptr(queueList, qm_id, queue_set_length);

        if (*queueIdx != NO_DATA)
            *queueIdx += qm_start_idx;    /* Add offset idx dependent on QM */
    }
    else
        *queueIdx = tm_queue_local_qm_q_idx_to_idx(queueList, *local_qm_q_idx, qm_id);

    if (*queueIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_queue_log_id, "create_queue_data             : Queue[idx:dqId     ]    = [       0x%7x           ] - No place anymore in queue memory  -  ALARM\n",db_queueId);
        return TM_QUEUE_NO_MEMORY_ERROR;
    }

    /* <*queueIdx> is, for the moment, the index of the queue set base index. */
    *local_qm_q_idx = (*queueIdx - qm_start_idx);

    /* But <*queueIdx> must return the effective internal index of the queue itself. ==> So add the relative index */
    *queueIdx += rel_idx;

    /* Create the queue entry - Reset it and make default assignment */
    if (queue==NULL)
    {
        queue = &queueData[*queueIdx];
        queueList->nbQueue[get_qm_id(queueList,*queueIdx)]++;
    }
    memset(queue,0,sizeof(tm_queue));
    queue->state         = state;
    queue->queue_set_cfg = queue_set_cfg;
    queue->db_queueId    = db_queueId;
    queue->next_nodeIdx  = NO_DATA;
    queue->next_nodeId   = NO_DATA;

#ifdef DRV_TM_QUEUE_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_queue_log_id, "create_queue_data             : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%2x      ] - [qm_id:local_qm_q_idx:queue_set_cfg] = [ %1d : 0x%4x : 0x%4x ]\n",*queueIdx,db_queueId,queue_set_cfg,qm_id,*local_qm_q_idx,queue_set_cfg);
#endif

    return TM_QUEUE_NO_ERROR;
}

#ifdef ONU
int tm_queue_getParentNodeIdx(uint32_t parent_db_node_id, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect)
#else
int tm_queue_getParentNodeIdx(const bcmolt_rdp_tm_queue_key_ext *rdp_queue_key_ext, const bcmolt_rdp_tm_queue_cfg_data *rdp_queue_cfg, tm_sched_list *schedulerList, uint16_t *nodeIdx, uint8_t *outputConnect)
#endif
{
    uint32_t parent_db_nodeId;
    uint8_t  output_port[2] = {CIR_OUTPUT,EIR_OUTPUT};
    uint16_t free_idx;
    int      error_code     = TM_QUEUE_NO_ERROR;
    int      i;

    /* Parent scheduler validation */
#ifndef ONU
    const    bcmolt_rdp_tm_queue_key *rdp_queue_key = rdp_queue_key_ext->key;
    uint32_t db_nodeId[2];
    db_nodeId[0] = (rdp_queue_key->tm_sched_node_id     == BCMOLT_RDP_TM_QUEUE_CFG_DATA_EIR_TM_SCHED_NODE_ID_DEFAULT) ?
                   NO_DATA : TM_SCHED_GET_DB_NODE_ID(rdp_queue_key_ext->node_id_ext, rdp_queue_key->tm_sched_node_id    , rdp_queue_key->tm_sched_subnode_id);
    db_nodeId[1] = (rdp_queue_cfg->eir_tm_sched_node_id == BCMOLT_RDP_TM_QUEUE_CFG_DATA_EIR_TM_SCHED_NODE_ID_DEFAULT) ?
                   NO_DATA : TM_SCHED_GET_DB_NODE_ID(rdp_queue_key_ext->node_id_ext, rdp_queue_cfg->eir_tm_sched_node_id, rdp_queue_cfg->eir_tm_sched_subnode_id);
#else
    uint32_t db_nodeId[2] = {parent_db_node_id,NO_DATA};
#endif

    /* Default assignements */
    parent_db_nodeId = NO_DATA;
    *nodeIdx         = NO_DATA;
    *outputConnect   = 0x0;

#ifdef DRV_TM_QUEUE_DBG
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_queue_log_id, "tm_queue_getParentNodeIdx     : dnId = [ 0x%6x 0x%6x ]\n",db_nodeId[0],db_nodeId[1]); */
#endif

    if (((db_nodeId[0] == NO_DATA) && (db_nodeId[1] == NO_DATA)) ||                                     /* No CIR/EIR connection ==> Prevent creation of a floating queue */
        ((db_nodeId[0] != NO_DATA) && (db_nodeId[1] != NO_DATA) && (db_nodeId[0] != db_nodeId[1]))      /* If CIR and EIR are both connected. It must be the same node    */
       )
        return TM_QUEUE_PARENT_ERROR;

    /* Look for child scheduler */
    for (i = 0; i < 2; i++)
    {
        if (db_nodeId[i] != NO_DATA)
        {
            *outputConnect  |= output_port[i];
            parent_db_nodeId = db_nodeId[i];
        }
    }
    *nodeIdx = findSchedulerNodeIdx(schedulerList,parent_db_nodeId,MAX_UINT32,0,&free_idx);
    if (*nodeIdx == NO_DATA)
        error_code = TM_QUEUE_PARENT_ERROR;

#ifdef DRV_TM_QUEUE_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_queue_log_id, "tm_queue_getParentNodeIdx     : dnId = [ 0x%6x 0x%6x ] - nodeIdx = %5d outputConnect = 0x%2x - error_code = %d\n",db_nodeId[0],db_nodeId[1],*nodeIdx,*outputConnect,error_code);
#endif
    return error_code;
}

uint8_t tm_queue_get_wred_aqm_cfg(tm_queue_config *queue_cfg, int l4s)
{
    tm_queue_aqm_type rdp_aqm_type = queue_cfg->rdp_aqm_type;
    rdd_aqm_type      aqm_type     = AQM_TYPE_NONE;
    uint8_t           aqm_enabled;
    uint8_t           wred_aqm_cfg;

    aqm_enabled = (rdp_aqm_type != TM_QUEUE_AQM_TYPE_NONE) && (rdp_aqm_type != TM_QUEUE_AQM_TYPE_WRED);

    if (rdp_aqm_type == TM_QUEUE_AQM_TYPE_PI2)
        aqm_type = AQM_TYPE_PI2;
    else if (rdp_aqm_type == TM_QUEUE_AQM_TYPE_PI2_CLASSIC)
        aqm_type = AQM_TYPE_PI2_CLASSIC;
    else if (rdp_aqm_type == TM_QUEUE_AQM_TYPE_L4S)
#ifdef ONU
        aqm_type = AQM_TYPE_L4S;
#else
        aqm_type = l4s ? AQM_TYPE_L4S : AQM_TYPE_PI2_CLASSIC;
#endif

    wred_aqm_cfg =  (((aqm_type & 0x7) << 5) | (aqm_enabled << 4)) + queue_cfg->wred_profile_index;

    return wred_aqm_cfg;
}


