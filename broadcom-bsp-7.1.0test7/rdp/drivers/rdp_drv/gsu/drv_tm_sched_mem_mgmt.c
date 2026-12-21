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
#include "drv_tm_common.h"
#include "drv_tm_sched_mem_mgmt.h"
#include "drv_tm_util.h"
#include "rdp_drv_gsu.h"

/* #define DRV_TM_SCHED_MEM_DBG */

#define GSU_ONEUNIT_NODE_SIZE               (1)                                                         /* [CntxUnit] */
#define GSU_REDUCED_NODE_SIZE               (sizeof(gsu_context_reduced_t)/GSU_SCHED_CONTEXT_UNIT_SIZE) /* [CntxUnit] */
#define GSU_REGULAR_NODE_SIZE               (sizeof(gsu_context_regular_t)/GSU_SCHED_CONTEXT_UNIT_SIZE) /* [CntxUnit] */
#define GSU_WIDE_NODE_SIZE                  (sizeof(gsu_context_wide_t)/GSU_SCHED_CONTEXT_UNIT_SIZE)    /* [CntxUnit] */
#define GSU_ULTRA_WIDE_NODE_SIZE            (sizeof(gsu_context_ultra_wide_t)/GSU_SCHED_CONTEXT_UNIT_SIZE) /* [CntxUnit] */

uint8_t  sched_segment_size[NB_SCHED_SEG_TYPE] = {GSU_ONEUNIT_NODE_SIZE, GSU_REDUCED_NODE_SIZE, GSU_REGULAR_NODE_SIZE, GSU_WIDE_NODE_SIZE, GSU_ULTRA_WIDE_NODE_SIZE, GSU_ONEUNIT_NODE_SIZE};
uint8_t  nodeSize[NB_NODE_TYPE]                = {GSU_REDUCED_NODE_SIZE, GSU_REGULAR_NODE_SIZE, GSU_WIDE_NODE_SIZE, GSU_ULTRA_WIDE_NODE_SIZE};

extern dev_log_id drv_tm_mem_mgmt_log_id;

/********************************************************************************************************************/
/* Initialize and reset schMemStatus structure                                                                      */
/* size        : Size in [byte] of the reserved HW Scheduler memory space                                           */
/*             : The memory size is floored to a integer number of CntxUnit (=1<<GSU_SCHED_CONTEXT_UNIT_LOG2) bytes */
/*             : and stored in [CntxUnit] in <size> fields of tm_tree_schedulerMem_status structure.                */
/*             : A scheduler context size is a integer number of CntxUnit dependent on its node type.               */
/* unitIdOccup : Pointer to occupancy bitmap - 1 bit per CntxUnit                                                   */
/********************************************************************************************************************/
void initSchedulerMemory(tm_tree_schedulerMem_status *schMemStatus, uint32_t *unitIdOccup)
{
    /* Initialize schMemStatus and unitIdOccup bitmap pointers */
    memset(schMemStatus, 0, sizeof(tm_tree_schedulerMem_status));
    schMemStatus->id_occupancy_state.occupancy = unitIdOccup;

    /*  BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "resetSchedulerMemory: memSize = %5d [CntxUnit ] = %5d bytes\n",schMemStatus->id_occupancy_state.size,(uint32_t)schMemStatus->id_occupancy_state.size<<GSU_SCHED_CONTEXT_UNIT_LOG2); */
}

void resetSchedulerMemory(tm_tree_schedulerMem_status *schMemStatus, uint32_t size)
{
    int i;

    /* Convert size in [CnxtUnit] */
    size >>= GSU_SCHED_CONTEXT_UNIT_LOG2;

    /* Reset schMemStatus and unitIdOccup bitmap */
    schMemStatus->id_occupancy_state.size               = size;
    schMemStatus->id_occupancy_state.first_free_idx     = 0;
    schMemStatus->id_occupancy_state.first_all_free_idx = 0;
    memset(schMemStatus->id_occupancy_state.occupancy, 0, ((size + 31) >> 5) << 2);

    for (i=0;i<NB_SCHED_SEG_TYPE;i++)
    {
        schMemStatus->availUnitId[i] = 0;
        schMemStatus->availLength[i] = size;
    }
}

void markSchedulerMemory(tm_tree_schedulerMem_status *schMemStatus, int startId, int length, int mark, tm_object_list *object_list)
{
    /******************************************************************************/
    /* IMPORTANT: mark : only 2 values! - 0 (release memory) or 1 (assign memory) */
    /******************************************************************************/
    tm_occupancy_state *id_occupancy_state = &schMemStatus->id_occupancy_state;
    uint16_t            *availUnitId       =  schMemStatus->availUnitId;
    uint16_t            *availLength       =  schMemStatus->availLength;
    int                  endUnitId         = id_occupancy_state->size;
    int                  firstUnitId;
    int                  freeUnitId;
    int                  nodeLength;
    int                  typeToFind  = 0;
    int                  i;

#ifdef DRV_TM_SCHED_MEM_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "markSchedulerMemory           : Segment[id:length] = [ %4d : %2d ]  -  mark = %1d (0-clear,1-set)\n",startId,length,mark);
#endif

    /* Update memory status variables */
    update_occupancy(id_occupancy_state, startId, length, mark, object_list, TM_INTERNAL_OBJECT_SCHEDULER_MEM_STATUS);

    for (i=0;i<(NB_SCHED_SEG_TYPE-1);i++)
    {
        if ( ((mark==0) && ( (((availUnitId[i]+availLength[i]) <  startId       ) && (availLength[i] <= MAX(sched_segment_size[i],length))) ||
                             (((startId       +length        ) <  availUnitId[i]) && (availLength[i] <  length                ))
                           )
             ) ||
             ((mark==1) && ( (((availUnitId[i]+availLength[i]) <= startId       ) && (availLength[i] <= sched_segment_size[i]))
                           )
             )
           )
        {
        }
        else
        {
            availUnitId[i] = NODE_ID_UNASSIGNED;
            availLength[i] = NODE_ID_UNASSIGNED;
            typeToFind    |= (1<<i);
        }
    }

    firstUnitId = id_occupancy_state->first_free_idx;
    freeUnitId  = id_occupancy_state->first_all_free_idx;
    nodeLength  = endUnitId-freeUnitId;

    if ((mark==0) || !(((availUnitId[LARGEST_SEG_IDX]+availLength[LARGEST_SEG_IDX]) <= startId) || ((startId+length) <= availUnitId[LARGEST_SEG_IDX])))
    {
        availUnitId[LARGEST_SEG_IDX] = NODE_ID_UNASSIGNED;
        availLength[LARGEST_SEG_IDX] = 0;
        typeToFind                  |= (1<<LARGEST_SEG_IDX);
    }
    if (nodeLength>=MAX(sched_segment_size[LARGEST_SEG_IDX],availLength[LARGEST_SEG_IDX]+1))      /* +1: keep lowest ID in case of identical length SegId's ; +0: Select highest ID */
    {
        availUnitId[LARGEST_SEG_IDX] = freeUnitId;
        availLength[LARGEST_SEG_IDX] = nodeLength;
    }
    if (availLength[LARGEST_SEG_IDX] >= (freeUnitId-firstUnitId))
        typeToFind &= ~(1<<LARGEST_SEG_IDX);

    /* Update the available reusable NodeId */
    if (typeToFind)
        update_free_segment_pointers(id_occupancy_state, availUnitId, availLength, sched_segment_size, NB_SCHED_SEG_TYPE, NULL);
}

uint16_t create_scheduler_nodeId(tm_tree_schedulerMem_status *schMemStatus, uint8_t type, int mark, tm_object_list *object_list)
{
    /************************************************************************************************************************************/
    /* Look for the best memory allocation in schedulerMemory for a new scheduler node of type <type>.                                  */
    /* Output : NodeId to assign to this new scheduler. NodeId is directly linked to the pointer to the scheduler context in the memory */
    /*    ptr = NodeId*GSU_SCHED_CONTEXT_UNIT_SIZE                                                                                      */
    /* IMPORTANT: NodeId is reserved only if mark==1. If mark==0, no reservation is made such that another call to this function could  */
    /*            reuse/overwrite the same memory location.                                                                             */
    /************************************************************************************************************************************/

    uint16_t   *availUnitId = schMemStatus->availUnitId;
    uint16_t   *availLength = schMemStatus->availLength;
    uint16_t    nodeId;
    int         nodeLength  = nodeSize[type & TYPE_MASK];
    int         segLength;
    int         i;

    /* Convert Node type to Segment type */
    i         = node2SegType(type & TYPE_MASK);
    segLength = availLength[i];

#if 0
    /***********************************************************************************************************************************************************************/
    /* mode: 0: from availUnitId[type] always                                                                                                                              */
    /*       1: from availUnitId[type] if length matches, otherwise from availUnitId[LARGEST_SEG_IDX]                                                                      */
    /*       2: from availUnitId[type] if length matches, otherwise from progressively larger availUnitId as long as remaining hole >= sched_segment_size[1] (= usable ID) */
    /*       ==> mode 0 generates too much isolated unusable 1-UnitSize segmentId                                                                                          */
    /*       ==> mode 1 reduces simultaneously the length all available segmentId's ending to many segments with length < sched_segment_size[4]                            */
    /*       ==> mode 2 is the best implemetation. When reusing an available segment, it reuseit (nearly) completely before taking the next one.                           */ 
    /***********************************************************************************************************************************************************************/

    int mode = 2;
    if (mode==0)
        nodeId = availUnitId[type & TYPE_MASK];
    else if (mode==1)
    {
        if (segLength == nodeLength)
            nodeId = availUnitId[type & TYPE_MASK];
        else
        {
            segLength = availLength[LARGEST_SEG_IDX];
            nodeId    = (segLength >= nodeLength) ? availUnitId[LARGEST_SEG_IDX] : NODE_ID_UNASSIGNED;
            i         = LARGEST_SEG_IDX;
        }
    }
    else
#endif
    {
        if (segLength != nodeLength)
        {
            while ((i<LARGEST_SEG_IDX) && ((availUnitId[i]==NODE_ID_UNASSIGNED) || ((availLength[i]-nodeLength) < sched_segment_size[1])))
                i++;
        }
        segLength = availLength[i];
        nodeId    = (segLength >= nodeLength) ? availUnitId[i] : NODE_ID_UNASSIGNED;
    }

    if (nodeId != NODE_ID_UNASSIGNED)
    {
        /* Flag the corresponding memory if requested */
        if (mark)
            markSchedulerMemory(schMemStatus, nodeId, nodeLength, 1, object_list);

#ifdef DRV_TM_SCHED_MEM_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "create_scheduler_nodeId       : Node [idx:dbnId:nId:type] = [       : 0x     : %4d : 0x%2x ]  mark %1d  -  cntxtLength = %2d [unitSize]  -  Selected  Seg[type:length] = [ %1d : %4d ]\n",nodeId,type,mark,nodeLength,i,segLength);
#endif
    }
#ifdef DRV_TM_SCHED_MEM_DBG
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_mem_mgmt_log_id, "create_scheduler_nodeId       : Node [idx:dbnId:nId:type] = [       : 0x     :      : 0x%2x ]  mark %1d  -  cntxtLength = %2d [unitSize]  -  Available Seg[type:length] = [ %1d : %4d ]  -  ALARM : No memory available\n",type,mark,nodeLength,i,segLength);
#endif

    return nodeId;
}

void remove_scheduler_nodeId(tm_tree_schedulerMem_status *schMemStatus, uint8_t type, uint16_t nodeId , int mark, tm_object_list *object_list)
{
    /************************************************************************************/
    /* Remove the scheduler context by adding its memory space back to available memory */
    /************************************************************************************/

    /* Flag the corresponding memory if requested */
    if (mark)
        markSchedulerMemory(schMemStatus, nodeId, nodeSize[type & TYPE_MASK], 0, object_list);

#ifdef DRV_TM_SCHED_MEM_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_mem_mgmt_log_id, "remove_scheduler_nodeId       : Node [idx:dbnId:nId:type] = [       : 0x     : %4d : 0x%2x ]  mark %1d  -  cntxtLength = %2d [unitSize]\n",nodeId,type,mark,nodeSize[type & TYPE_MASK]);
#endif
}

