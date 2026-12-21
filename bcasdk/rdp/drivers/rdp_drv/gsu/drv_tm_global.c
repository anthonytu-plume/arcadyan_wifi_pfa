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


#include "drv_tm_global.h"
#ifndef ONU
#include "drv_tm_debug.h"
#endif
#include "drv_tm_tree.h"
#ifndef ONU
#include "drv_tm_runner.h"
#include "rdp_platform.h"
#endif
#include "data_path_init.h"
#include "drv_tm_util.h"
#ifndef ONU
#include "bcmolt_api_macros.h"
#include "rdp_tm_queue.h"
#include "rdp_port.h"
#endif
#include "drv_tm_queue.h"
#include "rdp_drv_qm.h"
#ifndef ONU
#include "rdd_init.h"
#endif
#include "rdp_drv_gsu.h"
#ifndef ONU
#include "rdp_internal_api_objects.h"
#endif
#include "hw_defs.h"

/* extern int tree_file_idx; */

#ifdef ONU
extern dpi_params_t *p_dpi_cfg;
#endif

static dev_log_id drv_tm_global_log_id;
dev_log_id drv_tm_mem_mgmt_log_id;
dev_log_id drv_tm_queue_log_id;
dev_log_id drv_tm_sched_log_id;
dev_log_id drv_tm_util_log_id;
dev_log_id drv_tm2pp_log_id;
dev_log_id drv_gsu_log_id;

#ifndef ONU
egress_port_profile_t egressPortAllocTable[EGRESS_PORT_PROFILE__NUM_OF];
#else
egress_port_profile_t egressPortAllocTable[1] =
    {
      {
        GSU_CONTEXT_US_SIZE_PER_GSU,    /* node_context_size       */
        GSU_INPUT_INFO_US_SIZE_PER_GSU, /* input_info_size         */
        GSU_QUEUE_DATA_US_SIZE_PER_GSU, /* queue_data_size         */
        EGRESS_PD_FIFO_US_SIZE_PER_GSU, /* pd_fifo_mem_size in PDs */
        PD_FIFO_SIZE_DEFAULT,           /* pd_fifo_size            */
        RNR_TX_PD_ARRAY_SIZE_DEFAULT,   /* rnr_tx_pd_array_size    */
        PD_FIFO_MEM_GROUPING_DEFAULT,   /* pd_fifo_mem_grouping    */
        EXTERNAL_PORT                   /* internal_port           */
      }
    };
#endif

#ifndef ONU
static void _egress_port_profile_cfg(egress_port_profile_id_e profile_id, uint32_t num_ds_qm_queues, uint32_t num_us_qm_queues, uint32_t node_context_size, uint32_t input_info_size, uint32_t queue_data_size, uint32_t pd_fifo_mem_size, uint32_t pd_fifo_size, uint32_t rnr_tx_pd_array_size, uint32_t pd_fifo_mem_grouping, uint32_t internal_port, uint32_t half_density)
{
    /* Force alignment of PD FIFO mem size on per-GSU grid */
    ASSERT_PD_FIFO_MEM_ALIGNMENT(profile_id, pd_fifo_mem_size, pd_fifo_mem_grouping);
    assert((num_ds_qm_queues + num_us_qm_queues) * QM_PD_FIFO_SIZE(pd_fifo_size) <= pd_fifo_mem_size);
    egressPortAllocTable[profile_id].num_ds_qm_queues     = num_ds_qm_queues;
    egressPortAllocTable[profile_id].num_us_qm_queues     = num_us_qm_queues;
    egressPortAllocTable[profile_id].node_context_size    = node_context_size;
    egressPortAllocTable[profile_id].input_info_size      = input_info_size;
    egressPortAllocTable[profile_id].queue_data_size      = queue_data_size;
    egressPortAllocTable[profile_id].pd_fifo_mem_size     = pd_fifo_mem_size;
    egressPortAllocTable[profile_id].pd_fifo_size         = pd_fifo_size;
    egressPortAllocTable[profile_id].rnr_tx_pd_array_size = rnr_tx_pd_array_size;
    egressPortAllocTable[profile_id].pd_fifo_mem_grouping = pd_fifo_mem_grouping;
    egressPortAllocTable[profile_id].internal_port        = internal_port;
    egressPortAllocTable[profile_id].half_density         = half_density;
}

static bcmos_errno _convert_tm_error_code_to_bcmos_errno(int error_code)
{
    if (error_code == NO_ERROR)
        return BCM_ERR_OK;
    else if ((error_code & TM_ERROR_MASK) == TM_TOO_MANY_ERROR)
        return BCM_ERR_TOO_MANY;
    else if (((error_code & TM_ERROR_MASK) == TM_NO_MEMORY_ERROR)
       || ((error_code & TM_ERROR_MASK) == TM_OUT_OF_MEMORY_ERROR)
       || ((error_code & TM_ERROR_MASK) == TM_NO_RESOURCES_ERROR))
        return BCM_ERR_NORES;
    else
        return BCM_ERR_PARM;
}

static const char* get_tm_object_name(uint32_t error_code) {
    uint32_t object_id = (error_code >> TM_ERROR_CODE_SHIFT) & 0xF;
    switch (object_id) {
        case TM_ERROR_CODE_INPUT_INFO: return "Input info";
        case TM_ERROR_CODE_SCHEDULER:  return "Scheduler";
        case TM_ERROR_CODE_QUEUE:      return "Queue";
        case TM_ERROR_CODE_TREE:       return "Tree";
        default:                       return "Unknown Object";
    }
}

static const char* get_tm_error_desc(uint32_t error_code) {
    uint32_t error_type = error_code & TM_ERROR_MASK;
    if (error_code == NO_ERROR) {
        return "No error";
    }
    switch (error_type) {
        case TM_NO_MEMORY_ERROR:         return "No memory available";
        case TM_OUT_OF_MEMORY_ERROR:     return "Out of memory";
        case TM_ENTRY_USED_ERROR:        return "Entry already used";
        case TM_ENTRY_UNUSED_ERROR:      return "Entry unused";
        case TM_ID_ASSIGNED_ERROR:       return "ID already assigned";
        case TM_ID_UNASSIGNED_ERROR:     return "ID not assigned";
        case TM_TYPE_ERROR:              return "Invalid type";
        case TM_PARENT_ERROR:            return "Parent error";
        case TM_CONNECTION_ERROR:        return "Connection error";
        case TM_INPUT_IDX_ERROR:         return "Invalid input index";
        case TM_INPUT_UNAVAILABLE_ERROR: return "Input unavailable";
        case TM_INPUT_PRIORITY_ERROR:    return "Input priority error";
        case TM_INPUT_DWRR_FULL_ERROR:   return "Input DWRR full";
        case TM_QUEUE_SET_ERROR:         return "Queue set error";
        case TM_STATE_ERROR:             return "Invalid state";
        case TM_COHERENCY_ERROR:         return "Coherency check failed";
        case TM_SHAPING_ERROR:           return "Shaping configuration error";
        case TM_TOO_MANY_ERROR:          return "Too many elements/levels";
        case TM_NO_RESOURCES_ERROR:      return "No resources available";
        default:                         return "Unknown error type";
    }
}

#ifdef GENERIC_SCHEDULER_V2
static int _tm_global_sched_change_type(tm_tree *tree, uint32_t db_nodeId, bcmolt_rdp_tm_sched_node_type type)
{
    db_rec_rdp_tm_sched           *db_sched;
    bcmolt_rdp_tm_sched_key_ext    rdp_sched_key_ext;
    bcmolt_rdp_tm_sched_key        rdp_sched_key;
    tm_sched_type_change_info      sched_type_change_info;
    uint16_t                       actual_hw_node_id;
    int                            error_code;

    rdp_sched_key.port_type  = data_path_vport_port_type_get  (tree->vport_id);
    rdp_sched_key.port_index = data_path_vport_port_index_get (tree->vport_id);
    rdp_sched_key.node_id    = (bcmolt_rdp_tm_sched_node_id   )TM_SCHED_GET_NODE_ID(db_nodeId);
    rdp_sched_key.subnode_id = (bcmolt_rdp_tm_sched_subnode_id)TM_SCHED_GET_SUBNODE_ID(db_nodeId);

    rdp_sched_key_ext.key         = &rdp_sched_key;
    rdp_sched_key_ext.node_id_ext = TM_SCHED_GET_NODE_ID_EXT(db_nodeId);

    /* Pre Freeze actions */
#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "\n_tm_global_sched_change_type: : tree[vport_id:type] = [ %3d 0x%02x ] - Node [dnId:new_type] = [ 0x%7x 0x%2x ] - Pre  freeze phase\n", tree->vport_id, tree->type, db_nodeId, type);
#endif
    tm_util_object_list_reset(tree, FORWARD_ORDER);
    error_code = tm_tree_sched_change_type_pre_freeze(tree, &sched_type_change_info, &rdp_sched_key_ext, type, &actual_hw_node_id);
    tm_util_object_list_apply_or_revert(tree, error_code);  
    if (error_code)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "_tm_global_sched_change_type: : tree[vport_id:type] = [ %3d 0x%02x ] - Node [dnId:new_type] = [ 0x%7x 0x%2x ] - Issue during Pre-Freeze\n", tree->vport_id, tree->type, db_nodeId, type);
        return error_code;
    }

    /* Freeze actions */
#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "\n_tm_global_sched_change_type: : tree[vport_id:type] = [ %3d 0x%02x ] - Node [dnId:new_type] = [ 0x%7x 0x%2x ] -      freeze phase\n", tree->vport_id, tree->type, db_nodeId, type);
#endif
    tm_util_object_list_reset(tree, FORWARD_ORDER);
    error_code = tm_tree_sched_change_type_freeze(tree, &sched_type_change_info);
    tm_util_object_list_apply_or_revert(tree, error_code);  
    if (error_code)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "_tm_global_sched_change_type: : tree[vport_id:type] = [ %3d 0x%02x ] - Node [dnId:new_type] = [ 0x%7x 0x%2x ] - Issue during Freeze\n", tree->vport_id, tree->type, db_nodeId, type);
        return error_code;
    }

    /* Post Freeze actions */
#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "\n_tm_global_sched_change_type: : tree[vport_id:type] = [ %3d 0x%02x ] - Node [dnId:new_type] = [ 0x%7x 0x%2x ] - Post freeze phase\n", tree->vport_id, tree->type, db_nodeId, type);
#endif
    tm_util_object_list_reset(tree, FORWARD_ORDER);
    error_code = tm_tree_sched_change_type_post_freeze(tree, &sched_type_change_info);
    tm_util_object_list_apply_or_revert(tree, error_code);  
    if (error_code)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "_tm_global_sched_change_type: : tree[vport_id:type] = [ %3d 0x%02x ] - Node [dnId:new_type] = [ 0x%7x 0x%2x ] - Issue during Post-Freeze\n", tree->vport_id, tree->type, db_nodeId, type);
        return error_code;
    }

#ifdef GENERIC_SCHEDULER_V2_DBG
    BCM_LOG_TM_DBG(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "\n_tm_global_sched_change_type: : tree[vport_id:type] = [ %3d 0x%02x ] - Node [dnId:new_type] = [ 0x%7x 0x%2x ] - Done\n\n", tree->vport_id, tree->type, db_nodeId, type);
#endif

    /* Update in the database the scheduler hw_node_id */
    db_sched = db_open_write_rdp_tm_sched(rdp_sched_key.port_type,
                                          rdp_sched_key.port_index,
                                          rdp_sched_key.node_id,
                                          rdp_sched_key.subnode_id);
    BCMOLT_FIELD_SET(&db_sched->cfg, rdp_tm_sched_cfg_data, hw_node_id, actual_hw_node_id);
    db_commit_rdp_tm_sched(db_sched);

    return error_code;
}
#endif

int egress_port_profile_get_num_ds_qm_queues(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].num_ds_qm_queues;
}
int egress_port_profile_get_num_us_qm_queues(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].num_us_qm_queues;
}
#else
int egress_port_profile_get_num_ds_qm_queues(uint32_t vport_id)
{
    int number_of_queues = 0;
    int nb_lan;
    int index;
    int i;
    bcmos_bool nb_queue_defined = BCMOS_FALSE;

    /* coverity[unsigned_compare:SUPPRESS] <-- do not remove, suppresses coverity false positive */
    if ((TMGROUP_LAN_FIRST <= vport_id) && (vport_id <= TMGROUP_LAN_LAST))
    {
        nb_lan = p_dpi_cfg->number_of_lan_port;
        index  = vport_id - TMGROUP_LAN_FIRST;
        if (index < nb_lan)
        {
            for (i = 0; i < nb_lan; i++)
            {
                if (p_dpi_cfg->max_lan_queues[i])
                    nb_queue_defined = BCMOS_TRUE;
            }
            if (nb_queue_defined)
                number_of_queues = p_dpi_cfg->max_lan_queues[index];
            else
                number_of_queues = p_dpi_cfg->number_of_ds_queues / nb_lan;
        }
    }
    else if (vport_id == TMGROUP_WAN0)
    {
        number_of_queues = p_dpi_cfg->number_of_us_queues;
    }
    else if (vport_id == TMGROUP_CPU0)
    {
        number_of_queues = p_dpi_cfg->number_of_cpu_rx_gsu_queues;
    }
    else if (vport_id == TMGROUP_SERVICE_Q)
    {
        number_of_queues = p_dpi_cfg->number_of_service_queues;
    }

    /* bdmf_session_print(NULL, "egress_port_profile_get_num_ds_qm_queues: vport_id = %2d number_of_queues = %3d\n", vport_id, number_of_queues); */

    return number_of_queues;
}
int egress_port_profile_get_num_us_qm_queues(uint32_t vport_id)
{
    return 0;
}

int egress_port_profile_get_max_queues_eth_idx(int eth_idx)
{
    int nb_lan = p_dpi_cfg->number_of_lan_port;
    int i;
    bcmos_bool nb_queue_defined = BCMOS_FALSE;

    if (eth_idx < 0 || eth_idx >= nb_lan)
        return 0;

    for (i = 0; i < nb_lan; i++)
        if (p_dpi_cfg->max_lan_queues[i])
            nb_queue_defined = BCMOS_TRUE;

    if (nb_queue_defined)
        return (int)p_dpi_cfg->max_lan_queues[eth_idx];
    else
        return p_dpi_cfg->number_of_ds_queues / nb_lan;
}
#endif

int egress_port_profile_get_node_context_size(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].node_context_size;
}
int egress_port_profile_get_input_info_size(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].input_info_size;
}
int egress_port_profile_get_queue_data_size(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].queue_data_size;
}
int egress_port_profile_get_pd_fifo_mem_size(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].pd_fifo_mem_size;
}
int egress_port_profile_get_pd_fifo_size(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].pd_fifo_size;
}
int egress_port_profile_get_rnr_tx_pd_array_size(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].rnr_tx_pd_array_size;
}
int egress_port_profile_get_pd_fifo_mem_grouping(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].pd_fifo_mem_grouping;
}
#ifndef ONU
int is_egress_port_internal(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].internal_port;
}
int is_egress_port_half_density(egress_port_profile_id_e profile_id)
{
    return egressPortAllocTable[profile_id].half_density;
}
#endif

#ifdef ONU
bcmos_errno tm_global_init(void)
#else
bcmos_errno tm_global_init(bcmos_bool enable_lag_rl)
#endif
{
    bcmos_errno err;

    drv_tm_global_log_id   = bcm_dev_log_id_register("drv_tm_global"  , DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);
    drv_tm_mem_mgmt_log_id = bcm_dev_log_id_register("drv_tm_mem_mgmt", DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);
    drv_tm_queue_log_id    = bcm_dev_log_id_register("drv_tm_queue"   , DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);
    drv_tm_sched_log_id    = bcm_dev_log_id_register("drv_tm_sched"   , DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);
    drv_tm_util_log_id     = bcm_dev_log_id_register("drv_tm_util"    , DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);
    drv_tm2pp_log_id       = bcm_dev_log_id_register("drv_tm2pp"      , DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);
    drv_gsu_log_id         = bcm_dev_log_id_register("drv_gsu"        , DEV_LOG_LEVEL_INFO, DEV_LOG_ID_TYPE_BOTH);

#ifndef ONU
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_NNI_50GBPS, NUM_DS_QM_QUEUES_NNI_PORT, NUM_US_QM_QUEUES_NNI_PORT, NODE_CTXT_SIZE_NNI_PORT, INPUT_INFO_SIZE_NNI_PORT, QUEUE_DATA_SIZE_NNI_PORT, PD_FIFO_MEM_SIZE_NNI_PORT_50G, PD_FIFO_SIZE_NNI_PORT_50G, RNR_TX_PD_ARRAY_SIZE_NNI_PORT_50G, PD_FIFO_MEM_GROUPING_NNI_PORT_50G, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_NNI_100GBPS, NUM_DS_QM_QUEUES_NNI_PORT, NUM_US_QM_QUEUES_NNI_PORT, NODE_CTXT_SIZE_NNI_PORT, INPUT_INFO_SIZE_NNI_PORT, QUEUE_DATA_SIZE_NNI_PORT, PD_FIFO_MEM_SIZE_NNI_PORT_100G, PD_FIFO_SIZE_NNI_PORT_100G, RNR_TX_PD_ARRAY_SIZE_NNI_PORT_100G_PLUS, PD_FIFO_MEM_GROUPING_NNI_PORT_100G, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_NNI_200GBPS, NUM_DS_QM_QUEUES_NNI_PORT, NUM_US_QM_QUEUES_NNI_PORT, NODE_CTXT_SIZE_NNI_PORT, INPUT_INFO_SIZE_NNI_PORT, QUEUE_DATA_SIZE_NNI_PORT, PD_FIFO_MEM_SIZE_NNI_PORT_200G_PLUS, PD_FIFO_SIZE_NNI_PORT_200G_PLUS, RNR_TX_PD_ARRAY_SIZE_NNI_PORT_100G_PLUS, PD_FIFO_MEM_GROUPING_NNI_PORT_200G_PLUS, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_NNI_400GBPS, NUM_DS_QM_QUEUES_NNI_PORT, NUM_US_QM_QUEUES_NNI_PORT, NODE_CTXT_SIZE_NNI_PORT, INPUT_INFO_SIZE_NNI_PORT, QUEUE_DATA_SIZE_NNI_PORT, PD_FIFO_MEM_SIZE_NNI_PORT_200G_PLUS, PD_FIFO_SIZE_NNI_PORT_200G_PLUS, RNR_TX_PD_ARRAY_SIZE_NNI_PORT_100G_PLUS, PD_FIFO_MEM_GROUPING_NNI_PORT_200G_PLUS, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_PON_10GBPS, NUM_DS_QM_QUEUES_PON_PORT, NUM_US_QM_QUEUES_PON_PORT, NODE_CTXT_SIZE_PON_PORT, INPUT_INFO_SIZE_PON_PORT, QUEUE_DATA_SIZE_PON_PORT, PD_FIFO_MEM_SIZE_PON_PORT_10G, PD_FIFO_SIZE_PON_PORT_10G, RNR_TX_PD_ARRAY_SIZE_PON_PORT_10G, PD_FIFO_MEM_GROUPING_PON_PORT_10G, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_PON_10GBPS_HALF_DENSITY, NUM_DS_QM_QUEUES_PON_PORT_HALF_DENSITY, NUM_US_QM_QUEUES_PON_PORT, NODE_CTXT_SIZE_PON_PORT_HALF_DENSITY, INPUT_INFO_SIZE_PON_PORT_HALF_DENSITY, QUEUE_DATA_SIZE_PON_PORT_HALF_DENSITY, PD_FIFO_MEM_SIZE_PON_PORT_10G_HALF_DENSITY, PD_FIFO_SIZE_PON_PORT_10G, RNR_TX_PD_ARRAY_SIZE_PON_PORT_10G, PD_FIFO_MEM_GROUPING_PON_PORT_10G_HALF_DENSITY, EXTERNAL_PORT, 1);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_PON_50GBPS_HALF_DENSITY, NUM_DS_QM_QUEUES_PON_PORT_HALF_DENSITY, NUM_US_QM_QUEUES_PON_PORT, NODE_CTXT_SIZE_PON_PORT_HALF_DENSITY, INPUT_INFO_SIZE_PON_PORT_HALF_DENSITY, QUEUE_DATA_SIZE_PON_PORT_HALF_DENSITY, PD_FIFO_MEM_SIZE_PON_PORT_50G_HALF_DENSITY, PD_FIFO_SIZE_PON_PORT_50G, RNR_TX_PD_ARRAY_SIZE_PON_PORT_25G_PLUS, PD_FIFO_MEM_GROUPING_PON_PORT_50G_HALF_DENSITY, EXTERNAL_PORT, 1);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_PON_25GBPS, NUM_DS_QM_QUEUES_PON_PORT, NUM_US_QM_QUEUES_PON_PORT, NODE_CTXT_SIZE_PON_PORT, INPUT_INFO_SIZE_PON_PORT, QUEUE_DATA_SIZE_PON_PORT, PD_FIFO_MEM_SIZE_PON_PORT_25G, PD_FIFO_SIZE_PON_PORT_25G, RNR_TX_PD_ARRAY_SIZE_PON_PORT_25G_PLUS, PD_FIFO_MEM_GROUPING_PON_PORT_25G, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_PON_50GBPS, NUM_DS_QM_QUEUES_PON_PORT, NUM_US_QM_QUEUES_PON_PORT, NODE_CTXT_SIZE_PON_PORT, INPUT_INFO_SIZE_PON_PORT, QUEUE_DATA_SIZE_PON_PORT, PD_FIFO_MEM_SIZE_PON_PORT_50G, PD_FIFO_SIZE_PON_PORT_50G, RNR_TX_PD_ARRAY_SIZE_PON_PORT_25G_PLUS, PD_FIFO_MEM_GROUPING_PON_PORT_50G, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_TRAP, NUM_DS_QM_QUEUES_TRAP_PORT, NUM_US_QM_QUEUES_TRAP_PORT, NODE_CTXT_SIZE_TRAP_PORT, INPUT_INFO_SIZE_TRAP_PORT, QUEUE_DATA_SIZE_TRAP_PORT, PD_FIFO_MEM_SIZE_TRAP_PORT, PD_FIFO_SIZE_TRAP_PORT, RNR_TX_PD_ARRAY_SIZE_TRAP_PORT, PD_FIFO_MEM_GROUPING_TRAP_PORT, INTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_TRAP_DOUBLE_RESOURCES, NUM_DS_QM_QUEUES_TRAP_PORT_DOUBLE_RESOURCES, NUM_US_QM_QUEUES_TRAP_PORT_DOUBLE_RESOURCES, NODE_CTXT_SIZE_TRAP_PORT_DOUBLE_RESOURCES, INPUT_INFO_SIZE_TRAP_PORT_DOUBLE_RESOURCES, QUEUE_DATA_SIZE_TRAP_PORT_DOUBLE_RESOURCES, PD_FIFO_MEM_SIZE_TRAP_PORT_DOUBLE_RESOURCES, PD_FIFO_SIZE_TRAP_PORT_DOUBLE_RESOURCES, RNR_TX_PD_ARRAY_SIZE_TRAP_PORT_DOUBLE_RESOURCES, PD_FIFO_MEM_GROUPING_TRAP_PORT_DOUBLE_RESOURCES, INTERNAL_PORT, 1);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_REPROC, NUM_DS_QM_QUEUES_REPROC_PORT, NUM_US_QM_QUEUES_REPROC_PORT, NODE_CTXT_SIZE_REPROC_PORT, INPUT_INFO_SIZE_REPROC_PORT, QUEUE_DATA_SIZE_REPROC_PORT, PD_FIFO_MEM_SIZE_REPROC_PORT, PD_FIFO_SIZE_REPROC_PORT, RNR_TX_PD_ARRAY_SIZE_REPROC_PORT, PD_FIFO_MEM_GROUPING_REPROC_PORT, INTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_PMA_10, NUM_DS_QM_QUEUES_PMA_10_PORT, NUM_US_QM_QUEUES_PMA_10_PORT, NODE_CTXT_SIZE_PMA_10_PORT, INPUT_INFO_SIZE_PMA_10_PORT, QUEUE_DATA_SIZE_PMA_10_PORT, PD_FIFO_MEM_SIZE_PMA_10_PORT, PD_FIFO_SIZE_PMA_10_PORT, RNR_TX_PD_ARRAY_SIZE_PMA_10_PORT, PD_FIFO_MEM_GROUPING_PMA_10_PORT, EXTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_MIRROR, NUM_DS_QM_QUEUES_MIRROR_PORT, NUM_US_QM_QUEUES_MIRROR_PORT, NODE_CTXT_SIZE_MIRROR_PORT, INPUT_INFO_SIZE_MIRROR_PORT, QUEUE_DATA_SIZE_MIRROR_PORT, PD_FIFO_MEM_SIZE_MIRROR_PORT, 0, 0, PD_FIFO_MEM_GROUPING_MIRROR_PORT, INTERNAL_PORT, 0);
    _egress_port_profile_cfg(EGRESS_PORT_PROFILE_UNUSED, 0, 0, 0, 0, 0, 0, 0, 0, 0, UNUSED_PORT, 0);
#endif

    /* allocate tm_tree objects and resources */
    err = tm_tree_create_trees();
    BCMOS_RETURN_IF_ERROR(err);

#ifndef ONU
    /* allocate and init tm_runner objects */
    err = tm_runner_init();
    BCMOS_RETURN_IF_ERROR(err);
#endif

    return BCM_ERR_OK;
}

bcmos_errno tm_service_q_init(void)
{
    return tm_tree_set_tree_and_hw_cfg(TMGROUP_SERVICE_Q, rdpa_vport_sq, rdpa_speed_10g, TM_PCK_MODE_OVH_DEFAULT_OVH);
}

bcmos_errno tm_cpu_rx_init(void)
{
    return tm_tree_set_tree_and_hw_cfg(TMGROUP_CPU0, rdpa_port_cpu, rdpa_speed_10g, TM_PCK_MODE_OVH_DEFAULT_OVH);
}

#ifndef ONU
void tm_global_exit(void)
{
    int tree_idx;
    for (tree_idx = 0; tree_idx < NUM_GSU; tree_idx++)
    {
        tm_tree *tree = tm_tree_get_phy_tree(tree_idx);
        bcm_dev_log_id_unregister(tree->log_id);
    }
    bcm_dev_log_id_unregister(drv_tm_global_log_id);
    bcm_dev_log_id_unregister(drv_tm_mem_mgmt_log_id);
    bcm_dev_log_id_unregister(drv_tm_queue_log_id);
    bcm_dev_log_id_unregister(drv_tm_sched_log_id);
    bcm_dev_log_id_unregister(drv_tm_util_log_id);
    bcm_dev_log_id_unregister(drv_tm2pp_log_id);

    tm_runner_exit();
}
#endif

#ifdef ONU
bcmos_errno tm_global_sched_create_entry(uint32_t vport_id, tm_sched_config *sched_cfg, uint8_t state, bcmos_bool shift_priority, bcmos_bool is_new_sched_entry)
#else
bcmos_errno tm_global_sched_create_entry(const bcmolt_rdp_tm_sched_key_ext *key_ext, bcmolt_rdp_tm_sched_cfg_data *data, uint8_t state, bcmos_bool shift_priority, bcmos_bool is_new_sched_entry)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_sched_key *key        = key_ext->key;
    bcmolt_vport_id_e              vport_id   = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    tm_tree                       *tree       = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    int                            error_code = BCM_ERR_OK;
    uint16_t                       actual_hw_node_id;
    bcmos_bool                     parent_type_change;

    if (tree == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "Scheduler creation only applies to physical port not member of a logical port !\n");
        return BCM_ERR_PARM;
    }

#ifdef ONU
    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_sched_create_entry  : node[dnId:typ] = [ 0x%8x %1d ] - [pri wght:RLen rate burst] = [%3d %4d : %1d %6d %6d]-[%3d %4d : %1d %6d %6d]\n",
        sched_cfg->db_node_id, sched_cfg->type,
        sched_cfg->sched_params[0].priority, sched_cfg->sched_params[0].weight, sched_cfg->shaping[0].enable, sched_cfg->shaping[0].rate, sched_cfg->shaping[0].burst_size,
        sched_cfg->sched_params[1].priority, sched_cfg->sched_params[1].weight, sched_cfg->shaping[1].enable, sched_cfg->shaping[1].rate, sched_cfg->shaping[1].burst_size); */
#endif

    if (is_new_sched_entry)
    {
        /* Reject scheduler creation if the vport_id is part of a logical group */
        if (data_path_get_vport_id_parent(vport_id) != vport_id)
        {
            BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_sched_create_entry          : vport_id %d is part of a logical group\n", vport_id);
            return BCM_ERR_PARM;
        }

        tm_util_object_list_reset(tree,FORWARD_ORDER);          /* Reset Internal and Hardware tree modification lists */
#ifdef ONU
        error_code = tm_tree_sched_create_entry(tree, sched_cfg, state, shift_priority, &actual_hw_node_id, &parent_type_change);
#else
        error_code = tm_tree_sched_create_entry(tree, key_ext, data, state, shift_priority, &actual_hw_node_id, &parent_type_change);
#endif
        tm_util_object_list_apply_or_revert(tree, error_code);  /* Apply or revert tree modifications */
        if (error_code)
            return BCM_ERR_PARM;

#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
        if (parent_type_change)
        {
            /* The parent scheduler type was not appropriate to handle this new entry, change its type and call tm_tree_sched_create_entry() again */
            /* Find parent db_nodeId */
            uint32_t parent_db_nodeId;
            tm_tree_sched_get_parent_db_nodeId(data, &parent_db_nodeId);

            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_sched_create_entry  : RDP TM sched [nodeId = %d, subnode_id = %d] -- type change [%d], parent_db_nodeId = 0x%x\n", 
                       key->node_id, key->subnode_id, BCMOLT_RDP_TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE, parent_db_nodeId); */

            error_code = _tm_global_sched_change_type(tree, parent_db_nodeId, BCMOLT_RDP_TM_SCHED_NODE_TYPE_ULTRAWIDE_NODE);
            if (error_code)
                return BCM_ERR_PARM;

            /* Parent scheduler type has been adapted, call tm_tree_sched_create_entry() again */
            tm_util_object_list_reset(tree,FORWARD_ORDER);
            error_code = tm_tree_sched_create_entry(tree, key_ext, data, state, shift_priority, &actual_hw_node_id, &parent_type_change);
            tm_util_object_list_apply_or_revert(tree, error_code);
            if (error_code)
                return BCM_ERR_PARM;
        }
#endif
        /* Populating the read-only fields here as tm_tree is not aware of which list entry to populate */
        BCMOLT_FIELD_SET(data, rdp_tm_sched_cfg_data, hw_node_id, actual_hw_node_id);
#endif
    }
    else
    {
#ifndef ONU
        tm_rate_limit_cfg rl_cfg[2] = {};
#endif

        /* Reset Internal and Hardware tree modification lists */
        tm_util_object_list_reset(tree,FORWARD_ORDER);

#ifdef ONU
        error_code = tm_tree_sched_modify_shaping(tree, sched_cfg, state, 0);
#else
        error_code = tm_tree_sched_modify_shaping(tree, key_ext, data, state, 0, rl_cfg);
#endif
        if (error_code)
        {
            tm_util_object_list_release(tree);
            return BCM_ERR_PARM;
        }

#ifndef ONU
        BCMOLT_FIELD_SET(&data->shaping,     rdp_tm_shaping, actual_rate,       10*(rl_cfg[0].delta_inc << (rl_cfg[0].enable_exp&0x0F)));
        BCMOLT_FIELD_SET(&data->shaping,     rdp_tm_shaping, actual_burst_size, (rl_cfg[0].max << (rl_cfg[0].enable_exp&0x0F)) >> 3);
        BCMOLT_FIELD_SET(&data->eir_shaping, rdp_tm_shaping, actual_rate,       10*(rl_cfg[1].delta_inc << (rl_cfg[1].enable_exp&0x0F)));
        BCMOLT_FIELD_SET(&data->eir_shaping, rdp_tm_shaping, actual_burst_size, (rl_cfg[1].max << (rl_cfg[1].enable_exp&0x0F)) >> 3);
#endif

        /* Update tree pointer in case it has changed */
        tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);

        /* Apply or revert tree modifications */
        tm_util_object_list_apply_or_revert(tree, error_code);
    }

#if 0
    /* Print current tree */
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return BCM_ERR_OK;
}

#ifdef ONU
bcmos_errno tm_global_sched_remove_entry(uint32_t vport_id, uint32_t db_nodeId                                               , bcmos_bool is_implicit_cmd, bcmos_bool *is_removed)
#else
bcmos_errno tm_global_sched_remove_entry(const bcmolt_rdp_tm_sched_key_ext *key_ext, const bcmolt_rdp_tm_sched_cfg_data *data, bcmos_bool is_implicit_cmd, bcmos_bool *is_removed)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_sched_key *key        = key_ext->key;
    bcmolt_vport_id_e              vport_id   = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    tm_tree                       *tree       = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    int                            error_code = BCM_ERR_OK;
    bcmos_bool                     is_full_remove;
    bcmos_bool                     parent_type_change;

    *is_removed = BCMOS_FALSE;

#ifdef ONU
    error_code = tm_tree_sched_get_remove_action(tree, db_nodeId, is_implicit_cmd, &is_full_remove);
#else
    error_code = tm_tree_sched_get_remove_action(tree, key_ext  , is_implicit_cmd, &is_full_remove);
#endif
    if (error_code)
        return BCM_ERR_PARM;
    
    if (is_full_remove)
    {
        tm_util_object_list_reset(tree,FORWARD_ORDER);          /* Reset Internal and Hardware tree modification lists */
#ifdef ONU
        error_code = tm_tree_sched_remove_entry(tree, db_nodeId, &parent_type_change);
#else
        error_code = tm_tree_sched_remove_entry(tree, key_ext  , &parent_type_change);
#endif
        tm_util_object_list_apply_or_revert(tree, error_code);  /* Apply or revert tree modifications */
        if (error_code)
            return BCM_ERR_PARM;

        *is_removed = BCMOS_TRUE;

#ifndef ONU
#ifdef GENERIC_SCHEDULER_V2
        if (parent_type_change)
        {
            /* Removed connection allows to change the parent scheduler type */
            /* Find parent db_nodeId */
            uint32_t parent_db_nodeId;
            tm_tree_sched_get_parent_db_nodeId(data, &parent_db_nodeId);

            /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_sched_remove_entry  : RDP TM sched [nodeId = %d, subnode_id = %d] -- type change [%d], parent_db_nodeId = 0x%x\n", 
                       key->node_id, key->subnode_id, BCMOLT_RDP_TM_SCHED_NODE_TYPE_REGULAR_NODE, parent_db_nodeId); */

            _tm_global_sched_change_type(tree, parent_db_nodeId, BCMOLT_RDP_TM_SCHED_NODE_TYPE_REGULAR_NODE);
        }
#endif
#endif
    }
#ifndef ONU
    else
    {
        tm_rate_limit_cfg rl_cfg[2] = {};

        /* Reset Internal and Hardware tree modification lists */
        tm_util_object_list_reset(tree,FORWARD_ORDER);

        error_code = tm_tree_sched_modify_shaping(tree, key_ext, data, (TM_OBJECT_STATE_EXPLICIT_CREATION_BIT | TM_OBJECT_STATE_CONFIGURE_BIT), 1, rl_cfg);

        /* Update tree pointer in case it has changed */
        tree = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);

        /* Apply or revert tree modifications */
        tm_util_object_list_apply_or_revert(tree, error_code);
    }
#endif

#if 0
    /* Print current tree */
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    /* coverity[dead_error_line:SUPPRESS] <-- do not remove, suppresses coverity false positive */
    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

#ifndef ONU
bcmos_errno tm_global_queue_get_qm_id(const bcmolt_rdp_tm_queue_key *key, const bcmolt_rdp_tm_queue_cfg_data *data, int qm_id[])
{
    bcmolt_rdp_qm_id_e rdp_tm_queue_qm_id = data->qm_id;
    
    qm_id[1] = NO_DATA;

    if (rdp_port_is_cpu_port(key->port_type) && (key->port_index == BCMOLT_RDP_SYSPORT_INDEX_SWITCH_SYSTEM_PORT)
          && (rdp_tm_queue_qm_id != BCMOLT_RDP_QM_ID_E_VPORT_BASED) && (rdp_tm_queue_qm_id != BCMOLT_RDP_QM_ID_E_DS_AND_US_QM)) /* to ease reference from cpu_rx_reason_to_queue */
        return BCM_ERR_PARM;

    if ((rdp_port_is_protection_nni_port(key->port_type) || rdp_port_is_lag_port(key->port_type))
          && (rdp_tm_queue_qm_id != BCMOLT_RDP_QM_ID_E_VPORT_BASED) && (rdp_tm_queue_qm_id != BCMOLT_RDP_QM_ID_E_DS_AND_US_QM)) /* avoid mix of GSU and runner LAG RL */
        return BCM_ERR_PARM;

    if (rdp_tm_queue_qm_id == BCMOLT_RDP_QM_ID_E_VPORT_BASED)
    {
        bcmos_bool is_pon_eq = (rdp_port_is_pon_port(key->port_type) || rdp_port_is_protection_pon_port(key->port_type));
        bcmos_bool is_nni_eq = (rdp_port_is_vnni_port(key->port_type) || rdp_port_is_nni_port(key->port_type) || rdp_port_is_protection_nni_port(key->port_type) || rdp_port_is_lag_port(key->port_type) || rdp_port_is_casc_port(key->port_type) || rdp_port_is_xfi_port(key->port_type) || rdp_port_is_cpu_port(key->port_type));
        if (!is_pon_eq && !is_nni_eq)
            return BCM_ERR_PARM;
        qm_id[0] = (is_pon_eq ? QM_DS   : QM_US);
        qm_id[1] = (is_pon_eq ? NO_DATA : QM_DS);
    }
    else if (rdp_tm_queue_qm_id == BCMOLT_RDP_QM_ID_E_DS_AND_US_QM)
    {
        qm_id[0] = QM_DS;
        qm_id[1] = QM_US;
    }
    else if (rdp_tm_queue_qm_id == BCMOLT_RDP_QM_ID_E_DS_QM)
        qm_id[0] = QM_DS;
    else /* BCMOLT_RDP_QM_ID_E_US_QM */
        qm_id[0] = QM_US;

    /*BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_get_qm_id     : tree->is_ds = %d  -  rdp_tm_queue_qm_id = %3d  -  qm_id = [ %5d : %5d ]\n",tree->is_ds,rdp_tm_queue_qm_id,qm_id[0],qm_id[1]);*/
    return BCM_ERR_OK;
}
#endif

bcmos_errno tm_global_get_phy_port_qm_global_q_base(bcmolt_vport_id_e vport_id, int qm_id, uint32_t *qm_global_q_base, uint16_t *qm_num_queues)
{
    *qm_global_q_base = tm_tree_get_global_qm_q_base(vport_id, qm_id);

    if (*qm_global_q_base == NO_DATA)
        return BCM_ERR_PARM;

    if (qm_num_queues)
        *qm_num_queues = tm_tree_get_allocated_queues(vport_id, qm_id);

    return BCM_ERR_OK;
}

#ifdef ONU
uint8_t tm_global_get_queue_aqm_type(bcmolt_vport_id_e vport_id, uint16_t local_qm_q_idx)
{
    tm_tree       *tree      = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_queue_list *queueList = &tree->queueList;

    tm_queue *queue          = &queueList->queueData[local_qm_q_idx];
    rdd_aqm_type aqm_type    = (queue->wred_aqm_cfg>>5) & 0x7;

    return aqm_type;
}
#else
uint8_t tm_global_get_queue_bac_profile_id(bcmolt_vport_id_e vport_id, int qm_id, uint16_t local_qm_q_idx)
{
    tm_tree       *tree      = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_queue_list *queueList = &tree->queueList;
    uint16_t       queue_idx = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);
    tm_queue      *queue     = &queueList->queueData[queue_idx];

    return (queue->wred_aqm_cfg & 0xF);
}
#endif

bcmos_errno tm_global_get_qm_queue_address(bcmolt_vport_id_e vport_id, int qm_id, uint32_t db_queueId, int address_type, uint32_t *qm_q_idx)
{
    tm_hw_info    *hw_info = tm_tree_get_hw_info_by_vport_id(vport_id);
    tm_tree       *tree    = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_queue_list *queueList;
    uint16_t       queue_idx;
    uint16_t       free_idx;
    uint32_t       local_qm_q_idx;
    uint32_t       qm_base_address;
    int            qm = qm_id;

    *qm_q_idx = NO_DATA;

    if ((hw_info == NULL) || (tree == NULL))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "No HW GSU linked to vport_id = %2d - ALARM\n", vport_id);
        return BCM_ERR_PARM;
    }

    queueList = &tree->queueList;
    queue_idx = findQueueIdx(queueList, db_queueId, &qm, &free_idx);

    if (queue_idx == NO_DATA)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "GSU[vport_id = %2d] - Queue[qm_id:db_queueId] = [ %1d 0x%8x) does not exists - ALARM\n", vport_id, qm_id, db_queueId);
        return TM_QUEUE_ID_UNASSIGNED_ERROR;
    }


    local_qm_q_idx = tm_queue_idx_to_local_qm_q_idx(queueList, queue_idx);
    if (address_type == TM_ADDRESS_GLOBAL)
    {
        qm_base_address = hw_info->queue_qm_base_address[qm_id];
        *qm_q_idx = local_qm_q_idx + qm_base_address;
    }
    else
        *qm_q_idx = local_qm_q_idx;

    /* bdmf_session_print(NULL, "tm_global_get_qm_queue_address  : qm_q_idx[type=%1d] (%5d) =  local_qm_q_idx(%5d) + hw_info[gsu_idx=%2d]->queue_qm_base_address[qm_id=%1d] (%5d)\n",
        address_type, (int)*qm_q_idx, (int)local_qm_q_idx, hw_info->gsu_idx, qm_id, (int)hw_info->queue_qm_base_address[qm_id]); */

    return BCM_ERR_OK;
}

/* Retrieve the vport_id (tmgroup_id) and local_qm_q_idx from a given qm_queue. */
bcmos_errno tm_global_get_queue_info_from_qm_queue(uint32_t qm_queue, bcmolt_vport_id_e *p_vport_id, uint16_t *p_local_qm_q_idx)
{
    bcmolt_vport_id_e vport_id;
    tm_hw_info *hw_info;

    for (vport_id = 0; vport_id < NUM_VPORTS; vport_id++)
    {
        uint32_t base_q;
        uint32_t num_queues;

        hw_info = tm_tree_get_hw_info_by_vport_id(vport_id);
        if (!hw_info)
            continue;

        base_q = hw_info->queue_qm_base_address[QM_DS];
        num_queues = tm_tree_get_allocated_queues(vport_id, QM_DS);

        if (qm_queue >= base_q && qm_queue < base_q + num_queues)
        {
            if (p_vport_id)
                *p_vport_id = vport_id;
            if (p_local_qm_q_idx)
                *p_local_qm_q_idx = qm_queue - base_q;
            return BCM_ERR_OK;
        }
    }

    return BCM_ERR_NOENT;
}

uint32_t tm_global_get_qm_base_address(bcmolt_vport_id_e vport_id, int qm_id)
{
    tm_hw_info *hw_info = tm_tree_get_hw_info_by_vport_id(vport_id);
    return hw_info->queue_qm_base_address[qm_id];
}

#define ACTION_NOP      0
#define ACTION_CREATE   1
#define ACTION_REMOVE   2
#define ACTION_MOVE     3

#ifdef ONU
bcmos_errno tm_global_queue_get_parent_type(uint32_t vport_id, uint32_t parent_db_nodeId, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection)
#else
bcmos_errno tm_global_queue_get_parent_type(const bcmolt_rdp_tm_queue_key_ext *key_ext, const bcmolt_rdp_tm_queue_cfg_data *data, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_queue_key *key               = key_ext->key;
    bcmolt_vport_id_e              vport_id          = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    tm_tree                       *tree              = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    int                            error_code;

    if (tree == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "Queue parent scheduler validation: No tree found - ALARM\n");
        return BCM_ERR_PARM;
    }

#ifdef ONU
    error_code = tm_tree_queue_get_parent_type(tree, parent_db_nodeId, sched_type, is_input_connection);
#else
    error_code = tm_tree_queue_get_parent_type(tree, key_ext, data, sched_type, is_input_connection);
#endif

    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

#ifdef ONU
bcmos_errno tm_global_queue_create_entry(uint32_t vport_id, tm_queue_config *queue_cfg, uint8_t state, int qm_id, tm_queue_set_state *queue_set_state, bcmos_bool is_new_queue_entry)
#else
bcmos_errno tm_global_queue_create_entry(const bcmolt_rdp_tm_queue_key_ext *key_ext, bcmolt_rdp_tm_queue_cfg_data *data, uint8_t state, int qm_id, tm_queue_set_state *queue_set_state, bcmos_bool is_new_queue_entry)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_queue_key *key               = key_ext->key;
    bcmolt_vport_id_e              vport_id          = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
    int                            queue_id          = (int)key->queue_id;
    int                            l4s               = (data->aqm_type == TM_QUEUE_AQM_TYPE_L4S);
#else
    int                            queue_id          = queue_cfg->queue_id;
    int                            l4s               = 0;
#ifdef DRV_TM_TREE_DBG
    uint32_t                       parent_db_nodeId  = queue_cfg->parent_db_node_id;
#endif
#endif
    tm_tree                       *tree              = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    uint16_t                       local_qm_q_idx[2] = {queue_set_state->local_qm_q_idx, NO_DATA};
    uint8_t                        id_connect[NB_BYTE_ID_CONNECT_EXT];
    uint8_t                        id_create[NB_BYTE_ID_CONNECT_EXT];
    int                            set_length[2]     = {queue_set_state->length,0};
    int                            set_l4s_queue_id  =  queue_set_state->l4s_queue_id;
    uint16_t                       queue_set_cfg[2];
    int                            idx;
    int                            error_code = NO_ERROR;
    int                            action;
    int                            id, i;
    uint32_t                       peak_rate;

    tm_util_bitmap_copy(id_connect, queue_set_state->id_connect, NB_QUEUE_ID_EXT, NB_QUEUE_ID, 0, NB_QUEUE_ID - 1);
    tm_util_bitmap_init(id_create, NB_QUEUE_ID_EXT, 0);

#ifdef DRV_TM_TREE_DBG
#ifdef ONU
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_create_entry  : Queue[qId:par_dbnId]    = [ %5d 0x%7x ] - Qset[lg:id_con:hw_q_idx:l4s_q_id] = [%1d:0x%2x:0x%4x:%2d] - Begin\n",
               queue_id, parent_db_nodeId, queue_set_state->length,queue_set_state->id_connect[0],queue_set_state->local_qm_q_idx,queue_set_state->l4s_queue_id);
#else
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_create_entry  : Queue[qId:dnId]         = [ %5d 0x%7x ] - Qset[lg:id_con:hw_q_idx:l4s_q_id] = [%1d:0x%2x:0x%4x:%2d] - Begin\n",
        queue_id,key->tm_sched_node_id, queue_set_state->length,queue_set_state->id_connect[0],queue_set_state->local_qm_q_idx,queue_set_state->l4s_queue_id);
#endif
#endif

    if (tree == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "Queue creation only applies to physical port not member of a logical port !\n");
        return BCM_ERR_PARM;
    }

    /* Sanity check wrt L4S and queue queue_id */
    if (( is_new_queue_entry && ( tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, queue_id, (l4s ? (NB_QUEUE_ID_EXT - 1) : queue_id)) ||
                                 (l4s && (set_l4s_queue_id >= 0))))
        ||
        (!is_new_queue_entry && (!tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, queue_id, queue_id) ||
                                 (l4s && (queue_id != set_l4s_queue_id))))
       )
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_create_entry  : l4s = %1d  queue_id = %1d  set_l4s_queue_id = %1d  id_connect = 0x%2x - new_q = %1d - ALARM  L4S/queue_id incoherency\n",
            l4s,queue_id,set_l4s_queue_id,id_connect[0],is_new_queue_entry);
        return BCM_ERR_PARM;
    }

    /* A L4S queue is implemented as 2 queues */
    if (set_l4s_queue_id >= 0)
    {
        /* Queue set contains one extra queue. ==> Adapt set parameters */
        set_length[0] += 1;
        tm_util_bitmap_set_bit(id_connect, NB_QUEUE_ID_EXT, set_l4s_queue_id + 1, set_l4s_queue_id + 1);
    }
    tm_util_bitmap_set_bit(id_create, NB_QUEUE_ID_EXT, queue_id, queue_id + (l4s ? 1 : 0));

    if (!is_new_queue_entry)
    {
        tm_queue queue = {};

        /* Reset Internal and Hardware tree modification lists */
        tm_util_object_list_reset(tree,FORWARD_ORDER);

        id = NB_QUEUE_ID_EXT - 1;
        for (i = (set_length[0] - 1); i >= 0; i--)
        {
            while (!tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, id, id))
                id--;

            queue_set_cfg[0] = (uint16_t)((i << 8) | set_length[0]);
               
            if (tm_util_bitmap_is_bit_set(id_create, NB_QUEUE_ID_EXT, id, id))
            {
#ifdef ONU
                error_code = tm_tree_queue_modify_shaping(tree, queue_cfg, qm_id, queue_set_cfg[0], local_qm_q_idx[0], &queue);
                error_code = error_code ? error_code : tm_global_update_queue_aqm_type(vport_id, queue_cfg, qm_id, local_qm_q_idx[0], &queue, i);
#else
                error_code = tm_tree_queue_modify_shaping(tree, key_ext, data, qm_id, queue_set_cfg[0], local_qm_q_idx[0], &queue);
#endif
                id--;
            }
            else
            {
                id--;
                continue;
            }

            if (error_code)
                break;

#ifndef ONU
            uint32_t          nb_member, member_idx;
            bcmolt_vport_id_e member_list[MAX_NUM_MEMBERS];
            bcmolt_vport_id_e member_vport_id;
            tm_hw_info       *hw_info;
            data_path_get_vport_member_list(vport_id, &nb_member, member_list, BCMOS_TRUE, BCMOS_FALSE);
            if ((queue.state & TM_OBJECT_STATE_ACTIVE_BIT) == 0)
            {
                /* likely NOK to adapt referred profiles in HW queue_context while queue is in use */
                if (!BCMOLT_FIELD_IS_SET(data, rdp_tm_queue_cfg_data, aggregation_profile_id))
                    data->aggregation_profile_id = (queue.peak_rate < MIN_AGGR_PEAK_RATE_THR) ? 0 : data_path_get_aggr_profile_by_vport_id(vport_id);
                if (!BCMOLT_FIELD_IS_SET(data, rdp_tm_queue_cfg_data, copy_decision_profile_id))
                    data->copy_decision_profile_id = drv_qm_get_copy_decision_profile_idx(queue.peak_rate);
            }
            for (member_idx = 0; member_idx < nb_member; member_idx++)
            {
                member_vport_id = member_list[member_idx];
                hw_info         = tm_tree_get_hw_info_by_vport_id(member_vport_id);
                /* update bac_profile_id */
                bcmolt_rdp_link_state tx_link_state = DB_GET_FIELD_RDP_PORT(cfg.tx_state, data_path_vport_port_type_get(member_vport_id), data_path_vport_port_index_get(member_vport_id));
                if ((queue.state & TM_OBJECT_STATE_ACTIVE_BIT) && (tx_link_state == BCMOLT_RDP_LINK_STATE_ACTIVE))
                    drv_qm_set_wred_profile(qm_id, i + local_qm_q_idx[0] + hw_info->queue_qm_base_address[qm_id], (queue.wred_aqm_cfg & 0xF));
            }
#endif
        }

        /* Apply or revert tree modifications */
        tm_util_object_list_apply_or_revert(tree, error_code);

        return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
    }

    /* If the new queue is part of an existing queue set, verify that no flow is attached */
    if ((set_length[0] > 0) && tm_tree_queue_is_active(tree,qm_id,local_qm_q_idx[0]))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_create_entry  : Queue_set[qm_id:local_qm_q_idx:length] = [ %1d : 0x%4x : %1d ]  -  Flow attached  -  ALARM  Can not add a new queue as flow is attached to the queue set\n",qm_id,local_qm_q_idx[0],set_length[0]);
        return BCM_ERR_PARM;
    }

    set_length[1]     = set_length[0] + (1 + l4s);
    queue_set_cfg[1]  = (uint16_t)((set_length[0] << 8) | set_length[1]);
    local_qm_q_idx[1] = local_qm_q_idx[0];

    error_code = tm_tree_queue_get_local_qm_q_idx(tree, qm_id, queue_set_cfg[1], &local_qm_q_idx[1]);
    if (error_code)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_create_entry  : tm_tree_queue_get_local_qm_q_idx  -  ALARM error_code = %d\n",error_code);
        return BCM_ERR_PARM;
    }

    /* Reset Internal and Hardware tree modification lists */
    tm_util_object_list_reset(tree,FORWARD_ORDER);

    /********************************************************************************************/
    /* Loop over the different queues from the queue set and take one of the following actions: */
    /*   - Create the new queue at current location                                             */
    /*   - Do nothing as the right queue is already at the current location                     */
    /*   - Move an existing queue to its new right location (=current location)                 */
    /********************************************************************************************/
    idx = set_length[0] - 1;
    id  = NB_QUEUE_ID_EXT;      /* Always foresee the possibility of a L4S queue */
    for (i = (set_length[1] - 1); i >= 0; i--)
    {
        queue_set_cfg[1] = (uint16_t)((i << 8) | set_length[1]);

        action = ACTION_NOP;
        while ((action == ACTION_NOP) && (id > 0))
        {
            id--;
            if (tm_util_bitmap_is_bit_set(id_create, NB_QUEUE_ID_EXT, id, id))
                action = ACTION_CREATE;
            else if (tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, id, id))
                action = ACTION_MOVE;
        };

        if (action == ACTION_CREATE)
        {
#ifdef ONU
            error_code = tm_tree_queue_create_entry(tree, queue_cfg, state, qm_id, queue_set_cfg[1], &local_qm_q_idx[1], &peak_rate);
#else
            error_code = tm_tree_queue_create_entry(tree, key_ext, data, state, qm_id, queue_set_cfg[1], &local_qm_q_idx[1], &peak_rate);
#endif
        }
        else if (action == ACTION_MOVE)
        {
            assert(idx >= 0);
            queue_set_cfg[0] = (uint16_t)((idx << 8) | set_length[0]);

            error_code = tm_tree_queue_move_entry(tree, qm_id, queue_set_cfg, local_qm_q_idx);

            idx--;
        }

        if (error_code)
            break;
    }

    if (!error_code)
    {
        /* Save new queue_set_state */
        tm_util_bitmap_set_bit(queue_set_state->id_connect, NB_QUEUE_ID, queue_id, queue_id);
        queue_set_state->local_qm_q_idx = local_qm_q_idx[1];
        queue_set_state->length        += 1;
        if (l4s)
            queue_set_state->l4s_queue_id = queue_id;
        tm_tree_update_available_queues(vport_id, qm_id, l4s ? -2 : -1);

#ifndef ONU
        /* Set default aggregation, copy decision, reservation profiles and buffer manager id if not set */
        if (!BCMOLT_FIELD_IS_SET(data, rdp_tm_queue_cfg_data, aggregation_profile_id))
            data->aggregation_profile_id = (peak_rate < MIN_AGGR_PEAK_RATE_THR) ? 0 : data_path_get_aggr_profile_by_vport_id(vport_id);
        if (!BCMOLT_FIELD_IS_SET(data, rdp_tm_queue_cfg_data, copy_decision_profile_id))
            data->copy_decision_profile_id = drv_qm_get_copy_decision_profile_idx(peak_rate);
        if (!BCMOLT_FIELD_IS_SET(data, rdp_tm_queue_cfg_data, reservation_profile_id))
            data->reservation_profile_id = DEFAULT_FPM_BUFFER_RESERVATION_PROFILE;
        if (!BCMOLT_FIELD_IS_SET(data, rdp_tm_queue_cfg_data, buffer_manager_id))
            data->buffer_manager_id = data_path_get_bufmng_counter_idx_by_vport_id(vport_id);
#else
#ifdef DRV_TM_TREE_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_create_entry  : Queue[qId:par_dbnId]    = [ %5d 0x%7x ] - Qset[lg:id_con:hw_q_idx:l4s_q_id] = [%1d:0x%2x:0x%4x:%2d] - End\n",
                   queue_id, parent_db_nodeId, queue_set_state->length,queue_set_state->id_connect[0],queue_set_state->local_qm_q_idx,queue_set_state->l4s_queue_id);
#endif
#endif
    }
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_create_entry  : ALARM - error_code = %d\n",error_code);

    /* Apply or revert tree modifications */
    tm_util_object_list_apply_or_revert(tree, error_code);

#if 0
    /* Print current tree */
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

#ifdef ONU
bcmos_errno tm_global_queue_get_parent_node_id_ext(uint32_t vport_id, int queue_id, int qm_id, tm_queue_set_state *queue_set_state, uint8_t *pnode_id_ext)
#else
bcmos_errno tm_global_queue_get_parent_node_id_ext(const bcmolt_rdp_tm_queue_key_ext *key_ext, int *qm_id, tm_queue_set_state *queue_set_state, uint8_t *pnode_id_ext)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_queue_key *key              = key_ext->key;
    bcmolt_vport_id_e              vport_id         = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
    int                            queue_id         = (int)key->queue_id;
    int                           *qm               = qm_id;
    tm_queue_set_state            *q_set_state;
#else
    int                            qm[2]            = { qm_id, NO_DATA};
    tm_queue_set_state            *q_set_state      = queue_set_state;
#endif
    tm_tree                       *tree             = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);

    uint32_t                       parent_db_nodeId;
    uint8_t                        node_id_ext;
    uint16_t                       local_qm_q_idx;
    uint8_t                        id_connect[NB_BYTE_ID_CONNECT_EXT];
    int                            set_length;
    uint16_t                       queue_set_cfg;
    int                            id;
    int                            i, idx;
    bcmos_bool                     queue_found      = BCMOS_FALSE;
    int                            error_code;

    if (tree == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_get_par_id_ext: No tree found - ALARM\n");
        return BCM_ERR_PARM;
    }

    /* Loop on the potential 2 qm's */
    for (i = 0; i < 2; i++)
    {
        if (qm[i] != NO_DATA)
        {
            idx            = qm[i];
#ifndef ONU
            q_set_state    = &queue_set_state[idx];
#endif
            set_length     = q_set_state->length;
            local_qm_q_idx = q_set_state->local_qm_q_idx;
            tm_util_bitmap_copy(id_connect, q_set_state->id_connect, NB_QUEUE_ID_EXT, NB_QUEUE_ID, 0, NB_QUEUE_ID - 1);

            if (!tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, queue_id, queue_id))
            {
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_get_par_id_ext: queue[qm:id] = [ %1d %1d ] - id_connect = 0x%2x - Queue does not exist - ALARM\n", qm[i], queue_id, id_connect[0]);
                return BCM_ERR_PARM;
            }

            id  =  0;
            idx = -1;
            tm_util_bitmap_unset_bit(id_connect, NB_QUEUE_ID_EXT, queue_id + 1, NB_QUEUE_ID_EXT - 1);
            while (tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, id, NB_QUEUE_ID_EXT - 1))
            {
                if (tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, id, id))
                    idx++;
                id++;
            }
            queue_set_cfg = (uint16_t)((idx << 8) | set_length);
            error_code    = tm_tree_queue_get_parent_db_nodeId(tree, qm[i], queue_set_cfg, local_qm_q_idx, &parent_db_nodeId);
            if (error_code)
                return BCM_ERR_PARM;

            node_id_ext = TM_SCHED_GET_NODE_ID_EXT(parent_db_nodeId);
            if (queue_found && (node_id_ext != *pnode_id_ext))
            {
                BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_get_par_id_ext: parent node_id_ext[qm0:qm1] = [ 0x%2x 0x%2x ] - parent_db_nodeId[qm1] = 0x%8x - node_id_ext incoherent - ALARM\n", *pnode_id_ext, node_id_ext, parent_db_nodeId);
                return BCM_ERR_PARM;
            }
            queue_found   = BCMOS_TRUE;
            *pnode_id_ext = node_id_ext;
        }
    }

    if (!queue_found)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_get_par_id_ext: queue[qm0:qm1] = [ %1d %1d ] - queue_id = %d - No queue found - ALARM\n", qm[0], qm[1], queue_id);
        return BCM_ERR_PARM;
    }
#ifdef DRV_TM_TREE_DBG
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO , drv_tm_global_log_id, "tm_global_queue_get_par_id_ext: queue[qm0:qm1] = [ %1d %1d ] - queue_id = %d - parent[node_id_ext:db_nodeId] = [ 0x%2x 0x%8x ]\n", qm[0], qm[1], queue_id, *pnode_id_ext, parent_db_nodeId);
#endif
        
    return BCM_ERR_OK;
}

#ifdef ONU
bcmos_errno tm_global_queue_remove_entry(uint32_t vport_id, uint32_t parent_db_nodeId, int queue_id, uint8_t *state, int qm_id, tm_queue_set_state *queue_set_state)
#else
bcmos_errno tm_global_queue_remove_entry(const bcmolt_rdp_tm_queue_key_ext *key_ext, const bcmolt_rdp_tm_queue_cfg_data *data, uint8_t *state, int qm_id, tm_queue_set_state *queue_set_state)
#endif
{
#ifndef ONU
    const bcmolt_rdp_tm_queue_key *key              = key_ext->key;
    bcmolt_vport_id_e              vport_id         = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
    int                            queue_id         = (int)key->queue_id;
    int                            l4s              = (data->aqm_type == TM_QUEUE_AQM_TYPE_L4S);
#else
    int                            l4s               = 0;
#endif
    tm_tree                       *tree             = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    uint16_t                       local_qm_q_idx[2] = {queue_set_state->local_qm_q_idx, NO_DATA};
    uint8_t                        id_connect[NB_BYTE_ID_CONNECT_EXT];
    uint8_t                        id_remove[NB_BYTE_ID_CONNECT_EXT];
    int                            set_length[2]    = {queue_set_state->length,0};
    int                            set_l4s_queue_id =  queue_set_state->l4s_queue_id;
    uint16_t                       queue_set_cfg[2];
    int                            idx;
    int                            error_code       = BCM_ERR_OK;
    int                            action;
    int                            id, i;

    tm_util_bitmap_copy(id_connect, queue_set_state->id_connect, NB_QUEUE_ID_EXT, NB_QUEUE_ID, 0, NB_QUEUE_ID - 1);
    tm_util_bitmap_init(id_remove, NB_QUEUE_ID_EXT, 0);

#ifdef DRV_TM_TREE_DBG
#ifdef ONU
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_remove_entry  : Queue[qId:par_dbnId]    = [ %5d 0x%6x ]- Qset[lg:id_con:hw_q_idx:l4s_q_id] = [%1d:0x%2x:0x%4x:%2d]\n",
               queue_id, parent_db_nodeId, queue_set_state->length, queue_set_state->id_connect[0], queue_set_state->local_qm_q_idx, queue_set_state->l4s_queue_id);
#else
    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_remove_entry  : Queue[qId:par_dbnId]    = [ %5d 0x%6x ]- Qset[lg:id_con:hw_q_idx:l4s_q_id] = [%1d:0x%2x:0x%4x:%2d]\n",
               queue_id, key->tm_sched_node_id, queue_set_state->length, queue_set_state->id_connect[0], queue_set_state->local_qm_q_idx, queue_set_state->l4s_queue_id);
#endif
#endif

    if ((qm_id == NO_DATA) || (set_length[0] == 0))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_remove_entry  : Queue_set[qm_id:local_qm_q_idx:length] = [ %1d : 0x%4x : %1d ]  - ALARM  Incoherent input\n", qm_id,local_qm_q_idx[0],set_length[0]);
        return BCM_ERR_PARM;
    }

    /* If the queue is part of an existing queue set, verify that no flow is attached */
    if ((set_length[0] > 0) && tm_tree_queue_is_active(tree, qm_id, local_qm_q_idx[0]))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_remove_entry  : Queue_set[qm_id:local_qm_q_idx:length] = [ %1d : 0x%4x : %1d ]  -  Flow attached  -  ALARM  Can not remove a queue as flow is attached to the queue set\n",qm_id,local_qm_q_idx[0],set_length[0]);
        return BCM_ERR_PARM;
    }

    /* Sanity check wrt L4S */
    if (l4s && (queue_id != set_l4s_queue_id))
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_remove_entry  : l4s = %1d  queue_id = %1d  set_l4s_queue_id = %1d  id_connect = 0x%2x  -  ALARM  L4S queue should be the last queue of the queue set\n",l4s,queue_id,set_l4s_queue_id,id_connect[0]);
        return BCM_ERR_PARM;
    }

    /* Reset Internal and Hardware tree modification lists */
    tm_util_object_list_reset(tree,FORWARD_ORDER);

    /* A L4S queue is implemented as 2 queues */
    if (set_l4s_queue_id >= 0)
    {
        /* Queue set contains one extra queue. ==> Adapt set parameters */
        set_length[0] += 1;
        tm_util_bitmap_set_bit(id_connect, NB_QUEUE_ID_EXT, set_l4s_queue_id + 1, set_l4s_queue_id + 1);
    }

    tm_util_bitmap_set_bit(id_remove , NB_QUEUE_ID_EXT, queue_id, queue_id + (l4s ? 1 : 0));
    set_length[1]   = set_length[0] - (1 + l4s);

    /********************************************************************************************/
    /* Loop over the different queues from the queue set and take one of the following actions: */
    /*   - Remove the requested queue at current location                                       */
    /*   - Do nothing as the right queue is already at the current location                     */
    /*   - Move an existing queue to its new right location (=current location)                 */
    /********************************************************************************************/
    idx = 0;
    id  = -1;
    for (i = 0; i < set_length[0]; i++)
    {
        queue_set_cfg[0] = (uint16_t)((i << 8) | set_length[0]);

        action = ACTION_NOP;
        while ((action == ACTION_NOP) && (id < (NB_QUEUE_ID_EXT - 1)))
        {
            id++;
            if (tm_util_bitmap_is_bit_set(id_remove, NB_QUEUE_ID_EXT, id, id))
                action = ACTION_REMOVE;
            else if (tm_util_bitmap_is_bit_set(id_connect, NB_QUEUE_ID_EXT, id, id))
                action = ACTION_MOVE;
        }

        if (action == ACTION_REMOVE)
        {
#ifdef ONU
            error_code = tm_tree_queue_remove_entry(tree, parent_db_nodeId, queue_id, state, qm_id, queue_set_cfg[0], local_qm_q_idx[0]);
#else
            error_code = tm_tree_queue_remove_entry(tree, key_ext, data, state, qm_id, queue_set_cfg[0], local_qm_q_idx[0]);
#endif
        }
        else if (action == ACTION_MOVE)
        {
            local_qm_q_idx[1] = local_qm_q_idx[0];
            queue_set_cfg[1]  = (uint16_t)((idx << 8) | set_length[1]);

            error_code = tm_tree_queue_move_entry(tree, qm_id, queue_set_cfg, local_qm_q_idx) ;
            idx++;
        }

        if (error_code)
            break;
    }

    if (!error_code)
    {
        tm_util_bitmap_unset_bit(queue_set_state->id_connect, NB_QUEUE_ID, queue_id, queue_id);
        queue_set_state->local_qm_q_idx = local_qm_q_idx[1];
        queue_set_state->length        -= 1;
        if (l4s)
            queue_set_state->l4s_queue_id = -1;
        tm_tree_update_available_queues(vport_id, qm_id, l4s ? 2 : 1);

#ifdef DRV_TM_TREE_DBG
        BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_remove_entry  : Queue[qId:par_dbnId]    = [ %5d 0x%6x ]- Qset[lg:id_con:hw_q_idx:l4s_q_id] = [%1d:0x%2x:0x%4x:%2d]\n",
                   queue_id, parent_db_nodeId, queue_set_state->length, queue_set_state->id_connect[0], queue_set_state->local_qm_q_idx, queue_set_state->l4s_queue_id);
#endif
    }
    else
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "tm_global_queue_remove_entry  : ALARM - error_code = %d\n",error_code);

    /* Apply or revert tree modifications */
    tm_util_object_list_apply_or_revert(tree, error_code);

#if 0
    /* Print current tree */
    tm_tree_print_tree_full_struct(NULL, tree, tree_file_idx, 1); tree_file_idx++;
#endif

    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

#ifdef ONU
bcmos_errno tm_global_init_q_context_and_aqm(uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx)
#else
bcmos_errno tm_global_init_q_context_and_aqm(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx)
#endif
{
    bcmos_errno err = BCM_ERR_OK;

#ifndef ONU
    bcmolt_vport_id_e vport_id        = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    bcmolt_vport_id_e vport_id_master = data_path_get_vport_id_master(vport_id);
    tm_tree          *tree            = tm_tree_get_tree_by_vport_id(vport_id_master, DEFAULT_TREE, BCMOS_FALSE);
    tm_queue_list    *queueList       = &tree->queueList;
    uint16_t          queue_idx       = tm_queue_local_qm_q_idx_to_idx   (queueList, local_qm_q_idx, qm_id);     /* queue index in the local GSU internal queue list */
    uint16_t          queue_idx_hw    = tm_queue_local_qm_q_idx_to_hw_idx(queueList, local_qm_q_idx, qm_id);     /* queue index in the local GSU hardware queue list */
    tm_queue         *queue           = &queueList->queueData[queue_idx];
    rdpa_port_type    port_type       = data_path_vport_port_type_get(vport_id_master);

#ifndef ONU
    bcmolt_rdp_tm_queue_key tree_vport_id_key =
    {
        .port_type           = data_path_vport_port_type_get(vport_id_master),
        .port_index          = data_path_vport_port_index_get(vport_id_master),
        .tm_sched_node_id    = key->tm_sched_node_id,
        .tm_sched_subnode_id = key->tm_sched_subnode_id,
        .queue_id            = key->queue_id
    };
#endif

    uint32_t          nb_member, member_idx;
    bcmolt_vport_id_e member_list[MAX_NUM_MEMBERS];
    bcmolt_vport_id_e member_vport_id;
    tm_hw_info       *hw_info;
    uint8_t           gsu_idx;
    uint8_t           tm_runner_idx;
    uint16_t          runner_queue_idx;
#ifndef ONU
    uint16_t          global_qm_q_idx;
#else
    uint32_t          global_qm_q_idx;
#endif

    data_path_get_vport_member_list(vport_id, &nb_member, member_list, BCMOS_TRUE, BCMOS_FALSE);

#ifndef ONU
    /* Init QM queue_context and AQM type/enable */
    const db_rec_rdp_tm_queue *rdp_tm_queue = db_open_read_rdp_tm_queue(rdp_tm_queue_compact_key(&tree_vport_id_key));
    if (!rdp_tm_queue)
        return BCM_ERR_INTERNAL;

    if (rdp_tm_queue_is_valid_hw_queue(&rdp_tm_queue->cfg))
#endif
    {
        uint8_t      wred_profile   = queue->wred_aqm_cfg & 0xF;
        uint8_t      aqm_enabled    = (queue->wred_aqm_cfg>>4) & 0x1;
        rdd_aqm_type aqm_type       = (queue->wred_aqm_cfg>>5) & 0x7;
#ifndef ONU
        uint8_t  aggr_profile       = rdp_tm_queue->cfg.aggregation_profile_id;
        uint8_t  copy_dec_profile   = rdp_tm_queue->cfg.copy_decision_profile_id;
        uint8_t  res_profile        = rdp_tm_queue->cfg.reservation_profile_id;
        uint8_t  bufmng_counter_idx = rdp_tm_queue->cfg.buffer_manager_id;
#else
        uint8_t  aggr_profile       = 0;
        uint8_t  copy_dec_profile   = drv_qm_get_copy_decision_profile_idx(queue->peak_rate);
        uint8_t  res_profile        = queue->res_profile_index;
        uint8_t  bufmng_counter_idx;

        if  (local_qm_q_idx >= drv_qm_get_sq_start() &&  local_qm_q_idx <= drv_qm_get_sq_end())
            bufmng_counter_idx = BUF_MNG_BE1_GROUP_CNTR;
        else
        {
          if ((local_qm_q_idx >= drv_qm_get_us_start() &&  local_qm_q_idx <= drv_qm_get_us_end()) ||
              (local_qm_q_idx >= drv_qm_get_ds_start() && local_qm_q_idx <= drv_qm_get_ds_end()))
          {
              bufmng_counter_idx = BUF_MNG_WIRED_GROUP_CNTR;
          }
          else
          {
              bufmng_counter_idx = BUF_MNG_ALL_PASS_CNTR;
          }
          /* TODO: DHD-WLAN */
        }
#endif
        /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_init_q_cntxt_and_aqm: Queue[idx:dqId:Qset]    = [ %5d 0x%7x 0x%4x      ] - wred_aqm_cfg =         0x%2x - INIT AQM & WRED\n",
            queue_idx, queue->db_queueId, queue->queue_set_cfg, queue->wred_aqm_cfg); */

        for (member_idx = 0; member_idx < nb_member; member_idx++)
        {
            uint8_t _wred_profile = wred_profile;
            member_vport_id = member_list[member_idx];
            hw_info         = tm_tree_get_hw_info_by_vport_id(member_vport_id);

            if (hw_info == NULL)
                err = BCM_ERR_INTERNAL;

#ifndef ONU
            bcmolt_rdp_link_state tx_link_state = DB_GET_FIELD_RDP_PORT(cfg.tx_state, data_path_vport_port_type_get(member_vport_id), data_path_vport_port_index_get(member_vport_id));
#endif

            global_qm_q_idx  = local_qm_q_idx + hw_info->queue_qm_base_address[qm_id];
            gsu_idx          = hw_info->gsu_idx;
            runner_queue_idx = queue_idx_hw   + hw_info->rnr_base_q_qm_ds;
            tm_runner_idx    = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);

            /* reset PD FIFO pointers and queue data status */
            err = err ? err : drv_qm_reset_pd_fifo_ptr(global_qm_q_idx);
            err = err ? err : drv_gsu_set_queue_data_entry(queue, hw_info->queue_data_base_address, queue_idx_hw, TM_OBJECT_RESET_STATUS);

            if (bufmng_counter_idx == BUFFER_MANAGER_INDEX_TAKEN_FROM_PORT)
#ifndef ONU
                bufmng_counter_idx = data_path_get_bufmng_counter_idx_by_vport_id(member_vport_id);
#else
                bufmng_counter_idx = 0;
#endif

#ifndef ONU
            if (tx_link_state != BCMOLT_RDP_LINK_STATE_ACTIVE)
                /* override to keep queue closed while writing all other q_context parameters */
                _wred_profile = QM_WRED_PROFILE_DROP_ALL;
            else
#endif
            {
#ifndef ONU
                err = err ? err : drv_qm_set_aqm_context(qm_id, global_qm_q_idx, aqm_enabled, aqm_type);
#else
                err = err ? err : drv_qm_set_aqm_context(global_qm_q_idx, aqm_enabled, aqm_type);
#endif
                err = err ? err : rdd_set_aqm_type(tm_runner_idx, aqm_type, runner_queue_idx);                                
            }

            /* set wred_profile as last */
#ifndef ONU
            err = err ? err : drv_qm_init_q_context(qm_id, global_qm_q_idx, _wred_profile, aqm_type, aggr_profile, copy_dec_profile, res_profile, bufmng_counter_idx);
#else
            if ((vport_id_master == TMGROUP_CPU0) || ((vport_id_master == TMGROUP_SERVICE_Q) && IS_SERVICE_Q_FOR_CPU(queue_idx)))
            {
                err = err ? err : drv_qm_init_q_context(global_qm_q_idx, _wred_profile, aqm_type, QM_AGGR_PROF_DISABLED, copy_dec_profile, 
                                                        res_profile, bufmng_counter_idx, 0 /*exclusive_priority*/, 
                                                        DDR_SPARE_ROOM_CPU_RX, DDR_SPARE_ROOM_CPU_RX, NULL);
            }
            else if ((vport_id_master == TMGROUP_SERVICE_Q) && IS_SERVICE_Q_FOR_DHD(queue_idx))
            {
                /* Note that DDR_SPARE_ROOM_DHD_TX means DDR_NON_AGG is set, i.e. packets will be put in DDR regardless of the copy_dec_profile. */
                err = err ? err : drv_qm_init_q_context(global_qm_q_idx, QM_WRED_PROFILE_CPU_RX, aqm_type, QM_AGGR_PROF_DISABLED, copy_dec_profile, 
                                                        0 /*res_profile*/, BUF_MNG_ALL_PASS_CNTR, 1 /*exclusive_priority*/,
                                                        DDR_SPARE_ROOM_DHD_TX, DDR_SPARE_ROOM_DHD_TX, NULL);
            }
            else if ((vport_id_master == TMGROUP_WAN0) && ((port_type == rdpa_port_epon) || (port_type == rdpa_port_xepon)))
            {
                /* X/EPON overload spare_room_profile_1 */
                drv_qm_epon_overhead_cfg epon_overhead_cfg = {};
                epon_overhead_cfg._802_1ae_overhead = QM_EPON_802_1AE_OVERHEAD_DEFAULT;
                epon_overhead_cfg.fec_overhead = QM_EPON_FEC_OVERHEAD_DEFAULT;
                epon_overhead_cfg.sci_overhead = QM_EPON_SCI_OVERHEAD_DEFAULT;

                /* Use QSTAT or default spare room profile as the default profile (worst case profile) */
                err = err ? err : drv_qm_init_q_context(global_qm_q_idx, _wred_profile, aqm_type, aggr_profile, copy_dec_profile, 
                                                        res_profile, bufmng_counter_idx, 0 /*exclusive_priority*/, 
                                                        DDR_SPARE_ROOM_QSTAT_OR_DEFAULT, 0 /* d/c */, &epon_overhead_cfg);
            }
            else
            {
                /* Use QSTAT or default spare room profile as secondary profile */
                err = err ? err : drv_qm_init_q_context(global_qm_q_idx, _wred_profile, aqm_type, aggr_profile, copy_dec_profile, 
                                                        res_profile, bufmng_counter_idx, 0 /*exclusive_priority*/, 
                                                        DDR_SPARE_ROOM_DEFAULT, DDR_SPARE_ROOM_QSTAT_OR_DEFAULT, NULL);
            }
#endif

        }
    }
#ifndef ONU
    else
        err = BCM_ERR_PARM;

    db_close_read_rdp_tm_queue(rdp_tm_queue);
#endif

    return err;
}

bcmos_errno tm_global_update_queue_aqm_type(uint32_t vport_id, tm_queue_config *queue_cfg, int qm_id, uint16_t local_qm_q_idx, tm_queue *queue, int queue_idx_offset)
{
    bcmos_errno       err = BCM_ERR_OK;
    uint32_t          nb_member, member_idx;
    bcmolt_vport_id_e member_list[MAX_NUM_MEMBERS];
    tm_hw_info       *hw_info;

    /* Update queue's AQM configuration (preserve WRED profile, update AQM portion) */
    uint8_t new_wred_aqm_cfg = tm_queue_get_wred_aqm_cfg(queue_cfg, 0);  // l4s=0 for ONU
    uint8_t aqm_enabled      = (new_wred_aqm_cfg >> 4) & 0x1;
    rdd_aqm_type aqm_type    = (new_wred_aqm_cfg >> 5) & 0x7;
    queue->wred_aqm_cfg = (queue->wred_aqm_cfg & 0x0F) | (new_wred_aqm_cfg & 0xF0);

    /* Update both QM AQM context and RDD AQM type for all members (similar to tm_global_init_q_context_and_aqm) */
    data_path_get_vport_member_list(vport_id, &nb_member, member_list, BCMOS_TRUE, BCMOS_FALSE);
    for (member_idx = 0; member_idx < nb_member && !err; member_idx++)
    {
        hw_info = tm_tree_get_hw_info_by_vport_id(member_list[member_idx]);
        if (hw_info)
        {
            uint32_t global_qm_q_idx  = local_qm_q_idx + queue_idx_offset + hw_info->queue_qm_base_address[qm_id];
            uint16_t runner_queue_idx = local_qm_q_idx + queue_idx_offset + hw_info->rnr_base_q_qm_ds;
            uint8_t  tm_runner_idx    = TM_RNR_IDX_FROM_GSU_IDX(hw_info->gsu_idx);

            /* Update the queue context, used on the enqueue side (egress PD). */
            err = err ? err : drv_qm_set_timestamp_res_profile(global_qm_q_idx, aqm_type);

            /* Update the AQM context, used on the dequeue side (QM UpdateFifo). */
            err = err ? err : drv_qm_set_aqm_context(global_qm_q_idx, aqm_enabled, aqm_type);

            /* Update the AQM type in the TM Runner. */
            err = err ? err : rdd_set_aqm_type(tm_runner_idx, aqm_type, runner_queue_idx);

            if (err)
                break;
        }
        else
            err = BCM_ERR_INTERNAL;
    }

    return err;
}

#ifdef ONU
bcmos_errno tm_global_queue_attach_flow(uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx)
#else
bcmos_errno tm_global_queue_attach_flow(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx)
#endif
{
#ifndef ONU
    bcmolt_vport_id_e vport_id = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    tm_tree          *tree     = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    uint16_t          connected_count;
    int               error_code;
    bcmos_errno       err;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_attach_flow   : tree[vport_id:type] = [ %3d 0x%02x ]  -  [qm_id:local_qm_q_idx] = [ %1d %4d ]\n",tree->vport_id,tree->type,qm_id,local_qm_q_idx); */

    if (tree == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "Attach flow error - No tree for vport_id = %d\n", vport_id);
        return BCM_ERR_PARM;
    }

    /* Reset Internal and Hardware tree modification lists */
#ifdef ROOT_TO_LEAF_ACTIVATION
    tm_util_object_list_reset(tree,REVERSE_ORDER);
#else
    tm_util_object_list_reset(tree,FORWARD_ORDER);
#endif

#ifdef ONU
    tm_global_get_queue_connected_count(vport_id, qm_id, local_qm_q_idx, 1, &connected_count);
#else
    tm_global_get_queue_connected_count(key, qm_id, local_qm_q_idx, 1, &connected_count);
#endif

    error_code = tm_tree_queue_attach_flow(tree, qm_id, local_qm_q_idx);

    /* Apply or revert tree modifications */
    tm_util_object_list_apply_or_revert(tree, error_code);

    if ((!error_code) && (connected_count == 0))
    {
#ifdef ONU
        err = tm_global_init_q_context_and_aqm(vport_id, qm_id, local_qm_q_idx);
#else
        err = tm_global_init_q_context_and_aqm(key, qm_id, local_qm_q_idx);
#endif
        if (err)
            return err;
    }

    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

#ifdef ONU
bcmos_errno tm_global_queue_detach_flow(uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx, bcmos_bool *is_flushed)
#else
bcmos_errno tm_global_queue_detach_flow(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx, bcmos_bool *is_flushed)
#endif
{
#ifndef ONU
    bcmolt_vport_id_e vport_id = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    tm_tree          *tree     = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    int               error_code;

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_detach_flow   : tree[vport_id:type] = [ %3d 0x%02x ]  -  [qm_id:local_qm_q_idx] = [ %1d %4d ]\n",tree->vport_id,tree->type,qm_id,local_qm_q_idx); */

    error_code = tm_tree_queue_detach_flow(tree, qm_id, local_qm_q_idx, -1, BCMOS_TRUE, is_flushed);

    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

#ifdef ONU
bcmos_errno tm_global_queue_detach_entry(uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx, uint8_t *flush_bitmap)
#else
bcmos_errno tm_global_queue_detach_entry(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx, uint8_t *flush_bitmap)
#endif
{
#ifndef ONU
    bcmolt_vport_id_e vport_id = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    tm_tree   *tree            = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    bcmos_bool is_cfg_changed  = BCMOS_FALSE;
    int        error_code      = 0;
    int        idx;     /* relative address wrt local_qm_q_idx */

    /* BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, "tm_global_queue_detach_entry  : tree[vport_id:type] = [ %3d 0x%02x ]  -  [qm_id:local_qm_q_idx] = [ %1d %4d ]\n",tree->vport_id,tree->type,qm_id,local_qm_q_idx); */

    /* Reset Internal and Hardware tree modification lists */
#ifdef ROOT_TO_LEAF_ACTIVATION
    tm_util_object_list_reset(tree,FORWARD_ORDER);
#else
    tm_util_object_list_reset(tree,REVERSE_ORDER);

    tm_tree_object_list_hw_wait(tree, 150);     /* Wait 150us in order for the HW to run at least one RL update pass */
#endif

    /* Check if to-be-detached queue are RL enabled. If RL enabled, artificially increase the RL increment and */
    /* wait long enough to guarantee a RL update before removing queue from HW queue data memory               */
    idx = 0;
    while ((error_code == 0) && tm_util_bitmap_is_bit_set(flush_bitmap, NB_QUEUE_ID_EXT, idx, NB_QUEUE_ID_EXT - 1))
    {
        if (tm_util_bitmap_is_bit_set(flush_bitmap, NB_QUEUE_ID_EXT, idx, idx))
            error_code = tm_tree_queue_maximize_rl_inc(tree, qm_id, local_qm_q_idx + idx, &is_cfg_changed);
        idx++;
    }

#ifdef ROOT_TO_LEAF_ACTIVATION
    tm_tree_object_list_hw_wait(tree, 150);     /* Wait 150us in order for the HW to run at least one RL update pass */
#endif

    if (is_cfg_changed)
        tm_util_object_list_apply_or_revert(tree, error_code);
    else
        tm_util_object_list_release(tree);

    idx = 0;
    while ((error_code == 0) && tm_util_bitmap_is_bit_set(flush_bitmap, NB_QUEUE_ID_EXT, idx, NB_QUEUE_ID_EXT - 1))
    {
        if (tm_util_bitmap_is_bit_set(flush_bitmap, NB_QUEUE_ID_EXT, idx, idx))
        {
            /* Reset Internal and Hardware tree modification lists */
#ifdef ROOT_TO_LEAF_ACTIVATION
            tm_util_object_list_reset(tree,FORWARD_ORDER);
#else
            tm_util_object_list_reset(tree,REVERSE_ORDER);
#endif
            
            error_code = tm_tree_queue_detach_entry(tree, qm_id, local_qm_q_idx + idx);

            /* Apply or revert tree modifications */
            tm_util_object_list_apply_or_revert(tree, error_code);
        }
        idx++;
    }
        
    return (error_code ? BCM_ERR_PARM : BCM_ERR_OK);
}

#ifdef ONU
bcmos_errno tm_global_get_queue_connected_count(uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx, int nb_queue, uint16_t *connected_count)
#else
bcmos_errno tm_global_get_queue_connected_count(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx, int nb_queue, uint16_t *connected_count)
#endif
{
#ifndef ONU
    bcmolt_vport_id_e vport_id  = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
#endif
    tm_tree          *tree      = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    tm_queue_list    *queueList = &tree->queueList;
    uint16_t          queue_idx = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);
    tm_queue         *queue     = &queueList->queueData[queue_idx];
    int               count     = 0;
    int               i;

    for (i = 0; i < nb_queue; i++, queue++)
        count += queue->connected_count;

    *connected_count = count;

    return BCM_ERR_OK;
}

#ifndef ONU
int tm_global_get_queue_set_connected_count(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx)
{
    bcmolt_vport_id_e vport_id  = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
    tm_tree          *tree      = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_TRUE);
    tm_queue_list    *queueList = &tree->queueList;
    uint16_t          queue_idx = tm_queue_local_qm_q_idx_to_idx(queueList, local_qm_q_idx, qm_id);
    tm_queue         *queue     = &queueList->queueData[queue_idx];
    int               length    = queue->queue_set_cfg & 0xFF;
    int               rel_idx   = (queue->queue_set_cfg >> 8) & 0xFF;
    int               connected_count;
    
    connected_count = 0;
    queue_idx      -= rel_idx;
    queue           = &queueList->queueData[queue_idx];

    while (length > 0)
    {
        connected_count += queue->connected_count;
        queue++;
        length--;
    }

    return connected_count;
}

bcmos_errno tm_global_queue_flush(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx)
{
    bcmos_errno       err       = BCM_ERR_OK;
    bcmolt_vport_id_e vport_id  = rdp_port_mapping_port_to_vport(key->port_type, key->port_index);
    tm_tree          *tree      = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);

    if (tree == NULL)
        return BCM_ERR_PARM;

    err = tm_tree_queue_flush(tree, qm_id, local_qm_q_idx);

    return err;
}
#endif

bcmos_errno tm_global_wait_empty_queues(bcmolt_vport_id_e vport_id, int qm_id, uint16_t local_qm_q_idx, uint8_t *flush_bitmap)
{
    bcmos_errno       err       = BCM_ERR_OK;
    tm_tree          *tree      = tm_tree_get_tree_by_vport_id(vport_id, DEFAULT_TREE, BCMOS_FALSE);
    int               idx;      /* relative address wrt local_qm_q_idx */

    if (tree == NULL)
        return BCM_ERR_PARM;

    idx = 0;
    while ((err == BCM_ERR_OK) && tm_util_bitmap_is_bit_set(flush_bitmap, NB_QUEUE_ID_EXT, idx, NB_QUEUE_ID_EXT - 1))
    {
        if (tm_util_bitmap_is_bit_set(flush_bitmap, NB_QUEUE_ID_EXT, idx, idx))
            err = tm_tree_queue_wait_empty(tree, qm_id, local_qm_q_idx + idx);
        idx++;
    }

    return err;
}

#ifndef ONU
bcmos_errno tm_global_set_queue_stats_mode(const bcmolt_rdp_tm_queue_stats_mode stats_mode)
{
    bcmos_errno rc = BCM_ERR_OK;

    uint8_t drop_cnt_max_occupancy_select;
    uint8_t drop_cnt_wred_drops;

    if (stats_mode == BCMOLT_RDP_TM_QUEUE_STATS_MODE_MAX_FILLING_LEVEL)
    {
        drop_cnt_max_occupancy_select = 1;
        drop_cnt_wred_drops = 0;
    }
    else
    {
        drop_cnt_max_occupancy_select = 0;
        drop_cnt_wred_drops = (stats_mode == BCMOLT_RDP_TM_QUEUE_STATS_MODE_WRED_DROP_STATS) ? 1 : 0;
    }
    rc = drv_qm_set_queue_stats_mode(drop_cnt_max_occupancy_select, drop_cnt_wred_drops);

    return rc;
}
#endif

uint16_t tm_global_get_runner_queue_idx(bcmolt_vport_id_e phy_vport_id, int qm_id, uint16_t local_qm_q_idx)
{
    tm_hw_info       *hw_info      = tm_tree_get_hw_info_by_vport_id(phy_vport_id);
    tm_tree          *tree         = tm_tree_get_tree_by_vport_id(phy_vport_id, DEFAULT_TREE, BCMOS_FALSE);
    tm_queue_list    *queueList    = &tree->queueList;
    uint16_t          gsu_queue_id = tm_queue_local_qm_q_idx_to_hw_idx(queueList, local_qm_q_idx, qm_id);

    return gsu_queue_id + (hw_info ? hw_info->rnr_base_q_qm_ds : 0);
}

static bcmos_errno _tm_global_resolve_queue_hw_info(bcmolt_vport_id_e phy_vport_id, uint32_t global_qm_q_idx,
    tm_hw_info **p_hw_info, uint16_t *p_runner_queue_idx, const char *caller_name)
{
    tm_hw_info *hw_info;
    uint32_t qm_base_address;
    uint16_t local_qm_q_idx;

    /* Get hardware info for the vport */
    hw_info = tm_tree_get_hw_info_by_vport_id(phy_vport_id);
    if (hw_info == NULL)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "%s: No HW GSU linked to vport_id = %2d - ALARM\n", caller_name, phy_vport_id);
        return BCM_ERR_PARM;
    }

    /* Convert global QM queue index to runner-local queue index following GSU driver pattern */
    qm_base_address = tm_global_get_qm_base_address(phy_vport_id, QM_DS);

    if (global_qm_q_idx < qm_base_address)
    {
        BCM_LOG_TM(DEV_LOG_LEVEL_ERROR, drv_tm_global_log_id, "%s: Invalid global_qm_q_idx (%d) < qm_base_address (%d) for vport_id = %2d\n", 
                   caller_name, global_qm_q_idx, qm_base_address, phy_vport_id);
        return BCM_ERR_PARM;
    }

    local_qm_q_idx = global_qm_q_idx - qm_base_address;
    *p_runner_queue_idx = tm_global_get_runner_queue_idx(phy_vport_id, QM_DS, local_qm_q_idx);
    *p_hw_info = hw_info;

    return BCM_ERR_OK;
}

bcmos_errno tm_global_disable_queue(bcmolt_vport_id_e phy_vport_id, uint32_t global_qm_q_idx, bdmf_boolean disable)
{
    bcmos_errno err = BCM_ERR_OK;
    uint16_t runner_queue_idx;
    tm_hw_info *hw_info = NULL;

    err = _tm_global_resolve_queue_hw_info(phy_vport_id, global_qm_q_idx, &hw_info, &runner_queue_idx, __FUNCTION__);
    if (err)
        return err;

    BCM_LOG_TM(DEV_LOG_LEVEL_INFO, drv_tm_global_log_id, 
               "tm_global_disable_queue: vport_id=%d global_gsu_idx=%d global_qm_q_idx=%d runner_queue_idx=%d disable=%d\n",
               phy_vport_id, hw_info->gsu_idx, global_qm_q_idx, runner_queue_idx, disable);

    /* Call RDD function to set force_excessive_delay */
    err = rdd_force_excessive_delay_on_queue(hw_info->gsu_idx, runner_queue_idx, disable);

    /* Make sure at least one UpdateAQM wake-up has happened when returning from the function,
     * so that we're sure the excessive delay is enabled/disabled for the queue. */
    bdmf_usleep(RDD_TM_AQM_TIMER_VALUE_US);

    return err;
}

bcmos_errno tm_global_set_queue_aqm_stats_enable(bcmolt_vport_id_e phy_vport_id, uint32_t global_qm_q_idx, bdmf_boolean enable)
{
    bcmos_errno err = BCM_ERR_OK;
    uint16_t runner_queue_idx;
    tm_hw_info *hw_info = NULL;

    err = _tm_global_resolve_queue_hw_info(phy_vport_id, global_qm_q_idx, &hw_info, &runner_queue_idx, __FUNCTION__);
    if (err)
        return err;

    /* Call RDD function to set stats_enable. The function expects a GSU-relative queue ID. */
    err = rdd_aqm_stats_enable_on_queue(hw_info->gsu_idx, runner_queue_idx - hw_info->rnr_base_q_qm_ds, enable);

    return err;
}
