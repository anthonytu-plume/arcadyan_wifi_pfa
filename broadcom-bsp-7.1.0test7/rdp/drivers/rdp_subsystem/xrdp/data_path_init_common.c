/*
  <:copyright-BRCM:2022:proprietary:standard

  Copyright (c) 2022 Broadcom
  All Rights Reserved

  This program is the proprietary software of Broadcom and/or its
  licensors, and may only be used, duplicated, modified or distributed pursuant
  to the terms and conditions of a separate, written license agreement executed
  between you and Broadcom (an "Authorized License").  Except as set forth in
  an Authorized License, Broadcom grants no license (express or implied), right
  to use, or waiver of any kind with respect to the Software, and Broadcom
  expressly reserves all rights in and to the Software and all intellectual
  property rights therein.  IF YOU HAVE NO AUTHORIZED LICENSE, THEN YOU HAVE
  NO RIGHT TO USE THIS SOFTWARE IN ANY WAY, AND SHOULD IMMEDIATELY NOTIFY
  BROADCOM AND DISCONTINUE ALL USE OF THE SOFTWARE.

  Except as expressly set forth in the Authorized License,

  1. This program, including its structure, sequence and organization,
  constitutes the valuable trade secrets of Broadcom, and you shall use
  all reasonable efforts to protect the confidentiality thereof, and to
  use this information only in connection with your use of Broadcom
  integrated circuit products.

  2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED "AS IS"
  AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES, REPRESENTATIONS OR
  WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR OTHERWISE, WITH
  RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY DISCLAIMS ANY AND
  ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY, NONINFRINGEMENT,
  FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES, ACCURACY OR
  COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR CORRESPONDENCE
  TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING OUT OF USE OR
  PERFORMANCE OF THE SOFTWARE.

  3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL BROADCOM OR
  ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL, SPECIAL,
  INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR IN ANY
  WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
  IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES;
  OR (ii) ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE
  SOFTWARE ITSELF OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS
  SHALL APPLY NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY
  LIMITED REMEDY.
  :>
*/

#include "data_path_init_common.h"
#include "rdp_drv_cnpl.h"
#include "rdp_drv_cntr.h"
#include "rdp_drv_rnr.h"
#include "rdp_drv_dis_reor.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_drv_natc.h"
#include "rdp_drv_sbpm.h"
#include "rdp_drv_tcam.h"
#include "rdd_dhd_helper_basic.h"
#include "rdd_natc.h"
#include "rdp_drv_qm.h"
#include "rdp_drv_bkpt.h"
#include "xrdp_drv_bac_if_ag.h"
#if (defined(CONFIG_BRCM_QEMU) && !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) && !defined(BCM4918))
#include "xrdp_drv_unimac_misc_ag.h"
#endif

#if CHIP_VER >= RDP_GEN_62
#include "xrdp_drv_xlif_xrdp0_ag.h"
#include "xrdp_drv_xlif_xrdp1_ag.h"
#if !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) && !defined(BCM4918)
#include "xrdp_drv_xlif_xrdp2_ag.h"
#endif
#include "xrdp_drv_ubus_requ_ag.h"
#include "rdp_drv_dma.h"
#include "rdd_ghost_reporting.h"
#include "rdp_drv_hash.h"
#endif

#ifdef DCL_SUPPORT
#include "rdp_drv_dcl.h"
#endif

#ifdef CONFIG_BCM_PTM
#include "rdp_drv_ptm.h"
#endif

void *natc_mem_end_addr;
int32_t natc_mem_available_size;

extern bdmf_fastlock nat_cache_lock;

#ifdef BUFFER_CONGESTION_MGT
/* Prototype for missing-prototype warning */
bdmf_error_t rdd_buffer_congestion_mgt_init(fpm_ug_id_e ug);
#endif

void dispatcher_reorder_viq_init(dsptchr_config *cfg, dsptchr_cngs_params *ingress_congs_init,
    dsptchr_cngs_params *egress_congs_init, uint8_t bb_id, uint32_t target_address,
    bdmf_boolean dest, bdmf_boolean delayed, uint8_t viq_num, uint8_t guaranteed_limit,
	uint16_t common_max_limit, bdmf_boolean is_bbh_queue)
{
    cfg->dsptchr_viq_list[viq_num].wakeup_thrs = DSPTCHR_WAKEUP_THRS;
    cfg->dsptchr_viq_list[viq_num].bb_id = bb_id;
    cfg->dsptchr_viq_list[viq_num].bbh_target_address = target_address; /* for BBH - 2 is normal, 3 is exclusive */
    cfg->dsptchr_viq_list[viq_num].queue_dest = dest; /* 0-disp, 1-reor */
    cfg->dsptchr_viq_list[viq_num].delayed_queue = delayed; /* 0-non delayed, 1-delayed */
    cfg->dsptchr_viq_list[viq_num].common_max_limit = common_max_limit;
    cfg->dsptchr_viq_list[viq_num].guaranteed_max_limit = guaranteed_limit;
    cfg->dsptchr_viq_list[viq_num].coherency_en = is_bbh_queue;
    cfg->dsptchr_viq_list[viq_num].coherency_ctr = 0;
    xrdp_memcpy(&(cfg->dsptchr_viq_list[viq_num].ingress_cngs), ingress_congs_init, sizeof(dsptchr_cngs_params));
    xrdp_memcpy(&(cfg->dsptchr_viq_list[viq_num].egress_cngs), egress_congs_init, sizeof(dsptchr_cngs_params));
    cfg->total_viq_guaranteed_buf += guaranteed_limit;
    bbh_rx_set_viq_en(viq_num);
}

static uint32_t g_viq_enable_vec;

void bbh_rx_set_viq_en(int32_t viq_id)
{
    g_viq_enable_vec |= (1 << viq_id);
}

uint32_t bbh_rx_get_viq_en(void)
{
    return g_viq_enable_vec;
}

int bbh_rx_init(bbh_id_e bbh_id_first, bbh_id_e bbh_id_last_plus_one, bbh_rx_init_skip_check_cb_t skip_bbh_rx_init_cb,
    ports_profile_t *port_profiles)
{
    bdmf_error_t rc;
    bbh_id_e bbh_id;

    for (bbh_id = bbh_id_first; bbh_id < bbh_id_last_plus_one; bbh_id++)
    {
        if (skip_bbh_rx_init_cb && skip_bbh_rx_init_cb(bbh_id))
            continue;
#if !defined(BCM4918)
        if (port_profiles && !port_profiles[bbh_id].port_enable)
            continue;
#endif

        rc = bbh_rx_cfg(bbh_id, port_profiles);

        if (rc)
        {
            BDMF_TRACE_ERR("Error whlie configuring bbh_rx %d\n", bbh_id);
            return rc;
        }
    }
    return 0;
}

uint32_t data_path_init_natc_tbl_en_mask_get(void)
{
    uint32_t tbl_en_mask = (0x1 << natc_tbls_num) - 1;
    /* in case of the 4gen we have 2 natc table idx=0 for DS and idx=1 for US  */
    /* in case of the 6gen we have 2 natc table idx=0 for L3 and idx=1 for L2  */
#if CHIP_VER >= RDP_GEN_60
#if !(IS_ENABLED(CONFIG_BCM_HW_FIREWALL))
    tbl_en_mask &= ~(0x1 << NATC_TBL_IDX_CT);
#endif
#endif

#ifdef CONFIG_RUNNER_FPI
    tbl_en_mask = (0x1 << (FPI_NATC_TBL_IDX_LAST + 1)) - 1;
#endif

    return tbl_en_mask;
}

#if CHIP_VER < RDP_GEN_60 

#if !defined(BCM63158) /* XXX */
/* Reserved memory for VLAN actions table */
#define NATC_MEMORY_RESERVED  (8*1024*80)
int data_path_natc_init(dpi_params_t *p_dpi_cfg)
{
    natc_ddr_cfg_natc_ddr_size ddr_size; /* Filled and returned from ddr_size database */
    /* natc_ddr_cfg_total_len struct = tbl7 ... tbl0 */
    natc_ddr_cfg_total_len total_len =  {
        .total_len_tbl0 = total_len_80B,
        .total_len_tbl1 = total_len_80B,
        .total_len_tbl2 = total_len_80B,
        .total_len_tbl3 = total_len_80B,
        .total_len_tbl4 = total_len_def,
        .total_len_tbl5 = total_len_def,
        .total_len_tbl6 = total_len_def,
        .total_len_tbl7 = total_len_def
    };
    natc_config_t cfg;
    uint32_t natc_tbls_total_avail_mem;
    int rc, i;
    uint32_t tbl_en_mask = data_path_init_natc_tbl_en_mask_get();

    drv_natc_basic_cfg_init(NATC_0, &cfg, tbl_en_mask);

    /* Memory for DHD-Offload Backup Queues comes from Runner-Tables-Memory */
    natc_tbls_total_avail_mem = p_dpi_cfg->rnr_tables_mem_size - RDD_DHD_BACKUP_QUEUE_MEM_SIZE - NATC_MEMORY_RESERVED;
    if (drv_natc_tbl_database_get_tbl_size(&ddr_size, &total_len, tbl_en_mask, natc_tbls_total_avail_mem))
    {
        return BDMF_ERR_NOMEM;
    }

    drv_natc_cfg_build_tables(&cfg, &ddr_size, &total_len, NATC_TABLE_BASE_SIZE_SIZE,
        p_dpi_cfg->rdp_ddr_rnr_tables_base_virt, p_dpi_cfg->rdp_ddr_rnr_tables_base_phys);

    /* marks end of NATC memory */
    natc_mem_end_addr = (void *)((uint8_t *)cfg.tbl_cfg[natc_tbls_num - 1].vir_addr.res + cfg.tbl_cfg[natc_tbls_num - 1].res_tbl_size);
    natc_mem_available_size = p_dpi_cfg->rnr_tables_mem_size - (int32_t)((uintptr_t)natc_mem_end_addr - (uintptr_t)p_dpi_cfg->rdp_ddr_rnr_tables_base_virt);

    rc = ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_0_set(NATC_0, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_1_set(NATC_0, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_natc_ddr_size_set(NATC_0, &ddr_size);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_total_len_set(NATC_0, &total_len);

    for (i = 0; i< natc_tbls_num; i++)
        ag_drv_natc_key_mask_tbl_key_mask_set(i, cfg.tbl_cfg[i].mask);

    /* DHD backup fifo starting addr is (natc_mem_end_addr + 0x1000) & !0xfff
     * so there are some padding used in between NATC table and that table */
    p_dpi_cfg->rnr_tables_mem_used = (int32_t)((((uintptr_t)natc_mem_end_addr + 0x1000) & ~0xfff) - (uintptr_t)p_dpi_cfg->rdp_ddr_rnr_tables_base_virt);
    if (natc_mem_available_size > RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT)
        p_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT;
    else
        p_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE;
    p_dpi_cfg->rnr_tables_mem_used += NATC_MEMORY_RESERVED;

    return (rc ? rc : drv_natc_init(NATC_0, &cfg));
}
#endif /* 63158*/

#else /* 6GEN */

#if defined(CONFIG_RUNNER_FPI)
natc_key_mask fpi_natc_key_mask[FPI_NATC_TBL_NUM] = {
    /* IDX#0, L2, word#2 is VLAN_ETH_TYPE-CRC */
    {{0x00000000, 0x00000000, 0x00000000, 0x00000000,
      0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}},
    /* IDX#1, L3L4 */
    {{0x00000000, 0x00000000, 0x00000000, 0x00000000,
      0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}}
};
#endif

static int data_path_natc_key_mask_cfg(int tbl_idx, natc_table_cfg_t *p_tbl_cfg)
{
#ifndef CONFIG_RUNNER_FPI
    natc_key_mask key_mask_16_byte = NATC_16BYTE_KEY_MASK;

    /* Table specific exceptions */
    switch (tbl_idx)
    {
        case NATC_TBL_IDX_CT:
#if !(IS_ENABLED(CONFIG_BCM_HW_FIREWALL))
            break;;
#endif
#if !defined(CONFIG_UNIFIED_FLOW_NATC_TBL)
        case NATC_TBL_IDX_DS:
        case NATC_TBL_IDX_US:
#else
        case NATC_TBL_IDX_L3:
        case NATC_TBL_IDX_L2:
#endif
        case NATC_TBL_IDX_MCAST:
            memcpy(&p_tbl_cfg->mask, &key_mask_16_byte, sizeof(natc_key_mask));
            bdmf_trace("%s:%d:tbl_idx = %d, tbl_size = %d\n", __func__, __LINE__,
                       tbl_idx, p_tbl_cfg->tbl_size);
            break;

        default:
            /* Error */
            BDMF_TRACE_ERR("Invalid NATC table %d\n",tbl_idx);
            return BDMF_ERR_INTERNAL;
    }
#else /* #if CONFIG_RUNNER_FPI */
    /* Table specific exceptions */
    switch (tbl_idx)
    {
        case FPI_NATC_TBL_IDX_L2:
        case FPI_NATC_TBL_IDX_L3L4:
            memcpy(&p_tbl_cfg->mask, &fpi_natc_key_mask[tbl_idx], sizeof(natc_key_mask));
            break;

        default:
            /* Error */
            BDMF_TRACE_ERR("Invalid NATC table %d\n",tbl_idx);
            return BDMF_ERR_INTERNAL;
    }
    bdmf_trace("%s:%d:tbl_idx = %d, tbl_size = %d\n", __func__, __LINE__,
                   tbl_idx, p_tbl_cfg->tbl_size);
#endif
    return 0;
}

static int _data_path_natc_program_mem_cfg(uint16_t dyn_prog_sec_addr, uint8_t dyn_prog_sec_size)
{
    int rc;

    BUG_ON(!dyn_prog_sec_size);
    /* We assume that dyn_prog_sec_addr for XPE will be same to all images */
#if CHIP_VER >= RDP_GEN_62
    rc = ag_drv_bac_if_bacif_block_bacif_configurations_prgrm_m_prm_set(BACIF_0_NATC_ID,
        (dyn_prog_sec_addr * 4) >> 3, PROJ_DEFS_FIRST_PROCESSING_THREAD_ID,
        (dyn_prog_sec_size * 4) >> 3);
    rc = rc ? rc : ag_drv_bac_if_bacif_block_bacif_configurations_prgrm_m_prm_set(BACIF_1_NATC_ID,
        (dyn_prog_sec_addr * 4) >> 3, PROJ_DEFS_FIRST_PROCESSING_THREAD_ID,
        (dyn_prog_sec_size * 4) >> 3);
#else
    rc = ag_drv_bac_if_bacif_block_bacif_configurations_prgrm_m_prm_set(BACIF_NATC_ID,
        (dyn_prog_sec_addr * 4) >> 3, PROJ_DEFS_FIRST_PROCESSING_MCAST_THREAD_ID,
        (dyn_prog_sec_size * 4) >> 3);
#endif
    return rc;
}

#if IS_ENABLED(CONFIG_BCM_HW_FIREWALL)
static int _data_path_natc_init_ct_tbl(natc_config_t *cfg, rdd_natc_tbl_idx tbl_idx, natc_table_cfg_t *tbl_cfg, dpi_params_t *p_dpi_cfg)
{
    int rc = BDMF_ERR_OK;
    ddr_nat_table_size_t tbl_size;
    uint32_t attempt_tbl_size;
    uint32_t tbl_entry_size = 48; /* total_len_48B */
    int found = 0;

    for (tbl_size = ddr_size_256k; tbl_size > ddr_size_32k; tbl_size--)
    {
        attempt_tbl_size =  _calc_natc_tbl_size(tbl_entry_size, NATC_DEFAULT_BIN_SIZE, tbl_size);
        if (p_dpi_cfg->ddos_tables_mem_size >= attempt_tbl_size)
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        bdmf_trace ("failed to allocate ddos tables memory, avil_mem =0x%x, required = 0x%x\n", p_dpi_cfg->ddos_tables_mem_size, attempt_tbl_size);
        return BDMF_ERR_NOMEM;
    }

    /* Found the suitable match */
    tbl_cfg->tbl_size = tbl_size;

    if (p_dpi_cfg->ddos_tables_mem_size - attempt_tbl_size)
    {
        bdmf_trace ("Wastage (%u Bytes) of DDoS table memory allocated_mem =0x%x, required = 0x%x\n", 
                     p_dpi_cfg->ddos_tables_mem_size - attempt_tbl_size, p_dpi_cfg->ddos_tables_mem_size, attempt_tbl_size);
    }

    /* Setup ct_tbl configuration */
    tbl_cfg->key_len = key_len_16B;
    tbl_cfg->var_cntx = 0;
    tbl_cfg->non_cacheable = 0;
    tbl_cfg->bins = NATC_DEFAULT_BIN_SIZE;
    tbl_cfg->total_entry_len = total_len_48B;
    tbl_cfg->tbl_base_addr = p_dpi_cfg->rdp_ddr_ddos_tables_base_virt;

    rc = data_path_natc_key_mask_cfg(tbl_idx, tbl_cfg);
    if (rc)
        return rc;

    /* Build the table configuration */
    drv_natc_init_build_table_cfg(cfg, tbl_idx, tbl_cfg, p_dpi_cfg);

    return rc;
}
#endif

int data_path_natc_init(dpi_params_t *p_dpi_cfg)
{
    int rc = BDMF_ERR_OK;
    int tbl_idx;
    uint32_t natc_tbls_avail_mem;
    void *tbl_start_addr;
    natc_config_t cfg;
    natc_table_cfg_t tbl_cfg;
    natc_ddr_cfg_natc_ddr_size ddr_size; /* Filled and returned from ddr_size database */
    /* natc_ddr_cfg_total_len struct = tbl7 ... tbl0 */
    natc_ddr_cfg_total_len total_len =
                                    {.total_len_tbl0 = total_len_144B,
                                     .total_len_tbl1 = total_len_144B,
                                     .total_len_tbl2 = total_len_144B,
#if defined(BCM_PON_XRDP)
                                     .total_len_tbl3 = total_len_48B,
#else
                                     .total_len_tbl3 = total_len_48B,   /* CT_lookup table */
#endif
                                     .total_len_tbl4 = total_len_def,
                                     .total_len_tbl5 = total_len_def,
                                     .total_len_tbl6 = total_len_def,
                                     .total_len_tbl7 = total_len_def};
    uint32_t tbl_en_mask = data_path_init_natc_tbl_en_mask_get();
#ifndef CONFIG_RUNNER_FPI
    natc_key_mask key_mask_16_byte = NATC_16BYTE_KEY_MASK;
#endif

    /* Memory for DHD-Offload Backup Queues comes from Runner-Tables-Memory */
    natc_tbls_avail_mem = p_dpi_cfg->rnr_tables_mem_size - RDD_DHD_BACKUP_QUEUE_MEM_SIZE;

#ifdef DQM_MINI_FPM_MODE
    natc_tbls_avail_mem -= MINI_FPM_DQM_DDR_SEGMENT_SIZE;
#endif

    DPI_TRACE("%d\n", rc);

    drv_natc_basic_cfg_init(NATC_0, &cfg, tbl_en_mask);

#if IS_ENABLED(CONFIG_BCM_HW_FIREWALL)
    /* Configure CT_tbl separately as ddr memory comes from its own allocation */
    rc = _data_path_natc_init_ct_tbl(&cfg, NATC_TBL_IDX_CT, &tbl_cfg, p_dpi_cfg);
    if (rc)
        return rc;
#endif

    if (drv_natc_tbl_database_get_tbl_size(&ddr_size, &total_len, tbl_en_mask, natc_tbls_avail_mem))
    {
        bdmf_trace("cant allocate natc tables, no memory\n");
        return BDMF_ERR_NOMEM;
    }
    /* Assign the start address for the first table */
    tbl_start_addr = p_dpi_cfg->rdp_ddr_rnr_tables_base_virt;

    DPI_TRACE("%d\n", rc);

    /* we have 2 NATC TBL sizes:
     * 1) RDD_NATC_NUM_TABLES and
     * 2) NATC_MAX_TABLES_NUM.
     *
     * 1) is a project/software defined value that indicates how many tables that we intend to use, but
     * 2) is the real HW supported value.
     *
     * As long as 1) <= 2), then we can support it.
     * In 6GEN platforms, 1) = 4 and 2) = 8.
     */

    /* Sanity check - shouldn't happen */
    if (RDD_NATC_NUM_TABLES > NATC_MAX_TABLES_NUM)
    {
        bdmf_trace("number of natc tables is not supported.\n");
        return BDMF_ERR_NOT_SUPPORTED;
    }

    for (tbl_idx = 0; tbl_idx < RDD_NATC_NUM_TABLES; tbl_idx++)
    {
        if ((cfg.tbl_en_mask & (0x1 << tbl_idx)) == 0)
            continue;

        /* Setup default configuration */
        tbl_cfg.key_len = key_len_16B;
#if defined(USE_NATC_VAR_CONTEXT_LEN)
        tbl_cfg.var_cntx = 1;
#else
            tbl_cfg.var_cntx = 0;
#endif
        tbl_cfg.non_cacheable = 0;
        tbl_cfg.tbl_size = _natc_tbl_ddr_size_enum(tbl_idx, &ddr_size);
        tbl_cfg.bins = NATC_DEFAULT_BIN_SIZE;
        tbl_cfg.total_entry_len = _natc_tbl_entry_size_enum(tbl_idx, &total_len);
        tbl_cfg.tbl_base_addr = tbl_start_addr;

        DPI_TRACE("%d\n", rc);

        /* Skip CT_tbl since: 1, if NO CT; 2, has CT but configured via DDOS mem */
        if (tbl_idx ==  NATC_TBL_IDX_CT)
            continue;

        rc = data_path_natc_key_mask_cfg(tbl_idx, &tbl_cfg);
        if (rc)
            return rc;

        DPI_TRACE("%d\n", rc);

        /* Build the table configuration */
        drv_natc_init_build_table_cfg(&cfg, tbl_idx, &tbl_cfg, p_dpi_cfg);

        /* Update table start address for next table */
#if defined(CONFIG_RUNNER_FPI)
        if (tbl_idx == FPI_NATC_TBL_IDX_L3L4)
        {
            cfg.tbl_cfg[tbl_idx].memory_shared_mask = 1 << FPI_NATC_TBL_IDX_L2;
        }
        else if (tbl_idx == FPI_NATC_TBL_IDX_L2)
        {
            cfg.tbl_cfg[tbl_idx].memory_shared_mask = 1 << FPI_NATC_TBL_IDX_L3L4;
        }

        /* skip moving start address for the first table, so first
         * 2 tables share the same starting address */
        if (tbl_idx >= FPI_NATC_TBL_IDX_L3L4)
#elif defined(CONFIG_UNIFIED_FLOW_NATC_TBL)
        if (tbl_idx == NATC_TBL_IDX_L3)
        {
            cfg.tbl_cfg[tbl_idx].memory_shared_mask = 1 << NATC_TBL_IDX_L2;
        }
        else if (tbl_idx == NATC_TBL_IDX_L2)
        {
            cfg.tbl_cfg[tbl_idx].memory_shared_mask = 1 << NATC_TBL_IDX_L3;
        }

        /* skip moving start address for the first table, so first
         * 2 tables share the same starting address */
        if (tbl_idx >= NATC_TBL_IDX_L2)
#endif
        {
            tbl_start_addr = (uint8_t*)tbl_start_addr + cfg.tbl_cfg[tbl_idx].key_tbl_size + cfg.tbl_cfg[tbl_idx].res_tbl_size;
        }
        DPI_TRACE("%d\n", rc);
        bdmf_trace("Flow table[%d]:\t\tkey(size@phy_addr) = %d@0x%px, res(size@phy_addr) = %d@0x%px\n",
                   tbl_idx, cfg.tbl_cfg[tbl_idx].key_tbl_size,
                   (void *)cfg.tbl_cfg[tbl_idx].phy_addr.key,
                   cfg.tbl_cfg[tbl_idx].res_tbl_size,
                   (void *)cfg.tbl_cfg[tbl_idx].phy_addr.res);
    }

    DPI_TRACE("%d\n", rc);

    /* marks end of NATC memory */
    natc_mem_end_addr = tbl_start_addr;
    natc_mem_available_size = p_dpi_cfg->rnr_tables_mem_size - (int32_t)((uintptr_t)natc_mem_end_addr - (uintptr_t)p_dpi_cfg->rdp_ddr_rnr_tables_base_virt);
    if (natc_mem_available_size < 0)
    {
        bdmf_trace ("failed to allocate natc tables memory, natc_mem_available_size =0x%x\n", natc_mem_available_size);
        return BDMF_ERR_NOMEM;
    }
#ifdef DQM_MINI_FPM_MODE
    natc_mem_available_size -= MINI_FPM_DQM_DDR_SEGMENT_SIZE;
    if (natc_mem_available_size < 0)
    {
        bdmf_trace ("failed to allocate mini fpm tables memory, natc_mem_available_size =0x%x\n",
            natc_mem_available_size);
        return BDMF_ERR_NOMEM;
    }
#endif

    /* DHD backup fifo starting addr is (natc_mem_end_addr + 0x1000) & !0xfff
     * so there are some padding used in between NATC table and that table */
    p_dpi_cfg->rnr_tables_mem_used = (int32_t)((((uintptr_t)natc_mem_end_addr + 0x1000) & ~0xfff) - (uintptr_t)p_dpi_cfg->rdp_ddr_rnr_tables_base_virt);
    if (natc_mem_available_size > RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT)
        p_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE_EXT;
    else
        p_dpi_cfg->rnr_tables_mem_used += RDD_DHD_BACKUP_QUEUE_MEM_SIZE;

#ifdef DQM_MINI_FPM_MODE
    p_dpi_cfg->rnr_tables_mem_used += MINI_FPM_DQM_DDR_SEGMENT_SIZE;
#endif

    rc = ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_0_set(NATC_0, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_ddr_bins_per_bucket_1_set(NATC_0, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE, NATC_DEFAULT_BIN_SIZE);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_natc_ddr_size_set(NATC_0, &ddr_size);
    rc = rc ? rc : ag_drv_natc_ddr_cfg_total_len_set(NATC_0, &total_len);
#if defined(CONFIG_RUNNER_FPI)
    rc = rc ? rc : ag_drv_natc_key_mask_set(FPI_NATC_TBL_IDX_L2, 0, &fpi_natc_key_mask[FPI_NATC_TBL_IDX_L2]);
    rc = rc ? rc : ag_drv_natc_key_mask_set(FPI_NATC_TBL_IDX_L3L4, 0, &fpi_natc_key_mask[FPI_NATC_TBL_IDX_L3L4]);
#else

#ifndef CONFIG_UNIFIED_FLOW_NATC_TBL
    rc = rc ? rc : ag_drv_natc_key_mask_set(NATC_TBL_IDX_DS, 0, &key_mask_16_byte);
    rc = rc ? rc : ag_drv_natc_key_mask_set(NATC_TBL_IDX_US, 0, &key_mask_16_byte);
#else
    rc = rc ? rc : ag_drv_natc_key_mask_set(NATC_TBL_IDX_L3, 0, &key_mask_16_byte);
    rc = rc ? rc : ag_drv_natc_key_mask_set(NATC_TBL_IDX_L2, 0, &key_mask_16_byte);
#endif
    rc = rc ? rc : ag_drv_natc_key_mask_set(NATC_TBL_IDX_MCAST, 0, &key_mask_16_byte);
#endif

    DPI_TRACE("%d\n", rc);

    rc = rc ? rc : _data_path_natc_program_mem_cfg(p_dpi_cfg->xpe_prog_addr, p_dpi_cfg->xpe_prog_size);
    DPI_TRACE("%d\n", rc);

#if CHIP_VER >= RDP_GEN_62
    rc = rc ? rc : drv_natc_flow_cntr_cfg(NATC_0);
    DPI_TRACE("%d\n", rc);
#endif

    rc = rc ? rc : drv_natc_init(NATC_0, &cfg);
    DPI_TRACE("%d\n", rc);

    return rc;
}

#endif

static int __data_path_rdd_data_struct_init(runner_common_init_cfg_t *cfg, dpi_params_t *p_dpi_cfg)
{
    rdd_init_params_t rdd_init_params = {0};
    uint16_t ddr_sop_offset0 = 0, ddr_sop_offset1 = 0;
    HW_IPTV_CONFIGURATION_STRUCT iptv_hw_config = {};

    rdd_init_params.is_basic = cfg->is_basic;
    if (!cfg->is_basic)
    {
        int rc;

        rc = ag_drv_qm_ddr_sop_offset_get(&ddr_sop_offset0, &ddr_sop_offset1);
        if (rc)
        {
            BDMF_TRACE_ERR("ddr_sop_offset not set\n");
            return rc;
        }
        iptv_hw_config.ddr_sop_offset0 = ddr_sop_offset0;
        iptv_hw_config.ddr_sop_offset1 = ddr_sop_offset1;
        iptv_hw_config.fpm_base_token_size = p_dpi_cfg->fpm_buf_size;

        iptv_hw_config.hn_size0 = cfg->hnsize0;
        iptv_hw_config.hn_size1 = cfg->hnsize1;
    }

    return rdd_data_structures_init(&rdd_init_params, &iptv_hw_config);
}


extern FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;
extern bdmf_phys_addr_t ddr_token_info_phy_addr;
static int __data_path_fpm_and_rnr_dma_init(runner_common_init_cfg_t *cfg, dpi_params_t *p_dpi_cfg)
{
    bdmf_phys_addr_t fpm_base_phys_addr;
    rnr_dma_regs_cfg_t rnr_dma_cfg = {};
    uint32_t addr_hi, addr_lo;
    int rc;

    /* Global FPM configuration, part of RNR DMA configuration should be invoked after fpm_init */
#if CHIP_VER >= RDP_GEN_60
#if defined(BCM_DSL_XRDP) || defined(CONFIG_CPU_RX_FROM_XPM) || defined(CONFIG_CPU_TX_FROM_XPM)
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, ddr_token_info_phy_addr);
    g_fpm_hw_cfg.ddr_token_info_low = addr_lo;
    g_fpm_hw_cfg.ddr_token_info_high = addr_hi;
#endif
#endif

    fpm_base_phys_addr = p_dpi_cfg->rdp_ddr_pkt_base_phys;
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, fpm_base_phys_addr);

    g_fpm_hw_cfg.fpm_base_low = addr_lo;
    g_fpm_hw_cfg.fpm_base_high = addr_hi;

    rnr_dma_cfg.ddr.dma_base = (addr_hi << 12) | (addr_lo >> 20);

    lookup_dma_bufsz_by_fpm_bufsz(&p_dpi_cfg->fpm_buf_size, &rnr_dma_cfg.ddr.dma_buf_size);

    rnr_dma_cfg.ddr.dma_buf_size_mode = p_dpi_cfg->fpm_buf_size_mode;  /* 256x/320x mode */
    g_fpm_hw_cfg.fpm_token_size = p_dpi_cfg->fpm_buf_size;

    /* RNR DMA configuration */
    rnr_dma_cfg.ddr.dma_static_offset = 0;
    rnr_dma_cfg.psram.dma_base = cfg->psram_dma_base_phys_addr >> 20;
    rnr_dma_cfg.psram.dma_buf_size = DMA_BUFSIZE_128;
    rnr_dma_cfg.psram.dma_static_offset = 0;

    rc = drv_rnr_dma_cfg(&rnr_dma_cfg);
    if (rc)
        BDMF_TRACE_ERR("drv_rnr_dma_cfg failed, rc %d\n", rc);

    return rc;
}

#if CHIP_VER >= RDP_GEN_61
/* Set PD congestion control threshold and copy decision profiles */
int qm_basic_config_init(void)
{
    int rc = 0;

    rc = rc ? rc : ag_drv_qm_qm_pd_cong_ctrl_set(DEF_QM_PD_CONGESTION_CONTROL_THRESHOLD);
    
#ifdef BCM68565B0
    rc = rc ? rc : ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_LOW, QM_COPY_DEC_LOW_QUEUE_OCCUPANCY, 0, 0);
    rc = rc ? rc : ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_HIGH, QM_COPY_DEC_HIGH_QUEUE_OCCUPANCY, 0, 1);
    rc = rc ? rc : ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_WAN, QM_COPY_DEC_WAN_QUEUE_OCCUPANCY, 0, 0);
#else
    rc = rc ? rc : ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_LOW, QM_COPY_DEC_LOW_QUEUE_OCCUPANCY, 0);
    rc = rc ? rc : ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_HIGH, QM_COPY_DEC_HIGH_QUEUE_OCCUPANCY, 1);
    rc = rc ? rc : ag_drv_qm_copy_decision_profile_set(QM_COPY_DEC_PROFILE_WAN, QM_COPY_DEC_WAN_QUEUE_OCCUPANCY, 0);
#endif
    
    return rc;
}
#endif

int data_path_runner_common_init(runner_common_init_cfg_t *cfg, dpi_params_t *p_dpi_cfg)
{
    int rc;

    rc = __data_path_fpm_and_rnr_dma_init(cfg, p_dpi_cfg);

    rc = rc ? rc : __data_path_rdd_data_struct_init(cfg, p_dpi_cfg);

    rc = rc ? rc : drv_rnr_frequency_set(cfg->rnr_freq);
    rc = rc ? rc : parser_init(cfg->parser_has_prop_tag);

    rc = rc ? rc : rdp_drv_bkpt_init();

    return rc;
}

#if (CHIP_VER == RDP_GEN_62)
#if (!defined (RDP_SIM))
static uint32_t g_rnr_freq;
static uint32_t g_ubus_freq;
/* wrap SMC functions for UBUS/RNR frequency  */
extern unsigned long get_rdp_freq(unsigned int *rdp_freq);
extern unsigned long get_xrdp_freq(unsigned int *rdp_freq);
extern unsigned long get_ubus_freq(unsigned int *ubus_freq);

int rnr_freq_set(void)
{
#if (!defined(CONFIG_BRCM_QEMU) && !defined(CONFIG_BCM_QEMU_SIM))
#if defined(BCM6837) || defined(BCM6888)
    g_rnr_freq = RNR_FREQ_IN_MHZ_DEFAULT;
    return RNR_FREQ_IN_MHZ_DEFAULT;
#else

    unsigned long rc;
    uint32_t rnr_freq_local;
    
    rc = get_rdp_freq(&rnr_freq_local);
    if (!rc)
    {
        g_rnr_freq = rnr_freq_local;
        return g_rnr_freq;
    }
    BDMF_TRACE_ERR("RNR frequency get failed / use default");
    return RNR_FREQ_IN_MHZ_DEFAULT;
#endif
#else
    return RNR_FREQ_IN_MHZ_DEFAULT;
#endif
}

int ubus_freq_set(void)
{
#if (!defined(CONFIG_BRCM_QEMU) && !defined(CONFIG_BCM_QEMU_SIM))
    unsigned long rc;
    uint32_t ubus_freq_local;

#if defined(BCM6837) || defined(BCM6888) || defined(BCM4918)
    rc = get_xrdp_freq(&ubus_freq_local);
#else
    rc = get_ubus_freq(&ubus_freq_local);
#endif

    if (!rc)
    {
        g_ubus_freq = ubus_freq_local;
        return g_ubus_freq;
    }
    BDMF_TRACE_ERR("UBUS frequency get failed / use default");
#endif
    return UBUS_SLV_FREQ_IN_MHZ_DEFAULT;
}

int rnr_freq_get(void)
{
    return g_rnr_freq;
}

int ubus_freq_get(void)
{
    return g_ubus_freq;
}

#else
int rnr_freq_set(void)
{
    return RNR_FREQ_IN_MHZ_DEFAULT;
}

int ubus_freq_set(void)
{
    return UBUS_SLV_FREQ_IN_MHZ_DEFAULT;
}

int rnr_freq_get(void)
{
    return RNR_FREQ_IN_MHZ_DEFAULT;
}

int ubus_freq_get(void)
{
    return UBUS_SLV_FREQ_IN_MHZ_DEFAULT;
}
#endif
EXPORT_SYMBOL(rnr_freq_get);

#endif

#if defined(CONFIG_BRCM_SMC_BASED) && !defined(CONFIG_BRCM_QEMU)
extern int pmc_xrdp_init(void);
extern int pmc_rccore_power_up(unsigned int rccore_num);
static int pmc_rccore_power_up_all_cores(void)
{
    int pmc_rccore_zone;
    int rc;
    for (pmc_rccore_zone = 0; pmc_rccore_zone < RC_MAX_PMC_CORES; pmc_rccore_zone++)
    {
        rc = pmc_rccore_power_up(pmc_rccore_zone);
        if (rc)
        {
            bdmf_trace("[%s] rc[%d] pmc_rccore_zone[%d]\n",__FUNCTION__, rc, pmc_rccore_zone);
            return -1;
        }
    }
    return 0;
}

int data_path_init_pwr_up(void)
{
    int rc;

    rc = pmc_xrdp_init();
    if (rc)
    {
        bdmf_trace("[%s] pmc_xrdp_init failed rc[%d]\n", __FUNCTION__, rc);
        return rc;
    }

    rc = pmc_rccore_power_up_all_cores();
    if (rc)
        return rc;

#if defined(BCM68375) || defined(BCM68565) || defined(BCM68565B0) || defined(BCM6837) || defined(BCM6888)
    /* read frequency values from SMC and save them to global variables */
    rnr_freq_set();
    ubus_freq_set();
#endif
    return 0;
}
#endif

uint32_t runner_enable(void)
{
    int rc = 0;
    int idx;

    for (idx = 0; idx <= RNR_LAST; idx++)
        rc = rc ? rc : ag_drv_rnr_regs_rnr_enable_set(idx, 1);

    return rc;
}

void print_int_list(int *buff, int size, char *name)
{
    int i;
    bdmf_trace("%s:\n", name);

    bdmf_trace("index: ");
    for (i = 0; i < size; i++)
    {
        bdmf_trace("%03d,", i);
    }
    bdmf_trace("\n");

    bdmf_trace("  val: ");
    for (i = 0; i < size; i++)
    {
        bdmf_trace("%03d,", buff[i]);
    }
    bdmf_trace("\n");
}

#if CHIP_VER >= RDP_GEN_62
void xlif_init(void)
{
    int channel;
    for (channel = 0; channel < XLIF0_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp0_channel_xlif_tx_if_tx_threshold_set(channel, 3);
        ag_drv_xlif_xrdp0_channel_xlif_tx_if_tdm_mode_set(channel, 1);
    }

    for (channel = 0; channel < XLIF1_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp1_channel_xlif_tx_if_tx_threshold_set(channel, 3);
        ag_drv_xlif_xrdp1_channel_xlif_tx_if_tdm_mode_set(channel, 1);
    }
#if !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) && !defined(BCM4918)
    for (channel = 0; channel < XLIF2_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp2_channel_xlif_tx_if_tx_threshold_set(channel, 3);
        ag_drv_xlif_xrdp2_channel_xlif_tx_if_tdm_mode_set(channel, 1);
    }
#endif
}

void xlif_enable(void)
{

    int channel;
    for (channel = 0; channel < XLIF0_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp0_channel_xlif_rx_if_if_dis_set(channel, 0);
        ag_drv_xlif_xrdp0_channel_xlif_tx_if_if_enable_set(channel, 0, 0);
    }

    for (channel = 0; channel < XLIF1_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp1_channel_xlif_rx_if_if_dis_set(channel, 0);
        ag_drv_xlif_xrdp1_channel_xlif_tx_if_if_enable_set(channel, 0, 0);
    }
#if !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) && !defined(BCM4918)
    for (channel = 0; channel < XLIF2_ACTIVE_CHANNELS; channel++)
    {
        ag_drv_xlif_xrdp2_channel_xlif_rx_if_if_dis_set(channel, 0);
        ag_drv_xlif_xrdp2_channel_xlif_tx_if_if_enable_set(channel, 0, 0);
    }
#endif
}

#if !defined(TIMER_VAL_SHIFT_US_TO_1MS)
#define TIMER_VAL_SHIFT_US_TO_1MS 10
#endif

void rdp_block_enable(void)
{
#if defined(CONFIG_BRCM_QEMU) && !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) && !defined(BCM4918)
    xumac_rdp_command_config cmd;
    xumac_rdp_mac_pfc_ctrl   ppp_cntrl;
#endif
    uint8_t idx;
    qm_enable_ctrl qm_enable;
    dsptchr_reorder_cfg_dsptchr_reordr_cfg reorder_cfg_dsptchr_reordr_cfg;
    bdmf_error_t rc = sbpm_free_list_init_wait_for_completion();

    xlif_enable();
    for (idx = BBH_ID_FIRST; idx <= BBH_ID_NUM_LAN; idx++)
    {
        rc = rc ? rc : ag_drv_bbh_rx_general_configuration_enable_set(idx, 1, 1);
    }

    /* enable DISP_REOR */
    ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_get(&reorder_cfg_dsptchr_reordr_cfg);
    reorder_cfg_dsptchr_reordr_cfg.disp_enable = 1;
#if defined(SUPPORT_NEW_BBMSG_THREAD_ID_FORMAT)
    reorder_cfg_dsptchr_reordr_cfg.tsk_free_num_place = 1;
#else
    reorder_cfg_dsptchr_reordr_cfg.tsk_free_num_place = 0;
#endif
    reorder_cfg_dsptchr_reordr_cfg.auto_init_size = 3;
    reorder_cfg_dsptchr_reordr_cfg.dsptch_sm_enh_mod = 1;
    reorder_cfg_dsptchr_reordr_cfg.reordr_par_mod = 1;

    rc = rc ? rc : ag_drv_dsptchr_reorder_cfg_dsptchr_reordr_cfg_set(&reorder_cfg_dsptchr_reordr_cfg);

    /* enable QM */
    rc = rc ? rc : ag_drv_qm_enable_ctrl_get(&qm_enable);
    qm_enable.fpm_prefetch_enable = 1;
    qm_enable.reorder_credit_enable = 1;
    qm_enable.dqm_pop_enable = 1;
    qm_enable.rmt_fixed_arb_enable = 1;
    qm_enable.dqm_push_fixed_arb_enable = 1;
#if defined XRDP_PI2 || defined(XRDP_CODEL)
    qm_enable.aqm_clk_counter_enable = 1;
    qm_enable.aqm_timestamp_counter_enable = 1;
    qm_enable.aqm_timestamp_write_to_pd_enable = 1;
#endif
    rc = rc ? rc : ag_drv_qm_enable_ctrl_set(&qm_enable);
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(0, 1);
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(1, 1);
#if !defined(TOTAL_DMA_COUNT_2)
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(2, 1);
    rc = rc ? rc : ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_en_set(3, 1);
#endif
    rc = rc ? rc : ag_drv_qm_timestamp_res_profile_set(QM_TIMESTAMP_RES_PI2_PROFILE, AQM_PI2_TIME_SHIFT);
    rc = rc ? rc : ag_drv_qm_timestamp_res_profile_set(QM_TIMESTAMP_RES_CODEL_PROFILE, TIMER_VAL_SHIFT_US_TO_1MS + 2);
    rc = rc ? rc : ag_drv_qm_timestamp_res_profile_set(QM_TIMESTAMP_RES_LQ_PROFILE, AQM_LQ_TIME_SHIFT);
    rc = rc ? rc : ag_drv_qm_timestamp_res_profile_set(QM_TIMESTAMP_RES_DEFAULT_PROFILE, DEFAULT_TIME_SHIFT);

    /* enable TCAM */
    rc = rc ? rc : ag_drv_tcam_op_set(TCAM_CMD_INVALIDATE);

#if defined(CONFIG_BRCM_QEMU) && !defined(BCM68375) && !defined(BCM68565) && !defined(BCM68565B0) && !defined(BCM4918)
    /* enable unimac */
    for (idx = 0; idx < NUM_OF_UNIMAC; idx++)
    {
        rc = rc ? rc : ag_drv_xumac_rdp_command_config_get(idx, &cmd);
        cmd.rx_ena = 1;
        cmd.tx_ena = 1;
        cmd.cntl_frm_ena  = 1;
        rc = rc ? rc : ag_drv_xumac_rdp_command_config_set(idx, &cmd);

        rc = rc ? rc : ag_drv_xumac_rdp_mac_pfc_ctrl_get(idx, &ppp_cntrl);
        ppp_cntrl.pfc_stats_en = 1;
        ppp_cntrl.rx_pass_pfc_frm = 1;
        ppp_cntrl.pfc_rx_enbl = 1;
        rc = rc ? rc : ag_drv_xumac_rdp_mac_pfc_ctrl_set(idx, &ppp_cntrl);

        /* interrupt enable*/
        rc = rc ? rc : ag_drv_unimac_misc_unimac_top_unimac_ints_ier_set(idx, 1);
        rc = rc ? rc : ag_drv_xumac_rdp_umac_timestamp_adjust_set(idx, 0, 1, 0);
    }
#endif

    if (rc)
        BDMF_TRACE_ERR("Failed to enable rdp blocks\n");
}

uint32_t data_path_init_fiber(int wan_bbh, rdpa_speed_type speed)
{
    int rc = 0;

#if !defined(BCM4918)
#if (CHIP_VER >= RDP_GEN_62)
    uint8_t agg_pool_sel;
    bdmf_boolean agg_pool_sel_en;
#endif
    /* maybe these globals should be declared in this file ? not ready at this point... */
    /* alternative solution to using extern is to add new functions that retrieve these globals -> TBD */
    extern uint32_t active_ethernet_vic; /* need it for dynamic AE\PON */

    /* used for direct mode - XGPON ignore ploam CRC */
    rdd_mac_type_cfg(wan_bbh);

    /* Restore FPM global configuration to ensure consistent state after mode switch */
    rdd_update_global_fpm_cfg();

    /* BBH-RX mactype init */
    rc = bbh_rx_pon_init(wan_bbh);

    /* BBH-TX mactype init */
    rc = rc ? rc : bbh_tx_pon_init(wan_bbh);
#if (CHIP_VER >= RDP_GEN_62)
    rc = rc ? rc : ag_drv_qm_global_cfg_aggregation_ctrl2_get(&agg_pool_sel_en, &agg_pool_sel);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrcfg_tx2_set(BBH_TX_WAN_ID, agg_pool_sel, agg_pool_sel);
#endif

    /* DISPATCHER mactype init */
#if defined (BCM6837)
    rc = rc ? rc : dispatcher_reorder_wantype_init(DISP_REOR_VIQ_BBH_RX10_NORMAL, DISP_REOR_VIQ_BBH_PON_RX_EXCL,
        active_ethernet_vic); /* AE VIQ is similar to PON VIQ, so no special configuration to exclude it */
#else
    rc = rc ? rc : dispatcher_reorder_wantype_init(DISP_REOR_VIQ_BBH_PON_RX_NORMAL, DISP_REOR_VIQ_BBH_PON_RX_EXCL,
        active_ethernet_vic);
#endif

    /* QM mactype init */
    rc = rc ? rc : qm_wantype_init(wan_bbh, speed);

    /* RUNNER mactype init */
    BUG_ON(wan_bbh == MAC_TYPE_EMAC);

    if (wan_bbh == MAC_TYPE_EPON)
    {
        rc = rc ? rc : rdd_tm_epon_cfg();
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bb_destination_table_set(BB_ID_TX_PON_ETH_STAT);
    }
    else
    {
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bb_destination_table_set(BB_ID_TX_PON_ETH_PD);
    }

    /* configure bbh-tx fifo size */
    if (wan_bbh == MAC_TYPE_EPON)
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bbh_tx_fifo_size_set(BBH_TX_EPON_PD_FIFO_SIZE_0_7);
    else
    {
        rc = rc ? rc : rdd_ag_us_tm_wan_0_bbh_tx_fifo_size_set(BBH_TX_GPON_PD_FIFO_SIZE_0_7);
    }
    if (rc)
        BDMF_TRACE_ERR("Failed to initialize drivers for wantype %d", wan_bbh);

    /* Enable ghost\dbr reporting */
    rdd_ghost_reporting_mac_type_init(wan_bbh);
    rc = rc ? rc : rdd_ghost_reporting_timer_set();

    if (wan_bbh == MAC_TYPE_EPON || wan_bbh == MAC_TYPE_GPON)
        rc = rc ? rc : rdd_ag_us_tm_bbh_tx_us_wan_0_fifo_bytes_threshold_set(BBH_TX_FIFO_BYTES_WAN_1G_LIMIT);
    else
        rc = rc ? rc : rdd_ag_us_tm_bbh_tx_us_wan_0_fifo_bytes_threshold_set(BBH_TX_FIFO_BYTES_WAN_10G_LIMIT);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize drivers for wantype %d", wan_bbh);

#ifdef BUFFER_CONGESTION_MGT
    rc = rdd_buffer_congestion_mgt_init(FPM_DS_UG);
    rc = rc ? rc : rdd_buffer_congestion_mgt_init(FPM_US_UG);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to initialize buffer congestion management\n");
    }
#endif
#endif /* !BCM4918 */

    return rc;
}

void bbh_rx_reset_dma(bbh_id_e bbh_id, int array_idx, int dma_periph_bit, int bbid)
{
    extern uint8_t dma_bb_source_rx_new[NUM_OF_PERIPHERALS_PER_DMA];
    bbh_rx_general_configuration_rxrstrst general_configuration_rxrstrst;

    dma_bb_source_rx_new[array_idx] = bbid;
    drv_dma_data_path_sdma_init();
    /* if traffic pass need to reset DMA POINTERS_RESET (PTRRST) bit 3, BBH_RX.BBH_RX.BBHRX_General_configuration.RXRSTRST (bit 7)*/

    ag_drv_dma_config_ptrrst_set(1, 1 << dma_periph_bit);
    ag_drv_dma_config_ptrrst_set(1, 0);

    ag_drv_bbh_rx_general_configuration_rxrstrst_get(bbh_id, &general_configuration_rxrstrst);
    general_configuration_rxrstrst.sdmarst = 1;
    ag_drv_bbh_rx_general_configuration_rxrstrst_set(bbh_id, &general_configuration_rxrstrst);
    general_configuration_rxrstrst.sdmarst = 0;
    ag_drv_bbh_rx_general_configuration_rxrstrst_set(bbh_id, &general_configuration_rxrstrst);
}

int (*data_path_port_cfg_switch_fn)(m_port_cfg_t port_cfg) = NULL;

int data_path_port_cfg_switch(m_port_cfg_t port_cfg)
{
    if (data_path_port_cfg_switch_fn)
        return data_path_port_cfg_switch_fn(port_cfg);

    return 0;
}

uint32_t data_path_init_gbe(rdpa_emac wan_emac)
{
    int rc = 0;
    bbh_rx_mac_mode mac_mode;

    /* maybe these globals should be declared in this file ? not ready at this point... */
    /* alternative solution to using extern is to add new functions that retrieve these globals -> TBD */
    extern uint8_t dma_bb_source_rx_new[NUM_OF_PERIPHERALS_PER_DMA];
    extern bbh_id_e port_bbh_mapping[rdpa_port_type__num_of][PROJ_DEFS_NUMBER_OF_VPORTS];

#if !defined(BCM4918)
    /* QM mactype init */
    rc = qm_wantype_init(MAC_TYPE_EMAC, rdpa_speed_none); /* Speed is ignored for EMAC when configuring QM mactype */

#ifdef BBH_ID_AE_DEFINED
    if (wan_emac == (rdpa_emac)BBH_ID_AE)
    {
#ifndef BCM6837
        uint32_t viq_en;
        extern uint32_t active_ethernet_vic; /* need it for dynamic AE\PON */
#endif
        rc = bbh_rx_cfg(BBH_ID_AE, 0);

#ifndef BCM6837
        /* enable AE viq */
        if (!rc)
        {
            rc = ag_drv_dsptchr_reorder_cfg_vq_en_get(&viq_en);
            if (!rc)
            {
                viq_en = DISP_REOR_AE_BBH_VIQ_EN(viq_en, active_ethernet_vic);
                rc = ag_drv_dsptchr_reorder_cfg_vq_en_set(viq_en);
            }
        }
#endif
		bbh_rx_reset_dma(BBH_ID_AE, PORT_DMA_ARRAY_IDX, PORT_DMA_RST_BIT, BB_ID_RX_BBH_AE);

        /* write to US core fifo size of LAN (used in fw to check egress-ingress)*/
        rdd_ag_us_tm_wan_0_bbh_tx_fifo_size_set(BBH_LAN_TX_FIFO_SIZE);
    }
#endif
#endif

    /* mac mode as wan gbe */
    mac_mode.macmode = 0;
    mac_mode.gponmode = 0;
    mac_mode.macvdsl = 0;
    mac_mode.maciswanen = 0; /* Set PROCESSING_RX_DESCRIPTOR::emac bit for all emac ports, including GBE. */
    mac_mode.maciswan = 0;

    /* BBH-RX mactype init. Get BBH ID from wan emac*/
    rc = rc ? rc : ag_drv_bbh_rx_mac_mode_set(port_bbh_mapping[rdpa_port_emac][wan_emac], &mac_mode);

#ifdef BUFFER_CONGESTION_MGT
    rc = rdd_buffer_congestion_mgt_init(FPM_DS_UG);
    rc = rc ? rc : rdd_buffer_congestion_mgt_init(FPM_US_UG);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to initialize buffer congestion management\n");
    }
#endif

    return rc;
}

extern int bbh_rx_buff_chunks_profile[NUM_OF_PERIPHERALS_PER_DMA];
extern int bbh_rx_buff_offsets_profile[NUM_OF_PERIPHERALS_PER_DMA];
extern bbh_rx_sdma_profile_t *g_bbh_rx_sdma_profile;
extern bbh_tx_dma_profile_t *g_bbh_tx_dma_profile;
extern bbh_tx_sdma_profile_t *g_bbh_tx_sdma_profile;
extern bbh_tx_ddr_profile_t *g_bbh_tx_ddr_profile;
extern uint8_t bbh_tx__sdma_bb_id_per_bbhtx[NUM_OF_PERIPHERALS_PER_DMA];
extern uint8_t bbh_rx__sdma_bb_id_per_bbhrx[NUM_OF_PERIPHERALS_PER_DMA];
extern uint8_t calculate_buffers_offset_tx_new[NUM_OF_PERIPHERALS_PER_DMA];
//extern uint8_t dma_bbh_tx_buff_num_new[NUM_OF_PERIPHERALS_PER_DMA];
extern uint8_t bbh_tx_buff_num_new[NUM_OF_PERIPHERALS_PER_DMA];


static void bbh_rx_profiles_init(void)
{
    uint8_t bbh_id;
    bbh_rx_sdma_chunks_cfg_t *bbh_rx_sdma_cfg;

    g_bbh_rx_sdma_profile = (bbh_rx_sdma_profile_t *)xrdp_alloc(sizeof(bbh_rx_sdma_profile_t));

    for (bbh_id = 0; bbh_id < BBH_ID_NUM; bbh_id++)
    {
        bbh_rx_sdma_cfg = &(g_bbh_rx_sdma_profile->bbh_rx_sdma_chunks_config[bbh_id]);
        bbh_rx_sdma_cfg->sdma_bb_id = bbh_rx__sdma_bb_id_per_bbhrx[bbh_id];

        bbh_rx_sdma_cfg->sdma_chunks = bbh_rx_buff_chunks_profile[bbh_id];
        bbh_rx_sdma_cfg->first_chunk_idx = bbh_rx_buff_offsets_profile[bbh_id];
        if (bbh_id==BBH_ID_PON)
        {
            ag_drv_bbh_rx_wan_flow_counters_gemctrinit_set(bbh_id, 1, 0);
        }
    }
}

static void bbh_tx_profiles_init(dpi_params_t *dpi_params)
{
    uint8_t tx_bbh_id;
    bbh_tx_bbh_dma_cfg *bbh_tx_dma_cfg;
    bbh_tx_bbh_sdma_cfg *bbh_tx_sdma_cfg;
    bbh_tx_bbh_ddr_cfg *bbh_tx_ddr_cfg;

    g_bbh_tx_dma_profile = (bbh_tx_dma_profile_t *)xrdp_alloc(sizeof(bbh_tx_dma_profile_t));
    g_bbh_tx_sdma_profile = (bbh_tx_sdma_profile_t *)xrdp_alloc(sizeof(bbh_tx_sdma_profile_t));
    g_bbh_tx_ddr_profile = (bbh_tx_ddr_profile_t *)xrdp_alloc(sizeof(bbh_tx_ddr_profile_t));

    for (tx_bbh_id = BBH_TX_ID_FIRST; tx_bbh_id < BBH_TX_ID_NUM; tx_bbh_id++)
    {
        bbh_tx_dma_cfg = &(g_bbh_tx_dma_profile->bbh_tx_dma_cfg[tx_bbh_id]);
        bbh_tx_dma_cfg->dmasrc =  bbh_tx__sdma_bb_id_per_bbhtx[(tx_bbh_id*2)+1];
        bbh_tx_dma_cfg->descbase = calculate_buffers_offset_tx_new[tx_bbh_id*2];
        bbh_tx_dma_cfg->descsize = bbh_tx_buff_num_new[tx_bbh_id*2];

        bbh_tx_sdma_cfg = &(g_bbh_tx_sdma_profile->bbh_tx_sdma_cfg[tx_bbh_id]);
        bbh_tx_sdma_cfg->sdmasrc = bbh_tx__sdma_bb_id_per_bbhtx[tx_bbh_id*2];
        bbh_tx_sdma_cfg->descbase = calculate_buffers_offset_tx_new[tx_bbh_id*2+1];
        bbh_tx_sdma_cfg->descsize = bbh_tx_buff_num_new[tx_bbh_id*2+1];

        bbh_tx_ddr_cfg = &(g_bbh_tx_ddr_profile->bbh_tx_ddr_cfg[tx_bbh_id]);
        lookup_bbh_tx_bufsz_by_fpm_bufsz(&dpi_params->fpm_buf_size, &bbh_tx_ddr_cfg->bufsize);

        bbh_tx_ddr_cfg->byteresul = RES_1B;
        bbh_tx_ddr_cfg->ddrtxoffset = 0;
        /* MIN size = 0x4 - MAX size = 0x40  where to check values?*/
        bbh_tx_ddr_cfg->hnsize0 = 0x20;
        bbh_tx_ddr_cfg->hnsize1 = 0x20;
    }
    return;
}

static void ubus_bridge_init(void)
{
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(0, 2, 2); // ubus_requ_id, cmd_space, data_space 1
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(1, 2, 2); // ubus_requ_id, cmd_space, data_space 3
#if !defined(TOTAL_DMA_COUNT_2)
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(2, 2, 2); // ubus_requ_id, cmd_space, data_space 3
    ag_drv_ubus_requ_xrdp_ubus_requester_xrdp_ubus_rqstr_hyst_ctrl_set(3, 2, 2); // ubus_requ_id, cmd_space, data_space 4
#endif
}

static int fpm_init(dpi_params_t *dpi_params)
{
    bdmf_error_t rc;
    bdmf_boolean reset_req = 1;

    fpm_pool1_intr_sts interrupt_status = FPM_INTERRUPT_STATUS;
    fpm_pool1_intr_msk interrupt_mask = FPM_INTERRUPT_MASK;
    uint16_t timeout = 0;
    fpm_fpm_bb_misc bb_misc;
    fpm_pool_cfg pool_cfg = {};

    pool_cfg.fp_buf_size = 0;
    pool_cfg.pool_base_address = 0;
    pool_cfg.pool_base_address_pool2 = 0;

    bdmf_trace("fpm_init buf size is =%d\n", dpi_params->fpm_buf_size);
    rc = ag_drv_fpm_pool1_xon_xoff_cfg_set(0, 0);

    rc = rc ? rc : ag_drv_fpm_fpm_bb_misc_get(&bb_misc);
#if defined(SUPPORT_NEW_BBMSG_THREAD_ID_FORMAT)
    bb_misc.old_task_num = 0;
#else
    bb_misc.old_task_num = 1;
#endif
#if defined(POOLNUM_ENHANCEMENT) && !defined(RDP_SIM)
    /* POOL_0_SIZE 0: 6 tkns, 1: 7 tkns, 2: 8 tkns(default), 3: 20 tkns,*/
    rc = rc ? rc : drv_fpm_pool0_encode(dpi_params->fpm_pool_size_tokens_set & 0xff, &bb_misc.pool_0_size);
    /* POOL_0_SIZE 0: 4 tkns(default), 1: 5 tkns, 2: 6 tkns, 3: 8 tkns,*/
    rc = rc ? rc : drv_fpm_pool1_encode((dpi_params->fpm_pool_size_tokens_set >> 8) & 0xff, &bb_misc.pool_1_size);
#endif

    bb_misc.alc_fst_ack = 1;
    rc = rc ? rc : ag_drv_fpm_fpm_bb_misc_set(&bb_misc);

    rc = rc ? rc : ag_drv_fpm_init_mem_set(1);

    /* polling until reset is finished */
    rc = rc ? rc : ag_drv_fpm_init_mem_get(&reset_req);
    while (!rc && reset_req && timeout <= FPM_INIT_TIMEOUT)
    {
        xrdp_usleep(FPM_POLL_SLEEP_TIME / 2);
        rc = rc ? rc : ag_drv_fpm_init_mem_get(&reset_req);
        timeout++;
    }
#ifndef CONFIG_BRCM_QEMU_NO_INDIRECT
    if (timeout == FPM_INIT_TIMEOUT)
        rc = rc ? rc : BDMF_ERR_INTERNAL;
#endif

    /* enable the fpm pool */
    rc = rc ? rc : ag_drv_fpm_pool1_en_set(1);

    rc = rc ? rc : ag_drv_fpm_pool_cfg_set(&pool_cfg);


    /* fpm configurations */
    /* fpm interrupts */
    rc = rc ? rc : ag_drv_fpm_pool1_intr_sts_set(&interrupt_status);
    rc = rc ? rc : ag_drv_fpm_pool1_intr_msk_set(&interrupt_mask);

    /* FPM Driver initialization + Token adjustment */
    rc = rc ? rc : drv_fpm_init(dpi_params);

    if (rc)
        BDMF_TRACE_ERR("Failed to initialize fpm driver. rc = %d\n", rc);

    /* Initialize minifpm */
    drv_fpm_data_path_mini_fpm_init(FPM_FPMINI_16K_TOKENS);
    return rc;
}

static int rdp_hash_init(dpi_params_t *dpi_params)
{
    hash_config_t hash_cfg = {};

    /* tbl_num is the number of configured tables (IPTV + LOCAL_IP = 2) (LOCAL_IP if CONFIG_RUNNER_CSO_BY_HASH) */
    hash_cfg.tbl_num = HASH_TABLE_LAST;

    /* IPTV table configuration */
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].tbl_size = dpi_params->iptv_table_size;
#if !defined(NO_HASH_CAM)
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].cam_en = 1;
#endif
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].int_ctx_size = 3;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].ext_ctx_size = 0;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].search_depth_per_engine = 16;

    /* 32 bit key */
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].maskl = HASH_TABLE_IPTV_KEY_MASK_LO;
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_IPTV)].maskh = HASH_TABLE_IPTV_KEY_MASK_HI;
#if defined(CONFIG_RUNNER_CSO_BY_HASH)
    /* LOCAL_IP table configuration for CSO check (always configured for XRDP RGEN6.2+) */
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_LOCAL_IP)].tbl_size = hash_max_128_entries_per_engine;
#if !defined(NO_HASH_CAM)
    hash_cfg.tbl_cfg[GET_SW_TABLE_ID(HASH_TABLE_LOCAL_IP)].cam_en = 1;
#endif
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_LOCAL_IP)].int_ctx_size = 3;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_LOCAL_IP)].ext_ctx_size = 0;
    hash_cfg.tbl_init[GET_SW_TABLE_ID(HASH_TABLE_LOCAL_IP)].search_depth_per_engine = 16;

    /* Full 60 bit key (IPv4 or IPv6 CRC) */
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_LOCAL_IP)].maskl = 0xFFFFFFFF;
    hash_cfg.mask[GET_SW_TABLE_ID(HASH_TABLE_LOCAL_IP)].maskh = 0x0FFFFFFF;
#endif
    /* reset hash memory */
    return drv_hash_init(&hash_cfg);
}


int xrdp_data_path_init(dpi_params_t *dpi_params)
{
    bdmf_error_t rc;

    bdmf_trace("INFO: %s#%d: Start.\n", __FUNCTION__, __LINE__);
    QEMU_LOG("INFO: %s#%d: Driver init.\n", __FUNCTION__, __LINE__);
    ru_init();
    QEMU_LOG("INFO: %s#%d: Driver init.\n", __FUNCTION__, __LINE__);

#if defined(CONFIG_BRCM_SMC_BASED) && !defined(CONFIG_BRCM_QEMU)
    /* call SMC to turn on rnr cores*/
    rc = data_path_init_pwr_up();
    BDMF_TRACE_RET_IF_COND(rc, rc, "ERR: data_path_init_pwr_up failed\n");
#elif defined(BCM4918)
    rnr_freq_set();
    ubus_freq_set();
#endif

    ubus_bridge_init();
#if !defined(BCM4918)
    dpi_params->port_profiles[BBH_ID_PON].port_enable = 1;
    dpi_params->port_profiles[BBH_ID_PON].port_speed = PORT_10_GB;
#endif

    rc = bbh_rx_prepare_profile(&dpi_params->port_profiles[0]);

#if defined(BBH_ID_AE_DEFINED) && !defined(BCM6837) /* fix to jira SWBCACPE-68821 */
    /* enable AE to prepare VIQ for DSPTCHR and BBH_RX */
    dpi_params->port_profiles[BBH_ID_AE].port_enable = 1;
    dpi_params->port_profiles[BBH_ID_AE].port_speed = PORT_10_GB;
#endif

    bbh_rx_profiles_init();
    bbh_tx_profiles_init(dpi_params);

    rc = rc ? rc : fpm_init(dpi_params);
    rc = rc ? rc : qm_init();
    /* drv_cnpl_data_path_init should be before runner_init as runner_init uses counter dynamics offset */
    rc = rc ? rc : drv_cnpl_data_path_init(CNPL_POLICER_COLOR_AWARE_ENABLE, 1);
    rc = rc ? rc : runner_init();
#ifdef CONFIG_BCM_PTM
    rc = rc ? rc : ptm_satellite_timer_sync();
#endif
    rc = rc ? rc : bbh_rx_init(BBH_ID_FIRST, (BBH_ID_NUM_LAN + 1), skip_bbh_rx_init, &dpi_params->port_profiles[0]);
    rc = rc ? rc : bbh_tx_lan_init(BBH_ID_QM_COPY);
    rc = rc ? rc : bbh_tx_lan_init(BBH_TX_ID_LAN0);
#if !defined(TOTAL_DMA_COUNT_2)
    rc = rc ? rc : bbh_tx_lan_init(BBH_TX_ID_LAN1);
    rc = rc ? rc : bbh_tx_lan_init(BBH_TX_ID_LAN2);
#endif
    rc = rc ? rc : drv_qm_data_path_qm_aggregation_init();
    rc = rc ? rc : sbpm_init();
    rc = rc ? rc : drv_dma_data_path_sdma_init();
    rc = rc ? rc : dispatcher_reorder_init(&dpi_params->port_profiles[0]);

    dpi_params->xpe_prog_addr = image_0_dyn_code_func;
    dpi_params->xpe_prog_size = DYNAMIC_SECTION_SIZE_PER_TASK; 
    rc = rc ? rc : data_path_natc_init(dpi_params);

    bdmf_fastlock_init(&nat_cache_lock);

    rc = rc ? rc : rdp_hash_init(dpi_params);
    xlif_init();
#ifdef DCL_SUPPORT
    dcl_init();
#endif

    if (rc)
    {
        bdmf_trace("Error: %s#%d: rc = %d, End.\n", __FUNCTION__, __LINE__, rc);
        return rc;
    }
    bdmf_trace("INFO: %s#%d: Enable Accelerators.\n", __FUNCTION__, __LINE__);
    rdp_block_enable();

    bdmf_trace("INFO: %s#%d: End.\n", __FUNCTION__, __LINE__);
    return rc;
}



#endif

#if !defined(RDP_SIM) && defined(BCM_DSL_XRDP)
uint8_t port_speed_e_to_tm_speed(port_speed_e speed_e)
{
    /* tm_speed is in unit of 100Mbps, so 10=1Gbps/100=10Gbps */
    switch (speed_e)
    {
    case PORT_1_GB:
        return 10;
    case PORT_2_5_GB:
        return 25;
    case PORT_5_GB:
        return 50;
    case PORT_10_GB:
        return 100;
    case PORT_SPEED_UNKNOWN:
        return 0;
    default:
        break;
    }
    return 0;
}

void sort_tm_speed(const uint8_t speed[], rdpa_emac rank[])
{
    int i, j, max_idx;
    rdpa_emac temp;

    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES; i++)
        rank[i] = i;

    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES - 1; i++)
    {
        /* Find the index of the maximum speed */
        max_idx = i;
        for (j = i + 1; j < BBH_TX_NUM_OF_LAN_QUEUES; j++)
        {
            if (speed[rank[j]] > speed[rank[max_idx]])
            {
                max_idx = j;
            }
        }

        /* Swap the indices */
        temp = rank[i];
        rank[i] = rank[max_idx];
        rank[max_idx] = temp;
    }

    for (i = 0; i < BBH_TX_NUM_OF_LAN_QUEUES; i++)
    {
        BDMF_TRACE_INFO("Rank_%u, port_num=%d, speed=%u\n", i, (int)rank[i], speed[rank[i]]);
    }
}
#endif

#if defined(RDP_UFC) 
#if (defined(BCM6888) || defined(BCM68375) || defined(BCM4918))
int32_t data_path_if_4radio_skip_qm_cfg(int32_t idx)
{
    int32_t skip = 0;
    if (idx == QM_QUEUE_DHD_TX_POST_3)
    {
        skip = 1;
    }
    return skip;
}
#endif

uint32_t data_path_if_skip_qm_cfg(uint32_t idx)
{
    uint32_t skip = 0;
#if !defined(CONFIG_CPU_RX_FROM_XPM)
    if ((idx == QM_QUEUE_CPU_RX)  || (idx == QM_QUEUE_CPU_RX_COPY_NORMAL) || (idx == QM_QUEUE_CPU_RX_COPY_EXCLUSIVE) || (idx == QM_QUEUE_CPU_RX_COPY_GDX))
#else
    if ((idx == QM_QUEUE_CPU_RX_NORMAL) || (idx == QM_QUEUE_CPU_RX_EXCLUSIVE) || (idx == QM_QUEUE_CPU_RX_GDX) ||
        (idx == QM_QUEUE_CPU_RX_CSO_NORMAL) || (idx == QM_QUEUE_CPU_RX_CSO_GDX))
#endif
    {
        skip = 1;
    }
#if !defined(BCM68565) && !defined(BCM68565B0)
    else if ((idx == QM_QUEUE_DHD_TX_POST_0)  || (idx == QM_QUEUE_DHD_TX_POST_1)  || (idx == QM_QUEUE_DHD_TX_POST_2))
#else
    else if ((idx == QM_QUEUE_DHD_TX_POST_0)  || (idx == QM_QUEUE_DHD_TX_POST_1)) 
#endif
    {
        skip = 1;
    }
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
#if defined(BCM6837)
    else if ((idx == QM_QUEUE_PKTGEN_REPROCESSING_UDP) || (idx == QM_QUEUE_PKTGEN_REPROCESSING_TCP) || (idx == QM_QUEUE_TCPSPDTEST_DOWNLOAD)|| (idx == QM_QUEUE_TCPSPDTEST_UPLOAD))
#else
#ifdef TCP_SPDTEST_C_CODE
    else if ((idx == QM_QUEUE_PKTGEN_REPROCESSING) || (idx == QM_QUEUE_TCPSPDTEST_DOWNLOAD)|| (idx == QM_QUEUE_TCPSPDTEST_UPLOAD))
#else
    else if ((idx == QM_QUEUE_PKTGEN_REPROCESSING) || (idx == QM_QUEUE_TCPSPDTEST))
#endif
#endif
    {
        skip = 1;
    }
#endif
#if defined(CONFIG_RUNNER_SPU_OFFLOAD)
    else if (idx == QM_QUEUE_SPU_REQUEST)
    {
        skip = 1;
    }
#endif
#if !defined(BCM_PON_XRDP)
#if defined(BCM63158)
    else if (idx == QM_QUEUE_DROP_PACKET)
    {
        skip = 1;
    }
#endif
#if defined(CONFIG_RUNNER_FPI)
    else if ((idx == QM_QUEUE_IP_FRAGMENTATION) || (idx == QM_QUEUE_IP_REASSEMBLY))
    {
        skip = 1;
    }
#endif
#endif
#if defined(RDP_UFC)
    if (idx == QM_QUEUE_REPROC_IPTV)
    {
        skip = 1;
    }
#endif
    return skip;
}
#endif

#if ((CHIP_VER >= RDP_GEN_62) && defined(RDPC_PON_XRDP))
void clear_wan_tm_scheduling_queue_table(void)
{
    uint32_t queue_idx;
    SCHEDULING_QUEUE_DESCRIPTOR_STRUCT queue_descriptor = {};
    
    /* Clear TM scheduling queue descriptors to remove stale scheduler_index and other fields from previous mode */
    for (queue_idx = 0; queue_idx < RDD_PON_TM_SCHEDULING_QUEUE_TABLE_SIZE; queue_idx++)
    {
        rdd_scheduler_queue_set(TM_PON_DSL_AE, queue_idx, &queue_descriptor);
    }
}
#endif /* ((CHIP_VER >= RDP_GEN_62) && defined(RDPC_PON_XRDP)) */
