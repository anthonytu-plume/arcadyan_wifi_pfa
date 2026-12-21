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

#ifndef DRV_GSU_H_INCLUDED
#define DRV_GSU_H_INCLUDED

#include "rdp_platform.h"
#include "GSU_contexts.h"
#include "drv_tm_common_structs_and_defines.h"
#ifndef ONU
#include <bcmcli.h>
#else
#include "drv_tm_typedef.h"
#endif

#define GSU_DONT_UPDATE_LAST_NODE_ID 0xFFFF

static inline int get_num_gsus(void)
{
    return NUM_GSU;
}

static inline int get_num_ds_gsus(void)
{
    return NUM_GSU-MAX_NUM_GSU_US;
}

static inline int get_num_us_gsus(void)
{
    return MAX_NUM_GSU_US;
}

static inline int get_number_of_reduced_nodes(int context_size_in_bytes)
{
    return context_size_in_bytes/sizeof(gsu_context_reduced_t);
}

static inline int get_number_of_queue_data(int queue_data_size_in_bytes)
{
    return queue_data_size_in_bytes/sizeof(gsu_queue_data_t);
}

static inline int get_number_of_input_info(int input_info_size_in_bytes)
{
    return input_info_size_in_bytes/sizeof(gsu_input_info_t);
}

static inline int get_number_of_node_segments(int context_size_in_bytes)
{
    return context_size_in_bytes/GSU_SCHED_CONTEXT_UNIT_SIZE;
}

static inline int get_context_size_per_gsu_in_bytes(bcmos_bool is_ds)
{
    return (is_ds ? GSU_CONTEXT_DS_SIZE_PER_GSU : GSU_CONTEXT_US_SIZE_PER_GSU);
}

static inline int get_input_info_size_per_gsu_in_bytes(bcmos_bool is_ds)
{
    return (is_ds ? GSU_INPUT_INFO_DS_SIZE_PER_GSU : GSU_INPUT_INFO_US_SIZE_PER_GSU);
}

static inline int get_queue_data_size_per_gsu_in_bytes(bcmos_bool is_ds)
{
    return (is_ds ? GSU_QUEUE_DATA_DS_SIZE_PER_GSU : GSU_QUEUE_DATA_US_SIZE_PER_GSU);
}

#ifndef ONU
static inline int get_context_size_per_egress_in_bytes(bcmos_bool is_ds)
{
    return (is_ds ? GSU_CONTEXT_DS_SIZE : GSU_CONTEXT_US_SIZE);
}

static inline int get_input_info_size_per_egress_in_bytes(bcmos_bool is_ds)
{
    return (is_ds ? GSU_INPUT_INFO_DS_SIZE : GSU_INPUT_INFO_US_SIZE);
}

static inline int get_queue_data_size_per_egress_in_bytes(bcmos_bool is_ds)
{
    return (is_ds ? GSU_QUEUE_DATA_DS_SIZE : GSU_QUEUE_DATA_US_SIZE);
}

static inline int get_max_number_of_nodes_per_egress(bcmos_bool is_ds)
{
    return get_context_size_per_egress_in_bytes(is_ds)/sizeof(gsu_context_reduced_t);
}

static inline int get_node_mask_vector_length_per_egress(bcmos_bool is_ds)
{
    return get_context_size_per_egress_in_bytes(is_ds)/GSU_SCHED_CONTEXT_UNIT_SIZE;
}

static inline int get_max_number_of_queues_per_egress(bcmos_bool is_ds)
{
    return (is_ds ? GSU_QUEUE_DATA_DS_SIZE : GSU_QUEUE_DATA_US_SIZE)/sizeof(gsu_queue_data_t);
}

static inline int get_max_number_of_inputs_per_egress(bcmos_bool is_ds)
{
    return (is_ds ? GSU_INPUT_INFO_DS_SIZE : GSU_INPUT_INFO_US_SIZE)/sizeof(gsu_input_info_t);
}
#endif

static inline uint32_t drv_gsu_get_input_info_relative_address(uint32_t gsu_index, bcmos_bool is_ds, uint32_t element_index)
{   
    return (gsu_index * (is_ds ? GSU_INPUT_INFO_DS_SIZE_PER_GSU : GSU_INPUT_INFO_US_SIZE_PER_GSU)
        + element_index * sizeof(gsu_input_info_t));
}

static inline uint32_t drv_gsu_get_queue_data_relative_address(uint32_t gsu_index, bcmos_bool is_ds, uint32_t element_index)
{
    return (gsu_index * (is_ds ? GSU_QUEUE_DATA_DS_SIZE_PER_GSU : GSU_QUEUE_DATA_US_SIZE_PER_GSU) 
        + element_index * sizeof(gsu_queue_data_t));
}

static inline uint32_t drv_gsu_get_sched_context_relative_address(uint32_t gsu_index, bcmos_bool is_ds, uint32_t element_index)
{
    return (gsu_index * (is_ds ? GSU_CONTEXT_DS_SIZE_PER_GSU : GSU_CONTEXT_US_SIZE_PER_GSU)
        + element_index * GSU_SCHED_CONTEXT_UNIT_SIZE);
}

static inline uint32_t drv_gsu_get_node_mask_relative_address(uint32_t gsu_index, bcmos_bool is_ds, uint32_t element_index)
{
    return (gsu_index * (is_ds ? GSU_NODE_MASK_DS_SIZE_PER_GSU : GSU_NODE_MASK_US_SIZE_PER_GSU) 
        + element_index); 
}

bcmos_errno drv_gsu_mem_init(void);
bcmos_errno drv_gsu_init_qm_cfg_and_mem_reg(tm_hw_info* hw_info, int gsu_idx, int num_queues_qm_ds, int node_mask_vector_length);

bcmos_errno drv_gsu_set_queue_data_entry(tm_queue* queue, uintptr_t addr, uint32_t offset, int action);
void        drv_gsu_set_input_info_entry(tm_input_info* input_info_ptr, uintptr_t addr, uint32_t offset, int action);
int         drv_gsu_set_sched_context_entry(tm_sched* node, uint8_t type, uint32_t *node_bitmap, uint16_t *extra_input_info_ptr, uintptr_t addr, uint32_t offset, int action);
int         drv_gsu_swap_sched_context_entry(tm_sched *src_node, tm_sched *dst_node, uintptr_t node_base_addr, uint16_t* *dwrr_mapping);
#ifndef ONU
uint32_t    drv_gsu_get_sched_context_input_bitmap(tm_sched* node, uint8_t type, uintptr_t addr, uint32_t offset, uint32_t source_object);
int         drv_gsu_mod_sched_context_input_bitmap(tm_sched* node, uint8_t type, uintptr_t addr, uint32_t offset, int action, uint32_t source_object, uint32_t connection_bitmap);
#endif
int         drv_gsu_set_sched_mask(int gsu_idx, uint16_t rl_last_node_id, uint16_t pfc_last_node_id, uint32_t node_mask, uintptr_t mask_addr, uint32_t offset);
int         drv_gsu_set_pck_overhead(int gsu_idx, int8_t pck_overhead, uint8_t idx);
int         drv_gsu_get_pck_overhead(int gsu_idx, int8_t *pck_overhead, uint8_t idx);

void        drv_gsu_get_mem_entry(uintptr_t base_addr, uint32_t offset, uint32_t size, uint8_t  *data_addr);
void        drv_gsu_set_mem_entry(uintptr_t base_addr, uint32_t offset, uint32_t size, uint8_t  *data_addr);

#ifndef ONU
void drv_gsu_print_queue_data_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset);
void drv_gsu_print_input_info_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset);
void drv_gsu_print_sched_context_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset, int type);
void drv_gsu_print_node_mask_entry(bcmcli_session *sess, uintptr_t base_addr, uint32_t offset);
#endif

uintptr_t drv_gsu_get_input_info_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index);
uintptr_t drv_gsu_get_queue_data_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index);
uintptr_t drv_gsu_get_sched_context_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index);
uintptr_t drv_gsu_get_node_mask_memory_address(uint8_t egress_idx, bcmos_bool is_ds, uintptr_t element_index);
#endif
