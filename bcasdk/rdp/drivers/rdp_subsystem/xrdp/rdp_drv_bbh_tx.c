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
#include "XRDP_AG.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "rdp_subsystem_common.h"
#include "rdp_common.h"
#include "rdp_drv_bbh_tx.h"
#include "rdd_data_structures_auto.h"
#ifdef XRDP_BBH_PER_LAN_PORT
#define TX_LAN_QUEUE_PAIRS (1)
#elif defined(BCM6813)
/* 6813 has 6 channels in one BBH_TX_LAN, and 5 channels in another one. */
#define TX_LAN_QUEUE_PAIRS (3)
#else
#define TX_LAN_QUEUE_PAIRS ((RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_SIZE + 1) / 2)
#endif

#ifdef USE_BDMF_SHELL
#if ((!defined(RDP_SIM)) && (CHIP_VER >= RDP_GEN_62) && (!defined(CONFIG_BRCM_QEMU)) && (!defined(BCM4918)))
extern int pmc_wan_interface_get_power_state(int interface);
#define WAN_INTF_MAIN 0
#endif
#endif


bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_set_lan(uint8_t bbh_id, uint8_t q_2_rnr_index, bdmf_boolean q0, bdmf_boolean q1)
{
#if CHIP_VER < RDP_GEN_50
    return ag_drv_bbh_tx_common_configurations_q2rnr_set(bbh_id, q_2_rnr_index, q0, q1);
#else
    return ag_drv_bbh_tx_unified_configurations_q2rnr_set(bbh_id, q_2_rnr_index, q0, q1);
#endif
}

bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_set_wan(uint8_t bbh_id, uint8_t q_2_rnr_index, bdmf_boolean q0, bdmf_boolean q1)
{
#if CHIP_VER < RDP_GEN_50
    return ag_drv_bbh_tx_common_configurations_q2rnr_set(bbh_id, q_2_rnr_index, q0, q1);
#else
    return ag_drv_bbh_tx_wan_configurations_q2rnr_set(bbh_id, q_2_rnr_index, q0, q1);
#endif
}

bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_get_wan(uint8_t bbh_id_tx, uint8_t q_2_rnr_index, bdmf_boolean *q0, bdmf_boolean *q1)
{
#if CHIP_VER < RDP_GEN_50
    return ag_drv_bbh_tx_common_configurations_q2rnr_get(bbh_id_tx, q_2_rnr_index, q0, q1);
#else
#if (BBH_TX_WAN_CONFIGURATIONS_Q2RNR_Q0_FIELD_WIDTH == 1)
    return ag_drv_bbh_tx_wan_configurations_q2rnr_get(bbh_id_tx, q_2_rnr_index, q0, q1);
#else
    return ag_drv_bbh_tx_wan_configurations_q2rnr_get(bbh_id_tx, q_2_rnr_index, (uint8_t*)q0, (uint8_t*)q1);
#endif
#endif
}

bdmf_error_t drv_bbh_tx_common_configurations_q2rnr_get_lan(uint8_t bbh_id_tx, uint8_t q_2_rnr_index, bdmf_boolean *q0, bdmf_boolean *q1)
{
#if CHIP_VER < RDP_GEN_50
    return ag_drv_bbh_tx_common_configurations_q2rnr_get(bbh_id_tx, q_2_rnr_index, q0, q1);
#else
#if (BBH_TX_WAN_CONFIGURATIONS_Q2RNR_Q0_FIELD_WIDTH == 1)
    return ag_drv_bbh_tx_unified_configurations_q2rnr_get(bbh_id_tx, q_2_rnr_index, q0, q1);
#else
    return ag_drv_bbh_tx_unified_configurations_q2rnr_get(bbh_id_tx, q_2_rnr_index, (uint8_t*)q0, (uint8_t*)q1);

#endif
#endif
}


int drv_bbh_tx_wan_queue_cfg_set(uint8_t bbh_id, pd_queue_cfg_t *wan_queue_cfg)
{
    bdmf_error_t rc = BDMF_ERR_OK;
    uint8_t i;

#if CHIP_VER < RDP_GEN_50
    for (i = 0; i < TX_QEUEU_PAIRS; i++)
    {
        rc = rc ? rc : drv_bbh_tx_common_configurations_q2rnr_set_wan(bbh_id, i, wan_queue_cfg->queue_to_rnr[i].q0, wan_queue_cfg->queue_to_rnr[i].q1);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdbase_set(bbh_id, i, wan_queue_cfg->pd_fifo_base[i].base0, wan_queue_cfg->pd_fifo_base[i].base1);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdsize_set(bbh_id, i, wan_queue_cfg->pd_fifo_size[i].size0, wan_queue_cfg->pd_fifo_size[i].size1);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdwkuph_set(bbh_id, i, wan_queue_cfg->pd_wkup_threshold[i].threshold0, wan_queue_cfg->pd_wkup_threshold[i].threshold1);
#if defined(BCM_DSL_XRDP)
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pd_byte_th_set(bbh_id, i, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE);
#else
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pd_byte_th_set(bbh_id, i, wan_queue_cfg->pd_bytes_threshold[0].threshold0, wan_queue_cfg->pd_bytes_threshold[0].threshold1);
#endif
    }
#else
    rc = ag_drv_bbh_tx_common_configurations_gpr_set(bbh_id , 3);
    rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdsize_set(bbh_id, wan_queue_cfg->pd_fifo_size[0].size0, wan_queue_cfg->pd_fifo_size[0].size1);
    rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdwkuph_set(bbh_id, wan_queue_cfg->pd_wkup_threshold[0].threshold0, wan_queue_cfg->pd_wkup_threshold[0].threshold1);
    rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pd_byte_th_set(bbh_id, wan_queue_cfg->pd_bytes_threshold[0].threshold0, wan_queue_cfg->pd_bytes_threshold[0].threshold1);
    for (i = 0; i < TX_QEUEU_PAIRS; i++)
    {
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_q2rnr_set(bbh_id, i, wan_queue_cfg->queue_to_rnr[i].q0, wan_queue_cfg->queue_to_rnr[i].q1);
#if CHIP_VER >= RDP_GEN_60
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_qprof_set(bbh_id, i, wan_queue_cfg->queue_profile[i].q0, wan_queue_cfg->queue_profile[i].q1,
            wan_queue_cfg->queue_profile[i].dis0, wan_queue_cfg->queue_profile[i].dis1);
#else
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_qprof_set(bbh_id, i, wan_queue_cfg->queue_profile[i].q0, wan_queue_cfg->queue_profile[i].q1);
#endif
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_qmq_set(bbh_id, i, wan_queue_cfg->qm_q[i].q0, wan_queue_cfg->qm_q[i].q1);
    }
#endif
    return rc;
}

static int drv_bbh_tx_wan_queue_cfg_get(uint8_t bbh_id, pd_queue_cfg_t *wan_queue_cfg)
{
    uint8_t i;
    bdmf_error_t rc = BDMF_ERR_OK;

#if CHIP_VER < RDP_GEN_50
    for (i = 0; i < TX_QEUEU_PAIRS; i++)
    {
        rc = rc ? rc : drv_bbh_tx_common_configurations_q2rnr_get_wan(bbh_id, i, &wan_queue_cfg->queue_to_rnr[i].q0, &wan_queue_cfg->queue_to_rnr[i].q1);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdbase_get(bbh_id, i, &wan_queue_cfg->pd_fifo_base[i].base0, &wan_queue_cfg->pd_fifo_base[i].base1);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdsize_get(bbh_id, i, &wan_queue_cfg->pd_fifo_size[i].size0, &wan_queue_cfg->pd_fifo_size[i].size1);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdwkuph_get(bbh_id, i, &wan_queue_cfg->pd_wkup_threshold[i].threshold0, &wan_queue_cfg->pd_wkup_threshold[i].threshold1);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pd_byte_th_get(bbh_id, i, &wan_queue_cfg->pd_bytes_threshold[i].threshold0, &wan_queue_cfg->pd_bytes_threshold[i].threshold1);
    }
#else
    rc = ag_drv_bbh_tx_wan_configurations_pdsize_get(bbh_id, &wan_queue_cfg->pd_fifo_size[0].size0, &wan_queue_cfg->pd_fifo_size[0].size1);
    rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdwkuph_get(bbh_id, &wan_queue_cfg->pd_wkup_threshold[0].threshold0, &wan_queue_cfg->pd_wkup_threshold[0].threshold1);
    rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pd_byte_th_get(bbh_id, &wan_queue_cfg->pd_bytes_threshold[0].threshold0, &wan_queue_cfg->pd_bytes_threshold[0].threshold1);
    for (i = 0; i < TX_QEUEU_PAIRS; i++)
    {
        rc = rc ? rc : drv_bbh_tx_common_configurations_q2rnr_get_wan(bbh_id, i, &wan_queue_cfg->queue_to_rnr[i].q0, &wan_queue_cfg->queue_to_rnr[i].q1);
#if CHIP_VER >= RDP_GEN_60
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_qprof_get(bbh_id, i, &wan_queue_cfg->queue_profile[i].q0, &wan_queue_cfg->queue_profile[i].q1,
                &wan_queue_cfg->queue_profile[i].dis0, &wan_queue_cfg->queue_profile[i].dis1);
#else
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_qprof_get(bbh_id, i, &wan_queue_cfg->queue_profile[i].q0, &wan_queue_cfg->queue_profile[i].q1);
#endif
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_qmq_get(bbh_id, i, &wan_queue_cfg->qm_q[i].q0, &wan_queue_cfg->qm_q[i].q1);
    }
#endif
    return rc;
}

static int drv_bbh_tx_lan_queue_cfg_set(uint8_t bbh_id, pd_queue_cfg_t *lan_queue_cfg)
{
    bdmf_error_t rc = 0;
#ifndef XRDP_BBH_PER_LAN_PORT
    int i;
#endif

    /* CHECK : how many queues to set for LAN (q2rnr)? */
#if CHIP_VER < RDP_GEN_50
    rc = ag_drv_bbh_tx_lan_configurations_pdbase_set(bbh_id, lan_queue_cfg->pd_fifo_base[0].base0,
        lan_queue_cfg->pd_fifo_base[0].base1);
#else
    rc = ag_drv_bbh_tx_common_configurations_gpr_set(bbh_id , 3);
#if CHIP_VER < RDP_GEN_62
    rc = ag_drv_bbh_tx_lan_configurations_q2rnr_set(bbh_id,  lan_queue_cfg->queue_to_rnr[0].q0, lan_queue_cfg->queue_to_rnr[0].q1);
#endif
#if CHIP_VER >= RDP_GEN_60
#if CHIP_VER < RDP_GEN_62
    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_qprof_set(bbh_id,  lan_queue_cfg->queue_profile[0].q0, lan_queue_cfg->queue_profile[0].q1,
                lan_queue_cfg->queue_profile[0].dis0, lan_queue_cfg->queue_profile[0].dis1);
#endif
#else
    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_qprof_set(bbh_id,  lan_queue_cfg->queue_profile[0].q0, lan_queue_cfg->queue_profile[0].q1);
#endif
#if CHIP_VER < RDP_GEN_62
    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_qmq_set(bbh_id,  lan_queue_cfg->qm_q[0].q0, lan_queue_cfg->qm_q[0].q1);
#endif
#endif

#if CHIP_VER < RDP_GEN_62
    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pdsize_set(bbh_id, lan_queue_cfg->pd_fifo_size[0].size0,
        lan_queue_cfg->pd_fifo_size[0].size1);
    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pdwkuph_set(bbh_id, lan_queue_cfg->pd_wkup_threshold[0].threshold0,
        lan_queue_cfg->pd_wkup_threshold[0].threshold1);

    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pd_byte_th_set(bbh_id,
        lan_queue_cfg->pd_bytes_threshold[0].threshold0, lan_queue_cfg->pd_bytes_threshold[0].threshold1);
#endif

#ifndef XRDP_BBH_PER_LAN_PORT
    for (i = 0; i < LAN_QUEUE_PAIRS; i++)
    {
#if (((CHIP_VER >=  RDP_GEN_61) && (!defined(BCM_DSL_XRDP))) || defined(BCM4918))
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_txthresh_set(bbh_id, i, lan_queue_cfg->lan_tx_th[i].size0,
            lan_queue_cfg->lan_tx_th[i].size1);
#endif

        rc = rc ? rc : drv_bbh_tx_common_configurations_q2rnr_set_lan(bbh_id, i, lan_queue_cfg->queue_to_rnr[i].q0, lan_queue_cfg->queue_to_rnr[i].q1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_gtxthresh_set(bbh_id, i, LAN_TX_THRESHOLD);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_febase_set(bbh_id, i, lan_queue_cfg->fe_fifo_base[i].base0, lan_queue_cfg->fe_fifo_base[i].base1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_fesize_set(bbh_id, i, lan_queue_cfg->fe_fifo_size[i].size0, lan_queue_cfg->fe_fifo_size[i].size1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_fepdbase_set(bbh_id, i, lan_queue_cfg->fe_pd_fifo_base[i].base0, lan_queue_cfg->fe_pd_fifo_base[i].base1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_fepdsize_set(bbh_id, i, lan_queue_cfg->fe_pd_fifo_size[i].size0, lan_queue_cfg->fe_pd_fifo_size[i].size1);

#if CHIP_VER < RDP_GEN_50
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdbase_set(bbh_id, i, lan_queue_cfg->pd_fifo_base[i].base0, lan_queue_cfg->pd_fifo_base[i].base1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdsize_set(bbh_id, i, lan_queue_cfg->pd_fifo_size[i].size0, lan_queue_cfg->pd_fifo_size[i].size1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdwkuph_set(bbh_id, i, lan_queue_cfg->pd_wkup_threshold[i].threshold0, lan_queue_cfg->pd_wkup_threshold[i].threshold1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pd_byte_th_set(bbh_id, i, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE);
#else
#if CHIP_VER >= RDP_GEN_60
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_qprof_set(bbh_id, i, lan_queue_cfg->queue_profile[i].q0, lan_queue_cfg->queue_profile[i].q1,
                lan_queue_cfg->queue_profile[i].dis0, lan_queue_cfg->queue_profile[i].dis1);
#else
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_qprof_set(bbh_id, i, lan_queue_cfg->queue_profile[i].q0, lan_queue_cfg->queue_profile[i].q1);
#endif
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_qmq_set(bbh_id, i, lan_queue_cfg->qm_q[i].q0, lan_queue_cfg->qm_q[i].q1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdsize_set(bbh_id, lan_queue_cfg->pd_fifo_size[0].size0, lan_queue_cfg->pd_fifo_size[0].size1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdwkuph_set(bbh_id, lan_queue_cfg->pd_wkup_threshold[0].threshold0, lan_queue_cfg->pd_wkup_threshold[0].threshold1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pd_byte_th_set(bbh_id, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE, DRV_BBH_TX_MAXIMAL_PD_PREFETCH_BYTE_THRESHOLD_IN_32_BYTE);

#endif
    }
#else /* XRDP_BBH_PER_LAN_PORT */
    rc = rc ? rc : drv_bbh_tx_common_configurations_q2rnr_set_lan(bbh_id, 0, lan_queue_cfg->queue_to_rnr[0].q0,
            lan_queue_cfg->queue_to_rnr[0].q1);
    rc = rc ? rc : drv_bbh_tx_common_configurations_q2rnr_set_lan(bbh_id, 1, lan_queue_cfg->queue_to_rnr[1].q0,
            lan_queue_cfg->queue_to_rnr[1].q1);
#endif
    return rc;
}

static int drv_bbh_tx_lan_queue_cfg_get(uint8_t bbh_id, pd_queue_cfg_t *lan_queue_cfg)
{
    bdmf_error_t rc;

#ifdef XRDP_BBH_PER_LAN_PORT
    rc = drv_bbh_tx_common_configurations_q2rnr_get_lan(bbh_id, 0, &lan_queue_cfg->queue_to_rnr[0].q0,
        &lan_queue_cfg->queue_to_rnr[0].q1);
    rc = rc ? rc : drv_bbh_tx_common_configurations_q2rnr_get_lan(bbh_id, 1, &lan_queue_cfg->queue_to_rnr[1].q0,
        &lan_queue_cfg->queue_to_rnr[1].q1);

    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pdbase_get(bbh_id, &lan_queue_cfg->pd_fifo_base[0].base0,
        &lan_queue_cfg->pd_fifo_base[0].base1);
    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pdsize_get(bbh_id, &lan_queue_cfg->pd_fifo_size[0].size0,
        &lan_queue_cfg->pd_fifo_size[0].size1);
    rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pd_byte_th_get(bbh_id,
        &lan_queue_cfg->pd_bytes_threshold[0].threshold0, &lan_queue_cfg->pd_bytes_threshold[0].threshold1);
#else
    uint8_t i;
    for (i = 0; i < TX_LAN_QUEUE_PAIRS; i++)
    {
#if CHIP_VER < RDP_GEN_50
        rc = drv_bbh_tx_common_configurations_q2rnr_get_lan(bbh_id, i, &lan_queue_cfg->queue_to_rnr[i].q0, &lan_queue_cfg->queue_to_rnr[i].q1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdbase_get(bbh_id, i, &lan_queue_cfg->pd_fifo_base[i].base0, &lan_queue_cfg->pd_fifo_base[i].base1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdsize_get(bbh_id, i, &lan_queue_cfg->pd_fifo_size[i].size0, &lan_queue_cfg->pd_fifo_size[i].size1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pd_byte_th_get(bbh_id, i, &lan_queue_cfg->pd_bytes_threshold[i].threshold0, &lan_queue_cfg->pd_bytes_threshold[i].threshold1);
#else
        rc = drv_bbh_tx_common_configurations_q2rnr_get_lan(bbh_id, i, &lan_queue_cfg->queue_to_rnr[i].q0, &lan_queue_cfg->queue_to_rnr[i].q1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pdsize_get(bbh_id, &lan_queue_cfg->pd_fifo_size[i].size0, &lan_queue_cfg->pd_fifo_size[i].size1);
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_pd_byte_th_get(bbh_id, &lan_queue_cfg->pd_bytes_threshold[i].threshold0, &lan_queue_cfg->pd_bytes_threshold[i].threshold1);
#if CHIP_VER >= RDP_GEN_60
	    rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_qprof_get(bbh_id, i, &lan_queue_cfg->queue_profile[i].q0, &lan_queue_cfg->queue_profile[i].q1,
                &lan_queue_cfg->queue_profile[i].dis0, &lan_queue_cfg->queue_profile[i].dis1);
#else
	    rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_qprof_get(bbh_id, i, &lan_queue_cfg->queue_profile[i].q0, &lan_queue_cfg->queue_profile[i].q1);
#endif
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_qmq_get(bbh_id, i, &lan_queue_cfg->qm_q[i].q0, &lan_queue_cfg->qm_q[i].q1);

#endif
    }
#endif
   return rc;
}

int drv_bbh_tx_configuration_set(uint8_t bbh_id, bbh_tx_config *config)
{
    bdmf_error_t rc;
#if (CHIP_VER == RDP_GEN_61)
    uint8_t fe_credit_init;
    uint16_t fe_credit_min_pd, fe_credit_min_data;
    bdmf_boolean fe_credit_use_buf_rdy;
#endif

    rc = ag_drv_bbh_tx_mac_type_set(bbh_id, config->mac_type);
    rc = rc ? rc : ag_drv_bbh_tx_cfg_src_id_set(bbh_id, &config->src_id);
#if defined(BCM6813)
    rc = rc ? rc : ag_drv_bbh_tx_rnr_src_id_set(bbh_id, config->rnr_cfg[0].rnr_src_id,  config->rnr_cfg[1].rnr_src_id,
                                                        config->rnr_cfg[2].rnr_src_id,  config->rnr_cfg[3].rnr_src_id);
#else
    rc = rc ? rc : ag_drv_bbh_tx_rnr_src_id_set(bbh_id, config->rnr_cfg[0].rnr_src_id,  config->rnr_cfg[1].rnr_src_id);
#endif
    rc = rc ? rc : ag_drv_bbh_tx_bbh_dma_cfg_set(bbh_id, config->dma_cfg);
    rc = rc ? rc : ag_drv_bbh_tx_bbh_sdma_cfg_set(bbh_id, config->sdma_cfg);
    rc = rc ? rc : ag_drv_bbh_tx_bbh_ddr_cfg_set(bbh_id, config->ddr_cfg);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrtmbasel_set(bbh_id, 0, &config->base_addr_low);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrtmbaseh_set(bbh_id, 0, &config->base_addr_high);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_set(bbh_id, 0, config->rnr_cfg[0].tcont_addr,
        config->rnr_cfg[0].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_set(bbh_id, 0, config->rnr_cfg[0].ptr_addr,
        config->rnr_cfg[0].task_number);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_set(bbh_id, 1, config->rnr_cfg[1].tcont_addr,
        config->rnr_cfg[1].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_set(bbh_id, 1, config->rnr_cfg[1].ptr_addr,
        config->rnr_cfg[1].task_number);
#if defined(BCM6813)
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_set(bbh_id, 2, config->rnr_cfg[2].tcont_addr,
        config->rnr_cfg[2].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_set(bbh_id, 2, config->rnr_cfg[2].ptr_addr,
        config->rnr_cfg[2].task_number);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_set(bbh_id, 3, config->rnr_cfg[3].tcont_addr,
        config->rnr_cfg[3].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_set(bbh_id, 3, config->rnr_cfg[3].ptr_addr,
        config->rnr_cfg[3].task_number);
#endif
#ifndef XRDP_BBH_PER_LAN_PORT
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_perqtask_set(bbh_id, &config->per_q_task);
#endif
#if (CHIP_VER >= RDP_GEN_61)
    /* Needed for free truncated packets. Default should be changed in HW in the next chips */
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_sbpmcfg_get(bbh_id, &config->sbpmcfg);
    config->sbpmcfg.use_second_bn_from_pd_in_free_len_mis = 1;
    /* This is a work around for HW issue in abs copy in truncated packets, fixed in GEN 62 */
#if (CHIP_VER < RDP_GEN_62)
    if (bbh_id == BBH_ID_QM_COPY)
    {
        config->sbpmcfg.freenocntxt = 1;
    }
#endif
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_sbpmcfg_set(bbh_id, &config->sbpmcfg);
#endif

    if (IS_WAN_TX_PORT(bbh_id))
    {
        rc = rc ? rc : drv_bbh_tx_wan_queue_cfg_set(bbh_id, &config->wan_queue_cfg);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pd_byte_th_en_set(bbh_id,
            config->wan_queue_cfg.pd_bytes_threshold_en);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdempty_set(bbh_id, config->wan_queue_cfg.pd_empty_threshold);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_1_set(bbh_id, 0, config->sts_rnr_cfg[0].tcont_addr);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_2_set(bbh_id, 0, config->sts_rnr_cfg[0].ptr_addr,
            config->sts_rnr_cfg[0].task_number);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_1_set(bbh_id, 1, config->sts_rnr_cfg[1].tcont_addr);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_2_set(bbh_id, 1, config->sts_rnr_cfg[1].ptr_addr,
            config->sts_rnr_cfg[1].task_number);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_msgrnrcfg_1_set(bbh_id, 0, config->msg_rnr_cfg[0].tcont_addr);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_msgrnrcfg_2_set(bbh_id, 0, config->msg_rnr_cfg[0].ptr_addr,
            config->msg_rnr_cfg[0].task_number);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_msgrnrcfg_1_set(bbh_id, 1, config->msg_rnr_cfg[1].tcont_addr);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_msgrnrcfg_2_set(bbh_id, 1, config->msg_rnr_cfg[1].ptr_addr,
            config->msg_rnr_cfg[1].task_number);
    }
    else
    {
        rc = rc ? rc : drv_bbh_tx_lan_queue_cfg_set(bbh_id, &config->lan_queue_cfg);

#if CHIP_VER < RDP_GEN_62
        rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pd_byte_th_en_set(bbh_id,
            config->lan_queue_cfg.pd_bytes_threshold_en);
        rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pdempty_set(bbh_id, config->lan_queue_cfg.pd_empty_threshold);
#endif

#if (CHIP_VER == RDP_GEN_61)
    /* the following is required for 63146, 6813.  They are all
     * RDP_GEN_61. */
        /* enable the new FE credit mode */
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_fe_credits_get(bbh_id,
            &fe_credit_init, &fe_credit_min_pd, &fe_credit_min_data, &fe_credit_use_buf_rdy);

        fe_credit_use_buf_rdy = 0;
        fe_credit_init = 0xff;
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_fe_credits_set(bbh_id,
            fe_credit_init, fe_credit_min_pd, fe_credit_min_data, fe_credit_use_buf_rdy);

        fe_credit_init = 0;
        rc = rc ? rc : ag_drv_bbh_tx_unified_configurations_fe_credits_set(bbh_id,
            fe_credit_init, fe_credit_min_pd, fe_credit_min_data, fe_credit_use_buf_rdy);
#endif
    }

    return rc;
}

int drv_bbh_tx_configuration_get(uint8_t bbh_id, bbh_tx_config *config)
{
    bdmf_error_t rc;

    rc = ag_drv_bbh_tx_mac_type_get(bbh_id, (uint8_t *)&config->mac_type);
    rc = rc ? rc : ag_drv_bbh_tx_cfg_src_id_get(bbh_id, &config->src_id);
#if defined(BCM6813)
    rc = rc ? rc : ag_drv_bbh_tx_rnr_src_id_get(bbh_id, &config->rnr_cfg[0].rnr_src_id,
        &config->rnr_cfg[1].rnr_src_id, &config->rnr_cfg[2].rnr_src_id, &config->rnr_cfg[3].rnr_src_id);
#else
    rc = rc ? rc : ag_drv_bbh_tx_rnr_src_id_get(bbh_id, &config->rnr_cfg[0].rnr_src_id,
        &config->rnr_cfg[1].rnr_src_id);
#endif
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrtmbasel_get(bbh_id, 0, &config->base_addr_low);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_ddrtmbaseh_get(bbh_id, 0, &config->base_addr_high);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_get(bbh_id, 0, &config->rnr_cfg[0].tcont_addr,
        &config->rnr_cfg[0].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_get(bbh_id, 0, &config->rnr_cfg[0].ptr_addr,
        &config->rnr_cfg[0].task_number);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_get(bbh_id, 1, &config->rnr_cfg[1].tcont_addr,
        &config->rnr_cfg[1].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_get(bbh_id, 1, &config->rnr_cfg[1].ptr_addr,
        &config->rnr_cfg[1].task_number);
#if defined(BCM6813)
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_get(bbh_id, 2, &config->rnr_cfg[2].tcont_addr,
        &config->rnr_cfg[2].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_get(bbh_id, 2, &config->rnr_cfg[2].ptr_addr,
        &config->rnr_cfg[2].task_number);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_1_get(bbh_id, 3, &config->rnr_cfg[3].tcont_addr,
        &config->rnr_cfg[3].skb_addr);
    rc = rc ? rc : ag_drv_bbh_tx_common_configurations_rnrcfg_2_get(bbh_id, 3, &config->rnr_cfg[3].ptr_addr,
        &config->rnr_cfg[3].task_number);
#endif

    if (IS_WAN_TX_PORT(bbh_id))
    {
        rc = rc ? rc : drv_bbh_tx_wan_queue_cfg_get(bbh_id, &config->wan_queue_cfg);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pd_byte_th_en_get(bbh_id,
            &config->wan_queue_cfg.pd_bytes_threshold_en);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_pdempty_get(bbh_id, &config->wan_queue_cfg.pd_empty_threshold);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_1_get(bbh_id, 0, &config->sts_rnr_cfg[0].tcont_addr);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_2_get(bbh_id, 0, &config->sts_rnr_cfg[0].ptr_addr,
            &config->sts_rnr_cfg[0].task_number);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_1_get(bbh_id, 1, &config->sts_rnr_cfg[1].tcont_addr);
        rc = rc ? rc : ag_drv_bbh_tx_wan_configurations_stsrnrcfg_2_get(bbh_id, 1, &config->sts_rnr_cfg[1].ptr_addr,
            &config->sts_rnr_cfg[1].task_number);
    }
    else
    {
        rc = rc ? rc : drv_bbh_tx_lan_queue_cfg_get(bbh_id, &config->lan_queue_cfg);

#if CHIP_VER < RDP_GEN_62
        rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pd_byte_th_en_get(bbh_id,
            &config->lan_queue_cfg.pd_bytes_threshold_en);
        rc = rc ? rc : ag_drv_bbh_tx_lan_configurations_pdempty_get(bbh_id, &config->lan_queue_cfg.pd_empty_threshold);
#endif
    }
    return rc;
}

int drv_bbh_tx_read_indirect_debug_register(uint8_t bbh_id, bbh_tx_indirect_debug_registers_t debug_sel, uint32_t addr, uint32_t *data)
{
    bdmf_error_t rc;
    bbh_tx_debug_counters_swrden swrden = {};
    bdmf_boolean *swrden_p = (bdmf_boolean *)&swrden;
    swrden_p[debug_sel] = 1;

    /* set read address, vector and read the data */
    rc = ag_drv_bbh_tx_debug_counters_swrdaddr_set(bbh_id, addr);
    rc = rc ? rc :ag_drv_bbh_tx_debug_counters_swrden_set(bbh_id, &swrden);
    rc = rc ? rc :ag_drv_bbh_tx_debug_counters_swrddata_get(bbh_id, data);
    return rc;
}

#ifdef USE_BDMF_SHELL

static const char *bbh_id_tx_enum_name_get(bbh_id_e bbh_id)
{
    int i;
    for (i = 0; bbh_id_tx_enum_table[i].name; i++)
    {
        if (bbh_id_tx_enum_table[i].val == bbh_id)
            return bbh_id_tx_enum_table[i].name;
    }
    return "UNKNOWN";
}

struct bdmfmon_enum_val bbh_tx_indirect_debug_enum_table[] = {
    {"PDSEL", PDSEL},
    {"PDVSEL", PDVSEL},
    {"PDEMPTYSEL", PDEMPTYSEL},
    {"PDFULLSEL", PDFULLSEL},
    {"PDBEMPTYSEL", PDBEMPTYSEL},
    {"PDFFWKPSEL", PDFFWKPSEL},
    {"FBNSEL", FBNSEL},
    {"FBNVSEL", FBNVSEL},
    {"FBNEMPTYSEL", FBNEMPTYSEL},
    {"FBNFULLSEL", FBNFULLSEL},
    {"GETNEXTSEL", GETNEXTSEL},
    {"GETNEXTVSEL", GETNEXTVSEL},
    {"GETNEXTEMPTYSEL", GETNEXTEMPTYSEL},
    {"GETNEXTFULLSEL", GETNEXTFULLSEL},
    {"GPNCNTXTSEL", GPNCNTXTSEL},
    {"BPMSEL", BPMSEL},
    {"BPMFSEL", BPMFSEL},
    {"SBPMSEL", SBPMSEL},
    {"SBPMFSEL", SBPMFSEL},
    {"STSSEL", STSSEL},
    {"STSVSEL", STSVSEL},
    {"STSEMPTYSEL", STSEMPTYSEL},
    {"STSFULLSEL", STSFULLSEL},
    {"STSBEMPTYSEL", STSBEMPTYSEL},
    {"STSFFWKPSEL", STSFFWKPSEL},
    {"MSGSEL", MSGSEL},
    {"MSGVSEL", MSGVSEL},
    {"EPNREQSEL", EPNREQSEL},
    {"DATASEL", DATASEL},
    {"REORDERSEL", REORDERSEL},
    {"TSINFOSEL", TSINFOSEL},
    {"MACTXSEL", MACTXSEL},
    {NULL, 0},
};

static int drv_bbh_tx_cli_config_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bbh_tx_config *config;
    bbh_id_e bbh_id = parm[0].value.unumber;
    bdmf_error_t rc;
    bbh_tx_bbh_dma_cfg dma_cfg = {};
    bbh_tx_bbh_sdma_cfg sdma_cfg = {};
    bbh_tx_bbh_ddr_cfg ddr_cfg = {};
    bdmf_boolean epon_urgent_flag;
#if CHIP_VER < RDP_GEN_50
    bdmf_boolean stop_len_err, cmp_width, consider_full, add_crc;
#else
    bbh_tx_wan_configurations_epncfg wan_configurations_epncfg = {};
#endif
    uint8_t i, max_req;

    if (bbh_tx_check_wan_power_state(session, bbh_id, "cfg_get") != BDMF_ERR_OK)
        return 0;

    config = _drv_bbh_tx_allocate_config();
    if (!config)
        return BDMF_ERR_NOMEM;

    rc = drv_bbh_tx_configuration_get(bbh_id, config);
    if (!rc)
    {
        bdmf_session_print(session, "BBH TX configurations for port %s:\n\r", bbh_id_tx_enum_name_get(bbh_id));
        bdmf_session_print(session, "=====================================\n\r");
        bdmf_session_print(session, "fpm source id:        %d\n\r", config->src_id.fpmsrc);

        bdmf_session_print(session, "runner 0 source id:   %d\n\r", config->rnr_cfg[0].rnr_src_id);
        bdmf_session_print(session, "runner 0 tcont addr:  0x%x\n\r", config->rnr_cfg[0].tcont_addr);
        bdmf_session_print(session, "runner 0 skb addr:    0x%x\n\r", config->rnr_cfg[0].skb_addr);
        bdmf_session_print(session, "runner 0 ptr addr:    0x%x\n\r", config->rnr_cfg[0].ptr_addr);
        bdmf_session_print(session, "runner 0 task num:    %d\n\r", config->rnr_cfg[0].task_number);

        bdmf_session_print(session, "runner 1 source id:   %d\n\r", config->rnr_cfg[1].rnr_src_id);
        bdmf_session_print(session, "runner 1 tcont addr:  0x%x\n\r", config->rnr_cfg[1].tcont_addr);
        bdmf_session_print(session, "runner 1 skb addr:    0x%x\n\r", config->rnr_cfg[1].skb_addr);
        bdmf_session_print(session, "runner 1 ptr addr:    0x%x\n\r", config->rnr_cfg[1].ptr_addr);
        bdmf_session_print(session, "runner 1 task num:    %d\n\r", config->rnr_cfg[1].task_number);

        bdmf_session_print(session, "ddr tm base 0 low:        0x%x\n\r", config->base_addr_low.addr[0]);
        bdmf_session_print(session, "ddr tm base 0 high:       0x%x\n\r", config->base_addr_high.addr[0]);
        bdmf_session_print(session, "ddr tm base 1 low:        0x%x\n\r", config->base_addr_low.addr[1]);
        bdmf_session_print(session, "ddr tm base 1 high:       0x%x\n\r", config->base_addr_high.addr[1]);

        if(IS_WAN_TX_PORT(bbh_id))
        {
            bdmf_session_print(session, "pd empty threshold:   %d\n\r", config->wan_queue_cfg.pd_empty_threshold);
            bdmf_session_print(session, "\npd bytes threshold en:%d\n\r", config->wan_queue_cfg.pd_bytes_threshold_en);

            bdmf_session_print(session, "queue to runner:\n\r");
            bdmf_session_print(session, "================\n\r");
            for (i = 0; i < TX_QEUEU_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %d, queue %d: %d\n\r", 2*i, config->wan_queue_cfg.queue_to_rnr[i].q0, 2*i+1, config->wan_queue_cfg.queue_to_rnr[i].q1);
            }
            bdmf_session_print(session, "pd fifo base:\n\r");
            bdmf_session_print(session, "=============\n\r");
            for (i = 0; i < TX_QEUEU_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x, ", 2*i, config->wan_queue_cfg.pd_fifo_base[i].base0, 2*i+1, config->wan_queue_cfg.pd_fifo_base[i].base1);
            }
            bdmf_session_print(session, "\npd fifo size:\n\r");
            bdmf_session_print(session, "=============\n\r");
            for (i = 0; i < TX_QEUEU_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x, ", 2*i, config->wan_queue_cfg.pd_fifo_size[i].size0, 2*i+1, config->wan_queue_cfg.pd_fifo_size[i].size1);
            }
            bdmf_session_print(session, "\npd wkup threshold:\n\r");
            bdmf_session_print(session, "==================\n\r");
            for (i = 0; i < TX_QEUEU_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x ", 2*i, config->wan_queue_cfg.pd_wkup_threshold[i].threshold0, 2*i+1, config->wan_queue_cfg.pd_wkup_threshold[i].threshold1);
            }

            bdmf_session_print(session, "\npd byte threshold:\n\r");
            bdmf_session_print(session, "==================\n\r");
            for (i = 0; i < TX_QEUEU_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x, ", 2*i, config->wan_queue_cfg.pd_bytes_threshold[i].threshold0, 2*i+1, config->wan_queue_cfg.pd_bytes_threshold[i].threshold1);
            }

            if (config->mac_type == MAC_TYPE_EPON)
            {
                bdmf_session_print(session, "sts runner source id:     %d\n\r", config->src_id.stsrnrsrc);
                bdmf_session_print(session, "sts runner 0 tcont addr:  0x%x\n\r", config->sts_rnr_cfg[0].tcont_addr);
                bdmf_session_print(session, "sts runner 0 ptr addr:    0x%x\n\r", config->sts_rnr_cfg[0].ptr_addr);
                bdmf_session_print(session, "sts runner 0 task num:    %d\n\r", config->sts_rnr_cfg[0].task_number);
                bdmf_session_print(session, "sts runner 1 tcont addr:  0x%x\n\r", config->sts_rnr_cfg[1].tcont_addr);
                bdmf_session_print(session, "sts runner 1 ptr addr:    0x%x\n\r", config->sts_rnr_cfg[1].ptr_addr);
                bdmf_session_print(session, "sts runner 1 task num:    %d\n\r", config->sts_rnr_cfg[1].task_number);
#if CHIP_VER < RDP_GEN_50
                rc = ag_drv_bbh_tx_wan_configurations_epncfg_get(bbh_id, &stop_len_err, &cmp_width, &consider_full, &add_crc);
                if (!rc)
                {
                    bdmf_session_print(session, "stop length err flag:     %d\n\r", stop_len_err);
                    bdmf_session_print(session, "Compare width flag:       %d\n\r", cmp_width);
                    bdmf_session_print(session, "Consider full flag:       %d\n\r", consider_full);
                    bdmf_session_print(session, "Add CRC:                  %d\n\r", add_crc);
                }
#else
                rc = ag_drv_bbh_tx_wan_configurations_epncfg_get(bbh_id, &wan_configurations_epncfg);
                if (!rc)
                {
                    bdmf_session_print(session, "stop length err flag:     %d\n\r", wan_configurations_epncfg.stplenerr);
                    bdmf_session_print(session, "Compare width flag:       %d\n\r", wan_configurations_epncfg.cmp_width);
                    bdmf_session_print(session, "Consider full flag:       %d\n\r", wan_configurations_epncfg.considerfull);
                    bdmf_session_print(session, "Add CRC:                  %d\n\r", wan_configurations_epncfg.addcrc);
                    bdmf_session_print(session, "req full:                 %d\n\r", wan_configurations_epncfg.req_full);
                }
#endif
             }

        }
        else
        {
            bdmf_session_print(session, "pd empty threshold:   %d\n\r", config->lan_queue_cfg.pd_empty_threshold);
            bdmf_session_print(session, "pd bytes threshold en:%d\n\r", config->lan_queue_cfg.pd_bytes_threshold_en);

            bdmf_session_print(session, "pd fifo base:\n\r");
            bdmf_session_print(session, "=============\n\r");
            for (i = 0; i < TX_LAN_QUEUE_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x, ", 2*i, config->lan_queue_cfg.pd_fifo_base[i].base0, 2*i+1, config->lan_queue_cfg.pd_fifo_base[i].base1);
            }
            bdmf_session_print(session, "\npd fifo size:\n\r");
            bdmf_session_print(session, "=============\n\r");
            for (i = 0; i < TX_LAN_QUEUE_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x, ", 2*i, config->lan_queue_cfg.pd_fifo_size[i].size0, 2*i+1, config->lan_queue_cfg.pd_fifo_size[i].size1);
            }

            bdmf_session_print(session, "\npd byte threshold:\n\r");
            bdmf_session_print(session, "==================\n\r");
            for (i = 0; i < TX_LAN_QUEUE_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x, ", 2*i, config->lan_queue_cfg.pd_bytes_threshold[i].threshold0, 2*i+1, config->lan_queue_cfg.pd_bytes_threshold[i].threshold1);
            }
            bdmf_session_print(session, "\nq2rnr:\n\r");
            bdmf_session_print(session, "==================\n\r");
            for (i = 0; i < TX_LAN_QUEUE_PAIRS; i++)
            {
                bdmf_session_print(session, "queue %d: %x, queue %d: %x, ", 2*i, config->lan_queue_cfg.queue_to_rnr[i].q0, 2*i+1, config->lan_queue_cfg.queue_to_rnr[i].q1);
            }
       }
    }
    rc = ag_drv_bbh_tx_bbh_dma_cfg_get(bbh_id, &dma_cfg);
    if (!rc)
    {
        bdmf_session_print(session, "\nDMA configurations\n\r");
        bdmf_session_print(session, "==================\n\r");
        bdmf_session_print(session, "descbase:          %d\n\r", dma_cfg.descbase);
        bdmf_session_print(session, "descsize:          %d\n\r", dma_cfg.descsize);
        bdmf_session_print(session, "source id          %d\n\r", dma_cfg.dmasrc);

        if(!ag_drv_bbh_tx_dma_max_otf_read_request_get(bbh_id, &max_req))
            bdmf_session_print(session, "max read requests: %d\n\r", max_req);
        if(!ag_drv_bbh_tx_dma_epon_urgent_get(bbh_id, &epon_urgent_flag))
            bdmf_session_print(session, "epon urgent:       %d\n\r", epon_urgent_flag);
    }
    rc = ag_drv_bbh_tx_bbh_sdma_cfg_get(bbh_id, &sdma_cfg);
    if (!rc)
    {
        bdmf_session_print(session, "SDMA configurations\n\r");
        bdmf_session_print(session, "==================\n\r");
        bdmf_session_print(session, "descbase:          %d\n\r", sdma_cfg.descbase);
        bdmf_session_print(session, "descsize:          %d\n\r", sdma_cfg.descsize);
        bdmf_session_print(session, "source id:         %d\n\r", sdma_cfg.sdmasrc);

        if(!ag_drv_bbh_tx_sdma_max_otf_read_request_get(bbh_id, &max_req))
            bdmf_session_print(session, "max read requests: %d\n\r", max_req);
        if(!ag_drv_bbh_tx_sdma_epon_urgent_get(bbh_id, &epon_urgent_flag))
            bdmf_session_print(session, "epon urgent:       %d\n\r", epon_urgent_flag);
    }
    rc = ag_drv_bbh_tx_bbh_ddr_cfg_get(bbh_id, &ddr_cfg);
    if (!rc)
    {
        bdmf_session_print(session, "DDR configurations\n\r");
        bdmf_session_print(session, "==================\n\r");
        bdmf_session_print(session, "buffer size:                     %d\n\r", ddr_cfg.bufsize);
        bdmf_session_print(session, "psram po byte res:               %d\n\r", ddr_cfg.byteresul);
        bdmf_session_print(session, "tx packet offset (8 byte res):   %d\n\r", ddr_cfg.ddrtxoffset);
        bdmf_session_print(session, "header number 0 size:            %d\n\r", ddr_cfg.hnsize0);
        bdmf_session_print(session, "header number 1 size:            %d\n\r", ddr_cfg.hnsize1);
    }

    _drv_bbh_tx_free_config(config);
    return rc;
}

static int drv_bbh_tx_cli_debug_total_get(bdmf_session_handle session, bbh_id_e bbh_id, bdmf_boolean unified)
{
    bdmf_error_t rc;
    bbh_tx_debug_counters debug_counters = {};
    bbh_tx_debug_counters_err debug_counters_err = {};

#if defined(CONFIG_RUNNER_CSUM_HW_OFFLOAD)
    uint32_t srampd, ddrpd, srambyte, ddrbyte, bysrampd, byddrpd, bysrambyte, byddrbyte;
#endif

    rc = ag_drv_bbh_tx_debug_counters_get(bbh_id, &debug_counters);
    rc = rc ? rc : ag_drv_bbh_tx_debug_counters_err_get(bbh_id, &debug_counters_err);
    if (!rc)
    {
        if (unified)
        {
            bdmf_session_print(session, "\nBBH TX debug unified counters for all LAN ports:\n\r");
            bdmf_session_print(session, "================================================\n\r");
        }
        else
        {
            bdmf_session_print(session, "BBH TX debug counters for port %s:\n\r", bbh_id_tx_enum_name_get(bbh_id));
            bdmf_session_print(session, "=====================================\n\r");
        }
        bdmf_session_print(session, "srampd:        %d\n\r", debug_counters.srampd);
        bdmf_session_print(session, "ddrpd:         %d\n\r", debug_counters.ddrpd);
        bdmf_session_print(session, "pddrop:        %d\n\r", debug_counters_err.pddrop);
        bdmf_session_print(session, "stscnt:        %d\n\r", debug_counters.stscnt);
        bdmf_session_print(session, "stsdrop:       %d\n\r", debug_counters_err.stsdrop);
        bdmf_session_print(session, "aggrlenerr:    %d\n\r", debug_counters_err.aggrlenerr);
        bdmf_session_print(session, "ddrpkt:        %d\n\r", debug_counters.ddrpkt);
        bdmf_session_print(session, "srampkt:       %d\n\r", debug_counters.srampkt);
        bdmf_session_print(session, "msgcnt:        %d\n\r", debug_counters.msgcnt);
        bdmf_session_print(session, "msgdrop:       %d\n\r", debug_counters_err.msgdrop);
        bdmf_session_print(session, "lenerr:        %d\n\r", debug_counters_err.lenerr);
        bdmf_session_print(session, "flshpkts:      %d\n\r", debug_counters.flshpkts);

#if defined(CONFIG_RUNNER_CSUM_HW_OFFLOAD)
        ag_drv_bbh_tx_debug_counters_chksumsrampd_get(bbh_id, &srampd);
        ag_drv_bbh_tx_debug_counters_chksumddrpd_get(bbh_id, &ddrpd);
        ag_drv_bbh_tx_debug_counters_chksumsrambyte_get(bbh_id, &srambyte);
        ag_drv_bbh_tx_debug_counters_chksumddrbyte_get(bbh_id, &ddrbyte);

        ag_drv_bbh_tx_debug_counters_chksumbypsrampd_get(bbh_id, &bysrampd);
        ag_drv_bbh_tx_debug_counters_chksumbypddrpd_get(bbh_id, &byddrpd);
        ag_drv_bbh_tx_debug_counters_chksumbypsrambyte_get(bbh_id, &bysrambyte);
        ag_drv_bbh_tx_debug_counters_chksumbypddrbyte_get(bbh_id, &byddrbyte);

        bdmf_session_print(session, "chksum_srampd:     %d\n\r", srampd);
        bdmf_session_print(session, "chksum_srambyte:   %d\n\r", srambyte);
        bdmf_session_print(session, "chksum_ddrpd:      %d\n\r", ddrpd);
        bdmf_session_print(session, "chksum_ddrbyte:    %d\n\r", ddrbyte);

        bdmf_session_print(session, "chksum_byp_srampd:     %d\n\r", bysrampd);
        bdmf_session_print(session, "chksum_byp_srambyte:   %d\n\r", bysrambyte);
        bdmf_session_print(session, "chksum_byp_ddrpd:      %d\n\r", byddrpd);
        bdmf_session_print(session, "chksum_byp_ddrbyte:    %d\n\r", byddrbyte);
#endif
    }
    return rc;
}

static int drv_bbh_tx_cli_indirect_register_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bbh_id_e bbh_id = parm[0].value.unumber;
    bbh_tx_indirect_debug_registers_t debug_reg = parm[1].value.unumber;
    uint32_t start_offset = parm[2].value.unumber;
    uint32_t end_offset = parm[3].value.unumber;
    uint32_t data;
    uint32_t i;
    bdmf_error_t rc = 0;
    bdmf_session_print(session, "reading debug indirect register %s (%d-%d)\n\r", bbh_tx_indirect_debug_enum_table[debug_reg].name, start_offset, end_offset);

    for (i = start_offset; i <= end_offset; i++)
    {
        rc = drv_bbh_tx_read_indirect_debug_register(bbh_id, debug_reg, i, &data);
        if (rc)
            return rc;
        bdmf_session_print(session, "(%d) : %d\n\r", i, data);
    }
    return rc;
}


#define COMPILE_TIME_ASSERT(cond)       ({ __attribute__((unused)) int dummy_unused = 1/(cond); })

#if defined(BCM63158)
static inline int rdd_us_channel_offset_tcont_in_range(uint32_t i)
{
    COMPILE_TIME_ASSERT(RDD_US_CHANNEL_OFFSET_TCONT == 0); /* avoid checking unsigned >= 0 */
    return /* (i >= RDD_US_CHANNEL_OFFSET_TCONT) && */ (i <= RDD_US_CHANNEL_OFFSET_TCONT_END);
}
#endif

#if defined(BCM63146)
static inline int rdd_us_channel_offset_dsl_in_range(uint32_t i)
{
    COMPILE_TIME_ASSERT(RDD_US_CHANNEL_OFFSET_DSL == 0); /* avoid checking unsigned >= 0 */
    return /* (i >= RDD_US_CHANNEL_OFFSET_DSL) && */ (i <= RDD_US_CHANNEL_OFFSET_DSL_END);
}
#endif



static int drv_bbh_tx_cli_occupancy_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t number_of_channel, channel_offset, channel_base;
#if defined(CONFIG_BCM_TCONT) || defined(EPON)
    uint32_t ghost_ingress;
    uint32_t ghost_egress;
#endif
    bbh_id_e bbh_id = parm[0].value.unumber;
    bdmf_error_t rc;
    int32_t i;
    bbh_tx_config *config;
    bbh_tx_occupancy_info_t o;
    uint32_t *egress_counter_table_arr_ptr, *bbh_queue_table_arr_ptr;
    int core_id, temp;
    uint32_t local_bbh_queue_table_address_arr[NUM_OF_RUNNER_CORES];
    uint32_t local_egress_counter_table_address_arr[NUM_OF_RUNNER_CORES];

    if (bbh_tx_check_wan_power_state(session, bbh_id, "occupancy_get") != BDMF_ERR_OK)
        return 0;

    config = _drv_bbh_tx_allocate_config();
    if (!config)
        return BDMF_ERR_NOMEM;

    bdmf_session_print(session, "occupancy_get\n\r");
    rc =  drv_bbh_tx_configuration_get(bbh_id, config);

    /* read the pd_full_for_wakeup_array_sel, full, empty */
    rc = rc ? rc : drv_bbh_tx_read_indirect_debug_register(bbh_id, PDFFWKPSEL, 0, (uint32_t *)&(o.almostFull[0]));
    rc = rc ? rc : drv_bbh_tx_read_indirect_debug_register(bbh_id, PDFFWKPSEL, 1, (uint32_t *)&(o.almostFull[4]));
    rc = rc ? rc : drv_bbh_tx_read_indirect_debug_register(bbh_id, PDFULLSEL, 0, (uint32_t*)&(o.full[0]));
    rc = rc ? rc : drv_bbh_tx_read_indirect_debug_register(bbh_id, PDFULLSEL, 1, (uint32_t*)&(o.full[4]));
    rc = rc ? rc : drv_bbh_tx_read_indirect_debug_register(bbh_id, PDEMPTYSEL, 0, (uint32_t*)&(o.empty[0]));
    rc = rc ? rc : drv_bbh_tx_read_indirect_debug_register(bbh_id, PDEMPTYSEL, 1, (uint32_t*)&(o.empty[4]));

    if (rc)
    {
        bdmf_session_print(session, "Couldn't get configuration\n\r");
        _drv_bbh_tx_free_config(config);
        return rc;
    }

    /* read the egress ingress */
    if (IS_WAN_TX_PORT(bbh_id))
    {
        /* WAN */
#ifdef BCM_DSL_XRDP
        number_of_channel = TX_QEUEU_PAIRS * 2;
#else
        number_of_channel = RDD_US_TM_BBH_QUEUE_TABLE_SIZE;
#endif
        channel_offset = 0;
#ifdef EPON
        if (config->mac_type == MAC_TYPE_EPON)
        {
            number_of_channel = RDD_BBH_TX_EPON_EGRESS_COUNTER_TABLE_SIZE;
            for (i = 0; i < number_of_channel; i++)
            {
                RDD_BYTE_1_BITS_READ_G(o.egress_cnt[i], RDD_BBH_TX_EPON_EGRESS_COUNTER_TABLE_ADDRESS_ARR, i);
                RDD_BYTE_1_BITS_READ_G(o.ingress_cnt[i], RDD_BBH_TX_EPON_INGRESS_COUNTER_TABLE_ADDRESS_ARR, i);
            }
        }
        else
#endif
        {
#if defined(BCM63158)
            if (bbh_id == BBH_TX_ID_PON)
            {
                egress_counter_table_arr_ptr = RDD_US_TM_PON_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
                channel_offset = RDD_US_CHANNEL_OFFSET_TCONT;
            }
            else /* bbh_id == BBH_TX_ID_DSL */
            {
                number_of_channel = 16;
                egress_counter_table_arr_ptr = RDD_US_TM_DSL_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
                channel_offset = RDD_US_CHANNEL_OFFSET_DSL;
            }
#elif defined(BCM63146)
            /* if (bbh_id == BBH_TX_ID_DSL) */
            number_of_channel = 16;
            egress_counter_table_arr_ptr = RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
            channel_offset = RDD_US_CHANNEL_OFFSET_DSL;
            /* for 63146, us_egress_counter_table include a BBH_TX_ETH and BBH_TX_DSL,
             * to skip the BBH_TX_ETH when reading the counter for DSL, we make a local
             * copy of egree_counter_table_arr, and adjust the table address in arr
             */
            for (temp = 0; temp < NUM_OF_RUNNER_CORES; temp++)
            {
                local_egress_counter_table_address_arr[temp] = egress_counter_table_arr_ptr[temp];
                if (local_egress_counter_table_address_arr[temp] != INVALID_TABLE_ADDRESS)
                    local_egress_counter_table_address_arr[temp] += sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT);
            }
            egress_counter_table_arr_ptr = local_egress_counter_table_address_arr;
#elif defined(BCM6813)
            /* if (bbh_id == BBH_TX_ID_PON) */
            egress_counter_table_arr_ptr = RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
            channel_offset = RDD_US_CHANNEL_OFFSET_TCONT;
            /* for 6813, us_egress_counter_table include 2 BBH_TX_ETHs and BBH_TX_PON,
             * to skip the BBH_TX_ETH when reading the counter for PON, we make a local
             * copy of egree_counter_table_arr, and adjust the table address in arr
             */
            for (temp = 0; temp < NUM_OF_RUNNER_CORES; temp++)
            {
                local_egress_counter_table_address_arr[temp] = egress_counter_table_arr_ptr[temp];
                if (local_egress_counter_table_address_arr[temp] != INVALID_TABLE_ADDRESS)
                    local_egress_counter_table_address_arr[temp] += sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT) * 2;
            }
            egress_counter_table_arr_ptr = local_egress_counter_table_address_arr;
#elif defined(BCM4918)
            /* dummy for non-PON router (4918) as there is no PON/DSL interface */
            egress_counter_table_arr_ptr = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
#else
            egress_counter_table_arr_ptr = RDD_US_TM_WAN_0_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
#endif
            for (i = 0; i < number_of_channel; i++)
            {
                RDD_BYTE_1_BITS_READ_G(o.egress_cnt[i], egress_counter_table_arr_ptr, i);
                RDD_BBH_QUEUE_DESCRIPTOR_INGRESS_COUNTER_READ_G(o.ingress_cnt[i], RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR, (i + channel_offset));
            }
        }

        for (i = 0; i < (TX_QEUEU_PAIRS); i++)
        {
            o.fifo_size[i * 2] = config->wan_queue_cfg.pd_fifo_size[i].size0;
            o.fifo_size[(i * 2) + 1] = config->wan_queue_cfg.pd_fifo_size[i].size1;
        }

        for (i = 0; i < number_of_channel; i++)
            __drv_bbh_tx_cli_occupancy_dump(session, i, &o, 0);

#if defined(CONFIG_BCM_TCONT) || defined(EPON)
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
        /* if platform also supports DSL, make sure we only obtain ghost
         * reporting counter for PON intf */
        if (bbh_id == BBH_TX_ID_PON)
#endif
        {
            /* now calculate ghost */
#if defined(MULTIPLE_TM_ON_RNR_CORE)
            RDD_BBH_TX_EGRESS_COUNTER_ENTRY_INDEX_READ_G(ghost_egress, RDD_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_ADDRESS_ARR, 0, 0);
#else            
            RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ_G(ghost_egress, RDD_BBH_TX_EGRESS_REPORT_COUNTER_TABLE_ADDRESS_ARR, 0);
#endif            
            RDD_BYTE_1_BITS_READ_G(ghost_ingress, RDD_BBH_TX_INGRESS_COUNTER_TABLE_ADDRESS_ARR, 0);
            bdmf_session_print(session, "BBH_TX ghost reporting: ingress=%03d, egress=%03d, occupancy=%03d\n\r", ghost_ingress, ghost_egress, ghost_ingress - ghost_egress);
        }
#endif
    }
    else
    {
        /* LAN */
        bbh_queue_table_arr_ptr = RDD_DS_TM_BBH_QUEUE_TABLE_ADDRESS_ARR;
        channel_base = 0;
#if defined(BCM6813)
        egress_counter_table_arr_ptr = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
        if (bbh_id == BBH_TX_ID_LAN)
        {
            number_of_channel = 6;
        }
        else if (bbh_id == BBH_TX_ID_LAN_1)
        {
            channel_base = 6;
            number_of_channel = 5;
            egress_counter_table_arr_ptr = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
        }
        else
            number_of_channel = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_SIZE;

#elif defined(BCM63158)
        if (bbh_id == BBH_TX_ID_AE10)
        {
            channel_base = RDD_US_CHANNEL_OFFSET_AE10;
            number_of_channel = 1;
            bbh_queue_table_arr_ptr = RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR;
            egress_counter_table_arr_ptr = RDD_US_TM_AE10_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
            core_id = port_mapping_tx_runner_core_get(rdpa_port_emac, rdpa_emac4);
        }
        else if (bbh_id == BBH_TX_ID_AE2P5)
        {
            channel_base = RDD_US_CHANNEL_OFFSET_AE2P5;
            number_of_channel = 1;
            bbh_queue_table_arr_ptr = RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR;
            egress_counter_table_arr_ptr = RDD_US_TM_AE2P5_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
            core_id = port_mapping_tx_runner_core_get(rdpa_port_emac, rdpa_emac5);
        }
        else
        {
            /* 3 IMP/LAG ports */
            number_of_channel = 3;
            egress_counter_table_arr_ptr = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
            core_id = port_mapping_tx_runner_core_get(rdpa_port_sf2_emac, rdpa_emac0);
        }
#elif defined(BCM4918)
        /* BCM4918 has 3 independent LAN BBH_TX blocks sharing the DS TM egress counter table space,
         * each carrying a different number of EMAC channels, so derive number_of_channel from the
         * port map instead of assuming a single flat/contiguous channel range. */
        egress_counter_table_arr_ptr = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
        number_of_channel = 0;
        for (temp = 0; temp <= BBH_ID_NUM_LAN; temp++)
        {
            if (!PORT_MAPPING_ENTRY_IS_VALID(temp) || emac_port_mapping[temp].bbh_tx_id != bbh_id)
                continue;
            core_id = emac_port_mapping[temp].tx_runner_core;
            number_of_channel++;
        }
#else
        egress_counter_table_arr_ptr = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
#ifdef XRDP_BBH_PER_LAN_PORT
        number_of_channel = 1;
#else
        number_of_channel = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_SIZE;
#endif
#endif

        for (i = 0; i < number_of_channel; i++)
        {
#if !defined(BCM63158) && !defined(BCM4918)
            core_id = port_mapping_tx_runner_core_get(rdpa_port_emac, (i + channel_base));
#endif
            channel_offset = channel_base;

#if defined(TM_CORE_LOAD_BALANCING)
            /* assumption here, Core#0 will be DS_TM and Core#1 will be US_TM */
            if (core_id == RNR_CORE0_ID)
            {
                bbh_queue_table_arr_ptr = RDD_DS_TM_BBH_QUEUE_TABLE_ADDRESS_ARR;
                egress_counter_table_arr_ptr = RDD_DS_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
            }
            else /* if (core_id == RNR_CORE1_ID) */
            {
                bbh_queue_table_arr_ptr = RDD_US_TM_BBH_QUEUE_TABLE_ADDRESS_ARR;
                channel_offset += RDD_US_CHANNEL_OFFSET_ETHWAN;
                egress_counter_table_arr_ptr = RDD_US_TM_BBH_TX_EGRESS_COUNTER_TABLE_ADDRESS_ARR;
            }

#if defined(BCM6813)
            /* for 6813, us/ds_egress_counter_table include 2 BBH_TX_ETHs,
             * to skip the BBH_TX_ETH when reading the counter for 2nd BBH_TX_ETH, we
             * make a local copy of egree_counter_table_arr, and adjust the table
             * address in arr.
             */
            if (bbh_id == BBH_TX_ID_LAN_1)
            {
                for (temp = 0; temp < NUM_OF_RUNNER_CORES; temp++)
                {
                    local_egress_counter_table_address_arr[temp] = egress_counter_table_arr_ptr[temp];
                    if (local_egress_counter_table_address_arr[temp] != INVALID_TABLE_ADDRESS)
                        local_egress_counter_table_address_arr[temp] += sizeof(BBH_TX_EGRESS_COUNTER_ENTRY_STRUCT);
                }
                egress_counter_table_arr_ptr = local_egress_counter_table_address_arr;
            }
#endif
#endif

            for (temp = 0; temp < NUM_OF_RUNNER_CORES; temp++)
            {
                if (temp != core_id)
                {
                    local_bbh_queue_table_address_arr[temp] = INVALID_TABLE_ADDRESS;
                    local_egress_counter_table_address_arr[temp] = INVALID_TABLE_ADDRESS;
                }
                else
                {
                    local_bbh_queue_table_address_arr[temp] = bbh_queue_table_arr_ptr[temp];
                    local_egress_counter_table_address_arr[temp] = egress_counter_table_arr_ptr[temp];
                }
            }

#if defined(BCM6858)
            RDD_BBH_TX_EGRESS_COUNTER_ENTRY_COUNTER_READ_G(o.egress_cnt[i], local_egress_counter_table_address_arr, i);
#else
            RDD_BYTE_1_BITS_READ_G(o.egress_cnt[i], local_egress_counter_table_address_arr, i);
#endif
            RDD_BBH_QUEUE_DESCRIPTOR_INGRESS_COUNTER_READ_G(o.ingress_cnt[i], local_bbh_queue_table_address_arr, (i + channel_offset));
        }

        for (i = 0; i < (TX_LAN_QUEUE_PAIRS); i++)
        {
            o.fifo_size[i * 2] = config->lan_queue_cfg.pd_fifo_size[i].size0;
            o.fifo_size[(i * 2) + 1] = config->lan_queue_cfg.pd_fifo_size[i].size1;
        }

        for (i = 0; i < number_of_channel; i++)
            __drv_bbh_tx_cli_occupancy_dump(session, i, &o, 1);
    }
    _drv_bbh_tx_free_config(config);
    return rc;
}

static int drv_bbh_tx_cli_debug_get(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
      static uint32_t bbh_tx_debug[] = {cli_bbh_tx_bbh_ddr_cfg, cli_bbh_tx_dma_max_otf_read_request, cli_bbh_tx_sdma_max_otf_read_request, cli_bbh_tx_bbh_sdma_cfg};

    /* get bbh_tx debug */
    bdmf_session_print(session, "\nbbh-tx debug information:\n");
    HAL_CLI_PRINT_LIST(session, bbh_tx, bbh_tx_debug);
    return 0;
}

static int drv_bbh_tx_cli_debug_counters_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bbh_id_e bbh_id = parm[0].value.unumber;
    bdmf_error_t rc;
#if defined(BCM63158) || !defined(BCM6858)
    bbh_tx_debug_counters debug_counters = {};
#endif

    if (bbh_tx_check_wan_power_state(session, bbh_id, "debug_counter_get") != BDMF_ERR_OK)
        return 0;

#if defined(BCM63158)

    if (bbh_id < BBH_ID_PON)
    {
        rc = ag_drv_bbh_tx_debug_counters_unifiedpkt_get(0, bbh_id, &debug_counters.srampkt);
        rc = rc ? rc : ag_drv_bbh_tx_debug_counters_unifiedbyte_get(0, bbh_id, &debug_counters.srampd);
        if (!rc)
        {
            bdmf_session_print(session, "BBH TX debug counters for port %s:\n\r", bbh_id_enum_table[bbh_id].name);
            bdmf_session_print(session, "=====================================\n\r");
            bdmf_session_print(session, "packets:        %d\n\r", debug_counters.srampkt);
            bdmf_session_print(session, "bytes:          %d\n\r", debug_counters.srampd);
            drv_bbh_tx_cli_debug_total_get(session, bbh_id, 1);
        }
        return rc;
    }
    else
        bbh_id -= BBH_ID_PON - BBH_TX_ID_PON;

#elif !defined(BCM6858)

    if (bbh_id != BBH_ID_PON)
    {
        rc = ag_drv_bbh_tx_debug_counters_unifiedpkt_get(0, bbh_id, &debug_counters.srampkt);
        rc = rc ? rc : ag_drv_bbh_tx_debug_counters_unifiedbyte_get(0, bbh_id, &debug_counters.srampd);

        if (!rc)
        {
            bdmf_session_print(session, "BBH TX debug counters for port %s:\n\r", bbh_id_tx_enum_name_get(bbh_id));
            bdmf_session_print(session, "=====================================\n\r");
            bdmf_session_print(session, "packets:        %d\n\r", debug_counters.srampkt);
            bdmf_session_print(session, "bytes:          %d\n\r", debug_counters.srampd);

            drv_bbh_tx_cli_debug_total_get(session, bbh_id, 1);
        }
        return rc;
    }
    else
        bbh_id = BBH_TX_WAN_ID;
#endif
    rc = drv_bbh_tx_cli_debug_total_get(session, bbh_id, 0);

    return rc;
}

uint32_t pddrop_acc[BBH_TX_BLOCK_COUNT] = {};

uint32_t drv_bbh_tx_drop_cnt_get(bbh_id_e bbh_id)
{
    bbh_tx_debug_counters_err debug_counters = {};
    uint32_t result = 0, rc;
    rc = ag_drv_bbh_tx_debug_counters_err_get(bbh_id, &debug_counters);
    if (!rc)
    {
        result = debug_counters.pddrop + pddrop_acc[bbh_id];
        pddrop_acc[bbh_id] = 0;
    }

    return result;
}


int drv_bbh_tx_cli_sanity_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    bbh_id_e bbh_id = 0;
    bdmf_error_t rc;
    bbh_tx_debug_counters_err debug_counters = {};

    if (parm)
        bbh_id = parm[0].value.unumber;

    rc = ag_drv_bbh_tx_debug_counters_err_get(bbh_id, &debug_counters);
    if (!rc)
    {
        if (debug_counters.pddrop)
        {
            bdmf_session_print(session, "\nError:BBH: pddrop:        %d\n\r", debug_counters.pddrop);
            LOG_EVENT(system_set, 0, ev_bbh_tx_pddrop, debug_counters.pddrop);
            pddrop_acc[bbh_id] += debug_counters.pddrop;
        }

        if (debug_counters.aggrlenerr)
        {
            bdmf_session_print(session, "\nError:BBH: aggrlenerr:    %d\n\r", debug_counters.aggrlenerr);
            LOG_EVENT(system_set, 0, ev_bbh_tx_aggrlenerr, debug_counters.aggrlenerr);
        }
        if (debug_counters.msgdrop)
        {
            bdmf_session_print(session, "\nError:BBH: msgdrop:       %d\n\r", debug_counters.msgdrop);
            LOG_EVENT(system_set, 0, ev_bbh_tx_msgdrop, debug_counters.msgdrop);
        }

        if (debug_counters.stsdrop)
        {
            bdmf_session_print(session, "\nError:BBH: stsdrop:       %d\n\r", debug_counters.stsdrop);
            LOG_EVENT(system_set, 0, ev_bbh_tx_stsdrop, debug_counters.stsdrop);
        }

        if (debug_counters.lenerr)
        {
            bdmf_session_print(session, "\nError:BBH: lenerr:        %d\n\r", debug_counters.lenerr);
            LOG_EVENT(system_set, 0, ev_bbh_tx_lenerr, debug_counters.lenerr);
        }
    }

    return rc;
}

int drv_bbh_tx_config_clock_autogate(bdmf_boolean auto_gate, uint8_t timer_val, bdmf_boolean keep_alive, bdmf_boolean wan_enabled)
{
     bbh_tx_common_configurations_clk_gate_cntrl bbh_tx_ctrl;
     uint8_t block_id = 0;

     for (block_id = 0; block_id < RU_BLK_CNT(BBH_TX); block_id++)
     {

#if defined(BCM63146) && !(defined(CONFIG_BCM_XTMCFG) || defined(CONFIG_BCM_XTMCFG_MODULE))
         if (block_id == BBH_TX_ID_DSL)
            continue;
#endif
        if (IS_WAN_TX_PORT(block_id) && !wan_enabled)
            continue;

         ag_drv_bbh_tx_common_configurations_clk_gate_cntrl_get(block_id, &bbh_tx_ctrl);
         bbh_tx_ctrl.bypass_clk_gate = auto_gate ? 0 : 1;
         bbh_tx_ctrl.timer_val = timer_val;
         bbh_tx_ctrl.keep_alive_en = keep_alive;
         ag_drv_bbh_tx_common_configurations_clk_gate_cntrl_set(block_id, &bbh_tx_ctrl);
     }

     return 0;
}

bbh_tx_sw_block_accum_t accum_bbh_tx_block[RDPA_BBH_TX_BLOCK_MAX];

void drv_bbh_tx_block_stat_poll(int idx)
{
    bbh_tx_debug_counters dc = {};
    uint32_t hw_byte = 0;

    if (idx < 0 || idx >= RDPA_BBH_TX_BLOCK_MAX)
        return;

    if (ag_drv_bbh_tx_debug_counters_get(idx, &dc) == BDMF_ERR_OK)
    {
        accum_bbh_tx_block[idx].sram_pkt += dc.srampkt;
        accum_bbh_tx_block[idx].ddr_pkt  += dc.ddrpkt;
    }
#if defined(BCM6813)
    if (ag_drv_bbh_tx_debug_counters_txsrambyte_get(idx, &hw_byte) == BDMF_ERR_OK)
        accum_bbh_tx_block[idx].sram_byte += hw_byte;
    hw_byte = 0;
    if (ag_drv_bbh_tx_debug_counters_txddrbyte_get(idx, &hw_byte) == BDMF_ERR_OK)
        accum_bbh_tx_block[idx].ddr_byte += hw_byte;
#else
    if (ag_drv_bbh_tx_debug_counters_srambyte_get(idx, &hw_byte) == BDMF_ERR_OK)
        accum_bbh_tx_block[idx].sram_byte += hw_byte;
    hw_byte = 0;
    if (ag_drv_bbh_tx_debug_counters_ddrbyte_get(idx, &hw_byte) == BDMF_ERR_OK)
        accum_bbh_tx_block[idx].ddr_byte += hw_byte;
#endif
    {
        bbh_tx_debug_counters_err ec = {};
        if (ag_drv_bbh_tx_debug_counters_err_get(idx, &ec) == BDMF_ERR_OK)
        {
            accum_bbh_tx_block[idx].pd_drop  += ec.pddrop;
            accum_bbh_tx_block[idx].sts_drop += ec.stsdrop;
            accum_bbh_tx_block[idx].msg_drop += ec.msgdrop;
        }
    }
#if (CHIP_VER >= RDP_GEN_62)
    {
        uint32_t drop32 = 0;
        if (ag_drv_bbh_tx_debug_counters_disgemdroppkt_get(idx, &drop32) == BDMF_ERR_OK)
            accum_bbh_tx_block[idx].gem_pkt_drop += drop32;
        drop32 = 0;
        if (ag_drv_bbh_tx_debug_counters_disgemdropbyte_get(idx, &drop32) == BDMF_ERR_OK)
            accum_bbh_tx_block[idx].gem_byte_drop += drop32;
    }
#endif
}

#ifdef USE_BDMF_SHELL
static bdmfmon_handle_t bbh_dir;

static int drv_bbh_tx_cli_accum_stat_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int idx = (int)parm[0].value.unumber;

    if (idx < 0 || idx >= BBH_TX_BLOCK_COUNT)
    {
        bdmf_session_print(session, "Invalid bbh_id %d\n", idx);
        return BDMF_ERR_RANGE;
    }
    drv_bbh_tx_block_stat_poll(idx);
    bdmf_session_print(session, "BBH TX block %d accumulated stats:\n", idx);
    bdmf_session_print(session, "  sram_packets:  %llu\n", (unsigned long long)accum_bbh_tx_block[idx].sram_pkt);
    bdmf_session_print(session, "  sram_bytes:    %llu\n", (unsigned long long)accum_bbh_tx_block[idx].sram_byte);
    bdmf_session_print(session, "  ddr_packets:   %llu\n", (unsigned long long)accum_bbh_tx_block[idx].ddr_pkt);
    bdmf_session_print(session, "  ddr_bytes:     %llu\n", (unsigned long long)accum_bbh_tx_block[idx].ddr_byte);
    bdmf_session_print(session, "  pd_drop:       %llu\n", (unsigned long long)accum_bbh_tx_block[idx].pd_drop);
    bdmf_session_print(session, "  sts_drop:      %llu\n", (unsigned long long)accum_bbh_tx_block[idx].sts_drop);
    bdmf_session_print(session, "  msg_drop:      %llu\n", (unsigned long long)accum_bbh_tx_block[idx].msg_drop);
#if (CHIP_VER >= RDP_GEN_100)
    bdmf_session_print(session, "  dis_pkt_drop:  %llu\n", (unsigned long long)accum_bbh_tx_block[idx].dis_pkt_drop);
    bdmf_session_print(session, "  dis_byte_drop: %llu\n", (unsigned long long)accum_bbh_tx_block[idx].dis_byte_drop);
#endif
    bdmf_session_print(session, "  gem_pkt_drop:  %llu\n", (unsigned long long)accum_bbh_tx_block[idx].gem_pkt_drop);
    bdmf_session_print(session, "  gem_byte_drop: %llu\n", (unsigned long long)accum_bbh_tx_block[idx].gem_byte_drop);
    return 0;
}

static int drv_bbh_tx_cli_port_map_get(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int i, j;
    bdmf_boolean found;

    bdmf_session_print(session, "BBH TX Port Mapping:\n");
    bdmf_session_print(session, "====================\n");

    for (i = 0; bbh_id_tx_enum_table[i].name; i++)
    {
        bbh_id_e bbh_tx_id = bbh_id_tx_enum_table[i].val;

        bdmf_session_print(session, "\nBBH_TX: %s (id=%d)\n", bbh_id_tx_enum_table[i].name, bbh_tx_id);
        found = 0;

        for (j = 0; j <= BBH_ID_NUM_LAN; j++)
        {
            if (!PORT_MAPPING_ENTRY_IS_VALID(j))
                continue;
            if (emac_port_mapping[j].bbh_tx_id == bbh_tx_id)
            {
                bdmf_session_print(session, "  emac%d (%s)  bbh_queue=%d\n",
                    j, emac_port_mapping[j].name, emac_port_mapping[j].bbh_queue);
                found = 1;
            }
        }
#ifdef CONFIG_BCM_TCONT
        if (pon_port_mapping[0].bbh_tx_id == bbh_tx_id)
        {
            bdmf_session_print(session, "  %s  bbh_queue=%d\n",
                pon_port_mapping[0].name, pon_port_mapping[0].bbh_queue);
            found = 1;
        }
#endif
        if (!found)
            bdmf_session_print(session, "  (none)\n");
    }
    return 0;
}

void drv_bbh_tx_cli_init(bdmfmon_handle_t driver_dir)
{
    bbh_dir = ag_drv_bbh_tx_cli_init(driver_dir);

    BDMFMON_MAKE_CMD(bbh_dir, "cfg_get", "bbh tx configuration", drv_bbh_tx_cli_config_get,
        BDMFMON_MAKE_PARM_ENUM("bbh_id", "bbh_id", bbh_id_tx_enum_table, 0));
#if defined(BCM_DSL_XRDP)
    BDMFMON_MAKE_CMD(bbh_dir, "debug_counter_get", "bbh tx counters", drv_bbh_tx_cli_debug_counters_get,
        BDMFMON_MAKE_PARM_ENUM("bbh_id", "bbh_id", bbh_id_enum_table, 0));
#else
    BDMFMON_MAKE_CMD(bbh_dir, "debug_counter_get", "bbh tx counters", drv_bbh_tx_cli_debug_counters_get,
        BDMFMON_MAKE_PARM_ENUM("bbh_id", "bbh_id", bbh_id_tx_enum_table, 0));
#endif
    BDMFMON_MAKE_CMD_NOPARM(bbh_dir, "debug", "debug", (bdmfmon_cmd_cb_t)drv_bbh_tx_cli_debug_get);
    BDMFMON_MAKE_CMD(bbh_dir, "sanity_get", "bbh tx counters", drv_bbh_tx_cli_sanity_get,
        BDMFMON_MAKE_PARM_ENUM("bbh_id", "bbh_id", bbh_id_tx_enum_table, 0));
    BDMFMON_MAKE_CMD(bbh_dir, "occupancy_get", "bbh tx occupancy", drv_bbh_tx_cli_occupancy_get,
        BDMFMON_MAKE_PARM_ENUM("bbh_id", "bbh_id", bbh_id_tx_enum_table, 0));
    BDMFMON_MAKE_CMD(bbh_dir, "indirect_register_get", "read indirect debug registers", drv_bbh_tx_cli_indirect_register_get,
        BDMFMON_MAKE_PARM_ENUM("bbh_id", "bbh_id", bbh_id_tx_enum_table, 0),
        BDMFMON_MAKE_PARM_ENUM("reg", "debug register", bbh_tx_indirect_debug_enum_table, 0),
        BDMFMON_MAKE_PARM("start_offset", "start offset", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("end_offset", "end offset", BDMFMON_PARM_NUMBER, 0));
    BDMFMON_MAKE_CMD_NOPARM(bbh_dir, "port_map", "port to bbh_tx mapping", (bdmfmon_cmd_cb_t)drv_bbh_tx_cli_port_map_get);
    BDMFMON_MAKE_CMD(bbh_dir, "accum_stat_get", "BBH TX accumulated block statistics", drv_bbh_tx_cli_accum_stat_get,
        BDMFMON_MAKE_PARM_ENUM("bbh_id", "bbh_id", bbh_id_tx_enum_table, 0));
}

void drv_bbh_tx_cli_exit(bdmfmon_handle_t driver_dir)
{
    if (bbh_dir)
    {
        bdmfmon_token_destroy(bbh_dir);
        bbh_dir = NULL;
    }
}
#endif
/******************************************************************************/
/*                                                                            */
/* Driver shell functions                                                     */
/*                                                                            */
/******************************************************************************/
/*
    cfg_get
    ag:
        pf_cfg_get (0_31 & group0_1)
        error_pm_counters
        pm_counters
*/
#endif /* USE_BDMF_SHELL */

