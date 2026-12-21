/*
    <:copyright-BRCM:2025:DUAL/GPL:standard
    
       Copyright (c) 2025 Broadcom 
       All Rights Reserved
    
    Unless you and Broadcom execute a separate written software license
    agreement governing use of this software, this software is licensed
    to you under the terms of the GNU General Public License version 2
    (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
    with the following added to such license:
    
       As a special exception, the copyright holders of this software give
       you permission to link this software with independent modules, and
       to copy and distribute the resulting executable under terms of your
       choice, provided that you also meet, for each linked independent
       module, the terms and conditions of the license of that module.
       An independent module is a module which is not derived from this
       software.  The special exception does not apply to any modifications
       of the software.
    
    Not withstanding the above, under no circumstances may you combine
    this software in any way with any other Broadcom software provided
    under a license other than the GPL, without Broadcom's express prior
    written consent.
    
    :>
*/
#ifndef RDP_DRV_TCAM_OLT_CPE_COMPAT__H
#define RDP_DRV_TCAM_OLT_CPE_COMPAT__H

#include <rdp_drv_olt_cpe_compat.h>

BCM_LOG_ID_DECLARE(extern, tcam_log_id);
BCM_LOG_LEVEL_DECLARE(extern, tcam_log_level);

#ifdef BCM_SUBSYSTEM_SWITCH

#ifdef BCM6866_A0
#define RDP_TCAM_VERSION 1
#else
#define RDP_TCAM_VERSION 2
#endif
#define RDP_TCAM_ENTRY_SIZE_WORDS 4

#include <bcm68660_tcam.h>
#include <ru_bcm68660_tcam.h>

/* OLT */

#define TCAM_LOG(_level, _fmt, _args...)                        BCM_LOG(_level, tcam_log_id, _fmt, ## _args)

/* Context size in 32-bit words */
#if defined(QEMU_BUILD) && !defined(QEMU_FULL_CHIP_BUILD)
#define RDP_TCAM__NUM_OF                    1
#else
#define RDP_TCAM__NUM_OF                    2
#endif
#define RDP_TCAM_CONTEXT_SIZE_WORDS         2
#define RDP_TCAM_MAX_PRIORITIES             4096 /* Max number of TCAM priorities. */
#define RDP_TCAM_API_HAS_TCAM_PARAMETER

/* TCAM HAL */
#if RDP_TCAM_VERSION == 1

/* LotusA0 */
#define RDP_TCAM_MAX_KEY_SIZE               256

#define hal_tcam_key_in_set(_tcam_id, _word_idx, _value)        bcmolt_drv_tcam_key_in_set(_tcam_id, _word_idx, _value)
#define hal_tcam_key_in_get(_tcam_id, _word_idx, _value)        bcmolt_drv_tcam_key_in_get(_tcam_id, _word_idx, _value)
#define hal_tcam_result_get(_tcam_id, _valid, _rule_index)      bcmolt_drv_tcam_result_get(_tcam_id, _valid, _rule_index)
#define hal_tcam_context_set(_tcam_id, _addr, _val)             bcmolt_drv_tcam_context_set(_tcam_id, _addr, _val)
#define hal_tcam_counters_get(_tcam_id, _srch_256, _hit_256, _srch_512, _hit_512) bcmolt_drv_tcam_counters_get(_tcam_id, _srch_256, _hit_256, _srch_512, _hit_512)

#define hal_tcam_op_set(_tcam_id, _cmd)                         bcmolt_drv_tcam_op_set(_tcam_id, _cmd)
#define hal_tcam_op_get(_tcam_id, _cmd)                         bcmolt_drv_tcam_op_get(_tcam_id, _cmd)
#define hal_tcam_op_done_get(_tcam_id, _done)                   bcmolt_drv_tcam_op_done_get(_tcam_id, _done)
#define hal_tcam_key_addr_set(_tcam_id, _is_key1, _addr)        bcmolt_drv_tcam_indirect_addr_set(_tcam_id, _is_key1, _addr)
#define hal_tcam_key_addr_get(_tcam_id, _is_key1, _addr)        bcmolt_drv_tcam_indirect_addr_get(_tcam_id, _is_key1, _addr)
#define hal_tcam_valid_in_set(_tcam_id, _valid)                 bcmolt_drv_tcam_valid_in_set(_tcam_id, _valid)
#define hal_tcam_valid_out_set(_tcam_id, _valid)                bcmolt_drv_tcam_valid_out_set(_tcam_id, _valid)
#define hal_tcam_tcam_debug_bus_select_set(_tcam_id, _bus)      bcmolt_drv_tcam_tcam_debug_bus_select_set(_tcam_id, _bus)
#define TCAM_INDIRECT_OP_DONE                                   INDIRECT_OP_DONE

#else

/* LotusB0 or later */

#define RDP_TCAM_MAX_KEY_SIZE               384
#define RDP_TCAM_KEY_MEM_SEGS               16
#define RDP_TCAM_CTX_MEM_SEGS               16
#define RDP_TCAM_SEARCHES                   8
#define RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG     512
#define TCAM_INDIRECT_OP_DONE               TCAM_MEM_INDIRECT_OP_DONE

#define HAL_TCAM_FUNC0(_f)                  RDP_DRV_CONCAT2(bcmolt_drv_tcam_, _f)
#define HAL_TCAM_FUNC1(_f, _n1)             RDP_DRV_CONCAT3(bcmolt_drv_tcam_, _f, _n1)
#define HAL_TCAM_FUNC2(_f, _n1, _n2)        RDP_DRV_CONCAT4(bcmolt_drv_tcam_, _f, _n1, _n2)

#endif

#else /* of #ifdef BCM_SUBSYSTEM_SWITCH */

#define TCAM_LOG(_level, _fmt, _args...) if (tcam_log_level >= DEV_LOG_LEVEL_ ## _level) BCM_LOG(_level, tcam_log_id, _fmt, ## _args)

#include "xrdp_drv_tcam_ag.h"

#define RDP_TCAM__NUM_OF                1
#define RDP_TCAM_CONTEXT_SIZE_WORDS     2
#define RDP_TCAM_MAX_KEY_SIZE           256
#define RDP_TCAM_TABLE_SIZE_128         RDP_TCAM_TABLE_SIZE
#define RDP_TCAM_KEY_MEM_SEGS           4
#define RDP_TCAM_CTX_MEM_SEGS           4
#define RDP_TCAM_SEARCHES               4
#define RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG 512
#define RDP_TCAM_MAX_PRIORITIES         128 /* Max number of TCAM priorities. */
#define TCAM_INDIRECT_OP_DONE           TCAM_MEM_INDIRECT_OP_DONE

#define HAL_TCAM_FUNC0(_f)             RDP_DRV_CONCAT2(ag_drv_tcam_, _f)
#define HAL_TCAM_FUNC1(_f, _n1)        RDP_DRV_CONCAT3(ag_drv_tcam_, _f, _n1)
#define HAL_TCAM_FUNC2(_f, _n1, _n2)   RDP_DRV_CONCAT4(ag_drv_tcam_, _f, _n1, _n2)

#define rdp_tcam_key_area_t rdp_tcam_key
#define rdp_tcam_context_t rdp_tcam_context

#endif /* else of #ifdef BCM_SUBSYSTEM_SWITCH */

#if RDP_TCAM_VERSION > 1

#define hal_tcam_op_set(_tcam_id, _cmd)                             HAL_TCAM_FUNC0(tcam_mem_indirect_op_set)(tcam_id, _cmd)
#define hal_tcam_op_get(_tcam_id, _cmd)                             HAL_TCAM_FUNC0(tcam_mem_indirect_op_get)(tcam_id, _cmd)
#define hal_tcam_op_done_get(_tcam_id, _done)                       HAL_TCAM_FUNC0(tcam_mem_indirect_op_done_get)(tcam_id, _done)
#define hal_tcam_key_in_set(_tcam_id, _word_idx, _value)            HAL_TCAM_FUNC0(tcam_mem_indirect_data_in_set)(_tcam_id, _word_idx, _value)
#define hal_tcam_context_set(_tcam_id, _word_idx, _value)           HAL_TCAM_FUNC0(tcam_mem_indirect_data_in_set)(_tcam_id, _word_idx, _value)
#define hal_tcam_counters_searches_get(_tcam_id, _prof, _srch)      HAL_TCAM_FUNC0(counters_searches_get)(_tcam_id, _prof, _srch)
#define hal_tcam_counters_hits_get(_tcam_id, _prof, _hits)          HAL_TCAM_FUNC0(counters_hits_get)(_tcam_id, _prof, _hits)
#define hal_tcam_mem_indirect_addr_set(_tcam_id, _addr, _mem)       HAL_TCAM_FUNC0(tcam_mem_indirect_addr_set)(_tcam_id, _addr, _mem)
#define hal_tcam_mem_indirect_addr_get(_tcam_id, _addr, _mem)       HAL_TCAM_FUNC0(tcam_mem_indirect_addr_get)(_tcam_id, _addr, _mem)
#define hal_tcam_mem_indirect_valid_in_set(_tcam_id, _valid)        HAL_TCAM_FUNC0(tcam_mem_indirect_valid_in_set)(_tcam_id, _valid);
#define hal_tcam_valid_out_set(_tcam_id, _valid)                    HAL_TCAM_FUNC0(valid_out_set)(tcam_id, _valid)
#define hal_tcam_profiles_cntxin_sp_id_0_get(_tcam_id, _prof, _r)   HAL_TCAM_FUNC0(profiles_cntxin_sp_id_0_get)(_tcam_id, _prof, _r)
#define hal_tcam_profiles_cntxin_sp_id_1_get(_tcam_id, _prof, _r)   HAL_TCAM_FUNC0(profiles_cntxin_sp_id_1_get)(_tcam_id, _prof, _r)
#define hal_tcam_profiles_cntxin_sp_id_0_set(_tcam_id, _prof, _r)   HAL_TCAM_FUNC0(profiles_cntxin_sp_id_0_set)(_tcam_id, _prof, _r)
#define hal_tcam_profiles_cntxin_sp_id_1_set(_tcam_id, _prof, _r)   HAL_TCAM_FUNC0(profiles_cntxin_sp_id_1_set)(_tcam_id, _prof, _r)
#define hal_tcam_profiles_tcam_concat_get(_tcam_id, _prof, _r)      HAL_TCAM_FUNC0(profiles_tcam_concat_get)(_tcam_id, _prof, _r)
#define hal_tcam_profiles_tcam_concat_set(_tcam_id, _prof, _r)      HAL_TCAM_FUNC0(profiles_tcam_concat_set)(_tcam_id, _prof, _r)
#define hal_tcam_profiles_cntxin_mask_get(_tcam_id, _prof, _r, _v)  HAL_TCAM_FUNC0(profiles_cntxin_mask_get)(_tcam_id, _prof, _r, _v)
#define hal_tcam_profiles_cntxin_mask_set(_tcam_id, _prof, _r, _v)  HAL_TCAM_FUNC0(profiles_cntxin_mask_set)(_tcam_id, _prof, _r, _v)
#define hal_tcam_profiles_rslt_builder_get(_tcam_id, _prof, _r, _v) HAL_TCAM_FUNC0(profiles_rslt_builder_get)(_tcam_id, _prof, _r, _v)
#define hal_tcam_profiles_rslt_builder_set(_tcam_id, _prof, _r, _v) HAL_TCAM_FUNC0(profiles_rslt_builder_set)(_tcam_id, _prof, _r, _v)
#define hal_tcam_profiles_key_builder_offsets_get(_tcam_id, _prof, _r, _v) HAL_TCAM_FUNC0(profiles_key_builder_offsets_get)(_tcam_id, _prof, _r, _v)
#define hal_tcam_profiles_key_builder_offsets_set(_tcam_id, _prof, _r, _v) HAL_TCAM_FUNC0(profiles_key_builder_offsets_set)(_tcam_id, _prof, _r, _v)
#define hal_tcam_cfg_blksel_set(_tcam_id, _r, _v)                   HAL_TCAM_FUNC0(cfg_blksel_set)(_tcam_id, _r, _v)
#define hal_tcam_cfg_dinm_set(_tcam_id, _r, _v)                     HAL_TCAM_FUNC0(cfg_dinm_set)(_tcam_id, _r, _v)
#define hal_tcam_profiles_sp_mask_get(_inst, _tcam_id, _r, _v)      HAL_TCAM_FUNC2(profiles_sp_mask_, _inst, _get)(_tcam_id, _r, _v)
#define hal_tcam_profiles_sp_mask_set(_inst, _tcam_id, _r, _v)      HAL_TCAM_FUNC2(profiles_sp_mask_, _inst, _set)(_tcam_id, _r, _v)
#define hal_tcam_profiles_rslt_mux_get(_inst, _tcam_id, _r, _v)     HAL_TCAM_FUNC2(profiles_rslt_mux_, _inst, _get)(_tcam_id, _r, _v)
#define hal_tcam_profiles_rslt_mux_set(_inst, _tcam_id, _r, _v)     HAL_TCAM_FUNC2(profiles_rslt_mux_, _inst, _set)(_tcam_id, _r, _v)

static inline bcmos_errno hal_tcam_counters_get(uint8_t tcam_id, uint8_t profile, uint32_t *searches, uint32_t *hits)
{
    bcmos_errno err;
    err = hal_tcam_counters_searches_get(tcam_id, profile, searches);
    err = err ? err : hal_tcam_counters_hits_get(tcam_id, profile, hits);
    return err;
}

static inline bcmos_errno hal_tcam_key_addr_set(uint8_t tcam_id, bcmos_bool is_key1, uint32_t addr)
{
    uint8_t mem_id = addr / RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG;
    bcmos_errno rc;
    addr = ((addr % RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG) << 1) | (int)is_key1;
    rc = hal_tcam_mem_indirect_addr_set(tcam_id, addr, mem_id);
    TCAM_LOG(DEBUG, "hal_tcam_mem_indirect_addr_set(%u, %u, %u)->'%s'\n",
        tcam_id, addr, mem_id, bcmos_strerror(rc));
    return rc;
}

static inline bcmos_errno hal_tcam_key_addr_get(uint8_t tcam_id, bcmos_bool *p_is_key1, uint32_t *p_addr)
{
    uint16_t addr = 0;
    uint8_t mem_id = 0;
    bcmos_errno rc;
    rc = hal_tcam_mem_indirect_addr_get(tcam_id, &addr, &mem_id);
    *p_is_key1 = (addr & 0x1);
    *p_addr = mem_id * RDP_TCAM_KEY_ENTRIES_IN_MEM_SEG + addr;
    return rc;
}

static inline bcmos_errno hal_tcam_valid_in_set(uint8_t tcam_id, uint8_t valid)
{
    bcmos_errno rc;
    rc = hal_tcam_mem_indirect_valid_in_set(tcam_id, valid);
    TCAM_LOG(DEBUG, "hal_tcam_mem_indirect_valid_in_set(%u, %u)->'%s'\n",
        tcam_id, valid, bcmos_strerror(rc));
    return rc;
}

#endif /* #if RDP_TCAM_VERSION > 1 */

#endif
