/*
    <:copyright-BRCM:2021:DUAL/GPL:standard

       Copyright (c) 2021 Broadcom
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

#include "rdp_drv_xpm.h"
#include "rdp_drv_qm.h"
#include "rdp_mm.h"
#ifndef RDP_SIM
#include "bcm_mm.h"
#endif
#include "rdd_data_structures_auto.h"
#include "rdp_cpu_ring.h"

xpm_common_cfg_t xpm_common_cfg;
ddr_token_info_t *ddr_token_info;
bdmf_phys_addr_t ddr_token_info_phy_addr;
extern dpi_params_t *p_dpi_cfg;
#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
atomic64_t num_of_xpm_buffers_to_free;
bdmf_timer_t bufmng_release_timer;

static void _bufmng_wakeup_timer_task(bdmf_timer_t *timer, unsigned long priv)
{
    uint64_t num_of_buffers = ATOMIC_LEVEL64_READ(&num_of_xpm_buffers_to_free);

    if (num_of_buffers)
    {
        rdp_reset_xpm_buffer_coalesing_num();
        rdp_runner_cpu_task_wakeup(get_runner_idx(CPU_RINGS_FPM_REFILL_CORE_NUMBER), CPU_FPM_BUFMNG_RELEASE_TASK);
    }
}

uint64_t bufmng_free_req_cnt_phys_addr;
budget_mngr_t *bufmng_free_req_cnt;
#ifndef CONFIG_BCM_CACHE_COHERENCY
#if defined(__KERNEL__)
bdmf_fastlock budget_cntr_lock = __SPIN_LOCK_INITIALIZER(budget_cntr_lock);
#else
bdmf_fastlock budget_cntr_lock =  __BDMF_SIMPLE_MUTEX_INITIALIZER(budget_cntr_lock);
#endif
#endif
#endif


/* The driver uses division to obtain the buffer index from the address that can go as high as 512MB.
 * It thus requires higher precision than the FW because the FW only divides the packet's length.
 * I.e., for the FW's 0xCCCD value and high addresses the division will be incorrect so the driver uses
 * 0xCCCCCCCD value instead with a higher shift. Take care to use uint64_t for multiplication to avoid overflow.
 *
 * Note that this is used instead of do_div() since despite being driver it is still fast path (per packet basis).
 */
static void _drv_xpm_configure_division_factors(uint32_t buf_size)
{
    switch (buf_size)
    {
    case FPM_BUF_SIZE_256:
        xpm_common_cfg.inv_mant = 1;
        xpm_common_cfg.inv_exp = 8;           /* divide by 256 */
        break;

    case FPM_BUF_SIZE_512:
        xpm_common_cfg.inv_mant = 1;
        xpm_common_cfg.inv_exp = 9;           /* divide by 512 */
        break;

    case FPM_BUF_SIZE_1K:
        xpm_common_cfg.inv_mant = 1;
        xpm_common_cfg.inv_exp = 10;          /* divide by 1024 */
        break;

    case FPM_BUF_SIZE_2K:
        xpm_common_cfg.inv_mant = 1;
        xpm_common_cfg.inv_exp = 11;          /* divide by 2048 */
        break;

    case FPM_BUF_SIZE_320:
        xpm_common_cfg.inv_mant = 0xCCCCCCCD;
        xpm_common_cfg.inv_exp = 40;          /* divide by 320 */
        break;

    case FPM_BUF_SIZE_640:
        xpm_common_cfg.inv_mant = 0xCCCCCCCD;
        xpm_common_cfg.inv_exp = 41;          /* divide by 640 */
        break;

    case FPM_BUF_SIZE_1280:
        xpm_common_cfg.inv_mant = 0xCCCCCCCD;
        xpm_common_cfg.inv_exp = 42;          /* divide by 1280 */
        break;

    case FPM_BUF_SIZE_2560:
        xpm_common_cfg.inv_mant = 0xCCCCCCCD;     
        xpm_common_cfg.inv_exp = 43;          /* divide by 2560 */
        break;

    default:
        BDMF_TRACE_ERR("Unsupported FPM buffer size %d", buf_size);
    }
}

void drv_xpm_common_init(void *virt_base, uintptr_t phys_base, uint32_t buf_size,
                         uint32_t num_of_token, uint32_t pool_memory_size)
{
    bdmf_phys_addr_t phy_addr;
    uint32_t i;

    xpm_common_cfg.virt_base = virt_base;
    xpm_common_cfg.phys_base = phys_base;
    xpm_common_cfg.buf_size = buf_size;
    xpm_common_cfg.num_of_token = num_of_token;
    xpm_common_cfg.pool_memory_size = pool_memory_size;
    xpm_common_cfg.virt_end = (void *)((uint8_t *)virt_base + num_of_token * buf_size - 1);
    _drv_xpm_configure_division_factors(xpm_common_cfg.buf_size);

    xpm_common_cfg.pool_size[0] = 8;
    xpm_common_cfg.pool_size[1] = 4;
    xpm_common_cfg.pool_size[2] = 2;
    xpm_common_cfg.pool_size[3] = 1;

    ddr_token_info = (ddr_token_info_t *)rdp_mm_aligned_alloc(sizeof(ddr_token_info_t) * num_of_token, &phy_addr);
    BUG_ON(!ddr_token_info);

    ddr_token_info_phy_addr = phy_addr;

    for (i = 0; i < num_of_token; i++)
    {
        drv_xpm_ddr_token_info_clear(i);
    }

    bdmf_trace("XPM driver: virt base 0x%px; phys base 0x%llx, buffer size %d, "
              "token_info@ virt:0x%px, phy:0x%x\n", virt_base, (unsigned long long)phys_base,
             buf_size, ddr_token_info, (uint32_t)ddr_token_info_phy_addr);
    bdmf_trace("XPM driver: num_of_token %d virt_end 0x%px\n", num_of_token, xpm_common_cfg.virt_end);
#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
    {
        /* First object created */

        bufmng_free_req_cnt = (budget_mngr_t *)rdp_mm_aligned_alloc((FPM_MAX_NUM_OF_CPU_BUFMGT_GROUPS * sizeof(budget_mngr_t)), &phy_addr);
        bufmng_free_req_cnt_phys_addr = phy_addr;
        if (!bufmng_free_req_cnt)
        {
            BDMF_TRACE_ERR("Failed to allocate bufmgt array for ring\n");
            return;
        }
        memset(bufmng_free_req_cnt, 0, sizeof(budget_mngr_t) * FPM_MAX_NUM_OF_CPU_BUFMGT_GROUPS);
        WMB();

    }
    bdmf_timer_init(&bufmng_release_timer, _bufmng_wakeup_timer_task, 0);
#endif
}

void drv_xpm_common_exit(void)
{
    rdp_mm_aligned_free((void *)NONCACHE_TO_CACHE(ddr_token_info), sizeof(ddr_token_info_t) * xpm_common_cfg.num_of_token);

#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
    if (bufmng_free_req_cnt)
    {
        rdp_mm_aligned_free((void *)NONCACHE_TO_CACHE(bufmng_free_req_cnt),
            FPM_MAX_NUM_OF_CPU_BUFMGT_GROUPS * sizeof(atomic64_t));
        bufmng_free_req_cnt = NULL;
    }
#endif
}

int drv_xpm_common_update_pool_size(int *pool_size_array)
{
    if (pool_size_array == NULL)
        return -1;

    /* TODO, check the pool_size_array is in descending order? */

    xpm_common_cfg.pool_size[0] = pool_size_array[0];
    xpm_common_cfg.pool_size[1] = pool_size_array[1];
    xpm_common_cfg.pool_size[2] = pool_size_array[2];
    xpm_common_cfg.pool_size[3] = pool_size_array[3];

    return 0;
}

int drv_xpm_get_buf_size_by_pool(uint32_t pool_id)
{
    return xpm_common_cfg.buf_size * xpm_common_cfg.pool_size[pool_id];
}

uint32_t drv_xpm_get_num_of_tokens(void)
{
    return xpm_common_cfg.num_of_token;
}

uint32_t drv_xpm_get_num_of_dynamic_tokens(void)
{
    int fpm_tokens_remove_for_mbr = drv_qm_get_number_of_extra_mbr();
    int total_available_tokens;
#if CHIP_VER < RDP_GEN_60
    /* we need 2 PDs for each QM queue plus 16 PDs for prefetch, for each we need 2K bytes. */
    int num_of_bytes_for_dqm_prefetch = 2 * MAX_TX_QUEUES__NUM_OF + 16 * CONST_INT_2K + (p_dpi_cfg->fpm_buf_size-1);
    int num_of_fpms_for_dqm_prefetch = num_of_bytes_for_dqm_prefetch / p_dpi_cfg->fpm_buf_size;

    /* we need 16 bytes (128 bits) for each PD. */
    int num_of_bytes_for_max_num_of_pds_in_qm = CONST_INT_64K * 16 + (p_dpi_cfg->fpm_buf_size-1);
    int num_of_fpms_for_max_num_of_pds_in_qm = num_of_bytes_for_max_num_of_pds_in_qm / p_dpi_cfg->fpm_buf_size;
    int num_of_fpms_for_qm = num_of_fpms_for_dqm_prefetch + num_of_fpms_for_max_num_of_pds_in_qm;
    int total_dynamic_fpm = xpm_common_cfg.num_of_token - num_of_fpms_for_qm;
    total_available_tokens = total_dynamic_fpm - drv_fpm_dqm_extra_fpm_tokens_get() - fpm_tokens_remove_for_mbr;
#else

#if CHIP_VER < RDP_GEN_62
#ifdef RUNNER_MPM_SUPPORT
    uint16_t xon_thld = drv_xpm_xon_thld(p_dpi_cfg->fpm_buf_size);
#else
    uint16_t xon_thld = 0, xoff_thld = 0;

    ag_drv_fpm_pool1_xon_xoff_cfg_get(&xon_thld, &xoff_thld);
    xon_thld = xon_thld * 2;
#endif

    total_available_tokens = xpm_common_cfg.num_of_token - xon_thld - fpm_tokens_remove_for_mbr;
#else /* #if CHIP_VER < RDP_GEN_62 */
    total_available_tokens = xpm_common_cfg.num_of_token - TOTAL_RESERVED_FPM_TOKENS - fpm_tokens_remove_for_mbr;
#endif

#endif

    return total_available_tokens;
}

/* buffer virt/phys address <-> ID conversion APIs */
void *drv_xpm_buffer_id_to_virt(uint32_t xpm_bn)
{
    uint32_t bn = xpm_bn & FPM_INDEX_MASK;

    if (bn >= xpm_common_cfg.num_of_token)
        return NULL;

    return (void *)((uint8_t *)xpm_common_cfg.virt_base + (bn * xpm_common_cfg.buf_size));
}

uintptr_t drv_xpm_buffer_id_to_phys(uint32_t xpm_bn)
{
    uint32_t bn = xpm_bn & FPM_INDEX_MASK;

    if (bn >= xpm_common_cfg.num_of_token)
        return 0;

    return xpm_common_cfg.phys_base + (bn * xpm_common_cfg.buf_size);
}

uint32_t drv_xpm_buffer_phys_to_id(uintptr_t phys_addr)
{
    uint64_t offset = phys_addr - xpm_common_cfg.phys_base;
    ddr_token_info_t *token_info;
    uint32_t buffer_id;

    if (phys_addr < xpm_common_cfg.phys_base)
        return -1;

    /* The maximum address is 512MB i.e. 29 bits and the mantissa is 32 bits so multiply with a 64 bits variable */
    buffer_id = (uint32_t)((offset * xpm_common_cfg.inv_mant) >> xpm_common_cfg.inv_exp);

    if (buffer_id >= xpm_common_cfg.num_of_token)
        return -1;

    token_info = drv_xpm_ddr_token_info_get(buffer_id);
    if (!token_info->is_xpm_valid)
        return -1;

    buffer_id += token_info->pool_id << FPM_POOL_ID_SHIFT;

    return buffer_id;
}

bdmf_error_t drv_xpm_alloc_buffer(uint32_t packet_len, uint32_t *buff_num, uint8_t no_lock)
{
    ddr_token_info_t info = {};
    bdmf_error_t rc = BDMF_ERR_OK;
    uint32_t token_idx;

#ifndef RUNNER_MPM_SUPPORT
    rc = drv_fpm_alloc_buffer(packet_len, buff_num);
#else
    rc = drv_mpm_alloc_buffer(packet_len, buff_num, no_lock);
#endif
    if (rc)
        return rc;

    info.pool_id = *buff_num >> FPM_POOL_ID_SHIFT;
    info.is_xpm_valid = 1;
    info.bufmng_cnt_id = BDMF_INDEX_UNASSIGNED;
    token_idx = *buff_num & FPM_INDEX_MASK;
    drv_xpm_ddr_token_info_set(token_idx, &info);

    return rc;
}

void drv_xpm_copy_from_host_buffer(void *data, uint32_t xpm_bn, uint32_t packet_len, uint16_t offset)
{
    void *xpm_buffer_ptr;

    xpm_buffer_ptr = ((uint8_t *)drv_xpm_buffer_id_to_virt(xpm_bn)) + offset;
    MEMCPY_TO_DDR(xpm_buffer_ptr, data, packet_len);
    /* Order packet writes before publication, regardless of coherency mode. */
    WMB();
#if !defined(RDP_SIM) && defined(CONFIG_BCM_FPM_COHERENCY_EXCLUDE)
    /* MEMCPY_TO_DDR skips flushing when global coherency is enabled. */
    bdmf_fpm_dcache_flush((unsigned long)xpm_buffer_ptr, packet_len);
#endif
}

void drv_xpm_ddr_token_info_set(uint32_t token_idx, ddr_token_info_t *info)
{
    if (unlikely(token_idx >= xpm_common_cfg.num_of_token))
        return;

    memcpy(&ddr_token_info[token_idx], info, sizeof(ddr_token_info_t));
    WMB();
}

int drv_xpm_check_threshold(uint32_t packet_len, int prio)
{
    int rc;
    uint32_t num_of_token = 0;

    /* TODO! convert packet_len to num_of_token, and check the software
     * maintained threshold counter */

    rc = drv_xpm_check_xoff_plat(num_of_token);

    return rc;
}

/* TODO! technically, the below APIs for converting fpm_bufsz to bbh_tx/dma
 * should be placed somewhere else. */
#if CHIP_VER < RDP_GEN_60
void lookup_bbh_tx_bufsz_by_fpm_bufsz(uint32_t *fpm_bufsize, uint8_t *bbh_tx_bufsize)
{
    switch(*fpm_bufsize)
    {
    case FPM_BUF_SIZE_256:
        *bbh_tx_bufsize = BUF_256;
        break;
    case FPM_BUF_SIZE_512:
        *bbh_tx_bufsize = BUF_512;
        break;
    case FPM_BUF_SIZE_1K:
        *bbh_tx_bufsize = BUF_1K;
        break;
    case FPM_BUF_SIZE_2K:
        *bbh_tx_bufsize = BUF_2K;
        break;
    default:
        *bbh_tx_bufsize = BUF_512;
    }

    return;
}

void lookup_dma_bufsz_by_fpm_bufsz(uint32_t *fpm_bufsz, uint8_t* dma_bufsz)
{
    switch (*fpm_bufsz)
    {
    case FPM_BUF_SIZE_256:
        *dma_bufsz = DMA_BUFSIZE_256_320;
        break;
    case FPM_BUF_SIZE_1K:
        *dma_bufsz = DMA_BUFSIZE_1024_1280;
        break;
    case FPM_BUF_SIZE_2K:
        *dma_bufsz = DMA_BUFSIZE_2048_2560;
        break;
    default:
        *dma_bufsz = DMA_BUFSIZE_512_640;
    }
}
#else
/* convert FPM buffer size in bytes to a BBH TX bitmap */
void lookup_bbh_tx_bufsz_by_fpm_bufsz(uint32_t *fpm_bufsize, uint8_t *bbh_tx_bufsize)
{
    switch (*fpm_bufsize)
    {
    case FPM_BASIC_TOKEN_SIZE_256:
        *bbh_tx_bufsize = RDD_BUF_SIZE_0;
        break;
    case FPM_BASIC_TOKEN_SIZE_512:
        *bbh_tx_bufsize = RDD_BUF_SIZE_1;
        break;
    case FPM_BASIC_TOKEN_SIZE_1024:
        *bbh_tx_bufsize = RDD_BUF_SIZE_2;
        break;
    case FPM_BASIC_TOKEN_SIZE_2048:
        *bbh_tx_bufsize = RDD_BUF_SIZE_3;
        break;
    case FPM_BASIC_TOKEN_SIZE_320:
        *bbh_tx_bufsize = RDD_BUF_SIZE_4;
        break;
    case FPM_BASIC_TOKEN_SIZE_640:
        *bbh_tx_bufsize = RDD_BUF_SIZE_5;
        break;
    case FPM_BASIC_TOKEN_SIZE_1280:
        *bbh_tx_bufsize = RDD_BUF_SIZE_6;
        break;
    case FPM_BASIC_TOKEN_SIZE_2560:
        *bbh_tx_bufsize = RDD_BUF_SIZE_7;
        break;
    default:
        *bbh_tx_bufsize = RDD_BUF_SIZE_DEFAULT;
    }

    return;
}

/* convert FPM buffer size in bytes to a DMA buffer size index (only four options are supported) */
void lookup_dma_bufsz_by_fpm_bufsz(uint32_t *fpm_bufsz, uint8_t* dma_bufsz)
{
    switch (*fpm_bufsz)
    {
    case FPM_BASIC_TOKEN_SIZE_256:
    case FPM_BASIC_TOKEN_SIZE_320:
        *dma_bufsz = DMA_BUFSIZE_256_320;
        break;
    case FPM_BASIC_TOKEN_SIZE_1024:
    case FPM_BASIC_TOKEN_SIZE_1280:
        *dma_bufsz = DMA_BUFSIZE_1024_1280;
        break;
    case FPM_BASIC_TOKEN_SIZE_2048:
    case FPM_BASIC_TOKEN_SIZE_2560:
        *dma_bufsz = DMA_BUFSIZE_2048_2560;
        break;
    default:
        *dma_bufsz = DMA_BUFSIZE_512_640;
    }
}

/* convert numbering:                     0..7 that stands for 256, ..., 2048, 320, ...2560.
 * to fpm_prefetch_pool_size numbering:   0..3 that stands for 256/320, 512/640, 1024/1280, 2048/2560.
 */
uint32_t lookup_short_fpm_buf_size(uint32_t long_fpm_buf_size)
{
#if (CHIP_VER < RDP_GEN_100)
    if (p_dpi_cfg->fpm_buf_size_mode)
    {
        return long_fpm_buf_size - RDD_BUF_SIZE_4;
    }
#endif

    return long_fpm_buf_size;
}

#endif

static uint16_t _get_max_agg_bytes(void)
{
#if (CHIP_VER >= RDP_GEN_100)
    uint16_t max_agg_bytes, min_agg_pkt_size;
    uint8_t max_agg_pkts;

    ag_drv_qm_global_cfg_aggregation_ctrl_get(&max_agg_bytes, &max_agg_pkts, &min_agg_pkt_size);
    return max_agg_bytes;
#elif (CHIP_VER >= RDP_GEN_60)
    qm_global_cfg_aggregation_ctrl global_cfg_aggregation_ctrl = {};

    ag_drv_qm_global_cfg_aggregation_ctrl_get(&global_cfg_aggregation_ctrl);
    return global_cfg_aggregation_ctrl.max_agg_bytes;
#else
    uint16_t max_agg_bytes;
    uint8_t max_agg_pkts;

    ag_drv_qm_global_cfg_aggregation_ctrl_get(&max_agg_bytes, &max_agg_pkts);
    return max_agg_bytes;
#endif
}

void drv_xpm_get_rdp_fpm_resource(rdp_fpm_resources_t *resources)
{
    resources->fpm_pool_memory_size = xpm_common_cfg.pool_memory_size;
    resources->fpm_buf_size = xpm_common_cfg.buf_size;
    resources->hardware_supported_total_fpm_tokens = TOTAL_FPM_TOKENS;
    resources->configured_total_fpm_tokens = xpm_common_cfg.num_of_token;
    resources->fpm_pool_configuration = (xpm_common_cfg.pool_size[3] << 24) |
                (xpm_common_cfg.pool_size[2] << 16) |
                (xpm_common_cfg.pool_size[1] << 8) |
                xpm_common_cfg.pool_size[0];
    resources->max_agg_bytes = _get_max_agg_bytes();
}

#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)

static void __drv_xpm_buf_cnt_req_init_fw(void)
{
    uint32_t i, addr_l, addr_h;

    BUG_ON(!bufmng_free_req_cnt);

    __rdp_prepare_ptr_address_phys((uintptr_t)(bufmng_free_req_cnt_phys_addr), &addr_l, &addr_h);

    RDD_FPM_RING_BUFMNG_CNT_FREE_CNT_REQ_ADDR_LOW_WRITE_G(addr_l, RDD_FPM_RING_BUFMGT_CNT_TABLE_ADDRESS_ARR, 0);
    RDD_FPM_RING_BUFMNG_CNT_FREE_CNT_REQ_ADDR_HIGH_WRITE_G(addr_h, RDD_FPM_RING_BUFMGT_CNT_TABLE_ADDRESS_ARR, 0);


    for (i = 0; i < RDD_FPM_RING_BUFMNG_CNT_FREE_CNT_REQ_NUMBER; i++)
    {
        RDD_FPM_RING_BUFMNG_CNT_FREE_CNT_REQ_WRITE_G(0, RDD_FPM_RING_BUFMGT_CNT_TABLE_ADDRESS_ARR, 0, i);
        RDD_FPM_RING_BUFMNG_CNT_FREE_CNT_DONE_WRITE_G(0, RDD_FPM_RING_BUFMGT_CNT_TABLE_ADDRESS_ARR, 0, i);
    }
}

void drv_xpm_print_packet_from_token_idx(bdmf_session_handle session, uint32_t token_idx, uint32_t offset)
{
    void *buf_p;

    if (token_idx > xpm_common_cfg.num_of_token)
    {
        bdmf_session_print(session, "invalid token index %d, maximal allowed %d\n", token_idx, xpm_common_cfg.num_of_token - 1);
        return;
    }
    buf_p = drv_xpm_buffer_id_to_virt(token_idx);
    buf_p = (void *)((uint8_t *)buf_p + offset);
    bdmf_dcache_inv((unsigned long)buf_p, 128);
    bdmf_session_hexdump(session, buf_p, 0, 128);
    bdmf_msleep(1000);
    bdmf_session_print(session, "========== PACKET DATA 128 bytes end =======\n");
}
#endif

void drv_xpm_bufmng_db_reset(void)
{
#if defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
    int i;
    uint8_t init_value = (uint8_t)BDMF_INDEX_UNASSIGNED;

    __drv_xpm_buf_cnt_req_init_fw(); /*init FPM address table in SRAM */
    for (i = 0; i < BUF_MNG_CPU_VPORTS_LOW_HIGH_PRIO_NUM; i++)
    {
        RDD_BUFMNG_DESCRIPTOR_ENTRY_BUFMNG_DROP_CNTR_IDX_WRITE_G(init_value, RDD_BUFMNG_DESCRIPTOR_TABLE_ADDRESS_ARR, i);
        RDD_BUFMNG_DESCRIPTOR_ENTRY_BUFMNG_IDX_WRITE_G(init_value, RDD_BUFMNG_DESCRIPTOR_TABLE_ADDRESS_ARR, i);
    }
#endif
}

