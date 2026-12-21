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

#ifndef TM_SCHEDULER_MEMORY_MGMT_H
#define TM_SCHEDULER_MEMORY_MGMT_H

#include "drv_tm_typedef.h"

#define NB_NODE_TYPE                    4                               /* 4 types: reduced, regular, wide and ultra-wide */
#define NB_SCHED_SEG_TYPE               (NB_NODE_TYPE+2)                /* A 1-CntxUnit segment [0], 4 segments [1:4] whose length corresponds to the 4 scheduler node types and a last one [5] corresponding to the largest available segment */
#define ONEUNIT_SEG_IDX                 0
#define LARGEST_SEG_IDX                 (NB_SCHED_SEG_TYPE-1)
#define node2SegType(nType)             ((nType)+1)

#define NODE_ID_UNASSIGNED              0xFFFF

#define BITMAP_OCCUP_NB_BIT_LOG2        5
#define BITMAP_OCCUP_NB_BIT             (1<<BITMAP_OCCUP_NB_BIT_LOG2)
#define BITMAP_OCCUP_MASK               ((1<<BITMAP_OCCUP_NB_BIT_LOG2)-1)

/*****************************************************************************************************************************/
/* Structure to represent the Scheduler Memory state                                                                         */
/* Used by the Scheduler memory management functions                                                                         */
/*                                                                                                                           */
/* All pointers/Ids and size are in CntxUnit (16bytes) and relative to HW base address stored in the port hw_info structure. */
/* Scheduler contexts are of difference size depending on scheduler type but always a integer multiple CntxUnit.             */
/*****************************************************************************************************************************/
typedef struct tm_tree_schedulerMem_status
{
    uint16_t           availUnitId[NB_SCHED_SEG_TYPE];         /* First NodeId candidate for each node segment type                             */
    uint16_t           availLength[NB_SCHED_SEG_TYPE];         /* Length of candidate NodeId for eacht node segment type [CntxUnit]             */
    tm_occupancy_state id_occupancy_state;                     /* Scheduler memory CnxtUnit occupancy                                           */
} tm_tree_schedulerMem_status;

extern uint8_t nodeSize[NB_NODE_TYPE];

void     initSchedulerMemory    (tm_tree_schedulerMem_status *schMemStatus, uint32_t *unitIdOccup);
void     resetSchedulerMemory   (tm_tree_schedulerMem_status *schMemStatus, uint32_t size);
void     markSchedulerMemory    (tm_tree_schedulerMem_status *schMemStatus, int startId, int length, int mark, tm_object_list *objet_list);
uint16_t create_scheduler_nodeId(tm_tree_schedulerMem_status *schMemStatus, uint8_t type, int mark, tm_object_list *object_list);
void     remove_scheduler_nodeId(tm_tree_schedulerMem_status *schMemStatus, uint8_t type, uint16_t nodeId , int mark, tm_object_list *object_list);
#endif
