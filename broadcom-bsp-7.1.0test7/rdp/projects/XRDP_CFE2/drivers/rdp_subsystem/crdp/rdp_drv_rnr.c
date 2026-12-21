/*
    <:copyright-BRCM:2015:DUAL/GPL:standard

       Copyright (c) 2015 Broadcom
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

#include "rdp_subsystem_common.h"
#include "rdp_drv_rnr.h"
#include "rdp_common.h"
#include "XRDP_AG.h"
#include "fw_binary_auto.h"
#include "rdd_runner_proj_defs.h"
#include "rdd_map_auto.h"
#include "data_path_init.h"
#include "rdp_platform.h"

#include "rdp_drv_bkpt.h"

#ifdef __UBOOT__
#include <linux/delay.h>  /* For udelay */
#ifdef CONFIG_GPL_RDP_GEN
#include "access_logging.h"  /* For ACCESS_LOG */
#endif
/* Stub for GET_ADDR_HIGH_LOW macro for U-Boot */
#define GET_ADDR_HIGH_LOW(msb_addr, lsb_addr, phys_ring_address) \
    do { \
        lsb_addr = (uint32_t)(phys_ring_address); \
        msb_addr = (uint32_t)((phys_ring_address) >> 32); \
    } while(0)
#endif

#include "rdd_data_structures_auto.h"
#if !defined(RDP_SIM)
#include "bcm_ubus4.h"
#endif
#include "rdd_defs.h"
#include "xrdp_autogens.h"
#if !defined(__UBOOT__)  /* rdp_drv_parser.h needs cpe_compat files, not needed for U-Boot */
#include "rdp_drv_parser.h"
#endif
#ifdef RDP_SIM
#include "sim_support.h"
#endif

#if !defined(__UBOOT__)  /* Not used in U-Boot */
static void drv_rnr_profiling_core_init(uint8_t core_id);
static int drv_rnr_config_set_get_autogate(bdmf_boolean new_auto_gate, bdmf_boolean *old_auto_gate);
#endif

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);
extern uint8_t valid_rnr_core[NUM_OF_TM_RUNNERS + NUM_OF_PROCESSING_RUNNERS];

extern int runner_core_size[NUM_OF_TM_RUNNERS + NUM_OF_PROCESSING_RUNNERS];

#define RNR_NOP_OPCODE  0xFC000000

static int _num_of_cores = NUM_OF_RUNNER_CORES;

/* keep power save status when run profile */
bdmf_boolean g_old_auto_gate ;

uintptr_t rdp_runner_core_addr[NUM_OF_TM_RUNNERS + NUM_OF_PROCESSING_RUNNERS];

#if !defined(__UBOOT__)  /* Not used in U-Boot */
static void memcpyl_prediction(void *__to, void *__from, unsigned int __n)
{
   uint8_t *src = (uint8_t *)__from;
    uint8_t *dst = (uint8_t *)__to;

    int i;
    for (i = 0; i < (__n / 2); i++, src += 2, dst += 4)
    {
        MWRITE_32(dst, (unsigned int)(*(volatile unsigned short *)src));
    }
}
#endif

void rdp_rnr_write_context(void *__to, void *__from, unsigned int __n)
{
    uint8_t *src = (uint8_t *)__from;
    uint8_t *dst = (uint8_t *)__to;
    int i, n = __n / 4;

    for (i = 0; i < n; i++, src += 4, dst += 4)
    {
#if  !defined (RDP_SIM)
        if (*(volatile unsigned int *)src != 0)
#endif
            MWRITE_32(dst, *(volatile unsigned int *)src);
    }
}

int drv_rnr_get_inst_word_size(int core)
{
    return (RU_REG_RAM_CNT(ALL_RNR_MEM, MEM_ENTRY) + 1);
}

extern bdmf_phys_addr_t ddr_token_info_phy_addr;

int drv_rnr_dma_cfg(void)
{
    uint8_t rnr_idx, rnr_cmn_index = 0;
    rnr_dma_regs_cfg_t rnr_dma_cfg = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    bdmf_phys_addr_t psram_dma_base_phys_addr;

    /* Global FPM configuration, part of RNR DMA configuration should be invoked after fpm_init */

    /* RNR DMA configuration */
    rnr_dma_cfg.ddr.dma_static_offset = 0;
    psram_dma_base_phys_addr = RU_BLK_ADDR(PSRAM_MEM, 1) + RU_REG_OFFSET(PSRAM_MEM, IPSRAM_MEMORY_DATA);
    rnr_dma_cfg.psram.dma_base = psram_dma_base_phys_addr >> 20;
    rnr_dma_cfg.psram.dma_buf_size = DMA_BUFSIZE_128;
    rnr_dma_cfg.psram.dma_static_offset = 0;

    for (rnr_idx = 0; rnr_idx < _num_of_cores; rnr_idx++)
    {
        rc = ag_drv_all_rnr_regs_cfg_ddr_cfg_set(rnr_idx, rnr_dma_cfg.ddr.dma_base, rnr_dma_cfg.ddr.dma_buf_size, 0, rnr_dma_cfg.ddr.dma_static_offset);
        rc = rc ? rc : ag_drv_all_rnr_regs_cfg_psram_cfg_set(rnr_idx, rnr_dma_cfg.psram.dma_buf_size, 0, rnr_dma_cfg.psram.dma_static_offset);
    }

    /* Only configure RNR_CMN for core 0 since U-Boot only uses 1 core */
    /* BCM6885 Runner DMA PSRAM bases - hardcoded for CFE2/U-Boot */
    /* Calculated: RU_BLK_ADDR(PSRAM_MEM, 3/4/5) = BCM6885_RNR_DMA_PSRAM_BASE_0/1/2 */
    ag_drv_all_rnr_cmn_general_config_dma_psram_base_0_set(rnr_cmn_index, BCM6885_RNR_DMA_PSRAM_BASE_0 >> 20);
    ag_drv_all_rnr_cmn_general_config_dma_psram_base_1_set(rnr_cmn_index, BCM6885_RNR_DMA_PSRAM_BASE_1 >> 20);
    ag_drv_all_rnr_cmn_general_config_dma_psram_base_2_set(rnr_cmn_index, BCM6885_RNR_DMA_PSRAM_BASE_2 >> 20);

    return rc;
}

void drv_rnr_cores_addr_init(const ru_block_rec *RNR_BLOCK, uint32_t ru_get_offset_rnr_mem)
{
    uint32_t rnr_idx;

    for (rnr_idx = 0; rnr_idx < _num_of_cores; rnr_idx++)
    {
        rdp_runner_core_addr[rnr_idx] = RU_BLK_P_ADDR(RNR_BLOCK, rnr_idx) + ru_get_offset_rnr_mem;
        ACCESS_LOG(ACCESS_LOG_OP_SET_CORE_ADDR, rdp_runner_core_addr[rnr_idx], rnr_idx, 0);
    }
}

void drv_rnr_mem_init(void)
{
    uint8_t rnr_idx;
    uint32_t mem_byte_num, mem_cntxt_byte_num;
    mem_byte_num = 2 * (RU_REG_RAM_CNT(ALL_RNR_MEM, MEM_ENTRY) + 1) * sizeof(uint32_t);
    mem_cntxt_byte_num = (RU_REG_RAM_CNT(ALL_RNR_CNTXT, MEM_ENTRY) + 1) * sizeof(uint32_t);
    for (rnr_idx = 0; rnr_idx < _num_of_cores; rnr_idx++)
    {
        /* reset SRAM memory */
        MEMSET((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(ALL_RNR_MEM, rnr_idx) + RU_REG_OFFSET(ALL_RNR_MEM, MEM_ENTRY)), 0, mem_byte_num);
        /* reset SRAM context memory */
        MEMSET((uint32_t *)DEVICE_ADDRESS(RU_BLK_ADDR(ALL_RNR_CNTXT, rnr_idx) + RU_REG_OFFSET(ALL_RNR_CNTXT, MEM_ENTRY)), 0, mem_cntxt_byte_num);
    }
}

void drv_rnr_load_instructions(uint8_t rnr_idx, uint32_t first_instuct_idx, uint32_t num_of_instructs,
    uint32_t *instructs_arr)
{
    uint32_t inst;
    uintptr_t dest_addr;

#if defined(PHYS_ADDR_64BIT) && !defined(CONFIG_GPL_RDP_GEN)
    dest_addr = (uintptr_t)DEVICE_ADDRESS(RU_BLK_ADDR(RNR_INST, rnr_idx));
    for (inst = 0; inst < num_of_instructs; inst += 2)
    {
        uint64_t instruct = *(uint64_t*)&instructs_arr[inst];
        MWRITE_I_64(dest_addr, ((first_instuct_idx + inst) >> 1), instruct);
    }
#else /* !(defined(PHYS_ADDR_64BIT) && !defined(CONFIG_GPL_RDP_GEN)) */
    dest_addr = (uintptr_t)DEVICE_ADDRESS(RU_BLK_ADDR(RNR_INST, rnr_idx));

    if (first_instuct_idx == 0)
    {
        /* Pre-init instruction memory with NOPs */
        MEMSET_32(dest_addr, RNR_NOP_OPCODE, num_of_instructs);
    }

    for (inst = 0; inst < num_of_instructs; inst ++)
    {
        MWRITE_I_32(dest_addr, (first_instuct_idx + inst), instructs_arr[inst]);
    }
#endif
}


void drv_rnr_load_microcode()
{
    uint8_t rnr_idx;
    uint32_t inst_word_size;
#if !defined(__UBOOT__)
    uint32_t cores_done_mask = 0;
    uint8_t  rnr_cmn_idx = 0;
#endif

    for (rnr_idx = 0; rnr_idx < 1; rnr_idx++)
    {
        inst_word_size = drv_rnr_get_inst_word_size(rnr_idx);
        drv_rnr_load_instructions(rnr_idx, 0, inst_word_size, fw_inst_binaries[rnr_idx]);
    }
}

bdmf_error_t drv_rnr_sram_init(void)
{
    uint8_t rnr_idx;
    bdmf_error_t rc = BDMF_ERR_OK;
    all_rnr_regs_cfg_gen_cfg rcg_cfg_gen_cfg = {};
    uint32_t ru_get_offset_rnr_mem = RU_REG_OFFSET(ALL_RNR_MEM, MEM_ENTRY);
    int poll_count = 0;

    drv_rnr_cores_addr_init(&ALL_RNR_MEM_BLOCK, ru_get_offset_rnr_mem);

    for (rnr_idx = 0; rnr_idx < 1; rnr_idx++)
    {
        rc = rc ? rc : ag_drv_all_rnr_regs_cfg_gen_cfg_get(rnr_idx, &rcg_cfg_gen_cfg);
        rcg_cfg_gen_cfg.zero_data_mem = 1;
        rcg_cfg_gen_cfg.zero_context_mem = 1;
        rc = rc ? rc : ag_drv_all_rnr_regs_cfg_gen_cfg_set(rnr_idx, &rcg_cfg_gen_cfg);
        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: regs_cfg_gen_cfg_get failed. rnr_idx: %d\n", rnr_idx);
    }
    /* wait for core memory to be zero'd */
    for (rnr_idx = 0; rnr_idx < 1; rnr_idx++)
    {
        poll_count = 0;

        do
        {
            rc = rc ? rc: ag_drv_all_rnr_regs_cfg_gen_cfg_get(rnr_idx, &rcg_cfg_gen_cfg);
            poll_count++;
            if (poll_count > 10000) {
                return BDMF_ERR_INTERNAL;
            }
#if defined(__UBOOT__)
#ifdef CONFIG_GPL_RDP_GEN
            ACCESS_LOG(ACCESS_LOG_OP_SLEEP, 0, 1*BCM_HW_POLL_INTERVAL_US, 0);
#endif
            udelay(1*BCM_HW_POLL_INTERVAL_US);
#else
            bdmf_usleep(1*BCM_HW_POLL_INTERVAL_US);
#endif
        }
        while (!rcg_cfg_gen_cfg.zero_data_mem_done || !rcg_cfg_gen_cfg.zero_context_mem_done || rc != BDMF_ERR_OK);

        BDMF_TRACE_RET_IF_COND(rc , rc, "ERR: regs_cfg_gen_cfg_get failed. rnr_idx: %d\n", rnr_idx);
    }
    return BDMF_ERR_OK;
}
