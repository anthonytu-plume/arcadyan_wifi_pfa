/*
* <:copyright-BRCM:2016:proprietary:standard
*
*    Copyright (c) 2016 Broadcom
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

#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_common.h"
#include "rdd.h"
#include "rdd_dhd_helper.h"
#include "rdpa_platform.h"
#include "rdpa_dhd_helper_basic.h"
#include "rdpa_dhd_helper_ex.h"
#include "rdp_drv_dhd.h"
#include "rdpa_port_int.h"
#include "rdpa_cpu_ex.h"
#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
#include "rdpa_spdtest_common_ex.h"
#include "rdd_spdsvc.h"
#endif

static rdpa_dhd_data_stat_t accumulative_dhd_data_stat[RDPA_MAX_RADIOS] = {};

rdpa_dhd_data_stat_t *rdpa_get_accumulative_dhd_data_stat(uint32_t radio_idx)
{
    if (radio_idx >= RDPA_MAX_RADIOS)
        return NULL;

    return &accumulative_dhd_data_stat[radio_idx];
}

typedef struct
{
    uint32_t counter_group_id;
    uint16_t counter_id;
    uint16_t offset_in_struct;
    uint16_t radio_idx_mult;
} rdpa_dhd_cntrs_and_offsets_t;

static rdpa_dhd_cntrs_and_offsets_t dhd_cntrs_and_offsets[] =
{
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_RX_ALLOC_FAIL_0, offsetof(rdpa_dhd_data_stat_t, dhd_rx_alloc_fail), 1},
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FPM_DROP_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_fpm_drop), 1},
#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_RDC_DROP_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_rdc_drop), 1},
#endif
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FR_FULL_0_AC_0 + 0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_bk_full), 5},
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FR_FULL_0_AC_0 + 1, offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_be_full), 5},
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FR_FULL_0_AC_0 + 2, offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_vi_full), 5},
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FR_FULL_0_AC_0 + 3, offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_vo_full), 5},
    {CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FR_FULL_0_AC_0 + 4, offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_bc_mc_full), 5},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_POST_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_post_packets), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_COMPLETE_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_complete_packets), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_RX_COMPLETE_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_rx_complete_packets), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_DROP_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_drop_packets), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_BQ_TX_DROP_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_bq_tx_drop_packets), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_CMPL_DUMMY_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_cmpl_dummy_packets), 1},
#ifdef DHD_PCAP_SUPPORT
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_PCAP_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_pcap_packets), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_PCAP_DROPS_0, offsetof(rdpa_dhd_data_stat_t, dhd_tx_pcap_drops), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_RX_PCAP_PKTS_0, offsetof(rdpa_dhd_data_stat_t, dhd_rx_pcap_packets), 1},
    {CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_RX_PCAP_DROPS_0, offsetof(rdpa_dhd_data_stat_t, dhd_rx_pcap_drops), 1},
#endif
    {BDMF_INDEX_UNASSIGNED, BDMF_INDEX_UNASSIGNED, BDMF_INDEX_UNASSIGNED, BDMF_INDEX_UNASSIGNED},
};

static void dhd_init_cfg_dump(rdpa_dhd_init_cfg_t *init_cfg)
{
    bdmf_trace("Initial configuration\n");
    bdmf_trace("=================================\n");
    bdmf_trace("\trx_post_flow_ring_base_addr : %px\n", init_cfg->rx_post_flow_ring_base_addr);
    bdmf_trace("\ttx_post_flow_ring_base_addr : %px\n", init_cfg->tx_post_flow_ring_base_addr);
    bdmf_trace("\trx_complete_flow_ring_base_addr : %px\n", init_cfg->rx_complete_flow_ring_base_addr);
    bdmf_trace("\ttx_complete_flow_ring_base_addr : %px\n", init_cfg->tx_complete_flow_ring_base_addr);
    bdmf_trace("\n");
    bdmf_trace("\tr2d_wr_arr_base_addr : %px, phys_addr : %px\n", init_cfg->r2d_wr_arr_base_addr, (void *)(uintptr_t)init_cfg->r2d_wr_arr_base_phys_addr);
    bdmf_trace("\td2r_rd_arr_base_addr : %px, phys_addr : %px\n", init_cfg->d2r_rd_arr_base_addr, (void *)(uintptr_t)init_cfg->d2r_rd_arr_base_phys_addr);
    bdmf_trace("\tr2d_rd_arr_base_addr : %px, phys_addr : %px\n", init_cfg->r2d_rd_arr_base_addr, (void *)(uintptr_t)init_cfg->r2d_rd_arr_base_phys_addr);
    bdmf_trace("\td2r_wr_arr_base_addr : %px, phys_addr : %px\n", init_cfg->d2r_wr_arr_base_addr, (void *)(uintptr_t)init_cfg->d2r_wr_arr_base_phys_addr);
    bdmf_trace("\ttx_post_mgmt_arr_base_addr : %px, phys_addr : %px\n", init_cfg->tx_post_mgmt_arr_base_addr, (void *)(uintptr_t)init_cfg->tx_post_mgmt_arr_base_phys_addr);
    bdmf_trace("\n");

    bdmf_trace("\tDoorbell Post Wakeup register : phy_addr: 0x%x, virt_addr: %px\n", init_cfg->dongle_wakeup_register, init_cfg->dongle_wakeup_register_virt);
    bdmf_trace("\tDoorbell Complete Wakeup register : phy_addr: 0x%x, virt_addr: %px\n", init_cfg->dongle_wakeup_register_2, init_cfg->dongle_wakeup_register_2_virt);
    bdmf_trace("\tDoorbell ISR : %px\n", init_cfg->doorbell_isr);
    bdmf_trace("\tDoorbell CTX : %px\n", init_cfg->doorbell_ctx);

    bdmf_trace("\tadd_llcsnap_header : %d\n", init_cfg->add_llcsnap_header);
    bdmf_trace("\tflow_ring_format : %x\n", init_cfg->flow_ring_format);
    bdmf_trace("\tidma_active : %d\n", init_cfg->dongle_wakeup_hwa);
    bdmf_trace("\thbqd mode : %d\n", init_cfg->hbqd_mode);
    bdmf_trace("\tidma_group_shift : %d\n", init_cfg->idma_group_shift);
    bdmf_trace("\tidma_num_of_groups : %d\n", init_cfg->idma_num_of_groups ? init_cfg->idma_num_of_groups : DHD_IDMA_NUM_OF_GROUPS);
    bdmf_trace("\tRCH max segments : %d\n", init_cfg->rx_cmpl_rch_max_seg);
    bdmf_trace("\trx_post ring size : %d\n", init_cfg->rx_post_ring_size ? init_cfg->rx_post_ring_size : DHD_RX_POST_FLOW_RING_SIZE);
    bdmf_trace("\trx_complete ring size : %d\n", init_cfg->rx_cmpl_ring_size ? init_cfg->rx_cmpl_ring_size : DHD_RX_COMPLETE_FLOW_RING_SIZE);
    bdmf_trace("\ttx_complete ring size : %d\n", init_cfg->tx_cmpl_ring_size ? init_cfg->tx_cmpl_ring_size : DHD_TX_COMPLETE_FLOW_RING_SIZE);
}

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
int dhd_helper_post_init_ex(struct bdmf_object *mo)
{
    int rc;
#if !defined(BCM_DSL_XRDP)
    bdmf_boolean is_gateway = 1;
#endif
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);

    dhd_init_cfg_dump(&dhd_helper->init_cfg);
    rc = rdd_dhd_hlp_cfg(dhd_helper->radio_idx, &dhd_helper->init_cfg, 1);

    memset(&accumulative_dhd_data_stat[dhd_helper->radio_idx], 0, sizeof(rdpa_dhd_data_stat_t));
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Failed to initialize Flow Rings, rc %d\n", rc);

#if !defined(BCM_DSL_XRDP)
    if (!(is_gateway))
    {
        rc = BDMF_ERR_MSG_ERROR;
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Failed to initialize DHD counters, rc %d\n", rc);
    }
#endif

    return rc;
}

/**  dhd helper destroy callback
 *
 */
void dhd_helper_destroy_ex(struct bdmf_object *mo)
{
#ifdef FWSPC_SUPPORT
    /* Free FWSPC rings if this radio activated FWSPC (fwspc_cfg was written) */
    dhd_helper_fwspc_destroy_ex(mo);
#endif
}

/**  dhd helper for sending packet to dongle
 *
 */
int rdpa_dhd_helper_send_packet_to_dongle_ex(bdmf_sysb sysb, uint32_t length, const rdpa_dhd_tx_post_info_t *info)
{
    int rc;
    DHD_CPU_QM_DESCRIPTOR_STRUCT cpu_tx_descriptor = {};
    void *dest = NULL;

    rdd_dhd_helper_packet_dump(sysb, length, info);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    if (info->is_spdsvc_setup_packet && ((info->spdt_so_mark & RDPA_TCPSPDTEST_SO_MARK) != RDPA_TCPSPDTEST_SO_MARK))
    {
        if ((info->spdt_so_mark  & RDPA_UDPSPDTEST_SO_MARK_PREFIX) == RDPA_UDPSPDTEST_SO_MARK_PREFIX)
        {
            rdpa_cpu_tx_info_t spdt_cpu_info;

            spdt_cpu_info.spdt_so_mark = info->spdt_so_mark;
            return udpspdtest_tx_start(&spdt_cpu_info, 0, sysb);
        }
        else
        {
            rc = rdp_drv_dhd_cpu_tx_descriptor_prepare(info, sysb, &length, &cpu_tx_descriptor, 0, &dest);
            if (rc)
                return rc;

            bdmf_trace("spdsvc_setup packet in DHD, radio idx %d length %d, free_index = %d\n",
                info->radio_idx, bdmf_sysb_length(sysb), cpu_tx_descriptor.pkt_id);

            rdp_drv_dhd_spdsvc_free_index_set(cpu_tx_descriptor.pkt_id);
#if (CHIP_VER < RDP_GEN_100)
            rdd_wlan_spdsvc_gen_start(NULL, info, &cpu_tx_descriptor);
#endif
        }
        return 0;
    }
#endif

#if !defined(RDP_SIM) && defined(RDP_UFC)
    /* Restore service queue information from FKB fields to mark */
    bdmf_sysb_mark_svcq_restore_hack(sysb);
    
    if (bdmf_sysb_sq_en_mark_get(sysb) && !_rdpa_system_cfg_get()->disable_non_accel_sq)
    {
        extern int rdpa_cpu_send_dhd_sysb(bdmf_sysb sysb, RING_CPU_TX_DESCRIPTOR_STRUCT * ring_cpu_tx_descriptor);
        RING_CPU_TX_DESCRIPTOR_STRUCT ring_cpu_tx_descriptor = {};

        /* packet is marked to go through service queues, send to service queues through cpu_tx */
        rc = rdp_drv_ring_cpu_tx_sq_dhd_descriptor_prepare(info, sysb, length, &ring_cpu_tx_descriptor);
        if (rc)
            return rc;

        rc = rdpa_cpu_send_dhd_sysb(sysb, &ring_cpu_tx_descriptor);

        return (!rc) ? RC_PKT_SENT_TO_SQ : rc;
    }
#endif

    rc = rdp_drv_dhd_cpu_tx_descriptor_prepare(info, sysb, &length, &cpu_tx_descriptor, 1, &dest);
    if (rc)
        return rc;

    rc = rdp_drv_dhd_cpu_tx_validate_occupancy(info->radio_idx, &cpu_tx_descriptor);
    if (!rc)
    {
        rdpa_port_mirror_cfg_t mirror_cfg;

#if defined(CONFIG_CPU_RX_FROM_XPM)
        rdp_drv_dhd_convert_bufmng_cnt(info, &cpu_tx_descriptor, sysb);
#endif

        rc = __rdpa_port_mirror_cfg_get(rdpa_port_get_by_type_and_index(rdpa_port_wlan, info->radio_idx), &mirror_cfg);
        if (!rc && mirror_cfg.tx_dst_port)
        {
            rdpa_cpu_tx_info_t cpu_info =
            {
                .method = rdpa_cpu_tx_port,
                .port_obj = mirror_cfg.tx_dst_port,
                .cpu_port = rdpa_cpu_host,
                .data_size = length,
            };

            if (mirror_cfg.tx_truncate_size && mirror_cfg.tx_truncate_size < length)
                length = mirror_cfg.tx_truncate_size;

            rdpa_cpu_send_raw(dest, length, &cpu_info);
        }
        rdp_drv_dhd_cpu_tx_descriptor_send(info->radio_idx, &cpu_tx_descriptor);
    }
    else
    {
        bdmf_trace("rdp_drv_dhd_cpu_tx_validate_occupancy error %d\n", (int)rc);
        rdd_drv_dhd_free_index_return(info->radio_idx, &cpu_tx_descriptor);
        return BDMF_ERR_IO;
    }

    return 0;
}


/* "flush" attribute "write" callback */
int dhd_helper_attr_flush_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t read_idx_flow_ring_id = *(uint32_t *)val;

    return rdp_drv_dhd_helper_flow_ring_flush(dhd_helper->radio_idx, read_idx_flow_ring_id);
}

/* "update" attribute "write" callback */
int dhd_helper_attr_update_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t update_param = *(uint32_t *)val;

    return rdp_drv_dhd_helper_flow_ring_update(dhd_helper->radio_idx, update_param);
}

/* "flow_ring_enable" attribute "write" callback */
int dhd_helper_attr_flow_ring_enable_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t flow_ring_id = (uint32_t)index;
    bdmf_boolean enable = *(bdmf_boolean *)val;

    return rdp_drv_dhd_helper_flow_ring_enable_set(dhd_helper->radio_idx, flow_ring_id, enable);
}


/* "tx_complete_send2host" attribute "write" callback */
int dhd_helper_tx_complete_host_send2dhd_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    /* not supported in XRDP -return 0 in order not to fail upper driver*/ /* TODO: clean */
    return 0;
}

/* "tx_complete_send2host" attribute "read" callback */
int dhd_helper_tx_complete_host_send2dhd_read_ex(struct bdmf_object *mo,
     struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    /* not supported in XRDP -return 0 in order not to fail upper driver*//* TODO: clean */
    return 0;
}

/* "dhd_stat" attribute "read" callback */
int dhd_helper_dhd_stat_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    /* cntr todo: should implement it in XRDP*/
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t radio_idx = (uint32_t) dhd_helper->radio_idx;
    int i = 0, rc;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint32_t total_used_by_radio = 0;

    rdpa_dhd_data_stat_t *stat = (rdpa_dhd_data_stat_t *)val;

    memset(stat, 0, sizeof(rdpa_dhd_data_stat_t));

    while (dhd_cntrs_and_offsets[i].counter_group_id != BDMF_INDEX_UNASSIGNED)
    {
        rc = drv_cntr_counter_read(dhd_cntrs_and_offsets[i].counter_group_id, dhd_cntrs_and_offsets[i].counter_id  + dhd_cntrs_and_offsets[i].radio_idx_mult * radio_idx, cntr_arr);
        if (rc)
        {
            cntr_arr[0] = 0; /*in case of error: keep accumalative value the same*/
            BDMF_TRACE_ERR("Error reading Counter group %d, counter_id %d\n", dhd_cntrs_and_offsets[i].counter_group_id,
            		dhd_cntrs_and_offsets[i].counter_id + dhd_cntrs_and_offsets[i].radio_idx_mult * radio_idx);
        }
        rdpa_common_update_cntr_results_uint32_offset(val, &accumulative_dhd_data_stat[radio_idx], dhd_cntrs_and_offsets[i].offset_in_struct,
                                                      sizeof(rdpa_dhd_data_stat_t), (uint32_t)cntr_arr[0]);
        i++;
    }

#ifdef BUFMNG_HW_RUNNER_SUPPORT
    ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_HIGH_0_CNTR + radio_idx*2, &(stat->dhd_tx_high_prio_fpm_used));
    ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_RX_0_CNTR + radio_idx, &(stat->dhd_rx_fpm_used));
    ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_0_CNTR + radio_idx*2, &(stat->dhd_tx_fpm_used));
#else
    drv_cntr_counter_read(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_TX_FPM_USED_0 + radio_idx, cntr_arr);
    stat->dhd_tx_fpm_used = (uint32_t)cntr_arr[0]; /*should not be accumalative or clear on read*/
    stat->dhd_rx_fpm_used = 0;
    stat->dhd_tx_high_prio_fpm_used = 0;
#endif

    total_used_by_radio = stat->dhd_tx_fpm_used + stat->dhd_tx_high_prio_fpm_used;
    rdd_dhd_helper_tx_total_fpm_used_get(radio_idx, total_used_by_radio, &(stat->dhd_tx_total_fpm_used));

    stat->dhd_tx_host_drop_packets = rdp_drv_dhd_get_num_dropped_host_pkts(radio_idx);

    return BDMF_ERR_OK;
}

/* "dhd_stat" attribute "write" callback */
int dhd_helper_dhd_stat_write_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t radio_idx = (uint32_t) dhd_helper->radio_idx;

    memset(&accumulative_dhd_data_stat[radio_idx], 0, sizeof(rdpa_dhd_data_stat_t));
    return 0;
}

/* "int_connect" attribute "write" callback */
int dhd_helper_int_connect_write_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, const void *val, uint32_t size)
{
    /* This callback not required anymore, as we are awaking dongle directly */

    return 0;
}

void rdpa_dhd_helper_doorbell_interrupt_clear_ex(uint32_t radio_idx)
{
}

void dhd_helper_cpu_exception_rxq_set_ex(dhd_helper_drv_priv_t *dhd_helper, uint8_t rdd_cpu_rxq, uint8_t rdd_cpu_intr, bdmf_boolean set_exception_tc_to_rxq)
{
    int tc;

    bdmf_trace("dhd_helper_cpu_exception_rxq_set_ex: cpu_port = %d, hw_queue = %d, intr = %d, set_exception_tc_to_rxq = %d\n",
                                                            (int)dhd_helper->cpu_data.cpu_port, rdd_cpu_rxq, rdd_cpu_intr, set_exception_tc_to_rxq);

    rdd_dhd_helper_cfg_interrupts(dhd_helper->radio_idx, rdd_cpu_intr);

    if (set_exception_tc_to_rxq && dhd_helper->cpu_data.cpu_port != rdpa_cpu_none)
    {
        /* set allocated dhd queue in exception mapping */
        for (tc = 0; tc < RDPA_CPU_TC_NUM; tc++)
        {
            rdd_cpu_exc_tc_to_rxq_set(dhd_helper->cpu_data.cpu_port, tc, rdd_cpu_rxq);
        }
    }
}

void dhd_helper_pcap_cfg_write_ex(dhd_helper_drv_priv_t *dhd_helper)
{
#ifdef DHD_PCAP_SUPPORT
    RDD_DHD_PCAP_CONFIG_PCAP_RXCOPY_EN_WRITE_G(dhd_helper->pcap_cfg.rx_copy_en, RDD_DHD_PCAP_CFG_ADDRESS_ARR,
        dhd_helper->radio_idx);
    RDD_DHD_PCAP_CONFIG_PCAP_TXCOPY_EN_WRITE_G(dhd_helper->pcap_cfg.tx_copy_en, RDD_DHD_PCAP_CFG_ADDRESS_ARR,
        dhd_helper->radio_idx);

    if (dhd_helper->pcap_cfg.pcap_max_len > 0)
    {
        RDD_DHD_PCAP_CONFIG_PCAP_MAXLEN_WRITE_G(dhd_helper->pcap_cfg.pcap_max_len, RDD_DHD_PCAP_CFG_ADDRESS_ARR,
            dhd_helper->radio_idx);
    }
    else
    {
        RDD_DHD_PCAP_CONFIG_PCAP_MAXLEN_WRITE_G(0xffff, RDD_DHD_PCAP_CFG_ADDRESS_ARR,
            dhd_helper->radio_idx);
    }
#endif
}

void dhd_helper_aqm_cfg_write_ex(dhd_helper_drv_priv_t *dhd_helper)
{
#ifdef XRDP_WLAN_AQM
    rdd_dhd_helper_aqm_params_set(dhd_helper->radio_idx, dhd_helper->aqm_cfg.aqm_enable, dhd_helper->aqm_cfg.update_period,
                                  dhd_helper->aqm_cfg.target_delay, dhd_helper->aqm_cfg.alpha_coeff, dhd_helper->aqm_cfg.beta_coeff);
#endif
}

/* "dhd_stat" attribute "read" callback */
int dhd_helper_aqm_cfg_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
#ifdef XRDP_WLAN_AQM
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dhd_aqm_cfg_t *aqm_data = (rdpa_dhd_aqm_cfg_t *)val;

    rdd_dhd_helper_aqm_params_get(dhd_helper->radio_idx, &aqm_data->aqm_enable, &aqm_data->update_period,
                                  &aqm_data->target_delay, &aqm_data->alpha_coeff, &aqm_data->beta_coeff);

    return BDMF_ERR_OK;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

void dhd_helper_l4s_cfg_write_ex(dhd_helper_drv_priv_t *dhd_helper)
{
#ifdef XRDP_WLAN_L4S
    rdd_dhd_helper_l4s_params_set(dhd_helper->radio_idx, dhd_helper->l4s_cfg.l4s_enable, dhd_helper->l4s_cfg.l4s_weight,
                                  dhd_helper->l4s_cfg.classic_weight, dhd_helper->l4s_cfg.l_mark_threshold,
                                  dhd_helper->l4s_cfg.coupling_factor);
#endif
}

int dhd_helper_l4s_cfg_read_ex(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
#ifdef XRDP_WLAN_L4S
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_dhd_l4s_cfg_t *l4s_data = (rdpa_dhd_l4s_cfg_t *)val;

    rdd_dhd_helper_l4s_params_get(dhd_helper->radio_idx, &l4s_data->l4s_enable, &l4s_data->l4s_weight,
                                  &l4s_data->classic_weight, &l4s_data->l_mark_threshold,
                                  &l4s_data->coupling_factor);

    return BDMF_ERR_OK;
#else
    return BDMF_ERR_NOT_SUPPORTED;
#endif
}

/* creates DHD Tx complete Ring with given size */
int rdpa_dhd_helper_dhd_complete_ring_create_ex(uint32_t ring_idx, uint32_t ring_size)
{
    int rc;

    rc = rdp_drv_dhd_helper_ring_create(ring_idx, rdpa_dhd_cpu_tx, ring_size);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_create(ring_idx, rdpa_dhd_cpu_tx_cmpl, ring_size);
#ifdef DHD_PCAP_SUPPORT
    rc = rc ? rc : rdp_drv_dhd_helper_ring_create(ring_idx, rdpa_dhd_cpu_pcap_tx, RDPA_DHD_PCAP_RING_SIZE);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_create(ring_idx, rdpa_dhd_cpu_pcap_rx, RDPA_DHD_PCAP_RING_SIZE);
#endif
    return rc;
}

/* destroys DHD Tx complete Ring with given size */
int rdpa_dhd_helper_dhd_complete_ring_destroy_ex(uint32_t ring_idx, uint32_t ring_size)
{
    int rc;

    rc = rdp_drv_dhd_helper_ring_destroy(ring_idx, rdpa_dhd_cpu_tx, ring_size);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_destroy(ring_idx, rdpa_dhd_cpu_tx_cmpl, ring_size);
#ifdef DHD_PCAP_SUPPORT
    rc = rc ? rc : rdp_drv_dhd_helper_ring_destroy(ring_idx, rdpa_dhd_cpu_pcap_tx, RDPA_DHD_PCAP_RING_SIZE);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_destroy(ring_idx, rdpa_dhd_cpu_pcap_rx, RDPA_DHD_PCAP_RING_SIZE);
#endif
    return rc;
}

#ifdef FWSPC_SUPPORT
/* Activate FWSPC for a radio: allocate the 4 per-radio SPC rings (in/out x req/cnf)
 * and register the per-radio response interrupt. Called from the fwspc_cfg write hook. */
int dhd_helper_fwspc_cfg_write_ex(struct bdmf_object *mo)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t radio_idx = (uint32_t)dhd_helper->radio_idx;
    uint32_t depth = dhd_helper->fwspc_cfg.ring_depth;
    int rc;

    if (dhd_helper->fwspc_active)
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "FWSPC already active for radio %u - destroy first\n", radio_idx);

    rc = rdp_drv_dhd_helper_ring_create(radio_idx, rdpa_dhd_cpu_fwspc_in_req, depth);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_create(radio_idx, rdpa_dhd_cpu_fwspc_in_cnf, depth);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_create(radio_idx, rdpa_dhd_cpu_fwspc_out_req, depth);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_create(radio_idx, rdpa_dhd_cpu_fwspc_out_cnf, depth);
    rc = rc ? rc : rdd_dhd_fwspc_cfg_interrupts(radio_idx, (uint8_t)dhd_helper->fwspc_cfg.int_id);

    if (!rc)
    {
        /* push static config (p2v_offset) to firmware SRAM; pcie_dma_h32 = 0 for FPM
         * buffers - also zeros the SRAM stat/err counters */
        rdd_dhd_fwspc_static_config_set(radio_idx, 0);
        /* ring-full is a driver-side SW counter (not SRAM), reset it here too so a
         * fresh fwspc_cfg doesn't inherit drops from a previous activation */
        rdp_drv_dhd_fwspc_ring_full_reset(radio_idx);
        dhd_helper->fwspc_active = 1;
    }

    return rc;
}

/* Tear down FWSPC for a radio: free the 4 SPC rings. Called from dhd_helper destroy
 * (only acts if fwspc_active, i.e. fwspc_cfg was written for this radio). */
int dhd_helper_fwspc_destroy_ex(struct bdmf_object *mo)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t radio_idx = (uint32_t)dhd_helper->radio_idx;
    uint32_t depth = dhd_helper->fwspc_cfg.ring_depth;
    int rc;

    if (!dhd_helper->fwspc_active)
        return BDMF_ERR_OK;

    rc = rdp_drv_dhd_helper_ring_destroy(radio_idx, rdpa_dhd_cpu_fwspc_in_req, depth);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_destroy(radio_idx, rdpa_dhd_cpu_fwspc_in_cnf, depth);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_destroy(radio_idx, rdpa_dhd_cpu_fwspc_out_req, depth);
    rc = rc ? rc : rdp_drv_dhd_helper_ring_destroy(radio_idx, rdpa_dhd_cpu_fwspc_out_cnf, depth);

    dhd_helper->fwspc_active = 0;

    return rc;
}


int dhd_helper_fwspc_stat_read_ex(struct bdmf_object *mo, rdpa_fwspc_stat_t *stat)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t radio_idx = (uint32_t)dhd_helper->radio_idx;

    memset(stat, 0, sizeof(*stat));

    RDD_DHD_FWSPC_RADIO_CONFIG_IN_PDU_READ_G(stat->in_pdu, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_IN_SDU_READ_G(stat->in_sdu, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_IN_OCTET_READ_G(stat->in_octet, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_OUT_PDU_READ_G(stat->out_pdu, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_OUT_SDU_READ_G(stat->out_sdu, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_ERR_CNF_FULL_READ_G(stat->err_cnf_full, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_FRAG_OVFL_READ_G(stat->frag_ovfl, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_ERR_LINK_NULL_READ_G(stat->err_link_null, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);
    RDD_DHD_FWSPC_RADIO_CONFIG_NEXT_NONZERO_READ_G(stat->next_nonzero, RDD_DHD_FWSPC_RADIO_CONFIG_TABLE_ADDRESS_ARR, radio_idx);

    stat->in_ring_full  = rdp_drv_dhd_fwspc_get_in_ring_full(radio_idx);
    stat->out_ring_full = rdp_drv_dhd_fwspc_get_out_ring_full(radio_idx);
    stat->in_blocked    = rdp_drv_dhd_fwspc_get_in_blocked(radio_idx);
    stat->out_blocked   = rdp_drv_dhd_fwspc_get_out_blocked(radio_idx);

    return BDMF_ERR_OK;
}

int dhd_helper_fwspc_debug_mode_write_ex(struct bdmf_object *mo, bdmf_boolean debug_mode)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t radio_idx = (uint32_t)dhd_helper->radio_idx;

    dhd_helper->fwspc_debug_mode = debug_mode;
    rdp_drv_dhd_fwspc_debug_mode_set(radio_idx, debug_mode);

    return BDMF_ERR_OK;
}

/* FWSPC datapath - thin routes to the rdp_drv ring producer/consumer. */
int rdpa_fwspc_in_req_send_ex(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
    return rdp_drv_dhd_fwspc_req_send(radio_idx, rdpa_dhd_cpu_fwspc_in_req, msg);
}

int rdpa_fwspc_out_req_send_ex(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
    return rdp_drv_dhd_fwspc_req_send(radio_idx, rdpa_dhd_cpu_fwspc_out_req, msg);
}

int rdpa_fwspc_in_cnf_get_ex(uint32_t radio_idx, rdpa_fwspc_msg_t *msg)
{
    return rdp_drv_dhd_fwspc_cnf_get(radio_idx, rdpa_dhd_cpu_fwspc_in_cnf, msg);
}

int rdpa_fwspc_out_cnf_get_ex(uint32_t radio_idx, rdpa_fwspc_msg_t *msg)
{
    return rdp_drv_dhd_fwspc_cnf_get(radio_idx, rdpa_dhd_cpu_fwspc_out_cnf, msg);
}
#endif /* FWSPC_SUPPORT */

/* gets next entry from DHD Tx complete Ring  */
int rdpa_dhd_helper_dhd_complete_message_get_ex(rdpa_dhd_complete_data_t *dhd_complete_info)
{
    return rdp_drv_dhd_helper_dhd_complete_message_get(dhd_complete_info);
}

/* gets next entry from DHD PCAP Tx/Rx Rings  */
int rdpa_dhd_helper_dhd_pcap_packet_get_ex(rdpa_dhd_pcap_data_t *dhd_pcap_info)
{
    return rdp_drv_dhd_helper_dhd_pcap_packet_get(dhd_pcap_info);
}

/* "rx_post_init" attribute "write" callback */
int dhd_helper_attr_rx_post_init_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);

    return rdp_drv_rx_post_init(dhd_helper->radio_idx, &dhd_helper->init_cfg, -1) ? BDMF_ERR_NOMEM : 0;
}


/* "rx_post_uninit" attribute "write" callback */
int dhd_helper_attr_rx_post_uninit_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    int32_t num_items;

    return rdp_drv_dhd_rx_post_uninit(dhd_helper->radio_idx, &dhd_helper->init_cfg, &num_items) ? BDMF_ERR_NOMEM : 0;
}

/* "rx_post_reinit" attribute "write" callback */
int dhd_helper_attr_rx_post_reinit_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);

    return rdp_drv_dhd_rx_post_reinit(dhd_helper->radio_idx, &dhd_helper->init_cfg) ? BDMF_ERR_NOMEM : 0;
}

/* "ssid_tx_dropped_packets" attribute "read" callback */
int dhd_helper_ssid_tx_dropped_packets_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    dhd_helper_drv_priv_t *dhd_helper = (dhd_helper_drv_priv_t *)bdmf_obj_data(mo);
    uint32_t *drops = (uint32_t *)val;
    uint32_t rdd_drops = rdp_drv_dhd_helper_ssid_tx_dropped_packets_get(dhd_helper->radio_idx, index);

    *drops = rdd_drops;/* cannot send accumulative value to upper level: */
                       /* it assumed there that received value is not accumulated and cleared on read */
    return 0;
}

void rdpa_dhd_helper_wakeup_information_get_ex(rdpa_dhd_wakeup_info_t *wakeup_info)
{
    rdp_drv_dhd_helper_wakeup_information_get(wakeup_info);
}
