/*
 * <:copyright-BRCM:2013:proprietary:standard
 * 
 *    Copyright (c) 2013 Broadcom 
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

#ifdef DCL_SUPPORT

#include "rdp_drv_dcl.h"
#include "rdp_drv_dcl_auto_arr.h"
#include <bdmf_data_types.h>
#include <bdmf_errno.h>
#include "bdmf_dev.h"
#include "rdp_drv_rnr.h"
#include "rdd_runner_labels.h"
#include "rdp_drv_qm.h"
#include "rdp_mm.h"
#include "rdd_data_structures_auto.h"

u_int32_t active_defines_data[DCL_NUM_OF_FEATURES];
u_int32_t mirror_defines_data[DCL_NUM_OF_FEATURES];
dcl_feature_cfg_t dcl_feature_cfg[DCL_NUM_OF_FEATURES];
/* eof array symbol*/
#define DCL_EOF 0xFFFFFFFF
extern void tm_dcl_init_debug_tm_flag(void);

/**
 * Init dcl
 */

#define CHANGE_ENDIAN(num) \
    (((num >> 24) & 0xff) | \
    ((num << 8) & 0xff0000) | \
    ((num >> 8) & 0xff00) | \
    ((num << 24) & 0xff000000))

#define DCL_TIMEOUT_USEC             (1000*1000) /* 1000 ms */

#ifdef TM_IDENTITY_HAS_MULTI_ETH_ENUMS
char *dcl_id_enum_table[] = {
    "DCL_SQ",
    "DCL_ETH0",
    "DCL_ETH1",
    "DCL_ETH2",
    "DCL_PON",
};
#else
char *dcl_id_enum_table[] = {
    "DCL_SQ",
    "DCL_ETH0",
    "DCL_PON",
};
#endif

void dcl_init(void)
{
    int i;
    bdmf_phys_addr_t phys_addr_p;
    BDMF_TRACE_DBG("DCL INIT\n");

    for (i = 0; i < DCL_NUM_OF_FEATURES; i++)
    {
        active_defines_data[i] = 0;
        mirror_defines_data[i] = 0;
    }
    tm_dcl_init_debug_tm_flag();

    /* initlize per feature configuration*/
    /* allocated DDR used for DCL*/
    dcl_feature_cfg[DCL_SQ_E].image_ddr_loc = (uint32_t *)rdp_mm_aligned_alloc(DCL_SQ_IMAGE_SIZE, &phys_addr_p);
    BUG_ON(!dcl_feature_cfg[DCL_SQ_E].image_ddr_loc);
    GET_ADDR_HIGH_LOW(dcl_feature_cfg[DCL_SQ_E].hi_ddr, dcl_feature_cfg[DCL_SQ_E].lo_ddr, phys_addr_p);
    dcl_feature_cfg[DCL_SQ_E].num_of_tasks = 1;

    dcl_feature_cfg[DCL_ETH0_E].image_ddr_loc = (uint32_t *)rdp_mm_aligned_alloc(DCL_ETH0_IMAGE_SIZE, &phys_addr_p);
    BUG_ON(!dcl_feature_cfg[DCL_ETH0_E].image_ddr_loc);
    GET_ADDR_HIGH_LOW(dcl_feature_cfg[DCL_ETH0_E].hi_ddr, dcl_feature_cfg[DCL_ETH0_E].lo_ddr, phys_addr_p);
    dcl_feature_cfg[DCL_ETH0_E].num_of_tasks = DCL_ETH0_NUMBER_OF_TASKS;

#if defined(TM_IDENTITY_HAS_MULTI_ETH_ENUMS) || defined(BCM_DSL_XRDP)
    if (DCL_ETH1_IMAGE_SIZE != 0)
    {
        dcl_feature_cfg[DCL_ETH1_E].image_ddr_loc = (uint32_t *)rdp_mm_aligned_alloc(DCL_ETH1_IMAGE_SIZE, &phys_addr_p);
        BUG_ON(!dcl_feature_cfg[DCL_ETH1_E].image_ddr_loc);
        GET_ADDR_HIGH_LOW(dcl_feature_cfg[DCL_ETH1_E].hi_ddr, dcl_feature_cfg[DCL_ETH1_E].lo_ddr, phys_addr_p);
        dcl_feature_cfg[DCL_ETH1_E].num_of_tasks = DCL_ETH1_NUMBER_OF_TASKS;
    }

    if (DCL_ETH2_IMAGE_SIZE != 0)
    {
        dcl_feature_cfg[DCL_ETH2_E].image_ddr_loc = (uint32_t *)rdp_mm_aligned_alloc(DCL_ETH2_IMAGE_SIZE, &phys_addr_p);
        BUG_ON(!dcl_feature_cfg[DCL_ETH2_E].image_ddr_loc);
        GET_ADDR_HIGH_LOW(dcl_feature_cfg[DCL_ETH2_E].hi_ddr, dcl_feature_cfg[DCL_ETH2_E].lo_ddr, phys_addr_p);
        dcl_feature_cfg[DCL_ETH2_E].num_of_tasks = DCL_ETH2_NUMBER_OF_TASKS;
    }
#endif

    if (DCL_PON_IMAGE_SIZE != 0)
    {
        dcl_feature_cfg[DCL_PON_E].image_ddr_loc = (uint32_t *)rdp_mm_aligned_alloc(DCL_PON_IMAGE_SIZE, &phys_addr_p);
        BUG_ON(!dcl_feature_cfg[DCL_PON_E].image_ddr_loc);
        GET_ADDR_HIGH_LOW(dcl_feature_cfg[DCL_PON_E].hi_ddr, dcl_feature_cfg[DCL_PON_E].lo_ddr, phys_addr_p);
        dcl_feature_cfg[DCL_PON_E].num_of_tasks = DCL_PON_NUMBER_OF_TASKS;
    }

    /* in SQ task, set update fifo index to be 0 at init time */
    rdd_ag_service_queues_update_fifo_start_index_set(0);

    dcl_feature_cfg[DCL_SQ_E].fw_dcl_binaries = fw_dcl_SQ_binaries;
    dcl_feature_cfg[DCL_SQ_E].fw_dcl_images_index = fw_dcl_SQ_images_index;
    dcl_feature_cfg[DCL_SQ_E].num_of_images = sizeof(fw_dcl_SQ_images_index) / sizeof(uint32_t);
    dcl_feature_cfg[DCL_SQ_E].task_wake_up_addr = dcl_sq_tx_task_wakeup_request;
    dcl_feature_cfg[DCL_SQ_E].tm_id = TM_ETH_SQ;
    dcl_feature_cfg[DCL_SQ_E].dcl_thread_number = SQ_TM_THREAD_NUMBER;
    dcl_feature_cfg[DCL_SQ_E].stack_start_for_dcl = DCL_SERVICE_QUEUES_STACK_ADDRESS + C_DEFS_SQ_TX_TASK_STACK_SIZE;
    dcl_feature_cfg[DCL_SQ_E].rnr_instruction_memory_addr = DCL_SQ_RNR_INSTRUCTION_BASE;
    dcl_feature_cfg[DCL_SQ_E].task_image_size = DCL_SQ_IMAGE_SIZE / 4;
    snprintf(dcl_feature_cfg[DCL_SQ_E].name, sizeof(dcl_feature_cfg[DCL_SQ_E].name), "service queue");
    dcl_feature_cfg[DCL_SQ_E].force_image = 0;

    dcl_feature_cfg[DCL_ETH0_E].fw_dcl_binaries = fw_dcl_ETH0_binaries;
    dcl_feature_cfg[DCL_ETH0_E].fw_dcl_images_index = fw_dcl_ETH0_images_index;
    dcl_feature_cfg[DCL_ETH0_E].num_of_images = sizeof(fw_dcl_ETH0_images_index) / sizeof(uint32_t);
    dcl_feature_cfg[DCL_ETH0_E].task_wake_up_addr = dcl_ETH0_tx_task_wakeup_request;
    dcl_feature_cfg[DCL_ETH0_E].tm_id = TM_ETH_PORTS_0;
    dcl_feature_cfg[DCL_ETH0_E].dcl_thread_number = DS_TM_0_TX_TASK_THREAD_NUMBER;

#ifdef MULTIPLE_TM_ON_RNR_CORE
    dcl_feature_cfg[DCL_ETH0_E].dcl_thread_number_1 = DS_TM_1_TX_TASK_THREAD_NUMBER;
    dcl_feature_cfg[DCL_ETH0_E].dcl_thread_number_2 = DS_TM_2_TX_TASK_THREAD_NUMBER;
#endif

    dcl_feature_cfg[DCL_ETH0_E].stack_start_for_dcl = DCL_ETH0_0_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
#ifdef MULTIPLE_TM_ON_RNR_CORE
    dcl_feature_cfg[DCL_ETH0_E].stack_start_for_dcl_1 = DCL_ETH0_1_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
    dcl_feature_cfg[DCL_ETH0_E].stack_start_for_dcl_2 = DCL_ETH0_2_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
#endif
    dcl_feature_cfg[DCL_ETH0_E].rnr_instruction_memory_addr = DCL_ETH0_RNR_INSTRUCTION_BASE;
    dcl_feature_cfg[DCL_ETH0_E].task_image_size = DCL_ETH0_IMAGE_SIZE / 4;
    snprintf(dcl_feature_cfg[DCL_ETH0_E].name, sizeof(dcl_feature_cfg[DCL_ETH0_E].name), "ETH 0");
    dcl_feature_cfg[DCL_ETH0_E].force_image = 0;


#if defined(TM_IDENTITY_HAS_MULTI_ETH_ENUMS) || defined(BCM_DSL_XRDP)
    dcl_feature_cfg[DCL_ETH1_E].fw_dcl_binaries = fw_dcl_ETH1_binaries;
    dcl_feature_cfg[DCL_ETH1_E].fw_dcl_images_index = fw_dcl_ETH1_images_index;
    dcl_feature_cfg[DCL_ETH1_E].num_of_images = sizeof(fw_dcl_ETH1_images_index) / sizeof(uint32_t);
    dcl_feature_cfg[DCL_ETH1_E].task_wake_up_addr = dcl_ETH1_tx_task_wakeup_request;
    dcl_feature_cfg[DCL_ETH1_E].tm_id = TM_ETH_PORTS_1;
#if defined(TM_CORE_LOAD_BALANCING) /* also defined MULTIPLE_TM_ON_RNR_CORE */
    dcl_feature_cfg[DCL_ETH1_E].dcl_thread_number = US_TM_0_TX_TASK_THREAD_NUMBER;
    dcl_feature_cfg[DCL_ETH1_E].dcl_thread_number_1 = US_TM_1_TX_TASK_THREAD_NUMBER;
    dcl_feature_cfg[DCL_ETH1_E].dcl_thread_number_2 = US_TM_2_TX_TASK_THREAD_NUMBER;
#else
    dcl_feature_cfg[DCL_ETH1_E].dcl_thread_number = DS_TM_1_TX_TASK_THREAD_NUMBER;
#endif
    dcl_feature_cfg[DCL_ETH1_E].stack_start_for_dcl = DCL_ETH1_0_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
#ifdef MULTIPLE_TM_ON_RNR_CORE
    dcl_feature_cfg[DCL_ETH1_E].stack_start_for_dcl_1 = DCL_ETH1_1_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
    dcl_feature_cfg[DCL_ETH1_E].stack_start_for_dcl_2 = DCL_ETH1_2_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
#endif
    dcl_feature_cfg[DCL_ETH1_E].rnr_instruction_memory_addr = DCL_ETH1_RNR_INSTRUCTION_BASE;
    dcl_feature_cfg[DCL_ETH1_E].task_image_size = DCL_ETH1_IMAGE_SIZE / 4;
    snprintf(dcl_feature_cfg[DCL_ETH1_E].name, sizeof(dcl_feature_cfg[DCL_ETH1_E].name), "ETH 1");
    dcl_feature_cfg[DCL_ETH1_E].force_image = 0;

#if defined(BCM6888) || defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0) || defined(BCM4918)
    dcl_feature_cfg[DCL_ETH2_E].fw_dcl_binaries = fw_dcl_ETH2_binaries;
    dcl_feature_cfg[DCL_ETH2_E].fw_dcl_images_index = fw_dcl_ETH2_images_index;
    dcl_feature_cfg[DCL_ETH2_E].num_of_images = sizeof(fw_dcl_ETH2_images_index) / sizeof(uint32_t);
    dcl_feature_cfg[DCL_ETH2_E].task_wake_up_addr = dcl_ETH2_tx_task_wakeup_request;
    dcl_feature_cfg[DCL_ETH2_E].tm_id = TM_ETH_PORTS_2;
    dcl_feature_cfg[DCL_ETH2_E].dcl_thread_number = DS_TM_2_TX_TASK_THREAD_NUMBER;
    dcl_feature_cfg[DCL_ETH2_E].stack_start_for_dcl = DCL_ETH2_0_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
#ifdef MULTIPLE_TM_ON_RNR_CORE
    dcl_feature_cfg[DCL_ETH2_E].stack_start_for_dcl_1 = DCL_ETH2_1_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
    dcl_feature_cfg[DCL_ETH2_E].stack_start_for_dcl_2 = DCL_ETH2_2_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
#endif
    dcl_feature_cfg[DCL_ETH2_E].rnr_instruction_memory_addr = DCL_ETH2_RNR_INSTRUCTION_BASE;
    dcl_feature_cfg[DCL_ETH2_E].task_image_size = DCL_ETH2_IMAGE_SIZE / 4;
    snprintf(dcl_feature_cfg[DCL_ETH2_E].name, sizeof(dcl_feature_cfg[DCL_ETH2_E].name), "ETH 2");
    dcl_feature_cfg[DCL_ETH2_E].force_image = 0;
#endif
#endif

#ifndef BCM_DSL_XRDP
    dcl_feature_cfg[DCL_PON_E].fw_dcl_binaries = fw_dcl_PON_binaries;
    dcl_feature_cfg[DCL_PON_E].fw_dcl_images_index = fw_dcl_PON_images_index;
    dcl_feature_cfg[DCL_PON_E].num_of_images = sizeof(fw_dcl_PON_images_index) / sizeof(uint32_t);
    dcl_feature_cfg[DCL_PON_E].task_wake_up_addr = dcl_pon_tx_task_wakeup_request;
    dcl_feature_cfg[DCL_PON_E].tm_id = TM_PON_DSL_AE;
    dcl_feature_cfg[DCL_PON_E].dcl_thread_number = PON_TM_TX_TASK_THREAD_NUMBER;
    dcl_feature_cfg[DCL_PON_E].stack_start_for_dcl = DCL_PON_STACK_ADDRESS + C_DEFS_TX_TASK_STACK_SIZE;
    dcl_feature_cfg[DCL_PON_E].rnr_instruction_memory_addr = DCL_PON_RNR_INSTRUCTION_BASE;
    dcl_feature_cfg[DCL_PON_E].task_image_size = DCL_PON_IMAGE_SIZE / 4;
    snprintf(dcl_feature_cfg[DCL_PON_E].name, sizeof(dcl_feature_cfg[DCL_PON_E].name), "PON");
    dcl_feature_cfg[DCL_PON_E].force_image = 0;
#endif
}

int dcl_get_image_current_index(DCL_FEATURES_E feature)
{
    int i;
    for(i = 0; i < dcl_feature_cfg[feature].num_of_images; i++)
    {
        if (dcl_feature_cfg[feature].fw_dcl_images_index[i] == active_defines_data[feature])
        {
            return i;
        }
    }

    /* if nothing found return -1, do not do anything*/
    return -1;
}

static uint32_t *get_dcl_data_base_address_arr(tm_identifier_e tm_id)
{
    if (tm_id == TM_ETH_SQ)
    {
        return RDD_SQ_TM_DCL_DATA_BASE_ADDRESS_ARR;
    }
    else if (tm_id == TM_PON_DSL_AE)
    {
#ifdef BCM_DSL_XRDP
        return RDD_US_TM_DCL_DATA_BASE_ADDRESS_ARR;
#else
        return RDD_PON_TM_DCL_DATA_BASE_ADDRESS_ARR;
#endif
    }
    else if ((tm_id >= TM_ETH_START) && (tm_id <= TM_ETH_END))
    {
#ifdef BCM_DSL_XRDP
        return RDD_DS_TM_DCL_DATA_BASE_ADDRESS_ARR;
#else
        return RDD_ETH_TM_DCL_DATA_BASE_ADDRESS_ARR;
#endif
    }

    return NULL;
}

void dcl_set_dcl_active(DCL_FEATURES_E feature, bdmf_boolean dcl_act)
{
    uint32_t *rdd_tm_dcl_data_base_address_arr;
    int dcl_core;

    dcl_core = tm_get_core_for_tm(dcl_feature_cfg[feature].tm_id);
    if (dcl_core < 0)
    {
        BDMF_TRACE_ERR("DCL failure, cant find correct core for tm_id:%d\n", dcl_feature_cfg[feature].tm_id);
        return;
    }

    rdd_tm_dcl_data_base_address_arr = get_dcl_data_base_address_arr(dcl_feature_cfg[feature].tm_id);
    if (rdd_tm_dcl_data_base_address_arr == NULL)
    {
        return;
    }

    RDD_DCL_DATA_DCL_ACT_WRITE_CORE(dcl_act, rdd_tm_dcl_data_base_address_arr, 0, dcl_core);
}

int rdd_dcl_data_base_set_core(DCL_FEATURES_E feature, uint32_t rnr_address, uint16_t size, bdmf_boolean dcl_act, uint32_t ddr_addr_h, uint32_t ddr_addr_l, uint32_t stack_addr,
    uint32_t stack_addr_1, uint32_t stack_addr_2, uint32_t task_addr, int core_id)
{
    if (dcl_feature_cfg[feature].tm_id == TM_ETH_SQ)
    {
        return rdd_ag_service_queues_dcl_data_base_set_core(rnr_address, size, dcl_act, ddr_addr_h, ddr_addr_l, stack_addr, stack_addr_1, stack_addr_2, task_addr, core_id);
    }
    else if (dcl_feature_cfg[feature].tm_id == TM_PON_DSL_AE)
    {
        return rdd_ag_us_tm_dcl_data_base_set_core(rnr_address, size, dcl_act, ddr_addr_h, ddr_addr_l, stack_addr, stack_addr_1, stack_addr_2, task_addr, core_id);
    }
    else
    {
       return rdd_ag_ds_tm_dcl_data_base_set_core(rnr_address, size, dcl_act, ddr_addr_h, ddr_addr_l, stack_addr, stack_addr_1, stack_addr_2, task_addr, core_id);
    }
}

#if !defined(RDP_SIM) && !defined(CONFIG_BRCM_QEMU)
/* Poll the size field until it is zero to ensure that DCL FW update is complete. */
static int dcl_wait_complete(DCL_FEATURES_E feature)
{
    uint32_t *rdd_tm_dcl_data_base_address_arr;
    tm_identifier_e tm_id;
    uint64_t t0, t1;
    uint32_t size;
    int dcl_core;
#ifdef MULTIPLE_TM_ON_RNR_CORE
    uint32_t num_task_pending = 0;
#endif

    tm_id = dcl_feature_cfg[feature].tm_id;
    rdd_tm_dcl_data_base_address_arr = get_dcl_data_base_address_arr(tm_id);
    if (rdd_tm_dcl_data_base_address_arr == NULL)
    {
        return BDMF_ERR_INTERNAL;
    }

    dcl_core = tm_get_core_for_tm(tm_id);
    RDD_DCL_DATA_SIZE_READ_CORE(size, rdd_tm_dcl_data_base_address_arr, 0, dcl_core);
#ifdef MULTIPLE_TM_ON_RNR_CORE
#ifdef BCM_DSL_XRDP
    if (feature == DCL_ETH1_E)
        rdd_ag_us_tm_dcl_multiple_cntr_get(&num_task_pending);
    else
#endif
    if (feature == DCL_ETH0_E)
        rdd_ag_ds_tm_dcl_multiple_cntr_get(&num_task_pending);
#endif

    t0 = bdmf_time_since_epoch_usec();
#ifdef MULTIPLE_TM_ON_RNR_CORE
    while (size || num_task_pending)
#else
    while (size)
#endif
    {
        RDD_DCL_DATA_SIZE_READ_CORE(size, rdd_tm_dcl_data_base_address_arr, 0, dcl_core);
#ifdef MULTIPLE_TM_ON_RNR_CORE
#ifdef BCM_DSL_XRDP
        if (feature == DCL_ETH1_E)
            rdd_ag_us_tm_dcl_multiple_cntr_get(&num_task_pending);
        else
#endif
        if (feature == DCL_ETH0_E)
            rdd_ag_ds_tm_dcl_multiple_cntr_get(&num_task_pending);
#endif
        t1 = bdmf_time_since_epoch_usec();
        if ((t1 - t0) > DCL_TIMEOUT_USEC)
        {
#ifdef MULTIPLE_TM_ON_RNR_CORE
            BDMF_TRACE_ERR("DCL:wait complete fail, size = %d, pending %d\n",
                           size, num_task_pending);
#else
            BDMF_TRACE_ERR("DCL:wait complete fail, size = %d\n", size);
#endif
            return BDMF_ERR_INTERNAL;
        }
    }

    return BDMF_ERR_OK;
}
#endif

void dcl_update_image(DCL_FEATURES_E feature)
{
    int index;
#if !defined(RDP_SIM) && !defined(CONFIG_BRCM_QEMU)
    uint32_t instruction;
    int dcl_core;
    bdmf_error_t rc;
    int actual_update_size;
#if defined(BCM6813)
    rdd_mac_type wan_mac_type = MAC_TYPE_EMAC;
#endif

    dcl_core = tm_get_core_for_tm(dcl_feature_cfg[feature].tm_id);

    if (dcl_core < 0)
    {
        BDMF_TRACE_ERR("DCL failure, cant find correct core for tm_id:%d\n", dcl_feature_cfg[feature].tm_id);
        return;
    }
#endif

    /* calculate image*/
    index = dcl_get_image_current_index(feature);
    if (index == -1)
        return; /* dont replace image in case we dont have valid image, can be at init before restriction mode is set, it is not error*/

    BDMF_TRACE_DBG("DCL:change image to id = %d feature=%d index in table=%d\n", active_defines_data[feature], feature, index);

#if !defined(RDP_SIM) && !defined(CONFIG_BRCM_QEMU)

    /* copy task to location to hold image in ddr in correct endinanity*/
    for(actual_update_size = 0; actual_update_size < dcl_feature_cfg[feature].task_image_size + 1; actual_update_size++)
    {
        instruction = dcl_feature_cfg[feature].fw_dcl_binaries[index][actual_update_size];
        instruction = CHANGE_ENDIAN(instruction);
        if (instruction == DCL_EOF)
        {
            /* note we start from 0, once we get to DCL_EOF actual_update_size is exacly the size we want*/
            break;
        }
        dcl_feature_cfg[feature].image_ddr_loc[actual_update_size] = instruction;
    }

    /* unactivate in case it not been done*/
    dcl_set_dcl_active(feature, 0);

    /* set DCL parameters*/

#ifdef MULTIPLE_TM_ON_RNR_CORE
    /* special handling for projects running diffrent tasks on the same instruction*/
#ifdef BCM_DSL_XRDP /* also defined MULTIPLE_TM_ON_RNR_CORE */
#if defined(BCM6813)
    rdd_mac_type_get(&wan_mac_type);
#endif
    if (feature == DCL_ETH1_E)
    {
#if defined(BCM6813)
        if (wan_mac_type == MAC_TYPE_EMAC)
            rdd_ag_us_tm_dcl_multiple_cntr_set(
                    dcl_feature_cfg[feature].num_of_tasks - 1);
        else
#endif
        rdd_ag_us_tm_dcl_multiple_cntr_set(dcl_feature_cfg[feature].num_of_tasks);
    }
    else
#endif
    if (feature == DCL_ETH0_E)
        rdd_ag_ds_tm_dcl_multiple_cntr_set(dcl_feature_cfg[feature].num_of_tasks);
#endif

    rdd_dcl_data_base_set_core(feature, dcl_feature_cfg[feature].rnr_instruction_memory_addr + ((dcl_feature_cfg[feature].task_wake_up_addr) << 2), actual_update_size * 4, 0,
        dcl_feature_cfg[feature].hi_ddr, dcl_feature_cfg[feature].lo_ddr,
        dcl_feature_cfg[feature].stack_start_for_dcl, dcl_feature_cfg[feature].stack_start_for_dcl_1, dcl_feature_cfg[feature].stack_start_for_dcl_2, ((dcl_feature_cfg[feature].task_wake_up_addr << 16)), dcl_core);

    /* make sure instruction copy to DDR is fully completed before triggering
     * Runner TM cores to wake up and handle DCL update */
    WMB();

    dcl_set_dcl_active(feature, 1);

    if (feature == DCL_SQ_E)
    {
        /* in SQ we have special handling sharing flush check*/
        /* configure DCL request*/
        RDD_FW_FLUSH_ENTRY_FLUSH_REQUEST_DCL_REQUEST_WRITE(1, get_schedulers_info_flush_table_p(dcl_feature_cfg[feature].tm_id));
        /* wake up core to manage DCL*/
        ag_drv_rnr_regs_cfg_cpu_wakeup_set(dcl_core, dcl_feature_cfg[feature].dcl_thread_number);
    }
#if !defined(BCM_DSL_XRDP)
    else if (feature == DCL_PON_E)
    {
        ag_drv_rnr_regs_cfg_cpu_wakeup_set(dcl_core, dcl_feature_cfg[feature].dcl_thread_number);
    }
#endif
    else /* DCL_ETHx_E */
    {
        /* wake up core to manage DCL*/
        ag_drv_rnr_regs_cfg_cpu_wakeup_set(dcl_core, dcl_feature_cfg[feature].dcl_thread_number);
#ifdef MULTIPLE_TM_ON_RNR_CORE
        if (dcl_feature_cfg[feature].num_of_tasks >= 2)
        {
            ag_drv_rnr_regs_cfg_cpu_wakeup_set(dcl_core,
                    dcl_feature_cfg[feature].dcl_thread_number_1);
        }
        if (dcl_feature_cfg[feature].num_of_tasks >= 3)
        {
#if defined(BCM6813)
            if (wan_mac_type != MAC_TYPE_EMAC)
#endif
            ag_drv_rnr_regs_cfg_cpu_wakeup_set(dcl_core,
                    dcl_feature_cfg[feature].dcl_thread_number_2);
        }
#endif
    }

    /* Wait for feature update to complete */
    rc = dcl_wait_complete(feature);
    if (rc)
    {
        BDMF_TRACE_ERR("DCL: timeout on DCL on feature %d index 0x%x\n", feature, index);
        LOG_EVENT(system_set, 0, ev_dcl_failure, 2, feature, index);
    }
    else
    {
        LOG_EVENT(system_set, 0, ev_dcl_update, 2, feature, index);
    }

    /* DCL is done now*/
#else
    bdmf_trace("******************** MM **************** featue=%d, index=%d:\n", feature, index);
    drv_rnr_load_instructions(tm_get_core_for_tm(dcl_feature_cfg[feature].tm_id), dcl_feature_cfg[feature].task_wake_up_addr, dcl_feature_cfg[feature].task_image_size, &(dcl_feature_cfg[feature].fw_dcl_binaries[index])[0]);
#endif
}

void dcl_update(u_int32_t feature, u_int32_t define_index, bdmf_boolean enable)
{
    if (feature >= DCL_NUM_OF_FEATURES)
        return;
    if (dcl_feature_cfg[feature].force_image == 1)
        return;

    /* Once enabled, keep AQM_STAT/QSTAT feature sticky.
     * This allows proper handling of QSTAT enabled packets (pd->qstat_enabled) remaining
     * in the queue after the feature isn't required, by adjusting their SOP and length.
     */
    if (define_index == DCL_ETH0_DDCL_TM_AQMSTAT_OR_QSTAT)
    {
        if (active_defines_data[feature] & (1 << define_index))
            enable = 1;
    }

    active_defines_data[feature] = (active_defines_data[feature] & (~(1 << define_index))) | (enable << define_index);
    if (active_defines_data[feature] != mirror_defines_data[feature])
    {
        mirror_defines_data[feature] = active_defines_data[feature];
        dcl_update_image(feature);
    }
}

/* Function to print the status of each bit */
#ifdef XEPON_SUPPORT
static void print_active_bits(DCL_PON_CONFIGURATION_U config)
#else
static void print_active_bits(DCL_ETH0_CONFIGURATION_U config)
#endif
{
    bdmf_trace("Configuration bit statuses:\n");
    bdmf_trace("DCL_TM_WRR_ONLY: %s\n", config.DDCL_TM_WRR_ONLY ? "set" : "not set");
    bdmf_trace("DCL_TM_SP_ONLY: %s\n", config.DDCL_TM_SP_ONLY ? "set" : "not set");
    bdmf_trace("DCL_TM_AQM_SUPPORT: %s\n", config.DDCL_TM_AQM_SUPPORT ? "set" : "not set");
    bdmf_trace("DCL_TM_SECONDARY_SCHEDULER_SUPPORT: %s\n", config.DDCL_TM_SECONDARY_SCHEDULER_SUPPORT ? "set" : "not set");
    bdmf_trace("DCL_TM_SCHEDULER_RL_SUPPORT: %s\n", config.DDCL_TM_SCHEDULER_RL_SUPPORT ? "set" : "not set");
    bdmf_trace("DCL_TM_QUEUE_RL_SUPPORT: %s\n", config.DDCL_TM_QUEUE_RL_SUPPORT ? "set" : "not set");
    bdmf_trace("DCL_TM_DEBUG_SUPPORT: %s\n", config.DDCL_TM_DEBUG_SUPPORT ? "set" : "not set");
    bdmf_trace("DDCL_TM_AQMSTAT_OR_QSTAT: %s\n", config.DDCL_TM_AQMSTAT_OR_QSTAT ? "set" : "not set");

#ifdef XEPON_SUPPORT
    bdmf_trace("DCL_TM_XEPON_SUPPORT: %s\n", config.DDCL_TM_XEPON_SUPPORT ? "set" : "not set");
#endif
}

void dcl_force_image(u_int32_t feature, u_int32_t image_id)
{
    if (feature >= DCL_NUM_OF_FEATURES)
        return;
    dcl_feature_cfg[feature].force_image = 1;
    active_defines_data[feature] = image_id;
    BDMF_TRACE_DBG("FORCE\n");
    dcl_update_image(feature);
}

void dcl_print_status(void)
{
    int i;
#ifdef XEPON_SUPPORT
    DCL_PON_CONFIGURATION_U config;
#else
    DCL_ETH0_CONFIGURATION_U config;
#endif
    bdmf_trace("\n------------------------------------------------------\n");
    for (i = 0; i < DCL_NUM_OF_FEATURES; i++)
    {
        bdmf_trace("feature(%d) %s: tm_id=%d, image id=%d:\n", i, dcl_feature_cfg[i].name, dcl_feature_cfg[i].tm_id, active_defines_data[i]);
        config.word = active_defines_data[i];
        print_active_bits(config);
    }
    bdmf_trace("\n------------------------------------------------------\n");
}

#ifdef XEPON_SUPPORT
void dcl_get_active_data(DCL_PON_CONFIGURATION_U *active_data, DCL_FEATURES_E dcl_index)
#else
void dcl_get_active_data(DCL_ETH0_CONFIGURATION_U *active_data, DCL_FEATURES_E dcl_index)
#endif
{
    if (dcl_index >= DCL_NUM_OF_FEATURES)
        return;
    (*active_data).word = active_defines_data[dcl_index];
}

#endif /* DCL_SUPPORT */
