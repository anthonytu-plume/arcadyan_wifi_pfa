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


#ifdef USE_BDMF_SHELL
#include "rdp_drv_shell.h"
#endif
#include "rdp_drv_bkpt.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_bkpt.h"
#include "access_macros.h"
#include "rdd_runner_labels.h"
#include "XRDP_AG.h"
#include "data_path_init.h"

#ifndef RDD_SHARED_DEBUG_BUFFER_PTR
#define RDD_SHARED_DEBUG_BUFFER_PTR(core_id) RDD_RUNNER_PROFILING_TRACE_BUFFER_PTR(core_id)
#define RDD_SHARED_DEBUG_BUFFER_ADDRESS_ARR  RDD_RUNNER_PROFILING_TRACE_BUFFER_ADDRESS_ARR
#define RDD_SHARED_DEBUG_BUFFER_SIZE         RDD_RUNNER_PROFILING_TRACE_BUFFER_SIZE
#endif
#ifndef RDD_RUNNER_PROFILING_TRACE_BUFFER_PTR
#define RDD_RUNNER_PROFILING_TRACE_BUFFER_PTR(core_id) RDD_SHARED_DEBUG_BUFFER_PTR(core_id)
#define RDD_RUNNER_PROFILING_TRACE_BUFFER_ADDRESS_ARR  RDD_SHARED_DEBUG_BUFFER_ADDRESS_ARR
#define RDD_RUNNER_PROFILING_TRACE_BUFFER_SIZE         RDD_SHARED_DEBUG_BUFFER_SIZE
#endif

int rdp_drv_bkpt_init(void)
{
    int rc = BDMF_ERR_OK;
    uint16_t handlr_addr, pc_val;

#if (CHIP_VER < RDP_GEN_100)
    uint32_t quad_idx;

    for (quad_idx = 0; !rc && quad_idx <= RNR_QUAD_ID_LAST; quad_idx++)
    {
        rc = ag_drv_rnr_quad_general_config_bkpt_gen_cfg_get(quad_idx, &handlr_addr, &pc_val);

#if (CHIP_VER != RDP_GEN_62)
#ifndef PC_ADDRESS_INST_IND
        handlr_addr = image_0_debug_routine_handler >> 2;
#else
        handlr_addr = image_0_debug_routine_handler;
#endif
#else
#ifndef PC_ADDRESS_INST_IND
        handlr_addr = image_0_debug_routine_external >> 2;
#else
        handlr_addr = image_0_debug_routine_external;
#endif

#endif

        rc = rc ? rc : ag_drv_rnr_quad_general_config_bkpt_gen_cfg_set(quad_idx, handlr_addr, pc_val);
    }
    return rc;
#else /* RDP_GEN_100 CRDP */
    int rnr_cmn_idx;

    for (rnr_cmn_idx = 0; !rc && rnr_cmn_idx < RU_BLK_CNT(ALL_RNR_CMN); rnr_cmn_idx++)
    {
        rc = ag_drv_all_rnr_cmn_general_config_bkpt_gen_cfg_get(rnr_cmn_idx, &handlr_addr, &pc_val);

#ifndef PC_ADDRESS_INST_IND
        handlr_addr = image_0_debug_routine_external >> 2;
#else
        handlr_addr = image_0_debug_routine_external;
#endif
        rc = rc ? rc : ag_drv_all_rnr_cmn_general_config_bkpt_gen_cfg_set(rnr_cmn_idx, handlr_addr, pc_val);
    }

    return rc;
#endif
}

#ifdef USE_BDMF_SHELL

bdmfmon_handle_t drv_bkpt_dir;

#if defined(BCM6858) || defined(BCM6856) || defined(BCM_DSL_XRDP) || defined(BCM6846)
static void set_prediction_memory_to_all_one(void *__to, unsigned int __n)
{
    uint8_t *dst = (uint8_t *)__to;

    int i;
    for (i = 0; i < (__n / 2); i++, dst += 4)
        *(volatile unsigned int *)dst = 0xffff0000;
}
#endif

static int _rdp_drv_bkpt_rnr_en(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t core_idx = (uint32_t)parm[0].value.unumber;
    bdmf_boolean enable = (bdmf_boolean)parm[1].value.unumber;

#if defined(BCM6858) || defined(BCM6856) || defined(BCM_DSL_XRDP) || defined(BCM6846)
    uint32_t mem_pred_byte_num = drv_rnr_get_inst_word_size(core_idx) / 8;
    set_prediction_memory_to_all_one((void *)(DEVICE_ADDRESS(RU_BLK_ADDR(RNR_PRED, core_idx) + RU_REG_OFFSET(RNR_PRED, MEM_ENTRY))), mem_pred_byte_num);
#endif
    return ag_drv_rnr_regs_rnr_enable_set(core_idx, enable);
}

static int _rdp_drv_bkpt_rnr_for_breakpoint_en(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t core_idx = (uint32_t)parm[0].value.unumber;
    bdmf_boolean enable = (bdmf_boolean)parm[1].value.unumber;

#if defined(BCM6858) || defined(BCM6856) || defined(BCM_DSL_XRDP) || defined(BCM6846)
    uint32_t mem_pred_byte_num = drv_rnr_get_inst_word_size(core_idx) / 8;
    set_prediction_memory_to_all_one((void *)(DEVICE_ADDRESS(RU_BLK_ADDR(RNR_PRED, core_idx) + RU_REG_OFFSET(RNR_PRED, MEM_ENTRY))), mem_pred_byte_num);
#endif
    return ag_drv_rnr_regs_rnr_enable_set(core_idx, enable);
}

static int _rdp_drv_bkpt_step_mode_cfg(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[],
    uint16_t n_parms)
{
    bdmf_error_t rc;
    rnr_regs_cfg_bkpt_cfg bps_cfg = {};

    rc = ag_drv_rnr_regs_cfg_bkpt_cfg_get((uint32_t)parm[0].value.unumber, &bps_cfg);
    if (rc)
        return rc;
    bps_cfg.step_mode = (bdmf_boolean)parm[1].value.unumber;
    return ag_drv_rnr_regs_cfg_bkpt_cfg_set((uint32_t)parm[0].value.unumber, &bps_cfg);
}

#if CHIP_VER >= RDP_GEN_60

#if CHIP_VER >= RDP_GEN_62
#define RUNNER_DATA_BP_CFG_SET(quad_idx, rnr_idx, bp_idx, bp_en, bp_addr_start, bp_addr_stop, use_thread, thread_idx) \
    rnr_regs_cfg_data_bkpt_cfg data_bps_cfg = {}; \
    rc = ag_drv_rnr_regs_cfg_data_bkpt_cfg_get(rnr_idx, &data_bps_cfg); \
    if (rc) \
        return rc; \
    data_bps_cfg.bkpt_##bp_idx##_en = bp_en; \
    data_bps_cfg.bkpt_##bp_idx##_use_thread = use_thread; \
    rc = ag_drv_rnr_quad_general_config_data_bkpt_##bp_idx##_cfg_set(quad_idx, bp_addr_start, bp_addr_stop); \
    rc = rc ? rc : ag_drv_rnr_quad_general_config_data_bkpt_common_cfg_set(quad_idx, thread_idx, 0, 0, 0);\
    data_bps_cfg.reset_data_bkpt = 1; \
    rc = rc ? rc : ag_drv_rnr_regs_cfg_data_bkpt_cfg_set(rnr_idx, &data_bps_cfg); \
    data_bps_cfg.reset_data_bkpt = 0; \
    rc = rc ? rc : ag_drv_rnr_regs_cfg_data_bkpt_cfg_set(rnr_idx, &data_bps_cfg);
#else
#define RUNNER_DATA_BP_CFG_SET(quad_idx, rnr_idx, bp_idx, bp_en, bp_addr_start, bp_addr_stop, use_thread, thread_idx) \
    rnr_regs_cfg_data_bkpt_cfg data_bps_cfg = {}; \
    rc = ag_drv_rnr_regs_cfg_data_bkpt_cfg_get(rnr_idx, &data_bps_cfg); \
    if (rc) \
        return rc; \
    data_bps_cfg.bkpt_##bp_idx##_en = bp_en; \
    data_bps_cfg.bkpt_##bp_idx##_use_thread = use_thread; \
    rc = ag_drv_rnr_quad_general_config_data_bkpt_##bp_idx##_cfg_set(quad_idx, bp_addr_start, bp_addr_stop, thread_idx); \
    rc = rc ? rc : ag_drv_rnr_regs_cfg_data_bkpt_cfg_set(rnr_idx, &data_bps_cfg);
#endif

static int _rdp_drv_data_bkpt_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t rnr_idx, bp_idx, bp_en, bp_addr_start, bp_addr_stop, use_thread, thread_idx;
    int rc, quad_idx;

    rnr_idx = (uint32_t)parm[0].value.unumber;
    bp_idx = (uint32_t)parm[1].value.unumber;
    bp_en = (uint32_t)parm[2].value.unumber;
#if CHIP_VER < RDP_GEN_62
    bp_addr_start = (uint32_t)parm[3].value.unumber >> 3; // address in 8 byte resolution
    bp_addr_stop = (uint32_t)parm[4].value.unumber >> 3;
#else
    bp_addr_start = (uint32_t)parm[3].value.unumber; 
    bp_addr_stop = (uint32_t)parm[4].value.unumber;
#endif
    use_thread = (uint32_t)parm[5].value.unumber;
    thread_idx = (uint32_t)parm[6].value.unumber;

    quad_idx = rnr_idx / NUM_OF_CORES_IN_QUAD;

    switch (bp_idx)
    {
        case 0:
        {
            RUNNER_DATA_BP_CFG_SET(quad_idx, rnr_idx, 0, bp_en, bp_addr_start, bp_addr_stop, use_thread, thread_idx);
            break;
        }
        case 1:
        {
            RUNNER_DATA_BP_CFG_SET(quad_idx, rnr_idx, 1, bp_en, bp_addr_start, bp_addr_stop, use_thread, thread_idx);
            break;
        }
        case 2:
        {
            RUNNER_DATA_BP_CFG_SET(quad_idx, rnr_idx, 2, bp_en, bp_addr_start, bp_addr_stop, use_thread, thread_idx);
            break;
        }
        case 3:
        {
            RUNNER_DATA_BP_CFG_SET(quad_idx, rnr_idx, 3, bp_en, bp_addr_start, bp_addr_stop, use_thread, thread_idx);
            break;
        }
        default:
            return BDMF_ERR_PARM;
    }
    return rc;
}
#endif

#define RUNNER_BP_CFG_SET(quad_idx, rnr_idx, bp_idx, bp_en, bp_addr, use_thread, thread_idx) \
    rnr_regs_cfg_bkpt_cfg bps_cfg = {}; \
    rc = ag_drv_rnr_regs_cfg_bkpt_cfg_get(rnr_idx, &bps_cfg); \
    if (rc) \
        return rc; \
    bps_cfg.bkpt_##bp_idx##_en = bp_en; \
    bps_cfg.bkpt_##bp_idx##_use_thread = use_thread; \
    rc = ag_drv_rnr_quad_general_config_bkpt_##bp_idx##_cfg_set(quad_idx, bp_addr, thread_idx); \
    rc = rc ? rc : ag_drv_rnr_regs_cfg_bkpt_cfg_set(rnr_idx, &bps_cfg);


static int _rdp_drv_bkpt_set(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t rnr_idx, bp_idx, bp_en, bp_addr, use_thread, thread_idx;
	int rc, quad_idx;

    rnr_idx = (uint32_t)parm[0].value.unumber;
    bp_idx = (uint32_t)parm[1].value.unumber;
    bp_en = (uint32_t)parm[2].value.unumber;
    bp_addr = (uint32_t)parm[3].value.unumber;
    use_thread = (uint32_t)parm[4].value.unumber;
    thread_idx = (uint32_t)parm[5].value.unumber;

    quad_idx = rnr_idx / NUM_OF_CORES_IN_QUAD;

    switch (bp_idx)
    {
        case 0:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 0, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        case 1:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 1, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        case 2:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 2, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        case 3:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 3, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        case 4:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 4, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        case 5:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 5, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        case 6:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 6, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        case 7:
        {
            RUNNER_BP_CFG_SET(quad_idx, rnr_idx, 7, bp_en, bp_addr, use_thread, thread_idx);
            break;
        }
        default:
            return BDMF_ERR_PARM;
    }
    return rc;
}

static int _rdp_drv_bkpt_print_regs(bdmf_session_handle session, uint32_t rnr_idx)
{
    int rc;
    bdmf_boolean bp_active;
    uint16_t bp_addr;
    uint32_t reg_idx, reg_val, thrd_idx, bkpt_magic = 0;
    uint32_t *regs_buf; /* shares SHARED_DEBUG_BUFFER (formerly REGISTERS_BUFFER) */
    TASK_IDX_STRUCT *thrd_idx_buf;
    uint16_t debug_magic = 0;
    DEBUG_FW_TRACE_ENTRY_STRUCT *dbp_entry;

#if CHIP_VER >= RDP_GEN_62
    uint16_t data_bp_addr=0xffff;
    uint8_t bkpt_reason=0;
    rc = ag_drv_rnr_regs_cfg_bkpt_sts_get(rnr_idx, &bp_addr, &bp_active, &data_bp_addr, &bkpt_reason);
#elif CHIP_VER >= RDP_GEN_60
    rnr_regs_cfg_bkpt_sts bkpt_sts;

    rc = ag_drv_rnr_regs_cfg_bkpt_sts_get(rnr_idx, &bkpt_sts);
    bp_addr = bkpt_sts.bkpt_addr;
    bp_active = bkpt_sts.active;
#else
    rc = ag_drv_rnr_regs_cfg_bkpt_sts_get(rnr_idx, &bp_addr, &bp_active);
#endif
    if (rc)
        return rc;

    if (!bp_active)
    {
        bdmf_session_print(session, "Runner %d Breakpoint is not active\n", rnr_idx);
        /* Decided to return in case bp is not active */
        return rc;
    }
    bdmf_session_print(session, "Runner %d Breakpoint is active\n", rnr_idx);
    bdmf_session_print(session, "----------------\n");

#if CHIP_VER>=RDP_GEN_62
    if (bp_active)
        bdmf_session_print(session, "Breakpoint address:  0x0%-4x (0x%-4x)\n\n", bp_addr << 2, bp_addr);
#elif CHIP_VER>=RDP_GEN_60
    if ((bkpt_sts.reason_pc_addr) || (bkpt_sts.reason_step_mode)  || (bkpt_sts.reason_fit_fail))
#endif
        bdmf_session_print(session, "Breakpoint address:  0x0%-4x (0x%-4x)\n\n", bp_addr << 2, bp_addr);

#if CHIP_VER>=RDP_GEN_62
    if (data_bp_addr != 0xffff)
        bdmf_session_print(session, "Data Breakpoint address:  0x0%-4x \n\n", data_bp_addr);
#elif CHIP_VER>=RDP_GEN_60
    if (bkpt_sts.reason_data_addr)
        bdmf_session_print(session, "Data Breakpoint address:  0x0%-4x \n\n", (bkpt_sts.data_bkpt_addr) << 3);
#endif

    // read current thread idx
    thrd_idx_buf = RDD_TASK_IDX_PTR(rnr_idx);
    MREAD_32(&(thrd_idx_buf->entry),thrd_idx);
    thrd_idx = thrd_idx & (RUNNER_MAX_TASKS_NUM - 1);
    bdmf_session_print(session, "Current thread number: 0x%-8x\n\n", thrd_idx);

    // read thread context registers
    regs_buf = (uint32_t *)RDD_SHARED_DEBUG_BUFFER_PTR(rnr_idx);
    dbp_entry = (DEBUG_FW_TRACE_ENTRY_STRUCT *)regs_buf;
    MREAD_32((uint8_t *)&(regs_buf[32]), bkpt_magic);
    debug_magic = MGET_16((void *)&dbp_entry->word_16[1]);
    if (bkpt_magic != BKPT_MAGIC)
    {
        if (debug_magic == DEBUG_LOG_MAGIC)
        {
            bdmf_session_print(session, "Warning: Breakpoint registers signature missing on core %d "
                "- buffer was overwritten by FW debug print log\n", rnr_idx);
        }
        else
        {
            bdmf_session_print(session, "Warning: Breakpoint registers signature missing (0x%08x != 0x%08x) on core %d "
                "- buffer may be shared or overwritten by another feature (e.g. AQM/Tracer)\n",
                bkpt_magic, BKPT_MAGIC, rnr_idx);
        }
    }
    else if (debug_magic == DEBUG_LOG_MAGIC)
    {
        bdmf_session_print(session, "Warning: FW debug print log signature also detected on core %d "
            "- shared buffer conflict, registers may be corrupted\n", rnr_idx);
    }
    for (reg_idx = 0; reg_idx < 32; reg_idx++) /* 32 registers, was RDD_REGISTERS_BUFFER_SIZE */
    {
        MREAD_32((uint8_t *)&(regs_buf[reg_idx]), reg_val);
        bdmf_session_print(session, "register %2u = 0x%-8x\n", reg_idx, reg_val);
    }
    bdmf_session_print(session, "\n");

    return rc;
}

static int _rdp_drv_bkpt_sts(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    return _rdp_drv_bkpt_print_regs(session, (uint32_t)parm[0].value.unumber);
}

static int _rdp_drv_bkpt_cores_bp_sts(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t rnr_idx;
    int rc = BDMF_ERR_OK;

    for (rnr_idx = 0; rnr_idx <= RNR_LAST; rnr_idx++)
        rc = _rdp_drv_bkpt_print_regs(session, rnr_idx);

    return rc;
}

#define QUAD_BP_CONFIG_TRACE(quad_idx, bp_idx, addr, thread) \
    rc = ag_drv_rnr_quad_general_config_bkpt_##bp_idx##_cfg_get(quad_idx, &addr, &thread); \
    if (rc) \
        return rc; \
    bdmf_trace("bkpt[%d]: addr = 0x%x, thread = %d\n", bp_idx, addr << 2, thread); \


int rdp_drv_bkpt_cfg(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint8_t thread;
    uint16_t addr;
    uint32_t rnr_idx, quad_idx = (uint32_t)parm[0].value.unumber;

    static uint32_t quad_bkpt_cfg[] = {cli_rnr_quad_general_config_bkpt_gen_cfg};
    int rc = BDMF_ERR_OK;
    rnr_regs_cfg_bkpt_cfg cfg_bkpt_cfg;

    bdmf_session_print(session, "Runner Quad [%d] bkpt configrations:\n", quad_idx);
    QUAD_BP_CONFIG_TRACE(quad_idx, 0, addr, thread);
    QUAD_BP_CONFIG_TRACE(quad_idx, 1, addr, thread);
    QUAD_BP_CONFIG_TRACE(quad_idx, 2, addr, thread);
    QUAD_BP_CONFIG_TRACE(quad_idx, 3, addr, thread);
    QUAD_BP_CONFIG_TRACE(quad_idx, 4, addr, thread);
    QUAD_BP_CONFIG_TRACE(quad_idx, 5, addr, thread);
    QUAD_BP_CONFIG_TRACE(quad_idx, 6, addr, thread);
    QUAD_BP_CONFIG_TRACE(quad_idx, 7, addr, thread);

    HAL_CLI_IDX_PRINT_LIST(session, rnr_quad, quad_bkpt_cfg, quad_idx);
    for (rnr_idx = 0; !rc && rnr_idx < NUM_OF_CORES_IN_QUAD; rnr_idx++)
    {
        bdmf_session_print(session, "\n########################\ncore %d bkpt configurations:\n", rnr_idx + (quad_idx * 4));

        rc = ag_drv_rnr_regs_cfg_bkpt_cfg_get( rnr_idx + (quad_idx * 4), &cfg_bkpt_cfg);
        if (rc)
            return rc;
        bdmf_trace("bkpt_0_en = %d\n", cfg_bkpt_cfg.bkpt_0_en);
        bdmf_trace("bkpt_0_use_thread = %d\n", cfg_bkpt_cfg.bkpt_0_use_thread);
        bdmf_trace("bkpt_1_en = %d\n", cfg_bkpt_cfg.bkpt_1_en);
        bdmf_trace("bkpt_1_use_thread = %d\n", cfg_bkpt_cfg.bkpt_1_use_thread);
        bdmf_trace("bkpt_2_en = %d\n", cfg_bkpt_cfg.bkpt_2_en);
        bdmf_trace("bkpt_2_use_thread = %d\n", cfg_bkpt_cfg.bkpt_2_use_thread);
        bdmf_trace("bkpt_3_en = %d\n", cfg_bkpt_cfg.bkpt_3_en);
        bdmf_trace("bkpt_3_use_thread = %d\n", cfg_bkpt_cfg.bkpt_3_use_thread);
        bdmf_trace("bkpt_4_en = %d\n", cfg_bkpt_cfg.bkpt_4_en);
        bdmf_trace("bkpt_4_use_thread = %d\n", cfg_bkpt_cfg.bkpt_4_use_thread);
        bdmf_trace("bkpt_5_en = %d\n", cfg_bkpt_cfg.bkpt_5_en);
        bdmf_trace("bkpt_5_use_thread = %d\n", cfg_bkpt_cfg.bkpt_5_use_thread);
        bdmf_trace("bkpt_6_en = %d\n", cfg_bkpt_cfg.bkpt_6_en);
        bdmf_trace("bkpt_6_use_thread = %d\n", cfg_bkpt_cfg.bkpt_6_use_thread);
        bdmf_trace("bkpt_7_en = %d\n", cfg_bkpt_cfg.bkpt_7_en);
        bdmf_trace("bkpt_7_use_thread = %d\n", cfg_bkpt_cfg.bkpt_7_use_thread);

        bdmf_trace("\nstep_mode = %d\n", cfg_bkpt_cfg.step_mode);
        bdmf_trace("new_flags_val = %d\n", cfg_bkpt_cfg.new_flags_val);
    }

    return rc;
}

int rdp_drv_bkpt_cli_init(bdmfmon_handle_t driver_dir)
{
    drv_bkpt_dir = bdmfmon_dir_add(driver_dir, "bkpt", "breakpoints", NULL);

    BDMFMON_MAKE_CMD(drv_bkpt_dir, "re", "enable or disable runner", _rdp_drv_bkpt_rnr_en,
        BDMFMON_MAKE_PARM_RANGE("core", "core index", BDMFMON_PARM_NUMBER, 0, 0, RNR_LAST),
        BDMFMON_MAKE_PARM_RANGE("enable", "enable=1, disable=0", BDMFMON_PARM_NUMBER, 0, 0, 1));

    BDMFMON_MAKE_CMD(drv_bkpt_dir, "reb", "enable or disable runner for breakpoint", _rdp_drv_bkpt_rnr_for_breakpoint_en,
        BDMFMON_MAKE_PARM_RANGE("core", "core index", BDMFMON_PARM_NUMBER, 0, 0, RNR_LAST),
        BDMFMON_MAKE_PARM_RANGE("enable", "enable=1, disable=0", BDMFMON_PARM_NUMBER, 0, 0, 1));

    BDMFMON_MAKE_CMD(drv_bkpt_dir, "bc",      "enable disable breakpoint step mode", _rdp_drv_bkpt_step_mode_cfg,
        BDMFMON_MAKE_PARM_RANGE("core", "core index", BDMFMON_PARM_NUMBER, 0, 0, RNR_LAST),
        BDMFMON_MAKE_PARM_RANGE("step_mode", "enable=1, disable=0", BDMFMON_PARM_NUMBER, 0, 0, 1));

    BDMFMON_MAKE_CMD(drv_bkpt_dir, "bs",      "set breakpoint", _rdp_drv_bkpt_set,
        BDMFMON_MAKE_PARM_RANGE("core", "core index", BDMFMON_PARM_NUMBER, 0, 0, RNR_LAST),
        BDMFMON_MAKE_PARM_RANGE("index", "Breakpoint index", BDMFMON_PARM_NUMBER, 0, 0, (CORE_BREAK_POINT_NUM - 1)),
        BDMFMON_MAKE_PARM_RANGE("enable", "enable=1, disable=0 breakpoint", BDMFMON_PARM_NUMBER, 0, 0, 1),
        BDMFMON_MAKE_PARM_RANGE("breakpoint_address", "Address (16 bit)", BDMFMON_PARM_HEX, 0, 0, 0x1fff),
        BDMFMON_MAKE_PARM_RANGE("use_thread", "enable=1, disable=0", BDMFMON_PARM_NUMBER, 0, 0, 1),
        BDMFMON_MAKE_PARM_RANGE("thread", "Thread number", BDMFMON_PARM_NUMBER, 0, 0, (RUNNER_MAX_TASKS_NUM - 1)));

#if CHIP_VER >= RDP_GEN_60
    BDMFMON_MAKE_CMD(drv_bkpt_dir, "data_bs",  "set data breakpoint", _rdp_drv_data_bkpt_set,
        BDMFMON_MAKE_PARM_RANGE("core", "core index", BDMFMON_PARM_NUMBER, 0, 0, RNR_LAST),
        BDMFMON_MAKE_PARM_RANGE("index", "Breakpoint index", BDMFMON_PARM_NUMBER, 0, 0, (DATA_BREAK_POINT_NUM - 1)),
        BDMFMON_MAKE_PARM_RANGE("enable", "enable=1, disable=0 breakpoint", BDMFMON_PARM_NUMBER, 0, 0, 1),
        BDMFMON_MAKE_PARM_RANGE("data_address_start", "Address (16 bit)", BDMFMON_PARM_HEX, 0, 0, 0x3fff),
        BDMFMON_MAKE_PARM_RANGE("data_address_stop", "Address (16 bit)", BDMFMON_PARM_HEX, 0, 0, 0x3fff),
        BDMFMON_MAKE_PARM_RANGE("use_thread", "enable=1, disable=0", BDMFMON_PARM_NUMBER, 0, 0, 1),
        BDMFMON_MAKE_PARM_RANGE("thread", "Thread number", BDMFMON_PARM_NUMBER, 0, 0, (RUNNER_MAX_TASKS_NUM - 1)));
#endif

    BDMFMON_MAKE_CMD(drv_bkpt_dir, "pbs",     "print breakpoint status", _rdp_drv_bkpt_sts,
        BDMFMON_MAKE_PARM_RANGE("core", "core index", BDMFMON_PARM_NUMBER, 0, 0, RNR_LAST));

    BDMFMON_MAKE_CMD(drv_bkpt_dir, "pbm", "print breakpoints mapping & configurations", rdp_drv_bkpt_cfg,
        BDMFMON_MAKE_PARM_RANGE("quad", "quad index", BDMFMON_PARM_NUMBER, 0, 0, RNR_QUAD_ID_LAST));

    BDMFMON_MAKE_CMD_NOPARM(drv_bkpt_dir, "pcs", "print breakpoints status in all cores", _rdp_drv_bkpt_cores_bp_sts);

    return 0;
}

#endif
