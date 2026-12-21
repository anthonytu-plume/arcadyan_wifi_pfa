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


#include "rdd.h"
#include "rdd_defs.h"
#include "rdd_init.h"
#include "rdd_dhd_helper.h"
#include "rdp_drv_dhd.h"
#include "XRDP_AG.h"
#include "rdd_map_auto.h"

#include "rdd_common.h"
#include "rdd_init_pon_common.h"
#include "rdd_runner_proj_defs.h"
#include "rdd_dhd_helper.h"
#include "rdp_drv_dhd.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_qm.h"
#ifndef TM_C_CODE
#include "rdd_service_queues.h"
#endif
#include "rdd_debug.h"
#include "rdd_spdsvc.h"
#include "rdd_image_macros.h"
#include "hw_defs.h"

#if defined(RDP_SIM) && (CHIP_VER >= RDP_GEN_100)
#include "sim_support.h"
#endif


static void image_with_processing_set(uint32_t local_regs[][NUM_OF_LOCAL_REGS], int st0, int st1, int st2, int st3, int st4, int st5, int st6, int st7);
static void image4_with_processing_set(uint32_t local_regs[][NUM_OF_LOCAL_REGS], int st0, int st1, int st2, int st3);

/* use this flag to replace normal processing with the simplified PP handling
 * which derives the QM queue id from the top 15 bits of the DMAC address 
 */ 

#ifdef USE_BDMF_SHELL
extern int rdd_make_shell_commands(void);
#endif /* USE_BDMF_SHELL */

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

extern int reg_id[32];
DEFINE_BDMF_FASTLOCK(int_lock);
DEFINE_BDMF_FASTLOCK(iptv_lock);
DEFINE_BDMF_FASTLOCK(int_lock_irq);
DEFINE_BDMF_FASTLOCK(tm_driver_service_lock);

static bcmos_bool _use_simple_pp;

static void image_with_processing_set(uint32_t local_regs[][NUM_OF_LOCAL_REGS], int st0, int st1, int st2, int st3, int st4, int st5, int st6, int st7)
{
    /* Stack init - should point to the end of stack */
    local_regs[8][reg_id[30]] = st0 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[9][reg_id[30]] = st1 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[10][reg_id[30]] = st2 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[11][reg_id[30]] = st3 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[12][reg_id[30]] = st4 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[13][reg_id[30]] = st5 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[14][reg_id[30]] = st6 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[15][reg_id[30]] = st7 + C_DEFS_PROCESSING_STACK_SIZE;    
}

static void image4_with_processing_set(uint32_t local_regs[][NUM_OF_LOCAL_REGS], int st0, int st1, int st2, int st3)
{
    /* Stack init - should point to the end of stack */
    local_regs[8][reg_id[30]] = st0 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[9][reg_id[30]] = st1 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[10][reg_id[30]] = st2 + C_DEFS_PROCESSING_STACK_SIZE;
    local_regs[11][reg_id[30]] = st3 + C_DEFS_PROCESSING_STACK_SIZE;
}

static void image_0_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_0_IMAGE_0_LAST);

    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_0_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, PROCESSING_START_TASK);

    /* PROCESSING : thread 8-15 */
    for (task = IMAGE_0_IMAGE_0_PROCESSING0_THREAD_NUMBER; task <= IMAGE_0_IMAGE_0_PROCESSING7_THREAD_NUMBER; task++)
    {
        if (!_use_simple_pp)
            local_regs[task][reg_id[0]] = ADDRESS_OF(image_0, processing_wakeup_request);
#if (CHIP_VER >= RDP_GEN_100) && defined(SIMPLIFIED_PP)
        else
            local_regs[task][reg_id[0]] = ADDRESS_OF(image_0, processing_reduced_task_1st_wakeup_request);
#endif

        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_0_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_0_IMAGE_0_PROCESSING0_THREAD_NUMBER));
    }

    image_with_processing_set(local_regs, IMAGE_0_PROCESSING0_STACK_ADDRESS, IMAGE_0_PROCESSING1_STACK_ADDRESS, IMAGE_0_PROCESSING2_STACK_ADDRESS,
    IMAGE_0_PROCESSING3_STACK_ADDRESS, IMAGE_0_PROCESSING4_STACK_ADDRESS, IMAGE_0_PROCESSING5_STACK_ADDRESS, IMAGE_0_PROCESSING6_STACK_ADDRESS, 
    IMAGE_0_PROCESSING7_STACK_ADDRESS);

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_1_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_1_IMAGE_1_LAST);
    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_1_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, PROCESSING_START_TASK);

#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
    /* SPU request preparation */
    local_regs[IMAGE_1_IMAGE_1_SPU_REQUEST_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_1, c_spu_request_wakeup_request);
    local_regs[IMAGE_1_IMAGE_1_SPU_REQUEST_THREAD_NUMBER][reg_id[30]] = IMAGE_1_SPU_REQUEST_STACK_ADDRESS + IMAGE_1_SPU_REQUEST_STACK_BYTE_SIZE;

    /* SPU response thread */
    local_regs[IMAGE_1_IMAGE_1_SPU_RESPONSE_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_1, c_spu_response_wakeup_request);
    local_regs[IMAGE_1_IMAGE_1_SPU_RESPONSE_THREAD_NUMBER][reg_id[30]] = IMAGE_1_SPU_RESPONSE_STACK_ADDRESS+IMAGE_1_SPU_RESPONSE_STACK_BYTE_SIZE;
#endif

    /* PROCESSING : thread 8-15 */
    for (task = IMAGE_1_IMAGE_1_PROCESSING0_THREAD_NUMBER; task <= IMAGE_1_IMAGE_1_PROCESSING7_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_1, processing_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_1_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_1_IMAGE_1_PROCESSING0_THREAD_NUMBER));
    }

    image_with_processing_set(local_regs, IMAGE_1_PROCESSING0_STACK_ADDRESS, IMAGE_1_PROCESSING1_STACK_ADDRESS, IMAGE_1_PROCESSING2_STACK_ADDRESS,
    IMAGE_1_PROCESSING3_STACK_ADDRESS, IMAGE_1_PROCESSING4_STACK_ADDRESS, IMAGE_1_PROCESSING5_STACK_ADDRESS, IMAGE_1_PROCESSING6_STACK_ADDRESS, 
    IMAGE_1_PROCESSING7_STACK_ADDRESS);

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}


static void image_2_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_2_IMAGE_2_LAST);

    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_2_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, PROCESSING_START_TASK);

    /* DIRECT PROCESSING : thread */
    local_regs[IMAGE_2_IMAGE_2_DIRECT_FLOW_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_2, direct_flow_wakeup_request);
    local_regs[IMAGE_2_IMAGE_2_DIRECT_FLOW_THREAD_NUMBER][reg_id[30]] = IMAGE_2_DIRECT_FLOW_STACK_ADDRESS + C_DEFS_DIRECT_FLOW_STACK_SIZE;

    /* PROCESSING : thread 8-15 */
    for (task = IMAGE_2_IMAGE_2_PROCESSING0_THREAD_NUMBER; task <= IMAGE_2_IMAGE_2_PROCESSING7_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_2, processing_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_2_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_2_IMAGE_2_PROCESSING0_THREAD_NUMBER));
    }

    image_with_processing_set(local_regs, IMAGE_2_PROCESSING0_STACK_ADDRESS, IMAGE_2_PROCESSING1_STACK_ADDRESS, IMAGE_2_PROCESSING2_STACK_ADDRESS,
    IMAGE_2_PROCESSING3_STACK_ADDRESS, IMAGE_2_PROCESSING4_STACK_ADDRESS, IMAGE_2_PROCESSING5_STACK_ADDRESS, IMAGE_2_PROCESSING6_STACK_ADDRESS, 
    IMAGE_2_PROCESSING7_STACK_ADDRESS);

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_3_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_3_IMAGE_3_LAST);
    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_3_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, PROCESSING_START_TASK);

    /* PROCESSING : thread 8-15 */
    for (task = IMAGE_3_IMAGE_3_PROCESSING0_THREAD_NUMBER; task <= IMAGE_3_IMAGE_3_PROCESSING7_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_3, processing_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_3_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_3_IMAGE_3_PROCESSING0_THREAD_NUMBER));
    }

    /* GENERAL_TIMER: thread 0 */
    local_regs[IMAGE_3_IMAGE_3_GENERAL_TIMER_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_3, general_timer_wakeup_request);
    local_regs[IMAGE_3_IMAGE_3_GENERAL_TIMER_THREAD_NUMBER][reg_id[30]] = IMAGE_3_GENERAL_TIMER_STACK_ADDRESS + RDD_GENERAL_TIMER_STACK_SIZE;

#if defined(SCORE_SUPPORT)
    local_regs[IMAGE_3_IMAGE_3_DATA_TRACE_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_3, data_trace_task_wakeup_request);
    local_regs[IMAGE_3_IMAGE_3_DATA_TRACE_THREAD_NUMBER][reg_id[30]] = IMAGE_3_DATA_TRACE_STACK_ADDRESS + IMAGE_3_DATA_TRACE_STACK_BYTE_SIZE;
#endif

    image_with_processing_set(local_regs, IMAGE_3_PROCESSING0_STACK_ADDRESS, IMAGE_3_PROCESSING1_STACK_ADDRESS, IMAGE_3_PROCESSING2_STACK_ADDRESS,
    IMAGE_3_PROCESSING3_STACK_ADDRESS, IMAGE_3_PROCESSING4_STACK_ADDRESS, IMAGE_3_PROCESSING5_STACK_ADDRESS, IMAGE_3_PROCESSING6_STACK_ADDRESS, 
    IMAGE_3_PROCESSING7_STACK_ADDRESS);

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_4_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_4_IMAGE_4_LAST);

    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_4_PROCESSING_4_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, PROCESSING_START_TASK);

    /* PROCESSING : threads 8 .. IMAGE_4_LAST_PROCESSING_THREAD_NUMBER (4 tasks) */
    for (task = IMAGE_4_IMAGE_4_PROCESSING0_THREAD_NUMBER; task <= IMAGE_4_IMAGE_4_PROCESSING3_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_4, processing_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_4_PROCESSING_4_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_4_IMAGE_4_PROCESSING0_THREAD_NUMBER));
    }

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    /* SPDSVC_GEN - UDP Speed test generator (iperf3 / udp_spdt) */
#define SPDSVC_STACK_TOP_ADDRESS_0 (IMAGE_4_SPDSVC_GEN0_STACK_ADDRESS + IMAGE_4_SPDSVC_GEN0_STACK_BYTE_SIZE)
#define SPDSVC_STACK_TOP_ADDRESS_1 (IMAGE_4_SPDSVC_GEN1_STACK_ADDRESS + IMAGE_4_SPDSVC_GEN1_STACK_BYTE_SIZE)
    for (task = IMAGE_4_IMAGE_4_SPDSVC_GEN0_THREAD_NUMBER; task <= IMAGE_4_IMAGE_4_SPDSVC_GEN1_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_4, c_spdsvc_gen_wakeup_request);
        local_regs[task][reg_id[8]] = task - IMAGE_4_IMAGE_4_SPDSVC_GEN0_THREAD_NUMBER;
        local_regs[task][reg_id[30]] = (task - IMAGE_4_IMAGE_4_SPDSVC_GEN0_THREAD_NUMBER) ? SPDSVC_STACK_TOP_ADDRESS_1 : SPDSVC_STACK_TOP_ADDRESS_0;
    }

    local_regs[IMAGE_4_IMAGE_4_SPDSVC_ANALYZER_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_4, c_spdsvc_analyzer_wakeup_request);
    local_regs[IMAGE_4_IMAGE_4_SPDSVC_ANALYZER_THREAD_NUMBER][reg_id[30]] = IMAGE_4_SPDSVC_ANALYZER_STACK_ADDRESS+IMAGE_4_SPDSVC_ANALYZER_STACK_BYTE_SIZE;
    local_regs[IMAGE_4_IMAGE_4_SPDSVC_ANALYZER_THREAD_NUMBER][reg_id[8]] = IMAGE_4_SPDSVC_ANALYZER_PD_FIFO_TABLE_ADDRESS;
    local_regs[IMAGE_4_IMAGE_4_SPDSVC_ANALYZER_THREAD_NUMBER][reg_id[9]] = IMAGE_4_SPDSVC_ANALYZER_UPDATE_FIFO_TABLE_ADDRESS;

    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_4, tcpspdtest_download_wakeup_request);
    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER][reg_id[30]] = IMAGE_4_TCPSPDTEST_DOWNLOAD_STACK_ADDRESS+IMAGE_4_TCPSPDTEST_DOWNLOAD_STACK_BYTE_SIZE;
    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER][reg_id[8]] = IMAGE_4_TCPSPDTEST_DOWNLOAD_PD_FIFO_TABLE_ADDRESS;
    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_DOWNLOAD_THREAD_NUMBER][reg_id[9]] = IMAGE_4_TCPSPDTEST_DOWNLOAD_UPDATE_FIFO_TABLE_ADDRESS;

    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_4, tcpspdtest_upload_wakeup_request);
    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_THREAD_NUMBER][reg_id[30]] = IMAGE_4_TCPSPDTEST_UPLOAD_STACK_ADDRESS+IMAGE_4_TCPSPDTEST_UPLOAD_STACK_BYTE_SIZE;
    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_THREAD_NUMBER][reg_id[8]] = IMAGE_4_TCPSPDTEST_UPLOAD_PD_FIFO_TABLE_ADDRESS;
    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_THREAD_NUMBER][reg_id[9]] = IMAGE_4_TCPSPDTEST_UPLOAD_UPDATE_FIFO_TABLE_ADDRESS;


    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_TIMER_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_4, tcpspdtest_upload_timer_wakeup_request);
    local_regs[IMAGE_4_IMAGE_4_TCPSPDTEST_UPLOAD_TIMER_THREAD_NUMBER][reg_id[30]] = IMAGE_4_TCPSPDTEST_UPLOAD_TIMER_STACK_ADDRESS+IMAGE_4_TCPSPDTEST_UPLOAD_TIMER_STACK_BYTE_SIZE;
#endif

    image4_with_processing_set(local_regs, IMAGE_4_PROCESSING0_STACK_ADDRESS, IMAGE_4_PROCESSING1_STACK_ADDRESS, IMAGE_4_PROCESSING2_STACK_ADDRESS,
    IMAGE_4_PROCESSING3_STACK_ADDRESS);

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_5_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_5_IMAGE_5_LAST); /* temporary not for submit */

    /* GENERAL_TIMER: thread 0 */
    local_regs[IMAGE_5_IMAGE_5_GENERAL_TIMER_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_5, general_timer_wakeup_request);
    local_regs[IMAGE_5_IMAGE_5_GENERAL_TIMER_THREAD_NUMBER][reg_id[30]] = IMAGE_5_GENERAL_TIMER_STACK_ADDRESS + RDD_GENERAL_TIMER_STACK_SIZE;

    local_regs[IMAGE_5_IMAGE_5_CPU_TX_FPM_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_5, c_cpu_tx_fpm_wakeup_request);
    local_regs[IMAGE_5_IMAGE_5_CPU_TX_FPM_THREAD_NUMBER][reg_id[30]] = IMAGE_5_CPU_TX_FPM_STACK_ADDRESS + RDD_CPU_TX_FPM_STACK_SIZE;

    local_regs[IMAGE_5_IMAGE_5_CPU_TX_REPRO_THREAD_NUMBER][reg_id[0]] = ADDRESS_OF(image_5, cpu_tx_repro_task_wakeup_request);
    local_regs[IMAGE_5_IMAGE_5_CPU_TX_REPRO_THREAD_NUMBER][reg_id[8]] = IMAGE_5_IMAGE_5_CPU_TX_REPRO_THREAD_NUMBER;
    local_regs[IMAGE_5_IMAGE_5_CPU_TX_REPRO_THREAD_NUMBER][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_5_REPO_TASKS_PACKET_BUFFER_ADDRESS, 0);
    local_regs[IMAGE_5_IMAGE_5_CPU_TX_REPRO_THREAD_NUMBER][reg_id[30]] = IMAGE_5_CPU_TX_REPRO_STACK_ADDRESS + RDD_CPU_TX_REPRO_STACK_SIZE;

    task = IMAGE_5_IMAGE_5_CPU_TX_FROM_ABS_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_5, c_cpu_tx_from_abs_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_5_REPROC2_TRANSMIT_TASK_WAKE_UP_BB_MSG_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_5_CPU_TX_FROM_ABS_STACK_ADDRESS + RDD_CPU_TX_FROM_ABS_STACK_SIZE;


    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_5_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, PROCESSING_START_TASK);

    /* PROCESSING : thread 8-15 */
    for (task = IMAGE_5_IMAGE_5_PROCESSING0_THREAD_NUMBER; task <= IMAGE_5_IMAGE_5_PROCESSING7_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_5, processing_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_5_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_5_IMAGE_5_PROCESSING0_THREAD_NUMBER));
    }

    image_with_processing_set(local_regs, IMAGE_5_PROCESSING0_STACK_ADDRESS, IMAGE_5_PROCESSING1_STACK_ADDRESS, IMAGE_5_PROCESSING2_STACK_ADDRESS,
    IMAGE_5_PROCESSING3_STACK_ADDRESS, IMAGE_5_PROCESSING4_STACK_ADDRESS, IMAGE_5_PROCESSING5_STACK_ADDRESS, IMAGE_5_PROCESSING6_STACK_ADDRESS, 
    IMAGE_5_PROCESSING7_STACK_ADDRESS);
    
    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_6_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_6_IMAGE_6_LAST);

    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_6_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, PROCESSING_START_TASK);

    /* PROCESSING : thread 8-15 */
    for (task = IMAGE_6_IMAGE_6_PROCESSING0_THREAD_NUMBER; task <= IMAGE_6_IMAGE_6_PROCESSING7_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_6, processing_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_6_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_6_IMAGE_6_PROCESSING0_THREAD_NUMBER));
    }

    image_with_processing_set(local_regs, IMAGE_6_PROCESSING0_STACK_ADDRESS, IMAGE_6_PROCESSING1_STACK_ADDRESS, IMAGE_6_PROCESSING2_STACK_ADDRESS,
    IMAGE_6_PROCESSING3_STACK_ADDRESS, IMAGE_6_PROCESSING4_STACK_ADDRESS, IMAGE_6_PROCESSING5_STACK_ADDRESS, IMAGE_6_PROCESSING6_STACK_ADDRESS, 
    IMAGE_6_PROCESSING7_STACK_ADDRESS);

    /* DHD_TX_COMPLETE_0 */
    task = IMAGE_6_IMAGE_6_DHD_TX_COMPLETE_0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_6, c_dhd_tx_complete_wakeup_request);
    local_regs[task][reg_id[8]] = 0;
    local_regs[task][reg_id[30]] = IMAGE_6_DHD_TX_COMPLETE_0_STACK_ADDRESS + C_DEFS_DHD_TX_COMPLETE_STACK_SIZE;

    /* DHD_TX_COMPLETE_1 */
    task = IMAGE_6_IMAGE_6_DHD_TX_COMPLETE_1_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_6, c_dhd_tx_complete_wakeup_request);
    local_regs[task][reg_id[8]] = 1;
    local_regs[task][reg_id[30]] = IMAGE_6_DHD_TX_COMPLETE_1_STACK_ADDRESS + C_DEFS_DHD_TX_COMPLETE_STACK_SIZE;

    /* DHD_TX_COMPLETE_2 */
    task = IMAGE_6_IMAGE_6_DHD_TX_COMPLETE_2_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_6, c_dhd_tx_complete_wakeup_request);
    local_regs[task][reg_id[8]] = 2;
    local_regs[task][reg_id[30]] = IMAGE_6_DHD_TX_COMPLETE_2_STACK_ADDRESS + C_DEFS_DHD_TX_COMPLETE_STACK_SIZE;

    /* DHD_RX_COMPLETE_0 */
    task = IMAGE_6_IMAGE_6_DHD_RX_COMPLETE_0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_6, c_dhd_rx_complete_wakeup_request);
    local_regs[task][reg_id[8]] = 0;
    local_regs[task][reg_id[30]] = IMAGE_6_DHD_RX_COMPLETE_0_STACK_ADDRESS + C_DEFS_DHD_RX_COMPLETE_STACK_SIZE;

    /* DHD_RX_COMPLETE_1 */
    task = IMAGE_6_IMAGE_6_DHD_RX_COMPLETE_1_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_6, c_dhd_rx_complete_wakeup_request);
    local_regs[task][reg_id[8]] = 1;
    local_regs[task][reg_id[30]] = IMAGE_6_DHD_RX_COMPLETE_1_STACK_ADDRESS + C_DEFS_DHD_RX_COMPLETE_STACK_SIZE;

    /* DHD_RX_COMPLETE_2 */
    task = IMAGE_6_IMAGE_6_DHD_RX_COMPLETE_2_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_6, c_dhd_rx_complete_wakeup_request);
    local_regs[task][reg_id[8]] = 2;
    local_regs[task][reg_id[30]] = IMAGE_6_DHD_RX_COMPLETE_2_STACK_ADDRESS + C_DEFS_DHD_RX_COMPLETE_STACK_SIZE;

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_7_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_7_IMAGE_7_LAST);

    /* Set base address and start thread to multicast thread (thread number 6) */
    ag_drv_all_rnr_regs_cfg_ext_acc_cfg_set(core_index, PACKET_BUFFER_PD_PTR(IMAGE_7_PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_ADDRESS, 0), 8, 8, MULTICAST_PROCESSING_START_TASK);

    /* PROCESSING_MCAST : thread 6-7 */
    for (task = IMAGE_7_IMAGE_7_MULTICAST0_THREAD_NUMBER; task <= IMAGE_7_IMAGE_7_MULTICAST1_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_7, processing_mcast_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_7_PROCESSING_MCAST_2_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_7_IMAGE_7_MULTICAST0_THREAD_NUMBER));
    }

    local_regs[IMAGE_7_IMAGE_7_MULTICAST0_THREAD_NUMBER][reg_id[30]] = IMAGE_7_MULTICAST0_STACK_ADDRESS + C_DEFS_PROCESSING_MCAST_STACK_SIZE;
    local_regs[IMAGE_7_IMAGE_7_MULTICAST1_THREAD_NUMBER][reg_id[30]] = IMAGE_7_MULTICAST1_STACK_ADDRESS + C_DEFS_PROCESSING_MCAST_STACK_SIZE;

    /* PROCESSING : thread 8-15 */
    for (task = IMAGE_7_IMAGE_7_PROCESSING0_THREAD_NUMBER; task <= IMAGE_7_IMAGE_7_PROCESSING7_THREAD_NUMBER; task++)
    {
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_7, processing_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = PACKET_BUFFER_PD_PTR(IMAGE_7_PROCESSING_8_TASKS_PACKET_BUFFER_ADDRESS, (task - IMAGE_7_IMAGE_7_PROCESSING0_THREAD_NUMBER));
    }

    image_with_processing_set(local_regs, IMAGE_7_PROCESSING0_STACK_ADDRESS, IMAGE_7_PROCESSING1_STACK_ADDRESS, IMAGE_7_PROCESSING2_STACK_ADDRESS,
    IMAGE_7_PROCESSING3_STACK_ADDRESS, IMAGE_7_PROCESSING4_STACK_ADDRESS, IMAGE_7_PROCESSING5_STACK_ADDRESS, IMAGE_7_PROCESSING6_STACK_ADDRESS, 
    IMAGE_7_PROCESSING7_STACK_ADDRESS);

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_8_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task, task_addr_idx;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_8_TM_LAN_LAST);

    /* UpdateRL Task */
    task = IMAGE_8_TM_LAN_UPDATE_RL_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_8, update_rl_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_8_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_8_GSU0_RL_UPDATE_RESPONSE_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_8_UPDATE_RL_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_RL_STACK_SIZE;

    /* UpdateAQM Task */
    task = IMAGE_8_TM_LAN_UPDATE_AQM_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_8, update_aqm_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_8_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_8_AQM_QUEUE_TABLE_ADDRESS;
    local_regs[task][reg_id[10]] = IMAGE_8_GSU0_AQM_UPDATE_STATUS_RESPONSE_ADDRESS;
    local_regs[task][reg_id[11]] = task;
    local_regs[task][reg_id[12]] = IMAGE_8_AQM_QUEUE_CFG_TABLE_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_8_UPDATE_AQM_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_AQM_STACK_SIZE;

    /* Driver Service Task */
    task = IMAGE_8_TM_LAN_DRIVER_SERVICE_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_8, driver_service_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_8_DRIVER_SERVICE_TABLE_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_8_DRIVER_SERVICE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_8_DRIVER_SERVICE_STACK_ADDRESS + CRDP_TM_DEFS_DRIVER_SERVICE_STACK_SIZE;

    /* UpdateFifo Task */
    for (task = IMAGE_8_TM_LAN_UPDATE_FIFO_GSU0_THREAD_NUMBER; task <= IMAGE_8_TM_LAN_UPDATE_FIFO_GSU4_THREAD_NUMBER; task++)
    {
        task_addr_idx = task - IMAGE_8_TM_LAN_UPDATE_FIFO_GSU0_THREAD_NUMBER;
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_8, update_fifo_task_wakeup_request);
        local_regs[task][reg_id[8]] = GET_OFFSET_UPDATE_FIFO_TASK_DESC(IMAGE_TM_LAN, 0, task_addr_idx);
        local_regs[task][reg_id[9]] = GET_OFFSET_UPDATE_FIFO_TABLE(IMAGE_TM_LAN, 0, task_addr_idx);
        local_regs[task][reg_id[10]] = IMAGE_8_AQM_QUEUE_TABLE_ADDRESS;
        local_regs[task][reg_id[11]] = task;
        local_regs[task][reg_id[12]] = GET_OFFSET_AQM_STATS_TABLE(IMAGE_TM_LAN, 0, task_addr_idx);
        local_regs[task][reg_id[30]] = GET_OFFSET_UPDATE_FIFO_STACK(IMAGE_TM_LAN, 0, task_addr_idx) + CRDP_TM_DEFS_UPDATE_FIFO_STACK_SIZE;
    }

    /* Transmit Task */
    for (task = IMAGE_8_TM_LAN_TX_GSU0_THREAD_NUMBER; task <= IMAGE_8_TM_LAN_TX_GSU4_THREAD_NUMBER; task++)
    {
        task_addr_idx = task - IMAGE_8_TM_LAN_TX_GSU0_THREAD_NUMBER;
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_8, transmit_task_wakeup_request);
        local_regs[task][reg_id[8]] = task;
        local_regs[task][reg_id[9]] = GET_OFFSET_TRANSMIT_TASK_DESC(IMAGE_TM_LAN, task_addr_idx);
        local_regs[task][reg_id[10]] = GET_OFFSET_BBHTX_WAKE_UP(IMAGE_TM_LAN, task_addr_idx);
        local_regs[task][reg_id[11]] = GET_OFFSET_GSU_TX_STATUS(IMAGE_TM_LAN, task_addr_idx);
        local_regs[task][reg_id[12]] = GET_OFFSET_PD_FROM_GSU(IMAGE_TM_LAN, task_addr_idx);
        local_regs[task][reg_id[13]] = GET_OFFSET_PTR_UPDATE_TO_MIRRNR(IMAGE_TM_LAN, 0 /* transmit_status_from_gsu->tcont_id is used as offset */);
        local_regs[task][reg_id[14]] = GET_OFFSET_PTR_UPDATE_FROM_MIRRNR(IMAGE_TM_LAN, 0 /* transmit_status_from_gsu->tcont_id is used as offset */);
        local_regs[task][reg_id[15]] = GET_OFFSET_TRANSMIT_MIRROR_PORT_INFO(IMAGE_TM_LAN, task_addr_idx);
        local_regs[task][reg_id[30]] = GET_OFFSET_TX_STACK(IMAGE_TM_LAN, task_addr_idx) + CRDP_TM_DEFS_TX_STACK_SIZE;
    }

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_9_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_9_TM_WAN_LAST);

    /* Reporting Task */
    task = IMAGE_9_TM_WAN_REPORTING_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_9, reporting_task_wakeup_request);
    local_regs[task][reg_id[8]] = drv_qm_get_us_end();
    local_regs[task][reg_id[9]] = xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, EPON_RPT_CNT_QUEUE_STATUS);
    local_regs[task][reg_id[10]] = xrdp_virt2phys(&RU_BLK(QM), 0) + RU_REG_OFFSET(QM, EPON_RPT_CNT_COUNTER);
    local_regs[task][reg_id[30]] = IMAGE_9_REPORTING_STACK_ADDRESS + IMAGE_9_REPORTING_STACK_BYTE_SIZE;

    /* UpdateRL Task */
    task = IMAGE_9_TM_WAN_UPDATE_RL_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_9, update_rl_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_9_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_9_GSU0_RL_UPDATE_RESPONSE_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_9_UPDATE_RL_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_RL_STACK_SIZE;

    /* UpdateAQM Task */
    task = IMAGE_9_TM_WAN_UPDATE_AQM_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_9, update_aqm_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_9_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_9_AQM_QUEUE_TABLE_ADDRESS;
    local_regs[task][reg_id[10]] = IMAGE_9_GSU0_AQM_UPDATE_STATUS_RESPONSE_ADDRESS;
    local_regs[task][reg_id[11]] = task;
    local_regs[task][reg_id[12]] = IMAGE_9_AQM_QUEUE_CFG_TABLE_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_9_UPDATE_AQM_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_AQM_STACK_SIZE;

    /* Driver Service Task */
    task = IMAGE_9_TM_WAN_DRIVER_SERVICE_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_9, driver_service_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_9_DRIVER_SERVICE_TABLE_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_9_DRIVER_SERVICE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_9_DRIVER_SERVICE_STACK_ADDRESS + CRDP_TM_DEFS_DRIVER_SERVICE_STACK_SIZE;

    /* UpdateFifo Task */
    task = IMAGE_9_TM_WAN_UPDATE_FIFO_GSU0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_9, update_fifo_task_wakeup_request);
    local_regs[task][reg_id[8]] = GET_OFFSET_UPDATE_FIFO_TASK_DESC(IMAGE_TM_WAN, 0, 0);
    local_regs[task][reg_id[9]] = GET_OFFSET_UPDATE_FIFO_TABLE(IMAGE_TM_WAN, 0, 0);
    local_regs[task][reg_id[10]] = IMAGE_9_AQM_QUEUE_TABLE_ADDRESS;
    local_regs[task][reg_id[11]] = task;
    local_regs[task][reg_id[12]] = GET_OFFSET_AQM_STATS_TABLE(IMAGE_TM_WAN, 0, 0);
    local_regs[task][reg_id[30]] = GET_OFFSET_UPDATE_FIFO_STACK(IMAGE_TM_WAN, 0, 0) + CRDP_TM_DEFS_UPDATE_FIFO_STACK_SIZE;

    /* Transmit Task */
    task = IMAGE_9_TM_WAN_TX_GSU0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_9, transmit_task_wakeup_request);
    local_regs[task][reg_id[8]] = task;
    local_regs[task][reg_id[9]] = GET_OFFSET_TRANSMIT_TASK_DESC(IMAGE_TM_WAN, 0);
    local_regs[task][reg_id[10]] = GET_OFFSET_BBHTX_WAKE_UP(IMAGE_TM_WAN, 0);
    local_regs[task][reg_id[11]] = GET_OFFSET_GSU_TX_STATUS(IMAGE_TM_WAN, 0);
    local_regs[task][reg_id[12]] = GET_OFFSET_PD_FROM_GSU(IMAGE_TM_WAN, 0);
    local_regs[task][reg_id[13]] = GET_OFFSET_PTR_UPDATE_TO_MIRRNR(IMAGE_TM_WAN, 0);
    local_regs[task][reg_id[14]] = GET_OFFSET_PTR_UPDATE_FROM_MIRRNR(IMAGE_TM_WAN, 0);
    local_regs[task][reg_id[15]] = GET_OFFSET_TRANSMIT_MIRROR_PORT_INFO(IMAGE_TM_WAN, 0);
    local_regs[task][reg_id[30]] = GET_OFFSET_TX_STACK(IMAGE_TM_WAN, 0) + CRDP_TM_DEFS_TX_STACK_SIZE;

    /* FPM_RINGS AND BUFMNG REFILL */
    task = IMAGE_9_TM_WAN_CPU_FPM_BUFMNG_RELEASE_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_9, c_cpu_bufmng_release_wakeup_request);
    local_regs[task][reg_id[8]] = task;
    local_regs[task][reg_id[30]] = IMAGE_9_CPU_FPM_BUFMNG_RELEASE_STACK_ADDRESS + IMAGE_9_CPU_FPM_BUFMNG_RELEASE_STACK_BYTE_SIZE;

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_10_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task, task_addr_idx;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_10_TM_REPROC_LAST);

    /* GENERAL_TIMER task */
    task = IMAGE_10_TM_REPROC_GENERAL_TIMER_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, general_timer_wakeup_request);
    local_regs[task][reg_id[30]] = IMAGE_10_GENERAL_TIMER_STACK_ADDRESS + RDD_GENERAL_TIMER_STACK_SIZE;

    /* UpdateRL Task */
    task = IMAGE_10_TM_REPROC_UPDATE_RL_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, update_rl_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_10_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_10_GSU0_RL_UPDATE_RESPONSE_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_10_UPDATE_RL_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_RL_STACK_SIZE;

    /* UpdateAQM Task */
    task = IMAGE_10_TM_REPROC_UPDATE_AQM_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, update_aqm_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_10_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_10_AQM_QUEUE_TABLE_ADDRESS;
    local_regs[task][reg_id[10]] = IMAGE_10_GSU0_AQM_UPDATE_STATUS_RESPONSE_ADDRESS;
    local_regs[task][reg_id[11]] = task;
    local_regs[task][reg_id[12]] = IMAGE_10_AQM_QUEUE_CFG_TABLE_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_10_UPDATE_AQM_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_AQM_STACK_SIZE;

    /* Driver Service Task */
    task = IMAGE_10_TM_REPROC_DRIVER_SERVICE_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, driver_service_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_10_DRIVER_SERVICE_TABLE_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_10_DRIVER_SERVICE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_10_DRIVER_SERVICE_STACK_ADDRESS + CRDP_TM_DEFS_DRIVER_SERVICE_STACK_SIZE;

    /* UpdateFifo Task */
    task = IMAGE_10_TM_REPROC_UPDATE_FIFO_GSU0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, update_fifo_task_wakeup_request);
    local_regs[task][reg_id[8]] = GET_OFFSET_UPDATE_FIFO_TASK_DESC(IMAGE_TM_REPROC, 0, 0);
    local_regs[task][reg_id[9]] = GET_OFFSET_UPDATE_FIFO_TABLE(IMAGE_TM_REPROC, 0, 0);
    local_regs[task][reg_id[10]] = IMAGE_10_AQM_QUEUE_TABLE_ADDRESS;
    local_regs[task][reg_id[11]] = task;
    local_regs[task][reg_id[12]] = GET_OFFSET_AQM_STATS_TABLE(IMAGE_TM_REPROC, 0, 0);
    local_regs[task][reg_id[30]] = GET_OFFSET_UPDATE_FIFO_STACK(IMAGE_TM_REPROC, 0, 0) + CRDP_TM_DEFS_UPDATE_FIFO_STACK_SIZE;

    /* Transmit Task */
    task = IMAGE_10_TM_REPROC_TX_GSU0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, transmit_cpurx_task_wakeup_request);
    local_regs[task][reg_id[8]] = GET_OFFSET_TRANSMIT_TASK_DESC(IMAGE_TM_REPROC, 0);
    local_regs[task][reg_id[9]] = GET_OFFSET_BBHTX_WAKE_UP(IMAGE_TM_REPROC, 0);
    local_regs[task][reg_id[10]] = GET_OFFSET_GSU_TX_STATUS(IMAGE_TM_REPROC, 0);
    local_regs[task][reg_id[11]] = GET_OFFSET_PD_FROM_GSU(IMAGE_TM_REPROC, 0);
    local_regs[task][reg_id[12]] = BBHTX_2_CHANNEL_CPU0;
    local_regs[task][reg_id[30]] = GET_OFFSET_TX_STACK(IMAGE_TM_REPROC, 0) + CRDP_TM_DEFS_TX_STACK_SIZE;

    /* TransmitNoGsu Task */
    for (task = IMAGE_10_TM_REPROC_TX_REPROC0_THREAD_NUMBER; task <= IMAGE_10_TM_REPROC_TX_REPROC1_THREAD_NUMBER; task++)
    {
        task_addr_idx = task - IMAGE_10_TM_REPROC_TX_REPROC0_THREAD_NUMBER;
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, transmit_nogsu_task_wakeup_request);
        local_regs[task][reg_id[8]] = GET_OFFSET_TRANSMIT_NOGSU_TASK_DESC(task_addr_idx);
        local_regs[task][reg_id[9]] = GET_OFFSET_BBHTX_WAKE_UP(IMAGE_TM_REPROC, 1+task_addr_idx);
        local_regs[task][reg_id[10]] = GET_OFFSET_NOGSU_PD_FIFO_TABLE(task_addr_idx);
        local_regs[task][reg_id[11]] = GET_OFFSET_UPDATE_FIFO_TABLE(IMAGE_TM_REPROC, 0, 1+task_addr_idx);
        local_regs[task][reg_id[30]] = GET_OFFSET_TX_NOGSU_STACK(task_addr_idx) + CRDP_TM_DEFS_TX_NOGSU_STACK_SIZE;
    }

    task = IMAGE_10_TM_REPROC_CPU_RX_CSO_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, cpu_rx_cso_task_wakeup_request);
    local_regs[task][reg_id[8]] = GET_OFFSET_BBHTX_WAKE_UP(IMAGE_TM_REPROC,  BBHTX_2_CHANNEL_CSO_0);
    local_regs[task][reg_id[9]] = GET_OFFSET_NOGSU_PD_FIFO_TABLE(CPU_RX_CSO_TBL_IDX);
    local_regs[task][reg_id[10]] = IMAGE_10_CPU_RX_CSO_UPDATE_FIFO_TABLE_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_10_CPU_RX_CSO_STACK_ADDRESS + C_DEFS_CPU_RX_CSO_STACK_SIZE;

    task = IMAGE_10_TM_REPROC_CPU_RX_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, c_cpu_rx_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_10_CPU_RX_XPM_PD_FIFO_TABLE_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_10_CPU_RX_XPM_UPDATE_FIFO_TABLE_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_10_CPU_RX_STACK_ADDRESS + C_DEFS_CPU_RX_STACK_SIZE;

    task = IMAGE_10_TM_REPROC_DHD_TIMER_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, c_dhd_timer_wakeup_request);
    local_regs[task][reg_id[30]] = IMAGE_10_DHD_TIMER_STACK_ADDRESS + C_DEFS_DHD_TIMER_STACK_SIZE;

    /* DHD_TX_POST_UPDATE_FIFO */
    task = IMAGE_10_TM_REPROC_DHD_TX_POST_UPDATE_FIFO_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, c_dhd_tx_post_update_fifo_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_10_DHD_TX_POST_UPDATE_FIFO_TABLE_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_10_DHD_TX_POST_UPDATE_FIFO_STACK_ADDRESS + C_DEFS_DHD_TX_POST_UPDATE_FIFO_STACK_SIZE;

    /* DHD_TX_POST_0 */
    task = IMAGE_10_TM_REPROC_DHD_TX_POST_0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, c_dhd_tx_post_wakeup_request);
    local_regs[task][reg_id[8]] = 0;
    local_regs[task][reg_id[30]] = IMAGE_10_DHD_TX_POST_0_STACK_ADDRESS + C_DEFS_DHD_TX_POST_STACK_SIZE;

    /* DHD_TX_POST_1 */
    task = IMAGE_10_TM_REPROC_DHD_TX_POST_1_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, c_dhd_tx_post_wakeup_request);
    local_regs[task][reg_id[8]] = 1;
    local_regs[task][reg_id[30]] = IMAGE_10_DHD_TX_POST_1_STACK_ADDRESS + C_DEFS_DHD_TX_POST_STACK_SIZE;

    /* DHD_TX_POST_2 */
    task = IMAGE_10_TM_REPROC_DHD_TX_POST_2_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, c_dhd_tx_post_wakeup_request);
    local_regs[task][reg_id[8]] = 2;
    local_regs[task][reg_id[30]] = IMAGE_10_DHD_TX_POST_2_STACK_ADDRESS + C_DEFS_DHD_TX_POST_STACK_SIZE;

    /* DHD_TX_POST_3 - not supported for now*/
    /*task = IMAGE_10_TM_REPROC_DHD_TX_POST_3_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_10, c_dhd_tx_post_wakeup_request);
    local_regs[task][reg_id[8]] = 3;
    local_regs[task][reg_id[30]] = IMAGE_10_DHD_TX_POST_3_STACK_ADDRESS + C_DEFS_DHD_TX_POST_STACK_SIZE;*/

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}

static void image_11_context_set(uint32_t core_index, rdd_init_params_t *init_params)
{
    static uint32_t local_regs[NUM_OF_MAIN_RUNNER_THREADS][NUM_OF_LOCAL_REGS];
    uint32_t *sram_context;
    uint32_t task, task_addr_idx;

    sram_context = (uint32_t *)RUNNER_CORE_CONTEXT_ADDRESS(core_index);

    /* read the local registers from the Context memory - maybe it was initialized by the ACE compiler */
    MREAD_BLK_32(local_regs, sram_context, sizeof(local_regs));
    rdd_global_registers_init(core_index, local_regs, IMAGE_11_TM_SERVICE_LAST);

    /* UpdateRL Task */
    task = IMAGE_11_TM_SERVICE_UPDATE_RL_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_11, update_rl_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_11_RL_UPDATE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_11_GSU0_RL_UPDATE_RESPONSE_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_11_UPDATE_RL_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_RL_STACK_SIZE;

    /* UpdateAQM Task */
    task = IMAGE_11_TM_SERVICE_UPDATE_AQM_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_11, update_aqm_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_11_AQM_PROBABILITY_CALC_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_11_AQM_QUEUE_TABLE_ADDRESS;
    local_regs[task][reg_id[10]] = IMAGE_11_GSU0_AQM_UPDATE_STATUS_RESPONSE_ADDRESS;
    local_regs[task][reg_id[11]] = task;
    local_regs[task][reg_id[12]] = IMAGE_11_AQM_QUEUE_CFG_TABLE_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_11_UPDATE_AQM_STACK_ADDRESS + CRDP_TM_DEFS_UPDATE_AQM_STACK_SIZE;

    /* Driver Service Task */
    task = IMAGE_11_TM_SERVICE_DRIVER_SERVICE_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_11, driver_service_task_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_11_DRIVER_SERVICE_TABLE_ADDRESS;
    local_regs[task][reg_id[9]] = IMAGE_11_DRIVER_SERVICE_TASK_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[10]] = task;
    local_regs[task][reg_id[30]] = IMAGE_11_DRIVER_SERVICE_STACK_ADDRESS + CRDP_TM_DEFS_DRIVER_SERVICE_STACK_SIZE;

    /* UpdateFifo Task */
    task = IMAGE_11_TM_SERVICE_UPDATE_FIFO_GSU0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_11, update_fifo_task_wakeup_request);
    local_regs[task][reg_id[8]] = GET_OFFSET_UPDATE_FIFO_TASK_DESC(IMAGE_TM_SERVICE, 0, 0);
    local_regs[task][reg_id[9]] = GET_OFFSET_UPDATE_FIFO_TABLE(IMAGE_TM_SERVICE, 0, 0);
    local_regs[task][reg_id[10]] = IMAGE_11_AQM_QUEUE_TABLE_ADDRESS;
    local_regs[task][reg_id[11]] = task;
    local_regs[task][reg_id[12]] = GET_OFFSET_AQM_STATS_TABLE(IMAGE_TM_SERVICE, 0, 0);
    local_regs[task][reg_id[30]] = GET_OFFSET_UPDATE_FIFO_STACK(IMAGE_TM_SERVICE, 0, 0) + CRDP_TM_DEFS_UPDATE_FIFO_STACK_SIZE;

    /* UpdateMirror Port Tasks */
    for (task = IMAGE_11_TM_SERVICE_UPDATE_MIRROR_PORT0_THREAD_NUMBER; task <= IMAGE_11_TM_SERVICE_UPDATE_MIRROR_PORT7_THREAD_NUMBER; task++)
    {
        task_addr_idx = task - IMAGE_11_TM_SERVICE_UPDATE_MIRROR_PORT0_THREAD_NUMBER;
        local_regs[task][reg_id[0]] = ADDRESS_OF(image_11, update_mirror_wakeup_request);
        local_regs[task][reg_id[8]] = GET_OFFSET_UPDATE_MIRROR_DESC(task_addr_idx*CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK);
        local_regs[task][reg_id[9]] = GET_OFFSET_UPDATE_MIRROR_WAKE_UP(task_addr_idx*CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK);
        local_regs[task][reg_id[10]] = GET_OFFSET_PTR_UPDATE_FROM_SCHRNR(task_addr_idx*CRDP_TM_DEFS_MAX_MIRROR_PORTS_PER_UPDATE_TASK);
        local_regs[task][reg_id[30]] = GET_OFFSET_UPDATE_MIRROR_STACK(task_addr_idx) + CRDP_TM_DEFS_UPDATE_MIRROR_STACK_SIZE;
    }

    /* Transmit Task */
    task = IMAGE_11_TM_SERVICE_TX_GSU0_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_11, transmit_sq_task_wakeup_request);
    local_regs[task][reg_id[8]] = task;
    local_regs[task][reg_id[9]] = GET_OFFSET_TRANSMIT_TASK_DESC(IMAGE_TM_SERVICE, 0);
    local_regs[task][reg_id[10]] = GET_OFFSET_GSU_TX_STATUS(IMAGE_TM_SERVICE, 0);
    local_regs[task][reg_id[11]] = IMAGE_11_TRANSMIT_TASK_QUEUE_ID_BB_MSG_ADDRESS;
    local_regs[task][reg_id[12]] = GET_OFFSET_PD_FROM_GSU(IMAGE_TM_SERVICE, 0);
    local_regs[task][reg_id[30]] = GET_OFFSET_TX_STACK(IMAGE_TM_SERVICE, 0) + CRDP_TM_DEFS_TX_SQ_STACK_SIZE;

    /* TxMirror Task */
    task = IMAGE_11_TM_SERVICE_TX_MIRROR_THREAD_NUMBER;
    local_regs[task][reg_id[0]] = ADDRESS_OF(image_11, transmit_mirror_wakeup_request);
    local_regs[task][reg_id[8]] = IMAGE_11_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS;
    local_regs[task][reg_id[30]] = IMAGE_11_TX_MIRROR_STACK_ADDRESS + CRDP_TM_DEFS_TX_MIRROR_STACK_SIZE;

    rdp_rnr_write_context(sram_context, local_regs, sizeof(local_regs));
}


static void rdd_local_registers_init(rdd_init_params_t *init_params)
{
    uint32_t core_index;

    for (core_index = 0; core_index < NUM_OF_RUNNER_CORES; core_index++)
    {
        switch (rdp_core_to_image_map[core_index])
        {
        case image_0_runner_image:
            image_0_context_set(core_index, init_params);
            break;

        case image_1_runner_image:
            image_1_context_set(core_index, init_params);
            break;

        case image_2_runner_image:
            image_2_context_set(core_index, init_params);
            break;

        case image_3_runner_image:
            image_3_context_set(core_index, init_params);
            break;

        case image_4_runner_image:
            image_4_context_set(core_index, init_params);
            break;

        case image_5_runner_image:
            image_5_context_set(core_index, init_params);
            break;

        case image_6_runner_image:
            image_6_context_set(core_index, init_params);
            break;

        case image_7_runner_image:
            image_7_context_set(core_index, init_params);
            break;

        case image_8_runner_image:
            image_8_context_set(core_index, init_params);
            break;

        case image_9_runner_image:
            image_9_context_set(core_index, init_params);
            break;

        case image_10_runner_image:
            image_10_context_set(core_index, init_params);
            break;

        case image_11_runner_image:
            image_11_context_set(core_index, init_params);
            break;

        default:
            bdmf_trace("ERROR driver %s:%u| unsupported Runner image = %d\n", __FILE__, __LINE__, rdp_core_to_image_map[core_index]);
            break;
        }
    }
}

static void _rdd_init_channel_id_to_sbpm_bb_id(void)
{
    uint8_t rnr_idx, sbpm_idx;

    for (rnr_idx = 0; rnr_idx < RU_BLK_CNT(ALL_RNR_MEM); rnr_idx++)
    {
        for (sbpm_idx = 0; sbpm_idx < NUM_OF_CHANNELS_PER_INGRESS; sbpm_idx++)
        {
            RDD_BYTES_2_BITS_WRITE_G(get_sbpm_bb_id(sbpm_idx) , RDD_CHANNEL_ID_TO_SBPM_BB_ID_TABLE_ADDRESS_ARR,
                sbpm_idx);
        }
    }
}

int rdd_data_structures_init(rdd_init_params_t *init_params, HW_IPTV_CONFIGURATION_STRUCT *iptv_hw_config)
{
    bdmf_error_t rc = 0;
#ifdef SRAM_FW_DEBUG
    int core;
#endif

#ifdef USE_SIMPLIFIED_PP
    _use_simple_pp = 1;
#else
#if defined(RDP_SIM)
    if (sim_platform_using_emu())
        _use_simple_pp = 1;
    else
#endif
        _use_simple_pp = 0;
#endif

    rdd_dhd_get_offload_cfg();

    rdd_local_registers_init(init_params);
    rdd_cpu_if_init();

    rdd_fpm_pool_number_mapping_cfg(iptv_hw_config->fpm_base_token_size);

    rdp_drv_dhd_skb_fifo_tbl_init();

    rdd_update_global_fpm_cfg();

    rdd_dhd_hw_cfg(&init_params->dhd_hw_config);

    rdd_init_rnr_tm();

#if defined(DEBUG_PRINTS)
    rdd_debug_prints_init();
#endif
    rdd_init_c_stack();

    rdd_rx_flow_init();

    rc = rdd_cpu_proj_init();

    rc = rc ? rc : rdd_ingress_filters_init();

    _rdd_init_channel_id_to_sbpm_bb_id();

#ifdef USE_BDMF_SHELL
    /* register shell commands */
    rc = rc ? : rdd_make_shell_commands();
#endif

#ifdef SRAM_FW_DEBUG
    /* clean debug buffer (DEBUG_SCRATCHPAD was merged into SHARED_DEBUG_BUFFER - see debug.xml) */
    for (core = 0; core < NUM_OF_RUNNER_CORES; core++)
    {
        int i;
        uint16_t num_of_debug_entries = ((RDD_SHARED_DEBUG_BUFFER_SIZE * sizeof(TRACE_EVENT_STRUCT)) / sizeof(DEBUG_FW_TRACE_ENTRY_STRUCT));
        TRACE_EVENT_STRUCT *p = ((TRACE_EVENT_STRUCT *)RDD_SHARED_DEBUG_BUFFER_PTR(core));
        for (i = 0; i < (num_of_debug_entries * 2); i++)
            MWRITE_32((void *)&p->word_32[i], 0);
    }
#endif

    /* start general timer task */
    rdp_runner_cpu_task_wakeup(get_runner_idx(cpu_tx_runner_image), IMAGE_5_IMAGE_5_GENERAL_TIMER_THREAD_NUMBER);

    return rc;
}

int rdd_wakeup_timer_tasks(void)
{
    uint16_t rnr_idx;

    /* UpdateRL and UpdateAQM on TM Runners */
    for (rnr_idx = 0; rnr_idx < NUM_OF_TM_RUNNERS; rnr_idx++)
    {
        rdd_wakeup_tm_task(rnr_idx, UPDATE_RL_TASK_IDS[GET_TM_RUNNER_IMAGE(rnr_idx)]);
        rdd_wakeup_tm_task(rnr_idx, UPDATE_AQM_TASK_IDS[GET_TM_RUNNER_IMAGE(rnr_idx)]);
    }

    return BCM_ERR_OK;
}
