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

#include "bdmf_dev.h"

#include "drv_tm_tree.h"
#include "drv_tm_sched.h"
#include "drv_tm_queue.h"
#ifndef ONU
#include "drv_tm_runner.h"
#endif
#include "rdp_drv_qm.h"
#include "rdd_init.h"
#include "rdp_drv_gsu.h"
#include "rdp_drv_bbh_tx.h"
#include "drv_tm_global.h"
#include "drv_tm_util.h"
#ifndef ONU
#include "bcmolt_api_macros.h"
#include "bcm68660_qm.h"
#else
#include "rdd_scheduling.h"
#endif
#include "data_path_init.h"
#include "hw_defs.h"
#ifdef SIMULATION_BUILD
#include "sim_support.h"
#endif

#define TM_TREE_DEFAULT_LOG_LEVEL DEV_LOG_LEVEL_INFO

#ifdef GENERIC_SCHEDULER_V2_DBG
char *state_level[4]     = {"LVL_UNKNOWN  ", "LVL_USER     ", "LVL_AGGREGATE", "LVL_ERROR    "};
char *group_clabel[4]    = {"GRP_NO_SELECT", "GRP_STATIC   ", "GRP_COMPACT  ", "GRP_ERROR    "};
#endif

/* #define DWRR_WEIGHT_DBG */
/* #define COMPACT_INPUT_ALLOCATION_DBG */
/* #define DBG_PRINT_TREE_FLAT_MEM */
/* #define PRINT_SYNC_TREE */
#ifdef PRINT_SYNC_TREE
int tree_file_idx = 1;
#endif

#ifndef ONU
#define COPY_TREE_ACTIVE_STATE_RESET            0x1
#define COPY_TREE_NB_FLOW_RESET                 0x2
#define COPY_TREE_PHY_SHARED_PARAMS             0x4
#define COPY_TREE_WRITTEN_TO_ACTIVE             0x8

#ifdef DRV_TM_INPUTINFO_DBG
extern uint8_t nb_change_max;
#endif
#endif

#ifdef ONU
uint32_t port_rate[]      =
{
    [rdpa_speed_none] = 0,
    [rdpa_speed_100m] = 100000,
    [rdpa_speed_1g] = 1000000,
    [rdpa_speed_2_5g] = 2500000,
    [rdpa_speed_5g] = 5000000,
    [rdpa_speed_10g] = 10000000,
    [rdpa_speed_25g] = 25000000,
    [rdpa_speed_50g] = 50000000,
};

#define tm_tree_get_port_rate(port_speed)               port_rate[MIN(port_speed, rdpa_speed_50g)]
#else
uint32_t port_rate[]      =
{
    [BCMOLT_RDP_PORT_SPEED_SPEED_1GBPS] = 1000000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_2_5GBPS] = 2500000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_10GBPS] = 10000000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_12_5GBPS] = 12500000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_25GBPS] = 25000000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_40GBPS] = 40000000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_50GBPS] = 50000000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_100GBPS] = 100000000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_200GBPS] = 200000000,
    [BCMOLT_RDP_PORT_SPEED_SPEED_400GBPS] = 400000000
};

#define tm_tree_get_port_rate(port_speed)               port_rate[MIN(port_speed, BCMOLT_RDP_PORT_SPEED_SPEED_400GBPS)]
#endif

#ifdef SIMULATION_BUILD
#define tm_tree_dbg_print(_sess, _file, parms...)       ((_file == NULL) ? bcmcli_print(_sess, parms) : fprintf(_file, parms))
#else
#define FILE  void
#define fopen(a,b)  NULL
#define fclose(a)  do {} while (0)
#define tm_tree_dbg_print(_sess, _file, parms...)       bcmcli_print(_sess, parms)
#endif

#define _tm_tree_wait_log_entry(tree, time_us)          tm_util_object_list_add_entry((tree)->hw_object_list, TM_INTERNAL_OBJECT_WAIT                  , TM_OBJECT_INIT, time_us                , NULL)
#ifndef ONU
#define _tm_tree_gsu_freeze_log_entry(tree, node_id)    tm_util_object_list_add_entry((tree)->hw_object_list, TM_INTERNAL_OBJECT_FREEZE_GSU            , TM_OBJECT_INIT, node_id                , NULL)
#define _tm_tree_gsu_unfreeze_log_entry(tree, node_id)  tm_util_object_list_add_entry((tree)->hw_object_list, TM_INTERNAL_OBJECT_UNFREEZE_GSU          , TM_OBJECT_INIT, node_id                , NULL)
#define _tm_tree_sched_log_hw_context_swap(tree, info)  tm_util_object_list_add_entry((tree)->hw_object_list, TM_INTERNAL_OBJECT_SCHEDULER_SWAP_CONTEXT, TM_OBJECT_INIT, (info)->src_node.nodeId, info)
#endif

extern uint8_t sched_segment_size[NB_SCHED_SEG_TYPE];
extern uint8_t queue_segment_size[NB_QUEUE_SEG_TYPE];

static void _tm_tree_pck_ovh_set_and_log_entry         (tm_tree *tree, uint16_t idx, int8_t pck_overhead, int action);
static void _tm_tree_queue_set_and_log_entry           (tm_tree *tree, uint16_t queueIdx, tm_queue *queue, int action);
static int  _tm_tree_inputinfo_create_entry            (tm_tree *tree, tm_input_info *inpInfoPtr, tm_output_info *output_info, uint8_t sourceState, uint16_t sourceBitmap, uint16_t sourceIdx);
static int  _tm_tree_inputinfo_remove_entry            (tm_tree *tree, tm_input_info *inpInfoPtr, tm_output_info *output_info);
static void _tm_tree_inputinfo_set_and_log_entry       (tm_tree *tree, uint16_t inpInfoIdx, tm_input_info *input_info, int nb, int action);
#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
static void _tm_tree_inputinfo_log_hw_copy             (tm_tree *tree, uint16_t src_inpInfoIdx, uint16_t dst_inpInfoIdx);
#endif
#endif
static int  _tm_tree_sched_get_input_idx               (tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, int *inpIdxHw, tm_output_info *output_info, const tm_sched_params *sched_params, uint8_t srcOutType);
static void _tm_tree_sched_set_and_log_entry           (tm_tree *tree, uint16_t node_idx, tm_sched *node, int action);
static uint8_t _tm_tree_get_sched_level                (tm_tree *tree, uint32_t db_nodeId, bcmos_bool reset);
#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
static int  _tm_tree_sched_convert_input_idx_src_to_dst(tm_tree *tree, int src_type, int dst_type, int src_input_idx_hw, tm_input_group_cfg *src_group_cfg, tm_input_group_cfg *dst_group_cfg, uint16_t *dst_dwrr_inp_cnt);
#endif
#endif

static void _tm_tree_get_tree_size_params              (tm_tree_size_params *tree_size_params, int tree_size, int is_ds, egress_port_profile_id_e profile_id, uint32_t vport_id);
static int  _tm_tree_sched_is_input_idx_free           (tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, uint8_t type, int inpIdxHw, bcmos_bool *is_inp_idx_hw_free);
static int  _tm_tree_adapt_dwrr_weight                 (tm_tree *tree, uint16_t nodeIdx, tm_output_info *output_info);
static void _tm_tree_reset_output_info                 (tm_tree *tree, tm_output_info *output_info, int nb);

void        _tm_tree_object_detach                     (tm_tree *tree, void *object, int object_type, uint16_t *object_idx, int16_t *nb_connection);
static void _tm_tree_object_activate                   (tm_tree *dst_tree, tm_tree *tree, void *object, int object_type, uint16_t *object_idx, int16_t *nb_connection, uint32_t *input_connection, uint32_t *rl_enable, int *src_object);
static void _tm_tree_object_deactivate                 (tm_tree *dst_tree, tm_tree *tree, void *object, int object_type, uint16_t *object_idx, int16_t *nb_connection, uint32_t *input_connection);

#ifndef ONU
static bcmos_errno _tm_tree_queue_reactivation(int qm_id, uint16_t global_qm_q_idx, uint8_t wred_aqm_cfg, uint8_t tm_runner_idx, uint16_t runner_queue_idx);
#endif

static inline void        _move_bitmap_bit(uint32_t *bitmap, int src, int dst);
static inline void        _tm_tree_sched_validate_type(tm_sched *node);
#ifndef ONU
static inline bcmos_bool  _tm_tree_is_default_tree(tm_tree *tree);
#endif

/* list of pointers to all tree instances and their bulk resources */
#ifdef ONU
#define MAX_WIDE_UWIDE_NODE_US              1
#define MAX_WIDE_UWIDE_NODE_DS              1
#else
#define MAX_WIDE_UWIDE_NODE_US              4
#define MAX_WIDE_UWIDE_NODE_DS             48

/* tm_tree_size_params fields : {number_of_node_units, number_of_queues, number_of_inputs, number_of_uwide_nodes} */
tm_tree_nb_objects tree_small_nb_objects[2] = {{ 64, 32,192, 2},        /* GSU_US */
                                               { 80, 32,192, 2}};       /* GSU_DS */
#endif

tm_port                      *port_list;
tm_hw_info                   *hw_info_list;
tm_tree                      *phy_tree_list;
tm_tree                      *log_tree_list;
tm_tree_log_resource          log_tree_ressource;
tm_sched                     *drv_sched_node[2][2];             /* [phy/log][is_ds] */
uint32_t                     *drv_sched_mem_id_occup[2][2];
uint8_t                      *hw_sched_node_mask[2];            /* Cache of the physical port HW node mask memory */
tm_input_info                *drv_input_info[2][2];
uint8_t                      *drv_input_info_status_4inputs[2][2];
uint16_t                     *drv_input_info_tbl_ptr[2][2];
tm_queue                     *drv_queue_data[2][2];
uint32_t                     *drv_queue_mem_occup[2][2];
tm_object_list_ressource      object_list_ressource;
bdmf_fastlock                 object_list_lock;

#define PD_MIN                  64
#define PD_MAX                  MAX_INT16
#define PD_AGGREGATE_TIME_US    32      /* 32us */

static inline uint32_t _ref_pd_size(uint8_t inp_log2_rate, uint8_t peak_log2_rate, uint32_t pd_size_target)
{
    uint32_t pd_size;
    uint8_t  log2_rate = MIN(inp_log2_rate, peak_log2_rate);

    pd_size = (uint32_t)((((uint64_t)1 << log2_rate) * PD_AGGREGATE_TIME_US) / 8000);   /* (rate_kbps * 1000/8) * (agg_time_us / 1000000) [byte] */
    pd_size = MIN(pd_size, pd_size_target);
    pd_size = MAX(PD_MIN, pd_size);

    return pd_size;
}

static inline void _move_bitmap_bit(uint32_t *bitmap, int src, int dst)
{
    *bitmap = (*bitmap & ~((1 << src) | (1 <<dst))) | (((*bitmap >> src) & 0x1) << dst);
}

tm_hw_info* tm_tree_get_hw_info_by_vport_id(bcmolt_vport_id_e vport_id)
{
    tm_hw_info *hw_info = NULL;

    if (IS_PHY_VPORT(vport_id) && (port_list[vport_id].prv_tree_idx != NO_DATA_1B))
        hw_info = &hw_info_list[port_list[vport_id].prv_tree_idx];

    /* if (hw_info == NULL)
        BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO , "FUNCTION %s: tm_tree_get_hw_info_by_vport_id: port[vport_id] = [ %3d ]  -  No hw_info structure available\n",  __FUNCTION__,vport_id); */

    return hw_info;
}

tm_hw_info* tm_tree_get_hw_info(tm_tree *tree)
{
    tm_hw_info *hw_info = NULL;

    if (IS_PHY_VPORT(tree->vport_id) && (port_list[tree->vport_id].prv_tree_idx != NO_DATA_1B))
        hw_info = &hw_info_list[port_list[tree->vport_id].prv_tree_idx];

    /* if (hw_info == NULL)
        BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO , "FUNCTION %s: tm_tree_get_hw_info            : tree[vport_id:type] = [ %3d 0x%02x ]  -  No hw_info structure available\n",  __FUNCTION__,tree->vport_id,tree->type); */

    return hw_info;
}

static void _tm_tree_init_tree(
    tm_tree       *tree,
    tm_queue      *queueData,                   /* INT - Pointer to queue data vector              - Set for max tree ressource */
    uint32_t      *queueDsMemOccup,             /* INT - Pointer to DS queue data occupancy vector - Set for max tree ressource */
    uint32_t      *queueUsMemOccup,             /* INT - Pointer to US queue data occupancy vector - Set for max tree ressource */
    tm_sched      *schedNode,                   /* INT - Pointer to node list                      - Set for max tree ressource */
    uint32_t      *schedMemIdOccup,             /* INT - Pointer to node occupancy vector          - Set for max tree ressource */
    tm_input_info *inpInfo,                     /* INT - Pointer to input info list                - Set for max tree ressource */
    uint8_t       *inpInfo4inp,                 /* INT - Pointer to input info status4inp vector   - Set for max tree ressource */
    uint16_t      *inp_info_ptr)                /* INT - Pointer to extra input info pointer table - Set for max tree ressource */
{
    tree->root_node_idx = (tree->multi_root) ? 0 : NO_DATA;

    /* queueData table pointers */
    tree->queueList.queueData         = queueData;
    /* QM queue occupancy struct pointers */
    tree->queueList.occupancy_state[QM_DS].occupancy = queueDsMemOccup;
    tree->queueList.occupancy_state[QM_US].occupancy = queueUsMemOccup;
    /* schedulerNode table */
    tree->schedulerList.schedulerNode = schedNode;
    /* Reset associated inputInfoPtr table - Two 0xFF bytes equivalent to NO_DATA */
    tree->inputInfoPtr.inp_info_ptr   = inp_info_ptr;

    /* Initialize schedulerMemStatus pointers */
    initSchedulerMemory(&tree->schedulerMemStatus, schedMemIdOccup);

    /* inputInfo table */
    tree->inputInfoList.inputInfo     = inpInfo;

    /* Initialize inputInfoStatus pointers */
    initInputInfoMemory(&tree->inputInfoStatus, inpInfo4inp);
}

static void _tm_tree_reset_tree(tm_tree                  *tree,
                                tm_tree_size_params      *tree_size_params,
                                egress_port_profile_id_e  profile_id,
                                uint32_t                  rate,
                                uint16_t                  target_pd_size,
                                int8_t                    packet_shaping,
                                int8_t                   *packet_overhead,
                                bcmos_bool                is_aggregate)
{
    int      nbQueueDs       = tree_size_params->number_of_queues_qm_ds;
    int      nbQueueUs       = tree_size_params->number_of_queues_qm_us;
    int      nbQueueIntDs    = tree_size_params->number_of_queues_qm_ds_int;     /* Number of queue locations reserved in the internal queue data structure */
    int      nbQueueIntUs    = tree_size_params->number_of_queues_qm_us_int;     /* Number of queue locations reserved in the internal queue data structure */
    int      nbNodeMax       = tree_size_params->number_of_node_units / nodeSize[REDUCED_NODE];
    uint32_t schedMemSize    = tree_size_params->number_of_node_units << GSU_SCHED_CONTEXT_UNIT_LOG2;
    int      nbInpInfoMax    = tree_size_params->number_of_inputs;
    uint32_t inpInfoMemSize  = tree_size_params->number_of_inputs * sizeof(gsu_input_info_t);
    int      nb32InpPtrSeg   = tree_size_params->number_of_uwide_nodes;
    int      nbQueueMax      = nbQueueIntDs + nbQueueIntUs;
    int      i;

    tm_sched      *schedNode = tree->schedulerList.schedulerNode;
    tm_queue      *queueData = tree->queueList.queueData;
    tm_input_info *inpInfo   = tree->inputInfoList.inputInfo;

    tree->type                    = is_aggregate ? (tree->type | TM_TREE_TYPE_AGGREGATE) : (tree->type & ~TM_TREE_TYPE_AGGREGATE);
    tree->profile_id              = profile_id;
    tree->root_node_idx           = (tree->multi_root) ? 0 : NO_DATA;
    tree->port_speed              = rate;
    tree->target_pd_size          = target_pd_size;
    tree->packet_shaping          = packet_shaping;
    tree->packet_overhead[0]      = packet_overhead[0];
    tree->packet_overhead[1]      = packet_overhead[1];
    tree->allocated_queues[QM_DS] = nbQueueDs;
    tree->allocated_queues[QM_US] = nbQueueUs;
    tree->available_queues[QM_DS] = nbQueueDs;
    tree->available_queues[QM_US] = nbQueueUs;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_reset_tree: vport_id = %2d prof=%2d  -  nbQmax = [ %4d %4d ] nbQint = [ %4d %4d ]  nbNodeMax = %4d  nbInpInfoMax = %4d  memSize[sched:inpfo] = [%5d %5d]\n",
               tree->vport_id, profile_id, nbQueueDs, nbQueueUs, nbQueueIntDs, nbQueueIntUs, nbNodeMax, nbInpInfoMax, schedMemSize, inpInfoMemSize); */
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_reset_tree: vport_id = %2d prof=%2d  -  packet_shaping|overhead[0:1] = %1d | [ %4d %4d ]\n",
               tree->vport_id, profile_id, tree->packet_shaping, tree->packet_overhead[0], tree->packet_overhead[1]); */

    /* Reset the queueData table */
    tree->queueList.nbQueue[QM_DS]    = 0;
    tree->queueList.nbQueue[QM_US]    = 0;
    tree->queueList.nbQueueMax[QM_DS] = nbQueueDs;
    tree->queueList.nbQueueMax[QM_US] = nbQueueUs;
    tree->queueList.nbQueueInt[QM_DS] = nbQueueIntDs;
    tree->queueList.nbQueueInt[QM_US] = nbQueueIntUs;
    memset((uint8_t*)queueData,0,sizeof(tm_queue)*nbQueueMax);
    /* Reset all queues as unused */
    for (i=0;i<nbQueueMax;i++)
    {
        queueData[i].db_queueId   = NO_DATA;
        queueData[i].next_nodeIdx = NO_DATA;
        queueData[i].next_nodeId  = NO_DATA;
    }

    /* Update QM_US occupancy start location and reset QM queue occupancy structures */
    tree->queueList.occupancy_state[QM_DS].size               = nbQueueIntDs;
    tree->queueList.occupancy_state[QM_DS].first_free_idx     = 0;
    tree->queueList.occupancy_state[QM_DS].first_all_free_idx = 0;
    tree->queueList.largest_free_segment[QM_DS][0]            = 0;
    tree->queueList.largest_free_segment[QM_DS][1]            = nbQueueIntDs;

    tree->queueList.occupancy_state[QM_US].occupancy          = tree->queueList.occupancy_state[QM_DS].occupancy + ((nbQueueIntDs + 31) >> 5);
    tree->queueList.occupancy_state[QM_US].size               = nbQueueIntUs;
    tree->queueList.occupancy_state[QM_US].first_free_idx     = 0;
    tree->queueList.occupancy_state[QM_US].first_all_free_idx = 0;
    tree->queueList.largest_free_segment[QM_US][0]            = 0;
    tree->queueList.largest_free_segment[QM_US][1]            = nbQueueIntUs;

    memset((uint8_t*)tree->queueList.free_segment_ptr, 0, 2 * NB_QUEUE_SEG_TYPE * sizeof(uint16_t));
    memset((uint8_t*)tree->queueList.occupancy_state[QM_DS].occupancy, 0, ((nbQueueIntDs + 31) >> 5) << 2);
    memset((uint8_t*)tree->queueList.occupancy_state[QM_US].occupancy, 0, ((nbQueueIntUs + 31) >> 5) << 2);

    /* Reset the schedulerNode table */
    tree->schedulerList.nbNode    = 0;
    tree->schedulerList.nbNodeMax = nbNodeMax;
    memset((uint8_t*)tree->schedulerList.schedulerNode,0,sizeof(tm_sched)*nbNodeMax);

    /* Reset all schedulers as unused nodes */
    for (i=0;i<nbNodeMax;i++)
    {
        schedNode[i].db_nodeId            = NO_DATA;
        schedNode[i].nodeId               = NO_DATA;
        schedNode[i].next_nodeIdx         = NO_DATA;
        schedNode[i].next_nodeId          = NO_DATA;
        schedNode[i].inp_info_ptr[0]      = NO_DATA;
        schedNode[i].inp_info_ptr[1]      = NO_DATA;
        schedNode[i].cir_cfg.inp_info_ptr = NO_DATA;
        schedNode[i].cir_cfg.next_inp_idx = NO_DATA;
        schedNode[i].eir_cfg.inp_info_ptr = NO_DATA;
        schedNode[i].eir_cfg.next_inp_idx = NO_DATA;
    }

    /* Reset associated inputInfoPtr table - Two 0xFF bytes equivalent to NO_DATA */
    assert(nb32InpPtrSeg <= 64); /* occupancy bitmap below has 64-bit */
    tree->inputInfoPtr.nb32InpPtrSeg = nb32InpPtrSeg;
    tree->inputInfoPtr.occupancy     = 0;
    if (tree->inputInfoPtr.inp_info_ptr != NULL)
        memset((uint8_t*)tree->inputInfoPtr.inp_info_ptr,0xFF,nb32InpPtrSeg<<(5+1));     /* Two bytes per pointers */

    /* Reset schedulerMemStatus */
    resetSchedulerMemory(&tree->schedulerMemStatus, schedMemSize);

    /* Reset cached HW node_mask if the tree is a physical one (so associated to a physical port) */
    if (tree->type & TM_TREE_TYPE_PHY)
    {
        tm_hw_info* hw_info = tm_tree_get_hw_info(tree);
        if (hw_info)
        {
            memset(hw_info->node_mask, 0, hw_info->node_mask_length);
            hw_info->rl_last_node_id  = 0;
            hw_info->pfc_last_node_id = 0;
            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_reset_tree: tree[vport_id:type] = [ %3d 0x%2x ] - node_mask[&add:size:last(rl,pfc)] = [ 0x%8x %5d (%5d,%5d)] - Reset HW node_mask\n",
                       tree->vport_id, tree->type, (uint32_t)((uint64_t)hw_info->node_mask & 0xFFFFFFFF), hw_info->node_mask_length, hw_info->rl_last_node_id, hw_info->pfc_last_node_id); */
        }
    }

    /* Reset the inputInfo table */
    tree->inputInfoList.nbInput      = 0;
    tree->inputInfoList.nbInputMax   = nbInpInfoMax;
    memset((uint8_t*)tree->inputInfoList.inputInfo,0,sizeof(tm_input_info)*nbInpInfoMax);
    for (i=0;i<nbInpInfoMax;i++)
        inpInfo[i].object_idx  = NO_DATA;

    /* Reset inputInfoStatus */
    resetInputInfoMemory(&tree->inputInfoStatus, inpInfoMemSize);

    /* Reset Object lists */
    if (tree->int_object_list && tree->hw_object_list)
    {
        memset(tree->int_object_list, 0, sizeof(tm_object_list));
        memset(tree->hw_object_list , 0, sizeof(tm_object_list));
    }
}

#ifndef ONU
static void _tm_tree_empty_tree(tm_tree *tree)
{
    int nbQueueIntDs   = tree->queueList.nbQueueInt[QM_DS];
    int nbQueueIntUs   = tree->queueList.nbQueueInt[QM_US];
    int nbNodeMax      = tree->schedulerList.nbNodeMax;
    int schedMemSize   = tree->schedulerMemStatus.id_occupancy_state.size << GSU_SCHED_CONTEXT_UNIT_LOG2;
    int nbInpInfoMax   = tree->inputInfoList.nbInputMax;
    int inpInfoMemSize = tree->inputInfoStatus.size * sizeof(gsu_input_info_t);
    int nb32InpPtrSeg  = tree->inputInfoPtr.nb32InpPtrSeg;
    int nbQueueMax     = nbQueueIntDs + nbQueueIntUs;
    int i;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_empty_tree: vport_id = %2d prof=%2d  -  nbQmax = [ %4d %4d ] nbQint = [ %4d %4d ]  nbNodeMax = %4d  nbInpInfoMax = %4d  memSize[sched:inpfo] = [%5d %5d]\n",
               tree->vport_id, tree->profile_id, tree->queueList.nbQueueMax[QM_DS], tree->queueList.nbQueueMax[QM_US], nbQueueIntDs, nbQueueIntUs, nbNodeMax, nbInpInfoMax, schedMemSize, inpInfoMemSize); */

    /* Reset the queueData table */
    tree->queueList.nbQueue[QM_DS]    = 0;
    tree->queueList.nbQueue[QM_US]    = 0;
    memset((uint8_t*)tree->queueList.queueData,0,sizeof(tm_queue)*nbQueueMax);
    /* Reset all queues as unused */
    for (i = 0; i < nbQueueMax; i++)
    {
        tm_queue *queueData = tree->queueList.queueData;
        queueData[i].db_queueId   = NO_DATA;
        queueData[i].next_nodeIdx = NO_DATA;
        queueData[i].next_nodeId  = NO_DATA;
    }

    /* Update QM_US occupancy start location and reset QM queue occupancy structures */
    tree->queueList.occupancy_state[QM_US].occupancy = tree->queueList.occupancy_state[QM_DS].occupancy + ((nbQueueIntDs + 31) >> 5);
    memset((uint8_t*)tree->queueList.occupancy_state[QM_DS].occupancy, 0, ((nbQueueIntDs + 31) >> 5) << 2);
    memset((uint8_t*)tree->queueList.occupancy_state[QM_US].occupancy, 0, ((nbQueueIntUs + 31) >> 5) << 2);

    /* Reset the schedulerNode table */
    tree->schedulerList.nbNode = 0;
    memset((uint8_t*)tree->schedulerList.schedulerNode,0,sizeof(tm_sched)*nbNodeMax);

    /* Reset all schedulers as unused nodes */
    for (i = 0; i < nbNodeMax; i++)
    {
        tm_sched* schedNode = tree->schedulerList.schedulerNode;
        schedNode[i].db_nodeId            = NO_DATA;
        schedNode[i].nodeId               = NO_DATA;
        schedNode[i].next_nodeIdx         = NO_DATA;
        schedNode[i].next_nodeId          = NO_DATA;
        schedNode[i].inp_info_ptr[0]      = NO_DATA;
        schedNode[i].inp_info_ptr[1]      = NO_DATA;
        schedNode[i].cir_cfg.inp_info_ptr = NO_DATA;
        schedNode[i].cir_cfg.next_inp_idx = NO_DATA;
        schedNode[i].eir_cfg.inp_info_ptr = NO_DATA;
        schedNode[i].eir_cfg.next_inp_idx = NO_DATA;
    }

    /* Reset associated inputInfoPtr table - Two 0xFF bytes equivalent to NO_DATA */
    tree->inputInfoPtr.occupancy = 0;
    if (tree->inputInfoPtr.inp_info_ptr != NULL)
        memset((uint8_t*)tree->inputInfoPtr.inp_info_ptr,0xFF,nb32InpPtrSeg<<(5+1));     /* Two bytes per pointers */

    /* Reset schedulerMemStatus */
    resetSchedulerMemory(&tree->schedulerMemStatus, schedMemSize);

    /* Reset cached HW node_mask if the tree is a physical one (so associated to a physical port) */
    if (tree->type & TM_TREE_TYPE_PHY)
    {
        tm_hw_info* hw_info = tm_tree_get_hw_info(tree);
        if (hw_info)
        {
            memset(hw_info->node_mask, 0, hw_info->node_mask_length);
            hw_info->rl_last_node_id  = 0;
            hw_info->pfc_last_node_id = 0;
            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_empty_tree: tree[vport_id:type] = [ %3d 0x%2x ] - node_mask[&add:size:last(rl,pfc)] = [ 0x%8x %5d (%5d,%5d)] - Reset HW node_mask\n",
                       tree->vport_id, tree->type, (uint32_t)((uint64_t)hw_info->node_mask & 0xFFFFFFFF), hw_info->node_mask_length, hw_info->rl_last_node_id, hw_info->pfc_last_node_id); */
        }
    }

    /* Reset the inputInfo table */
    tree->inputInfoList.nbInput  = 0;
    memset((uint8_t*)tree->inputInfoList.inputInfo,0,sizeof(tm_input_info)*nbInpInfoMax);
    for (i = 0; i < nbInpInfoMax; i++)
    {
        tm_input_info *inpInfo = tree->inputInfoList.inputInfo;
        inpInfo[i].object_idx  = NO_DATA;
    }

    /* Reset inputInfoStatus */
    resetInputInfoMemory(&tree->inputInfoStatus, inpInfoMemSize);

    /* Reset Object lists */
    if (tree->int_object_list || tree->hw_object_list)
        tm_util_object_list_release(tree);
}
#endif

#ifndef ONU
int gsu_order_in_qm_memory[NUM_GSU] = /* for now, keep first all US GSUs then all DS GSUs in consecutive order */
{
     0,  1,  2,  3,  4,  5,  6,  7,
    16, 17, 18, 19, 20, 21, 22, 23,
    32, 33, 34, 35, 36, 37, 38, 39,
    48, 49, 50 ,51, 52, 53, 54, 55,
     8,  9, 10, 11, 12, 13, 14, 15,
    24, 25, 26, 27, 28, 29, 30, 31,
    40, 41, 42, 43, 44, 45, 46, 47,
    56, 57, 58, 59, 60, 61, 62, 63,
};
#else
int gsu_order_in_qm_memory[NUM_GSU] = /* Set WAN gsu first as it is the only port whose qm_base_address has to be a multiple of 128 for counter reporting reason */
{
     5,  0,  1,  2,  3,  4,  6,  7,
};
#endif

/* Populate all trees at init with persistent base pointers */
static bcmos_errno _tm_tree_compute_hw_cfg(tm_hw_info *port_hw_info)
{
#ifdef ONU
    uint32_t                 vport_id;
#endif
    egress_port_profile_id_e profile_id;
    int                      num_queues_qm_ds;
    int                      num_queues_qm_us;

    tm_hw_info *hw_info;
    uint32_t    node_context_base;
    uint32_t    input_info_base;
    uint32_t    queue_data_base;
    uint32_t    node_mask_base;
    uint32_t    node_mask_length[2];
    uint8_t    *node_mask[2];
    int         nb_trees[2]       = {get_num_us_gsus(), get_num_ds_gsus()};
    int         is_ds;
    bcmos_errno rc = BCM_ERR_OK;

    int i;
    int gsu_idx;
    int gsu_base_q_qm_ds          = 0;
    int gsu_base_q_qm_us          = 0;
    int pd_fifo_base_offset_qm_ds = 0;
    int rnr_base_q                = 0;

    for (is_ds = 0; is_ds < 2; is_ds++)
    {
        node_mask_length[is_ds]   = get_number_of_node_segments(get_context_size_per_gsu_in_bytes(is_ds));
        hw_sched_node_mask[is_ds] = (uint8_t *)bdmf_calloc(nb_trees[is_ds] * node_mask_length[is_ds] * sizeof(uint8_t ));
        node_mask[is_ds]          = hw_sched_node_mask[is_ds];
    }

    for (i = 0; i < NUM_GSU; i++)
    {
        int egress_idx;
        int pd_fifo_size;

        gsu_idx    = gsu_order_in_qm_memory[i];
        is_ds      = GET_GSU_IS_DS(gsu_idx);
        egress_idx = gsu_idx / GSU_PER_EGRESS;

        hw_info = &port_hw_info[gsu_idx];
        memset(hw_info, 0, sizeof(tm_hw_info));

        hw_info->gsu_idx    = gsu_idx;
        hw_info->egress_idx = egress_idx;

        profile_id       = data_path_get_default_profile_id_by_gsu_idx(gsu_idx);
#ifdef ONU
        vport_id         = data_path_get_vport_id_by_gsu_id(gsu_idx);
        num_queues_qm_ds = egress_port_profile_get_num_ds_qm_queues(vport_id);
        num_queues_qm_us = egress_port_profile_get_num_us_qm_queues(vport_id);

        /* We want to make sure that the start queue remains aligned with g_queue_locations, even if e.g.
         * the p_dpi_cfg->max_lan_queues[lan_port] is configured and the total number of LAN queues is smaller than 
         * dpi_params->number_of_ds_queues. Otherwise e.g. drv_qm_get_sq_start() and hw_info->queue_qm_base_address[qm_id]
         * will be different. */
        if (vport_id == TMGROUP_LAN_FIRST)
            gsu_base_q_qm_ds= drv_qm_get_ds_start();
        if (vport_id == TMGROUP_WAN0)
            gsu_base_q_qm_ds= drv_qm_get_us_start();
        if (vport_id == TMGROUP_CPU0)
            gsu_base_q_qm_ds= drv_qm_get_cpu_rx_gsu_start();
        if (vport_id == TMGROUP_SERVICE_Q)
            gsu_base_q_qm_ds = drv_qm_get_sq_start();
#else
        num_queues_qm_ds = egress_port_profile_get_num_ds_qm_queues(profile_id);
        num_queues_qm_us = egress_port_profile_get_num_us_qm_queues(profile_id);
#endif
        pd_fifo_size     = egress_port_profile_get_pd_fifo_size(profile_id);

        hw_info->queue_qm_base_address[QM_DS] = gsu_base_q_qm_ds;
        hw_info->queue_qm_base_address[QM_US] = gsu_base_q_qm_us;
        /* bdmf_session_print(NULL, "_tm_tree_compute_hw_cfg: hw_info[gsu_idx=%d].queue_qm_base_address[%d:%d] = [ %6d %6d ] - num_queues_qm[ds:us] = [ %3d %3d ] - Set\n",
            hw_info->gsu_idx, QM_DS, QM_US, (int)hw_info->queue_qm_base_address[QM_DS], (int)hw_info->queue_qm_base_address[QM_US], num_queues_qm_ds, num_queues_qm_us); */

        gsu_base_q_qm_ds += QM_ROUNDUP(num_queues_qm_ds, QM_DS);
        gsu_base_q_qm_us += QM_ROUNDUP(num_queues_qm_us, QM_US);

        if ((gsu_base_q_qm_ds > NUM_QUEUES_QM0) || (gsu_base_q_qm_us > NUM_QUEUES_QM1))
        {
            BCMOS_TRACE(BCMOS_TRACE_LEVEL_ERROR, "FUNCTION %s: _tm_tree_compute_hw_cfg gsu_base_q_qm_ds: %d us: %d\n",  __FUNCTION__, gsu_base_q_qm_ds, gsu_base_q_qm_us);
            return BCM_ERR_PARM;
        }

        if (((num_queues_qm_ds + num_queues_qm_us) * QM_PD_FIFO_SIZE(pd_fifo_size)) > egress_port_profile_get_pd_fifo_mem_size(profile_id))
        {
            BCMOS_TRACE(BCMOS_TRACE_LEVEL_ERROR, "FUNCTION %s: _tm_tree_compute_hw_cfg num_queues_qm_ds: %d us: %d pd_fifo_size: %d pd_fifo_mem_size: %d\n",  __FUNCTION__, num_queues_qm_ds, num_queues_qm_us, pd_fifo_size, egress_port_profile_get_pd_fifo_mem_size(profile_id));
            return BCM_ERR_PARM;
        }

        node_context_base                  = get_number_of_node_segments(drv_gsu_get_sched_context_relative_address(gsu_idx % GSU_PER_EGRESS_PER_DIR, is_ds, 0));
        input_info_base                    = get_number_of_input_info(drv_gsu_get_input_info_relative_address(gsu_idx % GSU_PER_EGRESS_PER_DIR, is_ds, 0));
        queue_data_base                    = get_number_of_queue_data(drv_gsu_get_queue_data_relative_address(gsu_idx % GSU_PER_EGRESS_PER_DIR, is_ds, 0));
        node_mask_base                     = drv_gsu_get_node_mask_relative_address(gsu_idx % GSU_PER_EGRESS_PER_DIR, is_ds, 0);

        hw_info->node_context_base_address = drv_gsu_get_sched_context_memory_address(egress_idx, is_ds, node_context_base);
        hw_info->input_info_base_address   = drv_gsu_get_input_info_memory_address   (egress_idx, is_ds, input_info_base  );
        hw_info->queue_data_base_address   = drv_gsu_get_queue_data_memory_address   (egress_idx, is_ds, queue_data_base  );
        hw_info->node_mask_base_address    = drv_gsu_get_node_mask_memory_address    (egress_idx, is_ds, node_mask_base   );

        /* Assign and reset scheduler node mask to the physical port */
        memset(node_mask[is_ds], 0, node_mask_length[is_ds]);
        hw_info->node_mask_length = node_mask_length[is_ds];
        hw_info->node_mask        = node_mask[is_ds];
        node_mask[is_ds]         += node_mask_length[is_ds];
        /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: [i:gsu_idx:is_ds] = [ %2d %2d %2d ] - node_mask[&add:size:last(rl,pfc)] = [ 0x%8x %5d (%5d,%5d)] - Reset HW node_mask\n",
                    __FUNCTION__, i, gsu_idx, is_ds, (uint32_t)((uint64_t)hw_info->node_mask & 0xFFFFFFFF), hw_info->node_mask_length, hw_info->rl_last_node_id, hw_info->pfc_last_node_id); */
    }

    for (gsu_idx = 0; gsu_idx < NUM_GSU; gsu_idx++)
    {
        if ((gsu_idx % GSU_PER_EGRESS_PER_DIR) == 0)
            pd_fifo_base_offset_qm_ds = 0;

        hw_info = &port_hw_info[gsu_idx];

        profile_id       = data_path_get_default_profile_id_by_gsu_idx(gsu_idx);
#ifdef ONU
        vport_id         = data_path_get_vport_id_by_gsu_id(gsu_idx);
        num_queues_qm_ds = egress_port_profile_get_num_ds_qm_queues(vport_id);
        num_queues_qm_us = egress_port_profile_get_num_us_qm_queues(vport_id);
#else
        num_queues_qm_ds = egress_port_profile_get_num_ds_qm_queues(profile_id);
        num_queues_qm_us = egress_port_profile_get_num_us_qm_queues(profile_id);
#endif

        hw_info->rnr_base_q_qm_ds = rnr_base_q;
        rnr_base_q += (num_queues_qm_ds + num_queues_qm_us);

        hw_info->pd_fifo_base_offset_qm_ds = pd_fifo_base_offset_qm_ds;
        pd_fifo_base_offset_qm_ds         += egress_port_profile_get_pd_fifo_mem_size(profile_id);

#if 0
        BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: gsu_idx = %2d - base[qmds:qmus:rnr_qmds:pd_off_qmds] = [  0x%8x 0x%8x 0x%8x 0x%8x ]  -  base_address[n:info:q:n_mask] = [ 0x%8zx 0x%8zx 0x%8zx 0x%8zx ]\n",  __FUNCTION__,
                    gsu_idx,hw_info->queue_qm_base_address[QM_DS],hw_info->queue_qm_base_address[QM_US],hw_info->rnr_base_q_qm_ds,hw_info->pd_fifo_base_offset_qm_ds,
                    hw_info->node_context_base_address,hw_info->input_info_base_address,hw_info->queue_data_base_address,hw_info->node_mask_base_address);
#endif

        if (TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx+1) == 0)
            rnr_base_q = 0;
    }

    return rc;
}

static void _get_num_updatefifo_entries(rdpa_speed_type port_speed, rdpa_port_type port_type, uint8_t *num_updatefifo_entries_total, uint8_t *num_updatefifo_entries_per_wakeup)
{
#if 0
    struct updatefifo_setting_t
    {
        rdpa_port_type port_type;
        int16_t port_speed;
        uint8_t num_updatefifo_entries_total;
        uint8_t num_updatefifo_entries_per_wakeup;
    };

    /* Ref. "Target aggregation and WRR weights" sheet.
     * https://docs.google.com/spreadsheets/d/1IL8Q2jSJrJG7KtAaEqLC-hq8CH2rPxHAztOI6doUABI */
    struct updatefifo_setting_t updatefifo_setting[] = {
                    {BCMOLT_RDP_PORT_TYPE_PON, BCMOLT_RDP_PORT_SPEED_SPEED_2_5GBPS, 1, 1}, /* To be set to [1, 1] */
                    {BCMOLT_RDP_PORT_TYPE_PON, BCMOLT_RDP_PORT_SPEED_SPEED_10GBPS, 1, 1}, /* To be set to [1, 1] */
                    {BCMOLT_RDP_PORT_TYPE_PON, BCMOLT_RDP_PORT_SPEED_SPEED_12_5GBPS, 1, 1}, /* To be set to [1, 1] */
                    {BCMOLT_RDP_PORT_TYPE_PON, BCMOLT_RDP_PORT_SPEED_SPEED_25GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_PON, BCMOLT_RDP_PORT_SPEED_SPEED_50GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_NNI, BCMOLT_RDP_PORT_SPEED_SPEED_50GBPS, 1, 1}, /* To be set to [1, 1] */
                    {BCMOLT_RDP_PORT_TYPE_NNI, BCMOLT_RDP_PORT_SPEED_SPEED_100GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_NNI, BCMOLT_RDP_PORT_SPEED_SPEED_200GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_NNI, BCMOLT_RDP_PORT_SPEED_SPEED_400GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_VNNI, BCMOLT_RDP_PORT_SPEED_SPEED_50GBPS, 1, 1},
                    {BCMOLT_RDP_PORT_TYPE_VNNI, BCMOLT_RDP_PORT_SPEED_SPEED_100GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_VNNI, BCMOLT_RDP_PORT_SPEED_SPEED_200GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_VNNI, BCMOLT_RDP_PORT_SPEED_SPEED_400GBPS, 8, 4},
                    {BCMOLT_RDP_PORT_TYPE_XFI, -1, 1, 1},
                    {BCMOLT_RDP_PORT_TYPE_CPU, -1, 1, 1},
                    {BCMOLT_RDP_PORT_TYPE_REPROCESSING, -1, 1, 1},
    };

    int iter;
    for (iter = 0; iter < (sizeof(updatefifo_setting)/sizeof(struct updatefifo_setting_t)); iter++)
    {
        if ((updatefifo_setting[iter].port_type == port_type)
            && ((updatefifo_setting[iter].port_speed >= port_speed) || (updatefifo_setting[iter].port_speed == -1)))
        {
            *num_updatefifo_entries_total = updatefifo_setting[iter].num_updatefifo_entries_total;
            *num_updatefifo_entries_per_wakeup = updatefifo_setting[iter].num_updatefifo_entries_per_wakeup;
            return;
        }
    }
#else
    /* temporary solution - we will have to evaluate whether other settings
     * are making sense.
     */
    *num_updatefifo_entries_total = 8;
    *num_updatefifo_entries_per_wakeup = 4;
#endif 
}

static bcmos_errno _tm_tree_set_hw_cfg(tm_tree* tree, int num_queues_qm_ds, int num_queues_qm_us, int node_mask_vector_length, int pd_fifo_mem_grouping, int pd_fifo_size, int rnr_tx_pd_array_size, rdpa_speed_type port_speed, rdpa_port_type port_type, uint16_t max_queue_delay, int8_t packet_overhead)
{
    tm_hw_info  hw_info = *tm_tree_get_hw_info(tree);   /* local copy */
    uint8_t     num_updatefifo_entries_total      = 8;
    uint8_t     num_updatefifo_entries_per_wakeup = 8;
    int         gsu_idx = hw_info.gsu_idx;
    bcmos_errno rc      = BCM_ERR_OK;

    hw_info.pd_fifo_mem_grouping = pd_fifo_mem_grouping;
    hw_info.pd_fifo_size         = pd_fifo_size;
    hw_info.rnr_tx_pd_array_size = rnr_tx_pd_array_size;

    _get_num_updatefifo_entries(port_speed, port_type, &num_updatefifo_entries_total, &num_updatefifo_entries_per_wakeup);

    rdd_set_aqm_q_desc_offset(gsu_idx, hw_info.rnr_base_q_qm_ds);
    rdd_set_max_used_relative_q_num(gsu_idx, (num_queues_qm_ds+num_queues_qm_us) ? (num_queues_qm_ds+num_queues_qm_us-1) : 0);

    /* set this PHY port's hw queue base for both QMs */
    /*
      ==> not sure yet how PP will interact with the TM driver so keep in
       comment for the time being.
       rc = rdd_init_pp_set_qm_queue_base(tree->vport_id, hw_info.queue_qm_base_address[QM_DS], hw_info.queue_qm_base_address[QM_US]);
    */
    rc = rc ? rc : drv_gsu_init_qm_cfg_and_mem_reg(&hw_info, gsu_idx, num_queues_qm_ds, node_mask_vector_length);

#if defined(ONU) || defined(BCM6866_B0)
    /* Set GSU packet_overhead[0:1] for RL */
    rc = rc ? rc : drv_gsu_set_pck_overhead(gsu_idx, packet_overhead, 0);       /* Port specific packet overhead                   */
    rc = rc ? rc : drv_gsu_set_pck_overhead(gsu_idx, 0              , 1);       /* Reserved for scheduler specific packet overhead */
#endif

    /* Should follow gsu register setting non-zero RL last node */
    rdd_enable_timer_tasks(gsu_idx, 1);
#ifndef ONU
    rc = rc ? rc : rdd_set_excessive_delay_threshold(gsu_idx, max_queue_delay);
#endif
    rc = rc ? rc : drv_qm_init_rnr_group_cfg(&hw_info, gsu_idx, num_queues_qm_ds, 0, num_updatefifo_entries_total);

#ifndef ONU
    /* not yet ported */
    rc = rc ? rc : rdd_set_num_updatefifo_entries(num_updatefifo_entries_total, num_updatefifo_entries_per_wakeup, gsu_idx);
#endif
    
    if (port_type == rdpa_port_cpu)
        rc = rc ? rc : drv_bbh_tx_cpu_interface_cfg(hw_info.bbh_tx_chan_idx, hw_info.bbh_tx_local_port_id, gsu_idx);
    else
        rc = rc ? rc : drv_bbh_tx_common_pdrnrcfg(hw_info.bbh_tx_chan_idx, hw_info.bbh_tx_local_port_id, &hw_info, gsu_idx, port_speed, !(port_type == rdpa_port_emac_ae || port_type == rdpa_port_emac), BCMOS_FALSE);

    /* Start ORIGBBHTX counter */
    if (GSU_IDX_IS_LAN(gsu_idx))
        rc = rc ? rc : drv_bbh_tx_common_mirrorcfg(hw_info.bbh_tx_chan_idx, hw_info.bbh_tx_local_port_id, -1);
    else if (GSU_IDX_IS_WAN(gsu_idx))
    {
#if CHIP_VER >= RDP_GEN_101
        /* single BBH_TX: WAN is one channel (no multi T-CONT) */
        rc = rc ? rc : drv_bbh_tx_common_mirrorcfg(hw_info.bbh_tx_chan_idx, hw_info.bbh_tx_local_port_id, -1);
#else
        int tcont_idx;
        for (tcont_idx = 0; tcont_idx <= CRDP_TM_DEFS_TCONT_ID_MIRROR_MAX; tcont_idx++)
        {
            rc = rc ? rc : drv_bbh_tx_common_mirrorcfg(hw_info.bbh_tx_chan_idx, hw_info.bbh_tx_local_port_id + tcont_idx, -1);
        }
#endif
    }

#ifdef BCM6866_A0
    rc = rc ? rc : rdd_wakeup_tx_task(gsu_idx);
#endif

    return rc;
}

#ifndef ONU
static bcmos_errno _tm_tree_reset_hw_cfg(tm_tree* tree)
{
    tm_hw_info *hw_info = tm_tree_get_hw_info(tree);
    int         gsu_idx = hw_info->gsu_idx;
    bcmos_errno rc      = BCM_ERR_OK;

    rc = rc ? rc : rdd_enable_pfc(gsu_idx, 0);

    rc = rc ? rc : rdd_enable_timer_tasks(gsu_idx, 0);

    rc = rc ? rc : rdd_set_excessive_delay_threshold(gsu_idx, MAX_QUEUE_DELAY_DEFAULT);

    rc = rc ? rc : drv_qm_init_rnr_group_cfg(hw_info, gsu_idx, 0, 0, 1, 8 /*num_updatefifo_entries*/);

    rc = rc ? rc : drv_bbh_tx_common_pdrnrcfg(hw_info->bbh_tx_chan_idx, hw_info->bbh_tx_local_port_id, gsu_idx, BBHTX_MAX_PD_TH_DEFAULT, BBHTX_BYTE_TH_DEFAULT_US, BCMOS_TRUE);

    return rc;
}

bcmos_bool tm_tree_is_physical_vport(bcmolt_vport_id_e vport_id)
{
    return (IS_PHY_VPORT(vport_id) && (port_list[vport_id].prv_tree_idx != NO_DATA_1B));
}
#endif

tm_tree *tm_tree_get_tree_by_vport_id(bcmolt_vport_id_e vport_id, int tree_select, bcmos_bool wr_access)
{
    tm_tree *tree = NULL;

    if (vport_id != VPORT_ID_NONE)
    {
        if ((tree_select == PRIVATE_TREE) && (port_list[vport_id].prv_tree_idx != NO_DATA_1B))
            tree = IS_PHY_VPORT(vport_id) ? &phy_tree_list[port_list[vport_id].prv_tree_idx] : &log_tree_list[port_list[vport_id].prv_tree_idx];
        if ((tree_select == MASTER_TREE ) && (port_list[vport_id].mst_tree_idx != NO_DATA_1B))
            tree = &log_tree_list[port_list[vport_id].mst_tree_idx];
        if (tree_select)
            return tree;

        /* Default selection */
        if (port_list[vport_id].mst_tree_idx != NO_DATA_1B)
        {
            if (!wr_access || (log_tree_list[port_list[vport_id].mst_tree_idx].vport_id == vport_id))  /* Logical tree is own port tree */
                tree = &log_tree_list[port_list[vport_id].mst_tree_idx];
        }
        if ((tree == NULL) && (port_list[vport_id].prv_tree_idx != NO_DATA_1B))
            tree = IS_PHY_VPORT(vport_id) ? &phy_tree_list[port_list[vport_id].prv_tree_idx] : &log_tree_list[port_list[vport_id].prv_tree_idx];
    }

    return tree;
}

#ifndef ONU
tm_tree *tm_tree_get_phy_tree(uint8_t tree_idx)
{
    return &phy_tree_list[tree_idx];
}

static inline bcmos_bool _tm_tree_is_default_tree(tm_tree *tree)
{
    bcmos_bool is_default    = BCMOS_TRUE;
    uint16_t   root_node_idx = tree->root_node_idx;

    if (!tree->multi_root && ((root_node_idx == NO_DATA) || ((tree->schedulerList.schedulerNode[root_node_idx].state & TM_OBJECT_STATE_CREATION_MASK) != TM_OBJECT_STATE_IMPLICIT_CREATION_BIT)))
        is_default = BCMOS_FALSE;

    return is_default;
}

static int _tm_tree_get_free_logical_tree_idx(int is_ds, uint32_t mem_factor, int scratch)
{
    uint32_t *occupancy   = log_tree_ressource.occupancy;
    uint32_t  mask        = (0x1 << mem_factor) - 1;
    int       idx_inc     = mem_factor;
    int       idx_start;
    int       idx_stop;
    int       idx;

    idx_start = is_ds ? NB_LOG_TREE_US          : 0;
    idx_stop  = is_ds ? IDX_SCRATCH_LOG_TREE_DS : IDX_SCRATCH_LOG_TREE_US;
    if (scratch)
    {
        idx_start = idx_stop;
        idx_stop += NB_LOG_TREE_SCRATCH;
    }

    idx        = idx_start;
    occupancy += (idx >> 5);
    while (idx < idx_stop)
    {
        if ((*occupancy & (mask << (idx & 0x1F))) == 0)
        {
            /* Mark logical tree with the right type found */
            *occupancy |= (mask << (idx & 0x1F));
            return idx;
        }
        if (((idx & 0x1F) + idx_inc) >= 32)
            occupancy++;
        idx += idx_inc;
    }

    /* No free tree available */
    return (int)-1;
}

static void _tm_tree_release_logical_tree_idx(int idx)
{
    int       nb_tree   = log_tree_ressource.nb_tree;
    tm_tree  *tree      = log_tree_ressource.tree_list;
    uint32_t *occupancy = log_tree_ressource.occupancy;
    uint32_t  mem_factor;
    uint32_t  mask;

    assert(idx < nb_tree);

    mem_factor = egress_port_profile_get_mem_factor(tree[idx].profile_id);
    mask = (0x1 << mem_factor) - 1;

    assert(((occupancy[(idx >> 5) & 0x3] >> (idx & 0x1F)) & mask) == mask);

    occupancy[(idx >> 5) & 0x3] &= ~(mask << (idx & 0x1F));
}

static void _tm_tree_synchronize_queue_list(tm_queue_list *src_queue_list, tm_queue_list *dst_queue_list, uint8_t copy_tree_params, tm_tree *phy_tree, bcmolt_vport_id_e vport_id_x)
{
    tm_queue  *src_queueData = src_queue_list->queueData;
    tm_queue  *dst_queueData = dst_queue_list->queueData;
    int        nbQueueMax;
    int        nb_queue;
    uint8_t    reset_bits        = (copy_tree_params & COPY_TREE_ACTIVE_STATE_RESET) ? (TM_OBJECT_STATE_WRITTEN_TO_HW_BIT | TM_OBJECT_STATE_ACTIVE_BIT) : 0;
    bcmos_bool written_to_active = (copy_tree_params & COPY_TREE_WRITTEN_TO_ACTIVE ) ? BCMOS_TRUE : BCMOS_FALSE;
    bcmos_bool reset_flow        = (copy_tree_params & COPY_TREE_NB_FLOW_RESET     ) ? BCMOS_TRUE : BCMOS_FALSE;
    int        shared_idx        = (copy_tree_params & COPY_TREE_PHY_SHARED_PARAMS ) ? 0 : 1;
    int        size;
    int        idx;
    int        i;

    tm_shared_params shared_params[2];

    /* Some assert instructions as protection against implementation error */
    assert(dst_queue_list->nbQueueMax[0]  == src_queue_list->nbQueueMax[0]);
    assert(dst_queue_list->nbQueueMax[1]  == src_queue_list->nbQueueMax[1]);

    /* Initialization of start pointer of QM_US occupancy vector must already have been made */

    for (i = 0; i < 2; i++)
    {
        dst_queue_list->nbQueue[i] = src_queue_list->nbQueue[i];

        /* Initialize occupancy vector and free segment pointers */
        size = MIN(src_queue_list->occupancy_state[i].size, dst_queue_list->occupancy_state[i].size);
        memset(dst_queue_list->occupancy_state[i].occupancy, 0                                           , ((dst_queue_list->occupancy_state[i].size + 31) >> 5) << 2);
        memcpy(dst_queue_list->occupancy_state[i].occupancy, src_queue_list->occupancy_state[i].occupancy, ((size                                    + 31) >> 5) << 2);
        /* Update free index limits */
        idx = tm_find_first_bit(dst_queue_list->occupancy_state[i].occupancy, 0, size, 0, 1);
        dst_queue_list->occupancy_state[i].first_free_idx     = (idx >= 0) ? idx : size;
        idx = tm_find_first_bit(dst_queue_list->occupancy_state[i].occupancy, size - 1, size, 1, 0);
        dst_queue_list->occupancy_state[i].first_all_free_idx = (idx >= 0) ? idx + 1 : 0;
        update_free_segment_pointers(&dst_queue_list->occupancy_state[i], &dst_queue_list->free_segment_ptr[i][0], NULL, queue_segment_size, NB_QUEUE_SEG_TYPE, &dst_queue_list->largest_free_segment[i][0]);
    }

    /* Reset all queues */
    nbQueueMax = dst_queue_list->nbQueueInt[0] + dst_queue_list->nbQueueInt[1];
    memset(dst_queueData, 0, sizeof(tm_queue)*nbQueueMax);
    for (i = 0; i < nbQueueMax; i++)
    {
        dst_queueData[i].db_queueId   = NO_DATA;
        dst_queueData[i].next_nodeIdx = NO_DATA;
        dst_queueData[i].next_nodeId  = NO_DATA;
    }
    /* And copy queues from PHY queue list  to LOG one */
    nbQueueMax = MIN(src_queue_list->nbQueueInt[0], dst_queue_list->nbQueueInt[0]);
    memcpy(&dst_queueData[0]                            , &src_queueData[0]                            , nbQueueMax * sizeof(tm_queue));

    nbQueueMax = MIN(src_queue_list->nbQueueInt[1], dst_queue_list->nbQueueInt[1]);
    memcpy(&dst_queueData[dst_queue_list->nbQueueInt[0]], &src_queueData[src_queue_list->nbQueueInt[0]], nbQueueMax * sizeof(tm_queue));

    for (i = 0; i < 2; i++)
    {
        nb_queue      = dst_queue_list->nbQueue[i];
        dst_queueData = dst_queue_list->queueData + i * dst_queue_list->nbQueueInt[0];
        nbQueueMax    = dst_queue_list->nbQueueInt[i];
        idx           = i ? dst_queue_list->nbQueueMax[0] : 0;  /* relative HW queue idx */

        while ((nb_queue > 0) && (nbQueueMax > 0))
        {
            if (dst_queueData->db_queueId != NO_DATA)
            {
                if ((dst_queueData->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) && (phy_tree != NULL))
                {
                    tm_tree_get_object_shared_params(phy_tree, vport_id_x, idx, TM_OBJECT_QUEUE, shared_params);
                    dst_queueData->state           = shared_params[shared_idx].state;
                    if (written_to_active)
                        dst_queueData->state |= (shared_params[0].state & TM_OBJECT_STATE_WRITTEN_TO_HW_BIT) ? TM_OBJECT_STATE_ACTIVE_BIT : 0;
                    dst_queueData->connected_count = shared_params[shared_idx].connected_count;
                }

                dst_queueData->state &= ~reset_bits;
                if (reset_flow)
                    dst_queueData->connected_count = 0;
                nb_queue--;
            }
            dst_queueData++;
            nbQueueMax--;
            idx++;
        }

        /* Protection against implementation error */
        assert(nb_queue == 0);
    }
}

static void _tm_tree_synchronize_scheduler_list(tm_sched_list *src_scheduler_list, tm_sched_list *dst_scheduler_list, uint8_t copy_tree_params, tm_tree *phy_tree, bcmolt_vport_id_e vport_id_x)
{
    tm_sched  *src_schedulerNode = src_scheduler_list->schedulerNode;
    tm_sched  *dst_schedulerNode = dst_scheduler_list->schedulerNode;
    int        nbNodeMax         = dst_scheduler_list->nbNodeMax;
    int        nb_node;
    uint8_t    reset_bits        = (copy_tree_params & COPY_TREE_ACTIVE_STATE_RESET) ? (TM_OBJECT_STATE_WRITTEN_TO_HW_BIT | TM_OBJECT_STATE_ACTIVE_BIT) : 0;
    bcmos_bool written_to_active = (copy_tree_params & COPY_TREE_WRITTEN_TO_ACTIVE ) ? BCMOS_TRUE : BCMOS_FALSE;
    bcmos_bool reset_flow        = (copy_tree_params & COPY_TREE_NB_FLOW_RESET     ) ? BCMOS_TRUE : BCMOS_FALSE;
    int        shared_idx        = (copy_tree_params & COPY_TREE_PHY_SHARED_PARAMS ) ? 0 : 1;
    int        i;

    tm_shared_params shared_params[2];

    dst_scheduler_list->nbNode = src_scheduler_list->nbNode;

    /* Reset all schedulers as unused nodes */
    memset(dst_schedulerNode, 0, sizeof(tm_sched)*nbNodeMax);
    for (i=0;i<nbNodeMax;i++)
    {
        dst_schedulerNode[i].db_nodeId            = NO_DATA;
        dst_schedulerNode[i].nodeId               = NO_DATA;
        dst_schedulerNode[i].next_nodeIdx         = NO_DATA;
        dst_schedulerNode[i].next_nodeId          = NO_DATA;
        dst_schedulerNode[i].inp_info_ptr[0]      = NO_DATA;
        dst_schedulerNode[i].inp_info_ptr[1]      = NO_DATA;
        dst_schedulerNode[i].cir_cfg.inp_info_ptr = NO_DATA;
        dst_schedulerNode[i].cir_cfg.next_inp_idx = NO_DATA;
        dst_schedulerNode[i].eir_cfg.inp_info_ptr = NO_DATA;
        dst_schedulerNode[i].eir_cfg.next_inp_idx = NO_DATA;
    }
    /* And copy schedulers from PHY scheduler list  to LOG one */
    nbNodeMax = MIN(src_scheduler_list->nbNodeMax, dst_scheduler_list->nbNodeMax);
    memcpy(dst_schedulerNode, src_schedulerNode, nbNodeMax * sizeof(tm_sched));

    nb_node = dst_scheduler_list->nbNode;
    i = 0;

    while ((nb_node > 0) && (nbNodeMax > 0))
    {
        if (dst_schedulerNode->db_nodeId != NO_DATA)
        {
            if ((dst_schedulerNode->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) && (phy_tree != NULL))
            {
                tm_tree_get_object_shared_params(phy_tree, vport_id_x, i, TM_OBJECT_SCHEDULER, shared_params);
                dst_schedulerNode->state           = shared_params[shared_idx].state;
                if (written_to_active)
                    dst_schedulerNode->state |= (shared_params[0].state & TM_OBJECT_STATE_WRITTEN_TO_HW_BIT) ? TM_OBJECT_STATE_ACTIVE_BIT : 0;
                dst_schedulerNode->input_type      = shared_params[shared_idx].input_type;
                dst_schedulerNode->input_rl_enable = shared_params[shared_idx].input_rl_enable;
                dst_schedulerNode->connected_count = shared_params[shared_idx].connected_count;
            }

            dst_schedulerNode->state &= ~reset_bits;
            if (reset_flow)
                dst_schedulerNode->connected_count = 0;
            nb_node--;
        }
        dst_schedulerNode++;
        nbNodeMax--;
        i++;
    }

    /* Protection against implementation error */
    assert(nb_node == 0);
}

static void _tm_tree_synchronize_scheduler_mem_status(tm_tree_schedulerMem_status *src_schedulerMemStatus, tm_tree_schedulerMem_status *dst_schedulerMemStatus, int sched_context_mem_size)
{
    int       size;
    int       idx;

    /* Reset destination schedulerMemStatus */
    resetSchedulerMemory(dst_schedulerMemStatus, sched_context_mem_size);

    /* Synchronize occupancy vector and free segment pointers */
    size = MIN(src_schedulerMemStatus->id_occupancy_state.size, dst_schedulerMemStatus->id_occupancy_state.size);
    memcpy(dst_schedulerMemStatus->id_occupancy_state.occupancy, src_schedulerMemStatus->id_occupancy_state.occupancy, ((size + 31) >> 5) << 2);
    /* Update free index limits */
    idx = tm_find_first_bit(dst_schedulerMemStatus->id_occupancy_state.occupancy, 0, size, 0, 1);
    dst_schedulerMemStatus->id_occupancy_state.first_free_idx     = (idx >= 0) ? idx : size;
    idx = tm_find_first_bit(dst_schedulerMemStatus->id_occupancy_state.occupancy, size - 1, size, 1, 0);
    dst_schedulerMemStatus->id_occupancy_state.first_all_free_idx = (idx >= 0) ? idx + 1 : 0;
    update_free_segment_pointers(&dst_schedulerMemStatus->id_occupancy_state, dst_schedulerMemStatus->availUnitId, dst_schedulerMemStatus->availLength, sched_segment_size, NB_SCHED_SEG_TYPE, NULL);
}

static void _tm_tree_synchronize_input_info_list(tm_input_info_list *src_input_info_list, tm_input_info_list *dst_input_info_list, uint8_t copy_tree_params)
{
    tm_input_info *src_inputInfo = src_input_info_list->inputInfo;
    tm_input_info *dst_inputInfo = dst_input_info_list->inputInfo;
    int            nbInputMax    = dst_input_info_list->nbInputMax;
    int            nb_input_info;
    uint8_t        reset_bits    = (copy_tree_params & COPY_TREE_ACTIVE_STATE_RESET) ? (TM_OBJECT_STATE_WRITTEN_TO_HW_BIT | TM_OBJECT_STATE_ACTIVE_BIT) : 0;
    int            i;

    dst_input_info_list->nbInput = src_input_info_list->nbInput;

    /* Reset all schedulers as unused nodes */
    memset(dst_inputInfo, 0, sizeof(tm_input_info)*nbInputMax);
    for (i = 0; i < nbInputMax; i++)
        dst_inputInfo[i].object_idx  = NO_DATA;
    /* And copy input info's from PHY input info list to LOG one */
    nbInputMax = MIN(src_input_info_list->nbInputMax, dst_input_info_list->nbInputMax);
    memcpy(dst_inputInfo, src_inputInfo, nbInputMax * sizeof(tm_input_info));

    nb_input_info = dst_input_info_list->nbInput;

    while ((nb_input_info > 0) && (nbInputMax > 0))
    {
        if (dst_inputInfo->object_idx != NO_DATA)
        {
            dst_inputInfo->state &= ~reset_bits;
            nb_input_info--;
        }
        dst_inputInfo++;
        nbInputMax--;
    }

    /* Protection against implementation error */
    assert(nb_input_info == 0);
}

static void _tm_tree_synchronize_input_info_mem_status(tm_tree_inputInfoMem_status *src_inputInfoStatus, tm_tree_inputInfoMem_status *dst_inputInfoStatus, int input_info_mem_size)
{
    int size;

    /* Reset destination inputInfoStatus */
    resetInputInfoMemory(dst_inputInfoStatus, input_info_mem_size);

    /* Synchronize status4inp vector and free segment pointers */
    size = MIN(src_inputInfoStatus->size, dst_inputInfoStatus->size);
    memcpy(dst_inputInfoStatus->status4inp, src_inputInfoStatus->status4inp, size>>2);
    dst_inputInfoStatus->end4inpPtr = src_inputInfoStatus->end4inpPtr;
    assert(dst_inputInfoStatus->end4inpPtr <= size);
    updateFreeInputInfoPointers(dst_inputInfoStatus);
}

static void _tm_tree_synchronize_input_info_ptr_table(tm_tree_inp_info_ptr_tlb *src_inputInfoPtr, tm_tree_inp_info_ptr_tlb *dst_inputInfoPtr, int nb32InpPtrSeg)
{
    dst_inputInfoPtr->nb32InpPtrSeg = nb32InpPtrSeg;
    dst_inputInfoPtr->occupancy     = src_inputInfoPtr->occupancy;

    /* Reset and initialize inp_info_ptr table */
    if (dst_inputInfoPtr->inp_info_ptr != NULL)
    {
        memset(dst_inputInfoPtr->inp_info_ptr, 0xFF, dst_inputInfoPtr->nb32InpPtrSeg<<(5+1));               /* Two bytes per pointers */
        if (src_inputInfoPtr->inp_info_ptr != NULL)
        {
            nb32InpPtrSeg = MIN(dst_inputInfoPtr->nb32InpPtrSeg, src_inputInfoPtr->nb32InpPtrSeg);
            memcpy(dst_inputInfoPtr->inp_info_ptr, src_inputInfoPtr->inp_info_ptr, nb32InpPtrSeg<<(5+1));   /* Two bytes per pointers */
        }
    }
}

#if 0
static inline void _tm_tree_synchronize_object_list(tm_object_list *src_object_list, tm_object_list *dst_object_list)
{
    memcpy(dst_object_list, src_object_list, sizeof(tm_object_list));
}
#endif

static void _tm_tree_copy_tree(tm_tree *src_tree, tm_tree *dst_tree, int sched_mem_size, int input_info_mem_size, int max_nb_uwide_node, uint8_t copy_tree_params, tm_tree *phy_tree, bcmolt_vport_id_e vport_id_x)
{
    /* The complete destination tree should have been resetted (emptied) but initialized */
    dst_tree->type                = (dst_tree->type & ~TM_TREE_TYPE_AGGREGATE) | (src_tree->type & TM_TREE_TYPE_AGGREGATE);
    dst_tree->vport_id            = src_tree->vport_id;
    dst_tree->multi_root          = src_tree->multi_root;
    dst_tree->root_node_idx       = src_tree->root_node_idx;
    dst_tree->packet_shaping      = src_tree->packet_shaping;
    dst_tree->packet_overhead[0]  = src_tree->packet_overhead[0];
    dst_tree->packet_overhead[1]  = src_tree->packet_overhead[1];
    dst_tree->available_queues[0] = src_tree->available_queues[0];
    dst_tree->available_queues[1] = src_tree->available_queues[1];

    /* As the complete destination tree has been resetted, all the reset sections of the _tm_tree_synchronize_* functions could be skipped */
    _tm_tree_synchronize_queue_list           (&src_tree->queueList         , &dst_tree->queueList         , copy_tree_params   , phy_tree, vport_id_x);
    _tm_tree_synchronize_scheduler_list       (&src_tree->schedulerList     , &dst_tree->schedulerList     , copy_tree_params   , phy_tree, vport_id_x);
    _tm_tree_synchronize_scheduler_mem_status (&src_tree->schedulerMemStatus, &dst_tree->schedulerMemStatus, sched_mem_size     );
    _tm_tree_synchronize_input_info_list      (&src_tree->inputInfoList     , &dst_tree->inputInfoList     , copy_tree_params   );
    _tm_tree_synchronize_input_info_mem_status(&src_tree->inputInfoStatus   , &dst_tree->inputInfoStatus   , input_info_mem_size);
    _tm_tree_synchronize_input_info_ptr_table (&src_tree->inputInfoPtr      , &dst_tree->inputInfoPtr      , max_nb_uwide_node  );
    dst_tree->int_object_list = src_tree->int_object_list;
    dst_tree->hw_object_list  = src_tree->hw_object_list;
    src_tree->int_object_list = NULL;
    src_tree->hw_object_list  = NULL;
}

static tm_tree *_tm_tree_swap_to_logical_tree(tm_tree *tree, int *log_tree_idx,  uint8_t copy_tree_params, tm_tree *phy_tree, bcmolt_vport_id_e vport_id_x, int scratch)
{
    bcmolt_vport_id_e        vport_id        = tree->vport_id;
    egress_port_profile_id_e profile_id      = tree->profile_id;
    int                      is_ds           = tree->type & TM_TREE_TYPE_DS;
    uint32_t                 rate            = tree->port_speed;
    uint16_t                 target_pd_size  = tree->target_pd_size;
    int8_t                   packet_shaping  = tree->packet_shaping;
    int8_t                   pck_overhead[2] = { tree->packet_overhead[0], tree->packet_overhead[1]};
    bcmos_bool               is_aggregate    = (tree->type & TM_TREE_TYPE_AGGREGATE) ? BCMOS_TRUE : BCMOS_FALSE;
    uint32_t                 mem_factor      = egress_port_profile_get_mem_factor(profile_id);
    int                      sched_context_mem_size;
    int                      input_info_mem_size;
    int                      max_number_of_uwide_nodes;
    tm_tree                 *log_tree        = NULL;
    tm_tree_size_params      tree_size_params;

    *log_tree_idx = -1;;

    *log_tree_idx = _tm_tree_get_free_logical_tree_idx(is_ds, mem_factor, scratch);

    if (*log_tree_idx >= 0)
    {
        log_tree = &log_tree_list[*log_tree_idx];

        /* Allocate the logical tree to the vport and synchronize it with the physical tree */
        if (!scratch)
            port_list[vport_id].mst_tree_idx = *log_tree_idx;

        /* Get logical tree size characteristics */
        _tm_tree_get_tree_size_params(&tree_size_params, LARGE_TREE, is_ds, profile_id, vport_id);

        /* Logical tree reset */
        _tm_tree_reset_tree(log_tree, &tree_size_params, profile_id, rate, target_pd_size, packet_shaping, pck_overhead, is_aggregate);

        sched_context_mem_size    = tree_size_params.number_of_node_units << GSU_SCHED_CONTEXT_UNIT_LOG2;
        input_info_mem_size       = tree_size_params.number_of_inputs * sizeof(gsu_input_info_t);
        max_number_of_uwide_nodes = tree_size_params.number_of_uwide_nodes;

        assert(log_tree->profile_id               == tree->profile_id    );
        assert(log_tree->port_speed               == tree->port_speed    );
        assert(log_tree->target_pd_size           == tree->target_pd_size);
        assert(log_tree->schedulerList.nbNodeMax  == get_number_of_reduced_nodes(egress_port_profile_get_node_context_size(profile_id)));
        assert(log_tree->inputInfoList.nbInputMax == get_number_of_input_info(egress_port_profile_get_input_info_size(profile_id))     );
        assert(sched_context_mem_size             == egress_port_profile_get_node_context_size(profile_id));
        assert(input_info_mem_size                == egress_port_profile_get_input_info_size(profile_id));
        assert(max_number_of_uwide_nodes          == (is_ds ? MAX_WIDE_UWIDE_NODE_DS : MAX_WIDE_UWIDE_NODE_US));

        _tm_tree_copy_tree(tree, log_tree, sched_context_mem_size, input_info_mem_size, max_number_of_uwide_nodes, copy_tree_params, phy_tree, vport_id_x);
    }

    return log_tree;
}

static tm_tree *_tm_tree_swap_to_physical_tree(tm_tree *tree)
{
    bcmolt_vport_id_e        vport_id   = tree->vport_id;
    int                      phy_tree_idx;
    int                      log_tree_idx;
    tm_tree                 *phy_tree   = NULL;
    int                      sched_context_mem_size;
    int                      input_info_mem_size;
    int                      max_number_of_uwide_nodes;

    if ((vport_id == VPORT_ID_NONE)                      ||
        (port_list[vport_id].prv_tree_idx == NO_DATA_1B) ||
        (port_list[vport_id].mst_tree_idx == NO_DATA_1B) ||
        (tree->type & TM_TREE_TYPE_PHY)
       )
        return phy_tree;

    phy_tree_idx = port_list[vport_id].prv_tree_idx;
    log_tree_idx = port_list[vport_id].mst_tree_idx;

    phy_tree = &phy_tree_list[phy_tree_idx];

    /* Synchronize physical tree to logical one */
    sched_context_mem_size    = phy_tree->schedulerMemStatus.id_occupancy_state.size << GSU_SCHED_CONTEXT_UNIT_LOG2;
    input_info_mem_size       = phy_tree->inputInfoStatus.size * sizeof(gsu_input_info_t);
    max_number_of_uwide_nodes = phy_tree->inputInfoPtr.nb32InpPtrSeg;

    _tm_tree_empty_tree(phy_tree);
    _tm_tree_copy_tree(tree, phy_tree, sched_context_mem_size, input_info_mem_size, max_number_of_uwide_nodes, 0, NULL, -1);

    /* Empty and release logical tree - Action only on internal structures ==> No modification to the HW */
    _tm_tree_empty_tree(tree);
    _tm_tree_release_logical_tree_idx(log_tree_idx);

    port_list[vport_id].mst_tree_idx = NO_DATA_1B;

    return phy_tree;
}
#endif

#ifndef ONU
static void _tm_tree_get_tree_size_params(tm_tree_size_params *tree_size_params, int tree_size, int is_ds, egress_port_profile_id_e profile_id, uint32_t vport_id)
{
    tree_size_params->number_of_queues_qm_ds = egress_port_profile_get_num_ds_qm_queues(profile_id);
    tree_size_params->number_of_queues_qm_us = egress_port_profile_get_num_us_qm_queues(profile_id);

    if (tree_size == SMALL_TREE)
    {
        tree_size_params->number_of_node_units       = tree_small_nb_objects[is_ds].number_of_node_units;
        tree_size_params->number_of_queues           = tree_small_nb_objects[is_ds].number_of_queues;
        tree_size_params->number_of_inputs           = tree_small_nb_objects[is_ds].number_of_inputs;
        tree_size_params->number_of_uwide_nodes      = tree_small_nb_objects[is_ds].number_of_uwide_nodes;
        tree_size_params->number_of_queues_qm_ds_int = MIN(tree_size_params->number_of_queues_qm_ds, tree_size_params->number_of_queues >> 1);
        tree_size_params->number_of_queues_qm_us_int = MIN(tree_size_params->number_of_queues_qm_us, tree_size_params->number_of_queues >> 1);

    }
    else
    {
        if (profile_id == EGRESS_PORT_PROFILE_UNUSED)
        {
            tree_size_params->number_of_node_units   = get_number_of_node_segments(get_context_size_per_gsu_in_bytes   (is_ds));
            tree_size_params->number_of_queues       = get_number_of_queue_data   (get_queue_data_size_per_gsu_in_bytes(is_ds));
            tree_size_params->number_of_inputs       = get_number_of_input_info   (get_input_info_size_per_gsu_in_bytes(is_ds));
        }
        else
        {
            tree_size_params->number_of_node_units   = get_number_of_node_segments(egress_port_profile_get_node_context_size(profile_id));
            tree_size_params->number_of_queues       = get_number_of_queue_data(egress_port_profile_get_queue_data_size(profile_id));
            tree_size_params->number_of_inputs       = get_number_of_input_info(egress_port_profile_get_input_info_size(profile_id));
        }
        tree_size_params->number_of_uwide_nodes      = is_ds ? MAX_WIDE_UWIDE_NODE_DS : MAX_WIDE_UWIDE_NODE_US;
        tree_size_params->number_of_queues_qm_ds_int = tree_size_params->number_of_queues_qm_ds;
        tree_size_params->number_of_queues_qm_us_int = tree_size_params->number_of_queues_qm_us;
    }

    /* Validation */
    assert((tree_size_params->number_of_queues_qm_ds_int + tree_size_params->number_of_queues_qm_us_int) <= tree_size_params->number_of_queues);
}
#else
static void _tm_tree_get_tree_size_params(tm_tree_size_params *tree_size_params, int tree_size, int is_ds, egress_port_profile_id_e profile_id, uint32_t vport_id)
{
    tree_size_params->number_of_queues_qm_ds     = egress_port_profile_get_num_ds_qm_queues(vport_id);
    tree_size_params->number_of_queues_qm_us     = egress_port_profile_get_num_us_qm_queues(vport_id);
    tree_size_params->number_of_node_units       = get_number_of_node_segments(get_context_size_per_gsu_in_bytes   (is_ds));
    tree_size_params->number_of_queues           = get_number_of_queue_data   (get_queue_data_size_per_gsu_in_bytes(is_ds));
    tree_size_params->number_of_inputs           = get_number_of_input_info   (get_input_info_size_per_gsu_in_bytes(is_ds));
    tree_size_params->number_of_uwide_nodes      = is_ds ? MAX_WIDE_UWIDE_NODE_DS : MAX_WIDE_UWIDE_NODE_US;
    tree_size_params->number_of_queues_qm_ds_int = tree_size_params->number_of_queues_qm_ds;
    tree_size_params->number_of_queues_qm_us_int = tree_size_params->number_of_queues_qm_us;

    /* Validation */
    assert((tree_size_params->number_of_queues_qm_ds_int + tree_size_params->number_of_queues_qm_us_int) <= tree_size_params->number_of_queues);

    /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: [size:is_ds:prof] = [ %2d %2d %2d ] - #[node_units:q:qm_ds:qm_us:qm_ds_i:qm_us_i:inp:uw] = [ %4d %4d %4d %4d %4d %4d %4d %4d ]\n",
                __FUNCTION__, tree_size, is_ds, (int)profile_id,
                tree_size_params->number_of_node_units, tree_size_params->number_of_queues, tree_size_params->number_of_queues_qm_ds, tree_size_params->number_of_queues_qm_us,
                tree_size_params->number_of_queues_qm_ds_int, tree_size_params->number_of_queues_qm_us_int, tree_size_params->number_of_inputs, tree_size_params->number_of_uwide_nodes); */
}
#endif

#ifndef ONU
bcmos_errno tm_tree_create_logical_tree(bcmolt_vport_id_e vport_id, const bcmolt_rdp_port_cfg_data *data, bcmos_bool is_own_tree)
{
    tm_tree                 *tree;
    egress_port_profile_id_e profile_id   = data_path_get_profile_id_by_vport_id_and_port_speed(vport_id, data->port_speed, data->tm_resources_factor);
    int                      is_ds        = (IS_PROTECTION_PON_VPORT(vport_id)) ? 1 : 0;
    uint8_t                 *tree_idx     = is_own_tree ? &port_list[vport_id].prv_tree_idx : &port_list[vport_id].mst_tree_idx;
    uint32_t                 mem_factor   = egress_port_profile_get_mem_factor(profile_id);
    bcmos_bool               is_aggregate = (IS_SYSPORT_VPORT(vport_id) || data->enable_large_queue_dwrr_group) ? BCMOS_TRUE : BCMOS_FALSE;
    int                      log_tree_idx;

    if (*tree_idx != NO_DATA_1B)
        return BCM_ERR_PARM;

    log_tree_idx = _tm_tree_get_free_logical_tree_idx(is_ds, mem_factor, 0);
    if (log_tree_idx < 0)
        return BCM_ERR_PARM;

    /* Allocate the logical tree to the vport */
    tree             = &log_tree_list[log_tree_idx];
    tree->vport_id   = vport_id;
    tree->multi_root = IS_MULTI_ROOT(vport_id);
    *tree_idx        = log_tree_idx;

    uint32_t                 rate            = tm_tree_get_port_rate(data->port_speed);
    uint16_t                 target_pd_size  = data_path_get_port_target_pd_size(vport_id, data->port_speed);
    int8_t                   packet_shaping  = 0;
    int8_t                   pck_overhead[2] = { (int8_t)data->pck_mode_ovh, PACKET_OVH_UNDEFINED};
    tm_tree_size_params      tree_size_params;

    if (data->pck_mode_ovh == TM_PCK_MODE_OVH_PACKET_MODE)
    {
        packet_shaping  = 1;
        pck_overhead[0] = PACKET_OVH_UNDEFINED;
    }

    /* Get tree characteristics and reset it */
    _tm_tree_get_tree_size_params(&tree_size_params, LARGE_TREE, is_ds, profile_id, vport_id);
    _tm_tree_reset_tree(tree, &tree_size_params, profile_id, rate, target_pd_size, packet_shaping, pck_overhead, is_aggregate);

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_create_logical_tree  : vport_id=%d is_lag=%d is_prot=%d tree_idx[prv:mst] = [ %3d %3d ]\n",vport_id,IS_LAG_VPORT(vport_id),IS_PROTECTION_VPORT(vport_id),port_list[vport_id].prv_tree_idx, port_list[vport_id].mst_tree_idx);

    return BCM_ERR_OK;
}

bcmos_errno tm_tree_remove_logical_tree(bcmolt_vport_id_e vport_id, bcmos_bool is_own_tree)
{
    tm_tree *tree;
    uint8_t *tree_idx = is_own_tree ? &port_list[vport_id].prv_tree_idx : &port_list[vport_id].mst_tree_idx;

    if ((*tree_idx == NO_DATA_1B) ||                         /* Port does not have a logical tree */
        (log_tree_list[*tree_idx].vport_id != vport_id)      /* Port is a member of a group => the logical tree points to the group master tree */
       )
        return BCM_ERR_PARM;

    tree = &log_tree_list[*tree_idx];

    if (!tree->multi_root && (tree->root_node_idx != NO_DATA) && (tree->schedulerList.schedulerNode[tree->root_node_idx].state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT))
        return BCM_ERR_PARM;                                    /* Tree not empty */

    /* Empty and release logical tree - Action only on internal structures ==> No modification to the HW */
    _tm_tree_empty_tree(tree);
    _tm_tree_release_logical_tree_idx(*tree_idx);
    *tree_idx = NO_DATA_1B;

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_remove_logical_tree  : vport_id=%d log_tree_idx=%d\n",vport_id,*tree_idx);

    return BCM_ERR_OK;
}

bcmos_bool tm_tree_is_member_vport_compatible(bcmolt_vport_id_e parent_vport_id, bcmolt_vport_id_e vport_id)
{
    bcmos_bool is_compatible = BCMOS_TRUE;
    tm_tree   *parent_tree   = tm_tree_get_tree_by_vport_id(parent_vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_tree   *tree          = tm_tree_get_tree_by_vport_id(vport_id       , DEFAULT_TREE, BCMOS_FALSE);

    if (   ((parent_tree == NULL) || (tree == NULL))
/*        || !_tm_tree_is_default_tree(tree)   */
        || ((tree->type & TM_TREE_TYPE_DS) != (parent_tree->type & TM_TREE_TYPE_DS))
        || (tree->profile_id     != parent_tree->profile_id)
        || (tree->port_speed     != parent_tree->port_speed)
        || (!tree->multi_root && (tree->root_node_idx == NO_DATA))
        || (!tree->multi_root && (tree->root_node_idx != parent_tree->root_node_idx))
        || (tree->packet_shaping != parent_tree->packet_shaping))
        is_compatible = BCMOS_FALSE;

    return is_compatible;
}
#endif

int tm_tree_create_trees(void)
{
    int      rc = NO_ERROR;

    uint8_t  number_of_trees[2][2] = {{get_num_us_gsus(), get_num_ds_gsus()},   /* Number of Physical trees[US:DS] */
                                      {NB_LOG_TREE_US   , NB_LOG_TREE_DS   }};  /* Number of Logical  trees[US:DS] */
    int      nb_trees[2];
    int      num_trees;
    int      is_ds;
    uint8_t  type;
    int      size;
    int      vport_id;
    int      tree_idx;
    int      i, j;

#ifdef ONU
    egress_port_profile_id_e profile_id   = (egress_port_profile_id_e)0;
#else
    egress_port_profile_id_e profile_id   = EGRESS_PORT_PROFILE_UNUSED;
#endif
    tm_tree_size_params      tree_size_params;
    tm_tree                 *tree_list;
    tm_tree                 *tree;
    char                     tree_name[20];
    char                     tm_tree_log_id[32];
    int                      tree_size[2] = {SMALL_TREE, LARGE_TREE};           /* 0: Physical trees - 1: Logical trees */

    uint32_t number_of_nodes[2]        = {0, 0};
    uint32_t number_of_queues[2]       = {0, 0};
    uint32_t number_of_inputs[2]       = {0, 0};
    uint32_t number_of_uwide_nodes[2]  = {0, 0};
    uint32_t node_occupancy_length[2]  = {0, 0};
    uint32_t queue_occupancy_length[2] = {0, 0};
    uint32_t num_queues_qm_ds[2]       = {0, 0};

    tm_sched*      *tree_sched_node;
    uint32_t*      *tree_sched_mem_id_occup;
    tm_input_info* *tree_input_info;
    uint8_t*       *tree_input_info_status_4inputs;
    uint16_t*      *tree_input_info_tbl_ptr;
    tm_queue*      *tree_queue_data;
    uint32_t*      *tree_queue_mem_occup;

    /* Allocate port memory and make default initialization */
    port_list = (tm_port*) bdmf_calloc(NUM_VPORTS*sizeof(tm_port));
    memset(port_list, NO_DATA_1B, NUM_VPORTS*sizeof(tm_port));

    /* Allocate hw info and tree memory and reset structures */
    nb_trees[0]   = number_of_trees[0][0]+number_of_trees[0][1];        /* Physical trees */
    nb_trees[1]   = number_of_trees[1][0]+number_of_trees[1][1];        /* Logical  trees */
    hw_info_list  = (tm_hw_info*)bdmf_calloc(nb_trees[0]*sizeof(tm_hw_info));
    phy_tree_list = (tm_tree*)   bdmf_calloc(nb_trees[0]*sizeof(tm_tree));
    log_tree_list = (tm_tree*)   bdmf_calloc(nb_trees[1]*sizeof(tm_tree));

    memset(hw_info_list , 0, nb_trees[0]*sizeof(tm_hw_info));
    memset(phy_tree_list, 0, nb_trees[0]*sizeof(tm_tree));
    memset(log_tree_list, 0, nb_trees[1]*sizeof(tm_tree));

    /* Initialize object_list_ressource structure */
    memset(&object_list_ressource, 0, sizeof(tm_object_list_ressource));
    object_list_ressource.nb = OBJECT_LIST_NUM;
    bdmf_fastlock_init(&object_list_lock);

    /************************************************************************/
    /* Reset tree vport_id field and Allocate right value to Physical trees */
    /************************************************************************/
    for (j = 0; j < 2; j++) /* Iterate over PHYSICAL(0) and LOGICAL(1) trees */
    {
        tree_list = j ? log_tree_list : phy_tree_list;
        for (i = 0; i < nb_trees[j]; i++)
            tree_list[i].vport_id = VPORT_ID_NONE;
    }
    for (vport_id = 0; rc == NO_ERROR && vport_id < NUM_VPORTS; vport_id++)
    {
        if (IS_PHY_VPORT(vport_id))
        {
            tree_idx = data_path_get_gsu_id_by_vport_id(vport_id);
            if (tree_idx == INVALID_GSU_ID)
                continue;
            port_list[vport_id].prv_tree_idx = tree_idx;
            phy_tree_list[tree_idx].vport_id = vport_id;
            if (IS_MULTI_ROOT(vport_id))
                phy_tree_list[tree_idx].multi_root   = BCMOS_TRUE;
            /* BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: vport_id[%3d] <==> phy_tree[%3d]\n",  __FUNCTION__, vport_id, tree_idx); */
        }
    }

    /**************************************************/
    /* Internal memory reservation for Physical trees */
    /**************************************************/
    /*****************************************************************************************************************************************************************************************/
    /* tm_tree_create_trees: is_ds = 0  -  number_of_trees[0][0] = 32  max#[nodes:queues:inputs] = [   320:   512:  3072]  #egress = 4 [nodes:queues:inputs]_gsu    = [    10:    16:    96] */
    /* tm_tree_create_trees: is_ds = 1  -  number_of_trees[0][1] = 32  max#[nodes:queues:inputs] = [   320:   512:  3072]  #egress = 4 [nodes:queues:inputs]_gsu    = [    10:    16:    96] */
    /*****************************************************************************************************************************************************************************************/
    for (j = 0; j < 2; j++) /* Iterate over PHYSICAL(0) and LOGICAL(1) trees */
    {
        int total_nodes[2]       = {0, 0};
        int total_queues[2]      = {0, 0};
        int total_inputs[2]      = {0, 0};
        int total_node_occup[2]  = {0, 0};
        int total_queue_occup[2] = {0, 0};
        int total_uwide_nodes[2] = {0, 0};

        if (j == 0)
        {
            tree_list = phy_tree_list;
            sprintf(tree_name,"%s","tm_tree_phy_");
        }
        else
        {
            tree_list = log_tree_list;
            sprintf(tree_name,"%s","tm_tree_log_");

            /* Initialize Logical tree resources */
            log_tree_ressource.nb_tree      = nb_trees[j];
            log_tree_ressource.occupancy[0] = 0;
            log_tree_ressource.occupancy[1] = 0;
            log_tree_ressource.occupancy[2] = 0;
            log_tree_ressource.tree_list    = log_tree_list;
        }

        size = tree_size[j];

        tree_sched_node                = &drv_sched_node[j][0];
        tree_sched_mem_id_occup        = &drv_sched_mem_id_occup[j][0];
        tree_input_info                = &drv_input_info[j][0];
        tree_input_info_status_4inputs = &drv_input_info_status_4inputs[j][0];
        tree_input_info_tbl_ptr        = &drv_input_info_tbl_ptr[j][0];
        tree_queue_data                = &drv_queue_data[j][0];
        tree_queue_mem_occup           = &drv_queue_mem_occup[j][0];

        /***************************************************************************************************************/
        /* Reservation of the total memory space needed for the internal tree structures of all Physical/Logical trees */
        /***************************************************************************************************************/
        for (is_ds = 0; is_ds < 2; is_ds++) /* Iterate over US = 0, DS = 1 */
        {
            num_trees = number_of_trees[j][is_ds];

            if (num_trees > 0)
            {
            /* Get tree size characteristics */
            _tm_tree_get_tree_size_params(&tree_size_params, size, is_ds, profile_id, VPORT_ID_NONE);

            number_of_nodes[is_ds]        = tree_size_params.number_of_node_units / nodeSize[REDUCED_NODE];
            number_of_queues[is_ds]       = tree_size_params.number_of_queues;
            number_of_inputs[is_ds]       = tree_size_params.number_of_inputs;
            number_of_uwide_nodes[is_ds]  = tree_size_params.number_of_uwide_nodes;
            node_occupancy_length[is_ds]  = (((tree_size_params.number_of_node_units + 31) >> 5)    );
            queue_occupancy_length[is_ds] = (((tree_size_params.number_of_queues     + 31) >> 5) + 1);  /* +1: queue occupancy vector is splitted in two part (us & ds) */
            num_queues_qm_ds[is_ds]       = tree_size_params.number_of_queues_qm_ds_int;

            BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: size = %1d : is_ds = %1d  -  number_of_trees = %2d  gsu#[nodes:queues:inputs:uwide] = [%6d:%6d:%6d:%6d]  length:node[occup] = [%6d]  queue[occup] = [%6d]\n",
                        __FUNCTION__,
                        size,is_ds,num_trees,
                        number_of_nodes[is_ds],number_of_queues[is_ds],number_of_inputs[is_ds],number_of_uwide_nodes[is_ds],
                        node_occupancy_length[is_ds],queue_occupancy_length[is_ds]);

            tree_sched_node[is_ds]                = (tm_sched*)      bdmf_calloc(num_trees * number_of_nodes[is_ds]            * sizeof(tm_sched));
            tree_sched_mem_id_occup[is_ds]        = (uint32_t*)      bdmf_calloc(num_trees * node_occupancy_length[is_ds]      * sizeof(uint32_t));
            tree_input_info[is_ds]                = (tm_input_info*) bdmf_calloc(num_trees * number_of_inputs[is_ds]           * sizeof(tm_input_info));
            tree_input_info_status_4inputs[is_ds] = (uint8_t*)       bdmf_calloc(num_trees * number_of_inputs[is_ds]      /  4 * sizeof(uint8_t ));
            tree_input_info_tbl_ptr[is_ds]        = (uint16_t*)      bdmf_calloc(num_trees * number_of_uwide_nodes[is_ds] * 32 * sizeof(uint16_t));
            tree_queue_data[is_ds]                = (tm_queue*)      bdmf_calloc(num_trees * number_of_queues[is_ds]           * sizeof(tm_queue));
            tree_queue_mem_occup[is_ds]           = (uint32_t*)      bdmf_calloc(num_trees * queue_occupancy_length[is_ds]     * sizeof(uint32_t));
            }
        }

        /********************************************************************************************************************************/
        /* Allocation of individual memory space to each Physical/Logical tree depending on their max size characteristics (Short/Long) */
        /********************************************************************************************************************************/
        for (i = 0; i < nb_trees[j]; i++)
        {
            tree = &tree_list[i];
            snprintf(tm_tree_log_id, sizeof(tm_tree_log_id), "%s%u", tree_name,i);
            tree->log_id = bcm_dev_log_id_register(tm_tree_log_id, TM_TREE_DEFAULT_LOG_LEVEL, DEV_LOG_ID_TYPE_BOTH);    /* Print and save */
        }

        if (j == 0)
        {
            /* Physical trees - Init persistent hardware base pointers for all GSUs/trees first - queueList base addresses in driver structure below rely on it */
            rc = rc ? rc : _tm_tree_compute_hw_cfg(hw_info_list);
        }

        for (i = 0; rc == NO_ERROR && i < nb_trees[j]; i++)
        {
            tree  = &tree_list[i];

            if (j == 0)
            {
                /* Physical trees */
                is_ds            = GET_GSU_IS_DS(i);
                type             = TM_TREE_TYPE_PHY | is_ds;
            }
            else
            {
                /* Logical  trees */
                is_ds            = (i >= number_of_trees[j][0]);
                type             = is_ds;
            }

            tree->type       = type;

            _tm_tree_init_tree(tree,
                               &(tree_queue_data[is_ds]                 [total_queues[is_ds]          ]),
                               &(tree_queue_mem_occup[is_ds]            [total_queue_occup[is_ds]     ]),
                               &(tree_queue_mem_occup[is_ds]            [total_queue_occup[is_ds] + ((num_queues_qm_ds[is_ds] + 31) >> 5)]),
                               &(tree_sched_node[is_ds]                 [total_nodes[is_ds]           ]),
                               &(tree_sched_mem_id_occup[is_ds]         [total_node_occup[is_ds]      ]),
                               &(tree_input_info[is_ds]                 [total_inputs[is_ds]          ]),
                               &(tree_input_info_status_4inputs[is_ds]  [total_inputs[is_ds]      /  4]),
                               &(tree_input_info_tbl_ptr[is_ds]         [total_uwide_nodes[is_ds] * 32]));

            total_nodes[is_ds]       += number_of_nodes[is_ds];
            total_queues[is_ds]      += number_of_queues[is_ds];
            total_inputs[is_ds]      += number_of_inputs[is_ds];
            total_node_occup[is_ds]  += node_occupancy_length[is_ds];
            total_queue_occup[is_ds] += queue_occupancy_length[is_ds];
            total_uwide_nodes[is_ds] += number_of_uwide_nodes[is_ds];

            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_init_tree   : tree[%3d].[vp_id:type] = [ %3d 0x%02x ]  #[node:queue:input] = [ %4d %4d %4d ]  node[occup] = [ %4d ] [CntxtUnit]  #Qqm[us:ds:Qoccup] = [ %4d %4d %4d ] [#Q] - No reset!\n",
                       i,tree->vport_id,tree->type,number_of_nodes[is_ds],number_of_queues[is_ds],number_of_inputs[is_ds],node_occupancy_length[is_ds]<<5,0,num_queues_qm_ds[is_ds],queue_occupancy_length[is_ds]<<5);
        }
    }

    return rc;
}

int tm_tree_set_pck_overhead(uint32_t vport_id, int8_t packet_overhead, int idx)
{
    bcmolt_vport_id_e      vport[MAX_NUM_MEMBERS];
    uint32_t               nb_vport;
    tm_hw_info            *hw_info;
    tm_tree               *tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    int                    n;

    if (tree == NULL)
    {
        BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: vport_id[%3d] packet_overhead = %3d - No HW tree assigned\n", __FUNCTION__, vport_id, packet_overhead);
        return NO_ERROR;
    }

    if (tree == tm_tree_get_top_of_tree(tree, VPORT_ID_NONE))
    {
        data_path_get_vport_member_list(vport_id, &nb_vport, vport, BCMOS_TRUE, BCMOS_FALSE);

        for (n = 0; n < nb_vport; n++)
        {
            hw_info = tm_tree_get_hw_info_by_vport_id(vport[n]);
            if (hw_info == NULL)
                continue;

            /*bdmf_session_print(NULL, " tm_tree_set_pck_overhead  : vport_id[master:member] = [ %3d %3d ] - gsu_idx = %2d packet_overhead[%1d] = %3d\n",
                vport_id, vport[n], hw_info->gsu_idx, idx, packet_overhead); */

            drv_gsu_set_pck_overhead(hw_info->gsu_idx, packet_overhead, idx);
        }
    }
    else
    {
        tm_tree *tree_top = tm_tree_get_top_of_tree(tree, VPORT_ID_NONE);
        BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: vport_id[master:curr  ] = [ %3d %3d ] packet_overhead = %3d - Current vport_id is member of a group => No HW copy\n",
            __FUNCTION__, tree_top->vport_id, vport_id, packet_overhead);
    }

    tree->packet_overhead[idx] = packet_overhead;

    return NO_ERROR;
}

#ifdef ONU
int tm_tree_set_tree_and_hw_cfg(uint32_t vport_id, rdpa_port_type port_type, rdpa_speed_type port_speed, tm_pck_mode_ovh pck_mode_ovh)
#else
int tm_tree_set_tree_and_hw_cfg(uint32_t vport_id,                           rdpa_speed_type port_speed, uint32_t mem_factor, uint16_t max_queue_delay, bcmos_bool enable_large_queue_dwrr_group, tm_pck_mode_ovh pck_mode_ovh)
#endif
{
    int                  rc              = NO_ERROR;
    tm_hw_info          *hw_info         = tm_tree_get_hw_info_by_vport_id(vport_id);
    tm_tree             *tree            = tm_tree_get_tree_by_vport_id(vport_id, PRIVATE_TREE, BCMOS_TRUE);
#ifndef ONU
    rdpa_port_type       port_type       = data_path_vport_port_type_get(vport_id);
    bcmos_bool           is_aggregate    = (IS_SYSPORT_VPORT(vport_id) || enable_large_queue_dwrr_group) ? BCMOS_TRUE : BCMOS_FALSE;
#else
    bcmos_bool           is_aggregate    = BCMOS_FALSE;
    uint32_t             mem_factor      = 1;
    uint16_t             max_queue_delay = 0;
#endif
    uint8_t              gsu_idx;
    int                  is_ds;
    int                  tree_size;

    egress_port_profile_id_e profile_id;
    tm_tree_size_params      tree_size_params;
    uint32_t rate;
    uint16_t target_pd_size;
    int8_t   packet_shaping  = 0;
    int8_t   packet_overhead = (int8_t)pck_mode_ovh;
    int8_t   pck_overhead[2] = { packet_overhead, PACKET_OVH_UNDEFINED};
    int      pd_fifo_mem_grouping;
    int      pd_fifo_size;
    int      rnr_tx_pd_array_size;
    uint32_t max_number_of_nodes;
    uint32_t max_number_of_queues;
    uint32_t max_number_of_inputs;
    int      num_queues_qm_ds;
    int      num_queues_qm_us;
    uint32_t node_mask_length;

    if ((hw_info == NULL) || (tree == NULL)
#ifndef ONU
        || ((mem_factor != 1) && (mem_factor != 2)
#ifndef BCM6866_A0
             && (mem_factor != 4)
#endif
           )
#endif
       )
        return BCM_ERR_PARM;

    /* Validate and handle pck_mode_ovh configuration */
#ifndef ONU
#ifdef BCM6866_A0
    if ((pck_mode_ovh != TM_PCK_MODE_OVH_DEFAULT_OVH) && (pck_mode_ovh != TM_PCK_MODE_OVH_NULL_OVH))
#else
    if ((pck_mode_ovh != TM_PCK_MODE_OVH_PACKET_MODE) && ((pck_mode_ovh < TM_PCK_MODE_OVH_MIN_OVH) || (pck_mode_ovh > TM_PCK_MODE_OVH_MAX_OVH)))
#endif
#else
    if ((pck_mode_ovh != TM_PCK_MODE_OVH_DEFAULT_OVH) && ((pck_mode_ovh < TM_PCK_MODE_OVH_MIN_OVH) || (pck_mode_ovh > TM_PCK_MODE_OVH_MAX_OVH)))
#endif
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "Invalid tree pck_mode_ovh = %4d - valid range [ %4d : %4d ] + { %4d }\n", pck_mode_ovh, TM_PCK_MODE_OVH_MIN_OVH, TM_PCK_MODE_OVH_MAX_OVH, TM_PCK_MODE_OVH_PACKET_MODE);
        return BCM_ERR_PARM;
    }

    if (pck_mode_ovh == TM_PCK_MODE_OVH_PACKET_MODE)
    {
        packet_shaping  = 1;
        packet_overhead = PACKET_OVH_NULL;
        pck_overhead[0] = PACKET_OVH_UNDEFINED;
    }
#ifdef ONU
    else if (pck_mode_ovh == TM_PCK_MODE_OVH_DEFAULT_OVH)
    {
        packet_overhead = PACKET_OVH_NULL;
        pck_overhead[0] = PACKET_OVH_NULL;
    }

    /* Set port type */
    data_path_vport_port_type_set(vport_id, port_type);
#endif

    gsu_idx      = hw_info->gsu_idx;
    is_ds        = tree->type & TM_TREE_TYPE_DS;
    tree_size    = SMALL_TREE;

    if (vport_id != TMGROUP_SERVICE_Q)
    {
        hw_info->bbh_tx_chan_idx      = data_path_get_bbh_tx_chan_id_by_vport_id(vport_id);
        hw_info->bbh_tx_local_port_id = data_path_get_bbh_tx_local_port_id_by_vport_id(vport_id);
    }

    assert(port_speed != rdpa_speed_none);

#ifdef ONU
    profile_id = (egress_port_profile_id_e)0;
#else
    profile_id = data_path_get_profile_id_by_vport_id_and_port_speed(vport_id, port_speed, mem_factor);
#endif

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_set_tree_and_hw_cfg: [vport:port_speed] = [ %2d %2d ] - port_type = %2d tree[vpId:typ:profId:rootIdNb:speed:tgt_pd_siz] = [ %2d %d %d %5d %d %d ]\n",
               vport_id, port_speed, port_type, tree->vport_id, tree->type, tree->profile_id, tree->root_node_idx, tree->port_speed, tree->target_pd_size); */

    rate                 = tm_tree_get_port_rate(port_speed);
    target_pd_size       = data_path_get_port_target_pd_size(vport_id, port_speed);
    pd_fifo_mem_grouping = egress_port_profile_get_pd_fifo_mem_grouping(profile_id);
    pd_fifo_size         = egress_port_profile_get_pd_fifo_size(profile_id);
    rnr_tx_pd_array_size = egress_port_profile_get_rnr_tx_pd_array_size(profile_id);

    /* Get tree size characteristics */
    _tm_tree_get_tree_size_params(&tree_size_params, tree_size, is_ds, profile_id, vport_id);

    max_number_of_nodes  = tree_size_params.number_of_node_units / nodeSize[REDUCED_NODE];
    max_number_of_queues = tree_size_params.number_of_queues;
    max_number_of_inputs = tree_size_params.number_of_inputs;
    num_queues_qm_ds     = tree_size_params.number_of_queues_qm_ds;
    num_queues_qm_us     = tree_size_params.number_of_queues_qm_us;
    node_mask_length     = tree_size_params.number_of_node_units;

#if 0
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_set_tree_and_hw_cfg: nodeSize[REGULAR_NODE:ULTRAWIDE_NODE] = [ %d : %d ]\n", nodeSize[REGULAR_NODE], nodeSize[ULTRAWIDE_NODE]);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_set_tree_and_hw_cfg: [max_number_of_nodes:node_mask_length:max_number_of_inputs] = [ %d : %d : %d ]\n", max_number_of_nodes, node_mask_length, max_number_of_inputs);
#endif

    /* Validations */
    /* Check whether egress profile could be determined and selected port is port_speed capable */
    if (profile_id == EGRESS_PORT_PROFILE_UNUSED)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "Egress profile undetermined. Port_speed %d, mem_factor %d\n", port_speed, mem_factor);
        rc = BCM_ERR_PARM;
    }
    else if ((gsu_idx % pd_fifo_mem_grouping) != 0)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "Unsupported PD FIFO resource grouping %d for current GSU\n", pd_fifo_mem_grouping);
        rc = BCM_ERR_PARM;
    }
    else if ((((num_queues_qm_ds+num_queues_qm_us) * QM_PD_FIFO_SIZE(pd_fifo_size)) > egress_port_profile_get_pd_fifo_mem_size(profile_id))
        || (max_number_of_queues > mem_factor * get_number_of_queue_data(get_queue_data_size_per_gsu_in_bytes(is_ds)))
        || (max_number_of_nodes  > mem_factor * get_number_of_reduced_nodes(get_context_size_per_gsu_in_bytes(is_ds)))
        || (max_number_of_inputs > mem_factor * get_number_of_input_info(get_input_info_size_per_gsu_in_bytes(is_ds)))
        )
    {
#if 0
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "(num_queues_qm_ds(%d)+num_queues_qm_us(%d)) * QM_PD_FIFO_SIZE(pd_fifo_size)(%d) > egress_port_profile_get_pd_fifo_mem_size(profile_id)(%d)\n", num_queues_qm_ds, num_queues_qm_us, QM_PD_FIFO_SIZE(pd_fifo_size), egress_port_profile_get_pd_fifo_mem_size(profile_id));
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "(max_number_of_queues(%4d) > pd_fifo_mem_grouping(%d) * get_number_of_queue_data(get_queue_data_size_per_gsu_in_bytes(is_ds))(%d))\n", max_number_of_queues, pd_fifo_mem_grouping, get_number_of_queue_data(get_queue_data_size_per_gsu_in_bytes(is_ds)));
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "(max_number_of_nodes (%4d) > pd_fifo_mem_grouping(%d) * get_number_of_reduced_nodes(get_context_size_per_gsu_in_bytes(is_ds))(%d))\n", max_number_of_nodes, pd_fifo_mem_grouping, get_number_of_reduced_nodes(get_context_size_per_gsu_in_bytes(is_ds)));
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "(max_number_of_inputs(%4d) > pd_fifo_mem_grouping(%d) * get_number_of_input_info(get_input_info_size_per_gsu_in_bytes(is_ds))(%d))\n", max_number_of_inputs, pd_fifo_mem_grouping, get_number_of_input_info(get_input_info_size_per_gsu_in_bytes(is_ds)));
#endif
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "GSU memory allocation issue. num_queues_qm_ds %d num_queues_qm_us %d pd_fifo_size %d max_number_of_queues %d max_number_of_nodes %d max_number_of_inputs %d\n", num_queues_qm_ds, num_queues_qm_us, QM_PD_FIFO_SIZE(pd_fifo_size), max_number_of_queues, max_number_of_nodes, max_number_of_inputs);
        rc = BCM_ERR_PARM;
    }
    /* no root node should be connected to port */
    else if ((!tree->multi_root && (tree->root_node_idx != NO_DATA)) || (tree->multi_root && (tree->root_node_idx > 0)))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "Root node Idx/Nb %d already connected\n", tree->root_node_idx);
        rc = BCM_ERR_PARM;
    }

    if (rc == NO_ERROR)
        rc = rc ? rc : _tm_tree_set_hw_cfg(tree, num_queues_qm_ds, num_queues_qm_us, node_mask_length, pd_fifo_mem_grouping, pd_fifo_size, rnr_tx_pd_array_size, port_speed, port_type, max_queue_delay, packet_overhead);

    if (rc != NO_ERROR)
        return rc;

    /* Complete HW configuration */
    hw_info->pd_fifo_mem_grouping = pd_fifo_mem_grouping;
    hw_info->pd_fifo_size         = pd_fifo_size;
    hw_info->rnr_tx_pd_array_size = rnr_tx_pd_array_size;

    /* Internal tree initialization */
    _tm_tree_reset_tree(tree, &tree_size_params, profile_id, rate, target_pd_size, packet_shaping, pck_overhead, is_aggregate);

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_set_tree_and_hw_cfg: [pd_fifo_mem_grouping:pd_fifo_size:rnr_tx_pd_array_size] = [ %d : %d : %d ] - port_speed = %d target_pd_size = %4d pck_overhead = [ %4d : %4d ] -  avail_queues_qm[DS:US] = [ %4d : %4d ]\n",
               hw_info->pd_fifo_mem_grouping, hw_info->pd_fifo_size, hw_info->rnr_tx_pd_array_size, tree->port_speed/1000000, tree->target_pd_size,
               tree->packet_overhead[0],tree->packet_overhead[1],tree->available_queues[QM_DS], tree->available_queues[QM_US]);

    data_path_vport_port_state_set(vport_id, PORT_STATE_CONFIGURED);

    return NO_ERROR;
}

#ifndef ONU
bcmos_errno tm_tree_explicit_root_node_created(bcmolt_vport_id_e vport_id)
{
    if (vport_id >= BCMOLT_VPORT_ID_E_MAX_NUM_VPORTS)
        return BCM_ERR_OK;

    tm_tree    *tree          = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    if ((tree == NULL)                         ||
        ((tree->type & TM_TREE_TYPE_PHY) == 0) ||
        ((tree->root_node_idx != NO_DATA) && (tree->schedulerList.schedulerNode[tree->root_node_idx].state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT))
       )
        return BCM_ERR_PARM;
    else
        return BCM_ERR_OK;
}

bcmos_errno tm_tree_clear(bcmolt_vport_id_e vport_id)
{
    if (vport_id >= BCMOLT_VPORT_ID_E_MAX_NUM_VPORTS)
        return BCM_ERR_OK;

    bcmos_errno rc            = BCM_ERR_OK;
    tm_tree    *tree          = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_hw_info *hw_info;

    /* check that the root node is not connected */
    if ((tree == NULL)                         ||
        ((tree->type & TM_TREE_TYPE_PHY) == 0) ||
        ((tree->root_node_idx != NO_DATA) && (tree->schedulerList.schedulerNode[tree->root_node_idx].state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT))
       )
    {
        BCMOS_TRACE(BCMOS_TRACE_LEVEL_INFO, "FUNCTION %s: port[vport_id=%3d].tree_idx[own:mst] = [ %3d : %3d ] - tree = 0x%08x %08x\n",  __FUNCTION__,
                    vport_id, port_list[vport_id].prv_tree_idx, port_list[vport_id].mst_tree_idx, (uint32_t)(((uint64_t)tree >> 32) & 0xFFFFFFFF), (uint32_t)(((uint64_t)tree >>  0) & 0xFFFFFFFF));
        return BCM_ERR_PARM;
    }

    rc = _tm_tree_reset_hw_cfg(tree);

    if (rc == BCM_ERR_OK)
    {
        hw_info                       = tm_tree_get_hw_info(tree);
        hw_info->pd_fifo_mem_grouping = 0;
        hw_info->pd_fifo_size         = 0;
        hw_info->rnr_tx_pd_array_size = 0;
        tree->port_speed = 0;
    }

    return rc;
}
#endif

tm_tree* tm_tree_get_top_of_tree(tm_tree *tree, bcmolt_vport_id_e vport_id_x)
{
    /****************************************************************************************************/
    /* Given the current tree <*tree> return the hierarchical tree just before the tree with vport_id_x */
    /* if vport_id_x == VPORT_ID_NONE, the function return the the top of tree.                         */
    /****************************************************************************************************/
    tm_tree          *tree_top        = tree;
    bcmolt_vport_id_e vport_id        = tree->vport_id;
    bcmolt_vport_id_e vport_id_parent;

    if (vport_id == vport_id_x)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_get_top_of_tree          : tree->vport_id = %3d == %3d = vport_id_x  -  ALARM tree is already the vport_id_x one\n", vport_id, vport_id_x);
        assert(0);
        return NULL;
    }

    tree_top = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);

    do
    {
        /* Estimate next level tree */
        vport_id_parent = data_path_get_vport_id_parent(vport_id);

        if ((vport_id_parent == vport_id_x) ||
            (vport_id_parent == vport_id  )     /* Highest hierarchy reached */
           )
            break;

        /* Next tree hierarchy */
        assert(port_list[vport_id_parent].prv_tree_idx != NO_DATA_1B);
        vport_id = vport_id_parent;
        tree_top = &log_tree_list[port_list[vport_id].prv_tree_idx];

    } while (1);

#if 0
    if ((tree->vport_id != tree_top->vport_id) || (tree->type != tree_top->type))
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_get_top_of_tree          : vport_id[0:top:x] = [ %3d %3d %3d ] tree[cur:top][vId:typ] = [ %3d 0x%2x ] [%3d 0x%2x ]  -  Top of tree found\n",
                   tree->vport_id, tree_top->vport_id, vport_id_x, tree->vport_id, tree->type, tree_top->vport_id, tree_top->type);
#endif

    return tree_top;
}

/* #define SHARED_PARAMS_DBG */

int tm_tree_get_object_shared_params(tm_tree *tree, bcmolt_vport_id_e vport_id_x, int idx_hw, int object_type, tm_shared_params *shared_params)
{
    /**********************************************************************************************************/
    /* Get object shared parameters over the tree hierarchy.                                                  */
    /* Start tree hierarchy start at <*tree> up to top tree.                                                  */
    /* Shared parameter values are store in two <*shared_params> vectors:                                     */
    /*     [0]: Gather shared parameters from <*tree> up to (but excluding) tree whose vport_id == vport_id_x */
    /*     [1]: Gather shared parameters from   tree  with vport_id == vport_id_x up to top tree.             */
    /* The considered object must be present in starting <*tree>                                              */
    /* Return value is the sum of the <connected_count> over the complete tree hierarchy.                     */
    /**********************************************************************************************************/
    bcmolt_vport_id_e            vport_id = tree->vport_id;
    bcmolt_vport_id_e            vport_id_parent;
    tm_sched_list               *schedList;
    tm_queue_list               *queueList;
    tm_input_info_list          *inputInfoList;
    tm_sched                    *node;
    tm_queue                    *queue;
    tm_input_info               *input_info;
    tm_shared_params            *params   = shared_params;
    int                          idx;
#ifdef SHARED_PARAMS_DBG
    int                          i = 0;
#endif

    /* Protection against wrong use of the function */
    assert((object_type == TM_OBJECT_QUEUE) || (object_type == TM_OBJECT_SCHEDULER) || (object_type == TM_OBJECT_INPUT_INFO));

    /* Reset <shared_params> structure */
    memset(shared_params, 0, 2 * sizeof(tm_shared_params));

    while (tree != NULL)
    {
        if (tree->vport_id == vport_id_x)
        {
            params++;
#ifdef SHARED_PARAMS_DBG
            i = 10;
#endif
        }
        if (object_type == TM_OBJECT_QUEUE)
        {
            queueList = &tree->queueList;
            idx       = tm_queue_hw_idx_to_idx(queueList,idx_hw);               /* idx: Index in internal physical tree, if queue exists in the phy tree */
            if (idx != NO_DATA)
            {
                queue                    = &queueList->queueData[idx];
                params->state           |= queue->state;
                params->nb_active       += ((queue->state & TM_OBJECT_STATE_ACTIVE_BIT) ? 1 : 0);;
                params->connected_count += queue->connected_count;

#ifdef SHARED_PARAMS_DBG
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_get_shared_params #%2d: tree[vpId=%3d]->[vpId:type] = [ %3d 0x%2x ] - Queue[idx:iHw:dnId] = [ %5d %5d 0x%8x ] - [st:inp:rl:#c] = [ 0x%2x 0x%8x 0x%8x %2d ] - [ 0x%2x 0x%8x 0x%8x %2d ]tot\n",
                           i, vport_id, tree->vport_id, tree->type, idx, idx_hw, queue->db_queueId, queue->state, 0, 0, queue->connected_count, params->state, params->input_type, params->input_rl_enable, params->connected_count);
#endif
            }
        }
        else if (object_type == TM_OBJECT_SCHEDULER)
        {
            schedList = &tree->schedulerList;
            idx       = (idx_hw < schedList->nbNodeMax) ? idx_hw : NO_DATA;     /* idx: Index in internal physical tree, if scheduler exists in the phy tree */
            if (idx != NO_DATA)
            {
                node      = &schedList->schedulerNode[idx];
                params->state           |= node->state;
                params->nb_active       += ((node->state & TM_OBJECT_STATE_ACTIVE_BIT) ? 1 : 0);;
                params->input_type      |= node->input_type;
                params->input_rl_enable |= node->input_rl_enable;
                params->connected_count += node->connected_count;

#ifdef SHARED_PARAMS_DBG
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_get_shared_params #%2d: tree[vpId=%3d]->[vpId:type] = [ %3d 0x%2x ] - Node [idx:iHw:dnId] = [ %5d %5d 0x%8x ] - [st:inp:rl:#c] = [ 0x%2x 0x%8x 0x%8x %2d ] - [ 0x%2x 0x%8x 0x%8x %2d ]tot\n",
                           i, vport_id, tree->vport_id, tree->type, idx, idx_hw, node->db_nodeId, node->state, node->input_type, node->input_rl_enable, node->connected_count, params->state, params->input_type, params->input_rl_enable, params->connected_count);
#endif
            }
        }
        else if (object_type == TM_OBJECT_INPUT_INFO)
        {
            inputInfoList  = &tree->inputInfoList;
            idx            = (idx_hw < inputInfoList->nbInputMax) ? idx_hw : NO_DATA;        /* idx: Index in internal physical tree, if object exists in the phy tree */
            if (idx != NO_DATA)
            {
                input_info               = &inputInfoList->inputInfo[idx];
                params->state           |= input_info->state;
                params->nb_active       += ((input_info->state & TM_OBJECT_STATE_ACTIVE_BIT) ? 1 : 0);;

#ifdef SHARED_PARAMS_DBG
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_get_shared_params #%2d: tree[vpId=%3d]->[vpId:type] = [ %3d 0x%2x ] - Inpfo[idx:iHw:oIdx] = [ %5d %5d 0x%8x ] - [st] = [ 0x%2x ] - [ 0x%2x ]tot\n",
                           i, vport_id, tree->vport_id, tree->type, idx, idx_hw, input_info->object_idx, input_info->state, params->state);
#endif
            }
        }
#ifdef SHARED_PARAMS_DBG
        i++;
#endif

        /* Estimate next level tree */
        vport_id_parent = data_path_get_vport_id_parent(vport_id);

        if (vport_id_parent == vport_id)
            tree     = ((tree->type & TM_TREE_TYPE_PHY) && (port_list[vport_id].mst_tree_idx != NO_DATA_1B)) ? &log_tree_list[port_list[vport_id].mst_tree_idx] : NULL;
        else
        {
            assert(port_list[vport_id_parent].prv_tree_idx != NO_DATA_1B);
            vport_id = vport_id_parent;
            tree     = &log_tree_list[port_list[vport_id].prv_tree_idx];
        }
    }

    return (int)(shared_params[0].connected_count + shared_params[1].connected_count);
}

#ifndef ONU
int tm_tree_sched_change_type(tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, uint8_t type, uint8_t state, bcmos_bool shift_priority)
{
    /*********************************************************************************/
    /* Remove the scheduler whose key in the database is <rdp_sched_key>             */
    /* And create a new one with exactly the same configuration but with type <type> */
    /*********************************************************************************/

    const bcmolt_rdp_tm_sched_key *rdp_sched_key = rdp_sched_key_ext->key;
    const db_rec_rdp_tm_sched     *rdp_tm_sched;
    bcmolt_rdp_tm_sched_cfg_data   rdp_sched_cfg;
    bcmolt_rdp_tm_sched_node_type  sched_type;
    uint16_t                       actual_hw_node_id;
    bcmos_bool                     parent_type_change;
    int                            error_code;

    /* Type mapping */
    switch (type & TYPE_MASK)
    {
        case REDUCED_NODE:
            sched_type = BCMOLT_RDP_TM_SCHED_NODE_TYPE_REDUCED_NODE;
            break;
        case REGULAR_NODE:
            sched_type = BCMOLT_RDP_TM_SCHED_NODE_TYPE_REGULAR_NODE;
            break;
        case WIDE_NODE:
            sched_type = BCMOLT_RDP_TM_SCHED_NODE_TYPE_WIDE_NODE;
            break;
        default: /* ULTRAWIDE_NODE */
            sched_type = (state & TM_OBJECT_STATE_GENERIC_TYPE_BIT) ? BCMOLT_RDP_TM_SCHED_NODE_TYPE_GENERIC_NODE : BCMOLT_RDP_TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE;
            break;
    }

    /* Retrieve in the database the scheduler config data */
    rdp_tm_sched = db_open_read_rdp_tm_sched(rdp_sched_key->port_type, rdp_sched_key->port_index, rdp_sched_key->node_id, rdp_sched_key->subnode_id);
    memcpy(&rdp_sched_cfg, &rdp_tm_sched->cfg, sizeof(bcmolt_rdp_tm_sched_cfg_data));
    db_close_read_rdp_tm_sched(rdp_tm_sched);

    /* Remove the scheduler */
    error_code = tm_tree_sched_remove_entry(tree, rdp_sched_key_ext, &parent_type_change);
    if (error_code)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_change_type     : Node [idx:dnId:typ:nId] = [       0x%7x 0x   %4d ] - DB type = %2d  error_code = 0x%3x- ALARM while removing scheduler\n",
                   rdp_sched_key->node_id,rdp_sched_cfg.hw_node_id,rdp_sched_cfg.sched_type,error_code);
        return error_code;
    }

    /* Create the scheduler back with the new type */
    rdp_sched_cfg.sched_type = sched_type;
    error_code = tm_tree_sched_create_entry(tree, rdp_sched_key_ext, &rdp_sched_cfg, state, shift_priority, &actual_hw_node_id, &parent_type_change);
    assert(parent_type_change == BCMOS_FALSE);  /* New connection should not trigger a parent type change as the new connection replaces the removed one realized by tm_tree_sched_remove_entry() (not followed by potential parent type change) */
    if (error_code)
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_change_type     : Node [idx:dnId:typ:nId] = [       0x%7x 0x   %4d ] - DB type = %2d  error_code = 0x%3x- ALARM while creating scheduler\n",
                   rdp_sched_key->node_id,actual_hw_node_id,rdp_sched_cfg.sched_type,error_code);

    return error_code;
}
#endif

static bcmos_bool _tm_sched_is_priority_valid(tm_sched *node, tm_priority priority)
{
    uint8_t             node_type        =  node->type & TYPE_MASK;
    uint8_t             config_group     =  node->config & TM_SCHED_CONFIG_GROUP_MASK;
    tm_input_group_cfg *group_cfg        = &node->group_cfg;
    int                 nb_inputs_reg[4] = { 32, 8, 16, 32};
    int                 nb_inputs;

    if ((priority < TM_SCHED_PARAMS_PRIORITY_MIN) ||
        (priority > TM_SCHED_PARAMS_PRIORITY_MAX) ||
        ((node_type == REDUCED_NODE) && (priority != RDP_TM_SCHED_PRIORITY_DWRR0) && (priority != RDP_TM_SCHED_PRIORITY_DWRR1))
       )
        return BCMOS_FALSE;

    if ((node_type == REGULAR_NODE) && (config_group != TM_SCHED_CONFIG_GROUP_COMPACT))
    {
        nb_inputs = nb_inputs_reg[(node->type >> INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK];

        if (priority < RDP_TM_SCHED_PRIORITY_DWRR0)
            return (priority < MIN(group_cfg->dwrr0_offset, nb_inputs)) ? BCMOS_TRUE : BCMOS_FALSE;

        nb_inputs -= group_cfg->dwrr0_offset;
        if (priority == RDP_TM_SCHED_PRIORITY_DWRR0)
            return (nb_inputs > 0) ? BCMOS_TRUE : BCMOS_FALSE;

        nb_inputs -= (group_cfg->sp1_offset - group_cfg->dwrr0_offset);
        if (priority < RDP_TM_SCHED_PRIORITY_DWRR1)
            return ((priority - RDP_TM_SCHED_PRIORITY_SP1_BASE) < MIN((group_cfg->dwrr1_offset - group_cfg->sp1_offset), nb_inputs)) ? BCMOS_TRUE : BCMOS_FALSE;

        nb_inputs -= (group_cfg->dwrr1_offset - group_cfg->sp1_offset);
        if (priority == RDP_TM_SCHED_PRIORITY_DWRR1)
            return (nb_inputs > 0) ? BCMOS_TRUE : BCMOS_FALSE;
    }

    return BCMOS_TRUE;
}

#define PRIORITY_UNKNOWN        -1
#define PRIORITY_SP              0
#define PRIORITY_DWRR            1

#ifdef ONU
int tm_tree_sched_validate_connection(tm_tree *tree, tm_sched *node, uint16_t *node_idx, tm_sched_params *sched_params, uint8_t src_object, uint8_t connect_port, uint8_t level, bcmos_bool *sched_type_change, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change, bcmos_bool is_new_connection)
#else
int tm_tree_sched_validate_connection(tm_tree *tree, const void *rdp_src_key, tm_sched *node, uint16_t *node_idx, tm_sched_params *sched_params, uint8_t src_object, uint8_t src_state, uint8_t connect_port, uint8_t level, bcmos_bool *sched_type_change, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change, bcmos_bool is_new_connection)
#endif
{
    /************************************************************************************************************/
    /* Validate connections to parent node <*node>                                                              */
    /* *node        : parent scheduler to which the connection described by <*priority> must be made            */
    /* *node_idx    : parent node index in the internal scheduler structure; index could change                 */
    /*              : if current node type has to be changed (Scheduler remove/create actions)                  */
    /* level        : parent node level state                                                                   */
    /*                Return error if parent node level state already set but incompatible with <level>         */
    /*                Scheduler level can have 3 states: unknown, user or aggregate                             */
    /*                    unknown   : Level not yet assigned                                                    */
    /*                    user      : Scheduler is part of a user level scheduler                               */
    /*                                This can be determined in 2 different ways:                               */
    /*                                   * Other schedulers with same node_id and different subnode_id          */
    /*                                   * First input connection to the scheduler comes from a queue           */
    /*                                     If the scheduler level not already defined by its node/subnode id's, */
    /*                                     the first connection will determine its level.                       */
    /*                    aggregate : No other scheduler with identical node_id and first connection            */
    /*                                coming from another scheduler                                             */
    /*                Important: Once a scheduler level is determined, it can NOT change.                       */
    /*                           Incompatibility with a new request will result in an error.                    */
    /* *rdp_src_key : bcmolt_rdp_tm_***_key (sched/queue) of the source object                                  */
    /************************************************************************************************************/

    tm_priority             dwrr_priority[2]   = {RDP_TM_SCHED_PRIORITY_DWRR0,  RDP_TM_SCHED_PRIORITY_DWRR1};
    tm_priority            *priority[2]        = {&sched_params[0].priority  , &sched_params[1].priority   };
    uint8_t                 output_port[2]     = {CIR_OUTPUT,EIR_OUTPUT};
    uint8_t                 node_type          = node->type   & TYPE_MASK;
    uint8_t                 group_cfg          = node->config & TM_SCHED_CONFIG_GROUP_MASK;
    uint32_t                db_nodeId          = node->db_nodeId;
    uint8_t                 node_level         = _tm_tree_get_sched_level(tree, db_nodeId, BCMOS_FALSE);
    int                     nb_input;
    int                     error_code         = TM_SCHED_NO_ERROR;
#ifndef GENERIC_SCHEDULER_V2
    tm_sched_list          *schedulerList      = &tree->schedulerList;
    uint16_t                free_idx;
    int                     port_priorities    = PRIORITY_UNKNOWN;       /* Will be set to PRIORITY_SP or PRIORITY_DWRR only if the CIR and EIR connections (when both are used) are consistent, ie both connected to SP or to DWRR */
                                                                         /* If only one output (CIR or EIR) is connected, <port_priorities> will be assigned to the type of that single connection.                                 */
    int                     port_priority;
#endif
    int                     i;

#ifdef GENERIC_SCHEDULER_V2_DBG
    char *level_label;
    char *group_label;
    tm_sched_get_state_and_group_labels(node, &level_label, &group_label);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - #dw = [ %3d %3d ] - config:state = 0x%2x 0x%2x - lvl:group = %s %s  -  Begin\n",
               *node_idx, node->db_nodeId, node->type, node->nodeId, node->dwrr_inp_count[0], node->dwrr_inp_count[1], node->config, node->state, level_label, group_label);
#endif

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - level[node:con] = [ 0x%2x 0x%2x ] - Node state = 0x%2x src_object = 0x%2x\n",
               *node_idx,node->db_nodeId,node->type,node->nodeId,node_level,level,node->state,src_object); */

    /* Default assignment */
    *sched_type_change  = BCMOS_FALSE;

    if (node_level == TM_OBJECT_STATE_USER_LEVEL)
    {
        /*************************************************************************************************************************************************************************/
        /* A previously created scheduler with unknown level state can already have a mandatory level state (TM_OBJECT_STATE_USER_LEVEL)                                         */
        /* This occurs if another scheduler has been newly created with the same node_id (but different subnode_id).                                                             */
        /* We have not adapted the level state of the first created scheduler but we do not have the choice: the level of that scheduler has to be TM_OBJECT_STATE_USER_LEVEL    */
        /* So, force that level independently on the current requested connection. Forcing the scheduler level is implemented here in order to keep a single place in the code   */
        /* where a level transition triggers a scheduler type/config change (GROUP_STATIC to GROUP_COMPACT)                                                                      */
        /*************************************************************************************************************************************************************************/
        if (level == TM_OBJECT_STATE_AGGREGATE_LEVEL)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - level[node:con] = [ 0x%2x 0x%2x ] - Node state = 0x%2x src_object = 0x%2x is_user_level = %1d - ALARM\n",
                       *node_idx,node->db_nodeId,node->type,node->nodeId,node_level,level,node->state,src_object,1);
            return TM_SCHED_STATE_ERROR;
        }
        level = TM_OBJECT_STATE_USER_LEVEL;
    }
    else if (level == TM_OBJECT_STATE_UNKNOWN_LEVEL)
    {
        /* If the connection level <level> is unknown, it means that it comes from a queue (directly or indirectly) */
        /* => Keep node level if already defined, force it to TM_OBJECT_STATE_USER_LEVEL otherwise                  */
        level = (node_level != TM_OBJECT_STATE_UNKNOWN_LEVEL) ? node_level : TM_OBJECT_STATE_USER_LEVEL;
    }

    /* The definitive level of the scheduler pointed by <*node> is now defined */

    if ((node_level != TM_OBJECT_STATE_UNKNOWN_LEVEL) && (node_level != level))         /* If scheduler level is already defined and incompatible with the new connection, reject the connection */
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - level[node:con] = [ 0x%2x 0x%2x ] - Node state = 0x%2x src_object = 0x%2x - ALARM\n",
                   *node_idx,node->db_nodeId,node->type,node->nodeId,node_level,level,node->state,src_object);
        return TM_SCHED_STATE_ERROR;
    }

#ifndef ONU
    if ((src_object == TM_OBJECT_QUEUE) && (level == TM_OBJECT_STATE_AGGREGATE_LEVEL)
        && !(tree->type & TM_TREE_TYPE_AGGREGATE)
        && !(src_state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT)
       )
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - level|(ste:obj)src = [ 0x%2x | 0x%2x %1d ] - Tree_vport:type:Node_state = [ %2d 0x%2x 0x%2x ] - No Q to AGGREGATE node - ALARM\n",
            *node_idx,node->db_nodeId,node->type,node->nodeId,level,src_state,src_object,tree->vport_id,tree->type,(node->state|level));
        return TM_SCHED_STATE_ERROR;
    }
#endif

    for (i = 0; i < 2; i++)
    {
        if (!(connect_port & output_port[i]))
            *priority[i] = RDP_TM_SCHED_PRIORITY_NO_CONNECT;
        else
        {
            if (*priority[i] == TM_SCHED_PARAMS_PRIORITY_DEFAULT)
                *priority[i]  = dwrr_priority[i];
            else if ((node->config & TM_SCHED_CONFIG_SHIFT_PRIORITY) &&
                     ((*priority[i] < RDP_TM_SCHED_PRIORITY_DWRR0) || ((RDP_TM_SCHED_PRIORITY_SP1_BASE <= *priority[i]) && (*priority[i] < RDP_TM_SCHED_PRIORITY_DWRR1)))
                    )
            {
                *priority[i] += 1;
                if ((*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) || (*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR1))
                    sched_params[i].weight = TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO;    /* Largest weight (no scaling with other dwrr inputs) in order to be the most priority input */
            }

#ifndef GENERIC_SCHEDULER_V2
            port_priority   = ((*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) || (*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR1)) ? PRIORITY_DWRR : PRIORITY_SP;
            port_priorities = ((port_priorities == PRIORITY_UNKNOWN) || (port_priorities == port_priority)) ? port_priority : PRIORITY_UNKNOWN;
#endif

            if (!_tm_sched_is_priority_valid(node, *priority[i]))
                error_code = TM_SCHED_INPUT_PRIORITY_ERROR;
        }
    }
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - priority = [ %3d : %3d ] connect_port = 0x%2x error_code = 0x%3x- Begin\n",
               node->db_nodeId,node->type,node->nodeId,*priority[0],*priority[1],connect_port,error_code); */

    /* If both CIR and EIR are connected, CIR output must have a higher priority than EIR one.                            */
    /* Moreover if parent node is enabled for PFC, CIR and EIR must have equivalent priority in their own priority group. */
    if (error_code ||
        ((connect_port == (CIR_OUTPUT | EIR_OUTPUT)) &&
         ((*priority[1] <= *priority[0]) || ((node->config & TM_SCHED_CONFIG_PFC_ENABLE) && ((*priority[0] - RDP_TM_SCHED_PRIORITY_SP0_BASE) != (*priority[1] - RDP_TM_SCHED_PRIORITY_SP1_BASE))))
        )
       )
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - connect_port = 0x%2x  priority[0:1] = [ %2d %2d ]  config = 0x%2x - error_code = %d - ALARM\n",
                   *node_idx,node->db_nodeId,node->type,node->nodeId,connect_port,*priority[0],*priority[1],node->config,error_code);
        return TM_SCHED_INPUT_PRIORITY_ERROR;
    }

#ifndef GENERIC_SCHEDULER_V2
    /* If the node level is undefined, we must set it to the provided value <level>                  */
    /* Moreover if node type is generic, we must check if effective scheduler LOTUS type is adequate */
    if (node_level == TM_OBJECT_STATE_UNKNOWN_LEVEL)
    {
        if ((node->state & TM_OBJECT_STATE_GENERIC_TYPE_BIT) && (node_type == ULTRAWIDE_NODE))
        {
            if ((level == TM_OBJECT_STATE_USER_LEVEL) || (port_priorities == PRIORITY_SP))
            {
#ifdef ONU
                /* JB FIXME - TBC - For the moment do not support scheduler type change */
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - priority = [ %3d : %3d ] - Skip type modification to 0x%2x\n",
                           *node_idx,node->db_nodeId,node->type,node->nodeId,*priority[0],*priority[1],REGULAR_NODE);

#else
                /* Change node type (from Ultra-Wide) to Regular */
                bcmolt_rdp_tm_sched_key_ext    rdp_sched_key_ext;
                bcmolt_rdp_tm_sched_key        rdp_sched_key;
                const bcmolt_rdp_tm_sched_key *sched_key;
                const bcmolt_rdp_tm_queue_key *queue_key;
                uint8_t                        state          = node->state;
                bcmos_bool                     shift_priority = (node->config & TM_SCHED_CONFIG_SHIFT_PRIORITY) ? BCMOS_TRUE : BCMOS_FALSE;

                if (src_object & TM_OBJECT_QUEUE)
                {
                    queue_key                = (const bcmolt_rdp_tm_queue_key*)rdp_src_key;
                    rdp_sched_key.port_type  = queue_key->port_type;
                    rdp_sched_key.port_index = queue_key->port_index;
                }
                else
                {
                    sched_key                = (const bcmolt_rdp_tm_sched_key*)rdp_src_key;
                    rdp_sched_key.port_type  = sched_key->port_type;
                    rdp_sched_key.port_index = sched_key->port_index;
                }
                rdp_sched_key.node_id    = (bcmolt_rdp_tm_sched_node_id   )((node->db_nodeId >> DB_SCHEDULER_NODE_ID_OFFSET) & DB_SCHEDULER_NODE_ID_MASK   );
                rdp_sched_key.subnode_id = (bcmolt_rdp_tm_sched_subnode_id)((node->db_nodeId                               ) & DB_SCHEDULER_SUBNODE_ID_MASK);

                rdp_sched_key_ext.key         = &rdp_sched_key;
                rdp_sched_key_ext.node_id_ext = TM_SCHED_GET_NODE_ID_EXT(node->db_nodeId);

                error_code = tm_tree_sched_change_type(tree, &rdp_sched_key_ext, REGULAR_NODE, state, shift_priority);
                if (error_code)
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - priority = [ %3d : %3d ] error_code = 0x%3x- ALARM while modifying type to 0x%2x\n",
                               *node_idx,node->db_nodeId,node->type,node->nodeId,*priority[0],*priority[1],error_code,REGULAR_NODE);
                    return error_code;
                }

                /* Reload (parent) node scheduler internal structure */
                *node_idx = findSchedulerNodeIdx(schedulerList,node->db_nodeId,MAX_UINT32,0,&free_idx);
                memcpy(node, &schedulerList->schedulerNode[*node_idx], sizeof(tm_sched));
#endif
            }
            else
            {
                if (port_priorities != PRIORITY_DWRR)
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - priority = [ %3d : %3d ] port_priorities = %2d error_code = 0x%3x- ALARM - Priorities incompatible with generic node\n",
                               *node_idx,node->db_nodeId,node->type,node->nodeId,*priority[0],*priority[1],connect_port,TM_SCHED_INPUT_PRIORITY_ERROR);
                    return TM_SCHED_INPUT_PRIORITY_ERROR;
                }
            }
        }

        /* Update node_type, group_cfg  and state */
        node_type    = node->type   & TYPE_MASK;
        group_cfg    = node->config & TM_SCHED_CONFIG_GROUP_MASK;
    }
#endif

    node->state |= level;

    if (node->state & TM_OBJECT_STATE_ACTIVE_BIT)
    {
        if ((group_cfg == TM_SCHED_CONFIG_GROUP_COMPACT) && is_new_connection)
            return TM_SCHED_CONNECTION_ERROR;           /* Interdiction to modify Input Info data associated to active flow (need GSU freeze/unfreeze functionality) */
    }
    else if ((node_type == REGULAR_NODE) && (group_cfg == TM_SCHED_CONFIG_GROUP_NO_SELECTION))
        group_cfg = (level == TM_OBJECT_STATE_USER_LEVEL) ? TM_SCHED_CONFIG_GROUP_COMPACT : TM_SCHED_CONFIG_GROUP_STATIC;       /* User level Regular scheduler has a compact input group */

#if 0
    if (node_level == TM_OBJECT_STATE_UNKNOWN_LEVEL)
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - state = 0x%2x (lvl=0x%2x) config = 0x%2x (group_cfg=0x%2x) - Define node level\n",
                   *node_idx,node->db_nodeId,node->type,node->nodeId,node->state,level,node->config,group_cfg);
#endif

    /* Scheduler level and group_cfg are definitively set */
    assert((group_cfg != TM_SCHED_CONFIG_GROUP_COMPACT) || (level == TM_OBJECT_STATE_USER_LEVEL));

    /* Estimate and potentially adapt scheduler Input Info segment lengths */
    if (node_type == REDUCED_NODE)
    {
        /**************************************************************************************************************/
        /* REDUCED node has only 2 inputs in total, both in DWRR0 group.                                              */
        /* The Input Info segment assignment is made at the first input connection.                                   */
        /* At first connection, we must thus know the maximum number of connected inputs the node will have (1 or 2). */
        /* For that purpose, priority can be RDP_TM_SCHED_PRIORITY_DWRR0 or RDP_TM_SCHED_PRIORITY_DWRR1 even if input */
        /* will always be connected to DWRR0. It gives information about the maximum number of inputs.                */
        /* RDP_TM_SCHED_PRIORITY_DWRR0: 1 input - RDP_TM_SCHED_PRIORITY_DWRR1: 2 inputs                               */
        /* Once defined, the maximum number of inputs can not be modified.                                            */
        /**************************************************************************************************************/
        nb_input = (connect_port == (CIR_OUTPUT | EIR_OUTPUT)) ? 2 : 1;     /* Check number of connections */
        for (i = 0; i < 2; i++)
        {
            if (*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR1)                     /* Flag to force 2 inputs */
            {
                nb_input = 2;
                *priority[i] = RDP_TM_SCHED_PRIORITY_DWRR0;
            }
        }
        if (node->type == REDUCED_NODE)                                                 /* Input Info segment size is not yet defined ==> Selection can be made */
            node->type |= (nb_input << INP_PTR1_SIZE_SHIFT);
        else if (nb_input > ((node->type >> INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK)) /* Input Info segment size is already defined and not compatible with requested connections */
            return TM_SCHED_INPUT_PRIORITY_ERROR;
    }

    if (group_cfg == TM_SCHED_CONFIG_GROUP_COMPACT)         /* Only regular node can be compact */
    {
        if ((node->config & TM_SCHED_CONFIG_GROUP_MASK) != TM_SCHED_CONFIG_GROUP_COMPACT)
        {
            /* Change scheduler group config to compact */
            node->config = TM_SCHED_CONFIG_GROUP_COMPACT | (node->config & ~TM_SCHED_CONFIG_GROUP_MASK);
            tm_tree_sched_opt_group_config(tree, node, new_inp4_seg, input_info_mem_change);
        }

        error_code = tm_tree_sched_set_group_config(tree, node, priority, new_inp4_seg, input_info_mem_change);
    }
    else
    {
        if (node_type == REGULAR_NODE)
        {
            if (node->type == REGULAR_NODE)
            {
                node->config = group_cfg | (node->config & ~TM_SCHED_CONFIG_GROUP_MASK);
                if ((tm_sched_get_max_inpIdxHw(node, *priority[0]) > 3) ||
                    (tm_sched_get_max_inpIdxHw(node, *priority[1]) > 3)
                   )
                {
                    int seg1_type = INP_PTR1_UNASSIGNED;

                    assert(group_cfg == TM_SCHED_CONFIG_GROUP_STATIC);

                    /* Estimation of the second input info segment (inp_info_ptr1) type */
                    nb_input = node->group_cfg.dwrr1_end;
                    while (nb_input > (4 << seg1_type))
                        seg1_type++;
                    node->type |= (seg1_type << INP_PTR1_SIZE_SHIFT);        /* Length of segment pointed by inp_info_ptr[1] must be defined ==> Select the smallest compatible size */
                }
            }

#ifdef GENERIC_SCHEDULER_V2
            /* Check for potential need for type change - Only generic, aggregate and not implicit scheduler are candidate for type change */
            if ( is_new_connection                                &&
                 (node->state & TM_OBJECT_STATE_GENERIC_TYPE_BIT) &&
                 (node->state & TM_OBJECT_STATE_AGGREGATE_LEVEL ) &&
                !(node->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT)
               )
            {
                /* Verify if requested connections are DWRR ones and require scheduler type change to Ultra-Wide */
                int max_dwrr_inp[2] = { node->group_cfg.sp1_offset - node->group_cfg.dwrr0_offset,      /* dwrr0 */
                                        node->group_cfg.dwrr1_end  - node->group_cfg.dwrr1_offset };    /* dwrr1 */

                for (i = 0; i < 2; i++)
                {
                    if ((*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) || (*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR1))
                    {
                        int dwrr_idx = (*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) ? 0 : 1;

                        if (node->dwrr_inp_count[dwrr_idx] >= max_dwrr_inp[dwrr_idx])
                        {
#if (defined(DRV_TM_TREE_DBG) || defined(DRV_TM_SCHED_DBG) || defined(GENERIC_SCHEDULER_V2_DBG))
                            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - priority[%1d] = %2d dw#[cur:max] = [ %3d %3d ] --> new dwrr input requires type change to UW \n",
                                       *node_idx, node->db_nodeId, node->type, node->nodeId, i, *priority[i], node->dwrr_inp_count[dwrr_idx], max_dwrr_inp[dwrr_idx]);
#endif
                            *sched_type_change = BCMOS_TRUE;
                            break;
                        }
                    }
                }

                if (*sched_type_change)
                {
                    if ((src_object & TM_OBJECT_QUEUE) ||
                        (node->dwrr_queue_inp[0] != 0) ||
                        (node->dwrr_queue_inp[1] != 0)
                       )
                    {
                        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - [src_obj:dwrr_queue_inp[0:1]] = [ 0x%8x [ %2d %2d ]] - ALARM incompatible with type change to UW\n",
                                   *node_idx, node->db_nodeId, node->type, node->nodeId, src_object, node->dwrr_queue_inp[0], node->dwrr_queue_inp[1]);
                        error_code = TM_SCHED_INPUT_PRIORITY_ERROR;
                    }
#ifdef GENERIC_SCHEDULER_V2_DBG
                    tm_sched_get_state_and_group_labels(node, &level_label, &group_label);
                    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - #dw = [ %3d %3d ] - config:state = 0x%2x 0x%2x - lvl:group = %s %s  -  End  \n",
                               *node_idx, node->db_nodeId, node->type, node->nodeId, node->dwrr_inp_count[0], node->dwrr_inp_count[1], node->config, node->state, level_label, group_label);
#endif
                    return error_code;  /* Directly return to trigger a scheduler type change first - If the source object is a queue, this type change is not possible as ultrawide node can not have any queue connected to a DWRR group */
                }
            }
#endif
        }
        else if ((node_type == WIDE_NODE) || (node_type == ULTRAWIDE_NODE))
        {
            if ((src_object & TM_OBJECT_QUEUE) &&
                ((*priority[0] == RDP_TM_SCHED_PRIORITY_DWRR0) || (*priority[0] == RDP_TM_SCHED_PRIORITY_DWRR1) ||
                 (*priority[1] == RDP_TM_SCHED_PRIORITY_DWRR0) || (*priority[1] == RDP_TM_SCHED_PRIORITY_DWRR1))
               )
                return TM_SCHED_INPUT_PRIORITY_ERROR;
        }
    }

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - priority = [ %3d : %3d ] connect_port = 0x%2x - error_code = 0x%3x\n",
               node->db_nodeId,node->type,node->nodeId,*priority[0],*priority[1],connect_port,error_code);
#endif

#ifdef GENERIC_SCHEDULER_V2_DBG
    tm_sched_get_state_and_group_labels(node, &level_label, &group_label);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_validate_connect: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - #dw = [ %3d %3d ] - config:state = 0x%2x 0x%2x - lvl:group = %s %s  -  End  \n",
               *node_idx, node->db_nodeId, node->type, node->nodeId, node->dwrr_inp_count[0], node->dwrr_inp_count[1], node->config, node->state, level_label, group_label);
#endif

    return error_code;
}

static inline void _tm_tree_sched_validate_type(tm_sched *node)
{
    if (((node->type & TYPE_MASK) == REGULAR_NODE) && (node->inp_info_ptr[1] == NO_DATA))
        node->type &= TYPE_MASK;
}

static bcmos_bool _is_tree_pck_ovh1_used(tm_tree *tree, uint32_t exclude_db_nodeId)
{
    tm_sched_list *schedulerList = &tree->schedulerList;
    tm_sched      *schedulerNode = schedulerList->schedulerNode;
    int            nbNode        = schedulerList->nbNode;
    int            nbNodeMax     = schedulerList->nbNodeMax;
    bcmos_bool     ovh1_used     = BCMOS_FALSE;
    int            i             = 0;

    while ((!ovh1_used) && nbNode && (i < nbNodeMax))
    {
        if (schedulerNode[i].db_nodeId != NO_DATA)
        {
            if ((schedulerNode[i].pck_mode_ovh & PCK_OVH1_SELECTION) && (schedulerNode[i].db_nodeId != exclude_db_nodeId))
                ovh1_used = BCMOS_TRUE;
            nbNode--;
        }
        i++;
    }

    return ovh1_used;
}

static int _tm_tree_sched_validate_pck_mode(tm_tree *tree, tm_sched *node, tm_pck_mode_ovh pck_overhead, uint8_t *pck_mode_ovh, int8_t *tree_pck_ovh1)
{
    uint32_t   db_nodeId  = (node ? node->db_nodeId : NO_DATA);
    int        error_code = TM_SCHED_NO_ERROR;

    *pck_mode_ovh  = 0;
    *tree_pck_ovh1 = PACKET_OVH_UNCHANGED;

#ifdef BCM6866_A0
    if ((pck_overhead != TM_PCK_MODE_OVH_DEFAULT_OVH) && (pck_overhead != TM_PCK_MODE_OVH_NULL_OVH))
#else
    if ((pck_overhead != TM_PCK_MODE_OVH_DEFAULT_OVH) &&
        (tree->packet_shaping || ((pck_overhead < TM_PCK_MODE_OVH_MIN_OVH) || (pck_overhead > TM_PCK_MODE_OVH_MAX_OVH)))
       )
#endif
        error_code = TM_SCHED_SHAPING_ERROR;
    else
    {
        if (pck_overhead == TM_PCK_MODE_OVH_DEFAULT_OVH)
            *pck_mode_ovh = tree->packet_shaping ? PCK_MODE_PACKET_MODE : (tree->packet_overhead[0] & PCK_OVH_SIZE_MASK);
        else
        {
            if ((tree->packet_overhead[1] == PACKET_OVH_UNDEFINED) ||
                (tree->packet_overhead[1] == pck_overhead)          ||
                (!_is_tree_pck_ovh1_used(tree, db_nodeId))
               )
            {
                *pck_mode_ovh  = PCK_OVH1_SELECTION | (pck_overhead & PCK_OVH_SIZE_MASK);
                *tree_pck_ovh1 = ((tree->packet_overhead[1] != pck_overhead) ? pck_overhead : PACKET_OVH_UNCHANGED); 
            }
            else
                error_code = TM_SCHED_SHAPING_ERROR;
        }
    }

    if (error_code)
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_validate_pck_mode: tree.pck_shaping|pck_overhead[0:1] = %1d | [ %4d %4d ] - pck_ovh = %d - pck_overhead config errorCode = 0x%3x - ALARM\n",
            tree->packet_shaping, tree->packet_overhead[0], tree->packet_overhead[1], pck_overhead, error_code);
#ifdef DRV_TM_TREE_DBG
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_sched_validate_pck_mode: tree.pck_shaping|pck_overhead[0:1] = %1d | [ %4d %4d ] - pck_ovh[tm:sched] = [ %4d 0x%2x ] - tree_pck_ovh1 = %d\n",
            tree->packet_shaping, tree->packet_overhead[0], tree->packet_overhead[1], pck_overhead, *pck_mode_ovh, *tree_pck_ovh1);
#endif

    return error_code;
}

#ifdef ONU
int tm_tree_sched_create_entry(tm_tree *tree, tm_sched_config *sched_cfg, uint8_t state, bcmos_bool shift_priority, uint16_t *actual_hw_node_id, bcmos_bool *parent_type_change)
#else
int tm_tree_sched_create_entry(tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, uint8_t state, bcmos_bool shift_priority, uint16_t *actual_hw_node_id, bcmos_bool *parent_type_change)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_sched_key     *rdp_sched_key      = rdp_sched_key_ext->key;
    tm_sched_node_type                 sched_type         = rdp_sched_cfg->sched_type;
    tm_sched_params                    sched_params[2]    = { rdp_sched_cfg->sched_params         ,  rdp_sched_cfg->eir_sched_params};
    tm_shaping                        *shaping[2]         = {&rdp_sched_cfg->shaping              , &rdp_sched_cfg->eir_shaping     };
    tm_pck_mode_ovh                    pck_overhead       =   rdp_sched_cfg->pck_overhead;
    uint16_t                           num_hp_inputs      =   rdp_sched_cfg->num_hp_inputs;
    uint32_t                           db_nodeId          = TM_SCHED_GET_DB_NODE_ID(rdp_sched_key_ext->node_id_ext, rdp_sched_key->node_id, rdp_sched_key->subnode_id);
    bcmos_bool                         parent_node_id_update = BCMOS_FALSE;
#else
    tm_sched_node_type                 sched_type         = sched_cfg->type;
    tm_sched_params                   *sched_params       = sched_cfg->sched_params;
    tm_shaping                        *shaping[2]         = { &sched_cfg->shaping[0], &sched_cfg->shaping[1]};
    tm_pck_mode_ovh                    pck_overhead       = sched_cfg->pck_overhead;
    uint16_t                           num_hp_inputs      = TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT;
    uint32_t                           db_nodeId          = sched_cfg->db_node_id;
    uint16_t                           root_id            = sched_cfg->root_id;
#endif
    tm_sched_list                     *schedulerList      = &tree->schedulerList;
    tm_tree_schedulerMem_status       *schedulerMemStatus = &tree->schedulerMemStatus;
    tm_object_list                    *int_object_list    = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_output_info                     output_info[2];

    tm_input_info_mem_change           input_info_mem_change;

    tm_sched       scratchNode[2];
    tm_input_info  scratchInpInfo[2];
    tm_sched      *node                  =  &scratchNode[0];
    tm_sched      *parent_node           =  &scratchNode[1];
    tm_input_info *input_info[2]         = {&scratchInpInfo[0], &scratchInpInfo[1]};

    uint16_t       nodeIdx;
    uint16_t       parent_nodeIdx;
    uint16_t       parent_nodeId         = NO_DATA;
    uint8_t        parent_level          = TM_OBJECT_STATE_UNKNOWN_LEVEL;
    uint8_t        node_level            = TM_OBJECT_STATE_UNKNOWN_LEVEL;
    uint8_t        level                 = 0;
    uint16_t       objBitmap[2]          = {TM_OBJECT_SCHEDULER, TM_OBJECT_SCHEDULER | TM_OBJECT_EIR_OUTPUT};         /* Object characteristic bitmap for CIR and EIR outputs */
    uint8_t        outPort[2]            = {CIR_OUTPUT,EIR_OUTPUT};
    uint8_t        outConnect;
    uint8_t        type;
    uint8_t        pck_mode_ovh;
    int8_t         tree_pck_ovh1;
    int            packet_shaping        = tree->packet_shaping;
    int            inpIdxHw[2]           = {NO_DATA, NO_DATA};
    int            newInp4Seg            = 0;
    int            errorCode             = TM_SCHED_NO_ERROR;
    int            i;

    *actual_hw_node_id  = NO_DATA;
    *parent_type_change = BCMOS_FALSE;

    /* Reset input_info_mem_change to no backup (no status change) */
    memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));

    /* Scheduler type validation */
    switch (sched_type)
    {
        case TM_SCHED_NODE_TYPE_REDUCED_NODE:
            type = REDUCED_NODE;
#ifdef ONU
            type |= (sched_cfg->group_cfg.dwrr1_end << INP_PTR1_SIZE_SHIFT);
#else
            type |= (2 << INP_PTR1_SIZE_SHIFT);
#endif
            break;
        case TM_SCHED_NODE_TYPE_REGULAR_NODE:
            type = REGULAR_NODE;
            break;
#ifndef ONU
        case TM_SCHED_NODE_TYPE_WIDE_NODE:
            type = WIDE_NODE;
            break;
        case TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE:
            type = ULTRAWIDE_NODE;
            break;
#endif
        case TM_SCHED_NODE_TYPE_GENERIC_NODE:
#ifndef ONU
            if (num_hp_inputs != TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT)
                return TM_SCHED_TYPE_ERROR;
#endif
#ifdef GENERIC_SCHEDULER_V2
            type   = REGULAR_NODE;
#else
            type   = (tree->type & TM_TREE_TYPE_DS) ? ULTRAWIDE_NODE : REGULAR_NODE;
#endif
            state |= TM_OBJECT_STATE_GENERIC_TYPE_BIT;
            break;
        default:
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [       0x%7x 0x        ] - sched_type (%d) unknown/unsupported - ALARM\n",db_nodeId,sched_type);
            return TM_SCHED_TYPE_ERROR;
    }


    /* Validate RL mode and overhead config */
    errorCode = _tm_tree_sched_validate_pck_mode(tree, NULL, pck_overhead, &pck_mode_ovh, &tree_pck_ovh1);
    if (errorCode)
        return errorCode;

    /*******************************************************/
    /* Check if new scheduler level can already be defined */
    /*******************************************************/
    node_level = _tm_tree_get_sched_level(tree, db_nodeId, BCMOS_FALSE);
    if (((node_level | state) & TM_OBJECT_STATE_LEVEL_MASK) == (TM_OBJECT_STATE_USER_LEVEL | TM_OBJECT_STATE_AGGREGATE_LEVEL))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [       0x%7x 0x        ] - state = 0x%2x <> 0x%2x = node_level - ALARM\n",db_nodeId,state,node_level);
        return TM_SCHED_STATE_ERROR;
    }
    state |= node_level;
#ifndef GENERIC_SCHEDULER_V2
    if ((state & TM_OBJECT_STATE_USER_LEVEL) && (state & TM_OBJECT_STATE_GENERIC_TYPE_BIT))
        type = REGULAR_NODE;
#endif
#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [       0x%7x 0x        ] - state = 0x%2x (lvl=0x%2x) type = 0x%2x\n", db_nodeId, state, node_level, type);
#endif

    /******************************************/
    /* Make limited validation on parent node */
    /******************************************/
#ifdef ONU
    errorCode = tm_sched_getParentNodeIdx(sched_cfg, schedulerList, &parent_nodeIdx, &outConnect);
#else
    errorCode = tm_sched_getParentNodeIdx(rdp_sched_cfg, schedulerList, &parent_nodeIdx, &outConnect);
#endif
    if (errorCode)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : tm_sched_getParentNodeIdx         - errorCode = 0x%3x  -  ALARM\n",errorCode);
        return errorCode;
    }

#ifndef ONU
    /* Validate cir_eir_keep_priority setting */
    if (rdp_sched_cfg->cir_eir_keep_priority && (((type & TYPE_MASK) == REDUCED_NODE) || !(outConnect & EIR_OUTPUT)))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : cir_eir_keep_priority = %1d incompatible with [type:outConnect] = [ 0x%2x 0x%2x ] - errorCode = 0x%3x  -  ALARM\n", rdp_sched_cfg->cir_eir_keep_priority, type, outConnect, TM_SCHED_CONNECTION_ERROR);
        return errorCode = TM_SCHED_CONNECTION_ERROR;
    }

    /* Validate pfc_enable setting - Incompatible with root node and implicit ones */
    if (rdp_sched_cfg->pfc_enable &&
        ((state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ||                                     /* Reserved node */
         ((parent_nodeIdx != NO_DATA) && (parent_nodeIdx & TM_SCHED_OUTPUT_CONNECT_PORT))       /* Root node     */
        )
       )
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : pfc_enable = %1d incompatible with node[state:parent_nodeIdx] = [ 0x%2x %5d ] - errorCode = 0x%3x  -  ALARM\n", rdp_sched_cfg->pfc_enable, state, parent_nodeIdx, TM_SCHED_STATE_ERROR);
        return errorCode = TM_SCHED_STATE_ERROR;
    }
#endif

    /* Check that there is no other node having the port as parent */
    if ((parent_nodeIdx != NO_DATA) && (parent_nodeIdx & TM_SCHED_OUTPUT_CONNECT_PORT))
    {
        /* New node entry is the root node */
#ifdef ONU
        if ((!tree->multi_root) && (tree->root_node_idx != NO_DATA))
#else
        if (tree->root_node_idx != NO_DATA)
#endif
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : There is already a node connected to this port (root_node_idx = %5d)\n",tree->root_node_idx);
            return errorCode = TM_SCHED_PARENT_ERROR;
        }

#if !defined(GENERIC_SCHEDULER_V2) || defined(ONU) /* Avoid setting ULTRAWIDE_NODE on ONU GSU4:GSU7 */
        /* The scheduler to create is the root one. ==> If it was generic, force it Regular(US) or Ultra-Wide(DS) (=remove its generic state) and aggregate level independently on the input connection type (We need to be compatible with SP0.0 input connected to control queues) */
        state = (state & ~(TM_OBJECT_STATE_LEVEL_MASK | TM_OBJECT_STATE_GENERIC_TYPE_BIT)) | TM_OBJECT_STATE_AGGREGATE_LEVEL;
#else
#if 0
        /* The scheduler to create is the root one. ==> Flag it as aggregate level */
        state = (state & ~TM_OBJECT_STATE_LEVEL_MASK) | TM_OBJECT_STATE_AGGREGATE_LEVEL;
#else
        /* Exception for root node - Needed to pass all tests as long as node type modification not implemented. Indeed one DWRR1 input is already used by hidden objects, leaving only 7 DWRR1 inputs available for the effective tree */
        /* The scheduler to create is the root one. ==> If it was generic, force it Regular(US) or Ultra-Wide(DS) (=remove its generic state) and aggregate level independently on the input connection type (We need to be compatible with SP0.0 input connected to control queues) */
#if 0
        if (state & TM_OBJECT_STATE_GENERIC_TYPE_BIT)   /* Should we make root scheduler type overrule conditional? */
#endif
            type = (tree->type & (TM_TREE_TYPE_DS | TM_TREE_TYPE_AGGREGATE)) ? ULTRAWIDE_NODE : REGULAR_NODE;
        state = (state & ~(TM_OBJECT_STATE_LEVEL_MASK | TM_OBJECT_STATE_GENERIC_TYPE_BIT)) | TM_OBJECT_STATE_AGGREGATE_LEVEL;
#endif
#endif
#ifdef DRV_TM_SCHED_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [       0x%8x 0x        ] - state = 0x%2x (lvl=0x%2x) type = 0x%2x - root node\n", db_nodeId, state, node_level, type);
#endif
#if 0
        tm_hw_info *hw_info = tm_tree_get_hw_info(tree);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_sched_create_entry    : tree[vport_id:type] = [ %3d 0x%02x ]  -  Root node creation  -  state = 0x%02x\n",tree->vport_id,tree->type,state);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "                              :     hw_info -> HW base_addr[node_context:input_info:queue_data:node_mask] = 0x[ %08x %08x %08x %08x ] - pd_fifo_mem_grouping = %1d\n",hw_info->node_context_base,hw_info->input_info_base,hw_info->queue_data_base,hw_info->node_mask_base,hw_info->pd_fifo_mem_grouping);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "                              :     hw_info -> QM base_addr[ds:us] = 0x[ %08x %08x ]  PD fifo[base_off_ds:size] = [ 0x%08x %4d ]\n",hw_info->queue_qm_base_address[QM_DS],hw_info->queue_qm_base_address[QM_US],hw_info->pd_fifo_base_offset_qm_ds,hw_info->pd_fifo_size);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "                              :     hw_info -> RNR [base_qm_ds:tx_array_size] = [ 0x%08x %4d ]\n",hw_info->rnr_base_q_qm_ds,hw_info->rnr_tx_pd_array_size);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "                              :     Tree initiation = %1d - state = 0x%02x\n",(state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT) ? 1 : 0, state);
#endif
    }
#ifdef ONU
    else if (!tree->multi_root)
#else
    else
#endif
    {
        /* New node entry is not the root node */
        if (tree->root_node_idx == NO_DATA)
        {
            /* Tree root node not created */
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : New none-root node (state = 0x%02x parent_nodeIdx = %5d) to create but there is no root node yet (root_node_idx = %5d) - ALARM\n",state,parent_nodeIdx,tree->root_node_idx);
            return errorCode = TM_SCHED_PARENT_ERROR;
        }

        if ((state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT) && ((schedulerList->schedulerNode[tree->root_node_idx].state & TM_OBJECT_STATE_CREATION_MASK) == TM_OBJECT_STATE_IMPLICIT_CREATION_BIT))
        {
            /* Explicit node creation but root node not yet explicitly created */
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : New none-root node (state = 0x%02x parent_nodeIdx = %5d) to create but root node not explicitly created (root_node[idx:state] = [ %4d : 0x%02x ] - ALARM\n",state,parent_nodeIdx,tree->root_node_idx,schedulerList->schedulerNode[tree->root_node_idx].state);
            return errorCode = TM_SCHED_STATE_ERROR;
        }
    }

    /*******************************************************************************/
    /* Program/adapt internal node settings to the rdp_tm_sched node configuration */
    /*******************************************************************************/

    /* Reset output_info structure */
    _tm_tree_reset_output_info(tree,output_info,2);

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        /* Make a local copy of parent node scheduler context */
        memcpy(parent_node, &schedulerList->schedulerNode[parent_nodeIdx], sizeof(tm_sched));

        parent_nodeId = parent_node->nodeId;
        parent_level  = (db_nodeId & (DB_SCHEDULER_NODE_ID_EXT_MASK << DB_SCHEDULER_NODE_ID_EXT_OFFSET)) ?
                        TM_OBJECT_STATE_UNKNOWN_LEVEL : (((db_nodeId ^ parent_node->db_nodeId) & (DB_SCHEDULER_NODE_ID_MASK << DB_SCHEDULER_NODE_ID_OFFSET)) ? TM_OBJECT_STATE_AGGREGATE_LEVEL : TM_OBJECT_STATE_USER_LEVEL);
#ifdef DRV_TM_SCHED_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - parent_level = 0x%2x - parent node\n",
            parent_nodeIdx, parent_node->db_nodeId, parent_node->type, parent_node->nodeId, parent_level);
#endif

        /* Refuse node connecting to reduced node */
        if ((parent_node->type & TYPE_MASK) == REDUCED_NODE)
            return TM_SCHED_PARENT_ERROR;

        level = parent_node->level + 1;

        /* Check max number of scheduling levels */
        if (level > ((tree->type & TM_TREE_TYPE_DS) ? (TM_SCHED_MAX_SCHEDULING_LEVELS_DS-1) : (TM_SCHED_MAX_SCHEDULING_LEVELS_US-1)))
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : too many scheduling levels (maximum %d) - ALARM\n", (tree->type & TM_TREE_TYPE_DS) ? TM_SCHED_MAX_SCHEDULING_LEVELS_DS : TM_SCHED_MAX_SCHEDULING_LEVELS_US);
            return TM_SCHED_PARENT_ERROR;
        }

        /* First sanity check on output connection priorities and potential type change of parent node */
#ifdef ONU
        errorCode = tm_tree_sched_validate_connection(tree, parent_node, &parent_nodeIdx, sched_params, TM_OBJECT_SCHEDULER, outConnect, parent_level, parent_type_change, &newInp4Seg, &input_info_mem_change, BCMOS_TRUE);
#else
        errorCode = tm_tree_sched_validate_connection(tree, rdp_sched_key, parent_node, &parent_nodeIdx, sched_params, TM_OBJECT_SCHEDULER, state, outConnect, parent_level, parent_type_change, &newInp4Seg, &input_info_mem_change, BCMOS_TRUE);
#endif
        if (errorCode || *parent_type_change)
        {
            if (input_info_mem_change.nb_change)
                tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

            if (errorCode)
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : tm_tree_sched_validate_connection - errorCode = 0x%3x  -  ALARM\n",errorCode);
            return errorCode;
        }

        /* Check if parent node has been moved in the scheduler node context memory */
        if (parent_nodeId != parent_node->nodeId)
        {
#ifndef ONU
            parent_node_id_update = BCMOS_TRUE;
#endif
            parent_nodeId         = parent_node->nodeId;
        }

        for (i = 0; i < 2; i++)
        {
            if (outConnect & outPort[i])
            {
                /* Make the CIR/EIR output connection */
                objBitmap[i] |= (shaping[i]->enable ? TM_OBJECT_RATE_LIMIT : 0);
                if      ((errorCode = _tm_tree_sched_get_input_idx(tree, parent_node, parent_nodeIdx, &inpIdxHw[i], &output_info[i], &sched_params[i], outPort[i])) != TM_SCHED_NO_ERROR)
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : _tm_tree_sched_get_input_idx           Output Port CIR/EIR[%1d] errorCode = 0x%3x - ALARM\n",i,errorCode);
                else if ((errorCode = tm_tree_sched_create_input_connection(tree, parent_node, parent_nodeIdx, &inpIdxHw[i], TM_OBJECT_SCHEDULER, &output_info[i], &newInp4Seg, &input_info_mem_change)) != TM_SCHED_NO_ERROR)
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : tm_tree_sched_create_input_connection  Output Port CIR/EIR[%1d] errorCode = 0x%3x - ALARM\n",i,errorCode);
            }
#ifndef ONU
            /* Excessive constraint - rate config can be 0 */
            else if (shaping[i]->enable)
            {
                errorCode = TM_SCHED_CONNECTION_ERROR;
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : shaping enabled while output is not - Output Port CIR/EIR[%1d] errorCode = 0x%3x - ALARM\n",i,errorCode);
            }
#endif

            if (errorCode)
                break;
        }

        /* In case of regular scheduler, validate the type b[5:4] bits based on the effective the inp_info_ptr[1] value */
        _tm_tree_sched_validate_type(parent_node);

        if (input_info_mem_change.nb_change)
            tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

        /* All validation is done - If (errorCode), return (Internal structure state is restored in the calling function). */
        if (errorCode)
            return errorCode;
    }
    else
    {
#ifdef ONU
        parent_nodeId = root_id;
#endif
#ifdef DRV_TM_SCHED_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x      ] - pNode[idx] = [ %5d ] - outConnect = 0x%1x\n", db_nodeId, type, parent_nodeIdx, outConnect);
#endif
    }

    /***************************************************************************************************************/
    /* Create a scheduler node                                                                                     */
    /* It looks for a scheduler context location in Scheduler Memory and assigns db_nodeId, nodeId and type fields */
    /* to the new scheduler node. All other node programmation/settings have still to be made.                     */
    /* The new scheduler node is saved in the scratch structure pointed by *node for later copy when all           */
    /* validations will have been made.                                                                            */
    /***************************************************************************************************************/
    errorCode = create_scheduler_node(schedulerList, schedulerMemStatus, db_nodeId, type, state, &nodeIdx, node, int_object_list);

    /*********************************************/
    /* Construct potential new InputInfo Entries */
    /*********************************************/
    if (!errorCode)
    {
        errorCode  = _tm_tree_inputinfo_create_entry(tree, input_info[0], &output_info[0], state, objBitmap[0], nodeIdx);
        errorCode |= _tm_tree_inputinfo_create_entry(tree, input_info[1], &output_info[1], state, objBitmap[1], nodeIdx);
    }

    if (errorCode)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_entry    : ALARM 1 - errorCode = 0x%3x\n",errorCode);
        return errorCode;
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - priority = [ %3d : %3d ] - weight = [ %5d : %5d ]  -  Begin\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,sched_params[0].priority,sched_params[1].priority,sched_params[0].weight,sched_params[1].weight); */

    /**************************************/
    /* Program new node scheduler context */
    /**************************************/

    node->next_nodeIdx    = (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT) ? parent_nodeIdx : NO_DATA;
    node->next_nodeId     = parent_nodeId;
    node->config          = (((parent_nodeIdx != NO_DATA) && (parent_nodeIdx & TM_SCHED_OUTPUT_CONNECT_PORT)) ? (1<<TM_SCHED_CONFIG_LAST_NODE_BIT            ) : 0);
#ifndef ONU
    node->config         |= (rdp_sched_cfg->pfc_enable                                                        ? (1<<TM_SCHED_CONFIG_PFC_ENABLE_BIT           ) : 0);
    node->config         |= (rdp_sched_cfg->cir_eir_coupling                                                  ? (1<<TM_SCHED_CONFIG_CIR_EIR_COUPLING_BIT     ) : 0);
    node->config         |= (rdp_sched_cfg->cir_eir_keep_priority                                             ? (1<<TM_SCHED_CONFIG_CIR_EIR_KEEP_PRIORITY_BIT) : 0);
    node->pofc_bitmap     = rdp_sched_cfg->pofc_priority_bitmap;
#else
    node->config         |= (BCMGSU_FALSE                                                                     ? (1<<TM_SCHED_CONFIG_PFC_ENABLE_BIT           ) : 0);
    node->config         |= (BCMGSU_FALSE                                                                     ? (1<<TM_SCHED_CONFIG_CIR_EIR_COUPLING_BIT     ) : 0);
    node->config         |= (BCMGSU_FALSE                                                                     ? (1<<TM_SCHED_CONFIG_CIR_EIR_KEEP_PRIORITY_BIT) : 0);
    node->pofc_bitmap     = 0;
#endif
    node->config         |= (shift_priority                                                                   ? (1<<TM_SCHED_CONFIG_SHIFT_PRIORITY_BIT       ) : 0);

    /* RL mode configuration */
    node->pck_mode_ovh = pck_mode_ovh;

    /* CIR/EIR Configure Connection    */
    node->cir_cfg.inp_info_ptr = output_info[0].inp_info_ptr;
    node->cir_cfg.next_inp_idx = inpIdxHw[0];
    node->eir_cfg.inp_info_ptr = output_info[1].inp_info_ptr;
    node->eir_cfg.next_inp_idx = inpIdxHw[1];

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : outConnect = 0x%1x  -  next_nodeIdx = %5d  inpIdxHw[0:1] = [ %4d : %4d ]  inp_info_ptr[0:1] = [ %4d : %4d ]\n",outConnect,node->next_nodeIdx,inpIdxHw[0],inpIdxHw[1],output_info[0].inp_info_ptr,output_info[1].inp_info_ptr); */

    /* CIR/EIR Configure Rate Limiting */
    output_info[0].input_rate = convertTmShapingToRlCfg(shaping[0], &node->cir_cfg.rl_cfg, TM_RL_UPDATE_PER_SECOND, data_path_get_max_aggr_size_by_vport_id(tree->vport_id), outConnect & CIR_OUTPUT, packet_shaping);
    output_info[1].input_rate = convertTmShapingToRlCfg(shaping[1], &node->eir_cfg.rl_cfg, TM_RL_UPDATE_PER_SECOND, data_path_get_max_aggr_size_by_vport_id(tree->vport_id), outConnect & EIR_OUTPUT, packet_shaping);
    BCMGSU_FIELD_SET(shaping[0], rdp_tm_shaping, actual_rate,       shaping[0]->actual_rate);
    BCMGSU_FIELD_SET(shaping[0], rdp_tm_shaping, actual_burst_size, shaping[0]->actual_burst_size);
    BCMGSU_FIELD_SET(shaping[1], rdp_tm_shaping, actual_rate,       shaping[1]->actual_rate);
    BCMGSU_FIELD_SET(shaping[1], rdp_tm_shaping, actual_burst_size, shaping[1]->actual_burst_size);
    node->rate[RATE_REF ][0]  = MIN(output_info[0].input_rate,output_info[0].output_rate[RATE_REF ]);
    node->rate[RATE_REF ][1]  = MIN(output_info[1].input_rate,output_info[1].output_rate[RATE_REF ]);
    node->rate[RATE_PEAK][0]  = MIN(output_info[0].input_rate,output_info[0].output_rate[RATE_PEAK]);
    node->rate[RATE_PEAK][1]  = MIN(output_info[1].input_rate,output_info[1].output_rate[RATE_PEAK]);
#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx] = [ %5d ] - rate[0:1] = ref[ %9d %9d ] peak[ %9d %9d ]\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,parent_nodeIdx,node->rate[RATE_REF][0],node->rate[RATE_REF][1],node->rate[RATE_PEAK][0],node->rate[RATE_PEAK][1]);
#if 0
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx] = [ %5d ] - MIN(in:out) = [ %9d %9d ] ref[ %9d %9d ] peak[ %9d %9d ]\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,parent_nodeIdx,output_info[0].input_rate,output_info[1].input_rate,output_info[0].output_rate[RATE_REF],output_info[1].output_rate[RATE_REF],output_info[0].output_rate[RATE_PEAK],output_info[1].output_rate[RATE_PEAK]);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx] = [ %5d ] - rate[0:1] = ref[ %9d %9d ] peak[ %9d %9d ] = MIN(in:out) = [ %9d %9d ] ref[ %9d %9d ] peak[ %9d %9d ]\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,parent_nodeIdx,node->rate[RATE_REF][0],node->rate[RATE_REF][1],node->rate[RATE_PEAK][0],node->rate[RATE_PEAK][1],
               output_info[0].input_rate,output_info[1].input_rate,output_info[0].output_rate[RATE_REF],output_info[1].output_rate[RATE_REF],output_info[0].output_rate[RATE_PEAK],output_info[1].output_rate[RATE_PEAK]);
#endif
#endif

#ifndef ONU
    /* Already determine group configuration if possible */
    if (((node->type & TYPE_MASK) == REGULAR_NODE)                                          &&
        ((node->config & TM_SCHED_CONFIG_GROUP_MASK) == TM_SCHED_CONFIG_GROUP_NO_SELECTION) &&
        (node->state & TM_OBJECT_STATE_USER_LEVEL)                                          &&
        (num_hp_inputs == TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT)
       )
        node->config |= TM_SCHED_CONFIG_GROUP_COMPACT;
#endif

    /* Estimate group input index offsets */
#ifdef ONU
    initSchedulerGroupOffset(node, &sched_cfg->group_cfg);
#else
    initSchedulerGroupOffset(node, NULL);
#endif

    /* Estimate hp_num - CIR & EIR config must be completed to get right estimation */
    node->hp_num = calcSchedulerHpNum(node, num_hp_inputs);

#ifdef ONU
    /* Force all schedulers to have a static group_cfg */
    node->config |= TM_SCHED_CONFIG_GROUP_STATIC;
#endif

    if ((parent_nodeIdx != NO_DATA) && (parent_nodeIdx & TM_SCHED_OUTPUT_CONNECT_PORT))
    {
#ifdef ONU
        if (tree->multi_root)
            tree->root_node_nb++;
        else
#endif
            tree->root_node_idx = nodeIdx;
        node->level = 0;
    }
    else
        node->level = level;

    /* Now that all validation and preparation work has been made, save internal data structure */
    _tm_tree_pck_ovh_set_and_log_entry  (tree, 1                          , tree_pck_ovh1   , TM_OBJECT_INIT  );   /* Save tree packet_overhead[1]            to internal data structures and HW memory */
    _tm_tree_sched_set_and_log_entry    (tree, nodeIdx                    , node            , TM_OBJECT_INIT  );   /* Save the current scheduler node context to internal data structures and HW memory */
    _tm_tree_sched_set_and_log_entry    (tree, parent_nodeIdx             , parent_node     , TM_OBJECT_MODIFY);   /* Save the parent  scheduler node context to internal data structures and HW memory */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[0].inp_info_ptr, input_info[0], 1, TM_OBJECT_INIT  );   /* Save CIR related InputInfo if connected to internal data structures and HW memory */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[1].inp_info_ptr, input_info[1], 1, TM_OBJECT_INIT  );   /* Save EIR related InputInfo if connected to internal data structures and HW memory */

    *actual_hw_node_id = node->nodeId;

#ifdef GENERIC_SCHEDULER_V2_DBG
    char *level_label;
    char *group_label;
    tm_sched_get_state_and_group_labels(node, &level_label, &group_label);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx:hw_inp_idx:#dw] = [ %5d : %3d %3d : %3d %3d ] - cfg:ste = 0x%2x 0x%2x - lvl:group = %s %s\n",
               nodeIdx, node->db_nodeId, node->type, node->nodeId,
               node->next_nodeIdx, node->cir_cfg.next_inp_idx, node->eir_cfg.next_inp_idx, parent_node->dwrr_inp_count[0], parent_node->dwrr_inp_count[1],
               node->config, node->state, level_label, group_label);
#endif

#if (defined(DRV_TM_TREE_DBG) || defined(DRV_TM_SCHED_DBG))
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry----: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx:dnId:typ:ifP:#dw] = [ %5d 0x%6x 0x%2x : %5d %5d : %3d %3d ] #hp[st:cfg:iQ:iR]=%3d 0x[%2x %2x %8x %8x]\n",
             nodeIdx,node->db_nodeId,node->type,node->nodeId,
             node->next_nodeIdx,(node->level == 0)?NO_DATA:parent_node->db_nodeId,(node->level == 0)?0xFF:parent_node->type,(node->level == 0)?NO_DATA:parent_node->inp_info_ptr[0],(node->level == 0)?NO_DATA:parent_node->inp_info_ptr[1],
             (node->level == 0)?0:parent_node->dwrr_inp_count[0],(node->level == 0)?0:parent_node->dwrr_inp_count[1],
             node->hp_num,node->state,node->config,node->input_type,node->input_rl_enable);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_entry----: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - [c|e][ifP:nIdx:RLen:max:inc]  = [ %5d %5d : 0x%2x %5d %5d | %5d %5d : 0x%2x %5d %5d ]\n",
             nodeIdx,node->db_nodeId,node->type,node->nodeId,
             node->cir_cfg.inp_info_ptr,node->cir_cfg.next_inp_idx,node->cir_cfg.rl_cfg.enable_exp,node->cir_cfg.rl_cfg.max,node->cir_cfg.rl_cfg.delta_inc,
             node->eir_cfg.inp_info_ptr,node->eir_cfg.next_inp_idx,node->eir_cfg.rl_cfg.enable_exp,node->eir_cfg.rl_cfg.max,node->eir_cfg.rl_cfg.delta_inc);
#endif

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[0]);
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[1]);

#ifndef ONU
        /* Update database if parent node has been moved in the scheduler context memory */
        if (parent_node_id_update)
        {
            db_rec_rdp_tm_sched *db_sched = db_open_write_rdp_tm_sched(rdp_sched_key->port_type,
                                                                       rdp_sched_key->port_index,
                                                                       (bcmolt_rdp_tm_sched_node_id)   ((parent_node->db_nodeId >> DB_SCHEDULER_NODE_ID_OFFSET   ) & DB_SCHEDULER_NODE_ID_MASK   ),
                                                                       (bcmolt_rdp_tm_sched_subnode_id)((parent_node->db_nodeId >> DB_SCHEDULER_SUBNODE_ID_OFFSET) & DB_SCHEDULER_SUBNODE_ID_MASK));
            BCMOLT_FIELD_SET(&db_sched->cfg, rdp_tm_sched_cfg_data, hw_node_id, parent_node->nodeId);
            db_commit_rdp_tm_sched(db_sched);
        }
#endif
    }

#if 0
    /* Print current tree */
    /*tm_tree_print_tree(NULL, tree);*/
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return TM_SCHED_NO_ERROR;
}

#ifdef ONU
int tm_tree_sched_modify_shaping(tm_tree *tree, tm_sched_config *sched_cfg, uint8_t state, int reset)
#else
int tm_tree_sched_modify_shaping(tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, const bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, uint8_t state, int reset, tm_rate_limit_cfg rl_cfg[2])
#endif
{
    /************************************************************************/
    /* Scheduler connections (input and/or output ones) can not be modified */
    /* Only allowed modifications:                                          */
    /*    - <state>                     : Scheduler state                   */
    /*    - <c/eir_cfg.rl_cfg>          : CIR/EIR output rate limit config  */
    /*    - <input_info.dwrr_delta_inc> : DWRR0/1 weight                    */
    /************************************************************************/
#ifndef ONU
    const bcmolt_rdp_tm_sched_key     *rdp_sched_key      = rdp_sched_key_ext->key;
    tm_sched_params                    sched_params[2]    = { rdp_sched_cfg->sched_params         ,  rdp_sched_cfg->eir_sched_params};
    tm_shaping                         shaping[2]         = { rdp_sched_cfg->shaping              ,  rdp_sched_cfg->eir_shaping     };
    tm_pck_mode_ovh                    pck_overhead       =   rdp_sched_cfg->pck_overhead;
    uint16_t                           num_hp_inputs      =   rdp_sched_cfg->num_hp_inputs;
#else
    tm_sched_params                   *sched_params       = sched_cfg->sched_params;
    tm_shaping                        *shaping            = sched_cfg->shaping;
    tm_pck_mode_ovh                    pck_overhead       = sched_cfg->pck_overhead;
    uint16_t                           num_hp_inputs      = TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT;
#endif
    tm_sched_list                     *schedulerList      = &tree->schedulerList;
    tm_input_info_list                *inputInfoList;
    tm_priority                        priority[2]        = { sched_params[0].priority            ,  sched_params[1].priority       };
    tm_priority                        dwrr_priority[2]   = { RDP_TM_SCHED_PRIORITY_DWRR0         ,  RDP_TM_SCHED_PRIORITY_DWRR1    };
    tm_output_info                     output_info[2];

    tm_sched       scratchNode;
    tm_input_info  scratchInpInfo[2];
    tm_sched      *node                  = &scratchNode;
    tm_sched      *parent_node           = NULL;
    tm_input_info *input_info[2]         = {&scratchInpInfo[0], &scratchInpInfo[1]};

#ifdef ONU
    uint32_t       db_nodeId             = sched_cfg->db_node_id;
#else
    uint32_t       db_nodeId             = TM_SCHED_GET_DB_NODE_ID(rdp_sched_key_ext->node_id_ext, rdp_sched_key->node_id, rdp_sched_key->subnode_id);
    int            rl_is_enabled;
#endif
    uint16_t       nodeIdx;
    uint16_t       parent_nodeIdx;
    uint8_t        outPort[2]            = {CIR_OUTPUT,EIR_OUTPUT};
    uint8_t        outConnect;
    uint32_t       rl_enable_set         = 0;
    uint32_t       rl_enable_clear       = 0;
    uint8_t        pck_mode_ovh;
    int8_t         tree_pck_ovh1;
    int            packet_shaping        = tree->packet_shaping;
    int            inpIdxHw;
    int            errorCode             = TM_SCHED_NO_ERROR;
    int            i;
    uint16_t       free_idx;

    if (reset)
    {
        for (i = 0; i < 2; i++)
        {
            /* Shaping structure */
#ifndef ONU
            shaping[i].presence_mask      = (i == 0) ? BCMOLT_RDP_TM_SHAPING_PRESENCE_MASK_ALL : 0;
            shaping[i].enable             = TM_SHAPING_ENABLE_DEFAULT;
            shaping[i].burst_size         = TM_SHAPING_BURST_SIZE_DEFAULT;
#else
            shaping[i].enable             = i ? BCMOS_TRUE                    : TM_SHAPING_ENABLE_DEFAULT;
            shaping[i].burst_size         = i ? TM_SHAPING_BURST_SIZE_DEFAULT : 0;
#endif
            shaping[i].rate               = 0;
            shaping[i].actual_rate        = 0;
            shaping[i].actual_burst_size  = 0;
            /* Params structure */
#ifndef ONU
            sched_params[i].presence_mask = 0;
#endif
            sched_params[i].priority      = TM_SCHED_PARAMS_PRIORITY_DEFAULT;
            sched_params[i].weight        = TM_SCHED_PARAMS_WEIGHT_DEFAULT;
        }
    }

    /* Retrieve the nodeIdx from db_nodeId */
    nodeIdx = findSchedulerNodeIdx(schedulerList,db_nodeId,MAX_UINT32,0,&free_idx);

    /* Sanity checks */
    if (nodeIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [       0x%7x           ] - ALARM - Node does not exist\n",db_nodeId);
        return TM_SCHED_ENTRY_UNUSED_ERROR;
    }

    /* Point to scheduler of interest */
    node = &schedulerList->schedulerNode[nodeIdx];

#ifndef ONU
    /* check we can add one more LAG RL scheduler if needed */
    rl_is_enabled = tm_sched_is_rl_update_needed(node, node->input_rl_enable);
    if (IS_LAG_VPORT(tree->vport_id))
    {
        if ((shaping[0].enable || shaping[1].enable) && !rl_is_enabled)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : switch from no RL to RL config\n");
            if (!tm_sched_check_free_lag_rl_node(data_path_vport_port_index_get(tree->vport_id)))
            {
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_modify_shaping  : no more LAG RL scheduler available\n");
                return TM_SCHED_OUT_OF_MEMORY_ERROR;
            }
        }
        else if ((shaping[0].enable == 0) && (shaping[1].enable == 0) && rl_is_enabled)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : switch from RL to no RL config\n");
        }
    }

    int     is_root_node = node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT);
    uint8_t old_state    = node->state;
    uint8_t new_state    = node->state;

    if (reset)
        new_state &= ~(state & (TM_OBJECT_STATE_IMPLICIT_CREATION_BIT | TM_OBJECT_STATE_EXPLICIT_CREATION_BIT | TM_OBJECT_STATE_CONFIGURE_BIT));
    else
        new_state |=  (state & (TM_OBJECT_STATE_IMPLICIT_CREATION_BIT | TM_OBJECT_STATE_EXPLICIT_CREATION_BIT | TM_OBJECT_STATE_CONFIGURE_BIT));

    if (is_root_node && tm_tree_is_physical_vport(tree->vport_id))
    {
        if ((old_state ^ new_state) & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT)
        {
            /* Root node EXPLICIT_CREATION bit will change ==> We need to swap tree description (phy/log) if it relates to a physical vport_id (<64) */
            if (new_state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT)
            {
                if (tree->type & TM_TREE_TYPE_PHY)
                {
                    int log_tree_idx;
                    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - Root node becomes explicit (state[old:new] = [ 0x%02x 0x%02x ]  ==> tree type = 0x%02x - Swap to Logical tree\n",
                               nodeIdx,node->db_nodeId,node->type,node->nodeId,old_state,new_state,tree->type);

                    tree = _tm_tree_swap_to_logical_tree(tree, &log_tree_idx, 0, NULL, -1, 0);

                    if (tree == NULL)
                        return TM_TREE_NO_MEMORY_ERROR;     /* No more free logical tree available */
                }
            }
            else
            {
                assert((tree->type & TM_TREE_TYPE_PHY) == 0);   /* Current tree must be logical one */
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - Root node becomes implicit (state[old:new] = [ 0x%02x 0x%02x ]  ==> tree type = 0x%02x - Swap to Physical tree\n",
                           nodeIdx,node->db_nodeId,node->type,node->nodeId,old_state,new_state,tree->type);

                tree = _tm_tree_swap_to_physical_tree(tree);
            }
        }
    }
#endif

    /* Reload pointers if tree has changed and copy scheduler to scratch */
    schedulerList = &tree->schedulerList;
    inputInfoList = &tree->inputInfoList;
    node          = &scratchNode;
    memcpy(node, &schedulerList->schedulerNode[nodeIdx], sizeof(tm_sched));

    /* Validate RL mode and overhead config */
    errorCode = _tm_tree_sched_validate_pck_mode(tree, node, pck_overhead, &pck_mode_ovh, &tree_pck_ovh1);
    if (errorCode)
        return errorCode;

    /* Reset output_info structure and initialization with configured data */
    _tm_tree_reset_output_info(tree,output_info,2);
    output_info[0].inp_info_ptr = node->cir_cfg.inp_info_ptr;   /* CIR connection can not change */
    output_info[1].inp_info_ptr = node->eir_cfg.inp_info_ptr;   /* EIR connection can not change */

    /* Copy inputInfo to scratch */
    if (output_info[0].inp_info_ptr != NO_DATA)
        memcpy(input_info[0], &inputInfoList->inputInfo[output_info[0].inp_info_ptr], sizeof(tm_input_info));
    if (output_info[1].inp_info_ptr != NO_DATA)
        memcpy(input_info[1], &inputInfoList->inputInfo[output_info[1].inp_info_ptr], sizeof(tm_input_info));

#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - infP[c:e] = [ %5d %5d ]\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,node->cir_cfg.inp_info_ptr,node->eir_cfg.inp_info_ptr);
#endif

#ifdef ONU
    errorCode = tm_sched_getParentNodeIdx(sched_cfg, schedulerList, &parent_nodeIdx, &outConnect);
#else
    errorCode = tm_sched_getParentNodeIdx(rdp_sched_cfg, schedulerList, &parent_nodeIdx, &outConnect);
#endif
    if (errorCode)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_modify_shaping  : tm_sched_getParentNodeIdx         - errorCode = 0x%3x  -  ALARM\n",errorCode);
        return errorCode;
    }

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        parent_node = &schedulerList->schedulerNode[parent_nodeIdx];

        for (i = 0; i < 2; i++)
        {
            if (priority[i] == TM_SCHED_PARAMS_PRIORITY_DEFAULT)
                priority[i]  = dwrr_priority[i];
            else if ((node->config & TM_SCHED_CONFIG_SHIFT_PRIORITY) &&
                     ((priority[i] < RDP_TM_SCHED_PRIORITY_DWRR0) || ((RDP_TM_SCHED_PRIORITY_SP1_BASE <= priority[i]) && (priority[i] < RDP_TM_SCHED_PRIORITY_DWRR1)))
                    )
            {
                priority[i] += 1;
                if ((priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) || (priority[i] == RDP_TM_SCHED_PRIORITY_DWRR1))
                    sched_params[i].weight = TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO;    /* Largest weight (no scaling with other dwrr inputs) in order to be the most priority input */
            }
            if ((outConnect & outPort[i]) &&
                ((priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) || (priority[i] == RDP_TM_SCHED_PRIORITY_DWRR1)))
            {
                output_info[i].idx          = (priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) ? 0 : 1;
                output_info[i].input_weight = (int32_t)(sched_params[i].weight);

                inpIdxHw = (i == 0) ? node->cir_cfg.next_inp_idx : node->eir_cfg.next_inp_idx;
                if (inpIdxHw == NO_DATA)
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_modify_shaping  :pNode [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - infP[0:1]:out[infP:idx] = [ %5d %5d ] [ %5d %4d ] - ALARM can't get inpIdxHw",
                               parent_nodeIdx,parent_node->db_nodeId,parent_node->type,parent_node->nodeId,parent_node->inp_info_ptr[0],parent_node->inp_info_ptr[1],output_info[i].inp_info_ptr,inpIdxHw);
                    return TM_SCHED_CONNECTION_ERROR;
                }
                tm_sched_get_rate(parent_node, inpIdxHw, output_info[i].output_rate);
            }
        }
    }

    /* Validate potential shaping config modification */
    if (node->state & TM_OBJECT_STATE_ACTIVE_BIT)
    {
        validate_rl_cfg_change(&shaping[0], &node->cir_cfg, outConnect & CIR_OUTPUT, &rl_enable_set, &rl_enable_clear);
        validate_rl_cfg_change(&shaping[1], &node->eir_cfg, outConnect & EIR_OUTPUT, &rl_enable_set, &rl_enable_clear);
#ifdef DRV_TM_SCHED_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - RL mods: outConnect = 0x%2x - rl_enable_set = 0x%8x rl_enable_clear = 0x%8x\n",
                   nodeIdx, node->db_nodeId, node->type, node->nodeId, outConnect, rl_enable_set, rl_enable_clear);
#endif
        if (rl_enable_clear)
        {
            /* Artificially increase the RL increment and wait long enough to guarantee a RL update before making the effective shaping modification */
            _tm_tree_sched_set_and_log_entry(tree, nodeIdx, node, TM_OBJECT_MODIFY_NO_NODE_MASK);       /* No node_mask modification needed as RL status does not change */
            _tm_tree_wait_log_entry(tree, 150);                                                         /* Cmd to wait for 150us */
        }
    }

    /************************************************/
    /* Make modifications to node scheduler context */
    /************************************************/

    if (reset)
        node->state &= ~(state & (TM_OBJECT_STATE_IMPLICIT_CREATION_BIT | TM_OBJECT_STATE_EXPLICIT_CREATION_BIT | TM_OBJECT_STATE_CONFIGURE_BIT));
    else
        node->state |=  (state & (TM_OBJECT_STATE_IMPLICIT_CREATION_BIT | TM_OBJECT_STATE_EXPLICIT_CREATION_BIT | TM_OBJECT_STATE_CONFIGURE_BIT));

    /* RL mode configuration */
    node->pck_mode_ovh = pck_mode_ovh;

    /* CIR/EIR Configure Rate Limiting */
    output_info[0].input_rate = convertTmShapingToRlCfg(&shaping[0], &node->cir_cfg.rl_cfg, TM_RL_UPDATE_PER_SECOND, data_path_get_max_aggr_size_by_vport_id(tree->vport_id), outConnect & CIR_OUTPUT, packet_shaping);
    output_info[1].input_rate = convertTmShapingToRlCfg(&shaping[1], &node->eir_cfg.rl_cfg, TM_RL_UPDATE_PER_SECOND, data_path_get_max_aggr_size_by_vport_id(tree->vport_id), outConnect & EIR_OUTPUT, packet_shaping);
    node->rate[RATE_REF ][0]  = MIN(output_info[0].input_rate,output_info[0].output_rate[RATE_REF ]);
    node->rate[RATE_REF ][1]  = MIN(output_info[1].input_rate,output_info[1].output_rate[RATE_REF ]);
    node->rate[RATE_PEAK][0]  = MIN(output_info[0].input_rate,output_info[0].output_rate[RATE_PEAK]);
    node->rate[RATE_PEAK][1]  = MIN(output_info[1].input_rate,output_info[1].output_rate[RATE_PEAK]);
#ifndef ONU
    rl_cfg[0] = node->cir_cfg.rl_cfg;
    rl_cfg[1] = node->eir_cfg.rl_cfg;
#endif
#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx] = [ %5d ] - rate[0:1] = ref[ %9d %9d ] peak[ %9d %9d ]\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,parent_nodeIdx,node->rate[RATE_REF][0],node->rate[RATE_REF][1],node->rate[RATE_PEAK][0],node->rate[RATE_PEAK][1]);
#if 0
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx] = [ %5d ] - MIN(in:out) = [ %9d %9d ] ref[ %9d %9d ] peak[ %9d %9d ]\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,parent_nodeIdx,output_info[0].input_rate,output_info[1].input_rate,output_info[0].output_rate[RATE_REF],output_info[1].output_rate[RATE_REF],output_info[0].output_rate[RATE_PEAK],output_info[1].output_rate[RATE_PEAK]);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx] = [ %5d ] - rate[0:1] = ref[ %9d %9d ] peak[ %9d %9d ] = MIN(in:out) = [ %9d %9d ] ref[ %9d %9d ] peak[ %9d %9d ]\n",
               nodeIdx,node->db_nodeId,node->type,node->nodeId,parent_nodeIdx,node->rate[RATE_REF][0],node->rate[RATE_REF][1],node->rate[RATE_PEAK][0],node->rate[RATE_PEAK][1],
               output_info[0].input_rate,output_info[1].input_rate,output_info[0].output_rate[RATE_REF],output_info[1].output_rate[RATE_REF],output_info[0].output_rate[RATE_PEAK],output_info[1].output_rate[RATE_PEAK]);
#endif
#endif

    /* Estimate hp_num - CIR & EIR config must be completed to get right estimation */
    node->hp_num = calcSchedulerHpNum(node, num_hp_inputs);

    /* Save internal data structure */
    _tm_tree_pck_ovh_set_and_log_entry  (tree, 1                          , tree_pck_ovh1   , TM_OBJECT_MODIFY);   /* Save tree packet_overhead[1]            to internal data structures and HW memory */
    _tm_tree_sched_set_and_log_entry    (tree, nodeIdx                    , node            , TM_OBJECT_MODIFY);   /* Save the current scheduler node context to internal data structures and HW memory */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[0].inp_info_ptr, input_info[0], 1, TM_OBJECT_MODIFY);   /* Save CIR related InputInfo if connected to internal data structures and HW memory */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[1].inp_info_ptr, input_info[1], 1, TM_OBJECT_MODIFY);   /* Save EIR related InputInfo if connected to internal data structures and HW memory */

#if (defined(DRV_TM_TREE_DBG) || defined(DRV_TM_SCHED_DBG))
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping--: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx:dnId:typ:ifP:#dw] = [ %5d 0x%6x 0x%2x : %5d %5d : %3d %3d ] #hp[st:cfg:iQ:iR]=%3d 0x[%2x %2x %8x %8x]\n",
             nodeIdx,node->db_nodeId,node->type,node->nodeId,
             node->next_nodeIdx,parent_node?parent_node->db_nodeId:NO_DATA,parent_node?parent_node->type:0xFF,parent_node?parent_node->inp_info_ptr[0]:NO_DATA,parent_node?parent_node->inp_info_ptr[1]:NO_DATA,
             parent_node?parent_node->dwrr_inp_count[0]:0,parent_node?parent_node->dwrr_inp_count[1]:0,
             node->hp_num,node->state,node->config,node->input_type,node->input_rl_enable);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_modify_shaping--: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - [c|e][ifP:nIdx:RLen:max:inc]  = [ %5d %5d : 0x%2x %5d %5d | %5d %5d : 0x%2x %5d %5d ]\n",
             nodeIdx,node->db_nodeId,node->type,node->nodeId,
             node->cir_cfg.inp_info_ptr,node->cir_cfg.next_inp_idx,node->cir_cfg.rl_cfg.enable_exp,node->cir_cfg.rl_cfg.max,node->cir_cfg.rl_cfg.delta_inc,
             node->eir_cfg.inp_info_ptr,node->eir_cfg.next_inp_idx,node->eir_cfg.rl_cfg.enable_exp,node->eir_cfg.rl_cfg.max,node->eir_cfg.rl_cfg.delta_inc);
#endif

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[0]);
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[1]);
    }

#ifndef ONU
    /* add or remove the LAG RL scheduler if needed */
    if (IS_LAG_VPORT(tree->vport_id))
    {
        int enable_rl = tm_sched_is_rl_update_needed(node, node->input_rl_enable);
        if (rl_is_enabled && !enable_rl)
            tm_sched_update_lag_rl_num_cfg_nodes(data_path_vport_port_index_get(tree->vport_id), -1);
        if (!rl_is_enabled && enable_rl)
            tm_sched_update_lag_rl_num_cfg_nodes(data_path_vport_port_index_get(tree->vport_id), 1);
    }
#endif

#if 0
    /* Print current tree */
    /*tm_tree_print_tree(NULL, tree);*/
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return TM_SCHED_NO_ERROR;
}

#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
int tm_tree_sched_change_type_pre_freeze(tm_tree *tree, tm_sched_type_change_info *sched_type_change_info, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmolt_rdp_tm_sched_node_type sched_type, uint16_t *actual_hw_node_id)
{
    const bcmolt_rdp_tm_sched_key  *rdp_sched_key           = rdp_sched_key_ext->key;
    tm_sched_list                  *schedulerList           = &tree->schedulerList;
    tm_tree_schedulerMem_status    *schedulerMemStatus      = &tree->schedulerMemStatus;
    tm_input_info_list             *inputInfoList           = &tree->inputInfoList;
    tm_tree_inp_info_ptr_tlb       *inputInfoPtr            = &tree->inputInfoPtr;
    tm_tree_inputInfoMem_status    *inputInfoStatus         = &tree->inputInfoStatus;
    tm_object_list                 *int_object_list         = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_sched                       *schedulerNode           = schedulerList->schedulerNode;
    uint8_t                        *status4inpPtr           = inputInfoStatus->status4inp;

    tm_sched_mod_info              *sched_mod_info          = &sched_type_change_info->sched_mod_info;
    tm_connect_mod_list            *connect_mod_list        = &sched_type_change_info->connect_mod_list;
    tm_sched                       *src_node                = &sched_mod_info->src_node;
    tm_sched                       *dst_node                = &sched_mod_info->dst_node;
    uint16_t                       *src_nodeIdx             = &sched_mod_info->src_nodeIdx;
    uint16_t                       *dst_nodeIdx             = &sched_mod_info->dst_nodeIdx;
    uint16_t                       *dwrr[2]                 = {&sched_mod_info->dwrr_mapping[0][0], &sched_mod_info->dwrr_mapping[1][0]};
    tm_connect_info                *connect_info            = connect_mod_list->connect_info;
    int                             nb_connect_mod          = 0;

    uint32_t                        db_nodeId               = TM_SCHED_GET_DB_NODE_ID(rdp_sched_key_ext->node_id_ext, rdp_sched_key->node_id, rdp_sched_key->subnode_id);
    uint8_t                         src_type;
    uint8_t                         dst_type;
    int                             input_type;

    tm_input_info                   scratchInpInfo;
    tm_input_info                  *src_input_info;
    tm_input_info                  *dst_input_info          = &scratchInpInfo;
    uint16_t                        src_inp_info_ptr;
    uint16_t                        dst_inp_info_ptr;
    tm_output_info                  output_info;

    uint8_t                        *status4inp;
    int                             newInp4Seg              = 0;

    tm_input_info_mem_change        input_info_mem_change;
    int                             bitIdx;

    uint16_t                       *segPtr;
    uint8_t                         segType;
    int                             segIdx;
    tm_extra_inp_info_ptr_state     extra_ptr_state;

    int                             hw_src_inp_idx_end;
    int                             hw_src_inp_idx          = 0;
    int                             hw_dst_inp_idx          = 0;
    int                             length;

    tm_input_group_cfg             *regular_group_cfg;
    int                            *regular_inp_idx;
    int                            *ultrawide_inp_idx;

    int                             errorCode               = TM_SCHED_NO_ERROR;

    *actual_hw_node_id  = NO_DATA;

    /* --------------------------- */
    /* -- Initial sanity checks -- */
    /* --------------------------- */

    /* Scheduler (requested) type validation (currently, only supporting Regular and UltraWide types) */
    switch (sched_type)
    {
        case BCMOLT_RDP_TM_SCHED_NODE_TYPE_REGULAR_NODE:
            dst_type = REGULAR_NODE;
            break;
        case BCMOLT_RDP_TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE:
            dst_type = ULTRAWIDE_NODE;
            break;
        default:
            return TM_SCHED_TYPE_ERROR;
    }

    /* Retrieve the nodeIdx from db_nodeId for the scheduler whose type has to be modified and store it */
    *src_nodeIdx = findSchedulerNodeIdx(schedulerList, db_nodeId, MAX_UINT32, 0, dst_nodeIdx);

    /* Sanity check - Verify that node exists */
    if (*src_nodeIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_change_type [pre_freeze]: src Node [dnId = 0x%6x]  -  Node does not exist!                    -  ALARM\n",db_nodeId);
        return TM_SCHED_ENTRY_UNUSED_ERROR;
    }

    /* Sanity check - Verify that there is still a place for a new node in the internal scheduler list */
    if (*dst_nodeIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_change_type [pre_freeze]: src Node [dnId = 0x%6x]  -  No place in the internal scheduler list -  ALARM\n",db_nodeId);
        return TM_SCHED_NO_MEMORY_ERROR;
    }

    /* Copy to scratch the source scheduler (it will eventually be removed in post freeze actions) */
    memcpy(src_node, &schedulerNode[*src_nodeIdx], sizeof(tm_sched));

    /* Sanity check - Verify that source/destination schedulers types are the expected ones */
    src_type = src_node->type & TYPE_MASK;
    if (((src_type != REGULAR_NODE) && (src_type != ULTRAWIDE_NODE))    /* Type change only supported for REGULAR_NODE and ULTRAWIDE_NODE scheduler */
        || (src_type == dst_type)                                       /* No type change */
       )
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_change_type [pre_freeze]: src Node [idx:dnId:nId:type] = [%2d : 0x%2x : %2d : 0x%2x], requested type = 0x%2x - Type incompatibility -  ALARM\n",
                   *src_nodeIdx, db_nodeId, src_node->nodeId, src_node->type, dst_type);
        return TM_SCHED_TYPE_ERROR;
    }

#ifdef GENERIC_SCHEDULER_V2_DBG
#if 0
    /* Initial tree print */
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_change_type [pre_freeze]: RDP TM sched [nodeId = %d, subnode_id = %d] type change [%d]: Node [idx:dnId:nId:old->new type] = [%3d : 0x%2x : %2d : 0x%x -> 0x%x]\n",
                   rdp_sched_key->node_id, rdp_sched_key->subnode_id, sched_type, *src_nodeIdx, db_nodeId, src_node->nodeId, src_type, dst_type & TYPE_MASK);
    tm_tree_print_tree(NULL, tree);
#endif
#endif

    /* ------------------------ */
    /* -- Pre freeze actions -- */
    /* ------------------------ */

    /* Copy to scratch the scheduler to modify */
    memcpy(dst_node, src_node, sizeof(tm_sched));

    /* Assign destination scheduler nodeId, type and reset inp_info_ptr[] pointers */
    duplicate_scheduler_node(dst_node, dst_type, schedulerMemStatus, inputInfoList, int_object_list);

#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_change_type [pre_freeze]: src Node [idx:dnId:nId:type] = [%2d : 0x%2x : %2d : 0x%2x] - SW [sp0, dwrr0, sp1, dwrr1] = [%3d, %3d, %3d, %3d], hp_num = %2d, [state, cfg] = [0x%x, 0x%x]\n",
               *src_nodeIdx,src_node->db_nodeId,src_node->nodeId, src_node->type, 0, src_node->group_cfg.dwrr0_offset, src_node->group_cfg.sp1_offset, src_node->group_cfg.dwrr1_offset, src_node->hp_num, src_node->state, src_node->config);

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "                                      : dst Node [idx:dnId:nId:type] = [%2d : 0x%2x : %2d : 0x%2x] - SW [sp0, dwrr0, sp1, dwrr1] = [%3d, %3d, %3d, %3d], hp_num = %2d, [state, cfg] = [0x%x, 0x%x]\n",
               *dst_nodeIdx,dst_node->db_nodeId,dst_node->nodeId, dst_node->type, 0, dst_node->group_cfg.dwrr0_offset, dst_node->group_cfg.sp1_offset, dst_node->group_cfg.dwrr1_offset, dst_node->hp_num, dst_node->state, dst_node->config);

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "                                      : duplicate inpInfo entries from src node #%d to dst node #%d\n", *src_nodeIdx, *dst_nodeIdx);
#endif

    /* Reset input_info_mem_change to no backup (no status change) */
    memset(&input_info_mem_change, 0, sizeof(tm_input_info_mem_change));

    /* Some initializations */
    hw_src_inp_idx_end = src_node->group_cfg.dwrr1_end;
    if (src_type == REGULAR_NODE)
    {
        input_type         = (src_node->type>>INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK;
        hw_src_inp_idx_end = MIN(hw_src_inp_idx_end, 4 << input_type);
        regular_group_cfg  = &src_node->group_cfg;
        regular_inp_idx    = &hw_src_inp_idx;
        ultrawide_inp_idx  = &hw_dst_inp_idx;
    }
    else
    {
        regular_group_cfg = &dst_node->group_cfg;
        regular_inp_idx   = &hw_dst_inp_idx;
        ultrawide_inp_idx = &hw_src_inp_idx;
    }

    memset(dwrr[0], 0xFF, 8 * sizeof(uint16_t));
    memset(dwrr[1], 0xFF, 8 * sizeof(uint16_t));

    /* Scan all src_node inputs and map the connected inputs to dst_node:
       -> For all src_node inputs, duplicate the input_info entry to the right
          location in the to-be-assigned input_info segments of the dst_node */
    while (hw_src_inp_idx < hw_src_inp_idx_end)
    {
        getInputInfoSegPtr(src_node, inputInfoPtr, src_node->type, hw_src_inp_idx, &segPtr, &segType, &segIdx, &extra_ptr_state, 0);

        if (segPtr == NULL)
        {
            /* No inputs connected anymore */
            hw_src_inp_idx = hw_src_inp_idx_end;
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_change_type [pre_freeze]: no inputs connected anymore = %d\n",hw_src_inp_idx);
        }
        else
        {
            length = MIN((segLength[segType] - segIdx),(hw_src_inp_idx_end - hw_src_inp_idx));

            if (*segPtr == NO_DATA)
            {
                /* No inputs connected on the complete segment */
                hw_src_inp_idx += length;
#ifdef GENERIC_SCHEDULER_V2_DBG
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "                          [pre_freeze]: no more inputs connected on this segment, moving to hw_inp_idx = %3d\n", hw_src_inp_idx);
#endif
            }
            else
            {
                src_inp_info_ptr    = *segPtr + segIdx;
                status4inp          = status4inpPtr + (src_inp_info_ptr >> 2);
                bitIdx              = src_inp_info_ptr & 0x3;

#ifdef GENERIC_SCHEDULER_V2_DBG
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "                          [pre_freeze]: [*segPtr = %3d], segType = %d, segIdx = %d, length = %2d\n", *segPtr, segType, segIdx, length);
#endif
                /* Scan all connected entries of the original node and adapt the internal input info entries for the new node */
                while (length > 0)
                {
                    if ((*status4inp >> bitIdx) & 0x1)
                    {
                        /* Input Info present at position src_inp_info_ptr corresponding to hw_src_inp_idx input of src_node */
                        src_input_info = &inputInfoList->inputInfo[src_inp_info_ptr];

                        /* Find corresponding hw_src_inp_idx in dst node (hw_dst_inp_idx) */
                        hw_dst_inp_idx = _tm_tree_sched_convert_input_idx_src_to_dst(tree, src_type, dst_type, hw_src_inp_idx, &src_node->group_cfg, &dst_node->group_cfg, &dst_node->dwrr_inp_count[0]);

                        if (hw_dst_inp_idx != NO_DATA)  /* idx is valid/within allowed range */
                        {
                            int dwrr_idx = get_dwrr_group_index(src_node, hw_src_inp_idx);
                            int idx;
                            if (dwrr_idx != NO_DWRR)
                            {
                                idx = *regular_inp_idx   - ((dwrr_idx == 0) ? regular_group_cfg->dwrr0_offset : regular_group_cfg->dwrr1_offset);
                                assert((idx >= 0) && (idx < 8));
                                dwrr[dwrr_idx][idx] = *ultrawide_inp_idx;
                            }

                            if (((src_node->input_type | src_node->input_rl_enable) & (1 << hw_src_inp_idx)) && !(src_input_info->state & TM_OBJECT_STATE_ACTIVE_BIT))
                                assert(0);

                            /* Update dst node input type (queue or scheduler) and rl_enable bitmap fields */
                            if (src_input_info->state & TM_OBJECT_STATE_ACTIVE_BIT)
                            {
                                if (   ((dst_type == REGULAR_NODE) && (hw_dst_inp_idx < 32))
                                    || ((dst_type >= WIDE_NODE)    && (hw_dst_inp_idx < 16))  /* Only relevant for SP inputs */
                                   )
                                {
                                    /* remap input type and rl_enable */
                                    if ((src_node->input_type      &  (1 << hw_src_inp_idx)) || ((src_type >= WIDE_NODE) && (hw_src_inp_idx >= 16)))
                                        dst_node->input_type       |= (1 << hw_dst_inp_idx);
                                    if  (src_node->input_rl_enable &  (1 << hw_src_inp_idx))
                                        dst_node->input_rl_enable  |= (1 << hw_dst_inp_idx);
                                }
                            }

                            /* Potentially assign an Input Info segment to dst_node and determine dst_inp_info_ptr location in this segment */
                            if ((errorCode = tm_tree_sched_create_input_connection(tree, dst_node, *dst_nodeIdx, &hw_dst_inp_idx, (src_input_info->object_idx & TM_INPUT_INFO_SCHEDULER) ? TM_OBJECT_SCHEDULER : TM_OBJECT_QUEUE, &output_info, &newInp4Seg, &input_info_mem_change)) != TM_SCHED_NO_ERROR)
                            {
                                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "                          [pre_freeze]: tm_tree_sched_create_input_connection: hw_[src, dst]_inp_idx = [%d, %d] - errorCode = 0x%3x - ALARM\n", hw_src_inp_idx, hw_dst_inp_idx, errorCode);
                                if (input_info_mem_change.nb_change)
                                    tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);
                                return errorCode;
                            }

                            /* Input Info mapping: src[ src_inp_info_ptr : hw_src_inp_idx ] <=> dst[ dst_inp_info_ptr : hw_dst_inp_idx ] */
                            dst_inp_info_ptr                        = output_info.inp_info_ptr;

                            /* Copy to scratch the Input Info to move */
                            memcpy(dst_input_info, src_input_info, sizeof(tm_input_info));

                            /* Log information about Input Info connection modifications */
                            connect_info->src_object_idx            = src_input_info->object_idx;
                            connect_info->src_segPtr                = segPtr;
                            connect_info->src_segType               = segType;

                            connect_info->dest_info[0].inp_info_ptr = src_inp_info_ptr;
                            connect_info->dest_info[0].nodeIdx      = *src_nodeIdx;
                            connect_info->dest_info[0].nodeId       = src_node->nodeId;
                            connect_info->dest_info[0].inp_idx      = hw_src_inp_idx;

                            connect_info->dest_info[1].inp_info_ptr = dst_inp_info_ptr;
                            connect_info->dest_info[1].nodeIdx      = *dst_nodeIdx;
                            connect_info->dest_info[1].nodeId       = dst_node->nodeId;
                            connect_info->dest_info[1].inp_idx      = hw_dst_inp_idx;

#ifdef GENERIC_SCHEDULER_V2_DBG
                            char *inputPrio;
                            if (hw_src_inp_idx < 8)
                                inputPrio = " SP0 ";
                            else
                            {
                                if (src_type == REGULAR_NODE)
                                    inputPrio = (hw_src_inp_idx < src_node->group_cfg.sp1_offset) ? "DWRR0" : (hw_src_inp_idx < src_node->group_cfg.dwrr1_offset) ? " SP1 " : "DWRR1";
                                else
                                    inputPrio = (hw_src_inp_idx < 16)                             ? " SP1 " : (hw_src_inp_idx < 272)                              ? "DWRR0" : "DWRR1";
                            }
                            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "                          [pre_freeze]: duplicating inpInfo# [%3d -> %3d]: [%s] hw_inp_idx = [%3d -> %3d], dst dwrr_inp_cnt: [%3d, %3d]\n",
                                src_inp_info_ptr, dst_inp_info_ptr, inputPrio, hw_src_inp_idx, hw_dst_inp_idx,
                                dst_node->dwrr_inp_count[0], dst_node->dwrr_inp_count[1]);
#endif
                            /* Now that all validation and preparation work has been made, save new Input Info to internal data structure and, if original objects were active, write them to the HW memory too     */
                            /* Note that even if Input Info is written to HW memory with active state, it won't be used as not (yet) pointed by any source scheduler, nor referred as input by any parent scheduler */
                            /* Those two last actions will have to be implemented during freeze process.                                                                                                            */
                            _tm_tree_inputinfo_set_and_log_entry(tree, dst_inp_info_ptr, dst_input_info, 1, TM_OBJECT_NOP);     /* Save CIR/EIR related InputInfo to internal data structures and, if active, to HW memory   */
                                                                                                                                /* action is TM_OBJECT_NOP as active objects will however be overwritten during freeze phase */

                            connect_info++;
                            nb_connect_mod++;
                        }
                        else
                            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "                          [pre_freeze]: skipping invalid src input: hw_[src -> dst]inp_idx = [%3d -> %3d]\n", hw_src_inp_idx, hw_dst_inp_idx);
                    }
                    length--;
                    hw_src_inp_idx++;
                    src_inp_info_ptr++;
                    bitIdx++;
                    status4inp += (bitIdx>>2);
                    bitIdx     &= 0x3;
                }
            }
        }
    }

    /* Save the number of Input Info changes */
    connect_mod_list->nb = nb_connect_mod;

#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "                          [pre_freeze]: type = 0x%2x -> 0x%2x - dwrr[0] = [ %5d %5d %5d %5d %5d %5d %5d %5d ]\n",
               src_type, dst_type, dwrr[0][0], dwrr[0][1], dwrr[0][2], dwrr[0][3], dwrr[0][4], dwrr[0][5], dwrr[0][6], dwrr[0][7]);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "                          [pre_freeze]: type = 0x%2x -> 0x%2x - dwrr[1] = [ %5d %5d %5d %5d %5d %5d %5d %5d ]\n",
               src_type, dst_type, dwrr[1][0], dwrr[1][1], dwrr[1][2], dwrr[1][3], dwrr[1][4], dwrr[1][5], dwrr[1][6], dwrr[1][7]);
#endif

    if (input_info_mem_change.nb_change)
        tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

    /* Now that all validation and preparation work has been made, save internal data structure and potentially write it to HW memory BUT do not modify the node mask */
    _tm_tree_sched_set_and_log_entry(tree, *dst_nodeIdx, dst_node, TM_OBJECT_INIT_NO_NODE_MASK);      /* Save the new scheduler node context to internal data structures and HW memory */

    /* Return scheduler new hw_node_id location */
    *actual_hw_node_id = dst_node->nodeId;

    return errorCode;
}

int tm_tree_sched_change_type_freeze(tm_tree *tree, tm_sched_type_change_info *sched_type_change_info)
{
    tm_queue_list                  *queueList               = &tree->queueList;
    tm_sched_list                  *schedulerList           = &tree->schedulerList;
    tm_queue                       *queueData               = queueList->queueData;
    tm_sched                       *schedulerNode           = schedulerList->schedulerNode;

    tm_sched_mod_info              *sched_mod_info          = &sched_type_change_info->sched_mod_info;
    tm_connect_mod_list            *connect_mod_list        = &sched_type_change_info->connect_mod_list;
    tm_sched                       *src_node                = &sched_mod_info->src_node;
    tm_sched                       *dst_node                = &sched_mod_info->dst_node;
#ifdef GENERIC_SCHEDULER_V2_DBG
    uint16_t                        src_nodeIdx             = sched_mod_info->src_nodeIdx;
    uint16_t                        dst_nodeIdx             = sched_mod_info->dst_nodeIdx;
#endif
    tm_connect_info                *connect_info            = connect_mod_list->connect_info;   /* Pointer to the list of changes */
    tm_queue                        scratchQueue;
    tm_sched                        scratchNode;
    tm_queue                       *queue                   = &scratchQueue;
    tm_sched                       *node                    = &scratchNode;
    bcmos_bool                      is_scheduler_active;
    uint16_t                        object_idx;
    uint16_t                        idx;
    int                             i;
    int                             errorCode               = TM_SCHED_NO_ERROR;

    /* Scheduler active state - If node is active, HW modifications must be implemented and applied while GSU is freezed */
    is_scheduler_active = (src_node->state & TM_OBJECT_STATE_ACTIVE_BIT) ? BCMOS_TRUE : BCMOS_FALSE;

    /* -------------------- */
    /* -- Freeze actions -- */
    /* -------------------- */
    if (is_scheduler_active)
    {
#ifdef GENERIC_SCHEDULER_V2_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_change_type [    freeze]: src Node [idx:dnId:nId:type] = [%2d : 0x%2x : %2d : 0x%2x] - dst Node [idx:dnId:nId:type] = [%2d : 0x%2x : %2d : 0x%2x] - Log HW freeze start\n",
                   src_nodeIdx,src_node->db_nodeId,src_node->nodeId, src_node->type, dst_nodeIdx,dst_node->db_nodeId,dst_node->nodeId, dst_node->type);
#endif
        _tm_tree_gsu_freeze_log_entry(tree, src_node->nodeId);
    }

    /***************************************************************************************************/
    /* Modify on the fly the Input Info source object config in internal data structure and HW memory: */
    /*     -> all src node inputs will be connected to the dst node inputs                             */
    /***************************************************************************************************/

    for (i = 0; i < connect_mod_list->nb; i++)
    {
        object_idx = connect_info->src_object_idx;
        idx        = object_idx & TM_INPUT_INFO_IDX_MASK;

        if (object_idx & TM_INPUT_INFO_SCHEDULER)
        {
            /* Input Info source object is a scheduler */
            memcpy(node, &schedulerNode[idx], sizeof(tm_sched));

            node->next_nodeIdx = connect_info->dest_info[1].nodeIdx;
            node->next_nodeId  = connect_info->dest_info[1].nodeId;

            if ((object_idx & TM_INPUT_INFO_EIR_OUTPUT) == 0)
            {
                node->cir_cfg.inp_info_ptr = connect_info->dest_info[1].inp_info_ptr;
                node->cir_cfg.next_inp_idx = connect_info->dest_info[1].inp_idx;
            }
            else
            {
                node->eir_cfg.inp_info_ptr = connect_info->dest_info[1].inp_info_ptr;
                node->eir_cfg.next_inp_idx = connect_info->dest_info[1].inp_idx;
            }

            /* Modify input_info source scheduler */
            _tm_tree_sched_set_and_log_entry(tree, idx, node, TM_OBJECT_MODIFY_NO_NODE_MASK);
        }
        else
        {
            /* Input Info source object is a queue */
            memcpy(queue, &queueData[idx], sizeof(tm_queue));

            queue->next_nodeIdx         = connect_info->dest_info[1].nodeIdx;
            queue->next_nodeId          = connect_info->dest_info[1].nodeId;
            queue->out_cfg.inp_info_ptr = connect_info->dest_info[1].inp_info_ptr;
            queue->out_cfg.next_inp_idx = connect_info->dest_info[1].inp_idx;

            /* Modify input_info source queue */
            _tm_tree_queue_set_and_log_entry(tree, idx, queue, TM_OBJECT_MODIFY);
        }

        /* Copy input_info entry to its new HW location */
        _tm_tree_inputinfo_log_hw_copy(tree, connect_info->dest_info[0].inp_info_ptr, connect_info->dest_info[1].inp_info_ptr);

        connect_info++;
    }

    /* Switch to new scheduler: Adapt dst node status, occupancy vector, current input selected and update node_mask accordingly */
    if (is_scheduler_active)
    {
        _tm_tree_sched_log_hw_context_swap(tree, sched_mod_info);

#ifdef GENERIC_SCHEDULER_V2_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_change_type [    freeze]: src Node [idx:dnId:nId:type] = [%2d : 0x%2x : %2d : 0x%2x] - dst Node [idx:dnId:nId:type] = [%2d : 0x%2x : %2d : 0x%2x] - Log HW freeze stop\n",
                   src_nodeIdx,src_node->db_nodeId,src_node->nodeId, src_node->type, dst_nodeIdx,dst_node->db_nodeId,dst_node->nodeId, dst_node->type);
#endif
        _tm_tree_gsu_unfreeze_log_entry(tree, dst_node->nodeId);
    }

    return errorCode;
}

int tm_tree_sched_change_type_post_freeze(tm_tree *tree, tm_sched_type_change_info *sched_type_change_info)
{
    tm_sched_list                  *schedulerList           = &tree->schedulerList;
    tm_tree_schedulerMem_status    *schedulerMemStatus      = &tree->schedulerMemStatus;
    tm_input_info_list             *inputInfoList           = &tree->inputInfoList;
    tm_tree_inp_info_ptr_tlb       *inputInfoPtr            = &tree->inputInfoPtr;
    tm_tree_inputInfoMem_status    *inputInfoStatus         = &tree->inputInfoStatus;
    tm_object_list                 *int_object_list         = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);

    tm_sched_mod_info              *sched_mod_info          = &sched_type_change_info->sched_mod_info;
    tm_connect_mod_list            *connect_mod_list        = &sched_type_change_info->connect_mod_list;
    tm_sched                       *src_node                = &sched_mod_info->src_node;
    tm_sched                       *dst_node                = &sched_mod_info->dst_node;
    uint16_t                        src_nodeIdx             =  sched_mod_info->src_nodeIdx;
    uint16_t                        dst_nodeIdx             =  sched_mod_info->dst_nodeIdx;
    tm_connect_info                *connect_info            = connect_mod_list->connect_info;

    uint8_t                         src_type                = src_node->type & TYPE_MASK;

    tm_input_info_mem_change        input_info_mem_change;
    uint16_t                       *segPtr;
    uint8_t                         segType;
    tm_extra_inp_info_ptr_state     extra_ptr_state;
    tm_input_info                   empty_input_info;
    tm_input_info                  *dst_input_info;
    int                             newInp4Seg              = 0;
    int                             i;

    int                             errorCode               = TM_SCHED_NO_ERROR;

    /* ------------------------- */
    /* -- Post_freeze actions -- */
    /* ------------------------- */

#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_change_type[post_freeze]: Removing src Node [idx:dnId:nId:type] = [ %d : 0x%x : %d : 0x%x ] - state = 0x%x\n",
               src_nodeIdx, src_node->db_nodeId, src_node->nodeId, src_node->type, src_node->state);
#endif

    /* Reset input_info_mem_change to no backup (no status change) */
    memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));

    /* Reset extra_ptr_state variable */
    memset(&extra_ptr_state, 0, sizeof(tm_extra_inp_info_ptr_state));
    extra_ptr_state.inp_info_ptr_idx = NO_DATA;

    /* Default value for empty input info entry */
    memset((uint8_t*)&empty_input_info,0,sizeof(tm_input_info));
    empty_input_info.object_idx = NO_DATA;

    /* Remove obsolete src node inputInfo entries (going through all relevant segments in inputInfo) */
    for (i = 0; i < connect_mod_list->nb; i++)
    {
        /* retrieve segment pointer */
        segPtr = connect_info[i].src_segPtr;

        if (*segPtr != NO_DATA)  /* Handle the segment only once */
        {
            segType = connect_info[i].src_segType;

#ifdef GENERIC_SCHEDULER_V2_DBG
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "                         [post_freeze]: Disconnect src Node #%d inputInfo entry: segPtr = %3d, length = %2d\n", src_nodeIdx, *segPtr, segLength[segType]);
#endif
            /* Reset input_info objects from src_node input segments */
            _tm_tree_inputinfo_set_and_log_entry(tree, *segPtr, &empty_input_info, segLength[segType], TM_OBJECT_RESET);

            /* Release just emptied input_info segments */
            errorCode = disconnectInputInfo(inputInfoStatus, segPtr, segType, 0, segLength[segType], &extra_ptr_state, &newInp4Seg, &input_info_mem_change);
        }
    }

    if (input_info_mem_change.nb_change)
        tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

    /* Potentially release 32-inp_info_ptr segment in extra inp_info_ptr table */
    if ((src_type >= WIDE_NODE) && (src_node->inp_info_ptr[1] != NO_DATA))
    {
        inputInfoPtr->occupancy  &= ~((uint64_t)1<<src_node->inp_info_ptr[1]);
        src_node->inp_info_ptr[1] = NO_DATA;
    }

    /* Reset src_node scratch - Particularity: There are currently 2 nodes in the scheduler list with same db_nodeId, the src_node and dst_node. */
    errorCode |= remove_scheduler_node(schedulerList, schedulerMemStatus, src_node->db_nodeId, &src_nodeIdx, src_node, int_object_list);

    /* Save context to internal data structures and HW memory */
    _tm_tree_sched_set_and_log_entry(tree, src_nodeIdx, src_node, TM_OBJECT_RESET);

    /* Adapt CIR/EIR input_info of modified scheduler - No need to apply to HW as unused if source object is a scheduler */
    if (dst_node->cir_cfg.inp_info_ptr != NO_DATA)
    {
        dst_input_info = &inputInfoList->inputInfo[dst_node->cir_cfg.inp_info_ptr];
        dst_input_info->object_idx = TM_INPUT_INFO_SCHEDULER | dst_nodeIdx;
    }
    if (dst_node->eir_cfg.inp_info_ptr != NO_DATA)
    {
        dst_input_info = &inputInfoList->inputInfo[dst_node->eir_cfg.inp_info_ptr];
        dst_input_info->object_idx = TM_INPUT_INFO_SCHEDULER | TM_INPUT_INFO_EIR_OUTPUT | dst_nodeIdx;
    }

#ifdef GENERIC_SCHEDULER_V2_DBG
#if 0
    /* Final tree print */
    tm_tree_print_tree(NULL, tree);
    tm_tree_print_sched_context(NULL, tree->vport_id, 21, dst_node->nodeId);
#endif
#endif

    return errorCode;
}
#endif
#endif

static void _tm_tree_reset_output_info(tm_tree *tree, tm_output_info *output_info, int nb)
{
    int i;

    /* Reset CIR/EIR output info to default values */
    for (i = 0; i < nb; i++)
    {
        output_info[i].idx          = NO_DWRR;
        output_info[i].inp_info_ptr = NO_DATA;
        output_info[i].input_weight = 0;
        output_info[i].input_rate   = 0;
        output_info[i].output_rate[RATE_REF ] = tree->port_speed;
        output_info[i].output_rate[RATE_PEAK] = tree->port_speed;
    }
}

static int _tm_tree_adapt_dwrr_weight(tm_tree *tree, uint16_t nodeIdx, tm_output_info *output_info)
{
    tm_sched_list                 *schedulerList   = &tree->schedulerList;
    tm_object_list                *int_object_list = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_object_list                *hw_object_list  = tm_util_object_list_get(tree, OBJECT_LIST_HARDWARE);
    tm_input_info_list            *inputInfoList   = &tree->inputInfoList;
    tm_tree_inputInfoMem_status   *inputInfoStatus = &tree->inputInfoStatus;
    tm_tree_inp_info_ptr_tlb      *inputInfoPtr    = &tree->inputInfoPtr;
    tm_input_info                 *inputInfo       = inputInfoList->inputInfo;
    int                            packet_shaping  = tree->packet_shaping;
    tm_extra_inp_info_ptr_state    extra_ptr_state;
    tm_sched                      *node;
    tm_input_info_segment          input_info_segment;

    uint8_t   dwrr_idx          = output_info->idx;             /* DWRR index to which new input is dis/connected    */
    uint16_t  input_ptr         = output_info->inp_info_ptr;    /* New input pointer in input info memory            */
    int32_t   input_weight      = output_info->input_weight;    /* New input API weight                              */
    uint32_t  input_rate        = output_info->input_rate;      /* New input rate limitation if any                  */
    uint32_t *output_rate       = output_info->output_rate;     /* DWRR group output rates (ref/peak) limitations    */
    uint8_t   input_log2_rate   = 0;
    int32_t   weight            = 0;
    uint8_t   log2_rate         = 0;
    uint32_t  pd_size_bpc_min   = PD_MIN;
    int32_t   weight_bpc_min    = MAX_UINT16;                   /* API weight for estimation of bytes_per_cycle_min */
#ifdef DWRR_WEIGHT_DBG
    uint8_t   log2_rate_bpc_min = 0;                            /* Input rate for estimation of bytes_per_cycle_min */
#endif
    uint8_t   log2_rate_peak    = tm_util_dec_to_log2(output_rate[RATE_PEAK]);
    uint32_t  ref_rate;
    int32_t   min_weight        = MAX_UINT16;
    int32_t   max_weight        = 0;
    int32_t   total_weight      = 0;                            /* Total API/CLI DWRR weight */
    uint32_t  bytes_per_cycle   = 0;
    uint32_t  pd_size_target    = tree->target_pd_size;
    uint32_t  pd_min            = pd_size_target;
    uint32_t  pd_size;

    uint8_t   type;
    int       input_type;
    int       start_inp_idx_hw;
    int       stop_inp_idx_hw;
    int       inp_idx_hw;
    uint16_t  inp_info_ptr;
    uint16_t *segPtr;
    uint8_t   segType;
    int       segIdx;
    int       length;
    int       bitIdx;
    uint8_t  *status4inpPtr = inputInfoStatus->status4inp;
    uint8_t  *status4inp;
    uint16_t  seg_inp_info_ptr;
    int       n;

    int       errorCode = 0;

    if ((nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT) && (dwrr_idx != NO_DWRR))
    {
        /* Get scheduler whose DWRR weights must be adapted */
        node  = &schedulerList->schedulerNode[nodeIdx];

        dwrr_idx       = dwrr_idx ? 1 : 0;            /* Sanity check */
        type           = node->type & TYPE_MASK;

        /* Define start and stop HW input index of DWRR group */
        if (type != REGULAR_NODE)
        {
            start_inp_idx_hw = (type == REDUCED_NODE) ? 0 : 16;
            if (dwrr_idx)
                start_inp_idx_hw += sched_dwrrNbInputs[type];
            stop_inp_idx_hw  = start_inp_idx_hw + sched_dwrrNbInputs[type];
        }
        else
        {
            input_type       = (node->type>>INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK;
            start_inp_idx_hw = (dwrr_idx == 0) ? node->group_cfg.dwrr0_offset : node->group_cfg.dwrr1_offset;
            stop_inp_idx_hw  = (dwrr_idx == 0) ? node->group_cfg.sp1_offset   : node->group_cfg.dwrr1_end;
            stop_inp_idx_hw  = MIN(stop_inp_idx_hw, 4 << input_type);
        }

#if 0
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight     : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - offset[sp0:dwrr0:sp1:dwrr1:end] = [ %3d %3d %3d %3d %3d ] - packet_shaping = %1d\n",nodeIdx,node->db_nodeId,node->type,node->nodeId,0,node->group_cfg.dwrr0_offset,node->group_cfg.sp1_offset,node->group_cfg.dwrr1_offset,node->group_cfg.dwrr1_end,packet_shaping);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight     : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - [dwrr_idx:input_ptr:input_weight:input_rate] = [ %1d %5d %5d %10d ] - idx_hw[start:stop] = [ %3d %3d ]\n",nodeIdx,node->db_nodeId,node->type,node->nodeId,dwrr_idx,input_ptr,input_weight,input_rate,start_inp_idx_hw,stop_inp_idx_hw);
#endif

        input_log2_rate = tm_util_dec_to_log2(input_rate);

        /* Variable initialization for min/max/tot values search */
        if (input_weight > 0)
        {
            /* The DWRR input connection to consider is to be added */
            min_weight        = input_weight;
            max_weight        = input_weight;
            total_weight      = input_weight;
            weight            = input_weight;
            log2_rate         = input_log2_rate;
            pd_min            = _ref_pd_size(input_log2_rate, log2_rate_peak, pd_size_target);
            pd_size_bpc_min   = pd_min;
            weight_bpc_min    = input_weight;
#ifdef DWRR_WEIGHT_DBG
            log2_rate_bpc_min = MIN(input_log2_rate, log2_rate_peak);
            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight --- : inpInf[%4d].weight = %5d  [min:max]=[ %5d %5d ]  bpc[r:w]=[ %9d %5d ] - in[rate:w]=[ %9d  %5d ] rate_ln2[in:pk]=[ %9d %9d ] - #dw%1d min/max APIw new\n",
                       input_ptr,input_weight,min_weight,max_weight,(1<<log2_rate_bpc_min),weight_bpc_min,(1<<log2_rate),weight,input_log2_rate,log2_rate_peak,dwrr_idx); */
#endif
        }

        inp_idx_hw = start_inp_idx_hw;
        while (inp_idx_hw < stop_inp_idx_hw)
        {
            errorCode = getInputInfoSegPtr(node, inputInfoPtr, node->type, inp_idx_hw, &segPtr, &segType, &segIdx, &extra_ptr_state, 0);
            if (errorCode)
                return errorCode;

            if (segPtr == NULL)
            {
                /* No input connected anymore */
                inp_idx_hw = stop_inp_idx_hw;
            }
            else
            {
                length = MIN((segLength[segType] - segIdx),(stop_inp_idx_hw - inp_idx_hw));

                if (*segPtr==NO_DATA)
                {
                    /* No input connected on the complete segment */
                    inp_idx_hw += length;
                }
                else
                {
                    inp_info_ptr = *segPtr + segIdx;
                    status4inp   = status4inpPtr + (inp_info_ptr >> 2);
                    bitIdx       = inp_info_ptr & 0x3;

                    /* Adapt the internal input info DWRR weights */
                    while (length > 0)
                    {
                        if ((*status4inp >> bitIdx) & 0x1)
                        {
                            /* Input connected */
                            if (inp_info_ptr != input_ptr)
                            {
                                int32_t api_weight    = inputInfo[inp_info_ptr].api_weight;
                                uint8_t api_log2_rate = inputInfo[inp_info_ptr].log2_rate;

                                if ((api_weight != TM_SCHED_PARAMS_WEIGHT_LOWEST_PRIO ) &&
                                    (api_weight != TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO))
                                {
                                    /* Ceil API input rate with the port peak rate */
                                    api_log2_rate = MIN(api_log2_rate, log2_rate_peak);
                                    pd_size       = _ref_pd_size(api_log2_rate, log2_rate_peak, pd_size_target);

                                    if ((api_weight < min_weight) || ((api_weight == min_weight) && (pd_size < pd_min)))
                                    {
                                        min_weight = api_weight;
                                        pd_min     = pd_size;
                                    }
                                    max_weight     = MAX(api_weight,max_weight);
                                    total_weight  += api_weight;

                                    if (((uint64_t)weight << api_log2_rate) < ((uint64_t)api_weight << log2_rate))
                                    {
                                        /* Store API weight and rate of the input leading to smallest input-based DWRR reference rate */
                                        weight    = api_weight;
                                        log2_rate = api_log2_rate;
                                    }

                                    /* Search for (rate/weight) pair leading to maximum bytes_per_cycle_min */
                                    /*if (((uint64_t)api_weight << log2_rate_bpc_min) < ((uint64_t)weight_bpc_min << api_log2_rate))*/    /* Implementation not taking into account reference PDsize */
                                    if (((uint64_t)api_weight * pd_size_bpc_min) < ((uint64_t)weight_bpc_min * pd_size))                  /* Implementation taking into account reference PDsize */
                                    {
                                        pd_size_bpc_min   = pd_size;
                                        weight_bpc_min    = api_weight;
#ifdef DWRR_WEIGHT_DBG
                                        log2_rate_bpc_min = api_log2_rate;
#endif
                                    }
                                }
#ifdef DWRR_WEIGHT_DBG
                                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight --- : inpInf[%4d].weight = %5d  [min:max]=[ %5d %5d ]  bpc[r:w]=[ %9d %5d ] - in[rate:w]=[ %9d  %5d ] rate_ln2[in:pk]=[ %9d %9d ] - #dw%1d min/max APIw\n",
                                           inp_info_ptr,api_weight,min_weight,max_weight,(1<<log2_rate_bpc_min),weight_bpc_min,(1<<log2_rate),weight,inputInfo[inp_info_ptr].log2_rate,log2_rate_peak,dwrr_idx);
#endif
                            }
                        }
                        length--;
                        inp_idx_hw++;
                        inp_info_ptr++;
                        bitIdx++;
                        status4inp += (bitIdx>>2);
                        bitIdx     &= 0x3;
                    }
                }
            }
        }

        if (total_weight > 0)
        {
            if (!packet_shaping)
            {
            uint32_t bytes_per_cycle_ref;
            uint32_t bytes_per_cycle_min;
            uint32_t bytes_per_cycle_max;
            input_rate = (weight > 0) ? MIN((((uint64_t)total_weight << log2_rate) / weight), MAX_REF_RATE) : MAX_REF_RATE;     /* Smallest input-based DWRR reference rate     */
            ref_rate   = MIN(output_rate[RATE_REF],input_rate);                                                                 /* Reference rate of the DWRR group of interest */

            /* Compute the number of bytes sent in one DWRR cycle at reference rate */
            if (ref_rate < 0x02000000)
                bytes_per_cycle_ref = (125 * ref_rate) / DWRR_WINDOW_PER_SECOND;
            else
                bytes_per_cycle_ref = 125 * (ref_rate / DWRR_WINDOW_PER_SECOND);
            bytes_per_cycle_min = (uint32_t)(((uint64_t)total_weight * pd_size_bpc_min + weight_bpc_min - 1) / weight_bpc_min);
            bytes_per_cycle_max = (uint32_t)(((uint64_t)total_weight * PD_MAX                              ) / max_weight    );         /* Absolute maximum bytes_per_cycle value to satisfy PD_MAX constraint */
            bytes_per_cycle     = MAX(bytes_per_cycle_min,bytes_per_cycle_ref);
            bytes_per_cycle     = MIN(bytes_per_cycle    ,bytes_per_cycle_max);
#ifdef DWRR_WEIGHT_DBG
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight     : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] #dw%1d - Rt[i:oR:P]=[%10u %9u %9u] - min[pd:r:w]=[%4d %9d %5d] - bpc[min:rf][%6d %6d]=%6d\n",
                       nodeIdx,node->db_nodeId,node->type,node->nodeId,dwrr_idx,input_rate,output_rate[RATE_REF],output_rate[RATE_PEAK],pd_size_bpc_min,(1 << log2_rate_bpc_min),weight_bpc_min,bytes_per_cycle_min,bytes_per_cycle_ref,bytes_per_cycle);
#endif

            /* Increase n value up to 3 (=8) if possible */
            n = 0;
            while (((bytes_per_cycle >> (n + 1)) >= (bytes_per_cycle_ref >> DWRR_CYCLE_PER_WINDOW_LOG2)) &&     /* #cycles/DWRR_WINDOW_PER_SECOND >= 4 */
                   ((bytes_per_cycle_min << (n + 1)) <= bytes_per_cycle)
                  )
                n++;
#ifdef DWRR_WEIGHT_DBG
            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight     : ref_rate = %9d  -  [minW:maxW:totW:bytes_per_cycle:n    ] = [%5d:%5d:%9d:%9d:%2d]  -  Final            N value  ==> bytes_per_cycle = %6d\n",ref_rate,min_weight,max_weight,total_weight,bytes_per_cycle,n,bytes_per_cycle>>n); */
#endif

            bytes_per_cycle >>= n;
#ifdef DWRR_WEIGHT_DBG
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight     : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] #dw%1d - [minW:maxW:totW:#bytes/cycle] = [%5d:%5d:%8d:%7d] - [Rref:BpcRef:n] = [%9d %7d %1d]\n",
                       nodeIdx,node->db_nodeId,node->type,node->nodeId,dwrr_idx,min_weight,max_weight,total_weight,bytes_per_cycle,ref_rate,bytes_per_cycle_ref,n);
#endif
            }
        }
        else
        {
            bytes_per_cycle = pd_size_target;
            pd_min          = pd_size_target;
            total_weight    = 1;
            min_weight      = 1;
#ifdef DWRR_WEIGHT_DBG
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight     : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] #dw%1d - [minW:maxW:totW:#bytes/cycle] = [%5d:%5d:%8d:%7d]\n",
                       nodeIdx,node->db_nodeId,node->type,node->nodeId,dwrr_idx,min_weight,max_weight,total_weight,bytes_per_cycle);
#endif
        }

        /* Loop on DWRR inputs to adapt their weights */
        inp_idx_hw = start_inp_idx_hw;
        while ((inp_idx_hw < stop_inp_idx_hw) && !errorCode)
        {
            errorCode = getInputInfoSegPtr(node, inputInfoPtr, node->type, inp_idx_hw, &segPtr, &segType, &segIdx, &extra_ptr_state, 0);
            if (errorCode)
                return errorCode;

            if (segPtr == NULL)
            {
                /* No input connected anymore */
                inp_idx_hw = stop_inp_idx_hw;
            }
            else
            {
                length = MIN((segLength[segType] - segIdx),(stop_inp_idx_hw - inp_idx_hw));

                if (*segPtr==NO_DATA)
                {
                    /* No input connected on the complete segment */
                    inp_idx_hw += length;
                }
                else
                {
                    int      idx                 = 0;
                    uint32_t hw_apply_bitmap     = 0;
                    uint32_t implicit_obj_bitmap = 0;

                    inp_info_ptr = *segPtr + segIdx;
                    status4inp   = status4inpPtr + (inp_info_ptr >> 2);
                    bitIdx       = inp_info_ptr & 0x3;

                    /* Log original internal input_info entry */
                    seg_inp_info_ptr    = inp_info_ptr;

                    input_info_segment.nb                  = length;
                    input_info_segment.hw_apply_bitmap     = (1 << length) - 1;
                    input_info_segment.implicit_obj_bitmap = implicit_obj_bitmap;
                    input_info_segment.input_info_ptr      = &inputInfo[seg_inp_info_ptr];

                    tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO, TM_OBJECT_MODIFY, seg_inp_info_ptr, &input_info_segment);

                    /* Adapt the internal input info DWRR weights */
                    while (length > 0)
                    {
                        if ((*status4inp >> bitIdx) & 0x1)
                        {
                            uint16_t dwrr_delta_inc0 = inputInfo[inp_info_ptr].dwrr_delta_inc;
                            if (inp_info_ptr == input_ptr)
                            {
                                inputInfo[inp_info_ptr].log2_rate  = input_log2_rate;
                                inputInfo[inp_info_ptr].api_weight = (uint16_t)input_weight;
                            }

                            if ((inputInfo[inp_info_ptr].api_weight == TM_SCHED_PARAMS_WEIGHT_LOWEST_PRIO ) ||
                                (inputInfo[inp_info_ptr].api_weight == TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO))
                                inputInfo[inp_info_ptr].dwrr_delta_inc = (inputInfo[inp_info_ptr].api_weight == TM_SCHED_PARAMS_WEIGHT_LOWEST_PRIO) ? DWRR_INC_LOWEST_PRIO : DWRR_INC_HIGHEST_PRIO;
                            else
                            {
                                pd_size = _ref_pd_size(inputInfo[inp_info_ptr].log2_rate, log2_rate_peak, pd_size_target);
                                weight  = inputInfo[inp_info_ptr].api_weight;
                                if (packet_shaping)
                                    inputInfo[inp_info_ptr].dwrr_delta_inc = MIN((((uint64_t)weight << 6) + (min_weight >> 1)) / min_weight, DWRR_INC_HIGHEST_PRIO);
                                else
                                    inputInfo[inp_info_ptr].dwrr_delta_inc = MAX(pd_size ,((uint64_t)weight * bytes_per_cycle + (total_weight >> 1)) / total_weight);
                            }

                            if ((inputInfo[inp_info_ptr].state & (TM_OBJECT_STATE_IMPLICIT_CREATION_BIT | TM_OBJECT_STATE_ACTIVE_BIT)) && (inputInfo[inp_info_ptr].dwrr_delta_inc != dwrr_delta_inc0))
                            {
                                hw_apply_bitmap |= (1 << idx);
                                if (inputInfo[inp_info_ptr].state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT)
                                    implicit_obj_bitmap |= (1 << idx);
                            }

#ifdef DWRR_WEIGHT_DBG
                            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_adapt_dwrr_weight     : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] #dw%1d - idx = %3d  InputInfo[%5d] [object_idx:weight:dwrr_inc] = [ 0x%1x|%5d %5d : %5d -> %5d ]\n",
                                       nodeIdx,node->db_nodeId,node->type,node->nodeId,dwrr_idx,
                                       inp_idx_hw,inp_info_ptr,((inputInfo[inp_info_ptr].object_idx>>14)&0x3),(inputInfo[inp_info_ptr].object_idx&TM_INPUT_INFO_IDX_MASK),inputInfo[inp_info_ptr].api_weight,dwrr_delta_inc0,inputInfo[inp_info_ptr].dwrr_delta_inc);
#endif
                        }
                        length--;
                        inp_idx_hw++;
                        inp_info_ptr++;
                        bitIdx++;
                        status4inp += (bitIdx>>2);
                        bitIdx     &= 0x3;
                        idx++;
                    }

                    /* Log write HW object command */
                    if (hw_apply_bitmap)
                    {
                        input_info_segment.hw_apply_bitmap     = hw_apply_bitmap;
                        input_info_segment.implicit_obj_bitmap = implicit_obj_bitmap;

                        tm_util_object_list_add_entry(hw_object_list, TM_INTERNAL_OBJECT_INPUTINFO, TM_OBJECT_MODIFY, seg_inp_info_ptr, &input_info_segment);
                    }
                }
            }
        }
    }

    return errorCode;
}

static void _tm_tree_pck_ovh_set_and_log_entry(tm_tree *tree, uint16_t idx, int8_t pck_overhead, int action)
{
    /************************************************************************************************************************************************/
    /* Save packet overhead to internal data structure and log modification for later revert internal status or application to HW                   */
    /* If (pck_overhead == PACKET_OVH_UNCHANGED) => Nothing to do                                                                                   */
    /* If (pck_overhead == PACKET_OVH_UNDEFINED) => write 0 to the corresponding HW packet overhead and PACKET_OVH_UNDEFINED to internal structure) */
    /************************************************************************************************************************************************/
    tm_object_list                    *int_object_list    = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_object_list                    *hw_object_list     = tm_util_object_list_get(tree, OBJECT_LIST_HARDWARE);
    int8_t                             hw_overhead;

    if (pck_overhead == PACKET_OVH_UNCHANGED)
        return;

    assert((idx == 0) || (idx == 1));

    hw_overhead = (pck_overhead == PACKET_OVH_UNDEFINED) ? 0 : pck_overhead;

    /* Log original internal tree packet_overhead for potential revert */
    tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_PACKET_OVERHEAD, action, idx, &tree->packet_overhead[idx]);

    /* Save packet overhead to internal data tree structure */
    tree->packet_overhead[idx] = pck_overhead;
    
    /* Log write HW object command */
    tm_util_object_list_add_entry(hw_object_list , TM_INTERNAL_OBJECT_PACKET_OVERHEAD, action, idx, &hw_overhead);
}

static void _tm_tree_sched_set_and_log_entry(tm_tree *tree, uint16_t node_idx, tm_sched *node, int action)
{
    /****************************************************************************************************************************/
    /* Save scheduler to internal data structure and log modification for later revert internal status or application to HW     */
    /* (node == NULL) : Specific mode only for module test where the internal structure modification is directly made in-=place */
    /*                  No possibility to revert internal modifications; no later copy to HW memory                             */
    /****************************************************************************************************************************/
    tm_sched_list                     *schedulerList      = &tree->schedulerList;
    tm_tree_schedulerMem_status       *schedulerMemStatus = &tree->schedulerMemStatus;
    tm_tree_inp_info_ptr_tlb          *inputInfoPtr       = &tree->inputInfoPtr;
    tm_object_list                    *int_object_list    = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_object_list                    *hw_object_list     = tm_util_object_list_get(tree, OBJECT_LIST_HARDWARE);
    tm_sched                          *dst_node;
    tm_sched_info                      sched_info;
    int                                node_id;
    int                                node_type;
    int                                type;
    uint8_t                            implicit_obj;

    if (node_idx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        dst_node  = &schedulerList->schedulerNode[node_idx];       /* Location in the internal data structure where to save the node */
        if ((action == TM_OBJECT_RESET) || (node == NULL))
        {
            node_id      = dst_node->nodeId;
            node_type    = dst_node->type & TYPE_MASK;
            implicit_obj = (dst_node->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ? TM_INTERNAL_OBJECT_IMPLICIT : 0;
        }
        else
        {
            node_id      = node->nodeId;
            node_type    = node->type & TYPE_MASK;
            implicit_obj = (node->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ? TM_INTERNAL_OBJECT_IMPLICIT : 0;
        }
        /* If the scheduler already exists, either remove it, either modify it BUT do not overwrite it by a new one! */
        assert((dst_node->nodeId == NO_DATA) || ((dst_node->nodeId == node_id) && ((dst_node->type & TYPE_MASK) == node_type)));

        /* Check something has to be done */
        if ((dst_node->nodeId == NO_DATA) && (node_id == NO_DATA))
            return;

        /* Determine object/action type */
        if ((action == TM_OBJECT_INIT_NO_NODE_MASK) || (action == TM_OBJECT_MODIFY_NO_NODE_MASK))
        {
            type   = TM_INTERNAL_OBJECT_SCHEDULER_NO_MASK;
            action = (action == TM_OBJECT_INIT_NO_NODE_MASK) ? TM_OBJECT_INIT : TM_OBJECT_MODIFY;
        }
        else
            type   = TM_INTERNAL_OBJECT_SCHEDULER;

        /* Log original internal scheduler and nodeMask object state for potential revert */
        memcpy(&sched_info.node, dst_node, sizeof(tm_sched));
        sched_info.node_id              =  node_id;
        sched_info.node_type            =  node_type;
        sched_info.extra_input_info_ptr =  NULL;

        tm_util_object_list_add_entry(int_object_list, type, action, node_idx, &sched_info);

        /* Save scheduler node to internal data structure */
        saveSchedulerNodeContext(schedulerList, schedulerMemStatus, node_idx, node, int_object_list);

        /* Log write HW object command */
        if (!implicit_obj)
            action = tm_util_get_hw_action(dst_node->state, action);

        if (action != TM_OBJECT_NOP)
        {
            memcpy(&sched_info.node, dst_node, sizeof(tm_sched));
            sched_info.extra_input_info_ptr = ((node_type >= WIDE_NODE) && (dst_node->inp_info_ptr[1] != NO_DATA)) ? &inputInfoPtr->inp_info_ptr[dst_node->inp_info_ptr[1]<<5] : NULL;

            tm_util_object_list_add_entry(hw_object_list , (implicit_obj | type), action, node_idx, &sched_info);
        }
    }
}

#ifdef ONU
int tm_tree_sched_get_remove_action(tm_tree *tree, uint32_t db_nodeId                                  , bcmos_bool is_implicit_cmd, bcmos_bool *is_full_remove)
#else
int tm_tree_sched_get_remove_action(tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmos_bool is_implicit_cmd, bcmos_bool *is_full_remove)
#endif
{
    /***********************************************/
    /* Get a scheduler node state                  */
    /* Return an error if scheduler does not exist */
    /***********************************************/

#ifndef ONU
    const bcmolt_rdp_tm_sched_key     *rdp_sched_key      = rdp_sched_key_ext->key;
    uint32_t                           db_nodeId          = TM_SCHED_GET_DB_NODE_ID(rdp_sched_key_ext->node_id_ext, rdp_sched_key->node_id, rdp_sched_key->subnode_id);
#endif
    tm_sched_list                     *schedulerList      = &tree->schedulerList;
    tm_sched                          *schedulerNode      = schedulerList->schedulerNode;

    tm_sched      *node;
    uint16_t       nodeIdx;
    uint16_t       free_idx;
    uint8_t        creation_bit = is_implicit_cmd ? TM_OBJECT_STATE_IMPLICIT_CREATION_BIT : TM_OBJECT_STATE_EXPLICIT_CREATION_BIT;

    /* Initialize to default/usual response */
    *is_full_remove = BCMOS_TRUE;

    /* Check node exists and get its index in the schedulerNode table */
    nodeIdx = findSchedulerNodeIdx(schedulerList,db_nodeId,MAX_UINT32,0,&free_idx);

    /* Sanity check - Verify that node exists */
    if (nodeIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_remove_act  : Node [idx:dnId:typ:nId] = [       0x%7x           ]  -  Node does not exist!  -  ALARM\n",db_nodeId);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }

    node = &schedulerNode[nodeIdx];

    if (!(node->state & creation_bit))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_remove_act  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  state = 0x%2x (cbit=0x%2x)  -  Node not created under that type       -  ALARM\n",nodeIdx,db_nodeId,node->type,node->nodeId,node->state,creation_bit);
        return TM_SCHED_STATE_ERROR;
    }
    else if (is_implicit_cmd && (node->state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_remove_act  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  state = 0x%2x (cbit=0x%2x)  -  Node must first be explicitly removed  -  ALARM\n",nodeIdx,db_nodeId,node->type,node->nodeId,node->state,creation_bit);
        return TM_SCHED_STATE_ERROR;
    }
    else if (!is_implicit_cmd && (node->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT))
    {
#ifdef DRV_TM_TREE_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_sched_get_remove_act  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  state = 0x%2x (cbit=0x%2x)  -  Reset node shaping without removal\n",nodeIdx,db_nodeId,node->type,node->nodeId,node->state,creation_bit);
#endif
        *is_full_remove = BCMOS_FALSE;
    }
#ifdef DRV_TM_TREE_DBG
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "tm_tree_sched_get_remove_act  : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  state = 0x%2x (cbit=0x%2x)  -  Remove node\n",nodeIdx,db_nodeId,node->type,node->nodeId,node->state,creation_bit);
#endif

    return TM_SCHED_NO_ERROR;
}

#ifdef ONU
int tm_tree_sched_remove_entry(tm_tree *tree, uint32_t db_nodeId                                  , bcmos_bool *parent_type_change)
#else
int tm_tree_sched_remove_entry(tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmos_bool *parent_type_change)
#endif
{
    /***************************************************************************************************************/
    /* Remove a scheduler node                                                                                     */
    /* It looks for the db_nodeId scheduler context location in Scheduler Memory, check all inputs are unconnected */
    /* and remove the node from the tree.                                                                          */
    /***************************************************************************************************************/

#ifndef ONU
    const bcmolt_rdp_tm_sched_key     *rdp_sched_key      = rdp_sched_key_ext->key;
    uint32_t                           db_nodeId          = TM_SCHED_GET_DB_NODE_ID(rdp_sched_key_ext->node_id_ext, rdp_sched_key->node_id, rdp_sched_key->subnode_id);
#endif
    tm_sched_list                     *schedulerList      = &tree->schedulerList;
    tm_tree_schedulerMem_status       *schedulerMemStatus = &tree->schedulerMemStatus;
    tm_object_list                    *int_object_list    = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_sched                          *schedulerNode      = schedulerList->schedulerNode;
    tm_output_info                     output_info[2];

    tm_input_info_mem_change           input_info_mem_change;

    tm_sched       scratchNode[2];
    tm_input_info  scratchInpInfo[2];
    tm_sched      *node            = &scratchNode[0];
    tm_sched      *parent_node     = &scratchNode[1];
    tm_input_info *input_info[2]   = {&scratchInpInfo[0],&scratchInpInfo[1]};

    uint16_t       nodeIdx;
    uint16_t       free_idx;
    uint16_t       parent_nodeIdx;
#ifdef GENERIC_SCHEDULER_V2
    uint8_t        parent_node_type;
#endif
    int8_t         tree_pck_ovh1   = PACKET_OVH_UNCHANGED;
    int            inpIdxHw[2]     = {NO_DATA,NO_DATA};
    int            newInp4Seg      = 0;
    int            errorCode;
    int            i;

    *parent_type_change = BCMOS_FALSE;

    /* Reset input_info_mem_change to no backup (no status change) */
    memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));

    /* Check node exists and get its index in the schedulerNode table */
    nodeIdx = findSchedulerNodeIdx(schedulerList, db_nodeId, MAX_UINT32, 0, &free_idx);

    /* Sanity check - Verify that node exists */
    if (nodeIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_remove_entry    : Node [idx:dnId:typ:nId] = [       0x%7x           ]  -  Node does not exist!  -  ALARM\n",db_nodeId);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }

    /* Verify that no flow is connected to the node */
    if (schedulerNode[nodeIdx].state & TM_OBJECT_STATE_ACTIVE_BIT)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_remove_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  Active node[connected_count] = [ %2d ]  -  ALARM\n", nodeIdx,db_nodeId,schedulerNode[nodeIdx].type,schedulerNode[nodeIdx].nodeId,schedulerNode[nodeIdx].connected_count);
        return TM_SCHED_CONNECTION_ERROR;
    }

    /* Copy scheduler structure to scratch */
    memcpy(node, &schedulerNode[nodeIdx], sizeof(tm_sched));
    /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  inp_idx[cir:eir] = [ %3d : %3d ]\n",nodeIdx,node->db_nodeId,node->type,node->nodeId,node->cir_cfg.next_inp_idx,node->eir_cfg.next_inp_idx);*/

    /* Check all inputs are disconnected  */
    errorCode = tm_tree_sched_search_input_idx(tree, node, nodeIdx, node->type, 0, 0, 1, inpIdxHw);
    if (errorCode || (*inpIdxHw != NO_DATA))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_remove_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  errorCode = 0x%3x  Input( idxHw = %3d ) connected  -  ALARM\n",nodeIdx,db_nodeId,node->type,node->nodeId,errorCode,*inpIdxHw);
        return TM_SCHED_CONNECTION_ERROR;
    }

    /************************************************************************/
    /* Disconnect and remove the node from the internal tree data structure */
    /************************************************************************/

    /***********************************************/
    /* Remove potential connections to parent node */
    /***********************************************/

    parent_nodeIdx = node->next_nodeIdx;

    /* Reset output_info structure */
    _tm_tree_reset_output_info(tree,output_info,2);

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        /* Make a local copy of parent node scheduler context */
        memcpy(parent_node,&schedulerList->schedulerNode[parent_nodeIdx],sizeof(tm_sched));

        for (i=0;i<2;i++)
        {
            inpIdxHw[i] = (i == 0) ? node->cir_cfg.next_inp_idx : node->eir_cfg.next_inp_idx;
            /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_entry    : ParentNode[idx:dnId:nId] = [ %4d : 0x%6x : %4d ]  -  inpIdxHw = %3d\n",parent_nodeIdx,schedulerList->schedulerNode[parent_nodeIdx].db_nodeId,schedulerList->schedulerNode[parent_nodeIdx].nodeId,inpIdxHw[i]);*/
            if (inpIdxHw[i] != NO_DATA)
            {
                errorCode = tm_tree_sched_remove_input_connection(tree, parent_node, parent_nodeIdx, inpIdxHw[i], TM_OBJECT_SCHEDULER, &output_info[i], &newInp4Seg, &input_info_mem_change);
                if (errorCode)
                    break;
            }
        }

#ifdef DRV_TM_TREE_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_entry----: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx:dnId:typ:ifP:#dw] = [ %5d 0x%6x 0x%2x : %5d %5d : %3d %3d ] #hp[st:cfg:iQ:iR]=%3d 0x[%2x %2x %8x %8x]\n",
                   nodeIdx,db_nodeId,node->type,node->nodeId,
                   parent_nodeIdx,parent_node->db_nodeId,parent_node->type,parent_node->inp_info_ptr[0],parent_node->inp_info_ptr[1],
                   parent_node->dwrr_inp_count[0],parent_node->dwrr_inp_count[1],
                   node->hp_num,node->state,node->config,node->input_type,node->input_rl_enable);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_entry----: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - [c|e][ifP:nIdx:RLen:max:inc]  = [ %5d %5d : 0x%2x %5d %5d | %5d %5d : 0x%2x %5d %5d ]\n",
                   nodeIdx,db_nodeId,node->type,node->nodeId,
                   node->cir_cfg.inp_info_ptr,node->cir_cfg.next_inp_idx,node->cir_cfg.rl_cfg.enable_exp,node->cir_cfg.rl_cfg.max,node->cir_cfg.rl_cfg.delta_inc,
                   node->eir_cfg.inp_info_ptr,node->eir_cfg.next_inp_idx,node->eir_cfg.rl_cfg.enable_exp,node->eir_cfg.rl_cfg.max,node->eir_cfg.rl_cfg.delta_inc);
#endif
    }
#ifdef DRV_TM_TREE_DBG
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_entry----: Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  pNode[idx]                          = [ %5d ]  -  No parent node\n",nodeIdx,db_nodeId,node->type,node->nodeId,parent_nodeIdx);
#endif

    if (input_info_mem_change.nb_change)
        tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

    /******************************************/
    /* Remove potential old InputInfo Entries */
    /******************************************/
    if (!errorCode)
    {
        errorCode  = _tm_tree_inputinfo_remove_entry(tree, input_info[0], &output_info[0]);
        errorCode |= _tm_tree_inputinfo_remove_entry(tree, input_info[1], &output_info[1]);
    }

    /**************************************************************************************/
    /* Check if the tree packet_overhead[1] can be release if not used by other scheduler */
    /**************************************************************************************/
    if ((node->pck_mode_ovh & PCK_OVH1_SELECTION) && !_is_tree_pck_ovh1_used(tree, db_nodeId))
        tree_pck_ovh1 = PACKET_OVH_UNDEFINED;

    /* All validation is done - If (errorCode), return (Internal structure state is restored in the calling function). */
    if (errorCode)
        return errorCode;

    /***********************/
    /* Reset the scheduler */
    /***********************/
    remove_scheduler_node(schedulerList, schedulerMemStatus, db_nodeId, &nodeIdx, node, int_object_list);

    if (!tree->multi_root && (tree->root_node_idx == nodeIdx))
        tree->root_node_idx = NO_DATA;
    else if (tree->multi_root && (parent_nodeIdx & TM_SCHED_OUTPUT_CONNECT_PORT))
        tree->root_node_nb--;

    /* Now that all validation and preparation work has been made, save internal data structure */
    _tm_tree_pck_ovh_set_and_log_entry  (tree, 1                          , tree_pck_ovh1   , TM_OBJECT_MODIFY); /* Save tree packet_overhead[1]            to internal data structures and HW memory */
    _tm_tree_sched_set_and_log_entry    (tree, nodeIdx                    , node            , TM_OBJECT_RESET ); /* Save the current scheduler node context to internal data structures and HW memory */
    _tm_tree_sched_set_and_log_entry    (tree, parent_nodeIdx             , parent_node     , TM_OBJECT_MODIFY); /* Save the parent  scheduler node context to internal data structures and HW memory */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[0].inp_info_ptr, input_info[0], 1, TM_OBJECT_RESET ); /* Save CIR related InputInfo if connected to internal data structures and HW memory */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[1].inp_info_ptr, input_info[1], 1, TM_OBJECT_RESET ); /* Save EIR related InputInfo if connected to internal data structures and HW memory */

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[0]);
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[1]);

        if ((parent_node->config & TM_SCHED_CONFIG_GROUP_MASK) == TM_SCHED_CONFIG_GROUP_COMPACT)
        {
            /* Reset input_info_mem_change structure as potential previous changes have been logged */
            memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));

            tm_tree_sched_opt_group_config(tree, parent_node, &newInp4Seg, &input_info_mem_change);

            if (input_info_mem_change.nb_change)
                tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);
            _tm_tree_sched_set_and_log_entry(tree, parent_nodeIdx, parent_node, TM_OBJECT_MODIFY);              /* Save the parent  scheduler node context to internal data structures and log for later HW memory copy */
        }

#ifdef GENERIC_SCHEDULER_V2
        /* Check if the scheduler should be replaced by a Regular one */
        parent_node_type = parent_node->type & TYPE_MASK;

        if (((parent_node_type == WIDE_NODE) || (parent_node_type == ULTRAWIDE_NODE))        &&
            (parent_node->state & TM_OBJECT_STATE_GENERIC_TYPE_BIT)                          &&
            ((parent_node->dwrr_inp_count[0] <= 8) && (parent_node->dwrr_inp_count[1] <= 8))
           )
        {
            /* Change scheduler type to regular one */
#if (defined(DRV_TM_TREE_DBG) || defined(DRV_TM_SCHED_DBG) || defined(GENERIC_SCHEDULER_V2_DBG))
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_entry    : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - pNode[idx:type:inpIdxHw  :#dw] = [ %5d 0x%2x : %3d %3d : %3d %3d ] -> Type can be changed to Regular\n",
                       nodeIdx, node->db_nodeId, node->type, node->nodeId,
                       parent_nodeIdx, parent_node->type, inpIdxHw[0], inpIdxHw[1], parent_node->dwrr_inp_count[0], parent_node->dwrr_inp_count[1]);
#endif
            *parent_type_change = BCMOS_TRUE;
        }
#endif
    }

#if 0
    /* Print current tree */
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return TM_SCHED_NO_ERROR;
}

static int _tm_tree_inputinfo_create_entry(tm_tree *tree, tm_input_info *inpInfoPtr, tm_output_info *output_info, uint8_t sourceState, uint16_t sourceBitmap, uint16_t sourceIdx)
{
    tm_input_info_list *inputInfoList = &tree->inputInfoList;
    tm_input_info      *inputInfo     = inputInfoList->inputInfo;
    tm_input_info      *inpInfo;
    uint16_t            inpInfoIdx    = output_info->inp_info_ptr;

    if (inpInfoIdx != NO_DATA)
    {
        if (inputInfo[inpInfoIdx].object_idx != NO_DATA)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_inputinfo_create_entry: InputInfo entry used  -  inputInfo[%4d].object_idx = 0x%1x|%5d  -  ALARM\n",inpInfoIdx,((inputInfo[inpInfoIdx].object_idx>>14)&0x3),(inputInfo[inpInfoIdx].object_idx&TM_INPUT_INFO_IDX_MASK));
            return TM_INP_INFO_ENTRY_USED_ERROR;
        }

        inpInfo                 = inpInfoPtr ? inpInfoPtr : &inputInfo[inpInfoIdx];
        inpInfo->object_idx     = sourceIdx | ((sourceBitmap & TM_OBJECT_SCHEDULER ) ? TM_INPUT_INFO_SCHEDULER  : 0)     /* In case of Scheduler source, store the source scheduler index in order to be able to sweep the tree from root to leaf node */
                                            | ((sourceBitmap & TM_OBJECT_EIR_OUTPUT) ? TM_INPUT_INFO_EIR_OUTPUT : 0);

        /* Other fields (rate, api_weight, dwrr_delta_inc) will be set later on at completion of object creation */
        inpInfo->state          = (sourceState & TM_OBJECT_STATE_CREATION_MASK) | TM_OBJECT_STATE_CONFIGURE_BIT;
        inpInfo->log2_rate      = MAX_LOG2_RATE;
        inpInfo->api_weight     = 0;
        inpInfo->dwrr_delta_inc = 0;

        if (inpInfo == &inputInfo[inpInfoIdx])
        {
            inputInfoList->nbInput++;
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_inputinfo_create_entry: InputInfo entry    added  - #entry = %4d  -  inputInfo[%4d][object_idx:dwrr_inc]  = [ 0x%1x|%5d : %5d]\n",inputInfoList->nbInput,inpInfoIdx,((inpInfo->object_idx>>14)&0x3),(inpInfo->object_idx&TM_INPUT_INFO_IDX_MASK),inpInfo->dwrr_delta_inc);
        }
#ifdef DRV_TM_TREE_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_inputinfo_create_entry: InputInfo[idx=%5d] [object_idx:dwrr_inc] = [ 0x%1x|%5d : %5d ]\n",inpInfoIdx,((inpInfo->object_idx>>14)&0x3),(inpInfo->object_idx&TM_INPUT_INFO_IDX_MASK),inpInfo->dwrr_delta_inc);
#endif
    }

    return TM_INP_INFO_NO_ERROR;
}

static void _tm_tree_inputinfo_set_and_log_entry(tm_tree *tree, uint16_t inpInfoIdx, tm_input_info *input_info, int nb, int action)
{
    tm_input_info_list   *inputInfoList   = &tree->inputInfoList;
    tm_object_list       *int_object_list = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_object_list       *hw_object_list  = tm_util_object_list_get(tree, OBJECT_LIST_HARDWARE);
    tm_input_info        *dst_input_info;
    tm_input_info_segment input_info_segment;
    uint32_t              implicit_obj_bitmap = 0;
    int                   i;

    if (inpInfoIdx != NO_DATA)
    {
        dst_input_info = &inputInfoList->inputInfo[inpInfoIdx];

        input_info_segment.nb                  = nb;
        input_info_segment.hw_apply_bitmap     = (1 << nb) - 1;
        input_info_segment.implicit_obj_bitmap = 0;
        input_info_segment.input_info_ptr      = dst_input_info;

        /* Log original internal input_info entry */
        tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO, action, inpInfoIdx, &input_info_segment);

        /* Save InputInfo entry to internal data structure */
        saveInputInfoEntry(inputInfoList, inpInfoIdx, input_info, nb);

        /* Estimate which objects have to be written to HW */
        for (i = 0; i < nb; i++)
            implicit_obj_bitmap |= (dst_input_info[i].state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ? (1 << i) : 0;

        /* Log write HW object command */
        input_info_segment.implicit_obj_bitmap = implicit_obj_bitmap;
        tm_util_object_list_add_entry(hw_object_list, TM_INTERNAL_OBJECT_INPUTINFO, action, inpInfoIdx, &input_info_segment);
    }
}

#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
static void _tm_tree_inputinfo_log_hw_copy(tm_tree *tree, uint16_t src_inpInfoIdx, uint16_t dst_inpInfoIdx)
{
    tm_input_info_list   *inputInfoList   = &tree->inputInfoList;
    tm_object_list       *hw_object_list  = tm_util_object_list_get(tree, OBJECT_LIST_HARDWARE);
    tm_input_info        *input_info;
    tm_input_info_hw_copy input_info_hw_copy;


    if ((src_inpInfoIdx != NO_DATA) && (dst_inpInfoIdx != NO_DATA))
    {
        input_info = &inputInfoList->inputInfo[src_inpInfoIdx];

        input_info_hw_copy.src_inp_info_ptr = src_inpInfoIdx;
        input_info_hw_copy.dst_inp_info_ptr = dst_inpInfoIdx;

        if (input_info->state & TM_OBJECT_STATE_ACTIVE_BIT)
            tm_util_object_list_add_entry(hw_object_list, TM_INTERNAL_OBJECT_INPUTINFO_HW_COPY, TM_OBJECT_INIT, src_inpInfoIdx, &input_info_hw_copy);
    }
}
#endif
#endif

static int _tm_tree_inputinfo_remove_entry(tm_tree *tree, tm_input_info *inpInfoPtr, tm_output_info *output_info)
{
    tm_input_info_list *inputInfoList = &tree->inputInfoList;
    tm_input_info      *inputInfo     = inputInfoList->inputInfo;
    tm_input_info      *inpInfo;
    uint16_t            inpInfoIdx    = output_info->inp_info_ptr;

    if (inpInfoIdx != NO_DATA)
    {
        if (inputInfo[inpInfoIdx].object_idx == NO_DATA)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "_tm_tree_inputinfo_remove_entry   : InputInfo entry not used  -  inputInfo[%4d].object_idx = 0x%1x|%5d  -  ALARM\n",inpInfoIdx,((inputInfo[inpInfoIdx].object_idx>>14)&0x3),(inputInfo[inpInfoIdx].object_idx&TM_INPUT_INFO_IDX_MASK));
            return TM_INP_INFO_ENTRY_UNUSED_ERROR;
        }

        output_info->input_weight = -(int32_t)inputInfo[inpInfoIdx].api_weight;

        /* Reset Input Info entry */
        inpInfo                 = inpInfoPtr ? inpInfoPtr : &inputInfo[inpInfoIdx];
        inpInfo->state          = 0;
        inpInfo->log2_rate      = 0;
        inpInfo->api_weight     = 0;
        inpInfo->dwrr_delta_inc = 0;
        inpInfo->object_idx     = NO_DATA;

        if (inpInfo == &inputInfo[inpInfoIdx])
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_inputinfo_remove_entry   : InputInfo entry to remove - #entry = %4d  -  inputInfo[%4d][object_idx:dwrr_inc]  = [ 0x%1x|%5d : %5d]\n",inputInfoList->nbInput,inpInfoIdx,((inpInfo->object_idx>>14)&0x3),(inpInfo->object_idx&TM_INPUT_INFO_IDX_MASK),inpInfo->dwrr_delta_inc);
            inputInfoList->nbInput--;
        }
    }

    return TM_INP_INFO_NO_ERROR;
}

void tm_tree_inputinfo_move_entry(tm_tree *tree, uint16_t src_inp_info_idx, uint16_t dst_inp_info_idx, int input_idx, tm_input_info *default_inp_info)
{
    /****************************************************************************************************************************************************/
    /* Move one Input Info entry from location <src_inp_info_idx> to location <dst_inp_info_idx> and make associated variable update.                   */
    /* Note: No protection mechanism! It assumes valid data are present at <src_inp_info_idx> and unconditionally overwrites data at <dst_inp_info_idx> */
    /****************************************************************************************************************************************************/
    tm_sched_list               *schedulerList     = &tree->schedulerList;
    tm_queue_list               *queueList         = &tree->queueList;
    tm_input_info_list          *inputInfoList     = &tree->inputInfoList;
    tm_tree_inputInfoMem_status *input_info_status = &tree->inputInfoStatus;
    tm_sched                    *node              = schedulerList->schedulerNode;
    tm_queue                    *queue             = queueList->queueData;
    tm_input_info               *inputInfo         = inputInfoList->inputInfo;
    uint8_t                     *status4inp        = input_info_status->status4inp;

    tm_input_info               *src_ptr;
    uint8_t                     *src_status_4inp   = status4inp;
    uint8_t                     *dst_status_4inp   = status4inp;
    int                          src_bit_idx;
    int                          dst_bit_idx;
    int                          object_idx;
    int                          idx;

    src_ptr         = &inputInfo[src_inp_info_idx];
    src_status_4inp = &status4inp[src_inp_info_idx >> 2];
    dst_status_4inp = &status4inp[dst_inp_info_idx >> 2];
    src_bit_idx     = src_inp_info_idx & 0x3;
    dst_bit_idx     = dst_inp_info_idx & 0x3;

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    uint8_t src_status_4inp_0 = *src_status_4inp;
    uint8_t dst_status_4inp_0 = *dst_status_4inp;
#endif

    object_idx      = src_ptr->object_idx;
    idx             = object_idx & TM_INPUT_INFO_IDX_MASK;

    /* Copy Input Info entry to destination location and empty source one */
    _tm_tree_inputinfo_set_and_log_entry(tree, dst_inp_info_idx, src_ptr         , 1, TM_OBJECT_INIT );
    _tm_tree_inputinfo_set_and_log_entry(tree, src_inp_info_idx, default_inp_info, 1, TM_OBJECT_RESET);
    *dst_status_4inp = *dst_status_4inp |  (1 << dst_bit_idx);
    *src_status_4inp = *src_status_4inp & ~(1 << src_bit_idx);
#ifdef COMPACT_INPUT_ALLOCATION_DBG
    tm_input_info *dst_ptr = &inputInfo[dst_inp_info_idx];
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_inputinfo_move_entry  : inp_info #%4d --> #%4d (0x%1x|%5d %5d) - status4inp SRC[%4d] = 0x%2x --> 0x%2x  DST[%4d] = 0x%2x --> 0x%2x\n",
               src_inp_info_idx,dst_inp_info_idx,((object_idx>>14)&0x3),idx,dst_ptr->dwrr_delta_inc,(src_inp_info_idx>>2),src_status_4inp_0,*src_status_4inp,(dst_inp_info_idx>>2),dst_status_4inp_0,*dst_status_4inp);
#endif

    /* Update source object output inp_info_ptr */
    if (object_idx & TM_INPUT_INFO_SCHEDULER)
    {
        /* Source object is a scheduler */
        tm_sched src_node;

        /* Make a local copy of node scheduler context */
        memcpy(&src_node, &node[idx], sizeof(tm_sched));

        if (object_idx & TM_INPUT_INFO_EIR_OUTPUT)
        {
            src_node.eir_cfg.inp_info_ptr  =  dst_inp_info_idx;
            src_node.eir_cfg.next_inp_idx  =  input_idx;
        }
        else
        {
            src_node.cir_cfg.inp_info_ptr  =  dst_inp_info_idx;
            src_node.cir_cfg.next_inp_idx  =  input_idx;
        }

        /* Modify the source scheduler node context to internal data structures and HW memory */
        _tm_tree_sched_set_and_log_entry(tree, idx, &src_node , TM_OBJECT_MODIFY);
    }
    else
    {
        /* Source object is a queue */
        tm_queue src_queue;

        /* Convert idx, HW meaning to Internal meaning --> Needed in case of short tree */
        idx = tm_queue_hw_idx_to_idx(queueList,idx);

        /* Make a local copy of queue data */
        memcpy(&src_queue, &queue[idx], sizeof(tm_queue));

        src_queue.out_cfg.inp_info_ptr =  dst_inp_info_idx;
        src_queue.out_cfg.next_inp_idx =  input_idx;

        /* Modify the source queue data entry to internal data structures and HW memory */
        _tm_tree_queue_set_and_log_entry(tree, idx, &src_queue, TM_OBJECT_MODIFY);
    }
}

int tm_tree_sched_create_input_connection(tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, int *inpIdxHw, uint8_t src_object, tm_output_info *output_info, int *sum_new_seg, tm_input_info_mem_change *input_info_mem_change)
{
    /************************************************************************************************************************************************************************************************************/
    /* Connect input of <nodeIdx> node corresponding to absolute HW input index <*inpIdxHw>                                                                                                                     */
    /* For Wide and Ultra-Wide nodes, if ((*inpIdxHw&INP_GROUP_MASK) != 0 ), the absolute input index is the first unconnected input of DWRRx group (0 if (*inpIdxHw==INP_DWRR0) ; 1 if (*inpIdxHw==INP_DWRR1)) */
    /************************************************************************************************************************************************************************************************************/
    tm_sched_list                 *schedulerList   = &tree->schedulerList;
    tm_tree_inputInfoMem_status   *inputInfoStatus = &tree->inputInfoStatus;
    tm_tree_inp_info_ptr_tlb      *inputInfoPtr    = &tree->inputInfoPtr;
    tm_extra_inp_info_ptr_state    extra_ptr_state;
    int                            new_seg         = 0;

    tm_sched *node;
    uint32_t  db_nodeId;
    uint16_t *segPtr;        /* Pointer to the memory location (in schedulerNode or inputInfoPtr structure) containig the start pointer value of the InputInfo segment of interest */
    uint8_t   segType;
    int       segIdx;
    int       errorCode;

    output_info->inp_info_ptr = NO_DATA;

    if (nodePtr)
        node = nodePtr;
    else
    {
        if (nodeIdx == NO_DATA)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_inp_conn      : Request    [idx:dnId:typ:nId] = [ %5d 0x                 ]  -  Node does not exist!  -  ALARM\n",nodeIdx);
            return TM_SCHED_ID_UNASSIGNED_ERROR;
        }
        node = &schedulerList->schedulerNode[nodeIdx];
    }
    db_nodeId = node->db_nodeId;

    if (db_nodeId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_inp_conn      : Request    [idx:dnId:typ:nId] = [ %5d 0x%7x           ]  -  Node does not exist!  -  ALARM\n",nodeIdx,db_nodeId);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }

    errorCode = getInputInfoSegPtr(node, inputInfoPtr, node->type, *inpIdxHw, &segPtr, &segType, &segIdx, &extra_ptr_state, 1);
    if (errorCode)
        return errorCode;

#ifdef GENERIC_SCHEDULER_V2_DBG
    uint16_t inp_info_ptr[2]   = {node->inp_info_ptr[0]  , node->inp_info_ptr[1]};
    uint16_t dwrr_inp_count[2] = {node->dwrr_inp_count[0], node->dwrr_inp_count[1]};
#endif

    errorCode     = connectInputInfo(inputInfoStatus, segPtr, segType, segIdx, &extra_ptr_state, &new_seg, input_info_mem_change);
    *sum_new_seg += new_seg;
    if (errorCode)
    {
        if (errorCode==TM_INP_INFO_NO_MEMORY_ERROR)
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  inpIdxHw = %3d  new_seg[#:sum] = [%1d:%1d]  -  inp_info_ptr[end4:end] = [ %4d : %4d ]  -  InputInfo INP_INFO_NO_MEMORY_ERROR (errorCode=%1d)\n",nodeIdx,db_nodeId,node->type,node->nodeId,*inpIdxHw,new_seg,*sum_new_seg,inputInfoStatus->end4inpPtr,inputInfoStatus->size,errorCode);
        else
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_create_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  inpIdxHw = %3d  new_seg[#:sum] = [%1d:%1d]  -  inp_info_ptr[end4:end] = [ %4d : %4d ]  -  ALARM Connection failed            (errorCode=%1d)\n",nodeIdx,db_nodeId,node->type,node->nodeId,*inpIdxHw,new_seg,*sum_new_seg,inputInfoStatus->end4inpPtr,inputInfoStatus->size,errorCode);
        return errorCode;
    }

    /* Update dwrr input count */
    {
        int dwrr_idx = get_dwrr_group_index(node, *inpIdxHw);
        if (dwrr_idx != NO_DWRR)
        {
            node->dwrr_inp_count[dwrr_idx]++;
            if (src_object & TM_OBJECT_QUEUE)
                node->dwrr_queue_inp[dwrr_idx]++;
        }
    }

    /* Update extra Input Info pointer table occupancy if relevant */
    if (extra_ptr_state.inp_info_ptr_idx != NO_DATA)
        inputInfoPtr->occupancy |= ((uint64_t)1<<(extra_ptr_state.inp_info_ptr_idx >> 5));

    output_info->inp_info_ptr = (uint16_t)(*segPtr + segIdx);   /* Return input location in HW Input Info memory */

#ifdef GENERIC_SCHEDULER_V2_DBG
    if ((dwrr_inp_count[0] != node->dwrr_inp_count[0]) || (dwrr_inp_count[1] != node->dwrr_inp_count[1]))
    {
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - [&segPtr:segPtr:segType:segIdx] = [ 0x%8x : %5d : %5d : %5d]\n",
                   nodeIdx,db_nodeId,node->type,node->nodeId,(uint32_t)((uint64_t)segPtr&0xFFFFFFFF),*segPtr,segType,segIdx); */
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - inpfo_ptr[0:1] = [ %5d %5d ]->[ %5d %5d ] - #dw = [ %3d %3d]->[ %3d %3d] - inp[idxHw:ptr] = [ %3d %3d ]\n",
                   nodeIdx, db_nodeId, node->type, node->nodeId,
                   inp_info_ptr[0], inp_info_ptr[1], (uint32_t)node->inp_info_ptr[0], (uint32_t)node->inp_info_ptr[1],
                   dwrr_inp_count[0], dwrr_inp_count[1], node->dwrr_inp_count[0], node->dwrr_inp_count[1], *inpIdxHw, output_info->inp_info_ptr);
    }
#endif

#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - input[idxHw:type:rl] = [ %3d : 0x%8x : 0x%8x ]\n",nodeIdx,db_nodeId,node->type,node->nodeId,*inpIdxHw,node->input_type,node->input_rl_enable);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_create_inp_conn : inpInfoP(seg:entry) = ( %4d : %4d )  new_seg[#:sum] = [%1d:%1d]  -  Connect\n",*segPtr,output_info->inp_info_ptr,new_seg,*sum_new_seg);
#endif

    return TM_SCHED_NO_ERROR;
}

int tm_tree_sched_remove_input_connection(tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, int  inpIdxHw, uint8_t src_object, tm_output_info *output_info, int *sum_new_seg, tm_input_info_mem_change *input_info_mem_change)
{
    tm_sched_list                 *schedulerList      = &tree->schedulerList;
    tm_tree_inputInfoMem_status   *inputInfoStatus    = &tree->inputInfoStatus;
    tm_tree_inp_info_ptr_tlb      *inputInfoPtr       = &tree->inputInfoPtr;
    tm_extra_inp_info_ptr_state    extra_ptr_state;
    int                            new_seg            = 0;

    tm_sched *node;
    uint32_t  db_nodeId;
    uint16_t *segPtr;        /* Pointer to the memory location (in schedulerNode or inputInfoPtr structure) containig the start pointer value of the InputInfo segment of interest */
    uint16_t  segPtrDbg;
    uint8_t   segType;
    int       segIdx;
    int       errorCode;

    output_info->inp_info_ptr = NO_DATA;

    if (nodePtr)
        node = nodePtr;
    else
    {
        if (nodeIdx == NO_DATA)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_remove_inp_conn : Request    [idx:dnId:typ:nId] = [ %4d 0x                  ]  -  Node does not exist!  -  ALARM\n",nodeIdx);
            return TM_SCHED_ID_UNASSIGNED_ERROR;
        }
        node = &schedulerList->schedulerNode[nodeIdx];
    }
    db_nodeId = node->db_nodeId;

    if (db_nodeId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_remove_inp_conn : Request    [idx:dnId:typ:nId] = [ %4d 0x%7x           ]  -  Node does not exist!  -  ALARM\n",nodeIdx,db_nodeId);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }

    errorCode = getInputInfoSegPtr(node, inputInfoPtr, node->type, inpIdxHw, &segPtr, &segType, &segIdx, &extra_ptr_state, 0);
    if (errorCode)
        return errorCode;

    if ((segPtr == NULL) || (*segPtr == NO_DATA))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_remove_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  Input # %3d is not connected  -  ALARM\n",nodeIdx,db_nodeId,node->type,node->nodeId,inpIdxHw);
        return TM_SCHED_CONNECTION_ERROR;
    }

    segPtrDbg = *segPtr;

    output_info->idx          = get_dwrr_group_index(node, inpIdxHw);
    output_info->inp_info_ptr = (uint16_t)(*segPtr + segIdx);           /* Return input location in HW Input Info memory            */
    tm_sched_get_rate(node, inpIdxHw, output_info->output_rate);        /* Evaluate the reference/peak rates for the selected input */

#ifdef GENERIC_SCHEDULER_V2_DBG
    uint16_t inp_info_ptr[2]   = {node->inp_info_ptr[0]  , node->inp_info_ptr[1]};
    uint16_t dwrr_inp_count[2] = {node->dwrr_inp_count[0], node->dwrr_inp_count[1]};
#endif

    errorCode     = disconnectInputInfo(inputInfoStatus, segPtr, segType, segIdx, 1, &extra_ptr_state, &new_seg, input_info_mem_change);
    *sum_new_seg += new_seg;
    if (errorCode)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_remove_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  input[idx:inpInfoP(seg:entry)] = [ %3d : ( %4d : %4d )]  new_seg[#:sum] = [%1d:%1d]  -  ALARM Disconnect failed (errorCode=%d)\n",nodeIdx,db_nodeId,node->type,node->nodeId,inpIdxHw,segPtrDbg,output_info->inp_info_ptr,new_seg,*sum_new_seg,errorCode);
        output_info->inp_info_ptr = NO_DATA;                /* Restore NA value in case of error */
        return errorCode;
    }

    /* Update dwrr input count */
    if (output_info->idx != NO_DWRR)
    {
        node->dwrr_inp_count[output_info->idx]--;
        if (src_object & TM_OBJECT_QUEUE)
            node->dwrr_queue_inp[output_info->idx]--;
    }

    if ((*segPtr == NO_DATA) && (extra_ptr_state.inp_info_ptr_idx != NO_DATA))
    {
        /* Wide or Ultra-Wide node                                                        */
        /* A complete segment from the list of 16/32 segment pointer list is de-allocated */
        /* Check if there remains one allocated segment in the 16/32 segment pointer list */
        uint16_t  inpInfo32Ptr = extra_ptr_state.inp_info_ptr_idx >> 5;
        uint16_t *inpPtr       = &(inputInfoPtr->inp_info_ptr[inpInfo32Ptr<<5]);
        int       deAllocate   = BCMOS_TRUE;
        int       i            = 0;

        while (deAllocate && (i<32))
        {
            if (*inpPtr != NO_DATA)
                deAllocate = BCMOS_FALSE;
            inpPtr++;
            i++;
        }

        if (deAllocate)
        {
            node->inp_info_ptr[1]    = NO_DATA;
            inputInfoPtr->occupancy &= ~((uint64_t)1<<inpInfo32Ptr);
        }
    }

#if 0
    if (node->input_rl_enable & (1<<inpIdxHw))
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  inpIdxHw = %3d  input_rl_enable = 0x%8x ==> 0x%8x\n",nodeIdx,db_nodeId,node->type,node->nodeId,inpIdxHw,node->input_rl_enable,(node->input_rl_enable & ~(1<<inpIdxHw)));
    if (node->input_type      & (1<<inpIdxHw))
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  inpIdxHw = %3d  input_type      = 0x%8x ==> 0x%8x\n",nodeIdx,db_nodeId,node->type,node->nodeId,inpIdxHw,node->input_type     ,(node->input_type      & ~(1<<inpIdxHw)));
#endif

    node->input_rl_enable &= ~(1<<inpIdxHw);                                                      /* Update queue RL    bitmap */
    node->input_type      &= ~(1<<inpIdxHw);                                                      /* Update node  input bitmap */

    if (((node->type & TYPE_MASK) == REGULAR_NODE) && ((node->config & TM_SCHED_CONFIG_GROUP_MASK) != TM_SCHED_CONFIG_GROUP_COMPACT))
    {
        if ((*segPtr==NO_DATA) && (inpIdxHw>=4))
            node->type &= TYPE_MASK;
    }

    /* Potentially reset node level assignment if no input connection anymore */
    if ((node->inp_info_ptr[0] == NO_DATA) && (node->inp_info_ptr[1] == NO_DATA) && (node->next_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT))
    {
        uint16_t num_hp_inputs = TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT;

        /* For regular node, check if group configuration was imposed at node creation */
        if (((node->type  & TYPE_MASK) == REGULAR_NODE)   &&
            (node->state  & TM_OBJECT_STATE_USER_LEVEL)   &&
            (node->config & TM_SCHED_CONFIG_GROUP_STATIC)
           )
            num_hp_inputs = node->hp_num + 1;

        node->state &= ~TM_OBJECT_STATE_LEVEL_MASK;
        node->state |= _tm_tree_get_sched_level(tree, node->db_nodeId, BCMOS_TRUE);

        /* Re-initialize group config and hp_num - If, for debug feature, hp_num was given at scheduler creation, this information is lost ==> and hp_num gets default value */
        node->config &= ~TM_SCHED_CONFIG_GROUP_MASK;
#ifdef ONU
        node->config |= TM_SCHED_CONFIG_GROUP_STATIC;
#else
        node->config |= ((((node->type & TYPE_MASK) == REGULAR_NODE) && (node->state & TM_OBJECT_STATE_USER_LEVEL)) ? TM_SCHED_CONFIG_GROUP_COMPACT : TM_SCHED_CONFIG_GROUP_NO_SELECTION);
#endif
        initSchedulerGroupOffset(node, &node->group_cfg);
        node->hp_num = calcSchedulerHpNum(node, num_hp_inputs);
    }

#ifdef GENERIC_SCHEDULER_V2_DBG
    if ((dwrr_inp_count[0] != node->dwrr_inp_count[0]) || (dwrr_inp_count[1] != node->dwrr_inp_count[1]))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - inpfo_ptr[0:1] = [ %5d %5d ]->[ %5d %5d ] - #dw = [ %3d %3d]->[ %3d %3d] - inp[idxHw:ptr] = [ %3d %3d ]\n",
                   nodeIdx, db_nodeId, node->type, node->nodeId,
                   inp_info_ptr[0], inp_info_ptr[1], (uint32_t)node->inp_info_ptr[0], (uint32_t)node->inp_info_ptr[1],
                   dwrr_inp_count[0], dwrr_inp_count[1], node->dwrr_inp_count[0], node->dwrr_inp_count[1], inpIdxHw, output_info->inp_info_ptr);
    }
#endif

#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_remove_inp_conn : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - input[idxHw:type:rlEn] = [ %3d : 0x%8x : 0x%8x ]  inpInfoP(seg:entry) = ( %4d : %4d )  new_seg[#:sum] = [%1d:%1d] - Discon\n",nodeIdx,db_nodeId,node->type,node->nodeId,inpIdxHw,node->input_type,node->input_rl_enable,segPtrDbg,output_info->inp_info_ptr,new_seg,*sum_new_seg);
#endif

    return TM_SCHED_NO_ERROR;
}

int _tm_tree_sched_is_input_idx_free(tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, uint8_t type, int inpIdxHw, bcmos_bool *is_inp_idx_hw_free)
{
    /****************************************************************************************************************************************************************************************/
    /* Return the absolute HW input index (inpIdxHw) corresponding to the <inpTh>th connected (connectInp=1) or not connected (connectInp=0) input starting from absolute HW input index <startIdxHw> */
    /****************************************************************************************************************************************************************************************/
    tm_sched_list                 *schedulerList      = &tree->schedulerList;
    tm_sched                      *node               = nodePtr ? nodePtr : &schedulerList->schedulerNode[nodeIdx];
    tm_tree_inputInfoMem_status   *inputInfoStatus    = &tree->inputInfoStatus;
    tm_tree_inp_info_ptr_tlb      *inputInfoPtr       = &tree->inputInfoPtr;
    tm_extra_inp_info_ptr_state    extra_ptr_state;

    uint32_t  db_nodeId;
    uint16_t *segPtr;
    uint8_t   segType;
    int       segIdx;
    int       maxInput;
    int       bitIdx;
    uint8_t  *status4inpPtr = inputInfoStatus->status4inp;
    uint8_t  *status4inp;
    int       errorCode;

    *is_inp_idx_hw_free = BCMOS_FALSE;

    db_nodeId = node->db_nodeId;
    maxInput  = maxNbNodeInputs(type);

    if (db_nodeId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "_tm_tree_sched_is_input_idx_free: Request    [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ]  -  Node does not exist!  -  ALARM\n",nodeIdx,db_nodeId,type);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }
    if (inpIdxHw >= maxInput)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "_tm_tree_sched_is_input_idx_free: Request    [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ]  -  [inpIdxHw:maxInput] = [ %4d : %4d ]  -  Input index out-of-range!  -  ALARM\n",nodeIdx,db_nodeId,type,inpIdxHw,maxInput);
        return TM_SCHED_INPUT_IDX_ERROR;
    }

    errorCode = getInputInfoSegPtr(node, inputInfoPtr, type, inpIdxHw, &segPtr, &segType, &segIdx, &extra_ptr_state, 0);
    if (errorCode)
      return errorCode;

    if ((segPtr == NULL) || (*segPtr == NO_DATA))
    {
        *is_inp_idx_hw_free = BCMOS_TRUE;       /* Current segment (*segPtr==NO_DATA) or all remaining coming inputs (segPtr==NULL) are free */
#if 0
        if (segPtr == NULL)
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_sched_is_input_idx_free: ( segPtr == NULL   )                     - is_inp_idx_hw_free = %1d\n",*is_inp_idx_hw_free);
        else
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_sched_is_input_idx_free: (*segPtr == NO_DATA)                     - is_inp_idx_hw_free = %1d\n",*is_inp_idx_hw_free);
#endif
    }
    else
    {
        status4inp = status4inpPtr + ((*segPtr+segIdx) >> 2);
        bitIdx     = (*segPtr+segIdx) & 0x3;
        if (((*status4inp >> bitIdx) & 0x1) == 0)
            *is_inp_idx_hw_free = BCMOS_TRUE;
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_sched_is_input_idx_free: status4inp[ %4d ] = 0x%2x  -  bitIdx = %1d - is_inp_idx_hw_free = %1d\n",(*segPtr+segIdx) >> 2,*status4inp,bitIdx,*is_inp_idx_hw_free); */
    }

  return TM_SCHED_NO_ERROR;
}

int tm_tree_sched_search_input_idx(tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, uint8_t type, int startIdxHw, int inpTh, int connectInp, int *inpIdxHw)
{
    /**************************************************************************************************************************************************************************************************/
    /* Return the absolute HW input index (inpIdxHw) corresponding to the <inpTh>th connected (connectInp=1) or not connected (connectInp=0) input starting from absolute HW input index <startIdxHw> */
    /**************************************************************************************************************************************************************************************************/
    tm_sched_list                 *schedulerList      = &tree->schedulerList;
    tm_sched                      *node               = nodePtr ? nodePtr : &schedulerList->schedulerNode[nodeIdx];
    tm_tree_inputInfoMem_status   *inputInfoStatus    = &tree->inputInfoStatus;
    tm_tree_inp_info_ptr_tlb      *inputInfoPtr       = &tree->inputInfoPtr;
    tm_extra_inp_info_ptr_state    extra_ptr_state;

    uint32_t  db_nodeId;
    uint16_t *segPtr;
    uint8_t   segType;
    int       segIdx;
    int       maxInput;
    int       idx;
    int       length;
    int       bitIdx;
    uint8_t  *status4inpPtr = inputInfoStatus->status4inp;
    uint8_t  *status4inp;
    bcmos_bool found         = BCMOS_FALSE;
    int       errorCode;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_search_input_idx : Node [idx:type] = [ %5d : 0x%2x ]  -  [startIdxHw:inpTh:connectInp:*inpIdxHw] = [ %5d : %5d : %5d : %5d ]  -  Begin\n",nodeIdx,type,startIdxHw,inpTh,connectInp,*inpIdxHw); */

    /* Sanity check */
    connectInp = (connectInp ? 1 : 0);    /* 0: <inpTh> is relative idx within unconnected inputs - 1: <inpTh> is relative idx within connected inputs */

    *inpIdxHw  = NO_DATA;
    db_nodeId  = node->db_nodeId;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_search_input_idx 1: Node [db_nodeId:type] = [ %5d : 0x%2x]  -  &inp_info_ptr[0:1] = [ 0x%8x : 0x%8x ]  =  [ %5d : %5d ] - Begin\n",node->db_nodeId,node->type,
                (uint32_t)((uint64_t)(&node->inp_info_ptr[0])&0xFFFFFFFF),(uint32_t)((uint64_t)(&node->inp_info_ptr[1])&0xFFFFFFFF),(uint32_t)node->inp_info_ptr[0],(uint32_t)node->inp_info_ptr[1]); */

    if (db_nodeId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_search_input_idx B - conInp = %1d : Request    [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ]  -  Node does not exist!  -  ALARM\n",connectInp,nodeIdx,db_nodeId,type);
        return TM_SCHED_ID_UNASSIGNED_ERROR;
    }

    maxInput = maxNbNodeInputs(type);
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_search_input_idx: Request    [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ]  -  [startIdxHw:inpTh:maxInput:connectInp] = [ %4d : %4d : %4d : %1d ]\n",nodeIdx,db_nodeId,type,node->nodeId,startIdxHw,inpTh,maxInput,connectInp); */
#if 0
    if ((startIdxHw+inpTh) >= maxInput)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_search_input_idx C - conInp = %1d : Request    [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ]  -  Out of range input inpIdxHw (startIdxHw(%d)+inpTh(%d)) >= maxInput(%d) -  ALARM\n",connectInp,nodeIdx,db_nodeId,type,startIdxHw,inpTh,maxInput);
        return TM_SCHED_INPUT_IDX_ERROR;
    }
#endif

    idx = startIdxHw;
    while (!found && (idx<maxInput))
    {
        errorCode = getInputInfoSegPtr(node, inputInfoPtr, type, idx, &segPtr, &segType, &segIdx, &extra_ptr_state, 0);
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_search_input_idx 2: Node [db_nodeId:type] = [ 0x%6x : 0x%2x]  idx = %5d -  &inp_info_ptr[0:1] = [ 0x%8x : 0x%8x ]  =  [ %5d : %5d ] - Begin\n",node->db_nodeId,node->type,idx,
                    (uint32_t)((uint64_t)(&node->inp_info_ptr[0])&0xFFFFFFFF),(uint32_t)((uint64_t)(&node->inp_info_ptr[1])&0xFFFFFFFF),(uint32_t)node->inp_info_ptr[0],(uint32_t)node->inp_info_ptr[1]); */
        if (errorCode)
            return errorCode;

        if (segPtr==NULL)
        {
            /* All remaining coming inputs are unconnected */
            if (connectInp)
                break;
            else
            {
                idx  += inpTh;
                found = BCMOS_TRUE;
            }
        }
        else
        {
            length = segLength[segType]-segIdx;

            if (*segPtr==NO_DATA)
            {
                if (connectInp)
                    idx    += length;
                else
                {
                    idx    += MIN(inpTh,length);
                    inpTh -= length;
                    if (inpTh<0)
                        found = BCMOS_TRUE;
                }
            }
            else
            {
                /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_search_input_idx : Node [idx:type] = [ %5d : 0x%2x ]  -  [&segPtr:segPtr] = [ 0x%8x : %5d ]  segIdx = %5d -  step2\n",nodeIdx,type,(uint32_t)((uint64_t)segPtr&0xFFFFFFFF),*segPtr,segIdx); */
                status4inp  = status4inpPtr + ((*segPtr+segIdx) >> 2);
                bitIdx      = (*segPtr+segIdx) & 0x3;
                while (length>0)
                {
                    if (((*status4inp>>bitIdx)&0x1) == connectInp)
                    {
                        inpTh--;
                        if (inpTh<0)
                        {
                            found = BCMOS_TRUE;
                            break;
                        }
                    }
                    length--;
                    idx++;
                    bitIdx++;
                    status4inp += (bitIdx>>2);
                    bitIdx     &= 0x3;
                }
            }
        }
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_search_input_idx 3: Node [db_nodeId:type] = [ 0x%6x : 0x%2x]  idx = %5d -  &inp_info_ptr[0:1] = [ 0x%8x : 0x%8x ]  =  [ %5d : %5d ] - End  \n",node->db_nodeId,node->type,idx,
                    (uint32_t)((uint64_t)(&node->inp_info_ptr[0])&0xFFFFFFFF),(uint32_t)((uint64_t)(&node->inp_info_ptr[1])&0xFFFFFFFF),(uint32_t)node->inp_info_ptr[0],(uint32_t)node->inp_info_ptr[1]); */
    }

    if (found)
        *inpIdxHw = idx;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_search_input_idx : Node [idx:type] = [ %5d : 0x%2x ]  -  [startIdxHw:inpTh:connectInp:*inpIdxHw] = [ %5d : %5d : %5d : %5d ]  -  End  \n",nodeIdx,type,startIdxHw,inpTh,connectInp,*inpIdxHw); */

    return TM_SCHED_NO_ERROR;
}

int tm_tree_sched_set_group_config(tm_tree *tree, tm_sched *node, tm_priority* *priority, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change)
{
    /***************************************************************************************************************************************************/
    /* Node must be of REGULAR type - Given a compact regular node, update group_cfg offsets and segment allocation in order to accept new connections */
    /***************************************************************************************************************************************************/
    tm_tree_inputInfoMem_status *input_info_status = &tree->inputInfoStatus;
    tm_input_group_cfg          *group_cfg         = &node->group_cfg;
    tm_input_info                empty_input_info;
    uint8_t                     *status4inp;
    tm_mem_byte_segment         *mem_segment;
    int                          change_idx;

    uint32_t   connect_input_bitmap[2] = {0,0};
    uint32_t   mask;
    int16_t    null_offset             = 0;
    int16_t   *idx_offset[5]           = {&null_offset, &group_cfg->dwrr0_offset, &group_cfg->sp1_offset, &group_cfg->dwrr1_offset, &group_cfg->dwrr1_end};
    int        delta_length[4]         = {0,0,0,0};       /* Required group length increase to include new inputs */
    int        nb_input[2]             = {group_cfg->dwrr1_end,group_cfg->dwrr1_end};
    int        seg1_type[2]            = {(node->type>>INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK,0};
    int        seg_length;
    uint16_t   seg_ptr;
    bcmos_bool updateStatus            = BCMOS_FALSE;
    uint16_t   inp_info_ptr[2]         = {NO_DATA,NO_DATA};
    uint16_t   src_inp_info_idx;
    uint16_t   dst_inp_info_idx;
    uint16_t   ptr;
    int        inp_group[2]            = {-1,-1};       /* Group index                  for CIR/EIR connection - Reference to original group config */
    int        inp_idx[2]              = { 0, 0};       /* Input index within the group for CIR/EIR connection - Reference to original group config */

    int        dlength                 = 0;
    int        prio;
    int        idx;
    int        bit_idx;
    int        i,j,k;

    /* Default value for empty input info entry */
    memset((uint8_t*)&empty_input_info, 0, sizeof(tm_input_info));
    empty_input_info.object_idx = NO_DATA;

    for (i = 0; i < 2; i++)
    {
        prio = (int)(*priority[i]);

        if (prio < 0)
          continue;
        else if (prio == RDP_TM_SCHED_PRIORITY_DWRR0)
        {
            inp_group[i]    = 1;
            inp_idx[i]      = *idx_offset[2] - *idx_offset[1] + delta_length[1];
            delta_length[1]++;
        }
        else if (prio == RDP_TM_SCHED_PRIORITY_DWRR1)
        {
            inp_group[i]    = 3;
            inp_idx[i]      = *idx_offset[4] - *idx_offset[3] + delta_length[3];
            delta_length[3]++;
        }
        else if (prio < RDP_TM_SCHED_PRIORITY_DWRR0)
        {
            /* SP0 group */
            inp_group[i]    = 0;
            inp_idx[i]      = prio - RDP_TM_SCHED_PRIORITY_SP0_BASE;
            delta_length[0] = MAX(delta_length[0], (1 + inp_idx[i] - (*idx_offset[1] - *idx_offset[0])));
        }
        else
        {
            /* SP1 group */
            inp_group[i]    = 2;
            inp_idx[i]      = prio - RDP_TM_SCHED_PRIORITY_SP1_BASE;
            delta_length[2] = MAX(delta_length[2], (1 + inp_idx[i] - (*idx_offset[3] - *idx_offset[2])));
        }
    }

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_set_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - idx_offset[ %2d %2d %2d %2d %2d ] - Init0\n",
               node->db_nodeId,node->type,node->nodeId,*idx_offset[0],*idx_offset[1],*idx_offset[2],*idx_offset[3],*idx_offset[4]);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_set_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - group delta_length[ %2d %2d %2d %2d ] - infPtr[ %5d %5d ] gr[%2d %2d] idx[%2d %2d] - Init1\n",
               node->db_nodeId,node->type,node->nodeId,delta_length[0],delta_length[1],delta_length[2],delta_length[3],node->inp_info_ptr[0],node->inp_info_ptr[1],inp_group[0],inp_group[1],inp_idx[0],inp_idx[1]);
#endif

    for (i = 0; i < 4; i++)
        dlength += delta_length[i];

    if (dlength == 0)
        return TM_SCHED_NO_ERROR;       /* Nothing to do */

    /* Build connection bitmap variables - Original one */
    idx = 0;
    for (i = 0; i < 2; i++)
    {
        seg_length = (i == 0) ? 4 : ((4 << seg1_type[0]) - 4);

        if (node->inp_info_ptr[i] != NO_DATA)
        {
            status4inp = &input_info_status->status4inp[node->inp_info_ptr[i] >> 2];
            bit_idx    = node->inp_info_ptr[i] & 0x3;

            for (j = 0; j < seg_length; j++)
            {
                if ((*status4inp & (1 << bit_idx)) != 0)
                    connect_input_bitmap[0] |= (1 << idx);
                idx++;
                bit_idx++;
                status4inp += (bit_idx >> 2);
                bit_idx    &= 0x3;
            }
        }
        else
            idx += seg_length;
    }

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_set_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - off[SP0:DW0:SP1:DW1:end] = [  0 %2d %2d %2d %2d] - in[con:typ:rl] = 0x[ %8x %8x %8x ]  ifP[%5d %5d][%2d %2d] - Begin\n",
               node->db_nodeId,node->type,node->nodeId,group_cfg->dwrr0_offset,group_cfg->sp1_offset,group_cfg->dwrr1_offset,group_cfg->dwrr1_end,connect_input_bitmap[0],node->input_type,node->input_rl_enable,node->inp_info_ptr[0],node->inp_info_ptr[1],((node->inp_info_ptr[0]==NO_DATA)?0:4),((4<<seg1_type[0])-4));
#endif

    /* Build connection bitmap variables - Optimized one */
    connect_input_bitmap[1] = connect_input_bitmap[0];

    dlength = 0;
    for (i = 0; i < 4; i++)
    {
        idx = *idx_offset[i + 1] + dlength;
        if (delta_length[i])
        {
            mask = (1 << idx) - 1;
            connect_input_bitmap[1] = (connect_input_bitmap[1] & mask) | ((connect_input_bitmap[1] & ~mask) << delta_length[i]);
        }
        if (i == inp_group[0])
            connect_input_bitmap[1] |= (1 << (*idx_offset[i] + dlength + inp_idx[0]));
        if (i == inp_group[1])
            connect_input_bitmap[1] |= (1 << (*idx_offset[i] + dlength + inp_idx[1]));
        dlength += delta_length[i];
    }
    nb_input[1] += dlength;

    /* Estimation of the second input info segment (inp_info_ptr1) type */
    while (nb_input[1] > (4 << seg1_type[1]))
        seg1_type[1]++;

    /* Input Info first  segment */
    if (connect_input_bitmap[1] & 0xF)
    {
        /* inp_info_ptr[0] must point to input info data */
        if (node->inp_info_ptr[0] == NO_DATA)
            get_free_input_info_segment(input_info_status, &inp_info_ptr[0], INP4_SEG_IDX, NULL, new_inp4_seg, input_info_mem_change);
        else
            inp_info_ptr[0] = node->inp_info_ptr[0];
    }

    /* Input Info second segment */
    if (connect_input_bitmap[1] & ~0xF)
    {
        /* inp_info_ptr[1] must point to input info data */
        if ((node->inp_info_ptr[1] == NO_DATA) || (seg1_type[1] > seg1_type[0]))
            get_free_input_info_segment(input_info_status, &inp_info_ptr[1], (seg1_type[1] + 1), NULL, new_inp4_seg, input_info_mem_change);
        else
            inp_info_ptr[1] = node->inp_info_ptr[1];
    }

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_set_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - group delta_length[ %2d %2d %2d %2d ] - infPtr[ %5d %5d ] ==> [ %5d %5d ]\n",
               node->db_nodeId,node->type,node->nodeId,delta_length[0],delta_length[1],delta_length[2],delta_length[3],node->inp_info_ptr[0],node->inp_info_ptr[1],inp_info_ptr[0],inp_info_ptr[1]);
#endif

    /* Log current Input Info Memory status */
    change_idx = input_info_mem_change->nb_change;
    for (i = 0; i < 2; i++)
    {
        for (j = 0; j < 2; j++)
        {
            ptr = (j == 0) ? node->inp_info_ptr[i] : ((inp_info_ptr[i] != node->inp_info_ptr[i]) ? inp_info_ptr[i] : NO_DATA);

            if (ptr != NO_DATA)
            {
                mem_segment = &input_info_mem_change->mem_state[change_idx].mem_segment;
                status4inp  = &input_info_status->status4inp[ptr >> 2];
                seg_length  = ((i == 0) ? 4 : ((4 << seg1_type[j]) - 4)) >> 2;

                mem_segment->offset = (ptr >> 2);
                mem_segment->length = seg_length;
                for (k = 0; k < seg_length; k++)
                    mem_segment->data[k] = status4inp[k];
                input_info_mem_change->mem_state[change_idx].extra_ptr_state.inp_info_ptr_idx = NO_DATA;
                change_idx++;
#ifdef DRV_TM_INPUTINFO_DBG
                if (change_idx > nb_change_max)
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_set_group_config: nb_change_max = %2d --> %2d\n",nb_change_max,change_idx);
                    nb_change_max = change_idx;
                }
#endif
                assert(change_idx < INPUT_INFO_MEM_CHANGE_MAX);
            }
        }
    }
    input_info_mem_change->nb_change = change_idx;

    /* Move Input Info entries according to delta_length[i] */
    for (idx = 3; idx >= 0; idx--)
    {
        dlength -= delta_length[idx];
        for (i = (*idx_offset[idx + 1] - 1); i >= *idx_offset[idx]; i--)
        {
            if (connect_input_bitmap[0] & (1 << i))
            {
                /* Input present ==> It should be moved */
                j = i + dlength;
                src_inp_info_idx = (i < 4) ? node->inp_info_ptr[0] + i : node->inp_info_ptr[1] + (i - 4);
                dst_inp_info_idx = (j < 4) ? inp_info_ptr[0]       + j : inp_info_ptr[1]       + (j - 4);

                if (src_inp_info_idx != dst_inp_info_idx)
                {
                    tm_tree_inputinfo_move_entry(tree, src_inp_info_idx, dst_inp_info_idx, j, &empty_input_info);
                    _move_bitmap_bit(&node->input_type     , i, j);
                    _move_bitmap_bit(&node->input_rl_enable, i, j);
                }
            }
        }
    }

    /* Check if segments or part of segments should be released and run updateFreeInputInfoPointers if needed */
    if ((node->inp_info_ptr[0] != NO_DATA) && (node->inp_info_ptr[0] != inp_info_ptr[0]))
    {
        /* Free 4-inp segment pointed by node->inp_info_ptr[0] */
        input_info_segment_release(input_info_status, node->inp_info_ptr[0], 4);
        updateStatus = BCMOS_TRUE;
    }

    if (  (node->inp_info_ptr[1] != NO_DATA) &&
        ( (node->inp_info_ptr[1] != inp_info_ptr[1]) ||                                 /* Old and new segments are distinct                                   ==> Free complete old segment    */
         ((node->inp_info_ptr[1] == inp_info_ptr[1]) && (seg1_type[1] < seg1_type[0]))  /* Old and new segments have same start address but new one is shorter ==> Free end part of old segment */
        )
       )
    {
        /* If new segment must be longer than original one, it will been allocated to a new position. */
        /* Free totally or partially x-inp segment pointed by node->inp_info_ptr[1]                   */
        seg_ptr    = node->inp_info_ptr[1];
        seg_length = (4 << seg1_type[0]) - 4;

        /* ==> Change segment type   */
        if (node->inp_info_ptr[1] == inp_info_ptr[1])
        {
           seg_length = (4 << seg1_type[1]) - 4;
           input_info_segment_change_type(input_info_status, seg_ptr, seg_length, regularType2SegLabel[seg1_type[1]]);
           seg_ptr   += seg_length;
           seg_length = (4 << seg1_type[0]) - 4 - seg_length;
        }

        /* ==> Release excess length */
        input_info_segment_release(input_info_status, seg_ptr, seg_length);
        updateStatus = BCMOS_TRUE;
    }

    if (updateStatus)
        updateFreeInputInfoPointers(input_info_status);

    /* Save scheduler modifications */
    node->inp_info_ptr[0] = inp_info_ptr[0];
    node->inp_info_ptr[1] = inp_info_ptr[1];
    node->type            = ((seg1_type[1] & INP_PTR1_SIZE_MASK) << INP_PTR1_SIZE_SHIFT) | (node->type & TYPE_MASK);

    dlength = 0;
    for (i = 0; i < 4; i++)
    {
        dlength            += delta_length[i];
        *idx_offset[i + 1] += dlength;
    }

    /* Recalculate hp_num based on new scheduler layout */
    node->hp_num = calcSchedulerHpNum(node, TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT);

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_set_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - off[SP0:DW0:SP1:DW1:end] = [  0 %2d %2d %2d %2d] - in[con:typ:rl] = 0x[ %8x %8x %8x ]  ifP[%5d %5d][%2d %2d] - End\n",
               node->db_nodeId,node->type,node->nodeId,group_cfg->dwrr0_offset,group_cfg->sp1_offset,group_cfg->dwrr1_offset,group_cfg->dwrr1_end,connect_input_bitmap[1],node->input_type,node->input_rl_enable,node->inp_info_ptr[0],node->inp_info_ptr[1],((node->inp_info_ptr[0]==NO_DATA)?0:4),((4<<seg1_type[1])-4));
#endif

    return TM_SCHED_NO_ERROR;
}

int tm_tree_sched_opt_group_config(tm_tree *tree, tm_sched *node, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change)
{
    /******************************************************************************************************************************************************************/
    /* Node must be of REGULAR type - Given a compact regular node, optimize input connection (remove unused inputs on dwrr groups) and set updated group_cfg offsets */
    /******************************************************************************************************************************************************************/
    tm_tree_inputInfoMem_status *input_info_status = &tree->inputInfoStatus;
    tm_input_group_cfg          *group_cfg         = &node->group_cfg;
    tm_input_info                empty_input_info;
    uint8_t                     *status4inp;
    tm_mem_byte_segment         *mem_segment;
    int                          change_idx;

    uint32_t       connect_input_bitmap[2] = {0,0};
    int16_t        null_offset             = 0;
    int16_t       *idx_offset[5]           = {&null_offset, &group_cfg->dwrr0_offset, &group_cfg->sp1_offset, &group_cfg->dwrr1_offset, &group_cfg->dwrr1_end};
    int            delta_length[4]         = {0,0,0,0};       /* Required group length increase to include new inputs */
    int            nb_input[2]             = {group_cfg->dwrr1_end,group_cfg->dwrr1_end};
    int            seg1_type[2]            = {(node->type>>INP_PTR1_SIZE_SHIFT) & INP_PTR1_SIZE_MASK,0};
    int            seg_length;
    uint16_t       seg_ptr;
    bcmos_bool     updateStatus            = BCMOS_FALSE;
    uint16_t       inp_info_ptr[2]         = {node->inp_info_ptr[0],node->inp_info_ptr[1]};
    uint16_t       src_inp_info_idx;
    uint16_t       dst_inp_info_idx;
    uint16_t       ptr;

    int            dlength                 = 0;
    int            dlength_init;
    int            inp_idx                 = 0;
    int            group_sp;
    int            group_start             = 0;
    int            group_stop              = 0;
    int            gr;

    int            di;
    int            idx;
    int            bit_idx;
    int            i,j;

    /* Default value for empty input info entry */
    memset((uint8_t*)&empty_input_info,0,sizeof(tm_input_info));
    empty_input_info.object_idx = NO_DATA;

    /* Build connection bitmap variables - Original one */
    idx = 0;
    for (i = 0; i < 2; i++)
    {
        seg_length = (i == 0) ? 4 : ((4 << seg1_type[0]) - 4);

        if (node->inp_info_ptr[i] != NO_DATA)
        {
            status4inp = &input_info_status->status4inp[node->inp_info_ptr[i] >> 2];
            bit_idx    = node->inp_info_ptr[i] & 0x3;

            for (j = 0; j < seg_length; j++)
            {
                if ((*status4inp & (1 << bit_idx)) != 0)
                    connect_input_bitmap[0] |= (1 << idx);
                idx++;
                bit_idx++;
                status4inp += (bit_idx >> 2);
                bit_idx    &= 0x3;
            }
        }
        else
            idx += seg_length;
    }

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_opt_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - off[SP0:DW0:SP1:DW1:end] = [  0 %2d %2d %2d %2d] - in[con:typ:rl] = 0x[ %8x %8x %8x ]  ifP[%5d %5d][%2d %2d] - Begin\n",
               node->db_nodeId,node->type,node->nodeId,group_cfg->dwrr0_offset,group_cfg->sp1_offset,group_cfg->dwrr1_offset,group_cfg->dwrr1_end,connect_input_bitmap[0],node->input_type,node->input_rl_enable,node->inp_info_ptr[0],node->inp_info_ptr[1],((node->inp_info_ptr[0]==NO_DATA)?0:4),((4<<seg1_type[0])-4));
#endif

    /* Log current Input Info Memory status */
    change_idx = input_info_mem_change->nb_change;
    for (i = 0; i < 2; i++)
    {
        ptr = node->inp_info_ptr[i];

        if (ptr != NO_DATA)
        {
            mem_segment = &input_info_mem_change->mem_state[change_idx].mem_segment;
            status4inp  = &input_info_status->status4inp[ptr >> 2];
            seg_length  = ((i == 0) ? 4 : ((4 << seg1_type[0]) - 4)) >> 2;

            mem_segment->offset = (ptr >> 2);
            mem_segment->length = seg_length;
            for (j = 0; j < seg_length; j++)
                mem_segment->data[j] = status4inp[j];
            input_info_mem_change->mem_state[change_idx].extra_ptr_state.inp_info_ptr_idx = NO_DATA;
            change_idx++;
#ifdef DRV_TM_INPUTINFO_DBG
            if (change_idx > nb_change_max)
            {
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_opt_group_config: nb_change_max = %2d --> %2d\n",nb_change_max,change_idx);
                nb_change_max = change_idx;
            }
#endif
            assert(change_idx < INPUT_INFO_MEM_CHANGE_MAX);
        }
    }
    input_info_mem_change->nb_change = change_idx;

    /* Build connection bitmap variables - Optimized one */
    inp_idx = 0;
    dlength = 0;
    idx     = 0;
    for (gr = 0; gr < 4; gr++)
    {
        group_sp    = ((gr & 0x1) == 0);
        group_start = *idx_offset[gr    ];
        group_stop  = *idx_offset[gr + 1];

        dlength_init = dlength;
        while (idx < group_stop)
        {
            if (group_sp)
            {
                idx = group_stop;
                while ((idx > group_start) && ((connect_input_bitmap[0] & (1 << (idx - 1))) == 0))
                    idx--;
                di = group_stop - idx;
            }
            else
            {
                while ((idx < group_stop) && ((connect_input_bitmap[0] & (1 << idx)) != 0))
                    idx++;
                di = (idx == group_stop) ? 0 : 1;
            }

#if 0
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_opt_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - group[#:sp:start:stop] [ %1d %1d %2d %2d] seg[inp_idx:length] = [ %2d %2d ]\n",
                       node->db_nodeId,node->type,node->nodeId,gr,group_sp,group_start,group_stop,idx,di);
#endif

            /* Input Info segment from index <idx> and length <di> is unused. */
            /* Compress the used Input Info data to reduce memory usage.      */
            for (i = inp_idx; i < idx; i++)
            {
                if (connect_input_bitmap[0] & (1 << i))
                {
                    /* Input present ==> It should be moved */
                    j = i + dlength;

                    /* Assign a 4-inp segment if needed */
                    if ((j < 4) && (inp_info_ptr[0] == NO_DATA))
                        get_free_input_info_segment(input_info_status, &inp_info_ptr[0], INP4_SEG_IDX, NULL, new_inp4_seg, input_info_mem_change);

                    src_inp_info_idx = (i < 4) ? node->inp_info_ptr[0] + i : node->inp_info_ptr[1] + (i - 4);
                    dst_inp_info_idx = (j < 4) ? inp_info_ptr[0]       + j : inp_info_ptr[1]       + (j - 4);

                    if (src_inp_info_idx != dst_inp_info_idx)
                    {
                        tm_tree_inputinfo_move_entry(tree, src_inp_info_idx, dst_inp_info_idx, j, &empty_input_info);
                        _move_bitmap_bit(&node->input_type     , i, j);
                        _move_bitmap_bit(&node->input_rl_enable, i, j);
                    }

                    connect_input_bitmap[1] |= (1 << j);
                }
            }
            idx     += di;
            dlength -= di;
            inp_idx  = idx;
        }

        if (inp_idx == *idx_offset[gr + 1])
            delta_length[gr] = dlength - dlength_init;
    }
    nb_input[1] += dlength;

    /* Estimation of the second input info segment (inp_info_ptr1) type */
    while (nb_input[1] > (4 << seg1_type[1]))
        seg1_type[1]++;

    /* Input Info first  segment */
    if ((connect_input_bitmap[1] &  0xF) == 0)
        inp_info_ptr[0] = NO_DATA;

    /* Input Info second segment */
    if ((connect_input_bitmap[1] & ~0xF) == 0)
        inp_info_ptr[1] = NO_DATA;

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_opt_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - group delta_length[ %2d %2d %2d %2d ] - infPtr[ %5d %5d ] ==> [ %5d %5d ]\n",
               node->db_nodeId,node->type,node->nodeId,delta_length[0],delta_length[1],delta_length[2],delta_length[3],node->inp_info_ptr[0],node->inp_info_ptr[1],inp_info_ptr[0],inp_info_ptr[1]);
#endif

    /* Check if segments or part of segments should be released and run updateFreeInputInfoPointers if needed */
    if ((node->inp_info_ptr[0] != NO_DATA) && (node->inp_info_ptr[0] != inp_info_ptr[0]))
    {
        /* Free 4-inp segment pointed by node->inp_info_ptr[0] */
        input_info_segment_release(input_info_status, node->inp_info_ptr[0], 4);
        *new_inp4_seg -= 1;
        updateStatus   = BCMOS_TRUE;
    }

    if ((node->inp_info_ptr[1] != NO_DATA) &&
        (( node->inp_info_ptr[1] != inp_info_ptr[1]) ||                                 /* Old and new segments are distinct                                   ==> Free complete old segment    */
         ((node->inp_info_ptr[1] == inp_info_ptr[1]) && (seg1_type[1] < seg1_type[0]))  /* Old and new segments have same start address but new one is shorter ==> Free end part of old segment */
        )
       )
    {
        /* If new segment must be longer than original one, it will been allocated to a new position. */
        /* Free totally or partially x-inp segment pointed by node->inp_info_ptr[1]                   */
        seg_ptr    = node->inp_info_ptr[1];
        seg_length = (4 << seg1_type[0]) - 4;

        /* ==> Change segment type   */
        if (node->inp_info_ptr[1] == inp_info_ptr[1])
        {
           seg_length = (4 << seg1_type[1]) - 4;
           input_info_segment_change_type(input_info_status, seg_ptr, seg_length, regularType2SegLabel[seg1_type[1]]);
           seg_ptr   += seg_length;
           seg_length = (4 << seg1_type[0]) - 4 - seg_length;
        }

        /* ==> Release excess length */
        input_info_segment_release(input_info_status, seg_ptr, seg_length);
        *new_inp4_seg -= (seg_length >> 2);
        updateStatus   = BCMOS_TRUE;
    }

    if (updateStatus)
        updateFreeInputInfoPointers(input_info_status);

    /* Save scheduler modifications */
    node->inp_info_ptr[0] = inp_info_ptr[0];
    node->inp_info_ptr[1] = inp_info_ptr[1];
    node->type            = ((seg1_type[1] & INP_PTR1_SIZE_MASK) << INP_PTR1_SIZE_SHIFT) | (node->type & TYPE_MASK);

    dlength = 0;
    for (i = 0; i < 4; i++)
    {
        dlength            += delta_length[i];
        *idx_offset[i + 1] += dlength;
    }

    /* Recalculate hp_num based on new scheduler layout */
    node->hp_num = calcSchedulerHpNum(node, TM_SCHED_CFG_DATA_NUM_HP_INPUTS_DEFAULT);

#ifdef COMPACT_INPUT_ALLOCATION_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_opt_group_config: Node [idx:dnId:typ:nId] = [       0x%7x 0x%2x %4d ] - off[SP0:DW0:SP1:DW1:end] = [  0 %2d %2d %2d %2d] - in[con:typ:rl] = 0x[ %8x %8x %8x ]  ifP[%5d %5d][%2d %2d] - End\n",
               node->db_nodeId,node->type,node->nodeId,group_cfg->dwrr0_offset,group_cfg->sp1_offset,group_cfg->dwrr1_offset,group_cfg->dwrr1_end,connect_input_bitmap[1],node->input_type,node->input_rl_enable,node->inp_info_ptr[0],node->inp_info_ptr[1],((node->inp_info_ptr[0]==NO_DATA)?0:4),((4<<seg1_type[1])-4));
#endif

    return TM_SCHED_NO_ERROR;
}

static uint8_t _tm_tree_get_sched_level(tm_tree *tree, uint32_t db_nodeId, bcmos_bool reset)
{
    tm_sched_list                 *schedulerList   = &tree->schedulerList;
    tm_sched                      *node;
    uint32_t                       node_id_mask    = DB_SCHEDULER_NODE_ID_MASK    << DB_SCHEDULER_NODE_ID_OFFSET;
    uint32_t                       subnode_id_mask = DB_SCHEDULER_SUBNODE_ID_MASK << DB_SCHEDULER_SUBNODE_ID_OFFSET;
    uint16_t                       node_idx        = 0;
    uint16_t                       free_idx;
    int                            nb_scheduler    = 0;
    int                            own_scheduler   = 0;
    uint8_t                        level           = TM_OBJECT_STATE_UNKNOWN_LEVEL;

    if (tree->type & TM_TREE_TYPE_AGGREGATE)
        return TM_OBJECT_STATE_AGGREGATE_LEVEL;

    while ((node_idx = findSchedulerNodeIdx(schedulerList, db_nodeId, node_id_mask, node_idx, &free_idx)) != NO_DATA)
    {
        node = &schedulerList->schedulerNode[node_idx];

        if (!reset || (node->db_nodeId != db_nodeId))
        {
            if (level == TM_OBJECT_STATE_UNKNOWN_LEVEL)
            {
                /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_get_sched_level      : db_nodeId = 0x%8x - level = %2x -> 0x%2x - Node[idx:dnid:state] = [ %5d 0x%8x 0x%2x ]\n",
                    db_nodeId,level,node->state & TM_OBJECT_STATE_LEVEL_MASK,node_idx,node->db_nodeId,node->state); */
                level = node->state & TM_OBJECT_STATE_LEVEL_MASK;
            }
            else if (((node->state & TM_OBJECT_STATE_LEVEL_MASK) != TM_OBJECT_STATE_UNKNOWN_LEVEL) && (level != (node->state & TM_OBJECT_STATE_LEVEL_MASK)))
            {
                /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_get_sched_level      : db_nodeId = 0x%8x - level = %2x         - Node[idx:dnid:state] = [ %5d 0x%8x 0x%2x ] - ALARM Incompatible node level\n",
                    db_nodeId,level,node_idx,node->db_nodeId,node->state); */
                assert(0);
            }
        }

        if ((node->db_nodeId & (node_id_mask | subnode_id_mask)) == (db_nodeId & (node_id_mask | subnode_id_mask)))
            own_scheduler++;
        else
            nb_scheduler++;

        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_get_sched_level      : db_nodeId = 0x%8x - #sched[own:other] = [ %2d : %2d ] - Node[idx=%4d].db_nodeId = 0x%8x\n",db_nodeId,own_scheduler,nb_scheduler,node_idx,node->db_nodeId); */
        node_idx++;
    }

    if (level != TM_OBJECT_STATE_UNKNOWN_LEVEL)
    {
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_get_sched_level     A: db_nodeId = 0x%8x - #sched[own:other] = [ %2d : %2d ] - Return 0x%2x\n",db_nodeId,own_scheduler,nb_scheduler,level); */
        return level;
    }
    else
    {
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_get_sched_level     B: db_nodeId = 0x%8x - #sched[own:other] = [ %2d : %2d ] - Return 0x%2x\n",db_nodeId,own_scheduler,nb_scheduler,level); */
        return (nb_scheduler ? TM_OBJECT_STATE_USER_LEVEL : TM_OBJECT_STATE_UNKNOWN_LEVEL);
    }
}

static int _tm_tree_sched_get_input_idx(tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, int *inpIdxHw, tm_output_info *output_info, const tm_sched_params *sched_params, uint8_t srcOutType)
{
    /********************************************************************************************************/
    /* Given the scheduler requested connection (<*sched_params>), determine the HW input index to connect. */
    /********************************************************************************************************/
    tm_sched_list          *schedulerList      = &tree->schedulerList;
    tm_sched               *node;
    tm_priority             priority           = sched_params->priority;
    uint8_t                 node_type;
    int                     startIdx;
    int                     nb_input;
    int                     errorCode;

    if (nodePtr)
        node = nodePtr;
    else
    {
        if (nodeIdx == NO_DATA)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_input_idx   : Node [idx:dnId:typ:nId] = [ %5d 0x                  ] - Request  -  Node does not exist!  -  ALARM\n",nodeIdx);
            return TM_SCHED_ID_UNASSIGNED_ERROR;
        }
        node = &schedulerList->schedulerNode[nodeIdx];
    }

    node_type = node->type & TYPE_MASK;

#if 0
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_get_input_idx   : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ] - priority = %2d ==> inpIdxHw      =       %5d    -  &inp_info_ptr[0:1] = [ %5d : %5d ] - srcOutType = %2d - Begin\n",
             nodeIdx,node->db_nodeId,node->type,priority,*inpIdxHw,(uint32_t)node->inp_info_ptr[0],(uint32_t)node->inp_info_ptr[1],srcOutType);
#endif

    if ((priority == RDP_TM_SCHED_PRIORITY_DWRR0) || (priority == RDP_TM_SCHED_PRIORITY_DWRR1))
    {
        startIdx = (node_type==REDUCED_NODE) ? 0 : 16;
        nb_input = sched_dwrrNbInputs[node_type];

        if (priority == RDP_TM_SCHED_PRIORITY_DWRR0)
        {
            output_info->idx = 0;
            if (node_type==REGULAR_NODE)
            {
                startIdx  = node->group_cfg.dwrr0_offset;
                nb_input  = node->group_cfg.sp1_offset - node->group_cfg.dwrr0_offset;
            }
        }
        else
        {
            output_info->idx = 1;
            if (node_type==REGULAR_NODE)
            {
                startIdx  = node->group_cfg.dwrr1_offset;
                nb_input  = node->group_cfg.dwrr1_end  - node->group_cfg.dwrr1_offset;
            }
            else
                startIdx += nb_input;
        }
        output_info->input_weight = (int32_t)(sched_params->weight);

        errorCode = tm_tree_sched_search_input_idx(tree, node, nodeIdx, node->type, startIdx, 0, 0, inpIdxHw);
        if (errorCode)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_input_idx   : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ] - priority = %2d  -  ALARM - DWRR Input Index assignment error\n",nodeIdx,node->db_nodeId,node->type,priority);
            return errorCode;
        }
        else
        {
            if ((*inpIdxHw-startIdx)>=nb_input)
            {
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_input_idx   : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ] - priority = %2d  -  ALARM - DWRR input[startHw:idxHw:#dw] = [%3d:%3d:%3d] Full error\n",nodeIdx,node->db_nodeId,node->type,priority,startIdx,*inpIdxHw,nb_input);
                return TM_SCHED_INPUT_DWRR_FULL_ERROR;
            }
        }
    }
    else
    {
        bcmos_bool is_inp_idx_hw_free;
        int        sp1_offset = node->group_cfg.sp1_offset;

        *inpIdxHw = (priority < RDP_TM_SCHED_PRIORITY_DWRR0) ? ((int)priority - RDP_TM_SCHED_PRIORITY_SP0_BASE) : (sp1_offset + ((int)priority - RDP_TM_SCHED_PRIORITY_SP1_BASE));

        /* Check that <*inpIdxHw> is free */
        errorCode = _tm_tree_sched_is_input_idx_free(tree, node, nodeIdx, node->type, *inpIdxHw, &is_inp_idx_hw_free);
        if (errorCode)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_input_idx   : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ] - [priority:inpIdxHw]  = [ %2d : %4d ]  -  ALARM - _tm_tree_sched_is_input_idx_free\n",nodeIdx,node->db_nodeId,node->type,priority,*inpIdxHw);
            return errorCode;
        }
        else if (is_inp_idx_hw_free == BCMOS_FALSE)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_sched_get_input_idx   : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ] - [priority:inpIdxHw]  = [ %2d : %4d ]  -  ALARM - HW Input Index unavailable\n",nodeIdx,node->db_nodeId,node->type,priority,*inpIdxHw);
            return TM_SCHED_INPUT_UNAVAILABLE_ERROR;
        }
    }

    /* Evaluate the reference rate for the selected input */
    tm_sched_get_rate(node, *inpIdxHw, output_info->output_rate);

#ifdef DRV_TM_SCHED_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_sched_get_input_idx   : Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x      ] - inp_info_ptr[0:1] = [ %5d : %5d ] - priority = %2d ==> inp_idx_hw = %3d - srcOutType = %2d\n",
               nodeIdx, node->db_nodeId, node->type, (uint32_t)node->inp_info_ptr[0], (uint32_t)node->inp_info_ptr[1], priority, *inpIdxHw, srcOutType);
#endif

    return TM_SCHED_NO_ERROR;
}

#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
static int _tm_tree_sched_convert_input_idx_src_to_dst(tm_tree *tree, int src_type, int dst_type, int src_input_idx_hw, tm_input_group_cfg *src_group_cfg, tm_input_group_cfg *dst_group_cfg, uint16_t *dst_dwrr_inp_cnt)
{
    /***************************************************************************************************************************************************************/
    /* Function used in case of scheduler type change to evaluate the destination scheduler input index corresponding to the provided input index in the scheduler */
    /* Assumptions:                                                                                                                                                */
    /*     - Supported scheduler type change : REGULAR -> ULTRAWIDE or ULTRAWIDE -> REGULAR (only these two changes supported)                                     */
    /*     - Destination scheduler DWRR group: All existing connections are compacted in the first dst_dwrr_inp_cnt[i] index of the corresponding group            */
    /***************************************************************************************************************************************************************/
    int        dst_input_idx_hw = NO_DATA;
    bcmos_bool spx_first        = BCMOS_FALSE;

    int src_offset[4] = {0,  8, 16, 272};
    int dst_offset[4] = {0, 16,  8, 272};

    assert(((src_type == REGULAR_NODE  ) && (dst_type == ULTRAWIDE_NODE)) ||
           ((src_type == ULTRAWIDE_NODE) && (dst_type == REGULAR_NODE  )));

    if (src_type == REGULAR_NODE)
    {
        /* Make sure inputs can be mapped! */
        assert((src_group_cfg->dwrr0_offset <= 8) && ((src_group_cfg->dwrr1_offset-src_group_cfg->sp1_offset) <= 8));

        src_offset[1] = src_group_cfg->dwrr0_offset;
        src_offset[2] = src_group_cfg->sp1_offset;
        src_offset[3] = src_group_cfg->dwrr1_offset;
    }
    else
    {
        dst_offset[1] = dst_group_cfg->sp1_offset;
        dst_offset[2] = dst_group_cfg->dwrr0_offset;
        dst_offset[3] = dst_group_cfg->dwrr1_offset;
        spx_first     = BCMOS_TRUE;
    }

    if      (src_input_idx_hw < src_offset[1])
        dst_input_idx_hw = dst_offset[0] + (src_input_idx_hw - src_offset[0]);                                                          /* SP0       */
    else if (src_input_idx_hw < src_offset[2])
        dst_input_idx_hw = dst_offset[1] + (spx_first ? (src_input_idx_hw - src_offset[1]) : dst_dwrr_inp_cnt[0]);                      /* SP1/DWRR0 */
    else if (src_input_idx_hw < src_offset[3])
        dst_input_idx_hw = dst_offset[2] + (spx_first ? dst_dwrr_inp_cnt[0]                : (src_input_idx_hw - src_offset[2]));       /* DWRR0/SP1 */
    else
        dst_input_idx_hw = dst_offset[3] + dst_dwrr_inp_cnt[1];                                                                         /* DWRR1     */

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "_tm_tree_sched_convert_input_idx_src_to_dst: [src, dst]input_idx_hw = [%3d, %3d] - dwrr_inp_cnt = [%d, %d]\n", src_input_idx_hw, dst_input_idx_hw, dst_dwrr_inp_cnt[0], dst_dwrr_inp_cnt[1]); */

    return dst_input_idx_hw;
}
#endif
#endif

bcmos_bool tm_tree_queue_is_active(tm_tree *tree, int qm_id, uint16_t local_qm_q_idx)
{
    tm_queue_list      *queueList = &tree->queueList;
    uint16_t            queue_idx;
    int                 queue_set_length;
    bcmos_bool          is_active = BCMOS_FALSE;

    if (local_qm_q_idx != NO_DATA)
    {
        queue_idx        = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);
        queue_set_length = (queueList->queueData[queue_idx].queue_set_cfg     ) & 0xFF;
        queue_idx       -= (queueList->queueData[queue_idx].queue_set_cfg >> 8) & 0xFF;
        while (queue_set_length > 0)
        {
            if (queueList->queueData[queue_idx].state & TM_OBJECT_STATE_ACTIVE_BIT)
            {
                is_active = BCMOS_TRUE;
                break;
            }
            queue_idx++;
            queue_set_length--;
        }
    }

    return is_active;
}

int tm_tree_queue_get_local_qm_q_idx(tm_tree *tree, int qm_id, uint16_t queue_set_cfg, uint16_t *queue_set_local_qm_q_idx)
{
    /*********************************************************************************************************************/
    /* Return the queue set QM local base address <queue_set_local_qm_q_idx> for the requested queue set <queue_set_cfg>.*/
    /* The proposed address is a candidate as long as relative queue positions [rel_idx:(queue_set_length-1)] are free.  */
    /* Otherwise a new queue segment has to be assigned.                                                                 */
    /*********************************************************************************************************************/
    tm_queue_list      *queueList          = &tree->queueList;
    tm_queue           *queue              =  queueList->queueData;
    uint16_t            qm_start_idx       = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[QM_DS];
    uint16_t            rel_idx            = (queue_set_cfg >> 8) & 0xFF;
    int                 queue_set_length   = (queue_set_cfg     ) & 0xFF;
    uint16_t            queue_idx_max      = qm_start_idx + queueList->nbQueueInt[qm_id];
    uint16_t            queue_idx;

    if ((queue_set_length < 1) || (queue_set_length > NB_QUEUE_ID_EXT))
        return TM_QUEUE_QUEUE_SET_ERROR;

    if (*queue_set_local_qm_q_idx != NO_DATA)
    {
        queue_idx = tm_queue_local_qm_q_idx_to_idx(queueList, *queue_set_local_qm_q_idx, qm_id);
        if ((queue_idx + queue_set_length) > queue_idx_max)
            *queue_set_local_qm_q_idx = NO_DATA;
        while ((*queue_set_local_qm_q_idx != NO_DATA) && (rel_idx < queue_set_length))
        {
            /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_get_local_qm_q_idx: queue[queue_idx(base+rel|length)=%5d(%5d+%1d|%1d)].db_queueId = 0x%6x\n",queue_idx + rel_idx,queue_idx,rel_idx,queue_set_length,queue[queue_idx + rel_idx].db_queueId);*/
            if (queue[queue_idx + rel_idx].db_queueId != NO_DATA)
                *queue_set_local_qm_q_idx = NO_DATA;
            rel_idx++;
        }
    }

    if (*queue_set_local_qm_q_idx == NO_DATA)
    {
        queue_idx = get_free_segment_ptr(queueList, qm_id, queue_set_length);

        if (queue_idx == NO_DATA)
            return TM_QUEUE_NO_MEMORY_ERROR;
        else
        {
            /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_get_local_qm_q_idx: New base queue_idx = %5d\n",queue_idx);*/
            queue_idx += qm_start_idx;                          /* Add offset idx dependent on QM */
        }
    }

    /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_get_local_qm_q_idx: qm_id=%1d  qm_start_idx[0:1]= [ %4d : %4d ] - queue_idx = %4d  queue_set_local_qm_q_idx = 0x%4x\n",qm_id,0,queueList->nbQueueInt[QM_DS],queue_idx,tm_queue_idx_to_local_qm_q_idx(queueList, queue_idx));*/
    *queue_set_local_qm_q_idx = tm_queue_idx_to_local_qm_q_idx(queueList, queue_idx);

    return TM_QUEUE_NO_ERROR;
}

#ifdef ONU
int tm_tree_queue_get_parent_type(tm_tree *tree, uint32_t parent_db_node_id, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection)
#else
int tm_tree_queue_get_parent_type(tm_tree *tree, const bcmolt_rdp_tm_queue_key_ext *rdp_queue_key_ext, const bcmolt_rdp_tm_queue_cfg_data *rdp_queue_cfg, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection)
#endif
{
    tm_sched_list *schedulerList  = &tree->schedulerList;
    tm_sched      *parent_node;
    uint16_t       parent_nodeIdx;
    uint8_t        outConnect;
    uint8_t        type;
    uint8_t        state;
    int            error_code;

#ifdef ONU
    error_code = tm_queue_getParentNodeIdx(parent_db_node_id, schedulerList, &parent_nodeIdx, &outConnect);
#else
    error_code = tm_queue_getParentNodeIdx(rdp_queue_key_ext, rdp_queue_cfg, schedulerList, &parent_nodeIdx, &outConnect);
#endif
    if (error_code)
        return error_code;

    parent_node = &schedulerList->schedulerNode[parent_nodeIdx];
    type        = parent_node->type;
    state       = parent_node->state;

    /* Type mapping */
    switch (type & TYPE_MASK)
    {
        case REDUCED_NODE:
            *sched_type = TM_SCHED_NODE_TYPE_REDUCED_NODE;
            break;
        case REGULAR_NODE:
            *sched_type = TM_SCHED_NODE_TYPE_REGULAR_NODE;
            break;
        case WIDE_NODE:
            *sched_type = TM_SCHED_NODE_TYPE_WIDE_NODE;
            break;
        default: /* ULTRAWIDE_NODE */
            *sched_type = (state & TM_OBJECT_STATE_GENERIC_TYPE_BIT) ? TM_SCHED_NODE_TYPE_GENERIC_NODE : TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE;
            break;
    }

    *is_input_connection = (parent_node->inp_info_ptr[0] != NO_DATA) || (parent_node->inp_info_ptr[1] != NO_DATA);

#ifdef DRV_TM_QUEUE_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_get_parent_type : pNode[idx:type:state] = [ %5d 0x%2x 0x%2x ] - inp_info_ptr[0:1] = [ %5d %5d ] - [sched_type:is_input_connection] = [ %3d %1d ]\n",
               parent_nodeIdx, type, state, parent_node->inp_info_ptr[0], parent_node->inp_info_ptr[1], *sched_type, *is_input_connection);
#endif

    return TM_QUEUE_NO_ERROR;
}

/* specify QM in which to create the queue */
#ifdef ONU
int tm_tree_queue_create_entry(tm_tree *tree, tm_queue_config *queue_cfg, uint8_t state, int qm_id, uint16_t queue_set_cfg, uint16_t *local_qm_q_idx, uint32_t *peak_rate)
#else
int tm_tree_queue_create_entry(tm_tree *tree, const bcmolt_rdp_tm_queue_key_ext *rdp_queue_key_ext, bcmolt_rdp_tm_queue_cfg_data *rdp_queue_cfg, uint8_t state, int qm_id, uint16_t queue_set_cfg, uint16_t *local_qm_q_idx, uint32_t *peak_rate)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_queue_key     *rdp_queue_key        = rdp_queue_key_ext->key;
#endif
    tm_sched_list                     *schedulerList        = &tree->schedulerList;
    tm_object_list                    *int_object_list      = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_queue_list                     *queueList            = &tree->queueList;
    tm_occupancy_state                *occupancy_state      = &queueList->occupancy_state[qm_id];
    uint16_t                          *free_segment_ptr     = &queueList->free_segment_ptr[qm_id][0];
    uint16_t                          *largest_free_segment = &queueList->largest_free_segment[qm_id][0];
    int                                object_type          = (qm_id == QM_DS) ? TM_INTERNAL_OBJECT_QM0_QUEUE_MEM_STATUS : TM_INTERNAL_OBJECT_QM1_QUEUE_MEM_STATUS;
#ifdef ONU
    uint8_t                            queue_id             = queue_cfg->queue_id;
    uint32_t                           parent_db_nodeId     = queue_cfg->parent_db_node_id;
    tm_sched_params                   *sched_params         = queue_cfg->sched_params;
    tm_shaping                        *shaping[2]           = { &queue_cfg->shaping[0]     , &queue_cfg->shaping[1]          };
    int                                l4s                  = 0;
#else
    tm_sched_params                    sched_params[2]      = { rdp_queue_cfg->sched_params,  rdp_queue_cfg->eir_sched_params};
    tm_shaping                        *shaping[2]           = {&rdp_queue_cfg->shaping     , &rdp_queue_cfg->eir_shaping     };
    int                                l4s                  = ((rdp_queue_cfg->aqm_type == TM_QUEUE_AQM_TYPE_L4S) && ((((queue_set_cfg >> 8) & 0xFF) + 1) == (queue_set_cfg & 0xFF)));
    tm_queue_config                    queue_config         = {};
    tm_queue_config                   *queue_cfg            = &queue_config;
#endif
    tm_output_info                     output_info[2];

    tm_input_info_mem_change           input_info_mem_change;

    tm_queue       scratchQueue;
    tm_sched       scratchNode;
    tm_input_info  scratchInpInfo[2];
    tm_queue      *queue                 =  &scratchQueue;
    tm_sched      *parent_node           =  &scratchNode;
    tm_input_info *input_info[2]         = {&scratchInpInfo[0], &scratchInpInfo[1]};

#ifdef ONU
    uint32_t       db_queueId            = TM_QUEUE_GET_DB_QUEUE_ID(parent_db_nodeId, queue_id, l4s);
#else
    uint32_t       db_queueId            = TM_QUEUE_GET_DB_QUEUE_ID(rdp_queue_key_ext,l4s);
#endif
    uint16_t       qm_start_idx          = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[QM_DS];
    uint16_t       queueIdx;
    uint16_t       queueIdxHw;
    uint16_t       parent_nodeIdx;
    uint16_t       parent_nodeId         = NO_DATA;
#ifndef ONU
    bcmos_bool     parent_node_id_update = BCMOS_FALSE;
#endif
    bcmos_bool     parent_type_change;
    uint16_t       objBitmap[2]          = {TM_OBJECT_QUEUE, TM_OBJECT_QUEUE | TM_OBJECT_EIR_OUTPUT};        /* Object characteristic bitmap for CIR and EIR outputs */
    uint8_t        outPort[2]            = {CIR_OUTPUT,EIR_OUTPUT};
    uint8_t        outConnect;
    int            packet_shaping        = tree->packet_shaping;
    int            inpIdxHw[2]           = {NO_DATA,NO_DATA};
    int            newInp4Seg            = 0;
    int            errorCode;
    int            i;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry    : Queue[par_db_nodeId:queue_id:l4s] = [ 0x%8x %3d %1d ] ==> db_queue_id = 0x%8x\n",
               parent_db_nodeId, queue_id, l4s, db_queueId); */

    /*********************************************************************************************/
    /* Create a queue entry                                                                      */
    /* It looks for an entry in queueList and assigns db_queueId field to the new queue entry.   */
    /* All other queue programmation/settings have still to be made.                             */
    /* If (queue==NULL): the new queue is an entry in queueList. *queue is assigned to the queue */
    /*                    location in queueList and that location is reserved.                   */
    /* If (queue!=NULL): the new queue is saved in the scratch structure pointed by *queue for   */
    /* later copy when all validations will have been made.                                      */
    /*********************************************************************************************/

    /* Reset input_info_mem_change to no backup (no status change) */
    memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));

    /******************************************/
    /* Make limited validation on parent node */
    /******************************************/
#ifdef ONU
    errorCode = tm_queue_getParentNodeIdx(parent_db_nodeId, schedulerList, &parent_nodeIdx, &outConnect);
#else
    errorCode = tm_queue_getParentNodeIdx(rdp_queue_key_ext, rdp_queue_cfg, schedulerList, &parent_nodeIdx, &outConnect);
#endif
    if (errorCode || (outConnect & EIR_OUTPUT))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_create_entry    : tm_queue_getParentNodeIdx [pnodeIdx:outConnect] = [ %5d 0x%2x] - errorCode = 0x%3x  -  ALARM\n",parent_nodeIdx,outConnect,TM_QUEUE_PARENT_ERROR);
        return TM_QUEUE_PARENT_ERROR;
    }

    errorCode = create_queue_data(queueList, db_queueId, qm_id, queue_set_cfg, state, &queueIdx, queue, local_qm_q_idx, int_object_list);
    if (errorCode)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_create_entry    : ALARM 1 - errorCode = 0x%3x\n",errorCode);
        return errorCode;
    }
    queueIdxHw = tm_queue_idx_to_hw_idx(queueList,queueIdx);

#ifdef DRV_TM_QUEUE_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry    : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - [qm_id:local_qm_q_idx] = [ %1d %4d ]\n",
               queueIdxHw,db_queueId,queue->queue_set_cfg,qm_id,*local_qm_q_idx);
#endif

    /***************************************************************************************/
    /* Program/adapt internal tree state according to the rdp_tm_queue queue configuration */
    /***************************************************************************************/

#ifdef DRV_TM_QUEUE_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry    : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - pNode[idx]                    = [ %5d ] - outConnect = 0x%1x\n",queueIdxHw,queue->db_queueId,queue->queue_set_cfg,parent_nodeIdx,outConnect);
#endif

    /* Reset output_info structure */
    _tm_tree_reset_output_info(tree,output_info,2);

    /* Make a local copy of parent node scheduler context */
    memcpy(parent_node,&schedulerList->schedulerNode[parent_nodeIdx],sizeof(tm_sched));

    /* Check parent node is configured */
    if ((state & TM_OBJECT_STATE_EXPLICIT_CREATION_BIT) && !(parent_node->state & TM_OBJECT_STATE_CONFIGURE_BIT))
        return TM_QUEUE_PARENT_ERROR;

    parent_nodeId = parent_node->nodeId;

    /* First sanity check on output connection priorities */
#ifdef ONU
    errorCode = tm_tree_sched_validate_connection(tree, parent_node, &parent_nodeIdx, sched_params, TM_OBJECT_QUEUE, outConnect, TM_OBJECT_STATE_UNKNOWN_LEVEL, &parent_type_change, &newInp4Seg, &input_info_mem_change, BCMOS_TRUE);
#else
    errorCode = tm_tree_sched_validate_connection(tree, rdp_queue_key, parent_node, &parent_nodeIdx, sched_params, TM_OBJECT_QUEUE, state, outConnect, TM_OBJECT_STATE_UNKNOWN_LEVEL, &parent_type_change, &newInp4Seg, &input_info_mem_change, BCMOS_TRUE);
#endif
    if (errorCode)
    {
        if (input_info_mem_change.nb_change)
            tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_create_entry    : tm_tree_sched_validate_connection - errorCode = 0x%3x  -  ALARM\n",errorCode);
        return errorCode;
    }

    /* Check if parent node has been moved in the scheduler node context memory */
    if (parent_nodeId != parent_node->nodeId)
    {
#ifndef ONU
        parent_node_id_update = BCMOS_TRUE;
#endif
        parent_nodeId         = parent_node->nodeId;
    }

    for (i = 0; i < 2; i++)
    {
        if (outConnect & outPort[i])
        {
            /* Adapt DWRR weights for the low latency queue in case of l4s */
            if (l4s)
            {
#if 0
                if (sched_params[i].weight > (TM_SCHED_PARAMS_WEIGHT_MAX >> 4))
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_create_entry    : L4S queue - too high weight for none-low latency queue (weight[i=%1d] = %d)  -  ALARM\n",i,sched_params[i].weight);
                    errorCode = TM_QUEUE_CONNECTION_ERROR;
                    break;
                }
                sched_params[i].weight <<= 4;
#else
                /* coverity[dead_error_line:SUPPRESS] <-- do not remove, suppresses coverity false positive */
                if ((sched_params[i].weight != TM_SCHED_PARAMS_WEIGHT_LOWEST_PRIO ) &&
                    (sched_params[i].weight != TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO))
                {
                    if (((uint32_t)sched_params[i].weight << 4) >= TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO)
                    {
                        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry    : L4S queue - too high weight for none-low latency queue (weight[i=%1d] = [ %5d %5d ])  -  ALARM\n",i,sched_params[i].weight,(TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO-1));
                        sched_params[i].weight = TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO - 1;
                    }
                    else
                        sched_params[i].weight <<= 4;
                }
#endif
            }

            /* Make the CIR/EIR output connection */
            objBitmap[i] |= (shaping[i]->enable ? TM_OBJECT_RATE_LIMIT : 0);

            if      ((errorCode = _tm_tree_sched_get_input_idx(tree, parent_node, parent_nodeIdx, &inpIdxHw[i], &output_info[i], &sched_params[i], outPort[i])) != TM_SCHED_NO_ERROR)
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_create_entry    : _tm_tree_sched_get_input_idx            Output Port CIR/EIR[%1d] errorCode = 0x%3x - ALARM\n",i,errorCode);
            else if ((errorCode = tm_tree_sched_create_input_connection(tree, parent_node, parent_nodeIdx, &inpIdxHw[i], TM_OBJECT_QUEUE, &output_info[i], &newInp4Seg, &input_info_mem_change)) != TM_SCHED_NO_ERROR)
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_create_entry    : tm_tree_sched_create_input_connection  Output Port CIR/EIR[%1d] errorCode = 0x%3x - ALARM\n",i,errorCode);
        }

        if (errorCode)
            break;
    }

    /* In case of regular scheduler, validate the type b[5:4] bits based on the effective the inp_info_ptr[1] value */
    _tm_tree_sched_validate_type(parent_node);

    if (input_info_mem_change.nb_change)
        tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

    /*******************************************/
    /* Program potential new InputInfo Entries */
    /*******************************************/
    if (!errorCode)
    {
        errorCode  = _tm_tree_inputinfo_create_entry(tree, input_info[0], &output_info[0], state, objBitmap[0], queueIdxHw);
        errorCode |= _tm_tree_inputinfo_create_entry(tree, input_info[1], &output_info[1], state, objBitmap[1], queueIdxHw);
    }

    /* All validation is done - If (errorCode), return (Internal structure state is restored in the calling function). */
    if (errorCode)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_create_entry    : errorCode = 0x%3x\n",errorCode);
        return errorCode;
    }

#ifdef DRV_TM_QUEUE_DBG
    {
        tm_sched *pnode = parent_node;
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry    : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - pNode[idx:dnId:type:ifP[0:1]] = [ %5d 0x%6x 0x%2x : %5d %5d ]\n",
                queueIdxHw,queue->db_queueId,queue->queue_set_cfg,parent_nodeIdx,pnode->db_nodeId,pnode->type,pnode->inp_info_ptr[0],pnode->inp_info_ptr[1]);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry    : outConnect = 0x%1x - InpInfP[cir:eir] = [ %5d : %5d ]\n",outConnect,output_info[0].inp_info_ptr,output_info[1].inp_info_ptr);
    }
#endif

    /***************************/
    /* Program new queue entry */
    /***************************/
    queue->next_nodeIdx = parent_nodeIdx;
    queue->next_nodeId  = parent_nodeId;
    queue->config       = (1<<TM_QUEUE_CONFIG_PD_FIFO_RESET_BIT);

    /* CIR Configure Connection    */
    queue->out_cfg.inp_info_ptr = output_info[0].inp_info_ptr;
    queue->out_cfg.next_inp_idx = inpIdxHw[0];

    /* CIR Configure Rate Limiting */
    output_info[0].input_rate = convertTmShapingToRlCfg(shaping[0], &queue->out_cfg.rl_cfg, TM_RL_UPDATE_PER_SECOND, data_path_get_max_aggr_size_by_vport_id(tree->vport_id), outConnect & CIR_OUTPUT, packet_shaping);
    queue->peak_rate = MIN(output_info[0].input_rate,output_info[0].output_rate[RATE_PEAK]);
    *peak_rate = queue->peak_rate;

#ifndef ONU
    if (rdp_queue_cfg->bac_profile_id == BCMOLT_RDP_TM_QUEUE_BAC_PROFILE_ID_DEFAULT_ENABLE_PROFILE)
    {
        bcmos_bool is_wred = (rdp_queue_cfg->aqm_type == TM_QUEUE_AQM_TYPE_WRED) ? BCMOS_TRUE : BCMOS_FALSE;
        queue_cfg->wred_profile_index = drv_qm_get_wred_profile_idx(queue->peak_rate, is_wred);
    }
    else
    {
        queue_cfg->wred_profile_index = rdp_queue_cfg->bac_profile_id;
    }
    queue_cfg->rdp_aqm_type = rdp_queue_cfg->aqm_type;
#endif
    queue->wred_aqm_cfg = tm_queue_get_wred_aqm_cfg(queue_cfg, l4s);
    queue->res_profile_index = queue_cfg->res_profile_index;
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry    : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - wred_aqm_cfg =      -> 0x%2x - SET AQM & WRED\n",
        queueIdx, queue->db_queueId, queue->queue_set_cfg, queue->wred_aqm_cfg); */

    /* Mark reserved corresponding queue memory and update free segment pointers */
    update_occupancy(occupancy_state, queueIdx - qm_start_idx, 1, 1, int_object_list, object_type);
    update_free_segment_pointers(occupancy_state, free_segment_ptr, NULL, queue_segment_size, NB_QUEUE_SEG_TYPE, largest_free_segment);

    /* Now that all validation and preparation work has been made, */
    /*    - Save internal data structure                   (set)   */
    /*    - Log Write command to HW for atomic application (log)   */
    _tm_tree_queue_set_and_log_entry    (tree, queueIdx                   , queue           , TM_OBJECT_INIT  );        /* Save queue data entry                   to internal data structures and log for later HW memory copy */
    _tm_tree_sched_set_and_log_entry    (tree, parent_nodeIdx             , parent_node     , TM_OBJECT_MODIFY);        /* Save the parent  scheduler node context to internal data structures and log for later HW memory copy */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[0].inp_info_ptr, input_info[0], 1, TM_OBJECT_INIT  );        /* Save CIR related InputInfo if connected to internal data structures and log for later HW memory copy */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[1].inp_info_ptr, input_info[1], 1, TM_OBJECT_INIT  );        /* Save EIR related InputInfo if connected to internal data structures and log for later HW memory copy */

#ifdef DRV_TM_TREE_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry----: Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - pNode[idx:dnId:type:ifP[0:1]] = [ %5d 0x%6x 0x%2x : %5d %5d ] - [cfg       ] = [ 0x%2x                       ]\n",
             queueIdxHw,queue->db_queueId,queue->queue_set_cfg,
             queue->next_nodeIdx,(parent_nodeId!=NO_DATA)?parent_node->db_nodeId:NO_DATA,(parent_nodeId!=NO_DATA)?parent_node->type:0xFF,(parent_nodeId!=NO_DATA)?parent_node->inp_info_ptr[0]:NO_DATA,(parent_nodeId!=NO_DATA)?parent_node->inp_info_ptr[1]:NO_DATA,queue->config);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_create_entry----: Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - [c  ][ifP:nIdx:RLen:max:inc]  = [ %5d %5d : 0x%2x %5d %5d ] - rate[peak] = %9d\n",
             queueIdxHw,queue->db_queueId,queue->queue_set_cfg,
             queue->out_cfg.inp_info_ptr,queue->out_cfg.next_inp_idx,queue->out_cfg.rl_cfg.enable_exp,queue->out_cfg.rl_cfg.max,queue->out_cfg.rl_cfg.delta_inc,queue->peak_rate);
#endif

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[0]);
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[1]);

#ifndef ONU
        /* Update database if parent node has been moved in the scheduler context memory */
        if (parent_node_id_update)
        {
            db_rec_rdp_tm_sched *db_sched = db_open_write_rdp_tm_sched(rdp_queue_key->port_type,
                                                                       rdp_queue_key->port_index,
                                                                       (bcmolt_rdp_tm_sched_node_id)   ((parent_node->db_nodeId >> DB_SCHEDULER_NODE_ID_OFFSET   ) & DB_SCHEDULER_NODE_ID_MASK   ),
                                                                       (bcmolt_rdp_tm_sched_subnode_id)((parent_node->db_nodeId >> DB_SCHEDULER_SUBNODE_ID_OFFSET) & DB_SCHEDULER_SUBNODE_ID_MASK));
            BCMOLT_FIELD_SET(&db_sched->cfg, rdp_tm_sched_cfg_data, hw_node_id, parent_node->nodeId);
            db_commit_rdp_tm_sched(db_sched);
        }
#endif
    }

#if 0
    /* Print current tree */
    /*tm_tree_print_tree(NULL, tree);*/
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return TM_QUEUE_NO_ERROR;
}

#ifdef ONU
int tm_tree_queue_modify_shaping(tm_tree *tree, tm_queue_config *queue_cfg, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx, tm_queue *queue_ptr)
#else
int tm_tree_queue_modify_shaping(tm_tree *tree, const bcmolt_rdp_tm_queue_key_ext *rdp_queue_key_ext, bcmolt_rdp_tm_queue_cfg_data *rdp_queue_cfg, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx, tm_queue *queue_ptr)
#endif
{
    /************************************************************************/
    /* Queue output connections can not be modified                         */
    /* Only allowed modifications:                                          */
    /*    - <c/eir_cfg.rl_cfg>          : CIR/EIR output rate limit config  */
    /*    - <input_info.dwrr_delta_inc> : DWRR0/1 weight                    */
    /************************************************************************/
#ifndef ONU
    const bcmolt_rdp_tm_queue_key     *rdp_queue_key        = rdp_queue_key_ext->key;
#endif
    tm_sched_list                     *schedulerList        = &tree->schedulerList;
    tm_queue_list                     *queueList            = &tree->queueList;
    tm_input_info_list                *inputInfoList        = &tree->inputInfoList;
    tm_object_list                    *int_object_list      = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
#ifdef ONU
    uint8_t                            queue_id             = queue_cfg->queue_id;
    uint32_t                           parent_db_nodeId     = queue_cfg->parent_db_node_id;
    tm_sched_params                   *sched_params         = queue_cfg->sched_params;
    tm_shaping                        *shaping[2]           = { &queue_cfg->shaping[0]     , &queue_cfg->shaping[1]          };
    int                                l4s                  = 0;
#else
    tm_sched_params                    sched_params[2]      = { rdp_queue_cfg->sched_params,  rdp_queue_cfg->eir_sched_params};
    tm_shaping                        *shaping[2]           = {&rdp_queue_cfg->shaping     , &rdp_queue_cfg->eir_shaping     };
    int                                l4s                  = ((rdp_queue_cfg->aqm_type == TM_QUEUE_AQM_TYPE_L4S) && ((((queue_set_cfg >> 8) & 0xFF) + 1) == (queue_set_cfg & 0xFF)));
    tm_queue_config                    queue_config         = {};
    tm_queue_config                   *queue_cfg            = &queue_config;
#endif
    tm_priority                       *priority[2]          = {&sched_params[0].priority   , &sched_params[1].priority       };
    tm_output_info                     output_info[2];

    tm_input_info_mem_change           input_info_mem_change;

    tm_queue       scratchQueue;
    tm_sched       scratchNode;
    tm_input_info  scratchInpInfo[2];
    tm_queue      *queue                 =  &scratchQueue;
    tm_sched      *parent_node           =  &scratchNode;
    tm_input_info *input_info[2]         = {&scratchInpInfo[0], &scratchInpInfo[1]};

#ifdef ONU
    uint32_t       db_queueId            = TM_QUEUE_GET_DB_QUEUE_ID(parent_db_nodeId, queue_id, l4s);
#else
    uint32_t       db_queueId            = TM_QUEUE_GET_DB_QUEUE_ID(rdp_queue_key_ext,l4s);
#endif
    uint16_t       qm_start_idx          = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[QM_DS];
    uint16_t       rel_idx               = (queue_set_cfg >> 8) & 0xFF;
    uint16_t       queueIdx;
    uint16_t       queueIdxHw;
    uint16_t       parent_nodeIdx;
    uint16_t       parent_nodeId         = NO_DATA;
#ifndef ONU
    bcmos_bool     parent_node_id_update = BCMOS_FALSE;
#endif
    bcmos_bool     parent_type_change;
    uint8_t        outPort[2]            = {CIR_OUTPUT,EIR_OUTPUT};
    uint8_t        outConnect;
    uint32_t       rl_enable_set         = 0;
    uint32_t       rl_enable_clear       = 0;
    int            packet_shaping        = tree->packet_shaping;
    int            inpIdxHw;
    int            newInp4Seg            = 0;
    int            errorCode;
    int            i;

    /* Reset input_info_mem_change to no backup (no status change) */
    memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));

    /******************************************/
    /* Make limited validation on parent node */
    /******************************************/
#ifdef ONU
    errorCode = tm_queue_getParentNodeIdx(parent_db_nodeId, schedulerList, &parent_nodeIdx, &outConnect);
#else
    errorCode = tm_queue_getParentNodeIdx(rdp_queue_key_ext, rdp_queue_cfg, schedulerList, &parent_nodeIdx, &outConnect);
#endif
    if (errorCode || (outConnect & EIR_OUTPUT))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_modify_shaping  : tm_queue_getParentNodeIdx [pnodeIdx:outConnect] = [ %5d 0x%2x] - errorCode = 0x%3x  -  ALARM\n",parent_nodeIdx,outConnect,TM_QUEUE_PARENT_ERROR);
        return TM_QUEUE_PARENT_ERROR;
    }

    queueIdx = qm_start_idx + local_qm_q_idx + rel_idx;

    /* Sanity check - Verify that queue exists and is coherent with internal database */
    if (queueIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_modify_shaping  : Request [idx:dqId] = [ ---- : 0x%6x ]  -  Queue does not exist!  -  ALARM\n",db_queueId);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }
    queueIdxHw = tm_queue_idx_to_hw_idx(queueList,queueIdx);

    /* Copy queue structure to scratch */
    memcpy(queue,&queueList->queueData[queueIdx],sizeof(tm_queue));

    if (queue->db_queueId != db_queueId)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_modify_shaping  : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - dqId <> 0x%6x different from expected!  -  ALARM\n", queueIdxHw, queue->db_queueId, queue->queue_set_cfg, db_queueId);
        return TM_QUEUE_ID_ASSIGNED_ERROR;
    }

    assert(parent_nodeIdx == queue->next_nodeIdx);

    /* Reset output_info structure and initialization with configured data */
    _tm_tree_reset_output_info(tree,output_info,2);
    output_info[0].inp_info_ptr = queue->out_cfg.inp_info_ptr; /* CIR connection can not change */

    /* Copy inputInfo to scratch */
    if (output_info[0].inp_info_ptr != NO_DATA)
        memcpy(input_info[0], &inputInfoList->inputInfo[output_info[0].inp_info_ptr], sizeof(tm_input_info));
    if (output_info[1].inp_info_ptr != NO_DATA)
        memcpy(input_info[1], &inputInfoList->inputInfo[output_info[1].inp_info_ptr], sizeof(tm_input_info));

    /* Make a local copy of parent node scheduler context */
    memcpy(parent_node,&schedulerList->schedulerNode[parent_nodeIdx],sizeof(tm_sched));

    parent_nodeId = parent_node->nodeId;

    /* First sanity check on output connection priorities */
#ifdef ONU
    errorCode = tm_tree_sched_validate_connection(tree, parent_node, &parent_nodeIdx, sched_params, TM_OBJECT_QUEUE, outConnect, TM_OBJECT_STATE_UNKNOWN_LEVEL, &parent_type_change, &newInp4Seg, &input_info_mem_change, BCMOS_FALSE);
#else
    errorCode = tm_tree_sched_validate_connection(tree, rdp_queue_key, parent_node, &parent_nodeIdx, sched_params, TM_OBJECT_QUEUE, queue->state, outConnect, TM_OBJECT_STATE_UNKNOWN_LEVEL, &parent_type_change, &newInp4Seg, &input_info_mem_change, BCMOS_FALSE);
#endif
    if (errorCode)
    {
        if (input_info_mem_change.nb_change)
            tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_modify_shaping  : tm_tree_sched_validate_connection - errorCode = 0x%3x  -  ALARM\n",errorCode);
        return errorCode;
    }

    /* Check if parent node has been moved in the scheduler node context memory */
    if (parent_nodeId != parent_node->nodeId)
    {
#ifndef ONU
        parent_node_id_update = BCMOS_TRUE;
#endif
        parent_nodeId         = parent_node->nodeId;
    }

    for (i = 0; i < 2; i++)
    {
        if (outConnect & outPort[i])
        {
            /* Adapt DWRR weights for the low latency queue in case of l4s */
            if (l4s)
            {
#if 0
                if (sched_params[i].weight > (TM_SCHED_PARAMS_WEIGHT_MAX >> 4))
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_modify_shaping  : L4S queue - too high weight for none-low latency queue (weight[i=%1d] = %d)  -  ALARM\n",i,sched_params[i].weight);
                    errorCode = TM_QUEUE_CONNECTION_ERROR;
                    break;
                }
                sched_params[i].weight <<= 4;
#else
                if ((sched_params[i].weight != TM_SCHED_PARAMS_WEIGHT_LOWEST_PRIO ) &&
                    (sched_params[i].weight != TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO))
                {
                    if (((uint32_t)sched_params[i].weight << 4) >= TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO)
                    {
                        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_modify_shaping  : L4S queue - too high weight for none-low latency queue (weight[i=%1d] = [ %5d %5d ])  -  ALARM\n",i,sched_params[i].weight,(TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO-1));
                        sched_params[i].weight = TM_SCHED_PARAMS_WEIGHT_HIGHEST_PRIO - 1;
                    }
                    else
                        sched_params[i].weight <<= 4;
                }
#endif
            }

            inpIdxHw = queue->out_cfg.next_inp_idx;
            if ((*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) || (*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR1))
            {
                output_info[i].idx          = (*priority[i] == RDP_TM_SCHED_PRIORITY_DWRR0) ? 0 : 1;
                output_info[i].input_weight = (int32_t)(sched_params[i].weight);

                if (inpIdxHw == NO_DATA)
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_modify_shaping  :pNode [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] - infP[0:1]:out[infP:idx] = [ %5d %5d ] [ %5d %4d ] - ALARM can't get inpIdxHw",
                               parent_nodeIdx,parent_node->db_nodeId,parent_node->type,parent_node->nodeId,parent_node->inp_info_ptr[0],parent_node->inp_info_ptr[1],output_info[i].inp_info_ptr,inpIdxHw);
                    return TM_SCHED_CONNECTION_ERROR;
                }
            }
            tm_sched_get_rate(parent_node, inpIdxHw, output_info[i].output_rate);
        }

        if (errorCode)
        {
            /* coverity[dead_error_line:SUPPRESS] <-- do not remove, suppresses coverity false positive */
            break;
        }
    }

    if (errorCode)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_modify_shaping  : errorCode = 0x%3x\n",errorCode);
        return errorCode;
    }

#ifdef DRV_TM_QUEUE_DBG
    {
        tm_sched *pnode = parent_node;
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_modify_shaping  : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - pNode[idx:dnId:type:ifP[0:1]] = [ %5d 0x%6x 0x%2x : %5d %5d ]\n",
                queueIdxHw,queue->db_queueId,queue->queue_set_cfg,parent_nodeIdx,pnode->db_nodeId,pnode->type,pnode->inp_info_ptr[0],pnode->inp_info_ptr[1]);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_modify_shaping  : outConnect = 0x%1x - InpInfP[cir:eir] = [ %5d : %5d ]\n",outConnect,output_info[0].inp_info_ptr,output_info[1].inp_info_ptr);
    }
#endif

    /* Validate potential shaping config modification */
    if (queue->state & TM_OBJECT_STATE_ACTIVE_BIT)
    {
        validate_rl_cfg_change(shaping[0], &queue->out_cfg, outConnect & CIR_OUTPUT, &rl_enable_set, &rl_enable_clear);
#ifdef DRV_TM_QUEUE_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_modify_shaping  : Queue[idx:dqId:Qset]         = [ %5d : 0x%6x : 0x%4x ] - RL mods: outConnect = 0x%2x - rl_enable_set = 0x%8x rl_enable_clear = 0x%8x\n",
                   queueIdxHw, queue->db_queueId, queue->queue_set_cfg, outConnect, rl_enable_set, rl_enable_clear);
#endif
        if (rl_enable_clear)
        {
            /* Artificially increase the RL increment and wait long enough to guarantee a RL update before making the effective shaping modification */
            _tm_tree_queue_set_and_log_entry(tree, queueIdx, queue, TM_OBJECT_MODIFY);
            _tm_tree_wait_log_entry(tree, 150);                                                         /* Cmd to wait for 150us */
        }
    }

    /***************************/
    /* Program new queue entry */
    /***************************/
    queue->next_nodeIdx = parent_nodeIdx;
    queue->next_nodeId  = parent_nodeId;

    /* CIR Configure Connection    */
    inpIdxHw = queue->out_cfg.next_inp_idx;

    /* CIR Configure Rate Limiting */
    output_info[0].input_rate = convertTmShapingToRlCfg(shaping[0], &queue->out_cfg.rl_cfg, TM_RL_UPDATE_PER_SECOND, data_path_get_max_aggr_size_by_vport_id(tree->vport_id), outConnect & CIR_OUTPUT, packet_shaping);
    queue->peak_rate = MIN(output_info[0].input_rate,output_info[0].output_rate[RATE_PEAK]);

#ifndef ONU
    if (rdp_queue_cfg->bac_profile_id == BCMOLT_RDP_TM_QUEUE_BAC_PROFILE_ID_DEFAULT_ENABLE_PROFILE)
    {
        bcmos_bool is_wred = (rdp_queue_cfg->aqm_type == TM_QUEUE_AQM_TYPE_WRED) ? BCMOS_TRUE : BCMOS_FALSE;
        queue_cfg->wred_profile_index = drv_qm_get_wred_profile_idx(queue->peak_rate, is_wred);
    }
    else
    {
        queue_cfg->wred_profile_index = rdp_queue_cfg->bac_profile_id;
    }
    queue_cfg->rdp_aqm_type = rdp_queue_cfg->aqm_type;
#endif
    queue->wred_aqm_cfg = (queue->wred_aqm_cfg & 0xF0) | (tm_queue_get_wred_aqm_cfg(queue_cfg, l4s) & 0x0F);
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_modify_shaping  : Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - wred_aqm_cfg =      -> 0x%2x - SET AQM & WRED\n",
        queueIdx, queue->db_queueId, queue->queue_set_cfg, queue->wred_aqm_cfg); */

    *queue_ptr = *queue;

    /* Make potential adaptation of parent node */
    parent_node->input_rl_enable |=  rl_enable_set;
    parent_node->input_rl_enable &= ~rl_enable_clear;

    /* Save internal data structure */
    _tm_tree_queue_set_and_log_entry    (tree, queueIdx                   , queue           , TM_OBJECT_MODIFY);        /* Save queue data entry                   to internal data structures and log for later HW memory copy */
    _tm_tree_sched_set_and_log_entry    (tree, parent_nodeIdx             , parent_node     , TM_OBJECT_MODIFY);        /* Save the parent  scheduler node context to internal data structures and log for later HW memory copy */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[0].inp_info_ptr, input_info[0], 1, TM_OBJECT_MODIFY);        /* Save CIR related InputInfo if connected to internal data structures and log for later HW memory copy */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info[1].inp_info_ptr, input_info[1], 1, TM_OBJECT_MODIFY);        /* Save EIR related InputInfo if connected to internal data structures and log for later HW memory copy */

#ifdef DRV_TM_TREE_DBG
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_modify_shaping--: Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - pNode[idx:dnId:type:ifP[0:1]] = [ %5d 0x%6x 0x%2x : %5d %5d ] - [cfg       ] = [ 0x%2x                       ]\n",
             queueIdxHw,queue->db_queueId,queue->queue_set_cfg,
             queue->next_nodeIdx,(parent_nodeId!=NO_DATA)?parent_node->db_nodeId:NO_DATA,(parent_nodeId!=NO_DATA)?parent_node->type:0xFF,(parent_nodeId!=NO_DATA)?parent_node->inp_info_ptr[0]:NO_DATA,(parent_nodeId!=NO_DATA)?parent_node->inp_info_ptr[1]:NO_DATA,queue->config);
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_modify_shaping--: Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - [c  ][ifP:nIdx:RLen:max:inc]  = [ %5d %5d : 0x%2x %5d %5d ] - rate[peak] = %9d\n",
             queueIdxHw,queue->db_queueId,queue->queue_set_cfg,
             queue->out_cfg.inp_info_ptr,queue->out_cfg.next_inp_idx,queue->out_cfg.rl_cfg.enable_exp,queue->out_cfg.rl_cfg.max,queue->out_cfg.rl_cfg.delta_inc,queue->peak_rate);
#endif

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[0]);
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info[1]);
    }

#if 0
    /* Print current tree */
    /*tm_tree_print_tree(NULL, tree);*/
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return TM_QUEUE_NO_ERROR;
}

int tm_tree_queue_move_entry(tm_tree *tree, int qm_id, uint16_t *queue_set_cfg, uint16_t *local_qm_q_idx)
{
    /************************************************************************/
    /* Move a queue within queueData memory and adapt associated input info */
    /* <queue_set_cfg> and <local_qm_q_idx> are 2 positions vector.         */
    /* Index [0]: Info about the source location of the queue               */
    /* Index [1]: Info about the destination location of the queue          */
    /************************************************************************/
    tm_object_list     *int_object_list      = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_input_info_list *inputInfoList        = &tree->inputInfoList;
    tm_queue_list      *queueList            = &tree->queueList;
    tm_occupancy_state *occupancy_state      = &queueList->occupancy_state[qm_id];
    uint16_t           *free_segment_ptr     = &queueList->free_segment_ptr[qm_id][0];
    uint16_t           *largest_free_segment = &queueList->largest_free_segment[qm_id][0];
    int                 object_type          = (qm_id == QM_DS) ? TM_INTERNAL_OBJECT_QM0_QUEUE_MEM_STATUS : TM_INTERNAL_OBJECT_QM1_QUEUE_MEM_STATUS;
    uint16_t            qm_start_idx         = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[QM_DS];

    tm_queue            queue[2];
    tm_input_info       input_info;
    uint16_t            queue_idx[2];
    uint16_t            input_info_idx;

    queue_idx[0] = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx[0], qm_id) + (queue_set_cfg[0] >> 8);
    queue_idx[1] = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx[1], qm_id) + (queue_set_cfg[1] >> 8);

    if ((queue_idx[0] != queue_idx[1]) || (queue_set_cfg[0] != queue_set_cfg[1]))
    {
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_move_entry      : Queue[dqId: idx->idx] = [ 0x%5x : %4d -> %4d ]  -  queue_set_cfg = 0x%4x -> 0x%4x\n",queueList->queueData[queue_idx[0]].db_queueId,queue_idx[0],queue_idx[1],queue_set_cfg[0],queue_set_cfg[1]); */

        /* Copy queue structure to local structures */
        memset(&queue[0],0,sizeof(tm_queue));
        queue[0].db_queueId   = NO_DATA;
        queue[0].next_nodeIdx = NO_DATA;
        queue[0].next_nodeId  = NO_DATA;
        memcpy(&queue[1],&queueList->queueData[queue_idx[0]],sizeof(tm_queue));
        queue[1].queue_set_cfg = queue_set_cfg[1];

        /* Update occupancy vector and associated free segment pointers */
        if ((queue_idx[0] != queue_idx[1]) || 1)
        {
        update_occupancy(occupancy_state, queue_idx[0] - qm_start_idx, 1, 0, int_object_list, object_type);
        update_occupancy(occupancy_state, queue_idx[1] - qm_start_idx, 1, 1, int_object_list, object_type);
        update_free_segment_pointers(occupancy_state, free_segment_ptr, NULL, queue_segment_size, NB_QUEUE_SEG_TYPE, largest_free_segment);

        _tm_tree_queue_set_and_log_entry(tree, queue_idx[0], &queue[0], TM_OBJECT_INIT);     /* Save queue data entry to internal data structures and log for later HW memory copy */
        }
        _tm_tree_queue_set_and_log_entry(tree, queue_idx[1], &queue[1], TM_OBJECT_INIT);     /* Save queue data entry to internal data structures and log for later HW memory copy */

        if (queue_idx[0] != queue_idx[1])
        {
            /* Copy queue structure to local structures */
            input_info_idx = queue[1].out_cfg.inp_info_ptr;      /* Pointer to Input info entry to modify */
            memcpy(&input_info,&inputInfoList->inputInfo[input_info_idx],sizeof(tm_input_info));
            input_info.object_idx = tm_queue_idx_to_hw_idx(queueList,queue_idx[1]);

            _tm_tree_inputinfo_set_and_log_entry(tree, input_info_idx, &input_info, 1, TM_OBJECT_INIT); /* Modify InputInfo associated to the queue to internal data structures and log for later HW memory copy */
        }

#ifdef DRV_TM_TREE_DBG
        {
            tm_sched_list *schedulerList = &tree->schedulerList;
            tm_sched      *parent_node   = (queue[1].next_nodeIdx != NO_DATA) ? &schedulerList->schedulerNode[queue[1].next_nodeIdx] : NULL;
            BCM_LOG_TM(DEV_LOG_LEVEL_DEBUG, tree->log_id, "tm_tree_queue_move_entry  ----: Queue[idx:dqId:Qset][%5d] => [ %5d : 0x%6x : 0x%4x ]         -  pNode[idx:dnId:type:infP0:1] = [ %5d : 0x%6x : 0x%2x : %5d : %5d ]\n",
                       queue_idx[0],queue_idx[1],queue[1].db_queueId,queue[1].queue_set_cfg,
                       queue[1].next_nodeIdx,parent_node?parent_node->db_nodeId:NO_DATA,parent_node?parent_node->type:0xFF,parent_node?parent_node->inp_info_ptr[0]:NO_DATA,parent_node?parent_node->inp_info_ptr[1]:NO_DATA);
            BCM_LOG_TM(DEV_LOG_LEVEL_DEBUG, tree->log_id, "tm_tree_queue_move_entry  ----:  [c]  [nIdx:infP:RLen:max:inc] = [ %5d %5d : 0x%2x %5d %5d ]                                  - [cfg]                = [ 0x%2x ]\n",
                       queue[1].out_cfg.next_inp_idx,queue[1].out_cfg.inp_info_ptr,queue[1].out_cfg.rl_cfg.enable_exp,queue[1].out_cfg.rl_cfg.max,queue[1].out_cfg.rl_cfg.delta_inc,
                       queue[1].config);
        }
#endif
    }

    return TM_QUEUE_NO_ERROR;
}

static void _tm_tree_queue_set_and_log_entry(tm_tree *tree, uint16_t queueIdx, tm_queue *queue, int action)
{
    tm_queue_list      *queueList       = &tree->queueList;
    tm_object_list     *int_object_list = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_object_list     *hw_object_list  = tm_util_object_list_get(tree, OBJECT_LIST_HARDWARE);
    tm_queue           *dst_queue;
    uint8_t             implicit_obj;

    if (queueIdx != NO_DATA)
    {
        dst_queue = &queueList->queueData[queueIdx];      /* Location in the internal data structure where to save the queue */

        if ((action == TM_OBJECT_RESET) || (queue == NULL))
            implicit_obj = (dst_queue->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ? TM_INTERNAL_OBJECT_IMPLICIT : 0;
        else
            implicit_obj = (queue->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ? TM_INTERNAL_OBJECT_IMPLICIT : 0;

        if (action != TM_OBJECT_MODIFY_HW)
        {
            /* Log original internal queue entry */
            tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_QUEUEDATA, action, queueIdx, dst_queue);

            /* Save  QueueData entry to internal data structure */
            saveQueueData(queueList, queueIdx, queue);
        }
        else
            action = TM_OBJECT_MODIFY;

        /* Log write HW object command */
        if (!implicit_obj)
            action = tm_util_get_hw_action(dst_queue->state, action);

        if (action != TM_OBJECT_NOP)
            tm_util_object_list_add_entry(hw_object_list , (implicit_obj | TM_INTERNAL_OBJECT_QUEUEDATA), action, queueIdx, dst_queue);
    }
}

int tm_tree_queue_get_parent_db_nodeId(tm_tree *tree, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx, uint32_t *db_nodeId)
{
    tm_queue_list *queueList    = &tree->queueList;
    tm_queue      *queue;
    uint16_t       qm_start_idx = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[0];
    uint16_t       rel_idx      = (queue_set_cfg >> 8) & 0xFF;
    uint16_t       queueIdx;

    /* Evaluate the queue index in the local GSU queue list */
    queueIdx = local_qm_q_idx + rel_idx;
    if (queueIdx >= queueList->nbQueueInt[qm_id])
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_get_parent_sched_id_ext    : queue[qm:qSetCfg:qmQidx]  [ %1d 0x%4x %5d ] - [Qidx:nbQueueInt] = [ %5d %5d ] - Queue index out of the reserved memory space - ALARM\n", qm_id, queue_set_cfg, local_qm_q_idx, queueIdx, queueList->nbQueueInt[qm_id]);
        return TM_QUEUE_OUT_OF_MEMORY_ERROR;
    }
    queueIdx += qm_start_idx;
    queue     = &queueList->queueData[queueIdx];

    /* Sanity check - Verify that queue exists */
    if (queue->db_queueId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_get_parent_sched_id_ext    : queue[qm:qSetCfg:qmQidx]  [ %1d 0x%4x %5d ] - [Qidx:nbQueueInt] = [ %5d %5d ] - Queue does not exist! - ALARM\n", qm_id, queue_set_cfg, local_qm_q_idx, queueIdx, queueList->nbQueueInt[qm_id]);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }

    *db_nodeId = TM_QUEUE_GET_PARENT_DB_NODE_ID(queue->db_queueId);
    return TM_QUEUE_NO_ERROR;
}

#ifdef ONU
int tm_tree_queue_remove_entry(tm_tree *tree, uint32_t parent_db_nodeId, uint8_t queue_id, uint8_t *state, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx)
#else
int tm_tree_queue_remove_entry(tm_tree *tree, const bcmolt_rdp_tm_queue_key_ext *rdp_queue_key_ext, const bcmolt_rdp_tm_queue_cfg_data *rdp_queue_cfg, uint8_t *state, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx)
#endif
{
    tm_sched_list                     *schedulerList        = &tree->schedulerList;
    tm_object_list                    *int_object_list      = tm_util_object_list_get(tree, OBJECT_LIST_INTERNAL);
    tm_queue_list                     *queueList            = &tree->queueList;
    tm_occupancy_state                *occupancy_state      = &queueList->occupancy_state[qm_id];
    uint16_t                          *free_segment_ptr     = &queueList->free_segment_ptr[qm_id][0];
    uint16_t                          *largest_free_segment = &queueList->largest_free_segment[qm_id][0];
    int                                object_type          = (qm_id == QM_DS) ? TM_INTERNAL_OBJECT_QM0_QUEUE_MEM_STATUS : TM_INTERNAL_OBJECT_QM1_QUEUE_MEM_STATUS;
#ifdef ONU
    int                                l4s                  = 0;
#else
    int                                l4s                  = ((rdp_queue_cfg->aqm_type == TM_QUEUE_AQM_TYPE_L4S) && ((((queue_set_cfg >> 8) & 0xFF) + 1) == (queue_set_cfg & 0xFF)));
#endif
    tm_output_info                     output_info;

    tm_input_info_mem_change           input_info_mem_change;

    tm_queue       scratchQueue;
    tm_sched       scratchNode;
    tm_input_info  scratchInpInfo;
    tm_queue      *queue           = &scratchQueue;
    tm_sched      *parent_node     = &scratchNode;
    tm_input_info *input_info      = &scratchInpInfo;

#ifdef ONU
    uint32_t       db_queueId      = TM_QUEUE_GET_DB_QUEUE_ID(parent_db_nodeId, queue_id, l4s);
#else
    uint32_t       db_queueId      = TM_QUEUE_GET_DB_QUEUE_ID(rdp_queue_key_ext,l4s);
#endif
    uint16_t       qm_start_idx    = (qm_id == QM_DS) ? 0 : queueList->nbQueueInt[QM_DS];
    uint16_t       rel_idx         = (queue_set_cfg >> 8) & 0xFF;
    uint16_t       queueIdx;
    uint16_t       queueIdxHw;
    uint16_t       parent_nodeIdx;
    int            inpIdxHw        = NO_DATA;
    int            newInp4Seg      = 0;
    int            errorCode       = TM_QUEUE_NO_ERROR;

    /**********************************************************************************************/
    /* Remove a queue entry                                                                       */
    /* It looks for the entry in queueList and return index(queueIdx) in the list if entry found. */
    /**********************************************************************************************/

    /* Reset input_info_mem_change to no backup (no status change) */
    memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));
    *state = 0;

    /* Evaluate the queue index in the local GSU queue list */
    queueIdx = qm_start_idx + local_qm_q_idx + rel_idx;

    /* Sanity check - Verify that queue exists and is coherent with internal database */
    if (queueIdx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_remove_entry    : Request [idx:dqId] = [ ---- : 0x%6x ]  -  Queue does not exist!  -  ALARM\n",db_queueId);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }
    queueIdxHw = tm_queue_idx_to_hw_idx(queueList,queueIdx);

    if (queueList->queueData[queueIdx].db_queueId != db_queueId)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_remove_entry    : Request [idx:qId] = [ %4d : 0x%6x ]  -  dqId <> 0x%6x different from expected!  -  ALARM\n",queueIdxHw,queueList->queueData[queueIdx].db_queueId,db_queueId);
        return TM_QUEUE_ID_ASSIGNED_ERROR;
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_remove_entry    : Queue[dqId: idx->idx] = [ 0x%6x : %4d -> ---- ]  -  queue_set_cfg = 0x%4x -> 0x--\n",queueList->queueData[queueIdx].db_queueId,queueIdxHw,queue_set_cfg); */

    /* Copy queue structure to scratch */
    memcpy(queue,&queueList->queueData[queueIdx],sizeof(tm_queue));
    *state = queue->state;      /* Log old queue state for potential revert action */

    /* Check all inputs are disconnected */

    /*************************************************************************/
    /* Disconnect and remove the queue from the internal tree data structure */
    /*************************************************************************/

    /***********************************************/
    /* Remove potential connections to parent node */
    /***********************************************/
    parent_nodeIdx = queue->next_nodeIdx;

    /* Reset output_info structure */
    _tm_tree_reset_output_info(tree,&output_info,1);

    if (parent_nodeIdx != NO_DATA)
    {
        /* Make a local copy of parent node scheduler context */
        memcpy(parent_node,&schedulerList->schedulerNode[parent_nodeIdx],sizeof(tm_sched));

        inpIdxHw  = queue->out_cfg.next_inp_idx;
        errorCode = tm_tree_sched_remove_input_connection(tree, parent_node, parent_nodeIdx, inpIdxHw, TM_OBJECT_QUEUE, &output_info, &newInp4Seg, &input_info_mem_change);
#ifdef DRV_TM_TREE_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_remove_entry----: Queue[idx:dqId:Qset]    = [ %5d 0x%6x 0x%4x      ] - pNode[idx:dnId:type:ifP[0:1]] = [ %5d 0x%6x 0x%2x : %5d %5d ] - [cfg       ] = [ 0x%2x                       ]\n",
                 queueIdxHw,queue->db_queueId,queue->queue_set_cfg,
                 parent_nodeIdx,parent_node->db_nodeId,parent_node->type,parent_node->inp_info_ptr[0],parent_node->inp_info_ptr[1],queue->config);
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_remove_entry----: Queue[idx:dqId:Qset]    = [ %5d 0x%6x 0x%4x      ] - [c  ][ifP:nIdx:RLen:max:inc]  = [ %5d %5d : 0x%2x %5d %5d ] - rate[peak] = %9d\n",
                 queueIdxHw,queue->db_queueId,queue->queue_set_cfg,
                 queue->out_cfg.inp_info_ptr,queue->out_cfg.next_inp_idx,queue->out_cfg.rl_cfg.enable_exp,queue->out_cfg.rl_cfg.max,queue->out_cfg.rl_cfg.delta_inc,queue->peak_rate);
#endif
    }
#ifdef DRV_TM_TREE_DBG
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_remove_entry----: Queue[idx:dqId:Qset]        = [ %5d : 0x%6x : 0x%4x ]         -  pNode[idx]                    = [ %5d ]                                      - No parent\n", queueIdxHw,queue->db_queueId,queue->queue_set_cfg,parent_nodeIdx);
#endif

    if (input_info_mem_change.nb_change)
        tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);

    /******************************************/
    /* Remove potential old InputInfo Entries */
    /******************************************/
    if (!errorCode)
        errorCode = _tm_tree_inputinfo_remove_entry(tree, input_info, &output_info);

    /* All validation is done - If (errorCode), return (Internal structure state is restored in the calling function). */
    if (errorCode)
        return errorCode;

    /*******************/
    /* Reset the queue */
    /*******************/
    memset((uint8_t*)queue,0,sizeof(tm_queue));
    queue->db_queueId   = NO_DATA;
    queue->next_nodeIdx = NO_DATA;
    queue->next_nodeId  = NO_DATA;

    /* Unmark reserved corresponding queue memory and update free segment pointers */
    update_occupancy(occupancy_state, queueIdx - qm_start_idx, 1, 0, int_object_list, object_type);
    update_free_segment_pointers(occupancy_state, free_segment_ptr, NULL, queue_segment_size, NB_QUEUE_SEG_TYPE, largest_free_segment);

    /* Now that all validation and preparation work has been made, */
    /*    - Save internal data structure                   (set)   */
    /*    - Log Write command to HW for atomic application (log)   */
    _tm_tree_queue_set_and_log_entry    (tree, queueIdx                , queue         , TM_OBJECT_RESET );     /* Save resetted queue data entry          to internal data structures and log for later HW memory copy */
    _tm_tree_sched_set_and_log_entry    (tree, parent_nodeIdx          , parent_node   , TM_OBJECT_MODIFY);     /* Save the parent  scheduler node context to internal data structures and log for later HW memory copy */
    _tm_tree_inputinfo_set_and_log_entry(tree, output_info.inp_info_ptr, input_info , 1, TM_OBJECT_RESET );     /* Save CIR related InputInfo if connected to internal data structures and log for later HW memory copy */

    if (parent_nodeIdx < TM_SCHED_OUTPUT_CONNECT_PORT)
    {
        _tm_tree_adapt_dwrr_weight(tree, parent_nodeIdx, &output_info);

        if ((parent_node->config & TM_SCHED_CONFIG_GROUP_MASK) == TM_SCHED_CONFIG_GROUP_COMPACT)
        {
            /* Reset input_info_mem_change structure as potential previous changes have been logged */
            memset(&input_info_mem_change,0,sizeof(tm_input_info_mem_change));

            tm_tree_sched_opt_group_config(tree, parent_node, &newInp4Seg, &input_info_mem_change);

            if (input_info_mem_change.nb_change)
                tm_util_object_list_add_entry(int_object_list, TM_INTERNAL_OBJECT_INPUTINFO_MEM_STATUS, TM_OBJECT_INIT, 0, &input_info_mem_change);
            _tm_tree_sched_set_and_log_entry(tree, parent_nodeIdx, parent_node, TM_OBJECT_MODIFY);              /* Save the parent  scheduler node context to internal data structures and log for later HW memory copy */
        }
    }

#if 0
    /* Print current tree */
    /*tm_tree_print_tree(NULL, tree);*/
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return TM_QUEUE_NO_ERROR;
}

int tm_tree_queue_attach_flow(tm_tree *tree, int qm_id, uint16_t local_qm_q_idx)
{
    tm_queue_list *queueList        = &tree->queueList;
    tm_sched_list *schedulerList    = &tree->schedulerList;
    tm_sched       scratch_node;
    tm_queue       scratch_queue;
    tm_sched      *node             = &scratch_node;
    tm_queue      *queue            = &scratch_queue;
    uint16_t       object_idx;
    uint16_t       queue_idx_hw;
    int            src_object       = 0;
    int16_t        nb_connection    = 1;
    uint32_t       input_connection = 0;        /* No need to initialize it for queue activation (no bitmap) */
    uint32_t       rl_enable        = 0;

    /*******************************************************************************************************/
    /* Change the queue entry state to active as a flow is now attached.                                   */
    /* Scan the tree hierarchy and mark all scheduler attached to that flow as active.                     */
    /* Modifications are logged in internal and hw command queues for revert or application at completion. */
    /*******************************************************************************************************/

    /* Evaluate the queue index in the local GSU queue list */
    object_idx   = tm_queue_local_qm_q_idx_to_idx   (queueList, local_qm_q_idx, qm_id);
    queue_idx_hw = tm_queue_local_qm_q_idx_to_hw_idx(queueList, local_qm_q_idx, qm_id);

    memcpy(queue,&queueList->queueData[object_idx],sizeof(tm_queue));

    /* Sanity check - Verify that queue exists */
    if (queue->db_queueId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_attach_flow     : Request [idx:idx_hw:dqId]   = [ %4d %4d : 0x%7x ]  local_qm_q_idx = %5d  -  Queue does not exist!  -  ALARM\n",object_idx,queue_idx_hw,queue->db_queueId,local_qm_q_idx);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }

    /* Increment the connection count and activate the queue */
    _tm_tree_object_activate(NULL, tree, queue, TM_OBJECT_QUEUE, &object_idx, &nb_connection, &input_connection, &rl_enable, &src_object);

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_attach_flow     : Queue[idx:dqId:Qset]        = [ %5d : 0x%6x : 0x%4x ]         -  [qm:hwQidx] = [ %1d %5d ] - [#con:state] = [ %2d 0x%2x ]\n",queue_idx_hw,queue->db_queueId,queue->queue_set_cfg,qm_id,local_qm_q_idx,queue->connected_count,queue->state); */

    while (nb_connection > 0)
    {
        memcpy(node,&schedulerList->schedulerNode[object_idx],sizeof(tm_sched));

        _tm_tree_object_activate(NULL, tree, node, TM_OBJECT_SCHEDULER, &object_idx, &nb_connection, &input_connection, &rl_enable, &src_object);
    }

    return TM_QUEUE_NO_ERROR;
}

#ifndef ONU
bcmos_errno tm_tree_add_member_vport(bcmolt_vport_id_e parent_vport_id, bcmolt_vport_id_e vport_id)
{
    tm_tree *tree;
    tm_tree *master_tree;
    uint8_t  master_tree_idx;

    uint32_t          nb_member, member_idx;
    bcmolt_vport_id_e member_list[MAX_NUM_MEMBERS];
    bcmolt_vport_id_e master_vport_id;
    bcmolt_vport_id_e member_vport_id;
    int               error_code = BCM_ERR_OK;

    /* Get ultimate parent */
    master_vport_id = data_path_get_vport_id_master(parent_vport_id);
    master_tree     = tm_tree_get_tree_by_vport_id(master_vport_id, DEFAULT_TREE, BCMOS_FALSE);
    master_tree_idx = (port_list[master_vport_id].mst_tree_idx == NO_DATA_1B) ? port_list[master_vport_id].prv_tree_idx : port_list[master_vport_id].mst_tree_idx;

    if ((master_tree == NULL)                            ||
        (master_tree->type & TM_TREE_TYPE_PHY)           ||     /* Parent tree must be a logical one (private or master) */
        (port_list[vport_id].mst_tree_idx != NO_DATA_1B)        /* Member tree must not already have another parent      */
       )
        return BCM_ERR_PARM;

    /* Get member vport_id list */
    data_path_get_vport_member_list(vport_id, &nb_member, member_list, BCMOS_TRUE, BCMOS_FALSE);

    for (member_idx = 0; (member_idx < nb_member) && (error_code == BCM_ERR_OK); member_idx++)
    {
        member_vport_id = member_list[member_idx];

        tree = tm_tree_get_tree_by_vport_id(member_vport_id, PRIVATE_TREE, BCMOS_FALSE);

        if (tree == NULL)
            return BCM_ERR_PARM;

        if (IS_LAG_VPORT(parent_vport_id) && tm_sched_is_lag_rl_enabled())
        {
            tm_hw_info *hw_info = tm_tree_get_hw_info_by_vport_id(vport_id);
            uint16_t    gsu_idx, rnr_idx;
            if (hw_info == NULL)
                return BCM_ERR_PARM;
            gsu_idx = hw_info->gsu_idx;
            rnr_idx = RNR_IDX_FROM_GSU_IDX(gsu_idx);
            error_code = tm_sched_init_lag_rl_params(data_path_vport_port_index_get(parent_vport_id), gsu_idx, rnr_idx);
            if (error_code)
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_add_member_vport         : Error adding LAG RL for vport_id = %3d, parent vport_id = %3d - error_code = 0x%x\n", vport_id, parent_vport_id, error_code);
        }

        error_code = error_code ? error_code : tm_tree_synchronize_active_object(tree, master_tree, parent_vport_id);

        if (error_code)
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_add_member_vport         : Error adding member vport_id = %3d to master vport_id = %3d - error_code = 0x%x\n", member_vport_id, master_vport_id, error_code);
        else
        {
            port_list[member_vport_id].mst_tree_idx = master_tree_idx;
            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_add_member_vport         : Add member vport_id = %3d to master vport_id = %3d (parent vport_id = %3d)\n", member_vport_id, master_vport_id, parent_vport_id); */
        }
    }

    if (!error_code)
        port_list[vport_id].mst_tree_idx = master_tree_idx;

    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

bcmos_errno tm_tree_remove_member_vport(bcmolt_vport_id_e parent_vport_id, bcmolt_vport_id_e vport_id)
{
    tm_tree *tree;
    tm_tree *master_tree;
    uint8_t  master_tree_idx;

    uint32_t          nb_member, member_idx;
    bcmolt_vport_id_e member_list[MAX_NUM_MEMBERS];
    bcmolt_vport_id_e master_vport_id;
    bcmolt_vport_id_e member_vport_id;
    int               error_code = BCM_ERR_OK;

    /* Get ultimate parent */
    master_vport_id = data_path_get_vport_id_master(parent_vport_id);
    master_tree     = tm_tree_get_tree_by_vport_id(master_vport_id, DEFAULT_TREE, BCMOS_FALSE);
    master_tree_idx = (port_list[master_vport_id].mst_tree_idx == NO_DATA_1B) ? port_list[master_vport_id].prv_tree_idx : port_list[master_vport_id].mst_tree_idx;

    if ((master_tree == NULL)                            ||
        (master_tree->type & TM_TREE_TYPE_PHY)           ||     /* Parent tree must be a logical one (private or master) */
        (port_list[vport_id].mst_tree_idx != master_tree_idx)   /* Member port master tree must be the one from parent   */
       )
        return BCM_ERR_PARM;

    /* Get member vport_id list */
    data_path_get_vport_member_list(vport_id, &nb_member, member_list, BCMOS_TRUE, BCMOS_FALSE);

    for (member_idx = 0; (member_idx < nb_member) && (error_code == BCM_ERR_OK); member_idx++)
    {
        member_vport_id = member_list[member_idx];

        tree = tm_tree_get_tree_by_vport_id(member_vport_id, PRIVATE_TREE, BCMOS_FALSE);

        if (tree == NULL)
            return BCM_ERR_PARM;

        error_code = tm_tree_synchronize_active_object(master_tree, tree, parent_vport_id);

        if (error_code)
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_remove_member_vport      : Error removing member vport_id = %3d to master vport_id = %3d - error_code = 0x%x\n", member_vport_id, master_vport_id, error_code);
        else
        {
            port_list[member_vport_id].mst_tree_idx = port_list[vport_id].prv_tree_idx;
            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_remove_member_vport      : Remove member vport_id = %3d to master vport_id = %3d (parent vport_id = %3d)\n", member_vport_id, master_vport_id, parent_vport_id); */
            if (IS_LAG_VPORT(parent_vport_id) && (data_path_get_vport_member_cnt(parent_vport_id) == 0))
            {
                tm_sched_reset_lag_rl_params(data_path_vport_port_index_get(parent_vport_id));
            }
        }
    }

    if (!error_code)
        port_list[vport_id].mst_tree_idx = NO_DATA_1B;

    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

bcmos_errno tm_tree_tx_link_state_change(bcmolt_vport_id_e vport_id, bcmolt_rdp_link_state new_link_state)
{
    if (vport_id >= BCMOLT_VPORT_ID_E_MAX_NUM_VPORTS)
        return BCM_ERR_OK;

    bcmos_errno err      = BCM_ERR_OK;
    tm_tree    *tree     = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_hw_info *hw_info  = tm_tree_get_hw_info_by_vport_id(vport_id);

    if ((hw_info == NULL) || (tree == NULL))
        return BCM_ERR_PARM;

    uint8_t        gsu_idx       = hw_info->gsu_idx;
    uint8_t        tm_runner_idx = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);
    tm_queue_list *queueList     = &tree->queueList;
    uint32_t       global_qm_q_idx;
    uint16_t       runner_queue_idx;
    uint16_t       queue_idx_hw;
    tm_queue      *queue;
    int            qm_id[2] = {QM_DS, QM_US};
    int            i;

    /* disable/enable timer task */
    if (new_link_state == BCMOLT_RDP_LINK_STATE_INACTIVE)
        rdd_enable_timer_tasks(gsu_idx, 0);
    else
        rdd_enable_timer_tasks(gsu_idx, 1);

    /* loop on active queues for both QM */
    uint16_t q_idx;
    int nb_entry, base_idx;

    for (i = 0; i < 2; i++)
    {
        q_idx            = 0;
        nb_entry         = queueList->nbQueue[i];
        base_idx         = (i == 0) ? 0 : queueList->nbQueueInt[0];
        queue            = &queueList->queueData[base_idx];
        global_qm_q_idx  = q_idx + hw_info->queue_qm_base_address[qm_id[i]];
        runner_queue_idx = tm_global_get_runner_queue_idx(vport_id, qm_id[i], q_idx);
        queue_idx_hw     = tm_queue_local_qm_q_idx_to_hw_idx(queueList, q_idx, qm_id[i]);

        while ((nb_entry > 0) && (err == NO_ERROR))
        {
            if (queue->db_queueId != NO_DATA)
            {
                if (queue->state & TM_OBJECT_STATE_ACTIVE_BIT)
                {
                    if (new_link_state == BCMOLT_RDP_LINK_STATE_INACTIVE)
                    {
                        /* flush the queue */
                        err = drv_qm_set_wred_profile(qm_id[i], global_qm_q_idx, QM_WRED_PROFILE_DROP_ALL);
                        err = err ? err : drv_qm_set_aqm_enable(qm_id[i], global_qm_q_idx, 1);
                        if (!err)
                        {
                            DRIVER_SERVICE_REQUEST_STRUCT request_info;
                            request_info.dword_64[0] = 0;
                            request_info.driver_service_flush.cmd            = DRIVER_SERVICE_TYPE_FLUSH;
                            request_info.driver_service_flush.gsu_idx        = gsu_idx % EGRESS_MAX_GSU_PER_RNR;
                            request_info.driver_service_flush.relative_q_num = queue_idx_hw;
                            /* Send flush service request */
                            err = tm_runner_write_driver_service_request(tm_runner_idx, request_info, NULL);
                            BCM_HW_USLEEP(1);
                        }
                    }
                    else
                    {
                        /* restore wred/aqm config */
                        err = err ? err : _tm_tree_queue_reactivation(qm_id[i], global_qm_q_idx, queue->wred_aqm_cfg, tm_runner_idx, runner_queue_idx);
                    }
                }
                nb_entry--;
            }
            q_idx++;
            queue++;
            global_qm_q_idx++;
            runner_queue_idx++;
            queue_idx_hw++;
        }
    }

    if (err || (new_link_state == BCMOLT_RDP_LINK_STATE_ACTIVE))
    	return err;

    /* wait empty queues */
    for (i = 0; i < 2; i++)
    {
        q_idx      = 0;
        nb_entry   = queueList->nbQueue[i];
        base_idx   = (i == 0) ? 0 : queueList->nbQueueInt[0];
        queue      = &queueList->queueData[base_idx];
        global_qm_q_idx  = q_idx + hw_info->queue_qm_base_address[qm_id[i]];
        queue_idx_hw     = tm_queue_local_qm_q_idx_to_hw_idx(queueList, q_idx, qm_id[i]);

        while ((nb_entry > 0) && (err == NO_ERROR))
        {
            if (queue->db_queueId != NO_DATA)
            {
                if (queue->state & TM_OBJECT_STATE_ACTIVE_BIT)
                {
                    /* Wait until the queue is empty */
                    err = err ? err : drv_qm_wait_empty_queue(qm_id[i], global_qm_q_idx);
                    /* Reset PD FIFO pointers and queue data status */
                    err = err ? err : drv_qm_reset_pd_fifo_ptr(qm_id[i], global_qm_q_idx);
                    err = err ? err : drv_gsu_set_queue_data_entry(queue, hw_info->queue_data_base_address, queue_idx_hw, TM_OBJECT_RESET_STATUS);
                }
                nb_entry--;
            }
            q_idx++;
            queue++;
            global_qm_q_idx++;
            queue_idx_hw++;
        }
    }

    return err;
}

bcmos_errno tm_tree_set_pfc_enable(bcmolt_vport_id_e vport_id, bcmos_bool enable)
{
    tm_tree    *tree    = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_hw_info *hw_info = tm_tree_get_hw_info(tree);
    int         gsu_idx = hw_info->gsu_idx;
    bcmos_errno rc      = BCM_ERR_OK;

    rc = rdd_enable_pfc(gsu_idx, enable);

    return rc;
}

bcmos_errno tm_tree_modify_max_queue_delay(bcmolt_vport_id_e vport_id, uint16_t max_queue_delay)
{
    tm_tree    *tree    = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_hw_info *hw_info = tm_tree_get_hw_info(tree);
    int         gsu_idx = hw_info->gsu_idx;
    bcmos_errno rc      = BCM_ERR_OK;

    rc = rdd_set_excessive_delay_threshold(gsu_idx, max_queue_delay);

    return rc;
}

bcmos_bool tm_tree_is_mcast_queue_connected(bcmolt_vport_id_e vport_id)
{
    tm_tree *tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    return (tree->mcast_connected_count != 0);
}

int16_t tm_tree_update_mcast_connected_count(bcmolt_vport_id_e vport_id, int delta)
{
    tm_tree *tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    tree->mcast_connected_count += delta;

    return tree->mcast_connected_count;
}

int tm_tree_synchronize_active_object(tm_tree *cur_tree, tm_tree *tgt_tree, bcmolt_vport_id_e parent_vport_id)
{
    /*************************************************************************************************************************************************************/
    /* Synchronize active objects between current and target trees. One of the trees must be a Physical one, the other a Logical one.                            */
    /* The function is used to add or remove a member to/from a vport_id group:                                                                                  */
    /*     If (cur_tree = PHY tree), ==> Add    a member to   the vport_id group (tgt_tree = LOG tree).                                                          */
    /*     If (tgt_tree = PHY tree), ==> Remove a member from the vport_id group (cur_tree = LOG tree).                                                          */
    /* The Logical tree will never be modified. The Physical tree will only be modified for fields <connected_count> to reflect associated flow addition/removal */
    /*                                                                                                                                                           */
    /* Starting situation: Current tree is referred by <*cur_tree>                                                                                               */
    /* Final situation   : All active objects of <*cur_tree> that are not present or inactive in <*tgt_tree> must be deactivated                                 */
    /*                     All active objects of <*tgt_tree> that are not present or inactive in <*cur_tree> must be   activated (and first potentially created) */
    /*************************************************************************************************************************************************************/
    bcmolt_rdp_tm_queue_key q_key = {};
    bcmolt_rdp_link_state   tx_link_state;

    tm_tree            *tree[3]          = {cur_tree, tgt_tree, NULL};
    tm_sched_list      *schedulerList[3];
    tm_queue_list      *queueList[3];
    tm_queue           *queue[3];
    tm_input_info_list *inputInfoList[3];
    tm_input_info      *inputInfo[3];
    tm_hw_info         *hw_info;

    tm_sched            scratch_node;
    tm_queue            scratch_queue;
    tm_sched           *node_s           = &scratch_node;
    tm_queue           *queue_s          = &scratch_queue;
    tm_queue            empty_queue;
    tm_input_info       input_info;

    int                 error_code = TM_TREE_NO_ERROR;

    int                 base_idx[3];
    int                 nb_entry[3];
    int                 idx;
    int                 idx_hw;
    int                 idx_end;
    int                 idx_end_phy;
    int                 idx_end_log;
    int                 idx_end_wrk;
    int                 wrk_tree_idx;
    int                 qm_id;

    uint16_t            object_idx;
    int                 src_object;
    int16_t             nb_connection;
    uint32_t            input_connection;
    uint32_t            rl_enable;
    bcmos_bool          add_member;
    bcmos_bool          detach_flow = BCMOS_FALSE;
    bcmos_bool          activate    = BCMOS_FALSE;
    bcmos_bool          deactivate  = BCMOS_FALSE;
    bcmos_bool          obj_phy_active;
    uint8_t             copy_params;

    tm_shared_params    shared_params[2];
    uint8_t             state;

    int cur = 0;
    int tgt = 1;
    int wrk = 2;
    int phy;
    int log;

    /* Default value for empty queue entry */
    memset((uint8_t*)&empty_queue, 0, sizeof(tm_queue));
    empty_queue.db_queueId   = NO_DATA;
    empty_queue.next_nodeIdx = NO_DATA;
    empty_queue.next_nodeId  = NO_DATA;

    if (( (tree[cur]->type & TM_TREE_TYPE_PHY) &&  (tree[tgt]->type & TM_TREE_TYPE_PHY)) ||
        (!(tree[cur]->type & TM_TREE_TYPE_PHY) && !(tree[tgt]->type & TM_TREE_TYPE_PHY))
       )
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree[cur]->log_id, "tm_tree_synchronize_active_object: tree[vpId:type:profile_id] = [ %3d 0x%02x %2d ]_cur ==> [ %3d 0x%02x %2d ]_tgt  -  ALARM Coherency error\n", tree[cur]->vport_id, tree[cur]->type, tree[cur]->profile_id, tree[tgt]->vport_id, tree[tgt]->type, tree[tgt]->profile_id);
        return TM_TREE_COHERENCY_ERROR;
    }

    /* Identify physical and logicat trees */
    if (tree[cur]->type & TM_TREE_TYPE_PHY)
    {
        phy         = cur;
        log         = tgt;
        add_member  = BCMOS_TRUE;
        copy_params = COPY_TREE_ACTIVE_STATE_RESET | COPY_TREE_PHY_SHARED_PARAMS;       /* COPY_TREE_ACTIVE_STATE_RESET to force reprogrammation of shared params potentially modified in master tree */
    }
    else
    {
        phy         = tgt;
        log         = cur;
        add_member  = BCMOS_FALSE;
        copy_params = COPY_TREE_WRITTEN_TO_ACTIVE;
    }
    hw_info = tm_tree_get_hw_info_by_vport_id(tree[phy]->vport_id);
    if (hw_info == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree[cur]->log_id, "tm_tree_synchronize_active_object: tree[vpId:type:profile_id] = [ %3d 0x%02x %2d ]_phy ==> No hw_info  -  ALARM Coherency error\n", tree[phy]->vport_id, tree[phy]->type, tree[phy]->profile_id);
        return TM_TREE_COHERENCY_ERROR;
    }

    /* Make a scratch copy of the current tree */
    tree[wrk] = _tm_tree_swap_to_logical_tree(tree[cur], &wrk_tree_idx, copy_params, tree[phy], parent_vport_id, 1);

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[cur]->log_id, "tm_tree_synchronize_active_object: Copy cur tree to tree[wrk] - wrk_tree_idx = %3d - add_member = %1d\n",wrk_tree_idx,add_member); */
    if (tree[wrk] == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree[cur]->log_id, "tm_tree_synchronize_active_object: tree[vpId:type:profile_id] = [ %3d 0x%02x %2d ]_cur ==> [ %3d 0x%02x %2d ]_tgt  -  ALARM NO memory error\n", tree[cur]->vport_id, tree[cur]->type, tree[cur]->profile_id, tree[tgt]->vport_id, tree[tgt]->type, tree[tgt]->profile_id);
        return TM_TREE_NO_MEMORY_ERROR;
    }

    /* Initialize pointers to internal structure */
    for (idx = 0; idx < 3; idx++)
    {
        schedulerList[idx] = &tree[idx]->schedulerList;
        queueList[idx]     = &tree[idx]->queueList;
        inputInfoList[idx] = &tree[idx]->inputInfoList;
    }

    /* Reset Internal and Hardware tree modification lists - Assign vport where HW modifications have to be applied */
    tm_util_object_list_reset(tree[wrk], FORWARD_ORDER);
    tree[wrk]->vport_id = tree[phy]->vport_id;
    q_key.port_type     = data_path_vport_port_type_get  (tree[wrk]->vport_id);
    q_key.port_index    = data_path_vport_port_index_get (tree[wrk]->vport_id);
    tx_link_state       = DB_GET_FIELD_RDP_PORT(cfg.tx_state, data_path_vport_port_type_get(tree[wrk]->vport_id), data_path_vport_port_index_get(tree[wrk]->vport_id));

#ifdef PRINT_SYNC_TREE
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[phy]->log_id, "tm_tree_synchronize_active_object: Print tree[phy] - Before - file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[phy], tree_file_idx, 1); tree_file_idx++;
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[log]->log_id, "tm_tree_synchronize_active_object: Print tree[log] - Before - file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[log], tree_file_idx, 1); tree_file_idx++;
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[wrk]->log_id, "tm_tree_synchronize_active_object: Print tree[wrk] - Before - file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[wrk], tree_file_idx, 1); tree_file_idx++;
#endif

    /* Validation on coherency of objects between cur_tree and tgt_tree */
    /* Validation on queues */
    for (qm_id = 0; qm_id < 2; qm_id++)
    {
        /* QM_ID */
        idx      = 0;
        idx_end       = queueList[phy]->nbQueueInt[qm_id];
        nb_entry[phy] = queueList[phy]->nbQueue[qm_id];

        base_idx[phy] = (qm_id == 0) ? 0 : queueList[phy]->nbQueueInt[0];
        base_idx[log] = (qm_id == 0) ? 0 : queueList[log]->nbQueueInt[0];

        queue[phy] = &queueList[phy]->queueData[base_idx[phy]];
        queue[log] = &queueList[log]->queueData[base_idx[log]];

        while ((nb_entry[phy] > 0) && (error_code == NO_ERROR))
        {
            if (queue[phy]->db_queueId != NO_DATA)
            {
                if (queue[phy]->db_queueId != queue[log]->db_queueId)
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree[phy]->log_id, "tm_tree_synchronize_active_object  : queue[idx:dqId] : phy[ %4d 0x%7x ] <> log[ %4d 0x%7x ]  -  ALARM Queue incoherency\n", (base_idx[phy] + idx), queue[phy]->db_queueId, (base_idx[log] + idx), queue[log]->db_queueId);
                    error_code = TM_QUEUE_COHERENCY_ERROR;
                    break;
                }
                nb_entry[phy]--;
            }

            /* Process next queue */
            idx++;
            queue[phy]++;
            queue[log]++;

            /* Protection against implementation error */
            assert((nb_entry[phy] == 0) || (idx < idx_end));
        }
    }

    /* Apply target tree packet_overhead configuration */
    if (error_code == NO_ERROR)
    {
        _tm_tree_pck_ovh_set_and_log_entry(tree[wrk], 0, tree[tgt]->packet_overhead[0], TM_OBJECT_INIT);
        _tm_tree_pck_ovh_set_and_log_entry(tree[wrk], 1, tree[tgt]->packet_overhead[1], TM_OBJECT_INIT);
    }

    /* Validation on input_info and potential cfg synchronization */
    if (error_code == NO_ERROR)
    {
        idx           = 0;
        idx_end       = inputInfoList[phy]->nbInputMax;
        nb_entry[phy] = inputInfoList[phy]->nbInput;

        inputInfo[phy] = inputInfoList[phy]->inputInfo;
        inputInfo[log] = inputInfoList[log]->inputInfo;

        while ((nb_entry[phy] > 0) && (error_code == NO_ERROR))
        {
            if (inputInfo[phy]->object_idx != NO_DATA)
            {
                if (inputInfo[phy]->object_idx != inputInfo[log]->object_idx)
                {
                    BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree[phy]->log_id, "tm_tree_synchronize_active_object: input_info[idx:object_idx] : phy[ %4d 0x%4x ] <> log[ %4d 0x%4x ]  -  ALARM Input Info incoherency\n", idx, inputInfo[phy]->object_idx, idx, inputInfo[log]->object_idx);
                    error_code = TM_INP_INFO_COHERENCY_ERROR;
                    break;
                }

                if (inputInfo[cur]->dwrr_delta_inc != inputInfo[tgt]->dwrr_delta_inc)
                {
                    memcpy(&input_info, inputInfo[cur], sizeof(tm_input_info));
                    input_info.dwrr_delta_inc = inputInfo[tgt]->dwrr_delta_inc;

                    _tm_tree_inputinfo_set_and_log_entry(tree[wrk], idx, &input_info, 1, TM_OBJECT_MODIFY);
                }
                nb_entry[phy]--;
            }

            /* Process next input_info */
            idx++;
            inputInfo[phy]++;
            inputInfo[log]++;

            /* Protection against implementation error */
            assert((nb_entry[phy] == 0) || (idx < idx_end));
        }
    }

#ifdef PRINT_SYNC_TREE
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[wrk]->log_id, "tm_tree_synchronize_active_object: Print tree[wrk] - Aft val- file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[wrk], tree_file_idx, 1); tree_file_idx++;
#endif

    /* Apply or revert tree modifications */
    tm_util_object_list_apply_or_revert(tree[wrk],error_code);

    if (error_code)
    {
        /* Release scratch logical tree */
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree[cur]->log_id, "_tm_tree_synchronize_active_object: error_code = %d", error_code);
        _tm_tree_release_logical_tree_idx(wrk_tree_idx);
        return error_code;
    }

    /* Loop on all queues of the logical tree and take appropriate action */
    for (qm_id = 0; qm_id < 2; qm_id++)
    {
        /* Synchronize queues from QM_ID */
        idx           = 0;
        idx_end_phy   = queueList[phy]->nbQueueInt[qm_id];
        idx_end_log   = queueList[log]->nbQueueInt[qm_id];
        idx_hw        = tm_queue_local_qm_q_idx_to_hw_idx(queueList[phy],idx,qm_id);
        //idx_end       = MAX(idx_end_phy, idx_end_log);
        nb_entry[phy] = queueList[phy]->nbQueue[qm_id];     /* Number of entries to process on physical tree */
        nb_entry[log] = queueList[log]->nbQueue[qm_id];     /* Number of entries to process on logical  tree */

        base_idx[phy] = (qm_id == 0) ? 0 : queueList[phy]->nbQueueInt[0];
        base_idx[log] = (qm_id == 0) ? 0 : queueList[log]->nbQueueInt[0];
        base_idx[wrk] = (qm_id == 0) ? 0 : queueList[wrk]->nbQueueInt[0];

        queue[phy]    = &queueList[phy]->queueData[base_idx[phy]];
        queue[log]    = &queueList[log]->queueData[base_idx[log]];
        queue[wrk]    = &queueList[wrk]->queueData[base_idx[wrk]];

        while (nb_entry[log] > 0)
        {
            if (idx >= idx_end_phy)
                queue[phy] = &empty_queue;

            if (queue[log]->db_queueId != NO_DATA)
            {
                /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[log]->log_id, "tm_tree_synchronize_active_object  : queue[idx:dqId:st:#c] = [ %4d 0x%7x 0x%2x %2d ] - Logical tree\n", (base_idx[log] + idx), queue[log]->db_queueId, queue[log]->state, queue[log]->connected_count); */

                nb_entry[log]--;

                /* Enable or disable queue counters */
                if (queue[phy]->db_queueId == NO_DATA)
                {
                    if (add_member)
                        rdp_cc_enable_for_queue (qm_id, idx + hw_info->queue_qm_base_address[qm_id]);
                    else
                    {
                        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[log]->log_id, "tm_tree_synchronize_active_object  : queue[idx:dqId:st:#c] = [ %4d 0x%7x 0x%2x %2d ]     - rdp_cc_disable_for_queue(qm_id=%1d, add=%5d)\n",
                                   (base_idx[log] + idx), queue[log]->db_queueId, queue[log]->state, queue[log]->connected_count, qm_id, idx + hw_info->queue_qm_base_address[qm_id]); */
                        rdp_cc_disable_for_queue(qm_id, idx + hw_info->queue_qm_base_address[qm_id]);
                    }
                }

                if (queue[log]->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT)
                {
                    tm_tree_get_object_shared_params(tree[phy], parent_vport_id, idx_hw, TM_OBJECT_QUEUE, shared_params);
                    nb_connection  = shared_params[1].connected_count;
                    state          = shared_params[0].state | shared_params[1].state;
                    obj_phy_active = (shared_params[0].state & TM_OBJECT_STATE_ACTIVE_BIT) ? BCMOS_TRUE : BCMOS_FALSE;
                }
                else
                {
                    nb_connection  = queue[log]->connected_count;
                    state          = queue[log]->state;
                    obj_phy_active = BCMOS_FALSE;
                    shared_params[0].state     = 0;
                    shared_params[1].state     = state;
                    shared_params[0].nb_active = 0;
                    shared_params[1].nb_active = (state & TM_OBJECT_STATE_ACTIVE_BIT) ? 1 : 0;
                }

                activate   =  add_member && (state & TM_OBJECT_STATE_ACTIVE_BIT);
                deactivate = !add_member && (state & TM_OBJECT_STATE_ACTIVE_BIT);
#if 0
                BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[log]->log_id, "tm_tree_synchronize_active_object  : queue[idx:dqId:st:#c] = [ %4d 0x%7x 0x%2x %2d ]_log - [st:inp:rl:#c]_wrk = [ 0x%2x 0x%8x 0x%8x %2d ] - act|desact|pAct = %1d|%1d|%1d - act(0:1:t)|#dc = (%1x:%1x:%1x)|%2d add_mem = %1d\n",
                           (base_idx[log] + idx), queue[log]->db_queueId, queue[log]->state, queue[log]->connected_count, queue[wrk]->state, 0, 0, queue[wrk]->connected_count, activate, deactivate, obj_phy_active, (shared_params[0].state & TM_OBJECT_STATE_ACTIVE_BIT), (shared_params[1].state & TM_OBJECT_STATE_ACTIVE_BIT), (state & TM_OBJECT_STATE_ACTIVE_BIT), nb_connection, add_member);
#endif

                if (activate)
                {
                    {
                        /* A queue is active on this tree level => Object must potentially be written to HW */

                        /* Reset Internal and Hardware tree modification lists */
                        tm_util_object_list_reset(tree[wrk], FORWARD_ORDER);

                        object_idx       = base_idx[log] + idx;
                        src_object       = 0;
                        input_connection = 0;       /* No need to initialize it for queue activation (no bitmap) */
                        rl_enable        = 0;

                        memcpy(queue_s, queue[log], sizeof(tm_queue));

                        /* Increment the connection count and activate the queue */
                        _tm_tree_object_activate(tree[wrk], tree[log], queue_s, TM_OBJECT_QUEUE, &object_idx, &nb_connection, &input_connection, &rl_enable, &src_object);

                        while (nb_connection > 0)
                        {
                            memcpy(node_s, &schedulerList[log]->schedulerNode[object_idx], sizeof(tm_sched));
                            if (obj_phy_active)
                                nb_connection = 0;
                            _tm_tree_object_activate(tree[wrk], tree[log], node_s, TM_OBJECT_SCHEDULER, &object_idx, &nb_connection, &input_connection, &rl_enable, &src_object);
                        }

                        /* Apply or revert tree modifications */
                        tm_util_object_list_apply_or_revert(tree[wrk], NO_ERROR);

                        /* Initialize queue context and aqm */
                        {
                            uint32_t db_queueId = queue[log]->db_queueId;

                            q_key.tm_sched_node_id    = TM_QUEUE_GET_PARENT_NODE_ID(db_queueId);
                            q_key.tm_sched_subnode_id = TM_QUEUE_GET_PARENT_SUBNODE_ID(db_queueId);
                            q_key.queue_id            = TM_QUEUE_GET_QUEUE_ID(db_queueId);

                            tm_global_init_q_context_and_aqm(&q_key, qm_id, idx);
                        }
                    }
                }

                if (deactivate)
                {
                    /* Assertion to ease debug */
                    assert(queue[wrk]->connected_count == nb_connection);

                    if (nb_connection > 0)
                    {
                        detach_flow   = BCMOS_TRUE;
                        nb_connection = -nb_connection;

                        /* Decrement the queue flow counter */
                        _tm_tree_object_detach(tree[wrk], queue[wrk], TM_OBJECT_QUEUE, &object_idx, &nb_connection);

                        if ((tx_link_state == BCMOLT_RDP_LINK_STATE_ACTIVE) && (!obj_phy_active))
                        {
                            tm_tree_queue_flush(tree[wrk], qm_id, idx);         /* Trigger queue flush if no flow connected anymore */
                            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree[wrk]->log_id, "tm_tree_synchronize_active_object  : Queue[idx:dqId:st:#c] = [ %4d 0x%7x 0x%2x %2d ]_wrk - detach_flow = %1d - detach_flow & flush\n",idx_hw,queue[wrk]->db_queueId,queue[wrk]->state,queue[wrk]->connected_count,detach_flow);
                        }
                        else
                            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree[wrk]->log_id, "tm_tree_synchronize_active_object  : Queue[idx:dqId:st:#c] = [ %4d 0x%7x 0x%2x %2d ]_wrk - detach_flow = %1d - detach_flow\n",idx_hw,queue[wrk]->db_queueId,queue[wrk]->state,queue[wrk]->connected_count,detach_flow);

                        /* Loop tree hierarchy as long as disconnection ripples */
                        while (nb_connection < 0)
                        {
                            node_s = &schedulerList[wrk]->schedulerNode[object_idx];

                            nb_connection *= shared_params[1].nb_active;
                            _tm_tree_object_detach(tree[wrk], node_s, TM_OBJECT_SCHEDULER, &object_idx, &nb_connection);
                        }
                    }
                }
            }

            /* Process next queue */
            idx++;
            idx_hw++;
            queue[phy]++;
            queue[log]++;
            queue[wrk]++;

            /* Protection against implementation error */
            assert((nb_entry[log] == 0) || (idx < idx_end_log));
        }
    }

#ifdef PRINT_SYNC_TREE
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[wrk]->log_id, "tm_tree_synchronize_active_object: Print tree[wrk] - Bef Rem- file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[wrk], tree_file_idx, 1); tree_file_idx++;
#endif

    if (deactivate)
    {
        /* Deactivate (delete from HW memory) all flushed queues and associated objects    */

        /* Re-initialize pointer to scratch variable */
        node_s = &scratch_node;

        for (qm_id = 0; qm_id < 2; qm_id++)
        {
            /* Loop on all queues */
            idx           = 0;
            idx_end_wrk   = queueList[wrk]->nbQueueInt[qm_id];
            idx_hw        = tm_queue_local_qm_q_idx_to_hw_idx(queueList[phy],idx,qm_id);
            nb_entry[wrk] = queueList[wrk]->nbQueue[qm_id];     /* Number of entries to process on work   tree */
            base_idx[wrk] = (qm_id == 0) ? 0 : queueList[wrk]->nbQueueInt[0];
            queue[wrk]    = &queueList[wrk]->queueData[base_idx[wrk]];

            while ((nb_entry[wrk] > 0) && !error_code)
            {
                if (queue[wrk]->db_queueId != NO_DATA)
                {
                    nb_entry[wrk]--;

                    if (queue[wrk]->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT)
                    {
                        tm_tree_get_object_shared_params(tree[phy], parent_vport_id, idx_hw, TM_OBJECT_QUEUE, shared_params);
                        state          =  shared_params[0].state | shared_params[1].state;
                        obj_phy_active = (shared_params[0].state & TM_OBJECT_STATE_ACTIVE_BIT) ? BCMOS_TRUE : BCMOS_FALSE;
                    }
                    else
                    {
                        state          = queue[wrk]->state;
                        obj_phy_active = BCMOS_FALSE;
                    }

                    if (state & TM_OBJECT_STATE_ACTIVE_BIT)
                    {
                        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[wrk]->log_id, "tm_tree_synchronize_active_object  : Queue[idx:dqId] = [ %5d 0x%8x ] [pAct:(st:#c)_wrk] = [ %1d (0x%2x %3d) ] ==> Detach\n", (base_idx[wrk]+idx), queue[wrk]->db_queueId, obj_phy_active, queue[wrk]->state, queue[wrk]->connected_count); */

                        /* Reset Internal and Hardware tree modification lists */
                        tm_util_object_list_reset(tree[wrk], REVERSE_ORDER);

                        if (!obj_phy_active)
                            error_code = error_code ? error_code : tm_tree_queue_wait_empty(tree[wrk], qm_id, idx);

                        object_idx       = base_idx[wrk] + idx;
                        nb_connection    = 0;
                        input_connection = 0;       /* No need to initialize it for queue activation (no bitmap) */

                        memcpy(queue_s, queue[wrk], sizeof(tm_queue));

                        /* Disactivate the queue, erase it from the queuedata HW memory and loop on the tree hierarchy to check if some parent schedulers should be disactivated */
                        _tm_tree_object_deactivate(NULL, tree[wrk], queue_s, TM_OBJECT_QUEUE, &object_idx, &nb_connection, &input_connection);  /* Reset queue data and associated input info to HW */

                        while (object_idx != NO_DATA)
                        {
                            memcpy(node_s, &schedulerList[wrk]->schedulerNode[object_idx], sizeof(tm_sched));

                            if (!(node_s->state & TM_OBJECT_STATE_ACTIVE_BIT))
                                break;

                            _tm_tree_object_deactivate(NULL, tree[wrk], node_s, TM_OBJECT_SCHEDULER, &object_idx, &nb_connection, &input_connection);
                        }

                        /* Apply or revert tree modifications */
                        tm_util_object_list_apply_or_revert(tree[wrk], error_code);
                    }
                }

                /* Process next queue */
                idx++;
                idx_hw++;
                queue[wrk]++;

                /* Protection against implementation error */
                assert((nb_entry[wrk] == 0) || (idx < idx_end_wrk));
            }

            if (error_code)
                break;
        }
    }

#ifdef PRINT_SYNC_TREE
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[phy]->log_id, "tm_tree_synchronize_active_object: Print tree[phy] - After  - file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[phy], tree_file_idx, 1); tree_file_idx++;
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[log]->log_id, "tm_tree_synchronize_active_object: Print tree[log] - After  - file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[log], tree_file_idx, 1); tree_file_idx++;
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree[wrk]->log_id, "tm_tree_synchronize_active_object: Print tree[wrk] - After  - file_idx = %2d\n", tree_file_idx);
    tm_tree_print_tree_full_struct(NULL, tree[wrk], tree_file_idx, 1); tree_file_idx++;
#endif

    /* Release scratch logical tree */
    _tm_tree_release_logical_tree_idx(wrk_tree_idx);

    return TM_TREE_NO_ERROR;
}
#endif

static void _tm_tree_object_activate(tm_tree *dst_tree, tm_tree *tree, void *object, int object_type, uint16_t *object_idx, int16_t *nb_connection, uint32_t *input_connection, uint32_t *rl_enable, int *src_object)
{
    /************************************************************************************************/
    /* <dst_tree> is a pointer to a scratch tree, only used during the tree synchronization process */
    /************************************************************************************************/
    tm_input_info_list          *inputInfoList      = &tree->inputInfoList;
    tm_input_info                scratch_input_info;

    tm_sched_list               *dst_schedulerList;
    tm_queue_list               *dst_queueList;
    tm_sched                    *dst_node;
    tm_queue                    *dst_queue;

    tm_sched                    *node;
    tm_queue                    *queue;
    tm_input_info               *input_info         = &scratch_input_info;
    uint16_t                     input_info_idx[2];
    uint32_t                     mask;
    int                          action;
    int                          i;

    /******************************************************************************************************************************************************/
    /* Add <*nb_connection> connections to the <*object> object and synchronize it to dst_tree (int & HW) if (*nb_connection > 0).                        */
    /* If  <*nb_connection> == 0, nothing is done.                                                                                                        */
    /* <*src_object>       : Type (TM_OBJECT_QUEUE/TM_OBJECT_SCHEDULER) of the object sourcing the connection.                                            */
    /* <*rl_enable>        : Bitmap to flag inputs from queue with RL enable - Only the bits corresponding to the current connections can be set.         */
    /* <*input_connection> : Bitmap to flag inputs sourced by scheduler      - Only the bits corresponding to the current connections can be set.         */
    /******************************************************************************************************************************************************/

    if (*object_idx == NO_DATA)
        return;

    /* Validate destination tree */
    if (dst_tree == NULL)
        dst_tree = tree;
    dst_schedulerList = &dst_tree->schedulerList;
    dst_queueList     = &dst_tree->queueList;

    /* Activate object */
    if (object_type == TM_OBJECT_QUEUE)
    {
        /* Queue object */
        queue = (tm_queue*)object;

        dst_queue              = &dst_queueList->queueData[*object_idx];
        action                 = (dst_queue->state & TM_OBJECT_STATE_ACTIVE_BIT) ? TM_OBJECT_NOP : TM_OBJECT_INIT;
        queue->connected_count =  dst_queue->connected_count + *nb_connection;
        if (queue->connected_count > 0)
            queue->state      |= TM_OBJECT_STATE_ACTIVE_BIT;

        _tm_tree_queue_set_and_log_entry(dst_tree, *object_idx, queue, action); /* Update internal tree and log write HW object command */
    }
    else
    {
        /* Scheduler object */
        node = (tm_sched*)object;
        mask = ((node->type & TYPE_MASK) == REDUCED_NODE) ? 0 : (((node->type & TYPE_MASK) == REGULAR_NODE) ? 0xFFFFFFFF : 0x0000FFFF);

        dst_node              = &dst_schedulerList->schedulerNode[*object_idx];
        action                = (dst_node->state & TM_OBJECT_STATE_ACTIVE_BIT) ? TM_OBJECT_MODIFY : TM_OBJECT_INIT;
        node->connected_count =  dst_node->connected_count + *nb_connection;
        node->input_rl_enable =  dst_node->input_rl_enable;
        node->input_type      =  dst_node->input_type;
        if (node->connected_count > 0)
            node->state      |= TM_OBJECT_STATE_ACTIVE_BIT;

        /* Update input bitmaps */
        if (*src_object == TM_OBJECT_QUEUE)
            node->input_rl_enable |= (*rl_enable        & mask);        /* Update queue RL    bitmap */
        if (*src_object == TM_OBJECT_SCHEDULER)
            node->input_type      |= (*input_connection & mask);        /* Update node  input bitmap */

        _tm_tree_sched_set_and_log_entry(dst_tree, *object_idx, node, action);  /* Update internal tree and log write HW object command */
    }

    /* Prepare return data for next tree level */
    /* Default output parameters */
    *object_idx       = NO_DATA;
    *nb_connection    = 0;
    *input_connection = 0;
    *rl_enable        = 0;
    *src_object       = object_type;

    if (action != TM_OBJECT_INIT)       /* Current object was already active ==> No impact on lower tree levels */
    {
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, dst_tree->log_id, "tm_tree_object_activate            : [object_idx:src_object:nb_connection:input_connection:rl_enable] = [ %5d %2d %2d 0x%8x 0x%8x ] - action = %1d\n",
                   *object_idx, *src_object, *nb_connection, *input_connection, *rl_enable, action); */
        return;
    }

    if (object_type == TM_OBJECT_QUEUE)
    {
        /* Queue object */
        input_info_idx[0] = queue->out_cfg.inp_info_ptr;
        input_info_idx[1] = NO_DATA;

        /* Characterize connection to next level */
        *object_idx = queue->next_nodeIdx;
        if ((*object_idx != NO_DATA) && (queue->out_cfg.next_inp_idx != NO_DATA))
        {
            *nb_connection += 1;
            if (queue->out_cfg.next_inp_idx < 32)
            {
                *input_connection |= (1 << queue->out_cfg.next_inp_idx);
                if (queue->out_cfg.rl_cfg.enable_exp & 0x80)
                    *rl_enable |= (1 << queue->out_cfg.next_inp_idx);
            }
        }
    }
    else
    {
        /* Scheduler object */
        input_info_idx[0] = node->cir_cfg.inp_info_ptr;
        input_info_idx[1] = node->eir_cfg.inp_info_ptr;

        /* Characterize connection to next level */
        *object_idx = (node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT)) ? NO_DATA : node->next_nodeIdx;
        if (*object_idx != NO_DATA)
        {
            if (node->cir_cfg.next_inp_idx != NO_DATA)
            {
                *nb_connection += 1;
                if (node->cir_cfg.next_inp_idx < 32)
                {
                    *input_connection |= (1 << node->cir_cfg.next_inp_idx);
                    if (node->cir_cfg.rl_cfg.enable_exp & 0x80)
                        *rl_enable |= (1 << node->cir_cfg.next_inp_idx);
                }
            }
            if (node->eir_cfg.next_inp_idx != NO_DATA)
            {
                *nb_connection += 1;
                if (node->eir_cfg.next_inp_idx < 32)
                {
                    *input_connection |= (1 << node->eir_cfg.next_inp_idx);
                    if (node->eir_cfg.rl_cfg.enable_exp & 0x80)
                        *rl_enable |= (1 << node->eir_cfg.next_inp_idx);
                }
            }
        }
    }

    /* Activate associated Input Info to HW */
    for (i = 0; i < 2; i++)
    {
        if (input_info_idx[i] != NO_DATA)
        {
            memcpy(input_info, &inputInfoList->inputInfo[input_info_idx[i]], sizeof(tm_input_info));

            input_info->state |= TM_OBJECT_STATE_ACTIVE_BIT;
            _tm_tree_inputinfo_set_and_log_entry(dst_tree, input_info_idx[i], input_info, 1, TM_OBJECT_INIT);
        }
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, dst_tree->log_id, "tm_tree_object_activate            : [object_idx:src_object:nb_connection:input_connection:rl_enable] = [ %5d %2d %2d 0x%8x 0x%8x ] - action = %1d\n",
               *object_idx, *src_object, *nb_connection, *input_connection, *rl_enable, action); */
}

static void _tm_tree_object_deactivate(tm_tree *dst_tree, tm_tree *tree, void *object, int object_type, uint16_t *object_idx, int16_t *nb_connection, uint32_t *input_connection)
{
    /************************************************************************************************/
    /* <dst_tree> is a pointer to a scratch tree, only used during the tree synchronization process */
    /************************************************************************************************/
    tm_input_info_list          *inputInfoList      = &tree->inputInfoList;
    tm_input_info                scratch_input_info;

    tm_sched_list               *dst_schedulerList;
    tm_queue_list               *dst_queueList;
    tm_sched                    *dst_node;
    tm_queue                    *dst_queue;

    tm_sched                    *node;
    tm_queue                    *queue;
    tm_input_info               *input_info         = &scratch_input_info;
    uint16_t                     input_info_idx[2];
    uint32_t                     mask;
    int                          action;
    int                          i;

    if (*object_idx == NO_DATA)
        return;

    /* Validate destination tree */
    if (dst_tree == NULL)
    {
        dst_tree       = tree;
        *nb_connection = 0;     /* If deactivation on its own tree, connected_count decrement has already been made in _tm_tree_object_detach() function */
    }
    dst_schedulerList = &dst_tree->schedulerList;
    dst_queueList     = &dst_tree->queueList;

    /* Deactivate object */
    if (object_type == TM_OBJECT_QUEUE)
    {
        /* Queue object */
        queue  = (tm_queue*)object;
        action = TM_OBJECT_NOP;

        dst_queue              = &dst_queueList->queueData[*object_idx];
        queue->connected_count =  dst_queue->connected_count + *nb_connection;
        if (queue->connected_count <= 0)
        {
            queue->state      &= ~TM_OBJECT_STATE_ACTIVE_BIT;
            action             =  TM_OBJECT_RESET;
        }

        _tm_tree_queue_set_and_log_entry(dst_tree, *object_idx, queue, action); /* Update internal tree and log write HW object command */
    }
    else
    {
        /* Scheduler object */
        node   = (tm_sched*)object;
        action = TM_OBJECT_MODIFY;
        mask   = ((node->type & TYPE_MASK) == REDUCED_NODE) ? 0 : (((node->type & TYPE_MASK) == REGULAR_NODE) ? 0xFFFFFFFF : 0x0000FFFF);

        dst_node               = &dst_schedulerList->schedulerNode[*object_idx];
        node->connected_count  =  dst_node->connected_count + *nb_connection;
        if (node->connected_count <= 0)
        {
            node->state       &= ~TM_OBJECT_STATE_ACTIVE_BIT;
            action             =  TM_OBJECT_RESET;
        }

        /* Update input bitmaps */
        node->input_rl_enable  = dst_node->input_rl_enable & ~(*input_connection & mask);       /* Update queue RL bitmap   */
        node->input_type       = dst_node->input_type      & ~(*input_connection & mask);       /* Update node input bitmap */

        _tm_tree_sched_set_and_log_entry(dst_tree, *object_idx, node, action);  /* Update internal tree and log write HW object command */
    }

    /* Prepare return data for next tree level */
    /* Default output parameters */
    *object_idx       = NO_DATA;
    *nb_connection    = 0;
    *input_connection = 0;

    if (action != TM_OBJECT_RESET)      /* Current object has not been deactivated ==> No impact on lower tree levels */
    {
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, dst_tree->log_id, "tm_tree_object_deactivate          : [object_idx:          :nb_connection:input_connection:         ] = [ %5d    %2d 0x%8x            ] - action = %1d\n",
                   *object_idx, *nb_connection, *input_connection, action); */
        return;
    }

    if (object_type == TM_OBJECT_QUEUE)
    {
        /* Queue object */
        input_info_idx[0] = queue->out_cfg.inp_info_ptr;
        input_info_idx[1] = NO_DATA;

        /* Characterize connection to next level */
        *object_idx = queue->next_nodeIdx;
        if ((*object_idx != NO_DATA) && (queue->out_cfg.next_inp_idx != NO_DATA))
        {
            *nb_connection -= 1;
            if (queue->out_cfg.next_inp_idx < 32)
                *input_connection |= (1 << queue->out_cfg.next_inp_idx);
        }
    }
    else
    {
        /* Scheduler object */
        input_info_idx[0] = node->cir_cfg.inp_info_ptr;
        input_info_idx[1] = node->eir_cfg.inp_info_ptr;

        /* Characterize connection to next level */
        *object_idx = (node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT)) ? NO_DATA : node->next_nodeIdx;
        if (*object_idx != NO_DATA)
        {
            if (node->cir_cfg.next_inp_idx != NO_DATA)
            {
                *nb_connection -= 1;
                if (node->cir_cfg.next_inp_idx < 32)
                    *input_connection |= (1 << node->cir_cfg.next_inp_idx);
            }
            if (node->eir_cfg.next_inp_idx != NO_DATA)
            {
                *nb_connection -= 1;
                if (node->eir_cfg.next_inp_idx < 32)
                    *input_connection |= (1 << node->eir_cfg.next_inp_idx);
            }
        }
    }
    if (dst_tree == tree)
        *nb_connection = 0;

    /* Deactivate associated Input Info in HW */
    for (i = 0; i < 2; i++)
    {
        if (input_info_idx[i] != NO_DATA)
        {
            memcpy(input_info, &inputInfoList->inputInfo[input_info_idx[i]], sizeof(tm_input_info));

            input_info->state &= ~TM_OBJECT_STATE_ACTIVE_BIT;
            _tm_tree_inputinfo_set_and_log_entry(dst_tree, input_info_idx[i], input_info, 1, TM_OBJECT_RESET);
        }
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, dst_tree->log_id, "tm_tree_object_deactivate          : [object_idx:          :nb_connection:input_connection:         ] = [ %5d    %2d 0x%8x            ] - action = %1d\n",
               *object_idx, *nb_connection, *input_connection, action); */
}

void _tm_tree_object_detach(tm_tree *tree, void *object, int object_type, uint16_t *object_idx, int16_t *nb_connection)
{
    /***************************************************************************************************************/
    /* Decrement <*nb_connection> input connections to the <*object_idx> queue/scheduler dependent on object_type. */
    /* <*nb_connection> is the number of active connections to be decremented.                                     */
    /* Only connected_count field of <*object_idx> object is updated. State will not be modified.                  */
    /* The function returns in                                                                                     */
    /*     *object_idx   : the index of the parent scheduler (NO_DATA if no parent)                                */
    /*     *nb_connection: the number of active connections to decrement in this parent object (0 if no connection */
    /*                     to decrement).                                                                          */
    /***************************************************************************************************************/
    tm_queue *queue;
    tm_sched *node;
    int       nb_connect = *nb_connection;

    *nb_connection = 0;

    if (object_type == TM_OBJECT_QUEUE)
    {
        /* Queue object */
        queue = (tm_queue*)object;

        *object_idx = queue->next_nodeIdx;
        if (nb_connect == 0)
            return;

        queue->connected_count += nb_connect;

        if ((queue->connected_count <= 0) && ((*object_idx != NO_DATA) && (queue->out_cfg.next_inp_idx != NO_DATA)))
            *nb_connection -= 1;
    }
    else
    {
        /* Scheduler object */
        node = (tm_sched*)object;

        *object_idx = (node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT)) ? NO_DATA : node->next_nodeIdx;
        if (nb_connect == 0)
            return;

        node->connected_count += nb_connect;

        if ((node->connected_count <= 0) && (*object_idx != NO_DATA))
        {
            *nb_connection -= (node->cir_cfg.next_inp_idx != NO_DATA) ? 1 : 0;
            *nb_connection -= (node->eir_cfg.next_inp_idx != NO_DATA) ? 1 : 0;
        }
    }
}

int tm_tree_queue_detach_flow(tm_tree *tree, int qm_id, uint16_t local_qm_q_idx, int16_t nb_connection, bcmos_bool flush, bcmos_bool *is_flushed)
{
    tm_queue_list *queueList     = &tree->queueList;
    tm_sched_list *schedulerList = &tree->schedulerList;
    tm_queue      *queue;
    tm_sched      *node;
    uint16_t       object_idx;
    uint16_t       object_idx_hw;
    int16_t        delta_connection = nb_connection;

    tm_shared_params shared_params[2];

    /*****************************************************************************************************************/
    /* Increment by <nb_connection> the number of flows attached to the referenced queue.                            */
    /* <nb_connection> should be <=0, so the increment is a decrement.                                               */
    /* If no flow is connected anymore to the queue, do not change the queue state to TM_OBJECT_STATE_CONFIGURED but */
    /* scan the tree hierarchy to update the parent scheduler connected count.                                       */
    /* Object (queue/scheduler) state will not be modified nor their structure modified in the HW memories.          */
    /* This will occur only in a second step when queue flush will have been completed and number of PDs present in  */
    /* the queue will be guaranteed to be null                                                                       */
    /*****************************************************************************************************************/

    *is_flushed = BCMOS_FALSE;

    /* Evaluate the queue index in the local GSU queue list */
    object_idx    = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);
    object_idx_hw = tm_queue_local_qm_q_idx_to_hw_idx(queueList, local_qm_q_idx, qm_id);

    queue = &queueList->queueData[object_idx];

    /* Sanity check - Verify that queue exists */
    if (queue->db_queueId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_detach_flow     : Request [idx:dqId]          = [ %4d : 0x%6x ]  local_qm_q_idx = %5d  -  Queue does not exist!  -  ALARM\n",object_idx,queue->db_queueId,local_qm_q_idx);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }

    if (queue->connected_count <= 0)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_detach_flow     : Request [idx:dqId]          = [ %4d : 0x%6x ]  local_qm_q_idx = %5d  -  No flow connected!     -  ALARM\n",object_idx,queue->db_queueId,local_qm_q_idx);
        return TM_QUEUE_CONNECTION_ERROR;
    }

    /* Decrement the queue flow counter */
    _tm_tree_object_detach(tree, queue, TM_OBJECT_QUEUE, &object_idx, &delta_connection);

    nb_connection = tm_tree_get_object_shared_params(tree, tree->vport_id, object_idx_hw, TM_OBJECT_QUEUE, shared_params);
    if (flush && (nb_connection <= 0))
    {
        tm_tree_queue_flush(tree, qm_id, local_qm_q_idx);       /* Trigger queue flush if no flow connected anymore */
        *is_flushed = BCMOS_TRUE;
    }
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_detach_flow     : Queue[idx:dqId:Qset]        = [ %5d : 0x%6x : 0x%4x ]         -  [qm:hwQidx] = [ %1d %5d ] - [#con:state] = [ %2d 0x%2x ] [flush:is_flushed:nb_c] = [ %1d %1d %3d ]\n",
               object_idx,queue->db_queueId,queue->queue_set_cfg,qm_id,local_qm_q_idx,queue->connected_count,queue->state, flush, *is_flushed, nb_connection); */

    /* Loop tree hierarchy as long as disconnection ripples */
    while (delta_connection < 0)
    {
        node = &schedulerList->schedulerNode[object_idx];

        _tm_tree_object_detach(tree, node, TM_OBJECT_SCHEDULER, &object_idx, &delta_connection);
    }

    return TM_QUEUE_NO_ERROR;
}

int tm_tree_queue_flush(tm_tree *tree, int qm_id, uint16_t local_qm_q_idx)
{
    bcmos_errno       rc           =  BCM_ERR_OK;
    bcmolt_vport_id_e vport_id     =  tree->vport_id;
    tm_queue_list    *queueList    = &tree->queueList;
    uint16_t          queue_idx    =  tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);
    uint16_t          queue_idx_hw =  tm_queue_local_qm_q_idx_to_hw_idx(queueList, local_qm_q_idx, qm_id);
    tm_queue         *queue        = &queueList->queueData[queue_idx];

    uint32_t          nb_member, member_idx;
    bcmolt_vport_id_e member_list[MAX_NUM_MEMBERS];
    bcmolt_vport_id_e member_vport_id;
    tm_hw_info       *hw_info;
    tm_tree          *tree_phy;
    uint8_t           gsu_idx;
    uint32_t          global_qm_q_idx;
    bcmos_bool        implicit_obj = (queue->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ? BCMOS_TRUE : BCMOS_FALSE;
    int               nb_flow;

    tm_shared_params shared_params[2];

    /* assert(queue->connected_count == 0); */

    data_path_get_vport_member_list(vport_id, &nb_member, member_list, BCMOS_TRUE, BCMOS_FALSE);

    for (member_idx = 0; (member_idx < nb_member) && (rc == BCM_ERR_OK); member_idx++)
    {
        member_vport_id = member_list[member_idx];
        hw_info         = tm_tree_get_hw_info_by_vport_id(member_vport_id);
        tree_phy        = tm_tree_get_tree_by_vport_id(member_vport_id, DEFAULT_TREE, BCMOS_TRUE);

        assert((hw_info != NULL) && (tree_phy != NULL));

        nb_flow = implicit_obj ? tm_tree_get_object_shared_params(tree_phy, vport_id, queue_idx_hw, TM_OBJECT_QUEUE, shared_params) : 0;

        if (nb_flow == 0)
        {
            gsu_idx         = hw_info->gsu_idx;
            global_qm_q_idx = local_qm_q_idx + hw_info->queue_qm_base_address[qm_id];

            rc = drv_qm_set_wred_profile(global_qm_q_idx, QM_WRED_PROFILE_DROP_ALL);
            rc = rc ? rc : drv_qm_set_aqm_enable(global_qm_q_idx, 1);

            if (!rc)
            {
#ifdef SIMULATION_BUILD
                if (sim_platform_emuevtgen_created() && sim_platform_is_entity_ready(EMU_STATUS))
#endif
                {
                    uint8_t  tm_runner_idx = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);
                    DRIVER_SERVICE_REQUEST_STRUCT request_info;
                    request_info.dword_64[0] = 0;
                    request_info.driver_service_flush.cmd            = DRIVER_SERVICE_TYPE_FLUSH;
                    request_info.driver_service_flush.gsu_idx        = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx);
                    request_info.driver_service_flush.relative_q_num = queue_idx_hw;
                    /* Send flush service request */
                    rc = rdd_write_driver_service_request(tm_runner_idx, request_info, NULL);
                    BCM_HW_USLEEP(1);
                }
            }
        }
    }

    return (int)rc;
}

int tm_tree_queue_wait_empty(tm_tree *tree, int qm_id, uint16_t local_qm_q_idx)
{
    bcmos_errno       rc           =  BCM_ERR_OK;
    bcmolt_vport_id_e vport_id     =  tree->vport_id;
    tm_queue_list    *queueList    = &tree->queueList;
    uint16_t          queue_idx    = tm_queue_local_qm_q_idx_to_idx   (queueList, local_qm_q_idx, qm_id);     /* queue index in the local GSU internal queue list */
    uint16_t          queue_idx_hw = tm_queue_local_qm_q_idx_to_hw_idx(queueList, local_qm_q_idx, qm_id);     /* queue index in the local GSU hardware queue list */
    tm_queue         *queue        = &queueList->queueData[queue_idx];

    uint32_t          nb_member, member_idx;
    bcmolt_vport_id_e member_list[MAX_NUM_MEMBERS];
    bcmolt_vport_id_e member_vport_id;
    tm_hw_info       *hw_info;
    tm_tree          *tree_phy;
    uint32_t          global_qm_q_idx;
    bcmos_bool        implicit_obj = (queue->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT) ? BCMOS_TRUE : BCMOS_FALSE;
    int               nb_flow;

    tm_shared_params shared_params[2];

    /* assert(queue->connected_count == 0); */

    data_path_get_vport_member_list(vport_id, &nb_member, member_list, BCMOS_TRUE, BCMOS_FALSE);

    for (member_idx = 0; (member_idx < nb_member) && (rc == BCM_ERR_OK); member_idx++)
    {
        member_vport_id = member_list[member_idx];
        hw_info         = tm_tree_get_hw_info_by_vport_id(member_vport_id);
        tree_phy        = tm_tree_get_tree_by_vport_id(member_vport_id, DEFAULT_TREE, BCMOS_TRUE);

        assert((hw_info != NULL) && (tree_phy != NULL));

        nb_flow = implicit_obj ? tm_tree_get_object_shared_params(tree_phy, vport_id, queue_idx_hw, TM_OBJECT_QUEUE, shared_params) : 0;

        if (nb_flow == 0)
        {
            global_qm_q_idx = local_qm_q_idx + hw_info->queue_qm_base_address[qm_id];

            /* Wait until the queue is empty */
            rc = rc ? rc : drv_qm_wait_empty_queue(global_qm_q_idx);

            /* Reset PD FIFO pointers and queue data status */
            rc = rc ? rc : drv_qm_reset_pd_fifo_ptr(global_qm_q_idx);
            rc = rc ? rc : drv_gsu_set_queue_data_entry(queue, hw_info->queue_data_base_address, queue_idx_hw, TM_OBJECT_RESET_STATUS);
        }
    }

    return (int)rc;
}

#ifndef ONU
static bcmos_errno _tm_tree_queue_reactivation(int qm_id, uint32_t global_qm_q_idx, uint8_t wred_aqm_cfg, uint8_t tm_runner_idx, uint16_t runner_queue_idx)
{
    bcmos_errno  rc          = BCM_ERR_OK;
    uint8_t      aqm_enabled = (wred_aqm_cfg>>4) & 0x1;
    rdd_aqm_type aqm_type    = (wred_aqm_cfg>>5) & 0x7;

    rc = drv_qm_set_aqm_context(qm_id, global_qm_q_idx, aqm_enabled, aqm_type);
    rdd_set_aqm_type(tm_runner_idx, aqm_type, runner_queue_idx);

    rc = rc ? rc : drv_qm_set_wred_profile(qm_id, global_qm_q_idx, (wred_aqm_cfg & 0xF));

    return rc;
}
#endif

int tm_tree_queue_maximize_rl_inc(tm_tree *tree, int qm_id, uint16_t local_qm_q_idx, bcmos_bool *is_cfg_changed)
{
    tm_queue_list *queueList       = &tree->queueList;
    tm_queue       scratchQueue;
    tm_queue      *queue           = &scratchQueue;
    uint16_t       queue_idx;
    uint32_t       rl_enable_set   = 0;
    uint32_t       rl_enable_clear = 0;
    tm_shaping     shaping         = {};

    /**************************************************************************************************/
    /* If no flow is connected to the queue and the queue is RL enabled. set rl_inc to maximum value. */
    /**************************************************************************************************/

    /* Evaluate the queue index in the local GSU queue list */
    queue_idx = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);

    memcpy(queue,&queueList->queueData[queue_idx],sizeof(tm_queue));

    /* Sanity check - Verify that queue exists */
    if (queue->db_queueId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_maximize_rl_inc : Request [idx:dqId]          = [ %4d : 0x%6x ]  local_qm_q_idx = %5d  -  Queue does not exist!  -  ALARM\n",queue_idx,queue->db_queueId,local_qm_q_idx);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }

    if ((queue->connected_count > 0) || ((queue->state & TM_OBJECT_STATE_ACTIVE_BIT) == 0))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_maximize_rl_inc : Request [idx:dqId]          = [ %4d : 0x%6x ]  local_qm_q_idx = %5d  -  #connect_count = %2d state = 0x%2x - No entry detach\n",queue_idx,queue->db_queueId,local_qm_q_idx,queue->connected_count,queue->state);
        return TM_QUEUE_STATE_ERROR;
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_maximize_rl_inc : Queue[idx:dqId:Qset]        = [ %5d : 0x%6x : 0x%4x ]         -  [qm:hwQidx] = [ %1d %5d ] - [#con:state] = [ %2d 0x%2x ]\n",queue_idx,queue->db_queueId,queue->queue_set_cfg,qm_id,local_qm_q_idx,queue->connected_count,queue->state); */

    validate_rl_cfg_change(&shaping, &queue->out_cfg, CIR_OUTPUT, &rl_enable_set, &rl_enable_clear);
    if (rl_enable_clear)
    {
        /* Artificially increase the RL increment and wait long enough to guarantee a RL update before removing queue from HW queue data memory */
        _tm_tree_queue_set_and_log_entry(tree, queue_idx, queue, TM_OBJECT_MODIFY_HW);
        *is_cfg_changed = *is_cfg_changed || BCMOS_TRUE;
    }

    return TM_QUEUE_NO_ERROR;
}

int tm_tree_queue_detach_entry(tm_tree *tree, int qm_id, uint16_t local_qm_q_idx)
{
    tm_queue_list *queueList        = &tree->queueList;
    tm_sched_list *schedulerList    = &tree->schedulerList;
    tm_queue       scratchQueue;
    tm_sched       scratchNode;
    tm_queue      *queue            = &scratchQueue;
    tm_sched      *node             = &scratchNode;
    uint16_t       object_idx;
    int16_t        nb_connection    = 0;
    uint32_t       input_connection = 0;        /* No need to initialize it for queue activation (no bitmap) */

    /*********************************************************************************************************************/
    /* If no flow is connected to the queue, reset the queue state TM_OBJECT_STATE_ACTIVE_BIT bit and erase the entry    */
    /* in the queue data HW memory.                                                                                      */
    /* If the queue state has been modified, loop the tree hierarchy to check if parent scheduler state should also      */
    /* change as not connected anymore to any active flow. Newly inactive scheduler are erased from the scheduler        */
    /* context HW memory                                                                                                 */
    /* State modifications only affect internal data structure and are made in-place (no revert possibility implemented) */
    /*********************************************************************************************************************/

    /* Evaluate the queue index in the local GSU queue list */
    object_idx = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);

    memcpy(queue,&queueList->queueData[object_idx],sizeof(tm_queue));

    /* Sanity check - Verify that queue exists */
    if (queue->db_queueId == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_detach_entry    : Request [idx:dqId]          = [ %4d : 0x%6x ]  local_qm_q_idx = %5d  -  Queue does not exist!  -  ALARM\n",object_idx,queue->db_queueId,local_qm_q_idx);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }

    if ((queue->connected_count > 0) || ((queue->state & TM_OBJECT_STATE_ACTIVE_BIT) == 0))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, tree->log_id, "tm_tree_queue_detach_entry    : Request [idx:dqId]          = [ %4d : 0x%6x ]  local_qm_q_idx = %5d  -  #connect_count = %2d state = 0x%2x - No entry detach\n",object_idx,queue->db_queueId,local_qm_q_idx,queue->connected_count,queue->state);
        return TM_QUEUE_STATE_ERROR;
    }

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_queue_detach_entry    : Queue[idx:dqId:Qset]        = [ %5d : 0x%6x : 0x%4x ]         -  [qm:hwQidx] = [ %1d %5d ] - [#con:state] = [ %2d 0x%2x ]\n",object_idx,queue->db_queueId,queue->queue_set_cfg,qm_id,local_qm_q_idx,queue->connected_count,queue->state); */

    /* Disactivate the queue, erase it from the queuedata HW memory and loop on the tree hierarchy to check if some parent schedulers should be disactivated */
    _tm_tree_object_deactivate(NULL, tree, queue, TM_OBJECT_QUEUE, &object_idx, &nb_connection, &input_connection);     /* Reset queue data and associated input info to HW */

    while (object_idx != NO_DATA)
    {
        memcpy(node,&schedulerList->schedulerNode[object_idx],sizeof(tm_sched));

        _tm_tree_object_deactivate(NULL, tree, node, TM_OBJECT_SCHEDULER, &object_idx, &nb_connection, &input_connection);
    }

    return TM_QUEUE_NO_ERROR;
}

void tm_tree_print_tree(bcmcli_session *sess, tm_tree* tree)
{
    tm_queue_list            *queueList;
    tm_sched_list            *schedulerList;
    tm_input_info_list       *inputInfoList;
    tm_tree_inp_info_ptr_tlb *inputInfoPtr;
    tm_queue                 *queueData;
    tm_queue                 *queue;
    tm_sched                 *schedulerNode;
    tm_sched                 *node;
    tm_input_info            *inputInfo;
    tm_input_info            *info;
    uint16_t                 *inp_info_ptr;
    uint16_t                 *nbQueue;
    uint16_t                 *nbQM;
    uint64_t                  occupancy;

    int nb,nbMax;
    int nbInput = 0;
    int i,j;

    if (tree == NULL)
    {
        bcmcli_print(sess, "\nTree: !!! Undefined !!!\n\n");
        return;
    }

    queueList     = &tree->queueList;
    schedulerList = &tree->schedulerList;
    inputInfoList = &tree->inputInfoList;
    inputInfoPtr  = &tree->inputInfoPtr;
    nbQueue       = queueList->nbQueue;
    nbQM          = queueList->nbQueueInt;

    /* Print tree identification parameters */
    bcmcli_print(sess, "\nTree: Identification parameters - [vport_id:type] = [ %3d : 0x%02x ]\n",tree->vport_id,tree->type);

    /* Print list of scheduler nodes */
    schedulerNode = schedulerList->schedulerNode;
    nb        = schedulerList->nbNode;
    nbMax     = schedulerList->nbNodeMax;
    bcmcli_print(sess, "\nTree: Scheduler node list - [nbNode :nbNodeMax] = [ %5d : %5d ]\n",schedulerList->nbNode,schedulerList->nbNodeMax);
    for (i=0;i<nbMax;i++)
    {
        node = &schedulerNode[i];
        if (node->db_nodeId != NO_DATA)
        {
            bcmcli_print(sess, "Node [idx:dnId:typ:nId] = [ %5d 0x%7x 0x%2x %4d ] [#hp:pIdx:ifP[0:1]] = [ %3d %5d : %5d %5d ] - [c|e][ifP:nIdx:RLen:max:inc] = [ %5d %5d : 0x%2x %5d %5d | %5d %5d : 0x%2x %5d %5d ] - [st:cfg:iQ:iR] = 0x[%2x %2x %8x %8x]\n",
                    i,node->db_nodeId,node->type,node->nodeId,node->hp_num,node->next_nodeIdx,node->inp_info_ptr[0],node->inp_info_ptr[1],
                    node->cir_cfg.inp_info_ptr,node->cir_cfg.next_inp_idx,node->cir_cfg.rl_cfg.enable_exp,node->cir_cfg.rl_cfg.max,node->cir_cfg.rl_cfg.delta_inc,
                    node->eir_cfg.inp_info_ptr,node->eir_cfg.next_inp_idx,node->eir_cfg.rl_cfg.enable_exp,node->eir_cfg.rl_cfg.max,node->eir_cfg.rl_cfg.delta_inc,
                    node->state,node->config,node->input_type,node->input_rl_enable);
            nbInput++;
        }
    }
    if (nbInput!=nb)
        bcmcli_print(sess, "ALARM: Discrepancy in number of nodes - #node = %3d <> Effective #node = %3d\n",nb,nbInput);

    /* Print list of InputInfo entry */
    nbInput   = 0;
    inputInfo = inputInfoList->inputInfo;
    nb        = inputInfoList->nbInput;
    nbMax     = inputInfoList->nbInputMax;
    bcmcli_print(sess, "\nTree: InputInfo list      - [nbInput:nbInputMax:       ] = [ %5d : %5d ]\n",nb,nbMax);
    for (i=0;i<nbMax;i++)
    {
        info = &inputInfo[i];
        if (info->object_idx != NO_DATA)
        {
            bcmcli_print(sess, "InputInfo[idx:object_idx:dwrr_inc] = [ %4d 0x%1x|%5d %5d ]\n",i,((info->object_idx>>14)&0x3),(info->object_idx&TM_INPUT_INFO_IDX_MASK),info->dwrr_delta_inc);
            nbInput++;
        }
    }
    if (nbInput!=nb)
        bcmcli_print(sess, "ALARM: Discrepancy in number of InputInfo entry - #entry = %3d <> Effective #entry = %3d\n",nb,nbInput);

    /* Print extra InputInfo pointer list */
    nbInput      = 0;
    nb           = inputInfoPtr->nb32InpPtrSeg;
    occupancy    = inputInfoPtr->occupancy;
    inp_info_ptr = inputInfoPtr->inp_info_ptr;
    bcmcli_print(sess, "\nTree: InputInfo extra pointer list      - [nb32PtrSegment:occupancy] = [ %2d : 0x%8x %8x ]\n",nb,(uint32_t)((occupancy>>32)&0xFFFFFFFF),(uint32_t)(occupancy&0xFFFFFFFF));
    for (i=0;i<64;i++)
    {
        if (occupancy&0x1)
        {
            for (j=0;j<32;j++)
            {
                if (*inp_info_ptr != NO_DATA)
                    bcmcli_print(sess, "InputInfoPtr[ %2d : %4d ] = %5d\n",i,(i*32+j),*inp_info_ptr);
                inp_info_ptr++;
            }
            nbInput++;
        }
        else
            inp_info_ptr += 32;
        occupancy >>= 1;
    }

    /* Print list of QueueData entry */
    nbInput   = 0;
    queueData = queueList->queueData;
    nb        = nbQueue[0] + nbQueue[1];
    nbMax     = nbQM[0] + nbQM[1];
    bcmcli_print(sess, "\nTree: QueueData list      - QM0[nbQueue:nbMax] = [ %4d : %4d ] - QM1[nbQueue:nbMax] = [ %4d : %4d ]\n",nbQueue[0],nbQM[0],nbQueue[1],nbQM[1]);
    for (i=0,j=0;i<nbMax;i++,j++)
    {
        if (i == queueList->nbQueueInt[0])
            j = queueList->nbQueueMax[0];
        queue = &queueData[i];
        if (queue->db_queueId != NO_DATA)
        {
            bcmcli_print(sess, "Queue[idx: hw:dqId:Qset] = [ %4d %4d 0x%8x 0x%4x ] - [parIdx] = [ %5d ] - [cir][infP:nextIdx:RLen:max:inc] = [ %5d %5d : 0x%2x %5d %5d ] - [state:cfg] = 0x[ %2x %2x ] #flow = %2d]\n",
                  i,j,queue->db_queueId,queue->queue_set_cfg,queue->next_nodeIdx,
                  queue->out_cfg.inp_info_ptr,queue->out_cfg.next_inp_idx,queue->out_cfg.rl_cfg.enable_exp,queue->out_cfg.rl_cfg.max,queue->out_cfg.rl_cfg.delta_inc,queue->state,queue->config,queue->connected_count);
            nbInput++;
        }
    }
    if (nbInput!=nb)
        bcmcli_print(sess, "ALARM: Discrepancy in number of QueueData entry - #entry = %3d <> Effective #entry = %3d\n",nb,nbInput);

    bcmcli_print(sess, "\n");
}

#ifndef ONU
void tm_tree_print_queue_path(bcmcli_session *sess, bcmolt_vport_id_e vport_id, uint16_t queue_idx_hw)
{
    tm_hw_info    *hw_info    = tm_tree_get_hw_info_by_vport_id(vport_id);
    tm_tree       *tree_phy   = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE );
    tm_tree       *tree       = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    if (hw_info == NULL)
    {
        bcmcli_print(sess, "! ERROR no HW info associated with specified tree\n");
        return;
    }
    if (tree == NULL)
    {
        bcmcli_print(sess, "! ERROR no tree available - tree[vport_id=%3d] == NULL\n",vport_id);
        return;
    }

    tm_queue_list   *queueList  = &tree->queueList;
    uint16_t         queue_idx  = tm_queue_hw_idx_to_idx(queueList, queue_idx_hw);
    uint8_t          global_state;
    tm_shared_params shared_params[2];

    if (queue_idx == NO_DATA)
    {
        bcmcli_print(sess, "! ERROR Queue not present in tree - queue_idx_hw = %5d  tree[vport_id=%3d] nbQueueInt[DS:US] = [%5d:%5d] nbQueueMax[DS:US] = [%5d:%5d]\n",
                     queue_idx_hw,vport_id,queueList->nbQueueInt[QM_DS],queueList->nbQueueInt[QM_US],queueList->nbQueueMax[QM_DS],queueList->nbQueueMax[QM_US]);
        return;
    }

    uint8_t        qm_id           = get_qm_id(queueList, queue_idx);
    uint32_t       global_qm_q_idx = tm_queue_idx_to_local_qm_q_idx(queueList, queue_idx) + hw_info->queue_qm_base_address[qm_id];

    bcmcli_print(sess, "\n-------------------\n");
    bcmcli_print(sess, "Queue configuration\n");
    bcmcli_print(sess, "-------------------\n");
    bcmcli_print(sess, "Queue index         = %d\n", queue_idx);
    bcmcli_print(sess, "Queue index HW      = %d\n", queue_idx_hw);
    bcmcli_print(sess, "Global QM queue idx = %d\n", global_qm_q_idx);
    bcmcli_print(sess, "QM = %d (%s)\n", qm_id, (qm_id == QM_DS) ? "QM_DS" : "QM_US");
    bcmcli_print(sess, "QM queue base offset = %d\n", hw_info->queue_qm_base_address[qm_id]);
    bcmcli_print(sess, "DS queues offset     = %d\n", tree->queueList.nbQueueMax[QM_DS]);
    bcmcli_print(sess, "Tree type 0x%02x (is_ds=%1d)\n", tree->type, tree->type & TM_TREE_TYPE_DS);

    gsu_queue_data_t queue_data = {};
    tm_queue        *queue      = &queueList->queueData[queue_idx];
    drv_gsu_get_mem_entry(hw_info->queue_data_base_address, queue_idx_hw*sizeof(queue_data), sizeof(queue_data), (uint8_t*) &queue_data);

    if (queue->state & TM_OBJECT_STATE_IMPLICIT_CREATION_BIT)
    {
        tm_tree_get_object_shared_params(tree_phy, VPORT_ID_NONE, queue_idx_hw, TM_OBJECT_QUEUE, shared_params);
        global_state = shared_params[0].state;
    }
    else
        global_state = queue->state;

    if (((queue_data.node_id != queue->next_nodeId) && (global_state & TM_OBJECT_STATE_ACTIVE_BIT))
        || ((queue_data.node_id != 0) && ((global_state & TM_OBJECT_STATE_ACTIVE_BIT) == 0)))
    {
        bcmcli_print(sess, "! ERROR queue_data.node_id %d != queue->next_nodeId %d (state(global) = 0x%x(0x%2x))\n", queue_data.node_id, queue->next_nodeId, queue->state, global_state);
        return;
    }
    if (((queue_data.port_ix != queue->out_cfg.next_inp_idx) && (global_state & TM_OBJECT_STATE_ACTIVE_BIT))
           || ((queue_data.port_ix != 0) && ((global_state & TM_OBJECT_STATE_ACTIVE_BIT) == 0)))
    {
        bcmcli_print(sess, "! ERROR queue_data.port_ix %d != queue->next_inp_idx %d\n", queue_data.port_ix, queue->out_cfg.next_inp_idx);
        return;
    }

    bcmcli_print(sess, "queue_set_cfg        = 0x%4x\n", queue->queue_set_cfg);
    bcmcli_print(sess, "db_queueId           = 0x%8x\n", queue->db_queueId);
    bcmcli_print(sess, "next_nodeId          = %d (index = %d)\n", queue->next_nodeId, queue->next_nodeIdx);
    bcmcli_print(sess, "state(global)        = 0x%2x(0x%2x) (active: %d configured: %d created(imp|exp): %1d|%1d)\n", queue->state, global_state, (queue->state&0x2)>>1, (queue->state&0x1), (queue->state&0x8)>>3, (queue->state&0x4)>>2);
    bcmcli_print(sess, "connected_count      = %d\n", queue->connected_count);
    bcmcli_print(sess, "config               = 0x%2x (aqm: %d reset_pd_fifo: %d)\n",queue->config, (queue->config&0x1), (queue->config&0x2)>>1);
    bcmcli_print(sess, "peak_rate            = %d\n", queue->peak_rate);
    bcmcli_print(sess, "OUT cfg inp_info_ptr = %d\n", queue->out_cfg.inp_info_ptr);
    bcmcli_print(sess, "        next_inp_idx = %d\n", queue->out_cfg.next_inp_idx);
    bcmcli_print(sess, "        enable_exp   = %d\n", queue->out_cfg.rl_cfg.enable_exp);
    bcmcli_print(sess, "        max          = %d\n", queue->out_cfg.rl_cfg.max);
    bcmcli_print(sess, "        delta_inc    = %d\n", queue->out_cfg.rl_cfg.delta_inc);

    bcmcli_print(sess, "\nQUEUE DATA\n");
    bcmcli_print(sess, "----------\n");
    drv_gsu_print_queue_data_entry(sess, hw_info->queue_data_base_address, queue_idx_hw);

    bcmcli_print(sess, "\nINPUT INFO\n");
    bcmcli_print(sess, "----------\n");
    uint16_t input_info_index = queue->out_cfg.inp_info_ptr;
    gsu_input_info_t gsu_input_info = {};
    drv_gsu_print_input_info_entry(sess, hw_info->input_info_base_address, input_info_index);
    drv_gsu_get_mem_entry(hw_info->input_info_base_address, input_info_index*sizeof(gsu_input_info), sizeof(gsu_input_info), (uint8_t*) &gsu_input_info);

    if (((gsu_input_info.queue_index != queue_idx_hw) && (global_state & TM_OBJECT_STATE_ACTIVE_BIT))
           || ((gsu_input_info.queue_index != 0) && ((global_state & TM_OBJECT_STATE_ACTIVE_BIT) == 0)))
    {
        bcmcli_print(sess, "! ERROR input_info.queue_index %d != queue_idx_hw %d\n", gsu_input_info.queue_index, queue_idx_hw);
        return;
    }

    tm_input_info_list *inputInfoList = &tree->inputInfoList;
    tm_input_info *q_input_info = &inputInfoList->inputInfo[input_info_index];
    uint16_t object_idx = q_input_info->object_idx;
    uint16_t object_index = object_idx & TM_INPUT_INFO_IDX_MASK;
    if (object_idx != NO_DATA)
        bcmcli_print(sess, "Internal input info: log2rate=%d api_weight=%d dwrr_delta_inc=%d object_idx=%d (%s|%s index: %d)\n", q_input_info->log2_rate, q_input_info->api_weight, q_input_info->dwrr_delta_inc, object_idx, (object_idx&TM_INPUT_INFO_SCHEDULER) ? "SCHED" : "QUEUE", (object_idx&TM_INPUT_INFO_EIR_OUTPUT) ? "EIR" : "CIR", object_index);

    bcmcli_print(sess, "\nHW CONFIG\n");
    bcmcli_print(sess, "---------\n");

    qm_q_context q_context = {};
    bcmolt_drv_qm_q_context_get(qm_id, global_qm_q_idx, &q_context);
    bcmcli_print(sess, "Queue context :\n");
    bcmcli_print(sess, "  wred_profile          = %d\n",q_context.wred_profile);
    bcmcli_print(sess, "  copy_dec_profile      = %d\n",q_context.copy_dec_profile);
    bcmcli_print(sess, "  fpm_ug_or_bufmng      = %d\n",q_context.fpm_ug_or_bufmng);
    bcmcli_print(sess, "  exclusive_priority    = %d\n",q_context.exclusive_priority);
    bcmcli_print(sess, "  res_profile           = %d\n",q_context.res_profile);
    bcmcli_print(sess, "  timestamp_res_profile = %d\n",q_context.timestamp_res_profile);
    bcmcli_print(sess, "  aggregation_profile   = %d\n",q_context.aggregation_profile);
    bcmcli_print(sess, "  ddr_copy_disable      = %d\n",q_context.ddr_copy_disable);
    bcmcli_print(sess, "  aggregation_disable   = %d\n",q_context.aggregation_disable);
    bcmcli_print(sess, "  spare_room_1          = %d\n",q_context.spare_room_1);

    /* Loop on the tree hierarchy to report all scheduler connected to this queue */
    tm_sched_list *schedulerList = &tree->schedulerList;
    uint16_t node_id = queue_data.node_id;
    uint16_t node_idx = queue->next_nodeIdx;
    uint8_t tree_level = 0;

    while ((node_idx != NO_DATA) && (queue->out_cfg.next_inp_idx != NO_DATA))
    {
        tm_sched *node = &schedulerList->schedulerNode[node_idx];
        node_id = node->nodeId;
        int node_type = (node->type&TYPE_MASK);
        int is_generic_node = ((node->state&TM_OBJECT_STATE_GENERIC_TYPE_BIT) != 0);
        int is_root_node = node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT);
        int reserved_input_info_location = 0;
        if (node_type == REDUCED_NODE)
            reserved_input_info_location = ((node->type>>INP_PTR1_SIZE_SHIFT)&INP_PTR1_SIZE_MASK);
        if (node_type == REGULAR_NODE)
            reserved_input_info_location = (((node->type>>INP_PTR1_SIZE_SHIFT)&INP_PTR1_SIZE_MASK) == 1) ? 4 :
                                           ((((node->type>>INP_PTR1_SIZE_SHIFT)&INP_PTR1_SIZE_MASK) == 2) ? 12 :
                                           ((((node->type>>INP_PTR1_SIZE_SHIFT)&INP_PTR1_SIZE_MASK) == 3) ? 28 : 0));
        bcmcli_print(sess, "\n---------------------------------------------\n");
        bcmcli_print(sess, "Scheduler (level %d = %s) configuration\n",tree_level, (tree_level == 0) ? "LEAF_NODE" : (is_root_node ? "ROOT_NODE" : "NODE"));
        bcmcli_print(sess, "---------------------------------------------\n");
        bcmcli_print(sess, "type                 = 0x%2x (%s) - generic ? %d\n", node_type, (node_type == 0) ? "REDUCED" : ((node_type == 1) ? "REGULAR" : ((node_type == 2) ? "WIDE" : "ULTRA_WIDE")),is_generic_node);
        if ((node_type == REGULAR_NODE)||(node_type == REDUCED_NODE))
        {
            bcmcli_print(sess, "reserved input info location = %d\n", reserved_input_info_location);
        }
        bcmcli_print(sess, "db node_id           = 0x%8x\n", node->db_nodeId);
        bcmcli_print(sess, "node_id              = %d\n", node->nodeId);
        if ((tree_level == 0) && (queue_data.node_id != node->nodeId) && (global_state & TM_OBJECT_STATE_ACTIVE_BIT))
        {
            bcmcli_print(sess, "! ERROR queue_data.node_id %d != node->nodeId %d\n", queue_data.node_id, node->nodeId);
            return;
        }
        bcmcli_print(sess, "next node_id         = %d (index = %d)\n",node->next_nodeId,node->next_nodeIdx);
        bcmcli_print(sess, "state                = 0x%02x (created(imp|exp): %1d|%1d active: %d configured: %d user level: %d group cfg: %d => %s)\n", node->state, (node->state&0x8)>>3, (node->state&0x4)>>2, (node->state&0x2)>>1, (node->state&0x1), (node->state>>5)&0x1,
                     (node->config & TM_SCHED_CONFIG_GROUP_MASK)>>6, ((node->config&TM_SCHED_CONFIG_GROUP_MASK) == TM_SCHED_CONFIG_GROUP_COMPACT) ? "COMPACT" : (((node->config&TM_SCHED_CONFIG_GROUP_MASK) == TM_SCHED_CONFIG_GROUP_STATIC) ? "STATIC" : "NO_SELECTION"));
        bcmcli_print(sess, "input_info_ptr[0/1]  = %d/%d\n", node->inp_info_ptr[0], node->inp_info_ptr[1]);
        bcmcli_print(sess, "config               = 0x%x (last_node: %d pfc_enable: %d service cir_eir_coupling: %d shift_high_prio: %1d)\n", node->config, (node->config&0x1), (node->config&0x2)>>1, (node->config&0x4)>>2, (node->config>>TM_SCHED_CONFIG_SHIFT_PRIORITY_BIT)&0x1);
        bcmcli_print(sess, "pofc_bitmap          = %d\n", node->pofc_bitmap);
        bcmcli_print(sess, "hp_num               = %d\n", node->hp_num);
        bcmcli_print(sess, "input_type           = 0x%08x\n", node->input_type);
        bcmcli_print(sess, "input_rl_enable      = 0x%08x\n", node->input_rl_enable);
        bcmcli_print(sess, "connected_count      = %d\n", node->connected_count);
        bcmcli_print(sess, "rates ref            = %d / %d\n", node->rate[0][0], node->rate[0][1]);
        bcmcli_print(sess, "      peak           = %d / %d\n", node->rate[1][0], node->rate[1][1]);
        if (node_type == REGULAR_NODE)
        {
            bcmcli_print(sess, "dwrr0_offset         = %d\n", node->group_cfg.dwrr0_offset);
            bcmcli_print(sess, "dwrr1_offset         = %d\n", node->group_cfg.dwrr1_offset);
            bcmcli_print(sess, "sp1_offset           = %d\n", node->group_cfg.sp1_offset);
            bcmcli_print(sess, "dwrr1_end            = %d\n", node->group_cfg.dwrr1_end);
        }
        bcmcli_print(sess, "CIR cfg inp_info_ptr = %d\n", node->cir_cfg.inp_info_ptr);
        bcmcli_print(sess, "        next_inp_idx = %d\n", node->cir_cfg.next_inp_idx);
        bcmcli_print(sess, "        enable_exp   = %d\n", node->cir_cfg.rl_cfg.enable_exp);
        bcmcli_print(sess, "        max          = %d\n", node->cir_cfg.rl_cfg.max);
        bcmcli_print(sess, "        delta_inc    = %d\n", node->cir_cfg.rl_cfg.delta_inc);
        bcmcli_print(sess, "EIR cfg inp_info_ptr = %d\n", node->eir_cfg.inp_info_ptr);
        bcmcli_print(sess, "        next_inp_idx = %d\n", node->eir_cfg.next_inp_idx);
        bcmcli_print(sess, "        enable_exp   = %d\n", node->eir_cfg.rl_cfg.enable_exp);
        bcmcli_print(sess, "        max          = %d\n", node->eir_cfg.rl_cfg.max);
        bcmcli_print(sess, "        delta_inc    = %d\n", node->eir_cfg.rl_cfg.delta_inc);

        uint16_t inpInfoIdx = node->inp_info_ptr[0];
        tm_input_info *input_info = &inputInfoList->inputInfo[inpInfoIdx];
        if (inpInfoIdx != NO_DATA)
        {
            bcmcli_print(sess, "\nINPUT INFO\n");
            bcmcli_print(sess, "----------\n");
            drv_gsu_print_input_info_entry(sess, hw_info->input_info_base_address, inpInfoIdx);
            object_idx = input_info->object_idx;
            object_index = object_idx & TM_INPUT_INFO_IDX_MASK;
            if (object_idx != NO_DATA)
                bcmcli_print(sess, "Internal input info[0]: log2rate=%d api_weight=%d dwrr_delta_inc=%d object_idx=%d (%s|%s index: %d)\n", input_info->log2_rate, input_info->api_weight, input_info->dwrr_delta_inc, object_idx, (object_idx&TM_INPUT_INFO_SCHEDULER) ? "SCHED" : "QUEUE", (object_idx&TM_INPUT_INFO_EIR_OUTPUT) ? "EIR" : "CIR", object_index);
            int i;
            int num_input_info = (node_type == REGULAR_NODE) ? 4 : ((node_type == REDUCED_NODE) ? reserved_input_info_location : 16);
            for (i = 1; i < num_input_info; i++)
            {
                inpInfoIdx++;
                drv_gsu_print_input_info_entry(sess, hw_info->input_info_base_address, inpInfoIdx);
                input_info = &inputInfoList->inputInfo[inpInfoIdx];
                object_idx = input_info->object_idx;
                object_index = object_idx & TM_INPUT_INFO_IDX_MASK;
                if (object_idx != NO_DATA)
                    bcmcli_print(sess, "Internal input info[%d]: log2rate=%d api_weight=%d dwrr_delta_inc=%d object_idx=%d (%s|%s index: %d)\n", i, input_info->log2_rate, input_info->api_weight, input_info->dwrr_delta_inc, object_idx, (object_idx&TM_INPUT_INFO_SCHEDULER) ? "SCHED" : "QUEUE", (object_idx&TM_INPUT_INFO_EIR_OUTPUT) ? "EIR" : "CIR", object_index);
            }
        }
        else
        {
            bcmcli_print(sess, "\nNO INPUT INFO\n");
            bcmcli_print(sess,   "-------------\n");
        }
        if ((node_type != REDUCED_NODE) && (node->inp_info_ptr[1] != NO_DATA))
        {
            inpInfoIdx = node->inp_info_ptr[1];
            bcmcli_print(sess, "\nnext INPUT INFO\n");
            bcmcli_print(sess, "---------------\n");
            drv_gsu_print_input_info_entry(sess, hw_info->input_info_base_address, inpInfoIdx);
            input_info = &inputInfoList->inputInfo[inpInfoIdx];
            object_idx = input_info->object_idx;
            object_index = object_idx & TM_INPUT_INFO_IDX_MASK;
            if (object_idx != NO_DATA)
                bcmcli_print(sess, "Internal input info: log2rate=%d api_weight=%d dwrr_delta_inc=%d object_idx=%d (%s|%s index: %d)\n", input_info->log2_rate, input_info->api_weight, input_info->dwrr_delta_inc, object_idx, (object_idx&TM_INPUT_INFO_SCHEDULER) ? "SCHED" : "QUEUE", (object_idx&TM_INPUT_INFO_EIR_OUTPUT) ? "EIR" : "CIR", object_index);
        }
        if (node->cir_cfg.inp_info_ptr != NO_DATA)
        {
            inpInfoIdx = node->cir_cfg.inp_info_ptr;
            bcmcli_print(sess, "\nINPUT INFO CIR\n");
            bcmcli_print(sess, "--------------\n");
            drv_gsu_print_input_info_entry(sess, hw_info->input_info_base_address, inpInfoIdx);
            input_info = &inputInfoList->inputInfo[inpInfoIdx];
            object_idx = input_info->object_idx;
            object_index = object_idx & TM_INPUT_INFO_IDX_MASK;
            if (object_idx != NO_DATA)
                bcmcli_print(sess, "Internal input info: log2rate=%d api_weight=%d dwrr_delta_inc=%d object_idx=%d (%s|%s index: %d)\n", input_info->log2_rate, input_info->api_weight, input_info->dwrr_delta_inc, object_idx, (object_idx&TM_INPUT_INFO_SCHEDULER) ? "SCHED" : "QUEUE", (object_idx&TM_INPUT_INFO_EIR_OUTPUT) ? "EIR" : "CIR", object_index);
        }
        if (node->eir_cfg.inp_info_ptr != NO_DATA)
        {
            bcmcli_print(sess, "\nINPUT INFO EIR\n");
            bcmcli_print(sess, "--------------\n");
            inpInfoIdx = node->eir_cfg.inp_info_ptr;
            drv_gsu_print_input_info_entry(sess, hw_info->input_info_base_address, inpInfoIdx);
            input_info = &inputInfoList->inputInfo[inpInfoIdx];
            object_idx = input_info->object_idx;
            object_index = object_idx & TM_INPUT_INFO_IDX_MASK;
            if (object_idx != NO_DATA)
                bcmcli_print(sess, "Internal input info: log2rate=%d api_weight=%d dwrr_delta_inc=%d object_idx=%d (%s|%s index: %d)\n", input_info->log2_rate, input_info->api_weight, input_info->dwrr_delta_inc, object_idx, (object_idx&TM_INPUT_INFO_SCHEDULER) ? "SCHED" : "QUEUE", (object_idx&TM_INPUT_INFO_EIR_OUTPUT) ? "EIR" : "CIR", object_index);
        }

        bcmcli_print(sess, "\nNODE CONTEXT\n");
        bcmcli_print(sess, "------------\n");
        drv_gsu_print_sched_context_entry(sess, hw_info->node_context_base_address, node_id, node_type);
        bcmcli_print(sess, "\nNODE MASK\n");
        bcmcli_print(sess, "---------\n");
        drv_gsu_print_node_mask_entry(sess, hw_info->node_mask_base_address, node_id);

        tree_level++;

        if (tree_level > 10)
        {
            bcmcli_print(sess, "! ERROR endless loop\n");
            return;
        }

        node_idx = (node->config & (1<<TM_SCHED_CONFIG_LAST_NODE_BIT)) ? NO_DATA : node->next_nodeIdx;
    }
}
#endif

uint16_t tm_tree_get_allocated_queues(bcmolt_vport_id_e vport_id, int qm_id)
{
    tm_tree *tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    return tree->allocated_queues[qm_id];
}

uint16_t tm_tree_get_available_queues(bcmolt_vport_id_e vport_id, int qm_id)
{
    tm_tree *tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    return tree->available_queues[qm_id];
}

uint16_t tm_tree_update_available_queues(bcmolt_vport_id_e vport_id, int qm_id, int delta)
{
    tm_tree *tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    tree->available_queues[qm_id] = MAX(0, tree->available_queues[qm_id] + delta);

    return tree->available_queues[qm_id];
}

uint32_t tm_tree_get_global_qm_q_base(bcmolt_vport_id_e vport_id, int qm_id)
{
    tm_hw_info *hw_info = tm_tree_get_hw_info_by_vport_id(vport_id);

    return (hw_info ? hw_info->queue_qm_base_address[qm_id] : NO_DATA);
}

#ifndef ONU
bcmos_errno tm_tree_get_rdp_tm_queue_key_from_local_q_idx(bcmolt_vport_id_e vport_id, int qm_id, int local_qm_q_idx, bcmolt_rdp_tm_queue_key *rdp_tm_queue_key)
{
    tm_tree          *tree            = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    if (tree == NULL)
        return BCM_ERR_PARM;

    tm_queue_list    *queueList       = &tree->queueList;
    uint16_t          queue_idx       = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);
    tm_queue         *queue           = &queueList->queueData[queue_idx];

    if(queue->db_queueId == NO_DATA)
        return BCM_ERR_PARM;

    rdp_tm_queue_key->port_type = data_path_vport_port_type_get(vport_id);
    rdp_tm_queue_key->port_index = data_path_vport_port_index_get(vport_id);
    rdp_tm_queue_key->tm_sched_node_id    = TM_QUEUE_GET_PARENT_NODE_ID(queue->db_queueId);
    rdp_tm_queue_key->tm_sched_subnode_id = TM_QUEUE_GET_PARENT_SUBNODE_ID(queue->db_queueId);
    rdp_tm_queue_key->queue_id            = TM_QUEUE_GET_QUEUE_ID(queue->db_queueId);

    return BCM_ERR_OK;
}

#ifdef DBG_PRINT_TREE_FLAT_MEM
static void _write_to_file(bcmcli_session *sess, FILE *file, uint8_t *data, int size, int line_size)
{
    int i = 0;

    if (line_size <= 0) line_size = 128;

    while (size)
    {
        tm_tree_dbg_print(sess,file,"%02x",*data);
        data++;
        size--;
        i++;
        if (i == line_size)
        {
            tm_tree_dbg_print(sess,file,"\n");
            i = 0;
        }
    }

    if (i != 0)
        tm_tree_dbg_print(sess,file,"\n");
}
#endif
#endif

char TRUE_STR[6]  = "TRUE";
char FALSE_STR[6] = "FALSE";

#ifndef DBG_PRINT_TREE_FLAT_MEM
static void _write_to_file_tree_settings(bcmcli_session *sess, FILE *file, tm_tree *tree)
{
    tm_tree_dbg_print(sess,file,"vport_id                             : %d\n",tree->vport_id);
    tm_tree_dbg_print(sess,file,"type                                 : 0x%02x\n",tree->type);
    tm_tree_dbg_print(sess,file,"profile_id                           : %d\n",tree->profile_id);
    tm_tree_dbg_print(sess,file,"multi_root                           : %d\n",tree->multi_root);
    tm_tree_dbg_print(sess,file,"root_node_nb/idx                     : %d\n",tree->root_node_idx);
    tm_tree_dbg_print(sess,file,"port_speed                           : %d\n",tree->port_speed);
    tm_tree_dbg_print(sess,file,"target_pd_size                       : %d\n",tree->target_pd_size);
    tm_tree_dbg_print(sess,file,"packet_overhead[2]                   : [ %5d %5d ]\n",tree->packet_overhead[0],tree->packet_overhead[1]);
    tm_tree_dbg_print(sess,file,"log_id                               : %22s\n",tree->log_id.name);
    tm_tree_dbg_print(sess,file,"allocated_queues[2]                  : [ %5d %5d ]\n",tree->allocated_queues[0],tree->allocated_queues[1]);
    tm_tree_dbg_print(sess,file,"available_queues[2]                  : [ %5d %5d ]\n",tree->available_queues[0],tree->available_queues[1]);
    tm_tree_dbg_print(sess,file,"int_object_list                      : 0x%8x\n",(uint32_t)(((uint64_t)(tree->int_object_list)>> 0)&0xFFFFFFFF));
    tm_tree_dbg_print(sess,file,"hw_object_list                       : 0x%8x\n",(uint32_t)(((uint64_t)(tree->hw_object_list)>> 0)&0xFFFFFFFF));
}

static void _write_to_file_hw_info(bcmcli_session *sess, FILE *file, tm_hw_info *hw_info)
{
    tm_tree_dbg_print(sess,file,"rnr_base_q_qm_ds                     : %d\n",hw_info->rnr_base_q_qm_ds);
    tm_tree_dbg_print(sess,file,"pd_fifo_base_offset_qm_ds            : %d\n",hw_info->pd_fifo_base_offset_qm_ds);
    tm_tree_dbg_print(sess,file,"pd_fifo_size                         : %d\n",hw_info->pd_fifo_size);
    tm_tree_dbg_print(sess,file,"rnr_tx_pd_array_size                 : %d\n",hw_info->rnr_tx_pd_array_size);
    tm_tree_dbg_print(sess,file,"bbh_tx_chan_idx                      : %d\n",hw_info->bbh_tx_chan_idx);
    tm_tree_dbg_print(sess,file,"bbh_tx_local_port_id                 : %d\n",hw_info->bbh_tx_local_port_id);
    tm_tree_dbg_print(sess,file,"gsu_idx                              : %d\n",hw_info->gsu_idx);
    tm_tree_dbg_print(sess,file,"egress_idx                           : %d\n",hw_info->egress_idx);
    tm_tree_dbg_print(sess,file,"pd_fifo_mem_grouping                 : %d\n",hw_info->pd_fifo_mem_grouping);
    tm_tree_dbg_print(sess,file,"queue_qm_base_address[QM_DS]         : 0x%08x\n",hw_info->queue_qm_base_address[QM_DS]);
    tm_tree_dbg_print(sess,file,"queue_qm_base_address[QM_US]         : 0x%08x\n",hw_info->queue_qm_base_address[QM_US]);
    tm_tree_dbg_print(sess,file,"node_context_base_address            : 0x%08zx\n",hw_info->node_context_base_address);
    tm_tree_dbg_print(sess,file,"input_info_base_address              : 0x%08zx\n",hw_info->input_info_base_address);
    tm_tree_dbg_print(sess,file,"queue_data_base_address              : 0x%08zx\n",hw_info->queue_data_base_address);
    tm_tree_dbg_print(sess,file,"node_mask_base_address               : 0x%08zx\n",hw_info->node_mask_base_address);
}

static void _write_to_file_bitmap(bcmcli_session *sess, FILE *file, uint8_t *bitmap, int size, char *str, int log_byte_per_line)
{
    int                 i;
    int                 nb_space;
    int                 byte_per_line;
    uint32_t            mask;

    log_byte_per_line = MAX(2,log_byte_per_line);
    byte_per_line     = (1 << log_byte_per_line);
    mask              = byte_per_line - 1;

    nb_space = (size & mask) ? byte_per_line - (size & mask) : 0;
    size    += nb_space;
    bitmap  += size - 1;

    /* Print title line */
    tm_tree_dbg_print(sess,file,"%s         : 0x%08x %08x\n",str,(uint32_t)(((uint64_t)bitmap >> 32) & 0xFFFFFFFF),(uint32_t)((uint64_t)bitmap & 0xFFFFFFFF));
    tm_tree_dbg_print(sess,file,"%s         :",str);
    i = byte_per_line;
    while (i > 0)
    {
        i -= 4;
        tm_tree_dbg_print(sess,file," %8d",i);
    }
    tm_tree_dbg_print(sess,file,"\n");

    /* Print bitmap */
    i = size;
    while (i > 0)
    {
      if ((i == size) || ((i & mask) == 0))
          tm_tree_dbg_print(sess,file,"%s[%4d]   : ",str,MAX(0,(i-byte_per_line)));
      if (nb_space)
      {
          tm_tree_dbg_print(sess,file,"  ");
          nb_space--;
      }
      else
        tm_tree_dbg_print(sess,file,"%02x",*bitmap);
      bitmap--;
      i--;
      if ((i & mask) == 0)
          tm_tree_dbg_print(sess,file,"\n");
      else if ((i & 0x3) == 0)
          tm_tree_dbg_print(sess,file," ");
    }
}

static void _write_to_file_occupancy_state(bcmcli_session *sess, FILE *file, tm_occupancy_state *occupancy_state, char *str, int log_byte_per_line)
{
    int                 size;
    uint8_t            *bitmap;
    char                field_name[15] = ".occupancy";
    char                label[40];

    tm_tree_dbg_print(sess,file,"%s.size              : %d\n",str,occupancy_state->size);
    tm_tree_dbg_print(sess,file,"%s.first_free_idx    : %d\n",str,occupancy_state->first_free_idx);
    tm_tree_dbg_print(sess,file,"%s.first_all_free_idx: %d\n",str,occupancy_state->first_all_free_idx);

    size     = ((occupancy_state->size + 31) >> 5) << 2;
    bitmap   = (uint8_t*)occupancy_state->occupancy;
    strcpy(label,str);
    strcat(label,field_name);
    _write_to_file_bitmap(sess,file,bitmap,size,label,log_byte_per_line);
}

static void _write_to_file_queue_list(bcmcli_session *sess, FILE *file, tm_queue_list *queue_list, uint8_t compact)
{
    int                 i,j;
    int                 size;
    tm_queue           *queue;
    char                occup_name[20];

    tm_tree_dbg_print(sess,file,"nbQueue[2]                           : [ %4d %4d ]\n",queue_list->nbQueue[0],queue_list->nbQueue[1]);
    tm_tree_dbg_print(sess,file,"nbQueueMax[2]                        : [ %4d %4d ]\n",queue_list->nbQueueMax[0],queue_list->nbQueueMax[1]);
    tm_tree_dbg_print(sess,file,"nbQueueInt[2]                        : [ %4d %4d ]\n",queue_list->nbQueueInt[0],queue_list->nbQueueInt[1]);
    for (i = 0; i < 2; i++)
    {
        tm_tree_dbg_print(sess,file,"free_segment_ptr[%1d][%2d]              : [ ",i,NB_QUEUE_SEG_TYPE);
        for (j = 0; j < NB_QUEUE_SEG_TYPE; j++)
            tm_tree_dbg_print(sess,file,"%5d ",queue_list->free_segment_ptr[i][j]);
        tm_tree_dbg_print(sess,file,"]\n");
    }
    tm_tree_dbg_print(sess,file,"largest_free_segment[%1d][%2d]          : [ %4d %4d ]\n",0,2,queue_list->largest_free_segment[0][0],queue_list->largest_free_segment[0][1]);
    tm_tree_dbg_print(sess,file,"largest_free_segment[%1d][%2d]          : [ %4d %4d ]\n",1,2,queue_list->largest_free_segment[1][0],queue_list->largest_free_segment[1][1]);

    tm_tree_dbg_print(sess,file,"\n");
    strcpy(occup_name,"occupancy_state[0]");
    _write_to_file_occupancy_state(sess,file,&queue_list->occupancy_state[0],occup_name,6);
    tm_tree_dbg_print(sess,file,"\n");
    strcpy(occup_name,"occupancy_state[1]");
    _write_to_file_occupancy_state(sess,file,&queue_list->occupancy_state[1],occup_name,6);

    queue = queue_list->queueData;
    size  = queue_list->nbQueueInt[0] + queue_list->nbQueueInt[1];
    tm_tree_dbg_print(sess,file,"\nqueue[ idx:  hw] :  ste    qSet  WredAqm        dbId   nIdx    nId  -   oPtr  inIdx  :  RLen  RLmax  RLinc  -   cfg #con   peakRate\n");
    for (i = 0, j = 0; i < size; i++, j++)
    {
        if (i == queue_list->nbQueueInt[0])
            j = queue_list->nbQueueMax[0];
        if ((compact == 0) || (queue->db_queueId != NO_DATA))
            tm_tree_dbg_print(sess,file,"queue[%4d:%4d] : 0x%02x  0x%04x     0x%02x  0x%08x  %5d  %5d  -  %5d  %5d  :  0x%02x  %5d  %5d  -  0x%02x  %3d  %9d\n",
                              i,j,queue->state,queue->queue_set_cfg,queue->wred_aqm_cfg, queue->db_queueId,queue->next_nodeIdx,queue->next_nodeId,
                              queue->out_cfg.inp_info_ptr,queue->out_cfg.next_inp_idx,queue->out_cfg.rl_cfg.enable_exp,queue->out_cfg.rl_cfg.max,queue->out_cfg.rl_cfg.delta_inc,
                              queue->config,queue->connected_count,queue->peak_rate);
        queue++;
    }
}

static void _write_to_file_sched_list(bcmcli_session *sess, FILE *file, tm_sched_list *sched_list, uint8_t compact)
{
    int       i;
    int       size;
    tm_sched *node;

    tm_tree_dbg_print(sess,file,"nbNode                               : %d\n",sched_list->nbNode);
    tm_tree_dbg_print(sess,file,"nbNodeMax                            : %d\n",sched_list->nbNodeMax);

    node = sched_list->schedulerNode;
    size = sched_list->nbNodeMax;
    tm_tree_dbg_print(sess,file,"\nnode [idx] :  ste        dbId     Id  -   nIdx    nId  -  type inPtr0 inPtr1  - #dw0 #dw1 -   cPtr  inIdx  :  RLen  RLmax  RLinc  -   ePtr  inIdx  :  RLen  RLmax  RLinc  -   cfg  pofc hp   inp_type  inp_rl_en  - #con                rate[ref]              rate[peak]  -      group_cfg\n");
    for (i = 0; i < size; i++)
    {
        if ((compact == 0) || (node->db_nodeId != NO_DATA))
            tm_tree_dbg_print(sess,file,"node [%3d] : 0x%02x  0x%08x  %5d  -  %5d  %5d  -  0x%02x  %5d  %5d  - %3d  %3d  -  %5d  %5d  :  0x%02x  %5d  %5d  -  %5d  %5d  :  0x%02x  %5d  %5d  -  0x%02x  0x%02x %2d 0x%08x 0x%08x  -  %3d  | %9d %9d | | %9d %9d |  -  | %3d %3d %3d %3d |\n",
                              i,node->state,node->db_nodeId,node->nodeId,node->next_nodeIdx,node->next_nodeId,node->type,node->inp_info_ptr[0],node->inp_info_ptr[1],node->dwrr_inp_count[0],node->dwrr_inp_count[1],
                              node->cir_cfg.inp_info_ptr,node->cir_cfg.next_inp_idx,node->cir_cfg.rl_cfg.enable_exp,node->cir_cfg.rl_cfg.max,node->cir_cfg.rl_cfg.delta_inc,
                              node->eir_cfg.inp_info_ptr,node->eir_cfg.next_inp_idx,node->eir_cfg.rl_cfg.enable_exp,node->eir_cfg.rl_cfg.max,node->eir_cfg.rl_cfg.delta_inc,
                              node->config,node->pofc_bitmap,node->hp_num,node->input_type,node->input_rl_enable,
                              node->connected_count,node->rate[0][0],node->rate[0][1],node->rate[1][0],node->rate[1][1],node->group_cfg.dwrr0_offset,node->group_cfg.sp1_offset,node->group_cfg.dwrr1_offset,node->group_cfg.dwrr1_end);
        node++;
    }
}

static void _write_to_file_sched_mem_status(bcmcli_session *sess, FILE *file, tm_tree_schedulerMem_status *sched_mem_status)
{
    int  i;
    char label[40];

    tm_tree_dbg_print(sess,file,"availUnitId[%2d]                      : [ ",NB_SCHED_SEG_TYPE);
    for (i = 0; i < NB_SCHED_SEG_TYPE; i++)
        tm_tree_dbg_print(sess,file,"%5d ",sched_mem_status->availUnitId[i]);
    tm_tree_dbg_print(sess,file,"]\n");
    tm_tree_dbg_print(sess,file,"availLength[%2d]                      : [ ",NB_SCHED_SEG_TYPE);
    for (i = 0; i < NB_SCHED_SEG_TYPE; i++)
        tm_tree_dbg_print(sess,file,"%5d ",sched_mem_status->availLength[i]);
    tm_tree_dbg_print(sess,file,"]\n");

    /* id_occupancy_state */
    tm_tree_dbg_print(sess,file,"\n");
    strcpy(label,"id_occupancy_state");
    _write_to_file_occupancy_state(sess,file,&sched_mem_status->id_occupancy_state,label,6);
}

static void _write_to_file_input_info_list(bcmcli_session *sess, FILE *file, tm_input_info_list *input_info_list, uint8_t compact)
{
    int            i;
    int            size;
    tm_input_info *input_info;

    tm_tree_dbg_print(sess,file,"nbInput                              : %d\n",input_info_list->nbInput);
    tm_tree_dbg_print(sess,file,"nbInputMax                           : %d\n",input_info_list->nbInputMax);

    input_info = input_info_list->inputInfo;
    size       = input_info_list->nbInputMax;
    tm_tree_dbg_print(sess,file,"\ninput_info[ idx] :  ste  lg2_rate  api_weight  dwrr_inc  object_idx\n");
    for (i = 0; i < size; i++)
    {
        if ((compact == 0) || (input_info->object_idx != NO_DATA))
            tm_tree_dbg_print(sess,file,"input_info[%4d] : 0x%02x        %2d       %5d     %5d      0x%04x\n",
                              i,input_info->state,input_info->log2_rate,input_info->api_weight,input_info->dwrr_delta_inc,input_info->object_idx);
        input_info++;
    }
}

static void _write_to_file_input_info_mem_status(bcmcli_session *sess, FILE *file, tm_tree_inputInfoMem_status *input_info_mem_status)
{
    int  i;
    int  size;
    char label[40];

    tm_tree_dbg_print(sess,file,"size                                 : %d\n",input_info_mem_status->size);
    tm_tree_dbg_print(sess,file,"freeInpPtr[%2d]                       : [ ",NB_INP4_SEG_TYPE);
    for (i = 0; i < NB_INP4_SEG_TYPE; i++)
        tm_tree_dbg_print(sess,file,"%5d ",input_info_mem_status->freeInpPtr[i]);
    tm_tree_dbg_print(sess,file,"]\n");
    tm_tree_dbg_print(sess,file,"end4inpPtr                           :   %5d\n",input_info_mem_status->end4inpPtr);

    /* status4inp */
    size = input_info_mem_status->size >> 2;
    strcpy(label,"status4inp                  ");
    _write_to_file_bitmap(sess,file,input_info_mem_status->status4inp,size,label,6);
}

static void _write_to_file_input_info_ptr_tbl(bcmcli_session *sess, FILE *file, tm_tree_inp_info_ptr_tlb *input_info_ptr_tbl, uint8_t compact)
{
    int       i,j;
    int       size;
    uint64_t  occupancy;
    uint16_t *input_info_ptr;

    tm_tree_dbg_print(sess,file,"nb32InpPtrSeg                        : %d\n",input_info_ptr_tbl->nb32InpPtrSeg);
#ifdef SIMULATION_BUILD
    tm_tree_dbg_print(sess,file,"occupancy                            : 0x%016lx\n",input_info_ptr_tbl->occupancy);
#else
    tm_tree_dbg_print(sess,file,"occupancy                            : 0x%016llx\n",input_info_ptr_tbl->occupancy);
#endif

    input_info_ptr = input_info_ptr_tbl->inp_info_ptr;
    size           = input_info_ptr_tbl->nb32InpPtrSeg;
    occupancy      = input_info_ptr_tbl->occupancy;
    tm_tree_dbg_print(sess,file,"\n");
    for (i = 0; i < size; i++)
    {
        if ((compact == 0) || ((occupancy & 0x1) == 1))
        {
            for (j = 0; j < 32; j++)
                tm_tree_dbg_print(sess,file,"input_info_ptr[%2d][%2d] : %5d\n",i,j,*input_info_ptr++);
            tm_tree_dbg_print(sess,file,"\n");
        }
        else
            input_info_ptr += 32;

        occupancy >>= 1;
    }
}
#endif

void tm_tree_print_tree_full_struct(bcmcli_session *sess, tm_tree* tree, int file_idx, uint8_t compact)
{
    char        str_idx[10];
    char        file_name[100] = "tree_data_";
    FILE       *tree_file;
    tm_hw_info *hw_info;
#ifdef DBG_PRINT_TREE_FLAT_MEM
    int         size;
    int         nb;
#endif

    if (tree == NULL)
    {
        bcmcli_print(sess, "\nTree: !!! Undefined !!!\n\n");
        return;
    }

    /* Build file name and open it in write access */
    if (file_idx)
    {
        sprintf(str_idx,"%d",file_idx);
        strcat(file_name,str_idx);
        tree_file = fopen(file_name,"w");
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , tree->log_id, "file_idx = %3d : Tree identification parameters - [vport_id:type] = [ %3d : 0x%02x ]\n", file_idx, tree->vport_id, tree->type);
    }
    else
        tree_file = NULL;

    tm_tree_dbg_print(sess,tree_file,"file_idx = %3d : Tree identification parameters - [vport_id:type] = [ %3d : 0x%02x ]\n", file_idx, tree->vport_id, tree->type);

    tm_tree_dbg_print(sess,tree_file,"\nTree hw_info:\n");
    tm_tree_dbg_print(sess,tree_file,"-------------\n");
    hw_info = tm_tree_get_hw_info(tree);
    if (hw_info != NULL)
        _write_to_file_hw_info(sess, tree_file, hw_info);
    else
        tm_tree_dbg_print(sess,tree_file,"Not associated to physical port\n");

    tm_tree_dbg_print(sess,tree_file,"\nTree settings:\n");
    tm_tree_dbg_print(sess,tree_file,"--------------\n");
#ifdef DBG_PRINT_TREE_FLAT_MEM
    size = (int)((uint64_t)(&tree->queueList) - (uint64_t)tree);
    _write_to_file(sess,tree_file,(uint8_t*)tree,size,0);
#else
    _write_to_file_tree_settings(sess,tree_file,tree);
#endif

    tm_tree_dbg_print(sess,tree_file,"\nTree queueList:\n");
    tm_tree_dbg_print(sess,tree_file,"---------------\n");
#ifdef DBG_PRINT_TREE_FLAT_MEM
    _write_to_file(sess,tree_file,(uint8_t*)&tree->queueList         ,sizeof(tm_queue_list),0);
    tm_tree_dbg_print(sess,tree_file,"\nTree queueList: queueData\n");
    tm_tree_dbg_print(sess,tree_file,"-------------------------\n");
    nb = tree->queueList.nbQueueInt[0] + tree->queueList.nbQueueInt[1];
    _write_to_file(sess,tree_file,(uint8_t*)tree->queueList.queueData,nb*sizeof(tm_queue),sizeof(tm_queue));
#else
    _write_to_file_queue_list(sess,tree_file,&tree->queueList,compact);
#endif

    tm_tree_dbg_print(sess,tree_file,"\nTree schedulerList:\n");
    tm_tree_dbg_print(sess,tree_file,"-------------------\n");
#ifdef DBG_PRINT_TREE_FLAT_MEM
    _write_to_file(sess,tree_file,(uint8_t*)&tree->schedulerList     ,sizeof(tm_sched_list),0);
#else
    _write_to_file_sched_list(sess,tree_file,&tree->schedulerList,compact);
#endif

    tm_tree_dbg_print(sess,tree_file,"\nTree schedulerMemStatus:\n");
    tm_tree_dbg_print(sess,tree_file,"------------------------\n");
#ifdef DBG_PRINT_TREE_FLAT_MEM
    _write_to_file(sess,tree_file,(uint8_t*)&tree->schedulerMemStatus,sizeof(tm_tree_schedulerMem_status),0);
#else
    _write_to_file_sched_mem_status(sess,tree_file,&tree->schedulerMemStatus);
#endif

    tm_tree_dbg_print(sess,tree_file,"\nTree inputInfoList:\n");
    tm_tree_dbg_print(sess,tree_file,"-------------------\n");
#ifdef DBG_PRINT_TREE_FLAT_MEM
    _write_to_file(sess,tree_file,(uint8_t*)&tree->inputInfoList     ,sizeof(tm_input_info_list),0);
#else
    _write_to_file_input_info_list(sess,tree_file,&tree->inputInfoList,compact);
#endif

    tm_tree_dbg_print(sess,tree_file,"\nTree inputInfoStatus:\n");
    tm_tree_dbg_print(sess,tree_file,"---------------------\n");
#ifdef DBG_PRINT_TREE_FLAT_MEM
    _write_to_file(sess,tree_file,(uint8_t*)&tree->inputInfoStatus   ,sizeof(tm_tree_inputInfoMem_status),0);
#else
    _write_to_file_input_info_mem_status(sess,tree_file,&tree->inputInfoStatus);
#endif

    tm_tree_dbg_print(sess,tree_file,"\nTree inputInfoPtr:\n");
    tm_tree_dbg_print(sess,tree_file,"------------------\n");
#ifdef DBG_PRINT_TREE_FLAT_MEM
    _write_to_file(sess,tree_file,(uint8_t*)&tree->inputInfoPtr      ,sizeof(tm_tree_inp_info_ptr_tlb),0);
#else
    _write_to_file_input_info_ptr_tbl(sess,tree_file,&tree->inputInfoPtr,compact);
#endif

    if (tree_file)
        fclose(tree_file);
}

#ifndef ONU
void tm_tree_print_sched_context(bcmcli_session *sess, bcmolt_vport_id_e vport_id, int file_idx, uint16_t node_id)
{
    char      str_idx[10];
    char      file_name[100] = "sched_cntxt_";
    FILE     *sched_file;
    uint8_t   gsu_context[sizeof(gsu_context_ultra_wide_t)];  /* Scratch memory to store HW scheduler context */
    uint8_t  *data_addr      = gsu_context;
    uint8_t  *data;

    tm_hw_info *hw_info = tm_tree_get_hw_info_by_vport_id(vport_id);

    if (hw_info == NULL)
    {
        bcmcli_print(sess, "! ERROR - Function reserved to physical vport_id\n");
        return;
    }

    tm_tree                     *tree             = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_tree_schedulerMem_status *sched_mem_status = &tree->schedulerMemStatus;

    uint32_t  mem_base_addr = hw_info->node_context_base_address;
    uint32_t  mem_size      = sched_mem_status->id_occupancy_state.size << GSU_SCHED_CONTEXT_UNIT_LOG2;
    uint32_t  mem_offset;
    uint8_t   type;
    uint32_t *reserved;
    int       size;
    int       i;

    gsu_context_reduced_t            *node_cntxt_reduced    = (gsu_context_reduced_t*        )data_addr;
    gsu_context_regular_t            *node_cntxt_regular    = (gsu_context_regular_t*        )data_addr;
    gsu_context_wide_t               *node_cntxt_wide       = (gsu_context_wide_t*           )data_addr;
    gsu_context_ultra_wide_t         *node_cntxt_ultra_wide = (gsu_context_ultra_wide_t*     )data_addr;

    gsu_common_node_cfg_t            *node_cfg              = (gsu_common_node_cfg_t*        )data_addr;
    gsu_common_node_cfg_regular_t    *node_cfg_regular      = (gsu_common_node_cfg_regular_t*)data_addr;
    gsu_common_node_status_t         *node_sts;
    gsu_common_node_status_reduced_t *node_sts_reduced;

    gsu_common_node_status_t         *node_status[NB_NODE_TYPE] = {(gsu_common_node_status_t*)&node_cntxt_reduced->common_node_status,&node_cntxt_regular->common_node_status, &node_cntxt_wide->common_node_status, &node_cntxt_ultra_wide->common_node_status};
    cir_config_t                     *cir_config[NB_NODE_TYPE]  = {&node_cntxt_reduced->cir_cfg, &node_cntxt_regular->cir_cfg, &node_cntxt_wide->cir_cfg, &node_cntxt_ultra_wide->cir_cfg};
    eir_config_t                     *eir_config[NB_NODE_TYPE]  = {&node_cntxt_reduced->eir_cfg, &node_cntxt_regular->eir_cfg, &node_cntxt_wide->eir_cfg, &node_cntxt_ultra_wide->eir_cfg};
    cir_config_t                     *cir_cfg;
    eir_config_t                     *eir_cfg;

    /* Read the HW scheduler context */
    /* Type is unknown, so read byte blok corresponding to the larger scheduler and recast the data to the right scheduler type afterwards */
    mem_offset = node_id << GSU_SCHED_CONTEXT_UNIT_LOG2;
    size       = nodeSize[NB_NODE_TYPE - 1] << GSU_SCHED_CONTEXT_UNIT_LOG2;
    if ((mem_offset + size) > mem_size)
    {
        size = mem_size - mem_offset;
        if (size < (nodeSize[0] << GSU_SCHED_CONTEXT_UNIT_LOG2))
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_print_sched_context: node_id = %d (addr=%d) incompatible with scheduler context size = %d\n",node_id,mem_offset,mem_size);
            return;
        }
    }
    drv_gsu_get_mem_entry(mem_base_addr, mem_offset, size, data_addr);

    type = node_cfg->node_type & TYPE_MASK;
    if (size < (nodeSize[type] << GSU_SCHED_CONTEXT_UNIT_LOG2))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, tree->log_id, "tm_tree_print_sched_context: node[id:type] = [ %d : %d ] incompatible with available mem size - size[node:avail] = [ %d : %d ] scheduler context size = %d\n",node_id,type,nodeSize[type]<<GSU_SCHED_CONTEXT_UNIT_LOG2,size,mem_size);
        return;
    }

    /* Build file name and open it in write access */
    if (file_idx)
    {
        sprintf(str_idx,"%d",file_idx);
        strcat(file_name,str_idx);
        sched_file = fopen(file_name,"w");
    }
    else
        sched_file = NULL;

    tm_tree_dbg_print(sess,sched_file,"file_idx = %3d  -  node_id = %5d\n",file_idx,node_id);

    tm_tree_dbg_print(sess,sched_file,"\nScheduler context config:\n");
    tm_tree_dbg_print(sess,sched_file,"-------------------------\n");
    tm_tree_dbg_print(sess,sched_file,"next_node_ptr                        : %d\n",node_cfg->next_node_ptr);
    tm_tree_dbg_print(sess,sched_file,"node_type                            : %d\n",node_cfg->node_type);
    tm_tree_dbg_print(sess,sched_file,"q_info_base_addr                     : %d\n",node_cfg->q_info_base_addr);
    tm_tree_dbg_print(sess,sched_file,"last_node                            : %d\n",node_cfg->last_node);
    if (type == REGULAR_NODE)
        tm_tree_dbg_print(sess,sched_file,"sp1_enabled                          : %d\n",node_cfg_regular->sp1_enabled);
    else
        tm_tree_dbg_print(sess,sched_file,"reserved1                            : %d\n",node_cfg->reserved1);
    tm_tree_dbg_print(sess,sched_file,"\n");

    tm_tree_dbg_print(sess,sched_file,"cir_rl_exp                           : %d\n",node_cfg->cir_rl_exp);
    tm_tree_dbg_print(sess,sched_file,"eir_rl_exp                           : %d\n",node_cfg->eir_rl_exp);
    if (type == REGULAR_NODE)
    {
        tm_tree_dbg_print(sess,sched_file,"sp1_offset                           : %d\n",node_cfg_regular->sp1_offset);
        tm_tree_dbg_print(sess,sched_file,"hp_num                               : %d\n",node_cfg_regular->hp_num);
        tm_tree_dbg_print(sess,sched_file,"next_input_info_ptr                  : %d\n",node_cfg_regular->next_input_info_ptr);
    }
    else
    {
        tm_tree_dbg_print(sess,sched_file,"reserved2                            : %d\n",node_cfg->reserved2);
        tm_tree_dbg_print(sess,sched_file,"hp_num                               : %d\n",node_cfg->hp_num);
        tm_tree_dbg_print(sess,sched_file,"reserved3                            : %d\n",node_cfg->reserved3);
    }
    tm_tree_dbg_print(sess,sched_file,"\n");

    cir_cfg = cir_config[type];
    eir_cfg = eir_config[type];
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - own_sch_info_addr          : %d\n",cir_cfg->own_sch_info_addr);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - rl_enable                  : %d\n",cir_cfg->rl_enable);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - pkt_shaping                : %d\n",cir_cfg->pkt_shaping);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - rl_delta_inc               : %d\n\n",cir_cfg->rl_delta_inc);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - max_rl_val                 : %d\n",cir_cfg->max_rl_val);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - pkt_ovh_profile            : %d\n",cir_cfg->pkt_ovh_profile);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - next_input_id              : %d\n",cir_cfg->next_input_id);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - dwrr0_offset               : %d\n",cir_cfg->dwrr0_offset);
    tm_tree_dbg_print(sess,sched_file,"cir_cfg - dwrr0_enabled              : %d\n\n",cir_cfg->dwrr0_enabled);

    tm_tree_dbg_print(sess,sched_file,"eir_cfg - own_sch_info_addr          : %d\n",eir_cfg->own_sch_info_addr);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - rl_enable                  : %d\n",eir_cfg->rl_enable);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - cir_eir_coupling           : %d\n",eir_cfg->cir_eir_coupling);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - rl_delta_inc               : %d\n\n",eir_cfg->rl_delta_inc);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - max_rl_val                 : %d\n",eir_cfg->max_rl_val);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - reserved1                  : %d\n",eir_cfg->reserved1);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - next_input_id              : %d\n",eir_cfg->next_input_id);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - dwrr1_offset               : %d\n",eir_cfg->dwrr1_offset);
    tm_tree_dbg_print(sess,sched_file,"eir_cfg - dwrr1_enabled              : %d\n\n",eir_cfg->dwrr1_enabled);

    if (type >= WIDE_NODE)
    {
        uint16_t *input_info_ptrs = (type == WIDE_NODE) ? node_cntxt_wide->unpacked_input_info_ptrs : node_cntxt_ultra_wide->unpacked_input_info_ptrs;
        int       nb              = (type == WIDE_NODE) ? 16 : 32;

        for (i = nb - 1; i >= 0; i--)
        {
            if ((i & 0xF) == 0xF)
                tm_tree_dbg_print(sess,sched_file,"unpacked_input_info_ptrs[%2d:%2d]      : ",i,(i&(~0xF)));
            tm_tree_dbg_print(sess,sched_file,"%8d",input_info_ptrs[i]);
            if ((i & 0xF) == 0)
                tm_tree_dbg_print(sess,sched_file,"\n");
        }
    }

    if (type >= REGULAR_NODE)
    {
        if (type == REGULAR_NODE)
        {
          data = node_cntxt_regular->input_is_node;
          size = NR_INPUTS_REGULAR/8;
        }
        else
        {
          data = (type == WIDE_NODE) ? node_cntxt_wide->input_is_node : node_cntxt_ultra_wide->input_is_node;
          size = 2;
        }
        tm_tree_dbg_print(sess,sched_file,"input_is_node[%1d:%1d]                   : 0x",size-1,0);
        for (i = size - 1; i >= 0; i--)
            tm_tree_dbg_print(sess,sched_file,"%02x",data[i]);
        tm_tree_dbg_print(sess,sched_file,"\n");

        data += size;
        tm_tree_dbg_print(sess,sched_file,"rl_input_enable[%1d:%1d]                 : 0x",size-1,0);
        for (i = size - 1; i >= 0; i--)
            tm_tree_dbg_print(sess,sched_file,"%02x",data[i]);
        tm_tree_dbg_print(sess,sched_file,"\n");

        if (type >= WIDE_NODE)
        {
            data += size;
            reserved = (uint32_t*)data;
            tm_tree_dbg_print(sess,sched_file,"\nreserved[0]                          : 0x%08x\n",reserved[0]);
            tm_tree_dbg_print(sess,sched_file,"reserved[1]                          : 0x%08x\n",reserved[1]);
        }
    }

    tm_tree_dbg_print(sess,sched_file,"\nScheduler context status:\n");
    tm_tree_dbg_print(sess,sched_file,"-------------------------\n");

    node_sts         = node_status[type];
    node_sts_reduced = (gsu_common_node_status_reduced_t*)node_status[type];

    tm_tree_dbg_print(sess,sched_file,"cir_rl_counter                       : %d\n",node_sts->cir_rl_counter);
    tm_tree_dbg_print(sess,sched_file,"eir_rl_counter                       : %d\n\n",node_sts->eir_rl_counter);

    tm_tree_dbg_print(sess,sched_file,"cir_rl_status                        : %d\n",node_sts->cir_rl_status);
    tm_tree_dbg_print(sess,sched_file,"eir_rl_status                        : %d\n",node_sts->eir_rl_status);
    tm_tree_dbg_print(sess,sched_file,"selected_output                      : %d\n",node_sts->selected_output);
    tm_tree_dbg_print(sess,sched_file,"reserved1                            : %d\n",node_sts->reserved1);
    tm_tree_dbg_print(sess,sched_file,"current_input_sel                    : %d\n",node_sts->current_input_sel);
    tm_tree_dbg_print(sess,sched_file,"cir_neg_rl                           : %d\n",node_sts->cir_neg_rl);
    tm_tree_dbg_print(sess,sched_file,"eir_neg_rl                           : %d\n\n",node_sts->eir_neg_rl);

    if (type == REDUCED_NODE)
    {
        tm_tree_dbg_print(sess,sched_file,"occupancy_vector                     : 0x%08x\n",node_sts_reduced->occupancy_vector);
        tm_tree_dbg_print(sess,sched_file,"reserved3                            : %d\n\n",node_sts_reduced->reserved3);
    }
    else
    {
        tm_tree_dbg_print(sess,sched_file,"current_dwrr_0_sel                   : %d\n",node_sts->current_dwrr_0_sel);
        tm_tree_dbg_print(sess,sched_file,"current_dwrr_1_sel                   : %d\n\n",node_sts->current_dwrr_1_sel);
    }

    if (type >= REGULAR_NODE)
    {
        int      nb_inputs[NB_NODE_TYPE]          = {2,NR_INPUTS_REGULAR,NR_INPUTS_WIDE,NR_INPUTS_ULTRA_WIDE};
        int      nb_inputs_per_line[NB_NODE_TYPE] = {2,NR_INPUTS_REGULAR,128,256};
        int      bytes_per_line                   = (nb_inputs_per_line[type] + 7) >> 3;

        /* Print occupancy_vector */
        data = (type == REGULAR_NODE) ? node_cntxt_regular->occupancy_vector : ((type == WIDE_NODE) ? node_cntxt_wide->occupancy_vector : node_cntxt_ultra_wide->occupancy_vector);
        size = (nb_inputs[type] + 7) >> 3;
        while (size > 0)
        {
            tm_tree_dbg_print(sess,sched_file,"occupancy_vector[%3d:%3d]            : 0x",8*size-1,MAX(8*(size-bytes_per_line),0));
            for (i = bytes_per_line; i > size; i--)
                tm_tree_dbg_print(sess,sched_file,"  ");
            for (                  ; i > 0   ; i--)
            {
                size--;
                tm_tree_dbg_print(sess,sched_file,"%02x",data[size]);
            }
            tm_tree_dbg_print(sess,sched_file,"\n");
        }

        /* Print rl_status */
        data = (type == REGULAR_NODE) ? node_cntxt_regular->rl_status : ((type == WIDE_NODE) ? node_cntxt_wide->rl_status : node_cntxt_ultra_wide->rl_status);
        size = (type == REGULAR_NODE) ? NR_INPUTS_REGULAR/8 : 2;
        tm_tree_dbg_print(sess,sched_file,"rl_status       [%3d:%3d]            : 0x",8*size-1,MAX(8*(size-bytes_per_line),0));
        for (i = bytes_per_line; i > size; i--)
            tm_tree_dbg_print(sess,sched_file,"  ");
        for (                  ; i > 0   ; i--)
        {
            size--;
            tm_tree_dbg_print(sess,sched_file,"%02x",data[size]);
        }
        tm_tree_dbg_print(sess,sched_file,"\n");
    }

    tm_tree_dbg_print(sess,sched_file,"\n");

    if (sched_file)
        fclose(sched_file);
}

#ifdef GENERIC_SCHEDULER_V2
int tm_tree_sched_get_parent_db_nodeId(const bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, uint32_t *parent_db_nodeId)
{
    uint8_t node_id_ext = 0;        /* Currently hidden scheduler (node_id_ext!=0) are only connected to queues */

    *parent_db_nodeId = TM_SCHED_GET_DB_NODE_ID(node_id_ext, rdp_sched_cfg->parent.u.tm_sched.node_id, rdp_sched_cfg->parent.u.tm_sched.subnode_id);

    /* If CIR output is not connected, retrieve the parent db_nodeId from the EIR output */
    if (*parent_db_nodeId == NO_DATA)
        *parent_db_nodeId = TM_SCHED_GET_DB_NODE_ID(node_id_ext, rdp_sched_cfg->eir_parent.u.tm_sched.node_id, rdp_sched_cfg->eir_parent.u.tm_sched.subnode_id);

    return TM_SCHED_NO_ERROR;
}
#endif
#endif
