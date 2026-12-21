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

#ifndef TM_TREE_H
#define TM_TREE_H

#include "drv_tm_common.h"
#include "drv_tm_inp_info_mem_mgmt.h"
#include "drv_tm_sched_mem_mgmt.h"

#ifdef ONU
#include "rdp_platform.h"
#include "rdpa_types.h"
#include "rdd.h"
#include "data_path_init.h"
#else
#include "bcm_dev_log.h"
#include "data_path_init.h"
#include <bcmcli.h>
#endif

/* GSU Tree params defining maximum tree size */
typedef struct tm_tree_nb_objects
{
    uint16_t number_of_node_units;
    uint16_t number_of_queues;
    uint16_t number_of_inputs;
    uint16_t number_of_uwide_nodes;
} tm_tree_nb_objects;

typedef struct tm_tree_size_params
{
    uint16_t number_of_node_units;
    uint16_t number_of_queues;
    uint16_t number_of_queues_qm_ds;
    uint16_t number_of_queues_qm_us;
    uint16_t number_of_queues_qm_ds_int;
    uint16_t number_of_queues_qm_us_int;
    uint16_t number_of_inputs;
    uint16_t number_of_uwide_nodes;
} tm_tree_size_params;

/* Tree characteristic macro's */
#define SMALL_TREE              0
#define LARGE_TREE              1

#define DEFAULT_TREE            0
#define PRIVATE_TREE            1
#define MASTER_TREE             2

/* Tree type bitmap definition */
#define TM_TREE_TYPE_DS         0x01    /* b[0]: 0: US direction                    - 1: DS direction                  */
#define TM_TREE_TYPE_PHY        0x02    /* b[1]: 0: Logical tree                    - 1: Physical tree                 */
#define TM_TREE_TYPE_AGGREGATE  0x04    /* b[2]: 0: User & Aggregate scheduler tree - 1: Aggregate scheduler only tree */

#define NB_LOG_TREE_SCRATCH     2
#if (MAX_NUM_GSU_US > 0)
#define NB_LOG_TREE_US          ((MAX_NUM_GSU_US + NB_LOG_TREE_SCRATCH) & ~0x1)     /* MAX_NUM_GSU_US trees for US ports + 1 scratch tree (whose size can be double in case of half density) - NB_LOG_TREE_US must be even */
#define IDX_SCRATCH_LOG_TREE_US (NB_LOG_TREE_US                  - NB_LOG_TREE_SCRATCH)
#else
#define NB_LOG_TREE_US          0                                                   /* MAX_NUM_GSU_US trees for US ports + 1 scratch tree (whose size can be double in case of half density) - NB_LOG_TREE_US must be even */
#define IDX_SCRATCH_LOG_TREE_US 0
#endif

#define MAX_NUM_GSU_DS          (NUM_GSU - MAX_NUM_GSU_US)
#if (MAX_NUM_GSU_DS > 0)
#define NB_LOG_TREE_DS          ((MAX_NUM_GSU_DS + NB_LOG_TREE_SCRATCH) & ~0x1)     /* MAX_NUM_GSU_DS trees for DS ports + 1 scratch tree (whose size can be double in case of half density) - NB_LOG_TREE_DS must be even */
#define IDX_SCRATCH_LOG_TREE_DS (NB_LOG_TREE_US + NB_LOG_TREE_DS - NB_LOG_TREE_SCRATCH)
#else
#define NB_LOG_TREE_DS          0                                                   /* MAX_NUM_GSU_DS trees for DS ports + 1 scratch tree (whose size can be double in case of half density) - NB_LOG_TREE_DS must be even */
#define IDX_SCRATCH_LOG_TREE_DS 0
#endif

/* GSU Tree structure */
struct tm_tree
{
    bcmolt_vport_id_e           vport_id;               /* Vport ID to which the phy/log tree is associated */
    uint8_t                     type;
    egress_port_profile_id_e    profile_id;
    bcmos_bool                  multi_root;
    union
    {
    uint16_t                    root_node_nb;           /* Number of instantiated root nodes                                                                              */
    uint16_t                    root_node_idx;          /* Index of the root node in tree->schedulerList.schedulerNode scheduler table                                    */
    };
    uint32_t                    port_speed;
    uint16_t                    target_pd_size;         /* [byte]                                                                                                         */
    int8_t                      packet_shaping;         /* 0: Packet size RL - 1: Packet shaping RL                                                                       */
    int8_t                      packet_overhead[2];     /* [byte]                                                                                                         */
    int16_t                     mcast_connected_count;  /* Counts the number of flows connected to the multicast queue                                                    */
    dev_log_id                  log_id;
    uint16_t                    allocated_queues[2];    /* Allocated number of queues available per QM (DS/US)                                                            */
    uint16_t                    available_queues[2];    /* Remaining number of queues available per QM (DS/US)                                                            */
    tm_queue_list               queueList;              /* QueueData list                                                                                                 */
    tm_sched_list               schedulerList;          /* Scheduler node list                                                                                            */
    tm_tree_schedulerMem_status schedulerMemStatus;     /* Scheduler  memory management structure                                                                         */
    tm_input_info_list          inputInfoList;          /* Input Info list                                                                                                */
    tm_tree_inputInfoMem_status inputInfoStatus;        /* Input Info memory management structure                                                                         */
    tm_tree_inp_info_ptr_tlb    inputInfoPtr;           /* Input Info pointer table - extension for Wide and Ultra-Wide scheduler node context                            */
    tm_object_list             *int_object_list;        /* Internal object state list before the modifications required by the current driver action                      */
    tm_object_list             *hw_object_list;         /* Hardware object state modification list required by the current driver action                                  */
};

#define PACKET_OVH_UNDEFINED    ((int8_t)0x80)
#define PACKET_OVH_UNCHANGED    ((int8_t)0x81)
#define PACKET_OVH_NULL         TM_PCK_MODE_OVH_NULL_OVH
#define PACKET_OVH_MAX          TM_PCK_MODE_OVH_MAX_OVH
#define PACKET_OVH_MIN          TM_PCK_MODE_OVH_MIN_OVH

typedef struct tm_shared_params
{
    uint8_t     state;
    uint8_t     nb_active;
    uint32_t    input_type;
    uint32_t    input_rl_enable;
    int16_t     connected_count;
}  tm_shared_params;

#ifdef ONU
#define NUM_VPORTS              TMGROUP_SIZE                        /* Number of API vports - also = (TMGROUP_LAST + 1) */
#define VPORT_ID_NONE           TMGROUP_NONE
#else
#define NUM_VPORTS              BCMOLT_VPORT_ID_E_MAX_NUM_VPORTS     /* Number of API vports - Physical ports (64 first ports) or logical ones (LAG/Protection/Cascade) */
#define VPORT_ID_NONE           BCMOLT_VPORT_ID_E_NONE
#endif

struct tm_port
{
    uint8_t                     prv_tree_idx;           /* Index for the port associated tree and HW info */
    uint8_t                     mst_tree_idx;
};

typedef struct tm_tree_log_resource
{
    uint8_t                     nb_tree;        /* Maximum nb_tree = 96 */
    uint32_t                    occupancy[3];
    tm_tree                    *tree_list;
} tm_tree_log_resource;

#define tm_tree_object_list_hw_wait(tree, time_us)      tm_util_object_list_add_entry((tree)->hw_object_list, TM_INTERNAL_OBJECT_WAIT, TM_OBJECT_INIT, time_us, NULL)

int         tm_tree_create_trees(void);
#ifdef ONU
int         tm_tree_set_tree_and_hw_cfg(uint32_t vport_id, rdpa_port_type port_type, rdpa_speed_type port_speed, tm_pck_mode_ovh pck_mode_ovh);
#else
int         tm_tree_set_tree_and_hw_cfg(uint32_t vport_id,                           rdpa_speed_type port_speed, bcmos_bool half_density, uint16_t max_queue_delay, bcmos_bool enable_large_queue_dwrr_group, tm_pck_mode_ovh pck_mode_ovh);
bcmos_errno tm_tree_create_logical_tree(bcmolt_vport_id_e vport_id, const bcmolt_rdp_port_cfg_data *data, bcmos_bool is_own_tree);
bcmos_errno tm_tree_remove_logical_tree(bcmolt_vport_id_e vport_id, bcmos_bool is_own_tree);
bcmos_errno tm_tree_explicit_root_node_created(bcmolt_vport_id_e vport_id);
bcmos_errno tm_tree_clear(bcmolt_vport_id_e vport_id);
bcmos_bool  tm_tree_is_physical_vport(bcmolt_vport_id_e vport_id);
bcmos_bool  tm_tree_is_member_vport_compatible(bcmolt_vport_id_e parent_vport_id, bcmolt_vport_id_e vport_id);
#endif
int         tm_tree_set_pck_overhead(uint32_t vport_id, int8_t packet_overhead, int idx);
tm_tree    *tm_tree_get_tree_by_vport_id(bcmolt_vport_id_e vport_id, int tree_select, bcmos_bool wr_access);
#ifndef ONU
tm_tree    *tm_tree_get_phy_tree(uint8_t tree_idx);
tm_tree    *tm_tree_swap_to_logical_tree(tm_tree *tree);
#endif
int         tm_tree_get_object_shared_params(tm_tree *tree, bcmolt_vport_id_e vport_id_x, int idx_hw, int object_type, tm_shared_params *shared_params);
tm_tree*    tm_tree_get_top_of_tree         (tm_tree *tree, bcmolt_vport_id_e vport_id_x);

void        tm_tree_print_tree             (bcmcli_session *sess, tm_tree* tree);
void        tm_tree_print_tree_full_struct (bcmcli_session *sess, tm_tree* tree, int file_idx, uint8_t compact);
#ifndef ONU
void        tm_tree_print_sched_context    (bcmcli_session *sess, bcmolt_vport_id_e vport_id, int file_idx, uint16_t node_id);
void        tm_tree_print_queue_path       (bcmcli_session *sess, bcmolt_vport_id_e vport_id, uint16_t queue_idx_hw);
#endif
uint16_t    tm_tree_get_allocated_queues   (bcmolt_vport_id_e vport_id, int qm_id);
uint16_t    tm_tree_get_available_queues   (bcmolt_vport_id_e vport_id, int qm_id);
uint16_t    tm_tree_update_available_queues(bcmolt_vport_id_e vport_id, int qm_id, int delta);
uint32_t    tm_tree_get_global_qm_q_base   (bcmolt_vport_id_e vport_id, int qm_id);

tm_hw_info* tm_tree_get_hw_info                  (tm_tree *tree);
tm_hw_info* tm_tree_get_hw_info_by_vport_id      (bcmolt_vport_id_e vport_id);
bcmos_bool  tm_tree_queue_is_active              (tm_tree *tree, int qm_id, uint16_t local_qm_q_idx);
int         tm_tree_queue_get_local_qm_q_idx     (tm_tree *tree, int qm_id, uint16_t queue_set_cfg, uint16_t *queue_set_local_qm_q_idx);
#ifdef ONU
int         tm_tree_queue_get_parent_type        (tm_tree *tree, uint32_t parent_db_node_id, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection);
#else
int         tm_tree_queue_get_parent_type        (tm_tree *tree, const bcmolt_rdp_tm_queue_key_ext *rdp_queue_key_ext, const bcmolt_rdp_tm_queue_cfg_data *rdp_queue_cfg, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection);
#endif
int         tm_tree_queue_get_parent_db_nodeId   (tm_tree *tree, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx, uint32_t *db_nodeId);
int         tm_tree_queue_create_entry           (tm_tree *tree, tm_queue_config *queue_cfg, uint8_t state, int qm_id, uint16_t queue_set_cfg, uint16_t *local_qm_q_idx, uint32_t *peak_rate);
int         tm_tree_queue_modify_shaping         (tm_tree *tree, tm_queue_config *queue_cfg, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx, tm_queue *queue_ptr);
int         tm_tree_queue_move_entry             (tm_tree *tree, int qm_id, uint16_t *queue_set_cfg, uint16_t *local_qm_q_idx);
int         tm_tree_queue_remove_entry           (tm_tree *tree, uint32_t parent_db_nodeId, uint8_t queue_id, uint8_t *state, int qm_id, uint16_t queue_set_cfg, uint16_t local_qm_q_idx);
int         tm_tree_queue_attach_flow            (tm_tree *tree, int qm_id, uint16_t local_qm_q_idx);
int         tm_tree_queue_detach_flow            (tm_tree *tree, int qm_id, uint16_t local_qm_q_idx, int16_t nb_connection, bcmos_bool flush, bcmos_bool *is_flushed);
int         tm_tree_queue_maximize_rl_inc        (tm_tree *tree, int qm_id, uint16_t local_qm_q_idx, bcmos_bool *is_cfg_changed);
int         tm_tree_queue_detach_entry           (tm_tree *tree, int qm_id, uint16_t local_qm_q_idx);
int         tm_tree_queue_flush                  (tm_tree *tree, int qm_id, uint16_t local_qm_q_idx);
int         tm_tree_queue_wait_empty             (tm_tree *tree, int qm_id, uint16_t local_qm_q_idx);
#ifndef ONU
int         tm_tree_sched_create_entry           (tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, uint8_t state, bcmos_bool shift_priority, uint16_t *actual_hw_node_id, bcmos_bool *parent_type_change);
int         tm_tree_sched_modify_shaping         (tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, const bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, uint8_t state, int reset, tm_rate_limit_cfg rl_cfg[2]);
int         tm_tree_sched_get_remove_action      (tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmos_bool is_implicit_cmd, bcmos_bool *is_full_remove);
int         tm_tree_sched_remove_entry           (tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmos_bool *parent_type_change);
#ifdef GENERIC_SCHEDULER_V2
int         tm_tree_sched_get_parent_db_nodeId   (const bcmolt_rdp_tm_sched_cfg_data *rdp_sched_cfg, uint32_t *parent_db_nodeId);
#endif
#else
int         tm_tree_sched_create_entry           (tm_tree *tree, tm_sched_config *sched_cfg, uint8_t state, bcmos_bool shift_priority, uint16_t *actual_hw_node_id, bcmos_bool *parent_type_change);
int         tm_tree_sched_modify_shaping(tm_tree *tree, tm_sched_config *sched_cfg, uint8_t state, int reset);
int         tm_tree_sched_get_remove_action      (tm_tree *tree, uint32_t db_nodeId                                  , bcmos_bool is_implicit_cmd, bcmos_bool *is_full_remove);
int         tm_tree_sched_remove_entry           (tm_tree *tree, uint32_t db_nodeId                                  , bcmos_bool *parent_type_change);
#endif
int         tm_tree_sched_search_input_idx       (tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, uint8_t type, int startIdx, int inpIdx, int connectInp, int *index);
int         tm_tree_sched_create_input_connection(tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, int *inpIdxHw, uint8_t src_object, tm_output_info *output_info, int *sum_new_seg, tm_input_info_mem_change *input_info_mem_change);
int         tm_tree_sched_remove_input_connection(tm_tree *tree, tm_sched *nodePtr, uint16_t nodeIdx, int  inpIdxHw, uint8_t src_object, tm_output_info *output_info, int *newInp4Seg , tm_input_info_mem_change *input_info_mem_change);

#ifndef ONU
int         tm_tree_sched_change_type            (tm_tree *tree, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, uint8_t type, uint8_t state, bcmos_bool shift_priority);
int         tm_tree_sched_change_type_pre_freeze (tm_tree *tree, tm_sched_type_change_info *sched_type_change_info, const bcmolt_rdp_tm_sched_key_ext *rdp_sched_key_ext, bcmolt_rdp_tm_sched_node_type sched_type, uint16_t *actual_hw_node_id);
int         tm_tree_sched_change_type_freeze     (tm_tree *tree, tm_sched_type_change_info *sched_type_change_info);
int         tm_tree_sched_change_type_post_freeze(tm_tree *tree, tm_sched_type_change_info *sched_type_change_info);
int         tm_tree_sched_validate_connection    (tm_tree *tree, const void *rdp_src_key, tm_sched *node, uint16_t *node_idx, tm_sched_params *sched_params, uint8_t src_object, uint8_t connect_port, uint8_t level, bcmos_bool *sched_type_change, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change, bcmos_bool is_new_connection);
#else
int         tm_tree_sched_validate_connection    (tm_tree *tree,                          tm_sched *node, uint16_t *node_idx, tm_sched_params *sched_params, uint8_t src_object, uint8_t connect_port, uint8_t level, bcmos_bool *sched_type_change, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change, bcmos_bool is_new_connection);
#endif
int         tm_tree_sched_set_group_config       (tm_tree *tree, tm_sched *node, tm_priority* *priority, int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change);
int         tm_tree_sched_opt_group_config       (tm_tree *tree, tm_sched *node,                                    int *new_inp4_seg, tm_input_info_mem_change *input_info_mem_change);
void        tm_tree_inputinfo_move_entry         (tm_tree *tree, uint16_t src_inp_info_idx, uint16_t dst_inp_info_idx, int input_idx, tm_input_info *default_inp_info);
#ifndef ONU
bcmos_errno tm_tree_add_member_vport             (bcmolt_vport_id_e parent_vport_id, bcmolt_vport_id_e vport_id);
bcmos_errno tm_tree_remove_member_vport          (bcmolt_vport_id_e parent_vport_id, bcmolt_vport_id_e vport_id);
bcmos_errno tm_tree_tx_link_state_change         (bcmolt_vport_id_e vport_id, bcmolt_rdp_link_state new_link_state);
bcmos_errno tm_tree_set_pfc_enable               (bcmolt_vport_id_e vport_id, bcmos_bool enable);
bcmos_errno tm_tree_modify_max_queue_delay       (bcmolt_vport_id_e vport_id, uint16_t max_queue_delay);
bcmos_bool  tm_tree_is_mcast_queue_connected     (bcmolt_vport_id_e vport_id);
int16_t     tm_tree_update_mcast_connected_count (bcmolt_vport_id_e vport_id, int delta);
int         tm_tree_synchronize_active_object    (tm_tree *cur_tree, tm_tree *tgt_tree, bcmolt_vport_id_e parent_vport_id);
bcmos_errno tm_tree_get_rdp_tm_queue_key_from_local_q_idx(bcmolt_vport_id_e vport_id, int qm_id, int q, bcmolt_rdp_tm_queue_key *rdp_tm_queue_key);
void        tm_tree_get_optimization_mode(bcmolt_rdp_port_speed port_speed, bcmolt_rdp_port_type port_type, uint8_t *num_updatefifo_entries_total, uint8_t *num_updatefifo_entries_per_wakeup, uint8_t *num_tx_max_pd_per_wakeup, uint32_t *pd_byte_threshold);
bcmos_errno tm_tree_activate_all_queues          (bcmolt_vport_id_e vport_id, bcmos_bool activate);
bcmos_errno tm_tree_is_optimization_config_allowed(bcmolt_rdp_port_speed port_speed, bcmolt_rdp_port_type port_type, bcmolt_vport_id_e vport_id);
#endif
#endif
