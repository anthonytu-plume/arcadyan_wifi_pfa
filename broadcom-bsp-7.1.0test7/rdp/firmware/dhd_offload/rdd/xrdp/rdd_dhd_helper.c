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
#include "rdd_ag_dhd_tx_post.h"
#include "rdd_dhd_helper.h"
#include "rdp_drv_dhd.h"
#include "data_path_init.h"
#include "rdp_drv_xpm.h"
#include "rdd_init.h"

#include "bp3_license.h"

#define LKP_NUM_OF_ENTRIES 16
DHD_HW_CONFIGURATION_STRUCT g_dhd_hw_config = {};

rdd_dhd_rx_post_ring_t g_dhd_rx_post_ring_priv[RDPA_MAX_DHD_OFFL_RADIOS] = {};
rdd_dhd_complete_ring_priv_t g_dhd_complete_priv[RDPA_MAX_DHD_OFFL_RADIOS] = {};
extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);
extern FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;

DHD_RADIO_CONFIG_STRUCT g_dhd_radio_config[RDPA_MAX_DHD_OFFL_RADIOS] = {};
int flow_ring_format[RDPA_MAX_DHD_OFFL_RADIOS];

int tx_cmpl_ext[RDPA_MAX_DHD_OFFL_RADIOS];
uint32_t g_dhd_tx_post_mgmt_arr_entry_count[RDPA_MAX_DHD_OFFL_RADIOS] = {0};
void *g_dhd_tx_post_mgmt_fr_base_ptr[RDPA_MAX_DHD_OFFL_RADIOS] = {NULL};
uintptr_t backup_fifo_radio_base_addr[RDPA_MAX_DHD_OFFL_RADIOS] = {0};
uintptr_t backup_index_fifo_base_addr[RDPA_MAX_DHD_OFFL_RADIOS] = {0};

uint8_t tx_post_ptr_size[RDPA_MAX_DHD_OFFL_RADIOS] = {0};
uint16_t *tx_post_wr_idx_base_addr[RDPA_MAX_DHD_OFFL_RADIOS] = {NULL};    /* base address for shared wr_idx (between dongle and runner) */
uint16_t *tx_post_rd_idx_base_addr[RDPA_MAX_DHD_OFFL_RADIOS] = {NULL};    /* base address for shared rd_idx (between dongle and runner) */

/* Initialize entry in RxPost ring or template in SRAM with default and given parameters */
void rdd_rx_post_descr_init(uint32_t radio_idx, uint8_t *descr_ptr, uint32_t fpm_buffer_number)
{
    uint32_t req_id;
    uint64_t data_buf_ptr;
    uint64_t fpm_base_ptr;
    uint32_t addr_hi, addr_lo;

    req_id = fpm_buffer_number | (1<<DHD_RX_POST_VALID_REQ_ID_OFFSET);
    fpm_base_ptr = g_fpm_hw_cfg.fpm_base_low + ((uint64_t)g_fpm_hw_cfg.fpm_base_high << 32);

    data_buf_ptr = fpm_base_ptr + (fpm_buffer_number * g_fpm_hw_cfg.fpm_token_size);

    /* HWSPC use buffer base address */
    if  (flow_ring_format[radio_idx] != FR_FORMAT_WI_HWSPC)
    {
        data_buf_ptr += g_dhd_radio_config[radio_idx].rx_headroom;
    }

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, data_buf_ptr);

    /* 40 bits physical address */
    addr_lo = __swap4bytes(addr_lo);
    addr_hi = __swap4bytes((addr_hi & 0xff));

    switch (flow_ring_format[radio_idx])
    {
        case FR_FORMAT_WI_CWI32: /* Compact Work Item with 32b haddr */
        {
            RDD_DHD_RX_POST_DESCRIPTOR_CWI32_REQUEST_ID_WRITE_DDR_H(req_id, descr_ptr);
            RDD_DHD_RX_POST_DESCRIPTOR_CWI32_DATA_BUF_ADDR_LOW_WRITE_DDR_H(addr_lo, descr_ptr);
            break;
        }

        case FR_FORMAT_WI_HWSPC: /* HWSPC Compact Work Item */
        {
            RDD_DHD_RX_POST_DESCRIPTOR_HWSPC_REQUEST_ID_WRITE_DDR_H(req_id, descr_ptr);
            RDD_DHD_RX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_LOW_WRITE_DDR_H(addr_lo, descr_ptr);
            RDD_DHD_RX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_HIGH_WRITE_DDR_H(addr_hi, descr_ptr);
            break;
        }

        default:
        {
            bdmf_trace("ERROR: flow ring format: %d not supported\n", flow_ring_format[radio_idx]);

            BUG();
        }
    } /* switch item_type */
}

void rdd_dhd_helper_aqm_params_set(uint32_t radio_idx, uint8_t enable, uint8_t period, uint16_t target, uint16_t alpha, uint16_t beta)
{
#ifdef XRDP_WLAN_AQM
    if (enable && (bcm_license_check(BP3_FEATURE_WLAN_AQM) <= 0))
    {
        BDMF_TRACE_NOTE("WLAN PI2 support for radio: %d was disabled - no valid license found\n", radio_idx);
        enable = 0;
    }
    /* target_delay, alpha_coeff, beta_coeff: Q8.8  */
    RDD_DHD_POST_COMMON_RADIO_ENTRY_AQM_ENABLE_WRITE_G(enable, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_UPDATE_PERIOD_WRITE_G(period, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TARGET_DELAY_WRITE_G(target, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_ALPHA_COEFF_WRITE_G(alpha, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BETA_COEFF_WRITE_G(beta, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif
}

void rdd_dhd_helper_aqm_params_get(uint32_t radio_idx, uint8_t *enable, uint8_t *period, uint16_t *target, uint16_t *alpha, uint16_t *beta)
{
#ifdef XRDP_WLAN_AQM
    /* target_delay, alpha_coeff, beta_coeff: Q8.8  */
    RDD_DHD_POST_COMMON_RADIO_ENTRY_AQM_ENABLE_READ_G(*enable, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_UPDATE_PERIOD_READ_G(*period, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TARGET_DELAY_READ_G(*target, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_ALPHA_COEFF_READ_G(*alpha, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BETA_COEFF_READ_G(*beta, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif
}

void rdd_dhd_helper_l4s_params_set(uint32_t radio_idx, uint8_t enable, uint8_t l4s_weight, uint8_t classic_weight,
                                   uint8_t l_mark_threshold, uint8_t coupling_factor)
{
#ifdef XRDP_WLAN_L4S
    if (enable && (bcm_license_check(BP3_FEATURE_WLAN_AQM) <= 0))
    {
        BDMF_TRACE_NOTE("WLAN L4S support for radio: %d was disabled - no valid license found\n", radio_idx);
        enable = 0;
    }
    RDD_DHD_POST_COMMON_RADIO_ENTRY_L4S_ENABLE_WRITE_G(enable, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_L4S_WEIGHT_WRITE_G(l4s_weight, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_CLASSIC_WEIGHT_WRITE_G(classic_weight, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_L_MARK_THRESHOLD_WRITE_G(l_mark_threshold, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COUPLING_FACTOR_WRITE_G(coupling_factor, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif
}

void rdd_dhd_helper_l4s_params_get(uint32_t radio_idx, uint8_t *enable, uint8_t *l4s_weight, uint8_t *classic_weight,
                                   uint8_t *l_mark_threshold, uint8_t *coupling_factor)
{
#ifdef XRDP_WLAN_L4S
    RDD_DHD_POST_COMMON_RADIO_ENTRY_L4S_ENABLE_READ_G(*enable, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_L4S_WEIGHT_READ_G(*l4s_weight, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_CLASSIC_WEIGHT_READ_G(*classic_weight, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_L_MARK_THRESHOLD_READ_G(*l_mark_threshold, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COUPLING_FACTOR_READ_G(*coupling_factor, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif
}

/* Set timer for packet aggregation and awake dhd timer task */
static int rdd_dhd_helper_aggregation_timer_set(uint8_t th)
{
    RDD_BTRACE("th = %d\n", th);

    RDD_DHD_HW_CONFIGURATION_AGGR_TIMER_PERIOD_WRITE_G(th*100, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    WMB();
    /* wakeup timer task  */
    return ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(dhd_tx_post_runner_image), DHD_TIMER_THREAD_NUMBER);
}


/* Initialize DHD helper object */
int rdd_dhd_hlp_cfg(uint32_t radio_idx, rdpa_dhd_init_cfg_t *init_cfg, int enable)
{
    uint32_t i;
    bdmf_phys_addr_t phys_address;
    uint32_t addr_hi, addr_lo;
    uint32_t rw_index_sz, db_idx;

#ifdef DHD_LEGACY_BQ_MEM
    uintptr_t backup_fifo_base_addr;
    uint32_t bq_num_of_entries, bq_pool_total_size, bq_db_idx;
#endif

    uint16_t rx_post_ring_size, rx_cmpl_ring_size, tx_cmpl_ring_size, idma_group_shift, idma_num_of_groups;
#ifndef RDP_SIM
    uint16_t frg_id;
#endif

    RDD_BTRACE("radio_idx = %d, init_cfg = %px, enable = %d\n", radio_idx, init_cfg, enable);

    if (!enable)
    {
        tx_post_wr_idx_base_addr[radio_idx] = NULL;
        tx_post_rd_idx_base_addr[radio_idx] = NULL;
        g_dhd_rx_post_ring_priv[radio_idx].ring_base = NULL;
        g_dhd_complete_priv[radio_idx].tx_cmpl_ring_base = NULL;
        g_dhd_complete_priv[radio_idx].rx_cmpl_ring_base = NULL;

        /* Teardown: zero Runner-SRAM ring/idx/doorbell pointers set on enable so a late dongle wakeup cannot DMA via stale (freed) DDR addresses */
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_RD_IDX_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_RD_IDX_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_WR_IDX_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_WR_IDX_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_RD_IDX_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_RD_IDX_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_WR_IDX_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_WR_IDX_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_BASE_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_BASE_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_RD_IDX_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_RD_IDX_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_WR_IDX_PTR_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_WR_IDX_PTR_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_POST_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_POST_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

        /* DHD disabled for this radio => Re-calculate FPM  budget */
        p_dpi_cfg->num_of_dhd_radios--;
        p_dpi_cfg->dhd_rsv_tokens[radio_idx] = 0;
        return update_fpm_budget();
    }

#if RDPA_MAX_DHD_OFFL_RADIOS != RDPA_MAX_CONCUR_OFFL_RADIOS
    if ((g_dhd_hw_config.offload_config != 0) && (radio_idx == 0))
    {
        /* for limited platforms configuration !=0 radio 0 not supported */
        bdmf_trace("radio_idx=0 not supported for configration: %d\n", g_dhd_hw_config.offload_config);
        return BDMF_ERR_NOT_SUPPORTED;
    }
#endif

    rx_post_ring_size = init_cfg->rx_post_ring_size ? init_cfg->rx_post_ring_size : DHD_RX_POST_FLOW_RING_SIZE;
    rx_cmpl_ring_size = init_cfg->rx_cmpl_ring_size ? init_cfg->rx_cmpl_ring_size : DHD_RX_COMPLETE_FLOW_RING_SIZE;
    tx_cmpl_ring_size = init_cfg->tx_cmpl_ring_size ? init_cfg->tx_cmpl_ring_size : DHD_TX_COMPLETE_FLOW_RING_SIZE;

    if ((((rx_post_ring_size - 1) & rx_post_ring_size) != 0) ||
        (((rx_cmpl_ring_size - 1) & rx_cmpl_ring_size) != 0) ||
        (((tx_cmpl_ring_size - 1) & tx_cmpl_ring_size) != 0))
    {
        bdmf_trace("DHD ring sizes must be a power of 2 (rx_post=%d, rx_cmpl=%d, tx_cmpl=%d)\n",
                   rx_post_ring_size, rx_cmpl_ring_size, tx_cmpl_ring_size);
        return BDMF_ERR_PARM;
    }

#if !defined(RDP_SIM)
    if ((init_cfg->rx_post_flow_ring_base_addr && !init_cfg->rx_post_flow_ring_base_phys_addr) ||
        (init_cfg->rx_complete_flow_ring_base_addr && !init_cfg->rx_complete_flow_ring_base_phys_addr) ||
        (init_cfg->tx_complete_flow_ring_base_addr && !init_cfg->tx_complete_flow_ring_base_phys_addr))
    {
        bdmf_trace("DHD flow ring physical address missing (rx_post=%llx, rx_cmpl=%llx, tx_cmpl=%llx)\n",
                   (unsigned long long)init_cfg->rx_post_flow_ring_base_phys_addr,
                   (unsigned long long)init_cfg->rx_complete_flow_ring_base_phys_addr,
                   (unsigned long long)init_cfg->tx_complete_flow_ring_base_phys_addr);
        return BDMF_ERR_PARM;
    }
#endif

    db_idx = rdd_dhd_helper_get_db_idx(radio_idx);

    /* Invalidate lkp entries for specific radio */
    for (i = LKP_NUM_OF_ENTRIES*db_idx; i < (LKP_NUM_OF_ENTRIES*db_idx) + LKP_NUM_OF_ENTRIES; i++)
    {
        RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_INVALID_WRITE_G(1 , RDD_DHD_FLOW_RING_CACHE_LKP_TABLE_ADDRESS_ARR, i);
    }

    RDD_DHD_POST_COMMON_RADIO_ENTRY_CACHE_CTX_NEXT_WRITE_IDX_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#if defined(RDP_UFC)
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_COALESCE_COUNT_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif

#ifdef DHD_LEGACY_BQ_MEM

    /* backup queue configuration */
    if (RDD_DHD_BACKUP_QUEUE_MEM_SIZE == 0)
    {
        bdmf_trace("RDD_DHD_BACKUP_QUEUE_MEM_SIZE memsize set to ZERO\n");
        return BDMF_ERR_INTERNAL;
    }
    /* natc_mem_end_addr - marks end of NATC memory, backup queue starts right after it */
    /* need another 1.1 M per each supported radio*/
    if (natc_mem_available_size < RDD_DHD_BACKUP_QUEUE_MEM_SIZE)
    {
        bdmf_trace("cant allocate backup queue, not available DDR memory\n");
        return BDMF_ERR_NOMEM;
    }

    bq_num_of_entries = BACKUP_INDEX_FIFO_SIZE;
    bq_pool_total_size = BACKUP_QUEUE_SIZE_BYTES;

    if (natc_mem_available_size > RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT)
    {
        /* select extended BQ size if enough memory allocated */
        bq_num_of_entries = BACKUP_INDEX_FIFO_SIZE_EXT;
        bq_pool_total_size = BACKUP_QUEUE_SIZE_BYTES_EXT;
    }

    bq_db_idx = radio_idx;
#if RDPA_MAX_DHD_OFFL_RADIOS != RDPA_MAX_CONCUR_OFFL_RADIOS
    if (g_dhd_hw_config.offload_config != 0)
    {
        /* radio_idx > 0, save radio_idx[0] BQ memory  */
        bq_db_idx = radio_idx - 1;
    }
#endif

    RDD_DHD_POST_COMMON_RADIO_ENTRY_BQ_NUM_ENTRIES_WRITE_G(bq_num_of_entries, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    backup_fifo_base_addr = (((uintptr_t)natc_mem_end_addr + 0x1000) & ~0xfff);

    backup_fifo_radio_base_addr[bq_db_idx] = backup_fifo_base_addr + ((bq_num_of_entries + 1)*sizeof(DHD_BACKUP_ENTRY_STRUCT)*bq_db_idx);
    phys_address = (bdmf_phys_addr_t)RDD_RSV_VIRT_TO_PHYS(p_dpi_cfg->rdp_ddr_rnr_tables_base_virt,
        p_dpi_cfg->rdp_ddr_rnr_tables_base_phys, (void *)backup_fifo_radio_base_addr[bq_db_idx]);

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BACKUP_BASE_LOW_WRITE_G(addr_lo, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BACKUP_BASE_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    bdmf_trace("\nBackup queue configuration:\n");
    bdmf_trace("========================================\n");
    bdmf_trace("Pool Size = %d, Base virt address = %px, physical address = %px\n", bq_num_of_entries, (void *)backup_fifo_radio_base_addr[bq_db_idx], (void *)phys_address);

    /* backup queue indexes configuration and fifo fill rounding up to nearest 0x1000 for debug*/
    backup_index_fifo_base_addr[bq_db_idx] = ((backup_fifo_base_addr + bq_pool_total_size +
                                               bq_num_of_entries*sizeof(uint16_t)*bq_db_idx + 0x1000*(bq_db_idx+1)) & ~0xfff);
    phys_address = (bdmf_phys_addr_t)RDD_RSV_VIRT_TO_PHYS(p_dpi_cfg->rdp_ddr_rnr_tables_base_virt,
            p_dpi_cfg->rdp_ddr_rnr_tables_base_phys, (void *)backup_index_fifo_base_addr[bq_db_idx]);

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BACKUP_INDEX_FIFO_BASE_LOW_WRITE_G(addr_lo, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BACKUP_INDEX_FIFO_BASE_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    bdmf_trace("Index fifo virt address = %px, physical address = %px\n", (void *)backup_index_fifo_base_addr[bq_db_idx], (void *)phys_address);

    /* fill index fifo , 0 = invalid index*/
    for (i = 0; i < bq_num_of_entries; i++)
    {
        *((uint16_t *)backup_index_fifo_base_addr[bq_db_idx] + i) = __swap2bytes(i + 1);
    }

    /* set wr_idx to last entry so cache will be refilled at first read */
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BACKUP_CACHE_IDX_WRITE_G(RDD_DHD_BACKUP_IDX_CACHE_TABLE_INDEXES_NUMBER, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BACKUP_RD_IDX_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_BACKUP_WR_IDX_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif

    for (i = 0; i < RDD_DHD_POST_COMMON_RADIO_ENTRY_DOORBELL_COUNTERS_NUMBER; i++)
    {
        RDD_DHD_POST_COMMON_RADIO_ENTRY_DOORBELL_COUNTERS_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx, i);
    }

#ifdef RDP_SIM
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_MAX_COUNT_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_TIMEOUT_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#else
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_MAX_COUNT_WRITE_G(64, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_TIMEOUT_WRITE_G(1, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif

    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_TIMEOUT_CNTR_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    /* FR adresses */
    phys_address = (bdmf_phys_addr_t)init_cfg->rx_post_flow_ring_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_BASE_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_BASE_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);


    phys_address = (bdmf_phys_addr_t)init_cfg->rx_complete_flow_ring_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);


    phys_address = (bdmf_phys_addr_t)init_cfg->tx_complete_flow_ring_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);


    phys_address = (bdmf_phys_addr_t)init_cfg->tx_post_mgmt_arr_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_POST_MGMT_FR_BASE_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_POST_MGMT_FR_BASE_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    if (init_cfg->hbqd_mode == 0)
    {
        rw_index_sz = sizeof(uint16_t);
    }
    else
    {
        rw_index_sz = sizeof(uint32_t);
    }

    /* R2D indexies */
    /* rx_post indexes always at index 1 */
    phys_address = (bdmf_phys_addr_t) (((uintptr_t)init_cfg->r2d_wr_arr_base_phys_addr + rw_index_sz));
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_WR_IDX_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_WR_IDX_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    phys_address = (bdmf_phys_addr_t) (((uintptr_t)init_cfg->r2d_rd_arr_base_phys_addr + rw_index_sz));
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_RD_IDX_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_RD_IDX_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    phys_address = (bdmf_phys_addr_t) init_cfg->r2d_wr_arr_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_POST_FR_WR_IDX_BASE_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_POST_FR_WR_IDX_BASE_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    phys_address = (bdmf_phys_addr_t) init_cfg->r2d_rd_arr_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_POST_FR_RD_IDX_BASE_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_TX_POST_FR_RD_IDX_BASE_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    /* D2R indexies */
    /* rx_complete indexes always at index 1 */
    phys_address = (bdmf_phys_addr_t) ((uintptr_t)init_cfg->d2r_wr_arr_base_phys_addr + rw_index_sz);
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_WR_IDX_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_WR_IDX_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    phys_address = (bdmf_phys_addr_t) ((uintptr_t)init_cfg->d2r_rd_arr_base_phys_addr + rw_index_sz);
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_RD_IDX_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_RD_IDX_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    phys_address = (bdmf_phys_addr_t) init_cfg->d2r_wr_arr_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_WR_IDX_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_WR_IDX_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    phys_address = (bdmf_phys_addr_t) init_cfg->d2r_rd_arr_base_phys_addr;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_RD_IDX_PTR_LOW_WRITE_G(addr_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_RD_IDX_PTR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    g_dhd_radio_config[radio_idx].fr_format = init_cfg->flow_ring_format  & RDPA_DHD_FLOWRING_FORMAT_MASK;
    if (rdd_dhd_set_radio_cfg_db(radio_idx, init_cfg->rx_data_offset))
    {
        return BDMF_ERR_INTERNAL;
    }

    g_dhd_rx_post_ring_priv[radio_idx].ring_base = (uint8_t *)init_cfg->rx_post_flow_ring_base_addr;
    g_dhd_rx_post_ring_priv[radio_idx].wr_idx_addr = (uint16_t *)((uintptr_t)init_cfg->r2d_wr_arr_base_addr + rw_index_sz);
    g_dhd_rx_post_ring_priv[radio_idx].rd_idx_addr = (uint16_t *)((uintptr_t)init_cfg->r2d_rd_arr_base_addr + rw_index_sz);
    g_dhd_rx_post_ring_priv[radio_idx].ring_size = rx_post_ring_size;

    g_dhd_complete_priv[radio_idx].tx_rd_idx_addr = (uint16_t *)((uintptr_t)init_cfg->d2r_rd_arr_base_addr);
    g_dhd_complete_priv[radio_idx].rx_rd_idx_addr = (uint16_t *)((uintptr_t)init_cfg->d2r_rd_arr_base_addr + rw_index_sz);
    g_dhd_complete_priv[radio_idx].tx_cmpl_ring_size = tx_cmpl_ring_size;
    g_dhd_complete_priv[radio_idx].rx_cmpl_ring_size = rx_cmpl_ring_size;
    g_dhd_complete_priv[radio_idx].tx_cmpl_ring_base = init_cfg->tx_complete_flow_ring_base_addr;
    g_dhd_complete_priv[radio_idx].rx_cmpl_ring_base = init_cfg->rx_complete_flow_ring_base_addr;

    /* Update RX_post WR index both in SRAM and DDR. No need doorbell DHD that there are buffers available in RX Post.*/
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_WR_IDX_WRITE_G(
        __swap2bytes(g_dhd_rx_post_ring_priv[radio_idx].ring_size - 1), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    /* direct interrupt to dongle */
    RDD_DHD_POST_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(init_cfg->dongle_wakeup_register, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

#ifdef RDPA_DHD_HELPER_FEATURE_HWA_WAKEUP_SUPPORT
    RDD_DHD_POST_COMMON_RADIO_ENTRY_IDMA_ACTIVE_WRITE_G(init_cfg->dongle_wakeup_hwa, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_IDMA_ACTIVE_WRITE_G(init_cfg->dongle_wakeup_hwa, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(init_cfg->dongle_wakeup_register_2, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#else
    RDD_DHD_POST_COMMON_RADIO_ENTRY_IDMA_ACTIVE_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_IDMA_ACTIVE_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(init_cfg->dongle_wakeup_register, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
#endif

    /* Reset the rest of the fields */
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_RD_IDX_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_WR_IDX_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_RD_IDX_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_WR_IDX_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    RDD_DHD_POST_COMMON_RADIO_ENTRY_ADD_LLCSNAP_HEADER_WRITE_G(init_cfg->add_llcsnap_header, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_PCIE_ADDR_FORMAT_WRITE_G(init_cfg->radio_cap.pcie_addr_format, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    RDD_DHD_POST_COMMON_RADIO_ENTRY_FLOW_RING_FORMAT_WRITE_G(init_cfg->flow_ring_format  & RDPA_DHD_FLOWRING_FORMAT_MASK,
                                                             RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_FLOW_RING_FORMAT_WRITE_G(init_cfg->flow_ring_format & RDPA_DHD_FLOWRING_FORMAT_MASK,
                                                                 RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_CMPL_EXT_WI_WRITE_G((init_cfg->flow_ring_format & RDPA_DHD_FLOWRING_FORMAT_EXT) ? 1 : 0,
                                                               RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    g_dhd_tx_post_mgmt_fr_base_ptr[radio_idx] = (void *)init_cfg->tx_post_mgmt_arr_base_addr;
    g_dhd_tx_post_mgmt_arr_entry_count[radio_idx] = init_cfg->tx_post_mgmt_arr_entry_count;

    if (init_cfg->idma_group_shift == 0)
    {
        /* Legacy mode */
        if (init_cfg->hbqd_mode)
        {
            /* each iDMA group 16 FRs (2^4) */
            idma_group_shift = 4;
        }
        else
        {
            /* each iDMA group 32 FRs (2^6) */
            idma_group_shift = 5;
        }
    }
    else
    {
        idma_group_shift = init_cfg->idma_group_shift;
    }

    if (init_cfg->idma_num_of_groups == 0)
    {
        /* Legacy mode */
        idma_num_of_groups = DHD_IDMA_NUM_OF_GROUPS;
    }
    else
    {
        idma_num_of_groups = init_cfg->idma_num_of_groups;
    }

    if ((idma_num_of_groups < 2) || (idma_num_of_groups > (RDD_DHD_DOORBELL_TX_POST_VALUE_SIZE - 4)) || (idma_group_shift >= 16))
    {
        BDMF_TRACE_ERR("invalid iDMA config: idma_num_of_groups=%d, idma_group_shift=%d\n",
                   idma_num_of_groups, idma_group_shift);
        return BDMF_ERR_NOT_SUPPORTED;
    }

    RDD_DHD_POST_COMMON_RADIO_ENTRY_IDMA_LAST_GROUP_FR_WRITE_G((idma_num_of_groups - 2) * (1 << idma_group_shift), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_IDMA_GROUP_SHIFT_WRITE_G(idma_group_shift, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_IDMA_LAST_GROUP_ID_WRITE_G((idma_num_of_groups - 1), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    tx_post_wr_idx_base_addr[radio_idx] = (uint16_t *)((uintptr_t)init_cfg->r2d_wr_arr_base_addr);
    tx_post_rd_idx_base_addr[radio_idx] = (uint16_t *)((uintptr_t)init_cfg->r2d_rd_arr_base_addr);

    if (init_cfg->hbqd_mode == 0)
    {
        /* pointer size = uint16 (2^1) */
        RDD_DHD_POST_COMMON_RADIO_ENTRY_FR_PTRS_SIZE_SHIFT_WRITE_G(1, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

        tx_post_ptr_size[radio_idx] = 1;
    }
    else
    {
        /* pointer size = uint32 (2^2) */
        RDD_DHD_POST_COMMON_RADIO_ENTRY_FR_PTRS_SIZE_SHIFT_WRITE_G(2, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

        tx_post_ptr_size[radio_idx] = 2;
    }

#ifdef RDP_SIM
    RDD_DHD_DOORBELL_VALUE_WRITE_G(1<<(DONGLE_WAKEUP_REGISTER_0 + radio_idx), RDD_DHD_DOORBELL_TX_POST_VALUE_ADDRESS_ARR, radio_idx);
    RDD_DHD_DOORBELL_VALUE_WRITE_G(1<<(DONGLE_WAKEUP_REGISTER_0 + radio_idx), RDD_DHD_DOORBELL_TX_POST_VALUE_ADDRESS_ARR,
                                   RDD_DHD_DOORBELL_TX_POST_VALUE_SIZE - 4 + radio_idx);

    RDD_DHD_DOORBELL_VALUE_WRITE_G(1<<(DONGLE_WAKEUP_REGISTER_0 + radio_idx), RDD_DHD_DOORBELL_TX_COMPLETE_VALUE_ADDRESS_ARR, radio_idx);
    RDD_DHD_DOORBELL_VALUE_WRITE_G(1<<(DONGLE_WAKEUP_REGISTER_0 + radio_idx), RDD_DHD_DOORBELL_RX_POST_VALUE_ADDRESS_ARR, radio_idx);
    RDD_DHD_DOORBELL_VALUE_WRITE_G(1<<(DONGLE_WAKEUP_REGISTER_0 + radio_idx), RDD_DHD_DOORBELL_RX_COMPLETE_VALUE_ADDRESS_ARR, radio_idx);
#else
    /* write default values for each fr_grp_id for TX post doorbell */
    /* The change of Ch2_HostToDevXDoorbell0 Register (Offset #160) is using extra two bits 9:8 as FRG_ID hi bits.*/
    /* FRG_ID         9:8,3:0   Flow Ring group for DMA transfer [0-63]. Valid only when DMA_TYPE = 0001 */
    /* last 4 entries reserved for non-idma doorbells */
    /* This table is shared by all radios (not indexed by radio_idx). A radio without
     * iDMA (e.g. NIC mode, idma_num_of_groups defaults to 16) must not rewrite it, or it
     * clamps the group ids of an iDMA64 radio that initialised earlier: every flow ring
     * in group >= 14 (flow id >= 224) would then wake iDMA set 15 instead of its own set.
     */
    if (init_cfg->dongle_wakeup_hwa)
    {
        for (i = 0; i < RDD_DHD_DOORBELL_TX_POST_VALUE_SIZE - 4; i++)
        {
          RDD_DHD_DOORBELL_DMA_TYPE_WRITE_G(DMA_TYPE_IDMA, RDD_DHD_DOORBELL_TX_POST_VALUE_ADDRESS_ARR, i);
          /* frg_id : {1:last group} */
          frg_id = i < (idma_num_of_groups - 1) ? i + 1 : idma_num_of_groups - 1;

          RDD_DHD_DOORBELL_FRG_ID_WRITE_G(frg_id & 0xF, RDD_DHD_DOORBELL_TX_POST_VALUE_ADDRESS_ARR, i);
          RDD_DHD_DOORBELL_FRG_ID_HIGH_WRITE_G(frg_id >> 4, RDD_DHD_DOORBELL_TX_POST_VALUE_ADDRESS_ARR, i);
        }
    }

    /* dummy value for non-idma interrupt */
    RDD_DHD_DOORBELL_VALUE_WRITE_G(1<<radio_idx, RDD_DHD_DOORBELL_TX_POST_VALUE_ADDRESS_ARR,
                                   RDD_DHD_DOORBELL_TX_POST_VALUE_SIZE - 4 + radio_idx);

    RDD_DHD_DOORBELL_DMA_TYPE_WRITE_G(DMA_TYPE_HWA_TXCPL, RDD_DHD_DOORBELL_TX_COMPLETE_VALUE_ADDRESS_ARR, radio_idx);
    RDD_DHD_DOORBELL_DMA_TYPE_WRITE_G(DMA_TYPE_HWA_RXPOST, RDD_DHD_DOORBELL_RX_POST_VALUE_ADDRESS_ARR, radio_idx);
    RDD_DHD_DOORBELL_DMA_TYPE_WRITE_G(DMA_TYPE_HWA_RXCPL, RDD_DHD_DOORBELL_RX_COMPLETE_VALUE_ADDRESS_ARR, radio_idx);
    RDD_DHD_DOORBELL_REG_INDEX_NUM_WRITE_G(1, RDD_DHD_DOORBELL_RX_COMPLETE_VALUE_ADDRESS_ARR, radio_idx);

#endif

    phys_address = rdd_get_cpu_intc_addr(dhd_tx_post_runner_image);

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);

    RDD_DDR_ADDRESS_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);
    RDD_DDR_ADDRESS_LOW_WRITE_G(addr_lo, RDD_DHD_CPU_RECYCLE_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);

    RDD_DHD_RING_SIZE_VALUE_WRITE_G(rx_cmpl_ring_size, RDD_DHD_RX_COMPLETE_RING_SIZE_ADDRESS_ARR, radio_idx);
    RDD_DHD_RING_SIZE_VALUE_WRITE_G(tx_cmpl_ring_size, RDD_DHD_TX_COMPLETE_RING_SIZE_ADDRESS_ARR, radio_idx);
    RDD_DHD_RING_SIZE_VALUE_WRITE_G(rx_post_ring_size, RDD_DHD_RX_POST_RING_SIZE_ADDRESS_ARR, radio_idx);

#if defined(DHD_SPDSVC_SUPPORT)
    RDD_SPDSVC_WLAN_GEN_PARAMS_SPDSVC_FREE_IDX_WRITE_G(0xffff, RDD_SPDSVC_WLAN_GEN_PARAMS_TABLE_ADDRESS_ARR, 0);
    RDD_SPDSVC_WLAN_TXPOST_PARAMS_SPDSVC_FREE_IDX_WRITE_G(0xffff, RDD_SPDSVC_WLAN_TXPOST_PARAMS_TABLE_ADDRESS_ARR, 0);
#endif

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RCH_MAX_SEG_WRITE_G(init_cfg->rx_cmpl_rch_max_seg, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    /* enable timer with 1msec resolution */
    rdd_dhd_helper_aggregation_timer_set(1);

#ifdef XRDP_WLAN_AQM
    /* update_period = 10ms
       target_delay = 300 (30ms)
       alpha = 16 (0.0625 in Q8.8
       beta = 192 (0.75 in Q8.8 */
    rdd_dhd_helper_aqm_params_set(radio_idx, 1, 10, 300, 16, 192);

#endif

#ifdef XRDP_WLAN_L4S
    /* L4S DualQ defaults: opt-in (disabled); WDRR weights 90/10 (L/C); mark threshold 64 pkt;
       coupling_factor 0 = Mode A (no coupling) */
    rdd_dhd_helper_l4s_params_set(radio_idx, 1, 90, 10, 64, 0);

#endif

    /* clear stat counters */
    drv_cntr_counter_clr(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_POST_PKTS_0 + radio_idx);
    drv_cntr_counter_clr(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_COMPLETE_PKTS_0 + radio_idx);
    drv_cntr_counter_clr(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_RX_COMPLETE_PKTS_0 + radio_idx);
    drv_cntr_counter_clr(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_DROP_PKTS_0 + radio_idx);
    drv_cntr_counter_clr(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_SPDSVC_TX_DROPS_0 + radio_idx);
    drv_cntr_counter_clr(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_BQ_TX_DROP_PKTS_0 + radio_idx);

    drv_cntr_counter_clr(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_RX_ALLOC_FAIL_0 + radio_idx);
    drv_cntr_counter_clr(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FPM_DROP_0 + radio_idx);
#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    drv_cntr_counter_clr(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_RDC_DROP_0 + radio_idx);
#endif
    drv_cntr_counter_clr(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_HIGH_PRIO_FPM_DROP_0 + radio_idx);

    for (i = 0; i < DHD_MAX_SSID_NUM; i++)
    {
        drv_cntr_counter_clr(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_DROP_0_SSID_0 + radio_idx*DHD_MAX_SSID_NUM + i);
    }

    for (i = 0; i < 5; i++)
    {
        drv_cntr_counter_clr(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FR_FULL_0_AC_0 + radio_idx*5 + i);
    }

    drv_cntr_counter_clr(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_SPINLOCK_DHD_0 + radio_idx);

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    drv_cntr_counter_clr(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_TX_QUEUE_CNT_0 + radio_idx);
#endif

    /* Re-calculate FPM  budget */
    p_dpi_cfg->num_of_dhd_radios++;

#if CHIP_VER >= RDP_GEN_60
    /* Only 6Gen platforms support capabities */
    if (init_cfg->radio_cap.map)
    {
        p_dpi_cfg->dhd_rsv_tokens[radio_idx] = RX_POST_RESERVED_BUFFERS_MAP*g_dhd_radio_config[radio_idx].rx_post_num_tokens;
    }
    else
#endif
    {
        p_dpi_cfg->dhd_rsv_tokens[radio_idx] = RX_POST_RESERVED_BUFFERS_DEAFULT*g_dhd_radio_config[radio_idx].rx_post_num_tokens;
    }

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    /* Dongle is up: lift per-port WLAN max so DHD is not artificially capped */
    p_dpi_cfg->bufmng_port_reservation.wlan_norm_max_fpm_tokens[radio_idx] = SUPPORTED_NUM_OF_FPM_TOKENS - 1;
    p_dpi_cfg->bufmng_port_reservation.wlan_high_max_fpm_tokens[radio_idx] = SUPPORTED_NUM_OF_FPM_TOKENS - 1;
#endif
    return update_fpm_budget();
}

int rdd_dhd_set_radio_cfg_db(uint32_t radio_idx, uint16_t rx_data_offset)
{
    int xpm_pool_id, pool_found = 0, rx_post_buffer_size;

    DHD_RADIO_CONFIG_STRUCT *radio_cfg = &g_dhd_radio_config[radio_idx];

    RDD_DHD_RADIO_CONFIG_FR_FORMAT_WRITE_G(radio_cfg->fr_format, RDD_DHD_RADIO_CFG_ADDRESS_ARR, radio_idx);

#if defined(CONFIG_BCM_WKB) || defined(SCORE_SUPPORT) || defined(DHD_PCAP_SUPPORT)
    radio_cfg->tx_headroom = RDD_DDR_SOP_OFFSET1;
    radio_cfg->qm_hdr = 1;
#else
    /* old legacy platforms */
    radio_cfg->tx_headroom = RDD_DDR_SOP_OFFSET0;
    radio_cfg->qm_hdr = 0;
#endif

    /* CONFIG_BCM_WKB */
    if (radio_cfg->fr_format == FR_FORMAT_WI_HWSPC)
    {
        /* NIC Offload radio */
        rx_post_buffer_size = NIC_MIN_RX_POST_BUFFER_SIZE;
        /* in HWSPC WI headroom is used only to calculate RxCmpl data ptr */
        if (!rx_data_offset)
        {
            radio_cfg->rx_headroom = NIC_RX_DATA_OFFSET;
        }
        else
        {
            radio_cfg->rx_headroom = rx_data_offset;
        }
    }
    else
    {
        rx_post_buffer_size = DHD_MIN_RX_POST_BUFFER_SIZE;
        radio_cfg->rx_headroom = DHD_RX_DATA_OFFSET;
    }

    for (xpm_pool_id = 3; xpm_pool_id >= 0; xpm_pool_id--)
    {
        if (rx_post_buffer_size <= drv_xpm_get_buf_size_by_pool(xpm_pool_id))
        {
            pool_found = 1;
            radio_cfg->rx_post_num_tokens = xpm_common_cfg.pool_size[xpm_pool_id];
            radio_cfg->rx_post_xpm_pool_id = xpm_pool_id;
            break;
        }
    }
    if (!pool_found)
    {
        BDMF_TRACE_ERR("Unsupported RxPost min size: %d, basic_token size: %d, max mutliplier: %d\n",
                        rx_post_buffer_size, xpm_common_cfg.buf_size, xpm_common_cfg.pool_size[0]);
        return -1;
    }

    RDD_DHD_RADIO_CONFIG_QM_HDR_WRITE_G(radio_cfg->qm_hdr, RDD_DHD_RADIO_CFG_ADDRESS_ARR, radio_idx);
    RDD_DHD_RADIO_CONFIG_TX_HEADROOM_WRITE_G(radio_cfg->tx_headroom, RDD_DHD_RADIO_CFG_ADDRESS_ARR, radio_idx);
    RDD_DHD_RADIO_CONFIG_RX_HEADROOM_WRITE_G(radio_cfg->rx_headroom, RDD_DHD_RADIO_CFG_ADDRESS_ARR, radio_idx);
    RDD_DHD_RADIO_CONFIG_RX_POST_XPM_POOL_ID_WRITE_G(radio_cfg->rx_post_xpm_pool_id, RDD_DHD_RADIO_CFG_ADDRESS_ARR, radio_idx);
    RDD_DHD_RADIO_CONFIG_RX_POST_NUM_TOKENS_WRITE_G(radio_cfg->rx_post_num_tokens, RDD_DHD_RADIO_CFG_ADDRESS_ARR, radio_idx);

     BDMF_TRACE_NOTE(
        "Radio config:  tx_headroom:%d rx_headroom:%d rx post pool id:%d rx post num tokens:%d rx post buffer size:%d QM hdrm index:%d",
        radio_cfg->tx_headroom, radio_cfg->rx_headroom, radio_cfg->rx_post_xpm_pool_id, radio_cfg->rx_post_num_tokens,
        drv_xpm_get_buf_size_by_pool(radio_cfg->rx_post_xpm_pool_id), radio_cfg->qm_hdr);

    return 0;
}

int rdd_dhd_helper_cfg_interrupts(uint32_t radio_idx, uint8_t int_id)
{
#ifndef RDP_SIM
    bdmf_phys_addr_t phys_address;
    uint32_t addr_hi, addr_lo;

    if (int_id > 31)
        return BDMF_ERR_RANGE;

    phys_address = rdd_get_cpu_intc_addr(dhd_tx_post_runner_image);
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phys_address);

    /* hwspc will use exception interrupt, overwriting init interrupt configuration */
    if (flow_ring_format[radio_idx] == FR_FORMAT_WI_HWSPC)
    {
        /* For HWSPC we use host interrupts, int # will be set later when CPU ring configured */
        RDD_DHD_POST_COMMON_RADIO_ENTRY_IDMA_ACTIVE_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_IDMA_ACTIVE_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

        RDD_DHD_POST_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(addr_lo, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_POST_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

        /* TODO - remove when HW register is configured */
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

        RDD_DHD_DOORBELL_VALUE_WRITE_G(1 << int_id, RDD_DHD_DOORBELL_TX_POST_VALUE_ADDRESS_ARR,
                                   RDD_DHD_DOORBELL_TX_POST_VALUE_SIZE - 4 + radio_idx);

        /* For HWSPC - no host interrupts for RX/TX Completes + RxPost */
        RDD_DHD_DOORBELL_VALUE_WRITE_G(0, RDD_DHD_DOORBELL_TX_COMPLETE_VALUE_ADDRESS_ARR, radio_idx);
        RDD_DHD_DOORBELL_VALUE_WRITE_G(0, RDD_DHD_DOORBELL_RX_POST_VALUE_ADDRESS_ARR, radio_idx);
        RDD_DHD_DOORBELL_VALUE_WRITE_G(0, RDD_DHD_DOORBELL_RX_COMPLETE_VALUE_ADDRESS_ARR, radio_idx);
    }
#else
    if (flow_ring_format[radio_idx] == FR_FORMAT_WI_HWSPC)
    {
        /* Simulator HWSPC - no host interrupts for RX/TX Completes + RxPost and No HW registers writes */
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_LOW_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
        RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_DHD_DOORBELL_HIGH_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    }
#endif

    RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(int_id, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

#ifdef DHD_PCAP_SUPPORT
    RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(int_id, RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(int_id, RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
#endif

    return BDMF_ERR_OK;
}

/* sets aggregation timeout for given AC */
int rdd_dhd_helper_aggregation_timeout_set(uint32_t radio_idx, int access_category, uint8_t aggregation_timeout)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* gets aggregation timeout for given AC */
int rdd_dhd_helper_aggregation_timeout_get(uint32_t radio_idx, int access_category, uint8_t *aggregation_timeout)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* sets aggregation size for given AC */
int rdd_dhd_helper_aggregation_size_set(uint32_t radio_idx, int access_category, uint8_t aggregation_size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* gets aggregation size for given AC */
int rdd_dhd_helper_aggregation_size_get(uint32_t radio_idx, int access_category, uint8_t *aggregation_size)
{
    return BDMF_ERR_NOT_SUPPORTED;
}

/* sets fpm thresholds for low/high/exclusive priority traffic */
int rdd_dhd_helper_fpm_thresholds_set(uint32_t low_th, uint32_t high_th, uint32_t excl_th)
{
    int rc;
    RDD_BTRACE("low_th = %d, high_th = %d, excl_th = %d\n", low_th, high_th, excl_th);

    RDD_BYTES_4_BITS_WRITE_G(low_th, RDD_DHD_FPM_THRESHOLDS_ADDRESS_ARR, 0);
    RDD_BYTES_4_BITS_WRITE_G(high_th, RDD_DHD_FPM_THRESHOLDS_ADDRESS_ARR, 1);
    RDD_BYTES_4_BITS_WRITE_G(excl_th, RDD_DHD_FPM_THRESHOLDS_ADDRESS_ARR, 2);

    rc = rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_low_set(low_th);
    rc = rc ? rc : rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_high_set(high_th);
    rc = rc ? rc : rdd_ag_dhd_tx_post_dhd_hw_cfg_fpm_thresholds_excl_set(excl_th);

    return rc;
}

/* gets fpm thresholds for low/high/exclusive priority traffic */
int rdd_dhd_helper_fpm_thresholds_get(uint32_t *low_th, uint32_t *high_th, uint32_t *excl_th)
{
    RDD_BTRACE("get fpm thresholds\n");

    RDD_BYTES_4_BITS_READ_G(*low_th, RDD_DHD_FPM_THRESHOLDS_ADDRESS_ARR, 0);
    RDD_BYTES_4_BITS_READ_G(*high_th, RDD_DHD_FPM_THRESHOLDS_ADDRESS_ARR, 1);
    RDD_BYTES_4_BITS_READ_G(*excl_th, RDD_DHD_FPM_THRESHOLDS_ADDRESS_ARR, 2);

    return 0;
}

/* get DHD TX FPM total in use counter */
int rdd_dhd_helper_tx_total_fpm_used_get(int32_t radio_to_exclude, uint32_t excluded_radio_budget, uint32_t *used)
{
    uint32_t radio_idx;
    uint32_t u32_tmp = 0;

#ifdef BUFMNG_HW_RUNNER_SUPPORT
    *used = 0;
    for (radio_idx = 0; radio_idx < RDPA_MAX_DHD_OFFL_RADIOS; radio_idx++)
    {
        if ((radio_to_exclude >= 0) && (radio_to_exclude == radio_idx))
        {
            *used += excluded_radio_budget;
            continue;
        }
        ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_0_CNTR + radio_idx*2, &u32_tmp);
        *used += u32_tmp;
        ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_HIGH_0_CNTR + radio_idx*2, &u32_tmp);
        *used += u32_tmp;
    }
#else
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    rdd_dhd_rx_post_ring_t *ring_info;

    drv_cntr_counter_read(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_TX_FPM_USED_TOTAL, cntr_arr);
    *used = (uint32_t)cntr_arr[0];

    /* calculate just Tx part */
    for (radio_idx = 0; radio_idx < RDPA_MAX_DHD_OFFL_RADIOS; radio_idx++)
    {
        ring_info = &g_dhd_rx_post_ring_priv[radio_idx];
        drv_cntr_counter_read(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_RX_FPM_USED_0 + radio_idx, cntr_arr);
        /* number of tokens pulled from Tx budget */
        u32_tmp += (uint32_t)cntr_arr[0] - ring_info->prealloc_fpm_tokens;
    }
    *used -= u32_tmp;
#endif

    return 0;
}

int rdd_dhd_helper_int_coalescing_amount_set(uint32_t radio_idx, uint8_t int_coalescing_amount)
{
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_MAX_COUNT_WRITE_G(int_coalescing_amount, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    return 0;
}

int rdd_dhd_helper_int_coalescing_amount_get(uint32_t radio_idx, uint8_t *int_coalescing_amount)
{
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_MAX_COUNT_READ_G(*int_coalescing_amount, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    return 0;
}

int rdd_dhd_helper_int_coalescing_timeout_set(uint32_t radio_idx, uint8_t int_coalescing_timeout)
{
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_TIMEOUT_WRITE_G(int_coalescing_timeout, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    return 0;
}

int rdd_dhd_helper_int_coalescing_timeout_get(uint32_t radio_idx, uint8_t *int_coalescing_timeout)
{
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_TIMEOUT_READ_G(*int_coalescing_timeout, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    return 0;
}

/* Called from rdd_init and reads offload configuration from nvram */
void rdd_dhd_get_offload_cfg(void)
{
    if (!(p_dpi_cfg->dhd_offload_bitmask & 1))
    {
        g_dhd_hw_config.offload_config = 1;
    }
    else
    {
        g_dhd_hw_config.offload_config = 0;
    }
}

/* Called from rdd_init and propagates fpm information to runner */
void rdd_dhd_hw_cfg(DHD_HW_CONFIGURATION_STRUCT *dhd_hw_config)
{
    uint8_t radio_idx, db_idx;

    RDD_BTRACE("dhd_hw_config = %px\n", dhd_hw_config);

    RDD_DHD_HW_CONFIGURATION_OFFLOAD_CONFIG_WRITE_G(g_dhd_hw_config.offload_config, RDD_DHD_HW_CFG_ADDRESS_ARR, 0);

    for (radio_idx = 0; radio_idx < RDPA_MAX_DHD_OFFL_RADIOS; radio_idx++)
    {
        db_idx = radio_idx;

#if RDPA_MAX_DHD_OFFL_RADIOS != RDPA_MAX_CONCUR_OFFL_RADIOS
        /* for limited platforms we support 2 configurations 0: {idx0..idxX}
                                              configurations 1: {idx1..idxX-1}   */
        if (g_dhd_hw_config.offload_config != 0)
        {
            db_idx = (radio_idx > 0) ? radio_idx - 1 : 0;
        }
#endif
        g_dhd_hw_config.radio_to_db_idx_map[radio_idx] = db_idx;
        RDD_DHD_HW_CONFIGURATION_RADIO_TO_DB_IDX_MAP_WRITE_G(db_idx, RDD_DHD_HW_CFG_ADDRESS_ARR, 0, radio_idx);
    }
}

/* returns internal DB index , supported on RDP_UFC only */
uint32_t rdd_dhd_helper_get_db_idx(uint32_t radio_idx)
{
#ifdef RDP_UFC
    return g_dhd_hw_config.radio_to_db_idx_map[radio_idx];
#else
    return radio_idx;
#endif
}

/* Initialize CPU TX complete ring in runnner */
void rdd_dhd_complete_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr)
{
    uint32_t addr_hi, addr_lo;

    /* reset interface counters */
    drv_cntr_counter_clr(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_SPINLOCK_DHD_0+radio_idx);

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phy_addr);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(descriptor->size_of_entry, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G(
        descriptor->num_of_entries >> TX_COMPLETE_RING_SIZE_64_RESOLUTION, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
}

/* Initialize CPU TX post ring in runnner */
void rdd_dhd_cpu_tx_post_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr)
{
    uint32_t addr_hi, addr_lo;

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phy_addr);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(descriptor->size_of_entry, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G(
        descriptor->num_of_entries >> TX_COMPLETE_RING_SIZE_64_RESOLUTION, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
}

#ifdef DHD_PCAP_SUPPORT
void rdd_dhd_pcap_tx_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr)
{
    uint32_t addr_hi, addr_lo;

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phy_addr);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(descriptor->size_of_entry, RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G(
        descriptor->num_of_entries >> TX_COMPLETE_RING_SIZE_64_RESOLUTION, RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
}

void rdd_dhd_pcap_rx_ring_init(uint32_t radio_idx, ring_descriptor_t  *descriptor, bdmf_phys_addr_t phy_addr)
{
     uint32_t addr_hi, addr_lo;

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phy_addr);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(descriptor->size_of_entry, RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G(
        descriptor->num_of_entries >> TX_COMPLETE_RING_SIZE_64_RESOLUTION, RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
}
#endif

#ifdef FWSPC_SUPPORT
/* Publish a FWSPC SPC ring descriptor to Runner SRAM.  */
#define FWSPC_RING_PUBLISH_G(_tbl) \
    do { \
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, _tbl, radio_idx); \
        RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G((addr_hi & 0xff), _tbl, radio_idx); \
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, _tbl, radio_idx); \
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, _tbl, radio_idx); \
        RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, _tbl, radio_idx); \
        RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(0, _tbl, radio_idx); \
        RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G(descriptor->num_of_entries, _tbl, radio_idx); \
    } while (0)

/* Initialize one FWSPC SPC ring in Runner (base/indices/geometry -> SRAM descriptor) */
void rdd_dhd_fwspc_ring_init(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type, ring_descriptor_t *descriptor, bdmf_phys_addr_t phy_addr)
{
    uint32_t addr_hi, addr_lo;

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phy_addr);

    switch (ring_type)
    {
        case rdpa_dhd_cpu_fwspc_in_req:
            FWSPC_RING_PUBLISH_G(RDD_DHD_FWSPC_IN_REQ_RING_DESCRIPTOR_TABLE_ADDRESS_ARR);
            break;
        case rdpa_dhd_cpu_fwspc_in_cnf:
            FWSPC_RING_PUBLISH_G(RDD_DHD_FWSPC_IN_CNF_RING_DESCRIPTOR_TABLE_ADDRESS_ARR);
            break;
        case rdpa_dhd_cpu_fwspc_out_req:
            FWSPC_RING_PUBLISH_G(RDD_DHD_FWSPC_OUT_REQ_RING_DESCRIPTOR_TABLE_ADDRESS_ARR);
            break;
        case rdpa_dhd_cpu_fwspc_out_cnf:
            FWSPC_RING_PUBLISH_G(RDD_DHD_FWSPC_OUT_CNF_RING_DESCRIPTOR_TABLE_ADDRESS_ARR);
            break;
        default:
            break;
    }
}
#undef FWSPC_RING_PUBLISH_G

/* Per-radio FWSPC response interrupt: both H2S cnf rings (in-cnf + out-cnf) carry the
 * wl-driver-allocated int_id; that radio's ISR software-demuxes the two. */
int rdd_dhd_fwspc_cfg_interrupts(uint32_t radio_idx, uint8_t int_id)
{
    bdmf_phys_addr_t intc_addr;
    uint32_t addr_hi, addr_lo;

    /*  value written to intc is 1<<int_id */
    if (int_id > 31)
        return BDMF_ERR_RANGE;

    RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(int_id, RDD_DHD_FWSPC_IN_CNF_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    RDD_CPU_RING_DESCRIPTOR_INTERRUPT_ID_WRITE_G(int_id, RDD_DHD_FWSPC_OUT_CNF_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    /* SPC response interrupt */
    intc_addr = rdd_get_cpu_intc_addr(fwspc_runner_image);
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, intc_addr);
    RDD_DDR_ADDRESS_HIGH_WRITE_G((addr_hi & 0xff), RDD_DHD_FWSPC_INTR_DDR_ADDR_ADDRESS_ARR, 0);
    RDD_DDR_ADDRESS_LOW_WRITE_G(addr_lo, RDD_DHD_FWSPC_INTR_DDR_ADDR_ADDRESS_ARR, 0);

    return BDMF_ERR_OK;
}

/* Push the per-radio FWSPC static config to firmware SRAM  */
void rdd_dhd_fwspc_static_config_set(uint32_t radio_idx, uint32_t pcie_dma_h32)
{
    uint64_t p2v;
    uint32_t p2v_low, p2v_high;
    uint32_t cmpl_lo, cmpl_hi, ring_size;
    uint32_t wake_lo, wake_hi;
    rdpa_dhd_wakeup_info_t wakeup_info = {};

    p2v = (uint64_t)(uintptr_t)p_dpi_cfg->rdp_ddr_pkt_base_virt - (uint64_t)p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(p2v_high, p2v_low, p2v);

    RDD_DHD_FWSPC_RADIO_CONFIG_PCIE_DMA_H32_WRITE_G(pcie_dma_h32, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_P2V_OFFSET_LOW_WRITE_G(p2v_low, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_P2V_OFFSET_HIGH_WRITE_G(p2v_high, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);

    RDD_DHD_FWSPC_RADIO_CONFIG_IN_PDU_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_IN_SDU_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_IN_OCTET_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_ERR_CNF_FULL_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_FRAG_OVFL_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);


    RDD_DHD_FWSPC_RADIO_CONFIG_WKB_PYLD_OFFSET_WRITE_G(g_dhd_radio_config[radio_idx].rx_headroom,
        RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);

    /* Copy the DHD completion-ring parameters as fwspc runs on different core */
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_LOW_READ_G(cmpl_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_HIGH_READ_G(cmpl_hi, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_TX_CMPL_BASE_LOW_WRITE_G(cmpl_lo, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_TX_CMPL_BASE_HIGH_WRITE_G(cmpl_hi, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_WR_IDX_PTR_LOW_READ_G(cmpl_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_WR_IDX_PTR_HIGH_READ_G(cmpl_hi, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_TX_CMPL_WR_IDX_PTR_LOW_WRITE_G(cmpl_lo, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_TX_CMPL_WR_IDX_PTR_HIGH_WRITE_G(cmpl_hi, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_RING_SIZE_VALUE_READ_G(ring_size, RDD_DHD_TX_COMPLETE_RING_SIZE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_TX_CMPL_RING_SIZE_WRITE_G(ring_size, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_LOW_READ_G(cmpl_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_HIGH_READ_G(cmpl_hi, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_RX_CMPL_BASE_LOW_WRITE_G(cmpl_lo, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_RX_CMPL_BASE_HIGH_WRITE_G(cmpl_hi, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_WR_IDX_PTR_LOW_READ_G(cmpl_lo, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_WR_IDX_PTR_HIGH_READ_G(cmpl_hi, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_RX_CMPL_WR_IDX_PTR_LOW_WRITE_G(cmpl_lo, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_RX_CMPL_WR_IDX_PTR_HIGH_WRITE_G(cmpl_hi, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_RING_SIZE_VALUE_READ_G(ring_size, RDD_DHD_RX_COMPLETE_RING_SIZE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_RX_CMPL_RING_SIZE_WRITE_G(ring_size, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);

    /* DHD-complete cross-core wakeup: CFG_CPU_WAKEUP register PA + value */
    wakeup_info.radio_idx = radio_idx;

#ifndef RDP_SIM
    rdp_drv_dhd_helper_wakeup_information_get(&wakeup_info);
    GET_ADDR_HIGH_LOW(wake_hi, wake_lo, wakeup_info.tx_complete_wakeup_register);
#else
    /* no support in simulator for cross-core wakeup for runner, send  interrupt to host instead. host will wakeup runner */
    wakeup_info.tx_complete_wakeup_value = 1<<(DONGLE_WAKEUP_REGISTER_0 + radio_idx);
    wakeup_info.rx_complete_wakeup_value = 1<<(DONGLE_WAKEUP_REGISTER_0 + radio_idx);
    GET_ADDR_HIGH_LOW(wake_hi, wake_lo, rdd_get_cpu_intc_addr(fwspc_runner_image));
#endif

    RDD_DHD_FWSPC_RADIO_CONFIG_WAKE_ADDR_LOW_WRITE_G(wake_lo, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_WAKE_ADDR_HIGH_WRITE_G((wake_hi & 0xff), RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_TX_WAKE_VALUE_WRITE_G(wakeup_info.tx_complete_wakeup_value, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_RX_WAKE_VALUE_WRITE_G(wakeup_info.rx_complete_wakeup_value, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);

    RDD_DHD_FWSPC_RADIO_CONFIG_OUT_PDU_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_OUT_SDU_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);

    RDD_DHD_FWSPC_RADIO_CONFIG_ERR_LINK_NULL_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_NEXT_NONZERO_WRITE_G(0, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
}
#endif /* FWSPC_SUPPORT */

/* Search for first valid FR with AQM=ON, return AQM data */
int dhd_get_fr_cache_data(DHD_FLOW_RING_CACHE_CTX_ENTRY_STRUCT *cache_info, DHD_AUX_INFO_CACHE_ENTRY_STRUCT *aux_info,
                          uint32_t radio_idx, uint32_t item_idx)
{
    DHD_FLOW_RING_CACHE_LKP_ENTRY_STRUCT *cache_lkp_ptr;
    DHD_FLOW_RING_CACHE_CTX_ENTRY_STRUCT *cache_ctx_ptr;
    DHD_AUX_INFO_CACHE_ENTRY_STRUCT *aux_info_ptr;
    uint32_t flow_ring_id = 0, invalid = 0, flow_ring_id_new = 0, db_idx = 0;

    cache_lkp_ptr = (DHD_FLOW_RING_CACHE_LKP_ENTRY_STRUCT *)RDD_DHD_FLOW_RING_CACHE_LKP_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));
    cache_ctx_ptr = (DHD_FLOW_RING_CACHE_CTX_ENTRY_STRUCT *)RDD_DHD_FLOW_RING_CACHE_CTX_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));
    aux_info_ptr = (DHD_AUX_INFO_CACHE_ENTRY_STRUCT *)RDD_DHD_AUX_INFO_CACHE_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));

    if ((item_idx >= 16) || (radio_idx >= RDPA_MAX_DHD_OFFL_RADIOS))
        return 0;

    db_idx = rdd_dhd_helper_get_db_idx(radio_idx);
    cache_lkp_ptr += db_idx*16 + item_idx;
    cache_ctx_ptr += db_idx*16 + item_idx;
    aux_info_ptr += db_idx*16 + item_idx;

    /* Read Flowring cache entry */
    RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_FLOW_RING_ID_READ(flow_ring_id, cache_lkp_ptr);
    RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_INVALID_READ(invalid, cache_lkp_ptr);

    if (!invalid)
    {
        RDD_DHD_AUX_INFO_CACHE_ENTRY_BACKUP_NUM_ENTRIES_READ(aux_info->backup_num_entries, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_PHY_SIZE_READ(aux_info->phy_size, aux_info_ptr);

        RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_SIZE_READ(cache_info->size, cache_ctx_ptr);

        RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_FLAGS_READ(cache_info->flags, cache_ctx_ptr);
        RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_SSID_READ(cache_info->ssid, cache_ctx_ptr);
        RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_SHADOW_WR_IDX_READ(cache_info->shadow_wr_idx, cache_ctx_ptr);

        /* get a real indexes from ring */
        if (tx_post_wr_idx_base_addr[radio_idx])
        {
            cache_info->wr_idx = *(tx_post_wr_idx_base_addr[radio_idx] + flow_ring_id*tx_post_ptr_size[radio_idx]);
            cache_info->rd_idx = *(tx_post_rd_idx_base_addr[radio_idx] + flow_ring_id*tx_post_ptr_size[radio_idx]);
        }

#ifdef XRDP_WLAN_AQM
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_MODE_READ(aux_info->aqm_mode, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_MAX_PHY_RING_ITEMS_READ(aux_info->max_phy_ring_items, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_DROP_COUNTER_READ(aux_info->aqm_drop_counter, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_CUR_DELAY_READ(aux_info->aqm_cur_delay, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_PREV_DELAY_READ(aux_info->aqm_prev_delay, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_PROBABILITY_READ(aux_info->probability, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_PACKET_SELECT_PROBABILITY_READ(aux_info->packet_select_probability, aux_info_ptr);
#endif
#ifdef XRDP_WLAN_L4S
        RDD_DHD_AUX_INFO_CACHE_ENTRY_BQ_L_NUM_ENTRIES_READ(aux_info->bq_l_num_entries, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_L4S_MARK_COUNTER_READ(aux_info->l4s_mark_counter, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_WDRR_CREDIT_READ(aux_info->wdrr_credit, aux_info_ptr);
#endif
        /* re-read -> reduce probability cache changed while non-atomic data read */
        RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_FLOW_RING_ID_READ(flow_ring_id_new, cache_lkp_ptr);
        RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_INVALID_READ(invalid, cache_lkp_ptr);

        if ((!invalid) && (flow_ring_id == flow_ring_id_new))
            return flow_ring_id;
    }

    return 0;
}


