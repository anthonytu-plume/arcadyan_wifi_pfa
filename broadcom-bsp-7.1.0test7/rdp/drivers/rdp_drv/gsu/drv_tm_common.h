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

#ifndef TM_COMMON_H
#define TM_COMMON_H

#include "drv_tm_type_mapping.h"
#include "drv_tm_common_structs_and_defines.h"

/* #define DRV_TM_TREE_DBG */
/* #define DRV_TM_SCHED_DBG */
/* #define DRV_TM_QUEUE_DBG */
/* #define GSU_FREEZE_DBG */

#define GENERIC_SCHEDULER_V2
/* #define GENERIC_SCHEDULER_V2_DBG */

/* #define ROOT_TO_LEAF_ACTIVATION */
#define NODEMASK_HW_APPLY_OPPOSITE_ORDER

#define ABS(a)                          (((a)<0)?-(a):(a))

#define NOP_OUTPUT                      0x0
#define CIR_OUTPUT                      0x1
#define EIR_OUTPUT                      0x2

/* TM Object state bitmap */
#define TM_OBJECT_STATE_CONFIGURE_BIT           0x01
#define TM_OBJECT_STATE_ACTIVE_BIT              0x02
#define TM_OBJECT_STATE_CREATION_MASK           0x0C
#define TM_OBJECT_STATE_EXPLICIT_CREATION_BIT   0x04
#define TM_OBJECT_STATE_IMPLICIT_CREATION_BIT   0x08
#define TM_OBJECT_STATE_WRITTEN_TO_HW_BIT       0x10
#define TM_OBJECT_STATE_GENERIC_TYPE_BIT        0x20
#define TM_OBJECT_STATE_LEVEL_MASK              0xC0
#define TM_OBJECT_STATE_UNKNOWN_LEVEL           0x00
#define TM_OBJECT_STATE_USER_LEVEL              0x40
#define TM_OBJECT_STATE_AGGREGATE_LEVEL         0x80

#ifdef GENERIC_SCHEDULER_V2_DBG
#define LEVEL_UNKNOWN_ID        0
#define LEVEL_USER_ID           1
#define LEVEL_AGGREGATE_ID      2
#define LEVEL_ERROR_ID          3

#define GROUP_NO_SELECTION_ID   0
#define GROUP_STATIC_ID         1
#define GROUP_COMPACT_ID        2
#define GROUP_ERROR_ID          3

extern char *state_level[4];
extern char *group_clabel[4];
#endif

#define NO_ERROR                        0

#define TM_NO_MEMORY_ERROR              1
#define TM_OUT_OF_MEMORY_ERROR          2
#define TM_ENTRY_USED_ERROR             3
#define TM_ENTRY_UNUSED_ERROR           4
#define TM_ID_ASSIGNED_ERROR            5
#define TM_ID_UNASSIGNED_ERROR          6
#define TM_TYPE_ERROR                   7
#define TM_PARENT_ERROR                 8
#define TM_CONNECTION_ERROR             9
#define TM_INPUT_IDX_ERROR              10
#define TM_INPUT_UNAVAILABLE_ERROR      11
#define TM_INPUT_PRIORITY_ERROR         12
#define TM_INPUT_DWRR_FULL_ERROR        13
#define TM_QUEUE_SET_ERROR              14
#define TM_STATE_ERROR                  15
#define TM_COHERENCY_ERROR              16
#define TM_SHAPING_ERROR                17

#define TM_ERROR_CODE_SHIFT             8
#define TM_ERROR_CODE_INPUT_INFO        0x0
#define TM_ERROR_CODE_SCHEDULER         0x1
#define TM_ERROR_CODE_QUEUE             0x2
#define TM_ERROR_CODE_TREE              0x3

/* Input Info Error Codes */
#define TM_INP_INFO_NO_ERROR                    NO_ERROR
#define TM_INP_INFO_NO_MEMORY_ERROR             ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_NO_MEMORY_ERROR)
#define TM_INP_INFO_OUT_OF_MEMORY_ERROR         ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_OUT_OF_MEMORY_ERROR)
#define TM_INP_INFO_ENTRY_USED_ERROR            ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_ENTRY_USED_ERROR)
#define TM_INP_INFO_ENTRY_UNUSED_ERROR          ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_ENTRY_UNUSED_ERROR)
#define TM_INP_INFO_ID_ASSIGNED_ERROR           ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_ID_ASSIGNED_ERROR)
#define TM_INP_INFO_ID_UNASSIGNED_ERROR         ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_ID_UNASSIGNED_ERROR)
#define TM_INP_INFO_TYPE_ERROR                  ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_TYPE_ERROR)
#define TM_INP_INFO_PARENT_ERROR                ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_PARENT_ERROR)
#define TM_INP_INFO_CONNECTION_ERROR            ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_CONNECTION_ERROR)
#define TM_INP_INFO_INPUT_IDX_ERROR             ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_INPUT_IDX_ERROR)
#define TM_INP_INFO_INPUT_UNAVAILABLE_ERROR     ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_INPUT_UNAVAILABLE_ERROR)
#define TM_INP_INFO_INPUT_PRIORITY_ERROR        ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_INPUT_PRIORITY_ERROR)
#define TM_INP_INFO_INPUT_DWRR_FULL_ERROR       ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_INPUT_DWRR_FULL_ERROR)
#define TM_INP_INFO_STATE_ERROR                 ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_STATE_ERROR)
#define TM_INP_INFO_COHERENCY_ERROR             ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_COHERENCY_ERROR)
#define TM_INP_INFO_SHAPING_ERROR               ((TM_ERROR_CODE_INPUT_INFO << TM_ERROR_CODE_SHIFT) | TM_SHAPING_ERROR)

/* Scheduler Error Codes */
#define TM_SCHED_NO_ERROR                       NO_ERROR
#define TM_SCHED_NO_MEMORY_ERROR                ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_NO_MEMORY_ERROR)
#define TM_SCHED_OUT_OF_MEMORY_ERROR            ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_OUT_OF_MEMORY_ERROR)
#define TM_SCHED_ENTRY_USED_ERROR               ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_ENTRY_USED_ERROR)
#define TM_SCHED_ENTRY_UNUSED_ERROR             ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_ENTRY_UNUSED_ERROR)
#define TM_SCHED_ID_ASSIGNED_ERROR              ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_ID_ASSIGNED_ERROR)
#define TM_SCHED_ID_UNASSIGNED_ERROR            ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_ID_UNASSIGNED_ERROR)
#define TM_SCHED_TYPE_ERROR                     ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_TYPE_ERROR)
#define TM_SCHED_PARENT_ERROR                   ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_PARENT_ERROR)
#define TM_SCHED_CONNECTION_ERROR               ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_CONNECTION_ERROR)
#define TM_SCHED_INPUT_IDX_ERROR                ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_INPUT_IDX_ERROR)
#define TM_SCHED_INPUT_UNAVAILABLE_ERROR        ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_INPUT_UNAVAILABLE_ERROR)
#define TM_SCHED_INPUT_PRIORITY_ERROR           ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_INPUT_PRIORITY_ERROR)
#define TM_SCHED_INPUT_DWRR_FULL_ERROR          ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_INPUT_DWRR_FULL_ERROR)
#define TM_SCHED_STATE_ERROR                    ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_STATE_ERROR)
#define TM_SCHED_COHERENCY_ERROR                ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_COHERENCY_ERROR)
#define TM_SCHED_SHAPING_ERROR                  ((TM_ERROR_CODE_SCHEDULER  << TM_ERROR_CODE_SHIFT) | TM_SHAPING_ERROR)

/* Queue Error Codes */
#define TM_QUEUE_NO_ERROR                       NO_ERROR
#define TM_QUEUE_NO_MEMORY_ERROR                ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_NO_MEMORY_ERROR)
#define TM_QUEUE_OUT_OF_MEMORY_ERROR            ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_OUT_OF_MEMORY_ERROR)
#define TM_QUEUE_ENTRY_USED_ERROR               ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_ENTRY_USED_ERROR)
#define TM_QUEUE_ENTRY_UNUSED_ERROR             ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_ENTRY_UNUSED_ERROR)
#define TM_QUEUE_ID_ASSIGNED_ERROR              ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_ID_ASSIGNED_ERROR)
#define TM_QUEUE_ID_UNASSIGNED_ERROR            ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_ID_UNASSIGNED_ERROR)
#define TM_QUEUE_TYPE_ERROR                     ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_TYPE_ERROR)
#define TM_QUEUE_PARENT_ERROR                   ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_PARENT_ERROR)
#define TM_QUEUE_CONNECTION_ERROR               ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_CONNECTION_ERROR)
#define TM_QUEUE_INPUT_IDX_ERROR                ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_INPUT_IDX_ERROR)
#define TM_QUEUE_INPUT_UNAVAILABLE_ERROR        ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_INPUT_UNAVAILABLE_ERROR)
#define TM_QUEUE_INPUT_PRIORITY_ERROR           ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_INPUT_PRIORITY_ERROR)
#define TM_QUEUE_INPUT_DWRR_FULL_ERROR          ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_INPUT_DWRR_FULL_ERROR)
#define TM_QUEUE_QUEUE_SET_ERROR                ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_QUEUE_SET_ERROR)
#define TM_QUEUE_STATE_ERROR                    ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_STATE_ERROR)
#define TM_QUEUE_COHERENCY_ERROR                ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_COHERENCY_ERROR)
#define TM_QUEUE_SHAPING_ERROR                  ((TM_ERROR_CODE_QUEUE      << TM_ERROR_CODE_SHIFT) | TM_SHAPING_ERROR)

/* Tree Error Codes */
#define TM_TREE_NO_ERROR                        NO_ERROR
#define TM_TREE_NO_MEMORY_ERROR                 ((TM_ERROR_CODE_TREE       << TM_ERROR_CODE_SHIFT) | TM_NO_MEMORY_ERROR)
#define TM_TREE_COHERENCY_ERROR                 ((TM_ERROR_CODE_TREE       << TM_ERROR_CODE_SHIFT) | TM_COHERENCY_ERROR)

/* Node mask vector bits */
#define BIT_ID_NODE_MASK        0
#define BIT_ID_RL_NODE_MASK     1
#define BIT_ID_PFC_NODE_MASK    2

#define TM_RL_UPDATE_PER_SECOND         10000
#define TM_RL_RANGE_MAX_LOG2            15
#define TM_RL_RANGE_MAX                 ((uint32_t)1<<TM_RL_RANGE_MAX_LOG2)
#define TM_RL_RANGE_MARGIN              0               /* RL counter used range (TM_RL_RANGE_MAX>>TM_RL_RANGE_MARGIN) target for tm_rate_limit_cfg configuration choice */
#define TM_RL_SHIFT_MAX                 11
#define TM_RL_PCK_SIZE_MAX              10000           /* [Byte] */

/* Scheduler DWRR group priority macro's */
#define RDP_TM_SCHED_PRIORITY_NO_CONNECT        ((tm_priority)0x80)     /* (int8_t)-128 */
#ifndef ONU
#define RDP_TM_SCHED_PRIORITY_SP0_BASE          0
#define RDP_TM_SCHED_PRIORITY_DWRR0             8
#define RDP_TM_SCHED_PRIORITY_SP1_BASE          9
#define RDP_TM_SCHED_PRIORITY_DWRR1             17
#else
#define RDP_TM_SCHED_PRIORITY_SP0_BASE          0
#define RDP_TM_SCHED_PRIORITY_DWRR0             32
#define RDP_TM_SCHED_PRIORITY_SP1_BASE          33
#define RDP_TM_SCHED_PRIORITY_DWRR1             65
#endif

#define TM_SCHED_PARAMS_WEIGHT_LOWEST_PRIO      (tm_weight)0U
#define TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO     (tm_weight)65535U

#define TM_SCHED_GET_DB_NODE_ID(node_id_ext, node_id, subnode_id)       ((((uint32_t)(node_id_ext) & DB_SCHEDULER_NODE_ID_EXT_MASK) << DB_SCHEDULER_NODE_ID_EXT_OFFSET) | /* Private node_id extension (8-bits) */ \
                                                                         (((uint32_t)(node_id    ) & DB_SCHEDULER_NODE_ID_MASK    ) << DB_SCHEDULER_NODE_ID_OFFSET    ) | /* BAL node_id    (12-bits)           */ \
                                                                         (((uint32_t)(subnode_id ) & DB_SCHEDULER_SUBNODE_ID_MASK )                                   ))  /* BAL subnode_id ( 4-bits)           */
#define TM_SCHED_GET_SUBNODE_ID(db_nodeId)                              ((uint8_t )(((uint32_t)(db_nodeId) >> DB_SCHEDULER_SUBNODE_ID_OFFSET ) & DB_SCHEDULER_SUBNODE_ID_MASK ))
#define TM_SCHED_GET_NODE_ID(db_nodeId)                                 ((uint16_t)(((uint32_t)(db_nodeId) >> DB_SCHEDULER_NODE_ID_OFFSET    ) & DB_SCHEDULER_NODE_ID_MASK    ))
#define TM_SCHED_GET_NODE_ID_EXT(db_nodeId)                             ((uint8_t )(((uint32_t)(db_nodeId) >> DB_SCHEDULER_NODE_ID_EXT_OFFSET) & DB_SCHEDULER_NODE_ID_EXT_MASK))
#define TM_QUEUE_GET_PARENT_DB_NODE_ID(db_queueId)                      ((((uint32_t)(db_queueId) >> (DB_SCHEDULER_NODE_ID_EXT_OFFSET + DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET)) & DB_SCHEDULER_NODE_ID_EXT_HIDDEN_MASK) ? \
                                                                         ((uint32_t)(db_queueId) & DB_QUEUE_ID_SCHEDULER_MASK) : ((uint32_t)(db_queueId) & DB_SCHEDULER_NODE_SUBNODE_ID_MASK))
#define TM_QUEUE_SET_PARENT_NODE_ID_EXT(db_queueId,node_id_ext)         (((uint32_t)(node_id_ext) & (DB_SCHEDULER_NODE_ID_EXT_HIDDEN_MASK << DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET)) ? \
                                                                         (((uint32_t)(db_queueId) & ~(DB_SCHEDULER_NODE_ID_EXT_MASK << DB_SCHEDULER_NODE_ID_EXT_OFFSET)) | (((uint32_t)(node_id_ext) & DB_SCHEDULER_NODE_ID_EXT_MASK) << DB_SCHEDULER_NODE_ID_EXT_OFFSET)) : (uint32_t)db_queueId)
#define TM_QUEUE_GET_PARENT_NODE_ID_EXT(db_queueId)                     (((uint32_t)(db_queueId) & (DB_SCHEDULER_NODE_ID_EXT_HIDDEN_MASK << (DB_SCHEDULER_NODE_ID_EXT_OFFSET + DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET))) ? \
                                                                         ((uint8_t)(((uint32_t)(db_queueId) >> DB_SCHEDULER_NODE_ID_EXT_OFFSET) & DB_SCHEDULER_NODE_ID_EXT_MASK)) : 0)
#define TM_QUEUE_GET_PARENT_SUBNODE_ID(db_queueId)                      ((uint8_t )(((uint32_t)(db_queueId) >> DB_SCHEDULER_SUBNODE_ID_OFFSET) & DB_SCHEDULER_SUBNODE_ID_MASK))
#define TM_QUEUE_GET_PARENT_NODE_ID(db_queueId)                         ((uint32_t)(((uint32_t)(db_queueId) >> DB_SCHEDULER_NODE_ID_OFFSET   ) & DB_SCHEDULER_NODE_ID_MASK   ))
#define TM_QUEUE_GET_QUEUE_ID(db_queueId)                               ((uint8_t )(((uint32_t)(db_queueId) >> DB_QUEUE_ID_QUEUE_ID_OFFSET   ) & DB_QUEUE_ID_QUEUE_ID_MASK   ))

#ifndef ONU
#define TM_QUEUE_GET_DB_QUEUE_ID(key_ext,l4s)                           (((uint32_t)((key_ext)->node_id_ext) & (DB_SCHEDULER_NODE_ID_EXT_HIDDEN_MASK << DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET)) ? \
                                                                         (((uint32_t)((l4s) ? 1 : 0) << DB_QUEUE_ID_QUEUE_L4S_BIT)                                                                                                       |   /* L4s info                              */ \
                                                                          (((uint32_t)(key_ext)->key->queue_id & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_QUEUE_ID_QUEUE_ID_OFFSET)                                                              |   /* Queue Index                           */ \
                                                                          (TM_SCHED_GET_DB_NODE_ID((key_ext)->node_id_ext, (key_ext)->key->tm_sched_node_id, (key_ext)->key->tm_sched_subnode_id) & DB_QUEUE_ID_SCHEDULER_MASK))         :   /* Extended Scheduler node_id on 24-bits */ \
                                                                         (((uint32_t)((l4s) ? 1 : 0) << DB_QUEUE_ID_QUEUE_L4S_BIT)                                                                                                       |   /* L4s info                              */ \
                                                                          (((uint32_t)(key_ext)->key->queue_id & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_QUEUE_ID_QUEUE_ID_OFFSET)                                                              |   /* Queue Index                           */ \
                                                                          (((uint32_t)(key_ext)->key->queue_id & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_SCHEDULER_NODE_ID_EXT_OFFSET)                                                          |   /* Queue Index                           */ \
                                                                          (TM_SCHED_GET_DB_NODE_ID((key_ext)->node_id_ext, (key_ext)->key->tm_sched_node_id, (key_ext)->key->tm_sched_subnode_id) & DB_SCHEDULER_NODE_SUBNODE_ID_MASK)))     /* Not-Extended Scheduler node_id        */
#else
#define TM_QUEUE_GET_DB_QUEUE_ID_COMMON_MASK                            (( (uint32_t)1                          << DB_QUEUE_ID_QUEUE_L4S_BIT      )                     |       /* <L4s>             info          */ \
                                                                         (((uint32_t)DB_QUEUE_ID_QUEUE_ID_MASK) << DB_SCHEDULER_NODE_ID_EXT_OFFSET)                     |       /* <queue_cfg_index> info          */ \
                                                                         (((uint32_t)DB_SCHEDULER_NODE_ID_MASK) << DB_SCHEDULER_NODE_ID_OFFSET    ))                            /* <node_id/sched_index> (12-bits) */
#define TM_QUEUE_GET_DB_QUEUE_ID_COMMON(node_id,queue_id,l4s)           (( (uint32_t)((l4s) ? 1 : 0)                         << DB_QUEUE_ID_QUEUE_L4S_BIT      )        |       /* <L4s>             info          */ \
                                                                         (((uint32_t)(queue_id) & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_SCHEDULER_NODE_ID_EXT_OFFSET)        |       /* <queue_cfg_index> info          */ \
                                                                         (((uint32_t)(node_id ) & DB_SCHEDULER_NODE_ID_MASK) << DB_SCHEDULER_NODE_ID_OFFSET    ))               /* <node_id/sched_index> (12-bits) */
#define TM_QUEUE_GET_DB_QUEUE_ID(db_node_id,queue_id,l4s)               (((uint32_t)(db_node_id)             & (DB_SCHEDULER_NODE_ID_EXT_HIDDEN_MASK << (DB_SCHEDULER_NODE_ID_EXT_OFFSET + DB_SCHEDULER_NODE_ID_EXT_HIDDEN_OFFSET))) ? \
                                                                         (((uint32_t)((l4s) ? 1 : 0) << DB_QUEUE_ID_QUEUE_L4S_BIT)                                                                                                       |   /* L4s info                              */ \
                                                                          (((uint32_t)(queue_id) & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_QUEUE_ID_QUEUE_ID_OFFSET)                                                                            |   /* Queue Index                           */ \
                                                                          ((uint32_t)(db_node_id) & DB_QUEUE_ID_SCHEDULER_MASK))                                                                                                         :   /* Extended Scheduler node_id on 24-bits */ \
                                                                         (((uint32_t)((l4s) ? 1 : 0) << DB_QUEUE_ID_QUEUE_L4S_BIT)                                                                                                       |   /* L4s info                              */ \
                                                                          (((uint32_t)(queue_id) & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_QUEUE_ID_QUEUE_ID_OFFSET)                                                                            |   /* Queue Index                           */ \
                                                                          (((uint32_t)(queue_id) & DB_QUEUE_ID_QUEUE_ID_MASK) << DB_SCHEDULER_NODE_ID_EXT_OFFSET)                                                                        |   /* Queue Index                           */ \
                                                                          ((uint32_t)(db_node_id) & DB_SCHEDULER_NODE_SUBNODE_ID_MASK)))                                                                                                     /* Not-Extended Scheduler node_id        */
#endif

#ifndef ONU
/* RDP TM object: key extension */
typedef struct bcmolt_rdp_tm_sched_key_ext
{
    const bcmolt_rdp_tm_sched_key *key;
    uint8_t                        node_id_ext;   /* Private DB node_id extension */
} bcmolt_rdp_tm_sched_key_ext;

typedef struct bcmolt_rdp_tm_queue_key_ext
{
    const bcmolt_rdp_tm_queue_key *key;
    uint8_t                        node_id_ext;   /* Private DB node_id extension */
} bcmolt_rdp_tm_queue_key_ext;
#endif

struct tm_occupancy_state
{
    uint16_t              size;                   /* Bitmap size in [bits]                                                   */
    uint16_t              first_free_idx;         /* First free location                                                     */
    uint16_t              first_all_free_idx;     /* First free location after the last one used                             */
    uint32_t             *occupancy;              /* Bitmap vector - 1 bit per entry ==> Vector size: (size + 31) >> 5       */
};

struct tm_occupancy_segment
{
    uint8_t               nb_word;                /* Number of scheduler memory occupancy words to restore in case of need for revert - (location of recovery is provided by <idx> field of tm_object_desc structure */ 
    uint32_t              occupancy[2];           /* Copy of original scheduler memory occupancy words in case of need for revert (current tree modification failure)                                                */
};

struct tm_mem_byte_segment
{
    uint16_t              offset;                 /* Address offset relative to base address of the memory space of interest corresponding to the backup segment start location */
    uint8_t               length;                 /* Length in byte of the backup segment                                                                                       */
    uint8_t               data[8];                /* Backup segment - (maximum length = 8 bytes)                                                                                */
};

typedef struct tm_destination_info
{
    uint16_t              inp_info_ptr;
    uint16_t              nodeIdx;
    uint16_t              nodeId;
    uint16_t              inp_idx;
} tm_destination_info;

typedef struct tm_connect_info
{
    uint16_t              src_object_idx;       /* b[15]  : Queue (0) or Scheduler (1) object  */
                                                /* b[14]  : CIR (0) or EIR(1) output           */
                                                /* b[13:0]: Local object index                 */
    uint16_t             *src_segPtr;           /* Pointer to the location (in tm_sched structure or tm_tree_inp_info_ptr_tlb table) of input_info pointer value of the start of the segment handled */
    uint8_t               src_segType;          /* type of the segment handled                 */
    tm_destination_info   dest_info[2];         /* [0]: old destination - [1]: new destination */
} tm_connect_info;

typedef struct tm_connect_mod_list
{
    uint8_t               nb;                   /* Number of effective elements in the list */
    tm_connect_info       connect_info[32];
} tm_connect_mod_list;

typedef struct tm_sched_mod_info
{
    tm_sched               src_node;            /* Scheduler node to be modified    - For specific object modifications (Scheduler type change) */
    tm_sched               dst_node;            /* Modified scheduler node          - For specific object modifications (Scheduler type change) */
    uint16_t               src_nodeIdx;
    uint16_t               dst_nodeIdx;
    uint16_t               dwrr_mapping[2][8];  /* DWRR input relative index mapping between regular and ultrawide node for both DWRR groups - rel_inp_idx(ultrawide) = dwrr_mapping[rel_inp_idx(regular)] */
} tm_sched_mod_info;

typedef struct tm_sched_type_change_info
{
    tm_sched_mod_info      sched_mod_info;      /* Info related to scheduler object modifications                                */
    tm_connect_mod_list    connect_mod_list;    /* List of connection modifications - Input Info move and associated connections */
} tm_sched_type_change_info;

/*********************************/
/* Scheduler node list structure */
/*********************************/
typedef struct tm_sched_list
{
    uint16_t              nbNode;                 /* Number of instantiated scheduler nodes in the list - they can be spread anywhere in <schedulerNode> table */
    uint16_t              nbNodeMax;              /* Maximum number of scheduler nodes the list can contain (dimensioning of <schedulerNode> table)            */
    tm_sched             *schedulerNode;          /* Scheduler node table                                                                                      */
} tm_sched_list;

#define NB_QUEUE_ID             128
#define NB_QUEUE_ID_EXT         (NB_QUEUE_ID + 1)
#define NB_BYTE_ID_CONNECT      ((NB_QUEUE_ID     + 7) >> 3)
#define NB_BYTE_ID_CONNECT_EXT  ((NB_QUEUE_ID_EXT + 7) >> 3)

struct tm_queue_set_state
{
    uint8_t               length;                           /* Queue set length                                                                                      */
    uint8_t               id_connect[NB_BYTE_ID_CONNECT];   /* Bitmap flagging which queue id is connected (number of '1' equals <length>)                           */
    uint16_t              local_qm_q_idx;                   /* Queue set base QM local queue index (local to the physical port)                                      */
    int8_t                l4s_queue_id;                     /* queue_id of the unique l4s queue (if any) present in the queue set. (=-1 if no l4s queue present)     */
                                                            /* Note: Only the highest connected queue id of a queue set can be a l4s one.                            */
    uint16_t              connected_count;                  /* Number of flows connected to the queue set (=sum of all queue set queues connected_count)             */
};

/************************/
/* Queue list structure */
/************************/
#define NB_QUEUE_SEG_TYPE               10        /* Queue segment lengths: 1..9 plus 1 type  -  First 9 corresponds to the maximum number of queue in one queue set (up to 9 if l4s); last one to store largest segment */
typedef struct tm_queue_list
{
    uint16_t              nbQueue[2];             /* Number of instantiated queues in the QM[i] part of the list - they can be spread anywhere in the table QM[i] section                          */
    uint16_t              nbQueueMax[2];          /* Number of reserved queues in the QM[i] part of HW queue data memory allocation                                                                */
    uint16_t              nbQueueInt[2];          /* Maximum number of queues for QM[i] in the internal queue list representation                                                                  */
                                                  /*     QM[0] section: queueData[0             : (nbQueueInt[0]              -1)]                                                                 */
                                                  /*     QM[1] section: queueData[nbQueueInt[0] : (nbQueueInt[0]+nbQueueInt[1]-1)]                                                                 */
    uint16_t              free_segment_ptr[2][NB_QUEUE_SEG_TYPE]; /* Pointer to the first free x-queue segment in in queueData ; two series of pointers for QM0 and QM1                            */
    uint16_t              largest_free_segment[2][2];             /* Length of the largest free segment - [0] start_idx < first_all_free_idx [1] start_idx >= first_all_free_idx - for QM0 and QM1 */
    tm_occupancy_state    occupancy_state[2];     /* QMx queue occupancy state - One per QM                                                                                                        */
    tm_queue             *queueData;              /* Queue data table                                                                                                                              */
} tm_queue_list;

/*****************************/
/* Input Info list structure */
/*****************************/
typedef struct tm_input_info_list
{
    uint16_t              nbInput;                /* Number of instantiated input info in the list - they can be spread anywhere in <inputInfo> table            */
    uint16_t              nbInputMax;             /* Maximum number of input info the list can contain (dimensioning of <inputInfo> table)                       */
    tm_input_info        *inputInfo;              /* Input Info table                                                                                            */
} tm_input_info_list;

#ifndef ONU
#define TM_INTERNAL_OBJECT_NB_MAX        640
#else
#define TM_INTERNAL_OBJECT_NB_MAX        80
#endif
#define TM_INTERNAL_OBJECT_SIZE_MAX      40

/**************************************************************************************************************/
/* Macro for <type> field of tm_object_desc (object modification descriptor)                                  */
/* type[7]   : Flag if modification occurs on a reserved/implicit object (only applicable in case of HW mod)  */
/* type[6:0] : Object modification descriptor                                                                 */
/**************************************************************************************************************/
#define TM_INTERNAL_OBJECT_NO_ENTRY                     0
#define TM_INTERNAL_OBJECT_QUEUEDATA                    1
#define TM_INTERNAL_OBJECT_QM0_QUEUE_MEM_STATUS         2
#define TM_INTERNAL_OBJECT_QM1_QUEUE_MEM_STATUS         3
#define TM_INTERNAL_OBJECT_SCHEDULER                    4
#define TM_INTERNAL_OBJECT_SCHEDULER_MASK               5
#define TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK            6
#define TM_INTERNAL_OBJECT_SCHEDULER_SWAP_CONTEXT       7
#define TM_INTERNAL_OBJECT_SCHEDULER_MEM_STATUS         8
#define TM_INTERNAL_OBJECT_INPUTINFO                    9
#define TM_INTERNAL_OBJECT_INPUTINFO_PTR                10
#define TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS         11
#define TM_INTERNAL_OBJECT_INPUTINFO_HW_COPY            12
#define TM_INTERNAL_OBJECT_FREEZE_GSU                   13
#define TM_INTERNAL_OBJECT_UNFREEZE_GSU                 14
#define TM_INTERNAL_OBJECT_WAIT                         15
#define TM_INTERNAL_OBJECT_PACKET_OVERHEAD              16

#define TM_INTERNAL_OBJECT_DESC_TYPE_MASK       0x7F
#define TM_INTERNAL_OBJECT_IMPLICIT             0x80

typedef struct tm_sched_info
{
    tm_sched              node;                                   /* Original (oldList) or new (newList) scheduler structure                        */
    uint16_t              node_id;                                /* Node ID  : HW location of the node to be modified                              */
    uint8_t               node_type;                              /* Node type: Needed in case of reseted node                                      */
    uint16_t             *extra_input_info_ptr;                   /* If != NO_DATA, pointer to 16- or 32-entry extra_input_info_ptr segment         */
    /* Following fields are dependent on the given physical tree and computed at HW application */
    uint8_t               hw_action;
    uint32_t              hw_node_bitmap[2];
} tm_sched_info;

struct tm_extra_inp_info_ptr_state
{
    uint16_t              inp_info_ptr_idx;                       /* Index in the extra inp_info_ptr table from tm_tree_inp_info_ptr_tlb structure - NO_DATA: No modification to tm_tree_inp_info_ptr_tlb */
    uint16_t              inp_info_ptr;                           /* Backup inp_info_ptr value from extra_inp_info_ptr_idx position in tm_tree_inp_info_ptr_tlb structure                                 */
    uint64_t              occupancy;                              /* Backup of extra inp_info_ptr table occupancy                                                                                         */
};

struct tm_input_info_mem_state
{
    tm_extra_inp_info_ptr_state   extra_ptr_state;                /* Backup extra inp_info_ptr table state */
    tm_mem_byte_segment           mem_segment;                    /* Backup Input Info status4inp segment  */
};

#define INPUT_INFO_MEM_CHANGE_MAX       40

struct tm_input_info_mem_change
{
    uint8_t                       nb_change;                                    /* Number of change to the Input Info memory status */
    tm_input_info_mem_state       mem_state[INPUT_INFO_MEM_CHANGE_MAX];         /* Backup Input Info memory state                   */
};

struct tm_input_info_hw_copy
{
    uint16_t                      src_inp_info_ptr;                             /* Source      location of  the input_info to be copied */
    uint16_t                      dst_inp_info_ptr;                             /* Destination location for the input_info to be copied */
};

#define INPUT_INFO_SEGMENT_SIZE_MAX     28

struct tm_input_info_segment
{
    uint8_t                       nb;                                           /* Number of Input Info entries in the segment                                                      */
    uint32_t                      hw_apply_bitmap;                              /* Bitmap of the entries to consider for HW application                                             */
    uint32_t                      implicit_obj_bitmap;                          /* Bitmap of the implicit entries to consider for HW application (Not applicable for internal data) */
    tm_input_info                *input_info_ptr;                               /* Pointer to the Input Info segment                                                                */
    tm_input_info                 input_info[INPUT_INFO_SEGMENT_SIZE_MAX];      /* Input Info segment - To be filled in at cmd add_entry and used at cmd revert/apply               */
};

typedef union tm_object_info
{
    tm_queue                      queue; 
    tm_input_info_segment         input_info_segment;
    tm_input_info_mem_change      input_info_mem_change;
    tm_input_info_hw_copy         input_info_hw_copy;
    tm_sched_info                 sched_info;
    tm_occupancy_segment          occupancy_segment;
    uint16_t                      extra_input_info_ptr[32];
    tm_sched_mod_info             sched_mod_info;
    int8_t                        pck_overhead;
} tm_object_info;

typedef struct tm_object_desc
{
    uint8_t               type;                                   /* Object type                                    */
    uint8_t               action;                                 /* Object modification type: Reset, Init, Modify  */
    uint16_t              idx;                                    /* Object location in the internal data structure */
    tm_object_info        object_info;
} tm_object_desc;

struct tm_object_list
{
    uint16_t              nb;                                     /* Number of objects in the list                                                         */
    uint16_t              nb_max;                                 /* Maximum number of objects once present in the list                                    */
    uint32_t              order;                                  /* Processing order - Essentially foreseen for HW queue (FORWARD_ORDER or REVERSE_ORDER) */
    tm_object_desc        object[TM_INTERNAL_OBJECT_NB_MAX];      /* Object list                                                                           */
};

#define OBJECT_LIST_NUM         2
#define OBJECT_LIST_INTERNAL    0
#define OBJECT_LIST_HARDWARE    1
typedef struct tm_object_list_ressource
{
    int                   nb;
    uint32_t              allocated;                                /* bitmap */
    tm_object_list        int_object_list[OBJECT_LIST_NUM];
    tm_object_list        hw_object_list[OBJECT_LIST_NUM];
} tm_object_list_ressource;

#define FORWARD_ORDER   0
#define REVERSE_ORDER   1

uint16_t findSchedulerNodeIdx(tm_sched_list *schedulerList, uint32_t db_nodeId, uint32_t mask, uint16_t start_idx, uint16_t *freeIdx);
#endif
