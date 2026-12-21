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

#ifndef _DRV_TM_GLOBAL_H_
#define _DRV_TM_GLOBAL_H_

#include "drv_tm_type_mapping.h"
#ifndef ONU
#include "drv_tm_common.h"
#endif
#include "data_path_init.h"

typedef struct
{
#ifndef ONU
    uint32_t num_ds_qm_queues;
    uint32_t num_us_qm_queues;
#endif
    uint32_t node_context_size;
    uint32_t input_info_size;
    uint32_t queue_data_size;
    uint32_t pd_fifo_mem_size; /* in PDs */
    uint32_t pd_fifo_size; /* register value - use conversion QM_PD_FIFO_SIZE() to get actual PD FIFO size value */
    uint32_t rnr_tx_pd_array_size;
    uint32_t pd_fifo_mem_grouping;
    uint32_t internal_port;
} egress_port_profile_t;

#define EXTERNAL_PORT 0
#define INTERNAL_PORT 1
#define UNUSED_PORT   2

#define TM_ADDRESS_GLOBAL       0
#define TM_ADDRESS_LOCAL        1

#ifndef ONU
int egress_port_profile_get_num_ds_qm_queues(egress_port_profile_id_e profile_id);
int egress_port_profile_get_num_us_qm_queues(egress_port_profile_id_e profile_id);
#else
int egress_port_profile_get_num_ds_qm_queues(uint32_t vport_id);
int egress_port_profile_get_num_us_qm_queues(uint32_t vport_id);
int egress_port_profile_get_max_queues_eth_idx(int eth_idx);
#endif
int egress_port_profile_get_node_context_size(egress_port_profile_id_e profile_id);
int egress_port_profile_get_input_info_size(egress_port_profile_id_e profile_id);
int egress_port_profile_get_queue_data_size(egress_port_profile_id_e profile_id);
int egress_port_profile_get_pd_fifo_mem_size(egress_port_profile_id_e profile_id);
int egress_port_profile_get_pd_fifo_size(egress_port_profile_id_e profile_id);
int egress_port_profile_get_rnr_tx_pd_array_size(egress_port_profile_id_e profile_id);
int egress_port_profile_get_pd_fifo_mem_grouping(egress_port_profile_id_e profile_id);
#ifndef ONU
int is_egress_port_internal(egress_port_profile_id_e profile_id);
int is_egress_port_half_density(egress_port_profile_id_e profile_id);
#endif

bcmos_errno tm_global_init(void);
bcmos_errno tm_service_q_init(void);
bcmos_errno tm_cpu_rx_init(void);
#ifdef ONU
bcmos_errno tm_global_sched_create_entry          (uint32_t vport_id, tm_sched_config *sched_cfg, uint8_t state, bcmos_bool shift_priority, bcmos_bool is_new_sched_entry);
bcmos_errno tm_global_sched_remove_entry          (uint32_t vport_id, uint32_t db_nodeId, bcmos_bool is_implicit_cmd, bcmos_bool *is_removed);
bcmos_errno tm_global_queue_create_entry          (uint32_t vport_id, tm_queue_config *queue_cfg, uint8_t state, int qm_id, tm_queue_set_state *queue_set_state, bcmos_bool is_new_queue_entry);
bcmos_errno tm_global_queue_get_parent_type       (uint32_t vport_id, uint32_t parent_db_nodeId, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection);
bcmos_errno tm_global_queue_get_parent_node_id_ext(uint32_t vport_id, int queue_id, int qm_id, tm_queue_set_state *queue_set_state, uint8_t *pnode_id_ext);
bcmos_errno tm_global_queue_remove_entry          (uint32_t vport_id, uint32_t parent_db_nodeId, int queue_id, uint8_t *state, int qm_id, tm_queue_set_state *queue_set_state);
#else
void        tm_global_exit(void);
bcmos_errno tm_global_sched_create_entry          (const bcmolt_rdp_tm_sched_key_ext *key_ext,       bcmolt_rdp_tm_sched_cfg_data *data, uint8_t  state, bcmos_bool shift_priority, bcmos_bool is_new_sched_entry);
bcmos_errno tm_global_sched_remove_entry          (const bcmolt_rdp_tm_sched_key_ext *key_ext, const bcmolt_rdp_tm_sched_cfg_data *data, bcmos_bool is_implicit_cmd, bcmos_bool *is_removed);
bcmos_errno tm_global_queue_get_parent_type       (const bcmolt_rdp_tm_queue_key_ext *key_ext, const bcmolt_rdp_tm_queue_cfg_data *data, tm_sched_node_type *sched_type, bcmos_bool *is_input_connection);
bcmos_errno tm_global_queue_get_parent_node_id_ext(const bcmolt_rdp_tm_queue_key_ext *key_ext, int *qm_id, tm_queue_set_state *queue_set_state, uint8_t *pnode_id_ext);
bcmos_errno tm_global_queue_create_entry          (const bcmolt_rdp_tm_queue_key_ext *key_ext,       bcmolt_rdp_tm_queue_cfg_data *data, uint8_t  state, int qm_id, tm_queue_set_state *queue_set_state, bcmos_bool is_new_sched_entry);
bcmos_errno tm_global_queue_remove_entry          (const bcmolt_rdp_tm_queue_key_ext *key_ext, const bcmolt_rdp_tm_queue_cfg_data *data, uint8_t *state, int qm_id, tm_queue_set_state *queue_set_state);
#endif

#ifdef ONU
bcmos_errno tm_global_init_q_context_and_aqm(uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx);
#else
bcmos_errno tm_global_init_q_context_and_aqm(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx);
bcmos_errno tm_global_queue_get_qm_id(const bcmolt_rdp_tm_queue_key *key, const bcmolt_rdp_tm_queue_cfg_data *data, int qm_id[]);
#endif
bcmos_errno tm_global_get_phy_port_qm_global_q_base(bcmolt_vport_id_e vport_id, int qm_id, uint32_t *qm_global_q_base, uint16_t *qm_num_queues);
bcmos_errno tm_global_get_qm_queue_address(bcmolt_vport_id_e vport_id, int qm_id, uint32_t db_queueId, int address_type, uint32_t *qm_q_idx);
bcmos_errno tm_global_get_queue_info_from_qm_queue(uint32_t qm_queue, bcmolt_vport_id_e *p_vport_id, uint16_t *p_local_qm_q_idx);
uint32_t tm_global_get_qm_base_address(bcmolt_vport_id_e vport_id, int qm_id);
bcmos_errno tm_global_update_queue_aqm_type(uint32_t vport_id, tm_queue_config *queue_cfg, int qm_id, uint16_t local_qm_q_idx, tm_queue *queue, int queue_idx_offset);
#ifdef ONU
bcmos_errno tm_global_get_queue_connected_count(uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx, int nb_queue, uint16_t *connected_count);
#else
bcmos_errno tm_global_get_queue_connected_count(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx, int nb_queue, uint16_t *connected_count);
int         tm_global_get_queue_set_connected_count(const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx);

static inline int tm_global_convert_to_internal_qm_id(bcmolt_rdp_qm_id_e qm_id_external)
{
    if (qm_id_external == BCMOLT_RDP_QM_ID_E_DS_QM)
        return QM_DS;
    else /* BCMOLT_RDP_QM_ID_E_US_QM */
        return QM_US;
};
#endif

#ifdef ONU
bcmos_errno tm_global_queue_attach_flow   (uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx);
bcmos_errno tm_global_queue_detach_flow   (uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx, bcmos_bool *is_flushed);
bcmos_errno tm_global_queue_detach_entry  (uint32_t vport_id, int qm_id, uint16_t local_qm_q_idx, uint8_t *flush_bitmap);
uint8_t     tm_global_get_queue_aqm_type  (bcmolt_vport_id_e vport_id, uint16_t local_qm_q_idx);
#else
bcmos_errno tm_global_queue_attach_flow   (const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx);
bcmos_errno tm_global_queue_detach_flow   (const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx, bcmos_bool *is_flushed);
bcmos_errno tm_global_queue_detach_entry  (const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx, uint8_t *flush_bitmap);
bcmos_errno tm_global_queue_flush         (const bcmolt_rdp_tm_queue_key *key, int qm_id, uint16_t local_qm_q_idx);
bcmos_errno tm_global_set_queue_stats_mode(const bcmolt_rdp_tm_queue_stats_mode stats_mode);
uint8_t     tm_global_get_queue_bac_profile_id(bcmolt_vport_id_e vport_id, int qm_id, uint16_t local_qm_q_idx);
#endif
bcmos_errno tm_global_wait_empty_queues   (bcmolt_vport_id_e vport_id, int qm_id, uint16_t local_qm_q_idx, uint8_t *flush_bitmap);
uint16_t    tm_global_get_runner_queue_idx(bcmolt_vport_id_e phy_vport_id, int qm_id, uint16_t local_qm_q_idx);
bcmos_errno tm_global_disable_queue(bcmolt_vport_id_e phy_vport_id, uint32_t global_qm_q_idx, bdmf_boolean disable);
bcmos_errno tm_global_set_queue_aqm_stats_enable(bcmolt_vport_id_e phy_vport_id, uint32_t global_qm_q_idx, bdmf_boolean enable);
#endif
