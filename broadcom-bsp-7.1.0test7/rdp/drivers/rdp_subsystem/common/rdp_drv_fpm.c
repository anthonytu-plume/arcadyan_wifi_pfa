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

#ifndef RUNNER_MPM_SUPPORT

#include "rdp_drv_xpm.h"
#include "ru.h"
#include "rdp_drv_fpm.h"
#include "data_path_init.h"

#include "bdmf_dev.h"
#include "xrdp_autogens.h"
#if defined(RDP_SIM) && (CHIP_VER >= RDP_GEN_100)
#include "sim_support.h"
extern void rdp_cpu_fpm_free(uint32_t buffer_num);
#endif

extern int invalid_free_token_valid;
extern int invalid_mcast_token_valid;

#if !(defined(CONFIG_BRCM_QEMU) || defined(RDP_ARCH_QEMU_SIM) || defined(CONFIG_BRCM_IKOS))
static void reset_fpm_statistics(void)
{
    uint32_t tmp32 = 0xFFFFFFFF;
#if (CHIP_VER < RDP_GEN_100)
    RU_REG_WRITE(0, FPM, POOL1_STAT2, tmp32);
    RU_REG_WRITE(0, FPM, POOL1_STAT3, tmp32);
    RU_REG_WRITE(0, FPM, POOL1_STAT4, tmp32);
    RU_REG_WRITE(0, FPM, POOL1_STAT5, tmp32);
    RU_REG_WRITE(0, FPM, POOL1_STAT6, tmp32);
    RU_REG_WRITE(0, FPM, POOL1_STAT7, tmp32);
    
#endif
    RU_REG_WRITE(0, FPM, POOL1_STAT1, tmp32);
    RU_REG_WRITE(0, FPM, POOL1_STAT8, tmp32);
    RU_REG_WRITE(0, FPM, POOL1_INTR_STS, tmp32);
}
#endif

#if !(defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BRCM_QEMU_NO_INDIRECT) || defined(CONFIG_BRCM_IKOS))
#if (CHIP_VER < RDP_GEN_100)
static int _drv_fpm_reduce_fpm_tokens(uint32_t configured_total_fpm_tokens)
{
    uint32_t actual_calculated_tokens = 0;
    uint32_t calculated_tokens = 0; /* will wrap - no problem */
    uint32_t fpm_buff_num;
    uint32_t i;
    int rc = 0;

    /* Allocate all available FPM tokens from pool 3 */
    do
    {
        rc = drv_fpm_alloc_buffer(1, &fpm_buff_num);
        if (rc)
        {
            break;
        }
        fpm_buff_num = fpm_buff_num & FPM_INDEX_MASK;

        if ((rc == 0) && (FPM_MAX_PREFETCH_TOKEN <= fpm_buff_num) && (fpm_buff_num < configured_total_fpm_tokens))
            actual_calculated_tokens += fpm_buff_num;

#if defined(__KERNEL__)
        udelay(10); /* avoid multiple accesses from CPU to FPM without a delay */
#endif
    }while (rc == 0);

    if (rc != BDMF_ERR_NOMEM)
    {
        BDMF_TRACE_RET(rc, "Failed to release entire FPM\n");
    }

    /*here rc should be BDMF_ERR_NOMEM which is ok */
    rc = 0;
    /* Release FPM tokens referring to available FPM pool memory. */
    for (i = FPM_MAX_PREFETCH_TOKEN; i < configured_total_fpm_tokens; ++i)
    {
        calculated_tokens +=i;
#if defined(__KERNEL__)
        udelay(10); /* avoid multiple accesses from CPU to FPM without a delay */
#endif

        rc = drv_fpm_free_buffer(1, i | FPM_MIN_POOL_SIZE << FPM_POOL_ID_SHIFT);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "Failed to release FPM buffer %d pool %d\n", i, FPM_MIN_POOL_SIZE);
        }
    }

    if (actual_calculated_tokens != calculated_tokens)
    {
        rc = BDMF_ERR_INTERNAL;
        BDMF_TRACE_RET(rc, "error in fpm token init actual_calculated_tokens=0x%x, calculated_tokens=0x%x\n", actual_calculated_tokens, calculated_tokens);
    }

    return rc;
}
#else /* CHIP_VER >= RDP_GEN_100 */
#define MAX_ITERATIONS              (10)
#define FPM_MAX_TOKEN_ID_VALID      (0x7ffff)
#define FPM_POOL_0_MAX_TOKEN_ID     (0x07ffff)
#define FPM_POOL_1_MAX_TOKEN_ID     (0x0fffff)
#define FPM_POOL_2_MAX_TOKEN_ID     (0x1fffff)
#define FPM_POOL_3_MAX_TOKEN_ID     (0x3fffff)
static int _drv_fpm_reduce_fpm_tokens(uint32_t configured_total_fpm_tokens)
{
    uint32_t allocated_tokens = 0;
    uint32_t iteration = 0;
    uint32_t bn;
    int rc;

    uint16_t token_size;
    uint8_t fpm_pool = 0;
    uint32_t token_idx;

    /* Allocate ALL available FPM tokens
     * ---------------------------------
     * Cycle all pools to ensure all FPM prefetched buffers are obtained.
     * Do it in descending order to minimize the number of allocations.
     * Repeat it more than once (MAX_ITERATIONS) to overcome an FPM HW issue.
     */
    do
    {
        /* Pool 0 - largest FPM buffers (most tokens) */
        do
        {
            rc = ag_drv_fpm_size_0_alloc_dealloc_get(&token_size, &token_idx, &fpm_pool);
            if (rc)
                break;
            if (token_idx >= FPM_POOL_0_MAX_TOKEN_ID)
                break;
            allocated_tokens += xpm_common_cfg.pool_size[0];
        } while (1);

        /* Pool 1 */
        do
        {
            rc = ag_drv_fpm_size_1_alloc_dealloc_get(&token_size, &token_idx, &fpm_pool);
            if (rc)
                break;
            if (token_idx >= FPM_POOL_1_MAX_TOKEN_ID)
                break;
            allocated_tokens += xpm_common_cfg.pool_size[1];
        } while (1);

        /* Pool 2 */
        do
        {
            rc = ag_drv_fpm_size_2_alloc_dealloc_get(&token_size, &token_idx, &fpm_pool);
            if (rc)
                break;
            if (token_idx >= FPM_POOL_2_MAX_TOKEN_ID)
                break;
            allocated_tokens += xpm_common_cfg.pool_size[2];
        } while (1);

        /* Pool 3 - smallest FPM buffers (single token) */
        do
        {
            rc = ag_drv_fpm_size_3_alloc_dealloc_get((uint8_t *)&token_size, &token_idx, &fpm_pool);
            if (rc)
                break;
            if (token_idx >= FPM_POOL_3_MAX_TOKEN_ID)
                break;
            allocated_tokens += xpm_common_cfg.pool_size[3];
        } while (1);

        iteration++;
    } while ((rc == 0) && (allocated_tokens < TOTAL_FPM_TOKENS) && (iteration < MAX_ITERATIONS));

    /* Sanity */
    if (rc)
    {
        BDMF_TRACE_RET(rc, "Failed to allocate all of the FPM buffers. rc %d\n", rc);
    }
    if (allocated_tokens != TOTAL_FPM_TOKENS)
    {
        BDMF_TRACE_RET(rc, "Failed to allocate all of the FPM buffers. Got %d but expected %d\n", allocated_tokens, TOTAL_FPM_TOKENS);
    }

    /* Release FPM tokens back to pool 3
     * ---------------------------------
     * It doesn't matter if some were allocated from another pool. It matters we go through each and every one.
     */
    for (bn = 0; bn < configured_total_fpm_tokens; bn++)
    {
        rc = ag_drv_fpm_size_3_alloc_dealloc_set(0, bn, 3);
        if (rc)
        {
            BDMF_TRACE_RET(rc, "Failed to release FPM buffer number %d", bn);
        }
    }

    return BDMF_ERR_OK;
}
#endif
#endif

/*
   Configure FPM hardware to ignore FPM buffers beyond available fpm_pool_memory_size
   algorytem :
   1. calculated the number of buffers that can be used in the avilable memory space
   2. allocate all buffers in FPM
   3. release only buffers in the supported range calculated in 1.
   4. in addition , there are max of N prefetch buffers, that why we start free only
   from this number, to make sure we alloc (and free) all the tokents beetween N and the supported size
   we added calculation that verify it (and return fail in case the calculation is failed)
*/
static int drv_fpm_reduce_fpm_tokens(void *virt_base, uintptr_t phys_base, uint32_t fpm_pool_memory_size, uint32_t fpm_buf_size)
{
    uint32_t configured_total_fpm_tokens = fpm_pool_memory_size / fpm_buf_size;
    int rc = 0;

    configured_total_fpm_tokens = (configured_total_fpm_tokens < TOTAL_FPM_TOKENS) ? configured_total_fpm_tokens : TOTAL_FPM_TOKENS;

    bdmf_trace("drv_fpm_reduce_fpm_tokens::  pool_mem_size = %i MB  fpm_buf_size = %i,   num tokens %i <> %i (total)",
               fpm_pool_memory_size>>20, fpm_buf_size, configured_total_fpm_tokens, TOTAL_FPM_TOKENS);

#if (CHIP_VER <= RDP_GEN_61) || (CHIP_VER >= RDP_GEN_100)
    /* Make sure configured_total_fpm_tokens is a power of 2 value.
       It should always be like that due to the limitation on FPM pool size
       configuration to be one of 16/32/64/128/256MB values and it has not
       been tested for non power of 2 values. So just a precaution.
    */
    if (!IS_POWER_OF_2_INTEGER(configured_total_fpm_tokens))
    {
        BDMF_TRACE_RET(BDMF_ERR_INTR, "ERROR: Configured Number of FPM tokens 0x%X is not a power of 2 value\n",
                            configured_total_fpm_tokens);
    }
#endif

    drv_xpm_common_init(virt_base, phys_base, fpm_buf_size, configured_total_fpm_tokens, fpm_pool_memory_size);

#if !(defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BRCM_QEMU_NO_INDIRECT) || defined(CONFIG_BRCM_IKOS))
    if (configured_total_fpm_tokens < TOTAL_FPM_TOKENS
#if (defined(RDP_SIM) &&  (CHIP_VER >= RDP_GEN_100))
       && (sim_platform_using_emu())
       && 0 /* validated on the emulator, but very slow: 512K tokens available */
       /* FIXME do not reduce the number of tokens in UT mode at this point in time
          because this is triggering a failure of UT */
#endif
       )
    {
        rc = _drv_fpm_reduce_fpm_tokens(configured_total_fpm_tokens);
    }
#endif

    if (rc)
        return rc;

#if !(defined(CONFIG_BRCM_QEMU) || defined(CONFIG_BRCM_QEMU_NO_INDIRECT) || defined(CONFIG_BRCM_IKOS))
    /* Reset FPM HW statistics. */
    reset_fpm_statistics();
#endif

    return BDMF_ERR_OK;
}
void drv_fpm_select_pools(int *pool_size, uint32_t pool_set)
{
    pool_size[0] = pool_set & 0xff;
    pool_size[1] = (pool_set >> 8) & 0xff;
    pool_size[2] = (pool_set >> 16) & 0xff;;
    pool_size[3] = (pool_set >> 24) & 0xff;;
}


/* Convert actual pool size to HW encoding. Kona B0 has a unique encoding for pool0. */
bdmf_error_t drv_fpm_pool0_encode(int tokens, uint8_t *encoded_pool0_size)
{
    switch (tokens)
    {
#if (CHIP_VER < RDP_GEN_62) || (CHIP_VER >= RDP_GEN_100) || \
    ((CHIP_VER == RDP_GEN_62) && (defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM4918)) || defined(CONFIG_BCM968565))
        /* legacy platforms, including 68565 A0 */
        case 20: *encoded_pool0_size = 3; break;
        case 8:  *encoded_pool0_size = 2; break;
        case 7:  *encoded_pool0_size = 1; break;
        case 6:  *encoded_pool0_size = 0; break;
#else
        /* 68565 B0 and newer XRDP platforms */
        case 20: *encoded_pool0_size = 3; break;
        case 10: *encoded_pool0_size = 2; break;
        case 8:  *encoded_pool0_size = 1; break;
        case 6:  *encoded_pool0_size = 0; break;
#endif
        default:
            BDMF_TRACE_ERR("\n=== %s:%d_Error: unsupported number of tokens %d\n", __FUNCTION__, __LINE__, tokens);
            return BDMF_ERR_INTERNAL;
    }

    return BDMF_ERR_OK;
}

/* Convert actual pool size to HW encoding. Kona B0 has a unique encoding for pool1. */
bdmf_error_t drv_fpm_pool1_encode(int tokens, uint8_t *encoded_pool1_size)
{
    switch (tokens)
    {
#if (CHIP_VER < RDP_GEN_62) || (CHIP_VER >= RDP_GEN_100) || \
    ((CHIP_VER == RDP_GEN_62) && (defined(BCM6888) || defined(BCM6837) || defined(BCM68375) || defined(BCM4918)) || defined(CONFIG_BCM968565))
        /* legacy platforms, including 68565 A0 */
        case 8: *encoded_pool1_size = 3; break;
        case 6: *encoded_pool1_size = 2; break;
        case 5: *encoded_pool1_size = 1; break;
        case 4: *encoded_pool1_size = 0; break;
#else
        /* 68565 B0 and newer XRDP platforms */
        case 6: *encoded_pool1_size = 3; break;
        case 5: *encoded_pool1_size = 2; break;
        case 4: *encoded_pool1_size = 1; break;
        case 3: *encoded_pool1_size = 0; break;
#endif
        default:
            BDMF_TRACE_ERR("\n=== %s:%d_Error: unsupported number of tokens %d\n", __FUNCTION__, __LINE__, tokens);
            return BDMF_ERR_INTERNAL;
    }

    return BDMF_ERR_OK;
}

#if (CHIP_VER >= RDP_GEN_100)

static int fpm_init(dpi_params_t *dpi_params)
{
    bdmf_error_t rc = BDMF_ERR_OK;

    fpm_intr_sts intr_sts = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
    fpm_intr_msk intr_msk = {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 0};

    {
        fpm_bb_misc bb_misc = {};
        int pool_0_tokens = (dpi_params->fpm_pool_size_tokens_set >>  0) &0xFF;
        int pool_1_tokens = (dpi_params->fpm_pool_size_tokens_set >>  8) &0xFF;
        rc = ag_drv_fpm_bb_misc_get(&bb_misc);
        bb_misc.alc_fre_arb_rr = 1;
        bb_misc.alc_fst_ack = 1;

        /*
                    Pool0_tokens
                    0: 6 tkns,
                    1: 7 tkns,
                    2: 8 tkns(default),
                    3: 20 tkns,
        */
        if (pool_0_tokens > 20)
            rc = BDMF_ERR_NOMEM;
        else if (pool_0_tokens > 8)
            bb_misc.pool_0_size = 3;
        else if (pool_0_tokens > 7)
            bb_misc.pool_0_size = 2;
        else if (pool_0_tokens > 6)
            bb_misc.pool_0_size = 1;
        else 
            bb_misc.pool_0_size = 0;

        /*
                    Pool1_tokens
                    0: 4 tkns(default),
                    1: 5 tkns,
                    2: 6 tkns,
                    3: 8 tkns
        */
        if (pool_1_tokens > 8)
            rc = BDMF_ERR_NOMEM;          
        if (pool_1_tokens > 6)
            bb_misc.pool_1_size = 3;
        else if (pool_1_tokens >  5)
            bb_misc.pool_1_size = 2;
        else if (pool_1_tokens >  4)
            bb_misc.pool_1_size = 1;
        else
            bb_misc.pool_1_size = 0;

        rc = rc ? rc : ag_drv_fpm_bb_misc_set(&bb_misc);
        rc = rc ? rc : ag_drv_fpm_init_mem_set(1);
        bb_misc.old_task_num = 0;
        rc = rc ? rc : ag_drv_fpm_bb_misc_set(&bb_misc);
#ifdef DQM_MINI_FPM_MODE
        /* mini FPM token count (runner alloc/free with fpmini_en) must be set before the L2 init */
        rc = rc ? rc : ag_drv_fpm_fpmini_fpmini_lvl_0_reg_l0_set(FPM_FPMINI_16K_TOKENS);
#endif
        rc = rc ? rc : ag_drv_fpm_fpmini_fpmini_cfg0_l2_init_set(1);
        rc = rc ? rc : ag_drv_fpm_fpmini_fpmcast_cfg0_mc_init_set(1);
    }
    /* polling */
    {
        bdmf_boolean fpm_init_mem_busy = BDMF_TRUE, fpmini_l2_init_busy = BDMF_TRUE, fpmini_mc_init_busy = BDMF_TRUE;
#if defined(CONFIG_BRCM_QEMU_NO_INDIRECT)
        bdmf_boolean wait_for_hw  = 0;
#elif defined(RDP_SIM)
        int fpm_index = 0;
        bdmf_boolean wait_for_hw = sim_platform_using_emu() && sim_platform_shmem_get_emu_available_from_name("FPM",fpm_index,"REGS") && sim_platform_shmem_get_emu_available_from_name("FPMINI",fpm_index,"REGS");
#else
        bdmf_boolean wait_for_hw = 1;
#endif
        while ((fpm_init_mem_busy || fpmini_l2_init_busy || fpmini_mc_init_busy) && wait_for_hw)
        {
            ag_drv_fpm_init_mem_get(&fpm_init_mem_busy);
            ag_drv_fpm_fpmini_fpmini_cfg0_l2_init_get(&fpmini_l2_init_busy);
            ag_drv_fpm_fpmini_fpmcast_cfg0_mc_init_get(&fpmini_mc_init_busy);
        }

        rc = rc ? rc : ag_drv_fpm_pool_en_set(1);
        rc = rc ? rc : ag_drv_fpm_intr_sts_set(&intr_sts);
        rc = rc ? rc : ag_drv_fpm_intr_msk_set(&intr_msk);
    }

#ifdef REDWOOD_TO_DO
    uint16_t timeout = 0;

    bdmf_trace("fpm_init buf size is =%d\n", dpi_params->fpm_buf_size);
    rc = ag_drv_fpm_pool1_xon_xoff_cfg_set(0, 0);

    pool_cfg.fp_buf_size = 0;
    pool_cfg.pool_base_address = 0;
    pool_cfg.pool_base_address_pool2 = 0;

    /* Initialize minifpm */
    drv_fpm_data_path_mini_fpm_init(FPM_FPMINI_16K_TOKENS);

#endif

    return rc;
}
#endif


int drv_fpm_init(dpi_params_t *p_dpi_cfg)
{
    int rc = BDMF_ERR_OK;
    int pool_size[4];

#if (CHIP_VER >= RDP_GEN_100)
    rc = fpm_init(p_dpi_cfg);
#endif

    /* coverity[dead_error_line:SUPPRESS] */
    /* coverity[dead_error_condition:SUPPRESS] */
    rc = rc ? rc : drv_fpm_reduce_fpm_tokens(p_dpi_cfg->rdp_ddr_pkt_base_virt, p_dpi_cfg->rdp_ddr_pkt_base_phys, p_dpi_cfg->fpm_pool_memory_size, p_dpi_cfg->fpm_buf_size);
    if (!rc)
    {
        drv_fpm_select_pools(pool_size, p_dpi_cfg->fpm_pool_size_tokens_set);
        drv_xpm_common_update_pool_size(pool_size);
    }

    return rc;
}


bdmf_error_t drv_fpm_alloc_buffer(uint32_t packet_len, uint32_t *buff_num)
{
#if (CHIP_VER < RDP_GEN_100)
#if defined(RDP_SIM)
    return rdp_cpu_fpm_alloc(packet_len, buff_num, xpm_common_cfg.buf_size);
#else
    bdmf_boolean token_valid = 0;
    bdmf_boolean ddr_pool = 0;
    uint32_t fpm_pool = 0;
    uint32_t token_idx = 0;
    uint16_t token_size;
    bdmf_error_t rc = 0;

    if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[3]))
    {
        rc = ag_drv_fpm_pool4_alloc_dealloc_get(&token_valid, &ddr_pool, &token_idx, &token_size);
        fpm_pool = 3;
    }
    else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[2]))
    {
        rc = ag_drv_fpm_pool3_alloc_dealloc_get(&token_valid, &ddr_pool, &token_idx, &token_size);
        fpm_pool = 2;
    }
    else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[1]))
    {
        rc = ag_drv_fpm_pool2_alloc_dealloc_get(&token_valid, &ddr_pool, &token_idx, &token_size);
        fpm_pool = 1;
    }
    else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[0]))
    {
        rc = ag_drv_fpm_pool1_alloc_dealloc_get(&token_valid, &ddr_pool, &token_idx, &token_size);
        fpm_pool = 0;
    }

    if (!token_valid)
        return BDMF_ERR_NOMEM;

    *buff_num = (fpm_pool << FPM_POOL_ID_SHIFT) | token_idx;
    return rc;
#endif
#else /* CRDP case: */
#if defined(RDP_SIM)
    if (!sim_platform_using_emu())
    {
        return rdp_cpu_fpm_alloc(packet_len, buff_num, xpm_common_cfg.buf_size);
    }
    else
#endif
    {
        uint8_t fpm_pool = 0;
        uint32_t token_idx = 0x3fffff;
        uint16_t token_size;
        bdmf_error_t rc = 0;
        
        if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[3]))
        {
            rc = ag_drv_fpm_size_3_alloc_dealloc_get((uint8_t *)&token_size, &token_idx, &fpm_pool);
        }
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[2]))
        {
            rc = ag_drv_fpm_size_2_alloc_dealloc_get(&token_size, &token_idx, &fpm_pool);
            token_idx <<= 1; /* HW doesn't return the LSB = 0  (less bits in pool2) */
        }
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[1]))
        {
            rc = ag_drv_fpm_size_1_alloc_dealloc_get(&token_size, &token_idx, &fpm_pool);
            token_idx <<= 2;
        }
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[0]))
        {
            rc = ag_drv_fpm_size_0_alloc_dealloc_get(&token_size, &token_idx, &fpm_pool);
            token_idx <<= 3;
        }
        /* all-1 is returned when tokens are exhausted:
           pool3 0x3fffff
           pool2 0x1fffff
           pool1 0x0fffff
           pool0 0x07ffff
           max valid 512K = 0x7ffff
           with the shift above we can use 0x3ffff8 as marker
        */
        
        if (rc || token_idx >= 0x3ffff8)
        {
            *buff_num = 0xffffffff;
            return BDMF_ERR_NOMEM;
        }
        
        *buff_num = (fpm_pool << FPM_POOL_ID_SHIFT) | token_idx;

        return rc;
    }
#endif /* CRDP case */
}

#if defined(CONFIG_CPU_RX_FROM_XPM)
extern bdmf_attr_enum_table_t bufmng_enum_table;
void drv_fpm_print_non_empty_token_info(bdmf_session_handle session)
{
    ddr_token_info_t *info;
    uint32_t token_idx;
    uint32_t valid_entries = 0;
    uint32_t total_fpms = 0;

    bdmf_session_print(session, "========== FPM DATA BASE VALID ENTRIES: =======\n");
    for (token_idx = 0; token_idx < xpm_common_cfg.num_of_token; token_idx++)
    {
        info = drv_xpm_ddr_token_info_get(token_idx);
        if (info->is_xpm_valid)
        {
            bdmf_session_print(session, "token_idx %d:, \tinfo->pool_id: %d\t bufmng_cnt_id %s\n", token_idx, info->pool_id, bdmf_attr_get_enum_text_hlp(&bufmng_enum_table, info->bufmng_cnt_id));
            total_fpms += xpm_common_cfg.pool_size[info->pool_id];
            valid_entries += 1;
        }
    }
    bdmf_session_print(session, "========== FPM DATA BASE VALID DONE =======\n");
    bdmf_session_print(session, "valid_entries: %d\t, total_fpms: %d\n", valid_entries, total_fpms);
}
#endif

bdmf_error_t drv_fpm_free_buffer(uint32_t packet_len, uint32_t buff_num)
{
    ddr_token_info_t *info;
    ddr_token_info_t info_bckup;
    uint32_t token_idx = buff_num & FPM_INDEX_MASK;
    bdmf_error_t rc = 0;
    void *data;

#if (CHIP_VER < RDP_GEN_100)
    uint32_t calc_packet_len;
    bdmf_boolean token_valid = 1;
    bdmf_boolean ddr_pool = 0;

#if CHIP_VER >= RDP_GEN_61
    calc_packet_len = 0;
#else
    calc_packet_len = packet_len;
#endif
#endif

    data = drv_xpm_buffer_id_to_virt(buff_num);
    info = drv_xpm_ddr_token_info_get(token_idx);
    info_bckup = *info;

    drv_xpm_ddr_token_info_clear(token_idx);

    {
        uint32_t inv_len = info_bckup.is_xpm_valid
            ? xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[info_bckup.pool_id]
            : xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[0];
#if !defined(RDP_SIM) && defined(CONFIG_BCM_FPM_COHERENCY_EXCLUDE)
        bdmf_fpm_dcache_inv((unsigned long)data, inv_len);
#else
        bdmf_dcache_inv((unsigned long)data, inv_len);
#endif
    }

#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
    if (info_bckup.bufmng_cnt_id != BDMF_INDEX_UNASSIGNED)
        drv_xpm_bufmng_update_cpu_free_cnt(info_bckup.bufmng_cnt_id, info_bckup.pool_id);
#endif

#if (CHIP_VER < RDP_GEN_100)
    if (info_bckup.is_xpm_valid)
    {
        switch (info_bckup.pool_id)
        {
            case 0:
                rc = ag_drv_fpm_pool1_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
                break;
            case 1:
                rc = ag_drv_fpm_pool2_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
                break;
            case 2:
                rc = ag_drv_fpm_pool3_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
                break;
            case 3:
                rc = ag_drv_fpm_pool4_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
                break;
        }
    }
    else
    {
        if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[3]))
            rc = ag_drv_fpm_pool4_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[2]))
            rc = ag_drv_fpm_pool3_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[1]))
            rc = ag_drv_fpm_pool2_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[0]))
            rc = ag_drv_fpm_pool1_alloc_dealloc_set(token_valid, ddr_pool, token_idx, calc_packet_len);
    }
#else
    /* RDP_GEN_100 */
#if defined(RDP_SIM)
    /* 6885 FPM-only sim: send SW2HW_MSG_FPM_FREE to simulator so buffer is released; no real FPM registers in sim ??? */
    BDMF_TRACE_DBG("cpu_sim: drv_fpm_free_buffer (FPM path) sending SW2HW_MSG_FPM_FREE buffer_num=%u\n", token_idx);
    rdp_cpu_fpm_free(token_idx);
    rc = BDMF_ERR_OK;
#else

    if (info_bckup.is_xpm_valid)
    {

        switch (info_bckup.pool_id)
        {
            case 0:
                rc = ag_drv_fpm_size_0_alloc_dealloc_set(0, (token_idx>>3), 0);
                break;
            case 1:
                rc = ag_drv_fpm_size_1_alloc_dealloc_set(0, (token_idx >> 2), 1);
                break;
            case 2:
            rc = ag_drv_fpm_size_2_alloc_dealloc_set(0, (token_idx >> 1), 2);
                break;
            case 3:
                rc = ag_drv_fpm_size_3_alloc_dealloc_set(0, (token_idx >> 0), 3);
                break;
        }
    }
    else
    {
/*
        help find 512K error
        if (packet_len == 0)
        {
            printk("FPM: packet_len==0 detected! Dumping call stack:\n");
            printk("info_bckup.pool_id=%d token_idx=%d buff_num=%d\n", info_bckup.pool_id, token_idx, buff_num);
            dump_stack();
        }
*/
        if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[3]))
        {
            rc = ag_drv_fpm_size_3_alloc_dealloc_set(0, (token_idx>>0), 3);
        }
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[2]))
        {
            rc = ag_drv_fpm_size_2_alloc_dealloc_set(0, (token_idx>>1), 2);
        }
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[1]))
        {
            rc = ag_drv_fpm_size_1_alloc_dealloc_set(0, (token_idx>>2), 1);
        }
        else if (packet_len <= (xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[0]))
        {
            rc = ag_drv_fpm_size_0_alloc_dealloc_set(0, (token_idx>>3), 0);
        }
    }
#endif

#endif /*#if (CHIP_VER < RDP_GEN_100)*/
    return rc;
}

bdmf_error_t drv_fpm_free_buffer_list_link(uint32_t buff_num, void **head_pp, void **tail_pp)
{
    /* since FPM doesn't support buffer free in batch, it will just
     * free one by one when this API is called */
    return drv_fpm_free_buffer(0, buff_num);
}

bdmf_error_t drv_fpm_free_buffer_list_flush(void *head, void *tail)
{
    /* since FPM doesn't support buffer free in batch, it will just
     * do nothing when this API is called */
    return 0;
}

bdmf_error_t drv_fpm_check_xoff(uint32_t num_of_token)
{
    bdmf_error_t rc = 0;
#ifndef RDP_SIM
    fpm_pool_stat fpm_stat;
    uint16_t xon_thr, xoff_thr;

    rc = ag_drv_fpm_pool_stat_get(&fpm_stat);
#if CHIP_VER >= RDP_GEN_62
    rc = rc ? rc : ag_drv_fpm_pool1_xon_xoff_cfg_get(&xoff_thr, &xon_thr);
#else
    rc = rc ? rc : ag_drv_fpm_pool1_xon_xoff_cfg_get(&xon_thr, &xoff_thr);
#endif

    if (rc || ((fpm_stat.num_of_tokens_available - num_of_token) <= xoff_thr))
        return BDMF_ERR_NORES;

#endif
    return rc;
}

#ifdef DQM_MINI_FPM_MODE
void drv_fpm_data_path_mini_fpm_init(uint32_t fpm_mini_tokens)
{
    bdmf_boolean fpmini_init;

    /* Initialize minifpm */
    ag_drv_fpm_fpmini_fpmini_lvl_0_reg_l0_set(fpm_mini_tokens);

    ag_drv_fpm_fpmini_fpmini_cfg0_l2_init_set(1);
    /* coverity[dead_error_condition:SUPPRESS] */
    FPM_INIT_LOOP
    {
        /* coverity[dead_error_line:SUPPRESS] */
        ag_drv_fpm_fpmini_fpmini_cfg0_l2_init_get(&fpmini_init);
    }
    ag_drv_fpm_fpmini_fpmcast_cfg0_mc_init_set(1);
    /* coverity[dead_error_condition:SUPPRESS] */
    FPM_INIT_LOOP
    {
        /* coverity[dead_error_line:SUPPRESS] */
        ag_drv_fpm_fpmini_fpmcast_cfg0_mc_init_get(&fpmini_init);
    }
}
#endif

#if CHIP_VER < RDP_GEN_60
static uint32_t g_extra_dqm_tokens = 0;

uint32_t drv_fpm_dqm_extra_fpm_tokens_get(void)
{
    return g_extra_dqm_tokens;
}

static uint32_t drv_fpm_dqm_extra_fpm_tokens_set(uint32_t fpm_buf_size)
{
    switch(fpm_buf_size)
    {
        case FPM_BUF_SIZE_256:
        case FPM_BUF_SIZE_512:
            g_extra_dqm_tokens = FPM_EXTRA_TOKENS_FOR_DQM;
            break;
        case FPM_BUF_SIZE_1K:
        case FPM_BUF_SIZE_2K:
            g_extra_dqm_tokens = 0;
            break;
        default:
            return BDMF_ERR_PARM; /* Invalid token size */
    }
    return 0;
}

int drv_fpm_data_path_init(dpi_params_t *p_dpi_cfg, fpm_pool_cfg *pool_cfg, int extra_dqm_tokens_set)
{
    int rc;
    bdmf_boolean reset_req = 1;
    fpm_pool2_intr_sts interrupt_status = FPM_INTERRUPT_STATUS;
    fpm_pool2_intr_msk interrupt_mask = FPM_INTERRUPT_MASK;
    uint16_t timeout = 0;

    if (extra_dqm_tokens_set)
        drv_fpm_dqm_extra_fpm_tokens_set(p_dpi_cfg->fpm_buf_size);

    rc = ag_drv_fpm_pool1_xon_xoff_cfg_set(FPM_XON_THRESHOLD + g_extra_dqm_tokens,
        FPM_XOFF_THRESHOLD + g_extra_dqm_tokens);
    rc = rc ? rc : ag_drv_fpm_init_mem_set(1);

    /* polling until reset is finished */
    while (!rc && reset_req && timeout <= FPM_INIT_TIMEOUT)
    {
        rc = ag_drv_fpm_init_mem_get(&reset_req);
        xrdp_usleep(FPM_POLL_SLEEP_TIME);
        timeout++;
    }
    if (timeout == FPM_INIT_TIMEOUT)
        rc = BDMF_ERR_INTERNAL;

    /* enable the fpm pool */
    rc = rc ? rc : ag_drv_fpm_pool1_en_set(1);
    if (pool_cfg)
        rc = rc ? rc : ag_drv_fpm_pool_cfg_set(pool_cfg);

    /* fpm configurations */
    /* fpm interrupts */
    rc = rc ? rc : ag_drv_fpm_pool1_intr_sts_set(&interrupt_status);
    rc = rc ? rc : ag_drv_fpm_pool1_intr_msk_set(&interrupt_mask);

    /* FPM Driver initialization + Token adjustment */
    rc = rc ? rc : drv_fpm_init(p_dpi_cfg);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize fpm driver\n");

    return rc;
}
#else /* #if CHIP_VER < RDP_GEN_60 */
    /* TODO */
#endif

#ifdef USE_BDMF_SHELL
/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/

int drv_fpm_cli_debug_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
#if (CHIP_VER < RDP_GEN_100)
    static uint32_t fpm_debug[] = {cli_fpm_pool_stat, cli_fpm_pool1_count, cli_fpm_pool1_intr_sts, cli_fpm_fpm_bb_dbg_cfg, cli_fpm_ddr0_weight, cli_fpm_pool_cfg, cli_fpm_pool1_xon_xoff_cfg, cli_fpm_fpm_not_empty_cfg};
#else
    static uint32_t fpm_debug[] = {cli_fpm_pool_stat, cli_fpm_stat5, cli_fpm_xon_xoff_cfg, cli_fpm_not_empty_cfg};
#endif
    /* get fpm debug information */
    bdmf_session_print(session, "\nFPM debug:\n");
    HAL_CLI_PRINT_LIST(session, fpm, fpm_debug);

    return drv_fpm_cli_sanity_check(session, parm, n_parms);
}

int drv_fpm_cli_sanity_check(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
#if (CHIP_VER >= RDP_GEN_100)
    fpm_intr_sts intr_sts = {};
#endif
    fpm_pool_stat pool_stat = {};
    int rc;

    rc = ag_drv_fpm_pool_stat_get(&pool_stat);

    if (!rc)
    {
        if (pool_stat.ovrfl)
        {
            bdmf_session_print(session, "\nError:FPM: overflow\n");
            LOG_EVENT(system_set, 0, ev_fpm_overflow, 0);
        }
        if (pool_stat.undrfl)
        {
            bdmf_session_print(session, "\nError:FPM: underflow\n");
            LOG_EVENT(system_set, 0, ev_fpm_underflow, 0);
        }

        if (invalid_free_token_valid)
        {
            bdmf_session_print(session, "\nError:FPM: invalid token freed\n");
            LOG_EVENT(system_set, 0, ev_fpm_invalid_token_freed, 0);
        }
        if (invalid_mcast_token_valid)
        {
            bdmf_session_print(session, "\nError:FPM: invalid mcast token freed\n");
            LOG_EVENT(system_set, 0, ev_fpm_invalid_mcast_token, 0);
        }
    }

#if (CHIP_VER >= RDP_GEN_100)
    /* Check FPM interrupt status register for additional errors */
    rc = rc ? rc : ag_drv_fpm_intr_sts_get(&intr_sts);
    
    if (!rc)
    {
        if (intr_sts.alloc_fifo_full_sts)
        {
             /* CRDP: alloc_fifo_full_sts indicates all 4 alloc FIFOs are full simultaneously.
              * This is a transient condition during normal operation due to:
              * 1. Small FIFO depth (4 entries per pool)
              * 2. Strict AND condition across all pools (&alloc_full in RTL)
              * This is a status indication, not necessarily an error condition.
              * See: fpm_core.sv line 1682: pool_intr_set.alloc_fifo_full_sts = &alloc_full */
              /* bdmf_session_print(session, "\nWarning:FPM: alloc FIFO full (transient status)\n"); */
        }
        if (intr_sts.free_fifo_full_sts)
        {
            bdmf_session_print(session, "\nError:FPM: free FIFO full\n");
        }
        if (intr_sts.pool_full_sts)
        {
            bdmf_session_print(session, "\nError:FPM: pool full\n");
        }
        if (intr_sts.free_token_no_valid_sts)
        {
            bdmf_session_print(session, "\nError:FPM: free token not valid\n");
        }
        if (intr_sts.free_token_index_out_of_range_sts)
        {
            bdmf_session_print(session, "\nError:FPM: free token index out of range\n");
        }
        if (intr_sts.multi_token_no_valid_sts)
        {
            bdmf_session_print(session, "\nError:FPM: multi token not valid\n");
        }
        if (intr_sts.multi_token_index_out_of_range_sts)
        {
            bdmf_session_print(session, "\nError:FPM: multi token index out of range\n");
        }
        if (intr_sts.pool_dis_free_multi_sts)
        {
            bdmf_session_print(session, "\nError:FPM: pool disabled free multi\n");
        }
        if (intr_sts.memory_corrupt_sts)
        {
            bdmf_session_print(session, "\nError:FPM: memory corrupt\n");
        }
        if (intr_sts.illegal_address_access_sts)
        {
            bdmf_session_print(session, "\nError:FPM: illegal address access\n");
        }
        if (intr_sts.illegal_alloc_request_sts)
        {
            bdmf_session_print(session, "\nError:FPM: illegal alloc request\n");
        }
        if (intr_sts.expired_token_det_sts)
        {
            bdmf_session_print(session, "\nError:FPM: expired token detected\n");
        }
    }
#endif

    return rc;
}

int drv_fpm_cli_config_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
#if (CHIP_VER < RDP_GEN_100)
#if CHIP_VER >= RDP_GEN_60 || defined(BCM63158)
    static uint32_t pool_cfg[] = {cli_fpm_pool1_en, cli_fpm_pool_cfg, cli_fpm_timer, cli_fpm_fpm_bb_cfg,
                                  cli_fpm_pool1_xon_xoff_cfg, cli_fpm_fpm_not_empty_cfg,
                                  cli_fpm_ddr0_weight, cli_fpm_ddr1_weight};
#else
    static uint32_t pool_cfg[] = {cli_fpm_pool1_en, cli_fpm_pool_cfg, cli_fpm_timer, cli_fpm_fpm_bb_cfg,
                                  cli_fpm_pool1_xon_xoff_cfg, cli_fpm_fpm_not_empty_cfg, cli_fpm_pool_search,
                                  cli_fpm_pool2_search2, cli_fpm_pool3_search3, cli_fpm_pool4_search4,
                                  cli_fpm_ddr0_weight, cli_fpm_ddr1_weight};
#endif
#else /* CHIP_VER >= RDP_GEN_100 */
    static uint32_t pool_cfg[] = {cli_fpm_pool_en, cli_fpm_cfg1, cli_fpm_cfg2, cli_fpm_cfg3,
                                  cli_fpm_bb_cfg, cli_fpm_weight, cli_fpm_xon_xoff_cfg,
                                  cli_fpm_not_empty_cfg, cli_fpm_token_recover_ctl,
                                  cli_fpm_short_aging_timer, cli_fpm_long_aging_timer,
                                  cli_fpm_cache_recycle_timer};
#endif

    /* get fpm pool cfg */
    bdmf_session_print(session, "\nFPM configurations:\n");
    HAL_CLI_PRINT_LIST(session, fpm, pool_cfg);
    return 0;
}

static int drv_fpm_dump(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t fpm_bn = parm[0].value.unumber;
    uint16_t len = parm[1].value.unumber;
    void *fpm_buffer_ptr;

    if (fpm_bn >= xpm_common_cfg.num_of_token)
    {
        bdmf_session_print(session, "\nError:FPM: fpm_bn %u out of range (max %u)\n", fpm_bn, xpm_common_cfg.num_of_token);
        return 0;
    }
    if (!len || len > xpm_common_cfg.buf_size)
        len = xpm_common_cfg.buf_size;
    fpm_buffer_ptr = (void *)((uint8_t *)xpm_common_cfg.virt_base + fpm_bn * xpm_common_cfg.buf_size);
    bdmf_session_print(session, "\nDump FPM #%d (%x), ptr %px:\n", fpm_bn, fpm_bn, fpm_buffer_ptr);

    bdmf_session_hexdump(session, fpm_buffer_ptr, 0, len);
    return 0;
}

static bdmfmon_handle_t fpm_dir;

void drv_fpm_cli_init(bdmfmon_handle_t driver_dir)
{
    fpm_dir = ag_drv_fpm_cli_init(driver_dir);

    BDMFMON_MAKE_CMD_NOPARM(fpm_dir, "debug_get", "get debug information", (bdmfmon_cmd_cb_t)drv_fpm_cli_debug_get);
    BDMFMON_MAKE_CMD_NOPARM(fpm_dir, "sanity", "sanity check", (bdmfmon_cmd_cb_t)drv_fpm_cli_sanity_check);
    BDMFMON_MAKE_CMD_NOPARM(fpm_dir, "cfg_get", "fpm configuration", (bdmfmon_cmd_cb_t)drv_fpm_cli_config_get);
    BDMFMON_MAKE_CMD(fpm_dir, "dump_fpm", "dump fpm", (bdmfmon_cmd_cb_t)drv_fpm_dump,
        BDMFMON_MAKE_PARM("fpm_bn", "FPM buffer number", BDMFMON_PARM_HEX, 0),
        BDMFMON_MAKE_PARM("len", "Length to dump, 0 for default fpm size", BDMFMON_PARM_NUMBER, 0));

#if CHIP_VER >= RDP_GEN_62
    ag_drv_fpm_fpmini_cli_init(fpm_dir);
#endif
}


void drv_fpm_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (fpm_dir)
    {
        bdmfmon_token_destroy(fpm_dir);
        fpm_dir = NULL;
    }
}

#endif /* USE_BDMF_SHELL */

#endif /* RUNNER_MPM_SUPPORT */
