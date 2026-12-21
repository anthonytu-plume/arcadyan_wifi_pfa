/*
* <:copyright-BRCM:2013-2015:proprietary:standard
* 
*    Copyright (c) 2013-2015 Broadcom 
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
 :>
*/

#include "rdd.h"
#include "rdd_common.h"
#include "bdmf_dev.h"
#include "rdpa_api.h"
#include "rdpa_int.h"
#include "rdpa_ingress_class_int.h"
#include "rdp_drv_bbh_rx.h"
#include "rdd_runner_proj_defs.h"
#include "rdd_tcam_ic.h"
#include "rdp_drv_bbh_tx.h"
#include "rdpa_gem_ex.h"
#include "rdpa_port_int.h"
#include "rdp_drv_proj_cntr.h"
#include "xrdp_drv_qm_ag.h"
#if (CHIP_VER >= RDP_GEN_100)
#include "xrdp_drv_crdp_egr_bbh_tx_ag.h"
#include "rdp_drv_bbh_tx.h"
#endif

#ifndef RDD_TM_PON_FLOW_ID
#define RDD_TM_PON_FLOW_ID(_gem_id)      (_gem_id)
#endif

extern struct bdmf_object *gem_objects[RDPA_MAX_GEM_FLOW];
#if defined(BCM_DSL_XRDP)
extern rdd_vport_id_t rx_flow_to_vport[RX_FLOW_CONTEXTS_NUMBER];
#endif

/* GEM counters shadow */
static uint32_t accumulative_rx_gem_rx_packets[RX_FLOW_COUNTERS_NUM] = {};
static uint64_t accumulative_rx_gem_rx_bytes[RX_FLOW_COUNTERS_NUM] = {};
static uint32_t accumulative_rx_gem_rx_discard[RX_FLOW_COUNTERS_NUM] = {};
static uint32_t accumulative_tx_gem_tx_packets[TX_FLOW_COUNTERS_NUM] = {};
static uint64_t accumulative_tx_gem_tx_bytes[TX_FLOW_COUNTERS_NUM]   = {};

/* These constants define the min/max packet size selection indices */
#define RDPA_BBH_RX_ETH_MIN_PKT_SIZE_SELECTION_INDEX 0
#define RDPA_BBH_RX_OMCI_MIN_PKT_SIZE_SELECTION_INDEX 1
#define RDPA_BBH_RX_MAX_PKT_SIZE_SELECTION_INDEX 0
#define RDPA_BBH_RX_OMCI_MAX_PKT_SIZE_SELECTION_INDEX 1

bdmf_boolean _ds_gem_flow_check(bdmf_index gem_flow)
{
#if defined(BCM_DSL_XRDP)
    return (rx_flow_to_vport[gem_flow] == RDD_PON_WAN_VPORT);
#else
    return 1;
#endif
}

/* The following function is also called by LLID driver in order to create default flows */
#if (CHIP_VER < RDP_GEN_100)
int _cfg_ds_gem_flow_hw(bdmf_boolean cfg_gem, bdmf_index gem_flow, uint16_t gem_port,
    rdpa_flow_destination destination, rdpa_discard_prty discard_prty,
    bdmf_index ds_def_flow)
{
    int rc = 0;
    uint32_t cntr_id;
#ifdef BCM6858
    qm_epon_overhead_ctrl counter_cfg = {};
#endif

#ifdef CONFIG_BCM_TCONT
    uint32_t minimum_packet_size_selection = 0;
    uint32_t maximum_packet_size_selection = 0;
    RX_FLOW_ENTRY_STRUCT rx_flow_entry = {};

    if (cfg_gem)
    {
        if (destination == rdpa_flow_dest_omci)
        {
            if (gem_flow >= DRV_BBH_RX_FLOW_INDEX_FOR_PER_FLOW_CONFIGURATION_GROUP_0)
                return BDMF_ERR_PARM;
            minimum_packet_size_selection = RDPA_BBH_RX_OMCI_MIN_PKT_SIZE_SELECTION_INDEX;
            maximum_packet_size_selection = RDPA_BBH_RX_OMCI_MAX_PKT_SIZE_SELECTION_INDEX;
#ifdef BCM6858 
            /* QM reporting: don't add four bytes to packets of OMCI flow */
            counter_cfg.mac_flow_overwrite_crc =  gem_flow;
            counter_cfg.mac_flow_overwrite_crc_en = 1;
            ag_drv_qm_epon_overhead_ctrl_set(&counter_cfg);
#endif
#if CHIP_VER >= RDP_GEN_60
            ag_drv_bbh_rx_general_configuration_noneth_set(BBH_ID_PON, gem_flow, 1);
#endif
        }
        else
        {
            minimum_packet_size_selection = RDPA_BBH_RX_ETH_MIN_PKT_SIZE_SELECTION_INDEX;
            maximum_packet_size_selection = RDPA_BBH_RX_MAX_PKT_SIZE_SELECTION_INDEX;
        }

        if (gem_flow < DRV_BBH_RX_FLOW_INDEX_FOR_PER_FLOW_CONFIGURATION_GROUP_0 / 2)
        {
            ag_drv_bbh_rx_min_pkt_sel_flows_0_15_set(BBH_ID_PON, gem_flow, minimum_packet_size_selection);
            /* coverity[copy_paste_error:SUPPRESS] */
            ag_drv_bbh_rx_max_pkt_sel_flows_0_15_set(BBH_ID_PON, gem_flow, maximum_packet_size_selection);
        }
        else if (gem_flow < DRV_BBH_RX_FLOW_INDEX_FOR_PER_FLOW_CONFIGURATION_GROUP_0)
        {
            ag_drv_bbh_rx_min_pkt_sel_flows_16_31_set(BBH_ID_PON, gem_flow % 16, minimum_packet_size_selection);
            ag_drv_bbh_rx_max_pkt_sel_flows_16_31_set(BBH_ID_PON, gem_flow % 16, maximum_packet_size_selection);
        }
        else if (gem_flow >= DRV_BBH_RX_FLOW_INDEX_FOR_PER_FLOW_CONFIGURATION_GROUP_0)
        {
            ag_drv_bbh_rx_pkt_sel_group_0_set(BBH_ID_PON, minimum_packet_size_selection, maximum_packet_size_selection);
            ag_drv_bbh_rx_pkt_sel_group_1_set(BBH_ID_PON, minimum_packet_size_selection, maximum_packet_size_selection);
        }

        /* restore mirroring*/
        if (rdpa_vport_rx_mirrored(RDD_WAN0_VPORT))
        {
            rc = rdpa_reconfigure_port_rx_mirroring(RDD_WAN0_VPORT);
        }

        rdd_rx_flow_entry_get(gem_flow, &rx_flow_entry);
        rc = rdd_rx_flow_cntr_id_get(gem_flow, &cntr_id);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could get counter id for GEM flow %ld. err: %d\n", gem_flow, rc);

        if (cntr_id == RX_FLOW_CNTR_GROUP_INVLID_CNTR)
        {
            rdpa_cntr_id_alloc(CNTR_GROUP_RX_FLOW, &cntr_id);
            rx_flow_entry.cntr_id = cntr_id;
        }

        /* If OMCI store counter ID for direct flow */
        if (destination == rdpa_flow_dest_omci)
            GROUP_MWRITE_8(RDD_DIRECT_FLOW_CNTR_TABLE_ADDRESS_ARR, 0, cntr_id);
        else
        {
            /* If an LLID store counter ID for direct flow */
            if ((gem_flow < RDPA_EPON_MAX_LLID) && (gem_port == (uint16_t)RDPA_VALUE_UNASSIGNED))
                GROUP_MWRITE_8(RDD_DIRECT_FLOW_CNTR_TABLE_ADDRESS_ARR, gem_flow, cntr_id);
        }

        rx_flow_entry.flow_dest = destination == rdpa_flow_dest_iptv ? 1 : 0;
#if !defined(RDP_UFC)
        rx_flow_entry.is_lan = 0;
#endif
#if defined(BCM_DSL_XRDP)
        rx_flow_entry.virtual_port = RDD_PON_WAN_VPORT;
#else
#if CHIP_VER < RDP_GEN_62
        rx_flow_entry.virtual_port = RDD_WAN0_VPORT;
#endif
#endif
        rdd_rx_flow_entry_set(gem_flow, &rx_flow_entry);
    }
    else
    {
        rdpa_cntr_id_dealloc(CNTR_GROUP_RX_FLOW, NONE_CNTR_SUB_GROUP_ID, gem_flow);
        rdd_rx_flow_del(gem_flow);
    }
#endif
    return rc;
}
#else
int _cfg_ds_gem_flow_hw(bdmf_boolean cfg_gem, bdmf_index gem_flow, uint16_t gem_port,
    rdpa_flow_destination destination, rdpa_discard_prty discard_prty,
    bdmf_index ds_def_flow)
{
    int rc = 0;
    uint32_t cntr_id;

    RX_FLOW_ENTRY_STRUCT rx_flow_entry = {};

    if (cfg_gem)
    {
        if (destination == rdpa_flow_dest_omci)
        {
            /* OMCI flows: validate range */
            if (gem_flow >= RDPA_MAX_GEM_FLOW) /* control flow = 0*/
                return BDMF_ERR_PARM;

            /* Configure VIQ for non-Ethernet (OMCI) handling
               This tells the BBH that this VIQ will receive OMCI traffic on this flow */
            ag_drv_bbh_rx_general_configuration_noneth_set(BBHTX_ID_WAN,
                DISP_REOR_VIQ_1_PON_NORMAL,
                gem_flow,
                1);
        }

        /* restore mirroring */
        if (rdpa_vport_rx_mirrored(RDD_WAN0_VPORT))
        {
            rc = rdpa_reconfigure_port_rx_mirroring(RDD_WAN0_VPORT);
        }

        rdd_rx_flow_entry_get(gem_flow, &rx_flow_entry);
        rc = rdd_rx_flow_cntr_id_get(gem_flow, &cntr_id);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could get counter id for GEM flow %ld. err: %d\n", gem_flow, rc);

        if (cntr_id == RX_FLOW_CNTR_GROUP_INVLID_CNTR)
        {
            rdpa_cntr_id_alloc(CNTR_GROUP_RX_FLOW, &cntr_id);
            rx_flow_entry.cntr_id = cntr_id;
        }

#ifdef RDD_DIRECT_FLOW_CNTR_TABLE_SIZE   /* project has a DIRECT_FLOW task */
        /* If OMCI store counter ID for direct flow */
        if (destination == rdpa_flow_dest_omci)
            GROUP_MWRITE_8(RDD_DIRECT_FLOW_CNTR_TABLE_ADDRESS_ARR, 0, cntr_id);
        else
        {
            /* If an LLID store counter ID for direct flow */
            if ((gem_flow < RDPA_EPON_MAX_LLID) && (gem_port == (uint16_t)RDPA_VALUE_UNASSIGNED))
                GROUP_MWRITE_8(RDD_DIRECT_FLOW_CNTR_TABLE_ADDRESS_ARR, gem_flow, cntr_id);
        }
#endif

        rx_flow_entry.flow_dest = destination == rdpa_flow_dest_iptv ? 1 : 0;
        rdd_rx_flow_entry_set(gem_flow, &rx_flow_entry);
    }
    else
    {
        rdpa_cntr_id_dealloc(CNTR_GROUP_RX_FLOW, NONE_CNTR_SUB_GROUP_ID, gem_flow);
        rdd_rx_flow_del(gem_flow);
    }

    return rc;
}
#endif

#if (CHIP_VER < RDP_GEN_100) 
int _cfg_us_gem_flow_hw(bdmf_boolean cfg_gem, bdmf_index gem_flow, bdmf_object_handle tcont, uint16_t gem_port,
    bdmf_boolean calc_crc, bdmf_boolean encrpt)
{
    uint32_t data = 0;
#if (CHIP_VER < RDP_GEN_62) 
    uint32_t cntr_id;
#endif

    if (cfg_gem)
    {
        data = gem_port | (calc_crc << 16) | (encrpt << 17);
        ag_drv_bbh_tx_wan_configurations_flow2port_set(BBH_TX_WAN_ID, data, gem_flow, 1);
#if (CHIP_VER < RDP_GEN_62)  
        cntr_id = rdd_tm_flow_cntr_id_get(RDD_TM_PON_FLOW_ID(gem_flow));
        if (cntr_id == TX_FLOW_CNTR_GROUP_INVLID_CNTR)
        {
            rdpa_cntr_id_alloc(CNTR_GROUP_TX_FLOW, &cntr_id);

            rdd_tm_flow_cntr_cfg(RDD_TM_PON_FLOW_ID(gem_flow), cntr_id);
        }
#endif
        rdd_tx_flow_enable(RDD_TM_PON_FLOW_ID(gem_flow), rdpa_dir_us, 1);
    }
    else
    {
#if (CHIP_VER < RDP_GEN_62) 
        rdpa_cntr_id_dealloc(CNTR_GROUP_TX_FLOW, NONE_CNTR_SUB_GROUP_ID, RDD_TM_PON_FLOW_ID(gem_flow));
        rdd_tm_flow_cntr_cfg(RDD_TM_PON_FLOW_ID(gem_flow), TX_FLOW_CNTR_GROUP_INVLID_CNTR);
#endif
        rdd_tx_flow_enable(RDD_TM_PON_FLOW_ID(gem_flow), rdpa_dir_us, 0);
    }
    return 0;
}
#else /* CRDP */
int _cfg_us_gem_flow_hw(bdmf_boolean cfg_gem, bdmf_index gem_flow, bdmf_object_handle tcont, uint16_t gem_port,
    bdmf_boolean calc_crc, bdmf_boolean encrpt)
{
    uint8_t index_for_trans_tbl = gem_flow / 2;
    uint32_t trans_val;
    uint32_t gem_flow_val;
    uint16_t tx_flow = PORT_OR_WAN_FLOW_TO_TX_FLOW(RDD_TM_PON_FLOW_ID(gem_flow), rdpa_dir_us);

    if (cfg_gem)
    {
        /* write to gem translation table ream modify write*/
        ag_drv_crdp_egr_bbh_tx_gem_trans_tbl_gem_trns_val_get(BBHTX_ID_WAN, index_for_trans_tbl, &trans_val);
        if (gem_flow % 2 == 0)
        {
            trans_val = trans_val & 0xffff0000;
            trans_val = trans_val | (gem_port);
        }
        else
        {
            trans_val = trans_val & 0x0000ffff;
            trans_val = trans_val | (gem_port << 16);
        }
        ag_drv_crdp_egr_bbh_tx_gem_trans_tbl_gem_trns_val_set(BBHTX_ID_WAN, index_for_trans_tbl, trans_val);

        /* write to gem enable table (read modify write) */
        ag_drv_crdp_egr_bbh_tx_mac_flow_en_table_gem_en_get(BBHTX_ID_WAN, gem_flow / 32, &gem_flow_val);
        gem_flow_val = gem_flow_val | (1 << (gem_flow % 32));
        ag_drv_crdp_egr_bbh_tx_mac_flow_en_table_gem_en_set(BBHTX_ID_WAN, gem_flow / 32, gem_flow_val);

        /* On CRDP the BBH TX flow2port encryption bit no longer exists - the Runner marks
         * encryption per GEM in the egress embedded header (EH_EGR.enc_1588_indication), reading
         * this table entry (see cpu_tx_fpm.c / cpu_tx_repro.c). That EH bit only means ENC on HSP
         * ONU TX; on gpon/xgpon/epon it is the 1588 indication, so only arm it for HSP. */
        RDD_TX_FLOW_BIT_WRITE_G(encrpt && rdpa_port_get_by_type(rdpa_port_hsp),
            RDD_TX_FLOW_ENCRYPT_TABLE_ADDRESS_ARR, tx_flow);

        rdd_tx_flow_enable(RDD_TM_PON_FLOW_ID(gem_flow), rdpa_dir_us, 1);
    }
    else
    {
        /* disable the gem in the gem enable table (read modify write)*/
        ag_drv_crdp_egr_bbh_tx_mac_flow_en_table_gem_en_get(BBHTX_ID_WAN, gem_flow / 32, &gem_flow_val);
        gem_flow_val = gem_flow_val & ~(1 << (gem_flow % 32));
        ag_drv_crdp_egr_bbh_tx_mac_flow_en_table_gem_en_set(BBHTX_ID_WAN, gem_flow / 32, gem_flow_val);

        RDD_TX_FLOW_BIT_WRITE_G(0, RDD_TX_FLOW_ENCRYPT_TABLE_ADDRESS_ARR, tx_flow);

        rdd_tx_flow_enable(RDD_TM_PON_FLOW_ID(gem_flow), rdpa_dir_us, 0);
    }

    return 0;
}
#endif

int gem_attr_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    int rc = 0;
    uint32_t cntr_id;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};

#if (CHIP_VER >= RDP_GEN_62) && (CHIP_VER < RDP_GEN_100)
    uint32_t data0, data1;   
#endif
    rdpa_gem_stat_t *stat = (rdpa_gem_stat_t *)val;
    gem_drv_priv_t *gem = (gem_drv_priv_t *)bdmf_obj_data(mo);

    /* Unconfigured GEM flow - silently return BDMF_ERR_NOENT */
    if ((unsigned)gem->index >= RDPA_MAX_GEM_FLOW || gem_objects[gem->index] != mo)
        return BDMF_ERR_NOENT;

    memset(stat, 0, sizeof(rdpa_gem_stat_t));

    /* RX counters */
    rc = rdd_rx_flow_cntr_id_get(gem->index, &cntr_id);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could get counter id for GEM flow %ld. err: %d\n", gem->index, rc);

    rc = drv_cntr_counter_read(CNTR_GROUP_RX_FLOW, cntr_id, cntr_arr);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR flow counters for GEM flow %ld. err: %d\n", gem->index, rc);

#if CHIP_VER < RDP_GEN_62
    rdpa_common_update_cntr_results_uint32(&(stat->rx_packets), &accumulative_rx_gem_rx_packets[cntr_id], (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->rx_bytes), &accumulative_rx_gem_rx_bytes[cntr_id], cntr_arr[1]);
    /* note in old gen structure of counter Structure: 4B+4B+2B*/
    rdpa_common_update_cntr_results_uint32(&(stat->rx_packets_discard), &accumulative_rx_gem_rx_discard[cntr_id], (uint32_t)cntr_arr[2]);
#else
    /* note in new gen structure of counter Structure: 2B*/
    rdpa_common_update_cntr_results_uint32(&(stat->rx_packets_discard), &accumulative_rx_gem_rx_discard[cntr_id], (uint32_t)cntr_arr[0]);

#if CHIP_VER < RDP_GEN_100
    if (gem->type == rdpa_gem_flow_omci)
    {
        /* HW bug, HW not handle OMCI, so use CNPL for it*/
        rc = drv_cntr_counter_read(CNTR_GROUP_OMCI_COUNTER, 0, cntr_arr);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR flow counters for GEM flow %ld. err: %d\n", gem->index, rc);

        /* Keep counters values for accumulate_gem_stat */
        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets), &accumulative_rx_gem_rx_packets[cntr_id], (uint32_t)cntr_arr[0]);
        rdpa_common_update_cntr_results_uint64(&(stat->rx_bytes), &accumulative_rx_gem_rx_bytes[cntr_id], cntr_arr[1]);
    }
    else
    {
        ag_drv_bbh_rx_wan_flow_counters_gemctrrd_set(BBH_ID_PON, gem->index, 1);
        ag_drv_bbh_rx_wan_flow_counters_gemctrrd0_get(BBH_ID_PON, &data0);
        ag_drv_bbh_rx_wan_flow_counters_gemctrrd1_get(BBH_ID_PON, &data1);
        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets), &accumulative_rx_gem_rx_packets[cntr_id], data0 >> 4);
        rdpa_common_update_cntr_results_uint64(&(stat->rx_bytes), &accumulative_rx_gem_rx_bytes[cntr_id], ((((uint64_t)(data0 & 0xF)) << 32) + (uint64_t)data1));
    }
#else
#if CHIP_VER < RDP_GEN_101 /* no ingress CNPL (no GEM) */
        /* gen 100 rx gem handling*/
        rc = drv_cnpl_counter_read(CNPL_ING, CNPL_ING_HW_BLOCK_ID_PON_GEM_COUNTER, cntr_arr, 0, gem->index, 1);

        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read rx CNTR flow counters for GEM flow %ld. err: %d\n", gem->index, rc);

        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets), &accumulative_rx_gem_rx_packets[cntr_id], (uint32_t)cntr_arr[0]);
        rdpa_common_update_cntr_results_uint64(&(stat->rx_bytes), &accumulative_rx_gem_rx_bytes[cntr_id], cntr_arr[1]);
#endif
#endif

#endif

    /* TX counters */
#if CHIP_VER < RDP_GEN_62
    cntr_id = rdd_tm_flow_cntr_id_get(RDD_TM_PON_FLOW_ID(gem->index));
    rc = drv_cntr_counter_read(CNTR_GROUP_TX_FLOW, cntr_id, cntr_arr);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR flow counters for GEM flow %ld. err: %d\n", gem->index, rc);

    /* Keep counters values for accumulate_gem_stat */
    rdpa_common_update_cntr_results_uint32(&(stat->tx_packets), &accumulative_tx_gem_tx_packets[cntr_id], (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->tx_bytes), &accumulative_tx_gem_tx_bytes[cntr_id], cntr_arr[1]);

#else
#if CHIP_VER < RDP_GEN_100
    ag_drv_bbh_tx_wan_configurations_gemctrrd_set(BBH_TX_WAN_ID, RDD_TM_PON_FLOW_ID(gem->index), 1);
    ag_drv_bbh_tx_wan_configurations_gemctrrd0_get(BBH_TX_WAN_ID, &data0);
    ag_drv_bbh_tx_wan_configurations_gemctrrd1_get(BBH_TX_WAN_ID, &data1);

    rdpa_common_update_cntr_results_uint32(&(stat->tx_packets), &accumulative_tx_gem_tx_packets[cntr_id], data0 >> 4);
    rdpa_common_update_cntr_results_uint64(&(stat->tx_bytes), &accumulative_tx_gem_tx_bytes[cntr_id], (((uint64_t)(data0 & 0xF)) << 32) + (uint64_t)data1);
#else
    /* gen 100: GEM TX counters are per mac_flow (gem->index) in EGR CNPL BBH TX 1 */

    rc = drv_cnpl_counter_read(CNPL_EGR, CNPL_EGR_HW_BLOCK_ID_BBH_TX_1_COUNTER, cntr_arr, 0, gem->index, 1);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read tx CNTR flow counters for GEM flow %ld. err: %d\n", gem->index, rc);

    rdpa_common_update_cntr_results_uint32(&(stat->tx_packets), &accumulative_tx_gem_tx_packets[gem->index], (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->tx_bytes), &accumulative_tx_gem_tx_bytes[gem->index], cntr_arr[1]);
#endif

#endif

    stat->tx_packets_discard = 0;
 
    return rc;
}

int gem_attr_stat_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, const void *val,
    uint32_t size)
{
    int rc = 0;
    uint32_t cntr_id;
    gem_drv_priv_t *gem = (gem_drv_priv_t *)bdmf_obj_data(mo);

    rc = rdd_rx_flow_cntr_id_get(gem->index, &cntr_id);
    if (rc)
        return rc;
    accumulative_rx_gem_rx_packets[cntr_id] = 0;
    accumulative_rx_gem_rx_bytes[cntr_id] = 0;
    accumulative_rx_gem_rx_discard[cntr_id] = 0;
#if CHIP_VER < RDP_GEN_62
    cntr_id = rdd_tm_flow_cntr_id_get(RDD_TM_PON_FLOW_ID(gem->index));
    accumulative_tx_gem_tx_packets[cntr_id] = 0;
    accumulative_tx_gem_tx_bytes[cntr_id] = 0;
#elif CHIP_VER >= RDP_GEN_100
    /* CRDP: EGR CNPL counter is indexed directly by gem->index (mac_flow) */
    accumulative_tx_gem_tx_packets[gem->index] = 0;
    accumulative_tx_gem_tx_bytes[gem->index] = 0;
#else
    accumulative_tx_gem_tx_packets[cntr_id] = 0;
    accumulative_tx_gem_tx_bytes[cntr_id] = 0;
#endif

    return rc;
}

int gem_pre_init_ex()
{
    return BDMF_ERR_OK;
}


