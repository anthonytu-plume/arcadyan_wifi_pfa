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

/*****************************************************************************/
/*                                                                           */
/* Include files                                                             */
/*                                                                           */
/*****************************************************************************/

#include "rdp_subsystem_common.h"
#include "rdp_common.h"
#include "rdp_drv_dqm.h"
#include "xrdp_drv_drivers_common_ag.h"
#if CHIP_VER >= RDP_GEN_61
#include "xrdp_drv_qm_ag.h"
#include "data_path_init.h"
#include "rdp_drv_fpm.h"
#include "rdp_drv_xpm.h"
#endif
#if CHIP_VER >= RDP_GEN_62
#include "xrdp_drv_dqm_fpmini_ag.h"
#endif
#include "data_path_init.h"
#include "ru.h"

/******************************************************************************/
/*                                                                            */
/* Types and values definitions                                               */
/*                                                                            */
/******************************************************************************/

/******************************************************************************/
/*                                                                            */
/* Macros definitions                                                         */
/*                                                                            */
/******************************************************************************/


/******************************************************************************/
/*                                                                            */
/* Global variables definitions                                               */
/*                                                                            */
/******************************************************************************/

#ifdef USE_BDMF_SHELL

/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/

static bdmfmon_handle_t dqm_dir;

void drv_dqm_cli_init(bdmfmon_handle_t driver_dir)
{
    ag_drv_dqm_cli_init(driver_dir);

    if (!(dqm_dir = bdmfmon_dir_find(driver_dir, "dqm")))
        return;
    
#if CHIP_VER >= RDP_GEN_62
    ag_drv_dqm_fpmini_cli_init(dqm_dir);
#endif

    /* Add commands to call drv_dqm_queue_enable_set/drv_dqm_queue_enable_get */
    /* ToDo: */
}

void drv_dqm_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (dqm_dir)
    {
        bdmfmon_token_destroy(dqm_dir);
        dqm_dir = NULL;
    }
}

#endif /* USE_BDMF_SHELL */

#if CHIP_VER >= RDP_GEN_61

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

#ifdef DQM_MINI_FPM_MODE
int dqm_init(dpi_params_t *p_dpi_cfg, bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile)
{
    bdmf_error_t rc = 0;

    uint32_t buf_size;
    uint32_t addr_hi, addr_lo;
    void *mini_fpm_dqm_addr;
    uintptr_t mini_fpm_dqm_base_addr;
    bdmf_phys_addr_t mini_fpm_dqm_base_phys_addr;

     /* the hpsace and dspace reflected to the DQM logic can have an inaccuracy of a page when working with virtual channels. */
    ag_drv_qm_global_cfg_dqm_ubus_ctrl_set(TOKEN_REQ_HSPACE, TOKEN_REQ_DSPACE, OFFLOAD_REQ_HSPACE, OFFLOAD_REQ_DSPACE);

    buf_size = BUF_2048;
    /* address must be 16 byte alligned can be any register not in dram */
    rc = ag_drv_dqm_fpm_addr_set(xrdp_virt2phys(&RU_BLK(FPM), 0) + RU_REG_OFFSET(FPM, POOL1_ALLOC_DEALLOC));

    /* put mini FPM buffer at the end of runner tables, need to use implement runner tables managment */
    mini_fpm_dqm_addr = p_dpi_cfg->rdp_ddr_rnr_tables_base_virt + p_dpi_cfg->rnr_tables_mem_size - MINI_FPM_DQM_DDR_SEGMENT_SIZE;
    mini_fpm_dqm_base_addr = (uintptr_t)mini_fpm_dqm_addr;
    mini_fpm_dqm_base_phys_addr = (bdmf_phys_addr_t)RDD_RSV_VIRT_TO_PHYS(p_dpi_cfg->rdp_ddr_rnr_tables_base_virt,
        p_dpi_cfg->rdp_ddr_rnr_tables_base_phys, (void *)mini_fpm_dqm_base_addr);

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, mini_fpm_dqm_base_phys_addr);
    rc = rc ? rc : ag_drv_dqm_buf_base_set((addr_hi << 24) | (addr_lo >> 8));
    rc = rc ? rc : ag_drv_dqm_buf_size_set(buf_size);

    /* dqm size is 8MB = 4K tokens * 2048B */
    ag_drv_dqm_fpmini_fpmini_block_fpmini_lvl_0_reg_l0_set(FPM_FPMINI_4K_TOKENS);

    ag_drv_dqm_fpmini_fpmini_block_fpmini_cfg0_l2_init_set(1);
    #if !defined(RDP_ARCH_SIM) && !defined(CONFIG_BRCM_QEMU_NO_INDIRECT)
    {
        bdmf_boolean init;
        do
        {
            ag_drv_dqm_fpmini_fpmini_block_fpmini_cfg0_l2_init_get(&init);
        }while (init == 1);
    }
    #endif

    return rc;
}
#else
int dqm_init(dpi_params_t *p_dpi_cfg, bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile)
{
    bdmf_error_t rc;
    bdmf_phys_addr_t fpm_base_phys_addr;
    uint32_t addr_hi, addr_lo, buf_size;
#ifndef RUNNER_MPM_SUPPORT
    uint32_t fpm_addr_offset;
#endif

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);
    buf_size = g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[BBH_TX_ID_FIRST].bufsize - RDD_BUF_SIZE_0;

#ifdef RUNNER_MPM_SUPPORT
    /* hardcoded to the MPM address */
#define MPM_DMA_COMMON_DQM_ALLOC_DEALLOC_PHYS_ADDR 0x80022e00
    rc = ag_drv_dqm_fpm_addr_set(MPM_DMA_COMMON_DQM_ALLOC_DEALLOC_PHYS_ADDR);
#else

    switch (p_dpi_cfg->fpm_buf_size)
    {
        case FPM_BASIC_TOKEN_SIZE_2048:
            fpm_addr_offset = RU_REG_OFFSET(FPM, POOL4_ALLOC_DEALLOC);
            break;
        case FPM_BASIC_TOKEN_SIZE_1024:
            fpm_addr_offset = RU_REG_OFFSET(FPM, POOL3_ALLOC_DEALLOC);
            break;
        case FPM_BASIC_TOKEN_SIZE_512:
            fpm_addr_offset = RU_REG_OFFSET(FPM, POOL2_ALLOC_DEALLOC);
            break;
        default:
            fpm_addr_offset = RU_REG_OFFSET(FPM, POOL1_ALLOC_DEALLOC);
            break;
    }
    rc = ag_drv_dqm_fpm_addr_set(xrdp_virt2phys(&RU_BLK(FPM), 0) + fpm_addr_offset);
#endif

    rc = rc ? rc : ag_drv_dqm_buf_base_set((addr_hi << 24) | (addr_lo >> 8));
    rc = rc ? rc : ag_drv_dqm_buf_size_set(buf_size);

    return rc;
}
#endif
#endif
