/*
 * <:copyright-BRCM:2019:DUAL/GPL:standard
 *
 *    Copyright (c) 2019 Broadcom
 *    All Rights Reserved
 *
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 *
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 *
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 *
 * :>
 */


#include "rdd.h"
#include "rdd_common.h"
#include "rdp_drv_proj_cntr.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_rnr.h"
#include "rdd_runner_proj_defs.h"
#include "rdd_tcam_ic.h"
#include "rdd_defs.h"
#include "rdp_mm.h"
#include "rdpa_gem.h"
#include "xrdp_drv_drivers_common_ag.h"
#include "rdp_drv_qm.h"
#if (CHIP_VER >= RDP_GEN_100)
#include "hw_defs.h"
#include "rdd_image_macros.h"
#include "drv_tm_tree.h"
#include "rdp_drv_bbh_tx.h"
#endif

#define LAYER2_HEADER_COPY_DST_OFFSET_ARRAY(var, offset) \
    uint16_t var[] = { \
        [0] = offset - 2,  \
        [1] = offset - 10, \
        [2] = offset - 10, \
        [3] = offset - 18, \
        [4] = offset - 18, \
        [5] = offset - 2,  \
        [6] = offset - 2,  \
        [7] = offset - 10, \
        [8] = offset - 10, \
        [9] = offset - 18, \
        [10] = offset + 6,  \
        [11] = offset - 2,  \
        [12] = offset - 2,  \
        [13] = offset - 10, \
        [14] = offset - 10, \
        [15] = offset + 6,  \
        [16] = offset + 6,  \
        [17] = offset - 2,  \
        [18] = offset - 2,  \
        [19] = offset - 10, \
        [20] = offset + 14, \
        [21] = offset + 6,  \
        [22] = offset + 6,  \
        [23] = offset - 2,  \
        [24] = offset - 2,  \
        [25] = offset + 14, \
        [26] = offset + 14, \
        [27] = offset + 6,  \
        [28] = offset + 6,  \
        [29] = offset - 2,  \
    }

#if defined(RDP_UFC)
void rdd_init_c_stack(void)
{
    int i, j, core_id;
    uint32_t *base_addr;

    /* coverity[dead_error_begin:SUPPRESS] */
    /* coverity[dead_error_condition:SUPPRESS] */
    for (i = 0; i < NUMBER_OF_STACK_TABLES; i++)
    {
        /* coverity[dead_error_begin:SUPPRESS] */
        /* coverity[dead_error_condition:SUPPRESS] */
        core_id = RUNNER_STACK_TABLES[i].core - CORE_0_INDEX;
        base_addr = (uint32_t *)(DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + RUNNER_STACK_TABLES[i].base_address));
        for (j = 0; j < RUNNER_STACK_TABLES[i].size/sizeof(uint32_t); j++)
        {
            MWRITE_32_NOLOG(base_addr, 0xdeadbeef);
            base_addr++;
        }
    }
}

int rdd_check_c_stack(bdmf_session_handle session, bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int i, core_id, rc = BDMF_ERR_OK;
    uint32_t *base_addr;

    /* coverity[dead_error_begin:SUPPRESS] */
    /* coverity[dead_error_condition:SUPPRESS] */
    for (i = 0; i < NUMBER_OF_STACK_TABLES; i++)
    {
        uint32_t val;
        /* coverity[dead_error_begin:SUPPRESS] */
        /* coverity[dead_error_condition:SUPPRESS] */
        core_id = RUNNER_STACK_TABLES[i].core - CORE_0_INDEX;
        base_addr = (uint32_t *)(DEVICE_ADDRESS(rdp_runner_core_addr[core_id] + RUNNER_STACK_TABLES[i].base_address));
        /* stack grows up, base_addr is a last address of stack */
        MREAD_32(base_addr, val);
        if (val != 0xdeadbeef)
        {
            bdmf_session_print(session, "\nError:CSTACK: %s core %d overflow base addr = 0x%x\n",
                RUNNER_STACK_TABLES[i].table_name, core_id, RUNNER_STACK_TABLES[i].base_address);

            LOG_EVENT(system_set, 0, ev_c_stack_overflow, core_id, RUNNER_STACK_TABLES[i].base_address);
            rc = BDMF_ERR_OVERFLOW;
        }
    }

    return rc;
}
#endif

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

uintptr_t rdd_get_cpu_intc_addr(rdp_runner_image_e runner_image)
{
#if (CHIP_VER < RDP_GEN_100)
    return xrdp_virt2phys(&RU_BLK(UBUS_SLV), 0) + RU_REG_OFFSET(UBUS_SLV, RNR_INTR_CTRL_ITR);
#else
#if (defined(RDP_SIM) || defined(CONFIG_BCM_QEMU_SIM)) 
        if (get_runner_idx(cpu_rx_runner_image) >= NUM_OF_PROCESSING_RUNNERS)
        {
            return xrdp_virt2phys(&RU_BLK(CRDP_EGR_UBUS_RESPONDER_BRDG), 0)  /* CRDP_EGR for tm core */
            + RU_REG_OFFSET(CRDP_EGR_UBUS_RESPONDER_BRDG, RNR_INTR_CTRL_ITR);
        }
        else
        {
            return xrdp_virt2phys(&RU_BLK(CRDP_RCG_UBUS_RESPONDER_BRDG), 0)  /* CRDP_RCG for pp core */
            + RU_REG_OFFSET(CRDP_RCG_UBUS_RESPONDER_BRDG, RNR_INTR_CTRL_ITR);
        }
#else
        return xrdp_virt2phys(&RU_BLK(CRDP_DS_CMN_UBUS_RESPONDER_BRDG), 0)  /* CRDP_RCG for pp core */
           + RU_REG_OFFSET(CRDP_DS_CMN_UBUS_RESPONDER_BRDG, RNR_INTR_CTRL_ITR);
#endif
#endif
}

#if defined(CONFIG_BCM_TCONT)
void rdd_mac_type_cfg(rdd_mac_type wan_mac_type)
{
#if defined(TM_C_CODE)
    uint32_t pon, gpon_or_xgpon, epon_or_xepon, xpon;

    gpon_or_xgpon = (wan_mac_type == MAC_TYPE_GPON) || (wan_mac_type == MAC_TYPE_XGPON);
#if (CHIP_VER >= RDP_GEN_100)
    gpon_or_xgpon |= (wan_mac_type == MAC_TYPE_HSP);
#endif
    epon_or_xepon = (wan_mac_type == MAC_TYPE_EPON) || (wan_mac_type == MAC_TYPE_XEPON);
    xpon = (wan_mac_type == MAC_TYPE_XEPON) || (wan_mac_type == MAC_TYPE_XGPON);
#if (CHIP_VER >= RDP_GEN_100)
    xpon |= (wan_mac_type == MAC_TYPE_HSP);
#endif
    pon = gpon_or_xgpon || epon_or_xepon;

    RDD_MAC_TYPE_ENTRY_GPON_OR_XGPON_WRITE_G(gpon_or_xgpon, RDD_MAC_TYPE_ADDRESS_ARR, 0);
    RDD_MAC_TYPE_ENTRY_EPON_OR_XEPON_WRITE_G(epon_or_xepon, RDD_MAC_TYPE_ADDRESS_ARR, 0);
    RDD_MAC_TYPE_ENTRY_PON_WRITE_G(pon, RDD_MAC_TYPE_ADDRESS_ARR, 0);
    RDD_MAC_TYPE_ENTRY_XPON_WRITE_G(xpon, RDD_MAC_TYPE_ADDRESS_ARR, 0);
#endif

    RDD_MAC_TYPE_ENTRY_TYPE_WRITE_G(wan_mac_type, RDD_MAC_TYPE_ADDRESS_ARR, 0);
}

void rdd_mac_type_get(rdd_mac_type *wan_mac_type)
{
     RDD_MAC_TYPE_ENTRY_TYPE_READ_G(*wan_mac_type, RDD_MAC_TYPE_ADDRESS_ARR, 0);
}
#endif

#if !defined(PKTRUNNER_IMPL2)
void rdd_layer2_header_copy_mapping_init(void)
{
    uint16_t i;
    LAYER2_HEADER_COPY_DST_OFFSET_ARRAY(layer2_header_copy_dst_offset_arr, 18);

    RDD_BTRACE("\n");

    for (i = 0; i < RDD_LAYER2_HEADER_COPY_MAPPING_TABLE_SIZE; i++)
        RDD_LAYER2_HEADER_COPY_MAPPING_ENTRY_DST_BUFFER_OFFSET_WRITE_G(layer2_header_copy_dst_offset_arr[i], RDD_LAYER2_HEADER_COPY_MAPPING_TABLE_ADDRESS_ARR, i);
}
#endif

void rdd_drop_precedence_cfg(rdpa_traffic_dir dir, uint16_t eligibility_vector)
{
#if !defined(BCM_DSL_XRDP)
    uint16_t eligibility_vector_ds, eligibility_vector_us, eligibility_vector_used;
#endif
    RDD_BTRACE("eligibility_vector = %d\n", eligibility_vector);

    if (dir == rdpa_dir_ds)
        RDD_SYSTEM_CONFIGURATION_ENTRY_DS_DROP_PRECEDENCE_ELIGIBILITY_VECTOR_WRITE_G(eligibility_vector, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    else
        RDD_SYSTEM_CONFIGURATION_ENTRY_US_DROP_PRECEDENCE_ELIGIBILITY_VECTOR_WRITE_G(eligibility_vector, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);

#if !defined(BCM_DSL_XRDP)
    RDD_SYSTEM_CONFIGURATION_ENTRY_DS_DROP_PRECEDENCE_ELIGIBILITY_VECTOR_READ_G(eligibility_vector_ds, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    RDD_SYSTEM_CONFIGURATION_ENTRY_US_DROP_PRECEDENCE_ELIGIBILITY_VECTOR_READ_G(eligibility_vector_us, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    if (eligibility_vector_ds || eligibility_vector_us)
        eligibility_vector_used = 1;
    else
        eligibility_vector_used = 0;
    RDD_SYSTEM_CONFIGURATION_ENTRY_DP_ELIGIBILITY_VECTOR_USED_WRITE_G(eligibility_vector_used, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
#endif
}


void rdd_rx_flow_entry_set(uint32_t flow_index, RX_FLOW_ENTRY_STRUCT *entry_ptr)
{
#if CHIP_VER < RDP_GEN_62
    RDD_BTRACE("flow_index = %d, destination = %d, vport = %d, counter_id = %d\n",
               flow_index, entry_ptr->flow_dest, entry_ptr->virtual_port, entry_ptr->cntr_id);
#else
    RDD_BTRACE("flow_index = %d, destination = %d, counter_id = %d\n",
               flow_index, entry_ptr->flow_dest, entry_ptr->cntr_id);
#endif

    if (flow_index < RDD_RX_FLOW_TABLE_SIZE)
    {
        RDD_RX_FLOW_ENTRY_FLOW_DEST_WRITE_G(entry_ptr->flow_dest, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
    #if CHIP_VER < RDP_GEN_62
        RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_WRITE_G(entry_ptr->virtual_port, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
    #endif
        RDD_RX_FLOW_ENTRY_CNTR_ID_WRITE_G(entry_ptr->cntr_id, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
    #if !defined(RDP_UFC)
        RDD_RX_FLOW_ENTRY_IS_LAN_WRITE_G(entry_ptr->is_lan, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
    #endif
    }
    else
    {
        BDMF_TRACE_ERR("Out of bound. rdd_rx_flow_entry_set(flow_index %d) beyond %d\n", flow_index, RDD_RX_FLOW_TABLE_SIZE);
    }
}


#if defined(RDP_UFC)
void rdd_vport_cfg_exception_cfg(rdd_rdd_vport vport, bdmf_boolean port_exception)
{
    RDD_BTRACE("vport = %d, port_exception = %d\n", vport, port_exception);

    RDD_VPORT_CFG_ENTRY_EXCEPTION_WRITE_G(port_exception, RDD_VPORT_CFG_TABLE_ADDRESS_ARR, vport);
}
#else
void rdd_rx_flow_exception_cfg(uint32_t flow_index, bdmf_boolean exception)
{
    RDD_BTRACE("flow_index = %d, control = %d\n", flow_index, exception);

    if (flow_index >= RDD_RX_FLOW_TABLE_SIZE)
    {
        BDMF_TRACE_ERR("Out of bound. rdd_rx_flow_exception_cfg(flow_index %d) beyond %d\n", flow_index, RDD_RX_FLOW_TABLE_SIZE);
        return;
    }

    RDD_RX_FLOW_ENTRY_EXCEPTION_WRITE_G(exception, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
}
#endif

#if CHIP_VER < RDP_GEN_62
void rdd_rx_flow_virtual_port_cfg(uint32_t flow_index, uint8_t virtual_port)
{
    RDD_BTRACE("flow_index = %d, virtual port = %d\n", flow_index, virtual_port);

    if (flow_index >= RDD_RX_FLOW_TABLE_SIZE)
    {
        BDMF_TRACE_ERR("Out of bound. rdd_rx_flow_exception_cfg(flow_index %d) beyond %d\n", flow_index, RDD_RX_FLOW_TABLE_SIZE);
        return;
    }

    RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_WRITE_G(virtual_port, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
}
#endif

void rdd_rx_flow_del(uint32_t flow_index)
{
    RDD_BTRACE("flow_index = %d\n", flow_index);

    if (flow_index >= RDD_RX_FLOW_TABLE_SIZE)
    {
        BDMF_TRACE_ERR("Out of bound. rdd_rx_flow_exception_cfg(flow_index %d) beyond %d\n", flow_index, RDD_RX_FLOW_TABLE_SIZE);
        return;
    }

    RDD_RX_FLOW_ENTRY_FLOW_DEST_WRITE_G(0, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
#if CHIP_VER < RDP_GEN_62
    /* For GEM flow virtual port is always RDD_WAN0_VPORT - don't delete after creation */
    if (flow_index >= RDPA_MAX_GEM_FLOW)
        RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_WRITE_G(0, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
#endif
    RDD_RX_FLOW_ENTRY_CNTR_ID_WRITE_G(RX_FLOW_CNTR_GROUP_INVLID_CNTR, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
#if !defined(RDP_UFC)
    RDD_RX_FLOW_ENTRY_EXCEPTION_WRITE_G(0, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
#endif
}

#define TCAM_CONTEXT_SIZE         8
int rdd_rx_flow_cntr_id_get(uint32_t flow_index, uint32_t *cntr_id)
{
    RDD_BTRACE("flow_index = %d\n", flow_index);

    if (flow_index >= RDD_RX_FLOW_TABLE_SIZE)
        return BDMF_ERR_PARM;

    RDD_RX_FLOW_ENTRY_CNTR_ID_READ_G(*cntr_id, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
    return BDMF_ERR_OK;
}

uint32_t rdd_rx_flow_entry_get(uint32_t flow_index, RX_FLOW_ENTRY_STRUCT *entry_ptr)
{
    uint32_t cntr_id;
    uint32_t flow_dest;
#if CHIP_VER < RDP_GEN_62
    uint32_t vport;
#endif
#if !defined(RDP_UFC)
    uint32_t flow_exc;
#endif

    RDD_BTRACE("flow_index = %d, entry_ptr %px\n", flow_index, entry_ptr);

    if (flow_index >= RDD_RX_FLOW_TABLE_SIZE)
    {
        return BDMF_ERR_PARM;
    }

    RDD_RX_FLOW_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
#if CHIP_VER < RDP_GEN_62
    RDD_RX_FLOW_ENTRY_VIRTUAL_PORT_READ_G(vport, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
#endif
    RDD_RX_FLOW_ENTRY_FLOW_DEST_READ_G(flow_dest, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
#if !defined(RDP_UFC)
    RDD_RX_FLOW_ENTRY_EXCEPTION_READ_G(flow_exc, RDD_RX_FLOW_TABLE_ADDRESS_ARR, flow_index);
    entry_ptr->exception = flow_exc;
#endif

    entry_ptr->cntr_id = cntr_id;
#if CHIP_VER < RDP_GEN_62
    entry_ptr->virtual_port = vport;
#endif
    entry_ptr->flow_dest = flow_dest;
    return BDMF_ERR_OK;
}

void rdd_rx_flow_init()
{
    uint32_t i;
    RX_FLOW_ENTRY_STRUCT flow_entry = {};

#if (CHIP_VER >= RDP_GEN_60) && defined(TM_CORE_LOAD_BALANCING)
    RDD_BTRACE("initializing US %d + DS %d flows counters to TX_FLOW_CNTR_GROUP_INVLID_CNTR\n", RDD_TM_FLOW_CNTR_TABLE_SIZE, RDD_DS_TM_FLOW_CNTR_TABLE_SIZE);

    for (i = 0; i < (RDD_TM_FLOW_CNTR_TABLE_SIZE + RDD_DS_TM_FLOW_CNTR_TABLE_SIZE); i++)
    {
        rdd_tm_flow_cntr_cfg(i, TX_FLOW_CNTR_GROUP_INVLID_CNTR);
    }
#else
    RDD_BTRACE("initializing %d flows counters to TX_FLOW_CNTR_GROUP_INVLID_CNTR\n", (RDD_TM_FLOW_CNTR_TABLE_SIZE * 2));

    for (i = 0; i < (RDD_TM_FLOW_CNTR_TABLE_SIZE * 2); i++)
    {
        rdd_tm_flow_cntr_cfg(i, TX_FLOW_CNTR_GROUP_INVLID_CNTR);
    }
#endif

#if CHIP_VER < RDP_GEN_62
    flow_entry.virtual_port = PROJ_DEFS_NUMBER_OF_VPORTS;
#endif
    flow_entry.cntr_id = RX_FLOW_CNTR_GROUP_INVLID_CNTR;
    flow_entry.flow_dest = FLOW_DEST_ETH_ID;
    for (i = 0; i < RX_FLOW_CONTEXTS_NUMBER; i++)
    {
#if defined(BCM_DSL_XRDP) && !defined(RDP_UFC)
        if (i < RDD_NUM_OF_RX_WAN_FLOWS)
            flow_entry.is_lan = 0;
        else
            flow_entry.is_lan = 1;
#endif
        rdd_rx_flow_entry_set(i, &flow_entry);
    }

#if defined(BCM63158) || defined(BCM6813)
#if !defined(RDP_UFC)
    flow_entry.is_lan = 0;
#endif
    flow_entry.virtual_port = RDD_PON_WAN_VPORT;
    rdd_rx_flow_entry_set(RDD_WAN_FLOW_PLOAM, &flow_entry);
#endif
}

void rdd_rx_mirroring_cfg(rdd_rdd_vport vport, bdmf_boolean enable, uint16_t rx_truncate_size)
{
    RDD_BTRACE("vport = %d, enable = %d, rx_truncate_size = %d\n", vport, enable, rx_truncate_size);

#if !defined(BCM_DSL_XRDP) || CHIP_VER >= RDP_GEN_60
    if (vport >= RDD_VPORT_CFG_EX_TABLE_SIZE)
    {
        /* paranoya check, cannot happen */
        BDMF_TRACE_ERR("vport %d is not valid, mirroring configuration cannot be applied\n", vport);
        return;
    }

    RDD_VPORT_CFG_EX_ENTRY_MIRRORING_EN_WRITE_G(enable, RDD_VPORT_CFG_EX_TABLE_ADDRESS_ARR, vport);
#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
    if (!rx_truncate_size)
        rx_truncate_size = MIRRORING_DEF_DISABLE_TRUNCATION_SIZE; /* disable value */
    RDD_MIRRORING_TRUNCATE_ENTRY_TRUNCATE_OFFSET_WRITE_G(rx_truncate_size, RDD_RX_MIRRORING_TABLE_ADDRESS_ARR, vport);
#endif
#endif
}

#if (CHIP_VER < RDP_GEN_100) /* CRDP-TODO SWBCACPE-71598 */
void rdd_tx_mirroring_cfg(rdd_mirroring_cfg_t *rdd_mirroring_cfg, rdd_rdd_vport vport, bdmf_boolean enable, uint16_t tx_truncate_size)
{
#if !defined(BCM_DSL_XRDP) || CHIP_VER >= RDP_GEN_60
    RDD_BTRACE("vport = %d, enable = %d, tx_truncate_size = %d\n", vport, enable, tx_truncate_size);
    if (!enable)
        tx_truncate_size = 0;  /* dont mirror. checked in processing */
#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
    else if (!tx_truncate_size)
        tx_truncate_size = MIRRORING_DEF_DISABLE_TRUNCATION_SIZE; /* dont truncate */
#endif

    switch (rdd_mirroring_cfg->tx_mirror_type)
    {
#ifdef CONFIG_MIRROR_MAX_PKT_SIZE
        case MIRROR_OF_LAN:
            RDD_MIRRORING_TRUNCATE_ENTRY_TRUNCATE_OFFSET_WRITE_G(tx_truncate_size, RDD_ETH_TM_TX_TRUNCATE_MIRRORING_TABLE_ADDRESS_ARR, vport);
#if defined(TM_CORE_LOAD_BALANCING)
            RDD_MIRRORING_TRUNCATE_ENTRY_TRUNCATE_OFFSET_WRITE_G(tx_truncate_size, RDD_PON_TM_TX_TRUNCATE_MIRRORING_TABLE_ADDRESS_ARR, vport);
#endif
            break;

        case MIRROR_OF_WAN:
            if (PROJ_DEFS_NUMBER_OF_US_CORE_PORTS == 1)
            {
                RDD_MIRRORING_TRUNCATE_ENTRY_TRUNCATE_OFFSET_WRITE_G(tx_truncate_size, RDD_PON_TM_TX_TRUNCATE_MIRRORING_TABLE_ADDRESS_ARR, 0);
            }
            else
            {
                RDD_MIRRORING_TRUNCATE_ENTRY_TRUNCATE_OFFSET_WRITE_G(tx_truncate_size, RDD_PON_TM_TX_TRUNCATE_MIRRORING_TABLE_ADDRESS_ARR, vport);
            }
            break;  
#else
        /* to avoid compilation error, check all types even if not supported*/
        case MIRROR_OF_LAN:
        case MIRROR_OF_WAN:
            break;
#endif
        case MIRROR_OF_WLAN:
            RDD_MIRRORING_TRUNCATE_ENTRY_TRUNCATE_OFFSET_WRITE_G(tx_truncate_size, RDD_HOST_TX_TRUNCATE_MIRRORING_TABLE_ADDRESS_ARR, vport);
            break;   
    }
#endif
}
#else /* (CHIP_VER >= RDP_GEN_100) */


int rdd_tx_mirroring_cfg(rdd_vport_id_t schrnr_vport_id, uint8_t tcont_idx, uint8_t mirport_idx, uint8_t mirror_mode, uint16_t queue_idx,
    uint8_t dst_is_cpu, uint16_t truncate_size)
{
    int rc = BDMF_ERR_OK;
    tm_hw_info *hw_info = tm_tree_get_hw_info_by_vport_id(schrnr_vport_id);

    if (hw_info == NULL)
    {
        RDD_BTRACE("rdd_tx_mirroring_cfg error: Invalid hardware info for schrnr vport %d\n", schrnr_vport_id);
        return BCM_ERR_PARM;
    }

    uint32_t gsu_idx = hw_info->gsu_idx;
    uint32_t schrnr_tm_idx = TM_RNR_IDX_FROM_GSU_IDX(gsu_idx);
    uint32_t schrnr_gsu_idx = TM_RNR_RELATIVE_IDX_FROM_GSU_IDX(gsu_idx);
    uint16_t schrnr_image = GET_TM_RUNNER_IMAGE(schrnr_tm_idx);
    uint32_t *mirport_info_array[2] = {RDD_DS_TM_TRANSMIT_MIRROR_PORT_INFO_ADDRESS_ARR, RDD_US_TM_TRANSMIT_MIRROR_PORT_INFO_ADDRESS_ARR};
    uint16_t origbbhtx_port_idx;
    uint16_t mirror_port_offset = 0;
    uint8_t current_mirror_mode;

#if defined(EGR_PD_128)
    /* With EGR_PD_128 the GSU returns 128-bit PDs (EGR_PD_LOG2_BYTES in tm/fw/c/crdp/tm.h), but the
     * MIRRNR PD FIFO and tx_mirror task still handle 64-bit PDs: egress mirroring is not supported yet. */
    if (mirror_mode != MIRROR_MODE_DISABLED)
    {
        RDD_BTRACE("rdd_tx_mirroring_cfg error: egress mirroring is not supported with 128-bit PD\n");
        return BDMF_ERR_NOT_SUPPORTED;
    }
#endif

    if (!GSU_IDX_IS_LAN(gsu_idx) && !GSU_IDX_IS_WAN(gsu_idx))
    {
        RDD_BTRACE("rdd_tx_mirroring_cfg: Invalid vport for tx mirroring (schrnr_tm_idx %d, schrnr_vport_id %d)\n", schrnr_tm_idx, schrnr_vport_id);
        return BDMF_ERR_PARM;
    }
    if (GSU_IDX_IS_WAN(gsu_idx) && (tcont_idx > CRDP_TM_DEFS_TCONT_ID_MIRROR_MAX))
    {
        RDD_BTRACE("rdd_tx_mirroring_cfg: Invalid tcont index for tx mirroring (schrnr_tm_idx %d, tcont_idx %d)\n", schrnr_tm_idx, tcont_idx);
        return BDMF_ERR_PARM;
    }

    RDD_BTRACE("rdd_tx_mirroring_cfg: schrnr_vport_id %d tcont_idx %d mirport_idx %d mirror_mode %d queue_idx %d\n", 
                            schrnr_vport_id, tcont_idx, mirport_idx, mirror_mode, queue_idx);
    
    if (GSU_IDX_IS_LAN(gsu_idx)) /* LAN */
    {
        origbbhtx_port_idx = hw_info->bbh_tx_local_port_id;
        mirror_port_offset = schrnr_gsu_idx;
    }
    else /* WAN */
    {  
        origbbhtx_port_idx = hw_info->bbh_tx_local_port_id + tcont_idx;
        mirror_port_offset = origbbhtx_port_idx;
    }
    
    if (mirror_mode != MIRROR_MODE_DISABLED)
    {
        /* Read current mirror mode in the MIRRNR to check if we can set the new one */
        RDD_TRANSMIT_MIRROR_DESCRIPTOR_MIRROR_MODE_READ_CORE(current_mirror_mode, RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);

        /* Only allow setting new mirror_mode if current is DISABLED or same as the new one */
        if ((current_mirror_mode != MIRROR_MODE_DISABLED) && (current_mirror_mode != mirror_mode))
        {
            RDD_BTRACE("Error: Cannot change mirror mode from %u to %u. Current mode must be DISABLED (0) or same as new mode\n",
                        current_mirror_mode, mirror_mode);
            return BDMF_ERR_PARM;
        }

        /* Configure SCHRRNR */
        RDD_TRANSMIT_MIRROR_PORT_INFO_MIRRNR_BB_ID_WRITE_CORE(BB_ID_MIRRNR, 
                    mirport_info_array[schrnr_tm_idx], mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + schrnr_tm_idx);
        RDD_TRANSMIT_MIRROR_PORT_INFO_MIRRNR_PDFIFO_ADDRESS_WRITE_CORE(GET_OFFSET_MIRRNR_PD_FIFO(mirport_idx) >> 3, 
                    mirport_info_array[schrnr_tm_idx], mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + schrnr_tm_idx);
        RDD_TRANSMIT_MIRROR_PORT_INFO_MIRRNR_WRPTR_ADDRESS_WRITE_CORE(GET_OFFSET_PTR_UPDATE_FROM_SCHRNR(mirport_idx) >> 3, 
                    mirport_info_array[schrnr_tm_idx], mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + schrnr_tm_idx);
        RDD_TRANSMIT_MIRROR_PORT_INFO_MIRPORT_IDX_WRITE_CORE(mirport_idx, 
                    mirport_info_array[schrnr_tm_idx], mirror_port_offset, NUM_OF_PROCESSING_RUNNERS + schrnr_tm_idx);

        /* Configure MIRRNR */
        RDD_TRANSMIT_MIRROR_DESCRIPTOR_SCHRNR_BB_ID_WRITE_CORE(BB_ID_TM_RNR(schrnr_tm_idx), 
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
        RDD_TRANSMIT_MIRROR_DESCRIPTOR_SCHRNR_RDPTR_ADDRESS_WRITE_CORE(
                    (GET_OFFSET_PTR_UPDATE_FROM_MIRRNR(schrnr_image, 0) + mirror_port_offset*sizeof(MIRRNR_PTR_UPDATE_64_STRUCT)) >> 3,
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
        RDD_TRANSMIT_MIRROR_DESCRIPTOR_MIRROR_QUEUE_IDX_WRITE_CORE(queue_idx,
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
        RDD_TRANSMIT_MIRROR_DESCRIPTOR_DST_IS_CPU_WRITE_CORE(dst_is_cpu,
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
        RDD_TRANSMIT_MIRROR_DESCRIPTOR_TRUNCATE_SIZE_WRITE_CORE(truncate_size,
                    RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);

        /* Configure ORIGBBHTX */
        drv_bbh_tx_common_mirrorcfg_egress(hw_info->bbh_tx_chan_idx, origbbhtx_port_idx, mirport_idx);

        /* MIRBBHTX has been configured in data_path_init.c */

        RDD_BTRACE("bbhtx: update-mirror-rnr cfg task id = %d, bb-id = %d\n", GET_UPDATE_MIRROR_TASK_ID(mirport_idx), BB_ID_MIRRNR);

        /* Set mirror mode in the MIRRNR */
        RDD_TRANSMIT_MIRROR_DESCRIPTOR_MIRROR_MODE_WRITE_CORE(mirror_mode, 
            RDD_TRANSMIT_MIRROR_DESCRIPTOR_ADDRESS_ARR, mirport_idx, NUM_OF_PROCESSING_RUNNERS + MIRRNR_IDX);
    }

    /* Enable/disable egress mirroring on the SCHRNR. This driver service request will set the skipped_pd_cnt in the SCHRNR_PTR_UPDATE.
     * This will be synced by the SCHRNR to the MIRRNR in the Tx task. The MIRRNR will then use it in its update_mirror.
     * The driver service request will also set the mirror_mode field for the tx task of the SCHRNR. 
     * Note that the mirror_mode for the MIRRNR is set separately (see above). */
    DRIVER_SERVICE_REQUEST_STRUCT request_info;
    request_info.dword_64[0] = 0;
    request_info.driver_service_egress_mirror_enable.cmd = DRIVER_SERVICE_TYPE_ENABLE_EGRESS_MIRROR;
    request_info.driver_service_egress_mirror_enable.mirror_port_info_offset = mirror_port_offset;
    request_info.driver_service_egress_mirror_enable.mirror_mode = mirror_mode;
    rc = rdd_write_driver_service_request(schrnr_tm_idx, request_info, NULL);
    
    
    /* Enable/disable ORIGBBHTX mirroring. We do this after the driver service request but note that this doesn't mean that we know when
     * the Runner will actually execute the driver service request. It should work either way:
     * - If the ORIGBBHTX wakeup is enabled after the driver service task:
     *          We might miss update_mirror wake-ups for the first few PDs. Those will be compensated once the first wake-up occurs. Hence
     *          the only consequence is a mirroring delay for those PDs. 
     * - If the ORIGBBHTX wakeup is enabled before the driver service task:
     *          We will never send a PD with mirror_indication = 1 to the ORIGBBHTX until the driver service task is executed.
     *          See 'The ORIGBBHTX is ahead of the Tx task.' comment in update_mirror.c. */
    drv_bbh_tx_common_mirrorcfg_enable_wakeup(hw_info->bbh_tx_chan_idx, origbbhtx_port_idx, mirror_mode != MIRROR_MODE_DISABLED);


    return rc;
}


#endif

void rdd_rx_mirroring_direct_cfg(bdmf_boolean enable)
{
    RDD_BTRACE("enable = %d\n", enable);
#if defined(EPON) || defined(CONFIG_GPON_UFC)
    GROUP_MWRITE_8(RDD_RX_MIRRORING_DIRECT_ENABLE_ADDRESS_ARR, 0, enable);
#endif
}

static uint8_t g_lookup_port_init_mapping_table[RDD_VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_SIZE];

void rdd_lookup_ports_mapping_table_init(void)
{
    uint16_t i;

    for (i = 0; i < RDD_VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_SIZE; i++)
        rdd_lookup_ports_mapping_table_set(i, 0xFF);
}


int rdd_lookup_ports_mapping_table_set(rdd_vport_id_t vport, uint8_t lookup_port)
{
    bdmf_error_t err = rdd_ag_processing_vport_to_lookup_port_mapping_table_set(vport, lookup_port);

    if (!err)
    {
        g_lookup_port_init_mapping_table[vport] = lookup_port;
    }

    return err;
}

int rdd_lookup_ports_mapping_table_restore(rdd_vport_id_t vport)
{
    uint8_t lookup_port;
    bdmf_error_t rc;

    if (vport >= RDD_VPORT_TO_LOOKUP_PORT_MAPPING_TABLE_SIZE)
    {
        return BDMF_ERR_PARM;
    }

    lookup_port = g_lookup_port_init_mapping_table[vport];
    rc = rdd_ag_processing_vport_to_lookup_port_mapping_table_set(vport, lookup_port);

    return rc;
}


void rdd_loopback_cfg(rdd_rdd_vport vport, bdmf_boolean control)
{
    RDD_BTRACE("vport = %d, control = %d\n", vport, control);
#if defined(RX_LOOPBACK)
    RDD_VPORT_CFG_EX_ENTRY_LOOPBACK_EN_WRITE_G(control, RDD_VPORT_CFG_EX_TABLE_ADDRESS_ARR, vport);
#endif
}

void rdd_loopback_queue_set(rdd_rdd_vport vport, uint32_t queue_id)
{
    RDD_BTRACE("vport = %d, queue = %d\n", vport, queue_id);

#if CHIP_VER >= RDP_GEN_61
    RDD_BYTES_2_BITS_WRITE_G(queue_id, RDD_LOOPBACK_QUEUE_TABLE_ADDRESS_ARR, vport);
#else
    GROUP_MWRITE_8(RDD_LOOPBACK_QUEUE_TABLE_ADDRESS_ARR, vport, queue_id);
#endif
}

void rdd_loopback_wan_flow_set(uint32_t flow)
{
    RDD_BTRACE("wan_flow = %d\n", flow);
#if !defined(BCM_DSL_XRDP)
    GROUP_MWRITE_8(RDD_LOOPBACK_WAN_FLOW_TABLE_ADDRESS_ARR, 0, flow);
#endif
}

void rdd_ingress_qos_drop_miss_ratio_set(uint32_t drop_miss_ratio)
{
    RDD_BTRACE("drop_miss_ratio = %d\n", drop_miss_ratio);
#if CHIP_VER < RDP_GEN_61
    GROUP_MWRITE_8(RDD_INGRESS_QOS_DONT_DROP_RATIO_ADDRESS_ARR, 0, drop_miss_ratio);
#endif
}

void rdd_ingress_qos_wan_untagged_priority_set(bdmf_boolean wan_untagged_priority)
{
    RDD_BTRACE("wan_untagged_priority = %d\n", wan_untagged_priority);

#if !defined(BCM_DSL_XRDP) && (CHIP_VER < RDP_GEN_61)
    GROUP_MWRITE_8(RDD_INGRESS_QOS_WAN_UNTAGGED_PRIORITY_ADDRESS_ARR, 0, wan_untagged_priority);
#endif
}

void rdd_tm_flow_cntr_cfg(uint32_t cntr_entry, uint32_t cntr_id)
{
    RDD_BTRACE("cntr_entry = %d, cntr_id = %d\n", cntr_entry, cntr_id);

#if defined(BCM4918)
    if (cntr_entry < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry);
#elif defined(BCM_PON_XRDP)
    if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry);
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#elif defined(BCM6813)
    if (RDD_IS_TM_PON_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_PON_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_PON_FLOW_ID(cntr_entry));
    else if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_US_ETH_FLOW_CNTR_ID(cntr_entry));
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#elif defined(BCM63146)
    if (RDD_IS_TM_DSL_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_DSL_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_DSL_FLOW_ID(cntr_entry));
    else if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_US_ETH_FLOW_CNTR_ID(cntr_entry));
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#elif defined(BCM63158)
    if (RDD_IS_TM_PON_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_PON_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_PON_FLOW_ID(cntr_entry));
    else if (RDD_IS_TM_DSL_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_DSL_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_DSL_FLOW_ID(cntr_entry));
    else if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_US_TM_ETH_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_US_ETH_FLOW_CNTR_ID(cntr_entry));
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_WRITE_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#endif
}

uint32_t rdd_tm_flow_cntr_id_get(uint32_t cntr_entry)
{
    uint32_t cntr_id = TX_FLOW_CNTR_GROUP_INVLID_CNTR;

    /*RDD_BTRACE("cntr_entry = %d\n", cntr_entry);*/


#if defined(BCM4918)
    RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry);
#elif defined(BCM_PON_XRDP)
    if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry);
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#elif defined(BCM6813)
    if (RDD_IS_TM_PON_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_PON_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_PON_FLOW_ID(cntr_entry));
    else if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_US_ETH_FLOW_CNTR_ID(cntr_entry));
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#elif defined(BCM63146)
    if (RDD_IS_TM_DSL_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_DSL_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_DSL_FLOW_ID(cntr_entry));
    else if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_US_ETH_FLOW_CNTR_ID(cntr_entry));
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#elif defined(BCM63158)
    if (RDD_IS_TM_PON_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_PON_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_PON_FLOW_ID(cntr_entry));
    else if (RDD_IS_TM_DSL_FLOW_ID(cntr_entry))
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_DSL_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_DSL_FLOW_ID(cntr_entry));
    else if (cntr_entry < RDD_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_US_TM_ETH_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, RDD_TX_US_ETH_FLOW_CNTR_ID(cntr_entry));
    else if (cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE < RDD_DS_TM_FLOW_CNTR_TABLE_SIZE)
        RDD_TM_FLOW_CNTR_ENTRY_CNTR_ID_READ_G(cntr_id, RDD_DS_TM_TM_FLOW_CNTR_TABLE_ADDRESS_ARR, cntr_entry-RDD_TM_FLOW_CNTR_TABLE_SIZE);
#endif

    return cntr_id;
}

int rdd_port_or_wan_flow_to_tx_flow_and_table_ptr(uint16_t port_or_wan_flow,
                                                  rdpa_traffic_dir dir, uint32_t **table_arr_ptr)
{
#if !defined(BCM_PON_XRDP)
    int tx_flow;

#if defined(CONFIG_BCM_TCONT) || defined(EPON)
    if ((dir == rdpa_dir_us) && RDD_IS_TM_PON_FLOW_ID(port_or_wan_flow))
    {
        /* PON */
        tx_flow = RDD_TX_PON_FLOW_ID(port_or_wan_flow);
#if CHIP_VER >= RDP_GEN_60
        *table_arr_ptr = RDD_PON_TX_FLOW_ENABLE_TABLE_ADDRESS_ARR;
#else
        *table_arr_ptr = RDD_PON_TX_FLOW_TABLE_ADDRESS_ARR;
#endif
    }
    else
#endif
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    if ((dir == rdpa_dir_us) && RDD_IS_TM_DSL_FLOW_ID(port_or_wan_flow))
    {
        /* DSL */
        tx_flow = RDD_TX_DSL_FLOW_ID(port_or_wan_flow);
#if CHIP_VER >= RDP_GEN_60
        *table_arr_ptr = RDD_DSL_TX_FLOW_ENABLE_TABLE_ADDRESS_ARR;
#else
        *table_arr_ptr = RDD_DSL_TX_FLOW_TABLE_ADDRESS_ARR;
#endif
    }
    else
#endif
    {
        /* VPORT, which include GBE WAN port */
#if CHIP_VER >= RDP_GEN_60
        if (port_or_wan_flow >= VPORT_TX_FLOW_ENABLE_NUM_ENTRIES)
        {
            BDMF_TRACE_ERR("port_or_wan_flow %d is over supported VPORT range %d",
                            port_or_wan_flow, VPORT_TX_FLOW_ENABLE_NUM_ENTRIES);
            return -1;
        }
        tx_flow = port_or_wan_flow;
        *table_arr_ptr = RDD_VPORT_TX_FLOW_ENABLE_TABLE_ADDRESS_ARR;
#else
        if (port_or_wan_flow >= RDD_VPORT_TX_FLOW_TABLE_SIZE)
        {
            BDMF_TRACE_ERR("port_or_wan_flow %d is over supported VPORT range %d",
                            port_or_wan_flow, RDD_VPORT_TX_FLOW_TABLE_SIZE);
            return -1;
        }
        tx_flow = port_or_wan_flow;
        *table_arr_ptr = RDD_VPORT_TX_FLOW_TABLE_ADDRESS_ARR;
#endif
    }
    return tx_flow;
#else
    return 0;
#endif
}

void rdd_tx_flow_enable(uint16_t port_or_wan_flow, rdpa_traffic_dir dir, bdmf_boolean enable)
{
#if !defined(BCM_PON_XRDP)
    int tx_flow;
    uint32_t *table_addr_arr;

    tx_flow = rdd_port_or_wan_flow_to_tx_flow_and_table_ptr(port_or_wan_flow, dir, &table_addr_arr);
    if (tx_flow < 0)
        return;

    RDD_BTRACE("Invalidating port/wan_flow: %d ; tx_flow: %d, dir: %d; enable: %d\n",
               port_or_wan_flow, tx_flow, dir, enable);
#if CHIP_VER >= RDP_GEN_60
    RDD_TX_FLOW_BIT_WRITE_G(enable, table_addr_arr, tx_flow);
#else
    RDD_TX_FLOW_ENTRY_VALID_WRITE_G(enable, table_addr_arr, tx_flow);
#endif
#else
    uint16_t tx_flow = PORT_OR_WAN_FLOW_TO_TX_FLOW(port_or_wan_flow, dir);

    RDD_BTRACE("Invalidating port/wan_flow: %d ; tx_flow: %d, dir: %d; enable: %d\n",
               port_or_wan_flow, tx_flow, dir, enable);
#if CHIP_VER >= RDP_GEN_60
    RDD_TX_FLOW_BIT_WRITE_G(enable, RDD_TX_FLOW_ENABLE_TABLE_ADDRESS_ARR, tx_flow);
#else
    RDD_TX_FLOW_ENTRY_VALID_WRITE_G(enable, RDD_TX_FLOW_TABLE_ADDRESS_ARR, tx_flow);
#endif
#endif
}

void rdd_qm_queue_to_tx_flow_tbl_cfg(uint16_t qm_queue, rdpa_traffic_dir dir, rdpa_port_type wan_type)
{
#if defined(BCM_DSL_XRDP)
/* TODO! improve this!!
 *  QM_QUEUE_TO_TX_FLOW + TX_FLOW_TABLE is only used in cpu_tx, luckily for
 *  all DSL_XRDP, cpu_tx are assigned to image2, but the below code is not
 *  expandable, if image assignment for cpu_tx is changed. */
    static uint8_t qm_queue_to_tx_flow_first_time = 1;
    int i;
    uint16_t tx_flow_table_addr;

    if (qm_queue_to_tx_flow_first_time)
    {
        qm_queue_to_tx_flow_first_time = 0;
        /* TODO: if we decide to improve tx_flow_check for all processing_images,
         * then the folloing needs to be improved */
        for (i = 0; i < RDD_IMAGE_CPU_TX_QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_SIZE; i++)
#if CHIP_VER >= RDP_GEN_60
            RDD_BYTES_2_BITS_WRITE_G(IMAGE_CPU_TX_VPORT_TX_FLOW_ENABLE_TABLE_ADDRESS, RDD_QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_ADDRESS_ARR, i);
#else
            RDD_BYTES_2_BITS_WRITE_G(IMAGE_CPU_TX_VPORT_TX_FLOW_TABLE_ADDRESS, RDD_QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_ADDRESS_ARR, i);
#endif
    }

    if (qm_queue >= RDD_QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_SIZE)
        return;

    /* TODO: if we decide to improve tx_flow_check for all processing_images,
     * then the folloing needs to be improved */
#if defined(CONFIG_RNR_DSL_INTF_SUPPORT)
    if ((dir == rdpa_dir_us) && (wan_type == rdpa_port_dsl))
#if CHIP_VER >= RDP_GEN_60
        tx_flow_table_addr = IMAGE_CPU_TX_DSL_TX_FLOW_ENABLE_TABLE_ADDRESS;
#else
        tx_flow_table_addr = IMAGE_CPU_TX_DSL_TX_FLOW_TABLE_ADDRESS;
#endif
    else
#endif
#if defined(CONFIG_BCM_TCONT) || defined(EPON)
    if ((dir == rdpa_dir_us) && (wan_type >= rdpa_port_gpon) && (wan_type <= rdpa_port_xepon))
#if CHIP_VER >= RDP_GEN_60
        tx_flow_table_addr = IMAGE_CPU_TX_PON_TX_FLOW_ENABLE_TABLE_ADDRESS;
#else
        tx_flow_table_addr = IMAGE_CPU_TX_PON_TX_FLOW_TABLE_ADDRESS;
#endif
    else
#endif
#if CHIP_VER >= RDP_GEN_60
    tx_flow_table_addr = IMAGE_CPU_TX_VPORT_TX_FLOW_ENABLE_TABLE_ADDRESS;
#else
    tx_flow_table_addr = IMAGE_CPU_TX_VPORT_TX_FLOW_TABLE_ADDRESS;
#endif

    RDD_BYTES_2_BITS_WRITE_G(tx_flow_table_addr, RDD_QM_QUEUE_TO_TX_FLOW_TABLE_PTR_TABLE_ADDRESS_ARR, qm_queue);
#endif
}

extern FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;

void rdd_update_global_fpm_cfg(void)
{
    /* write global FPM congifuration */
    RDD_FPM_GLOBAL_CFG_FPM_BASE_LOW_WRITE_G(g_fpm_hw_cfg.fpm_base_low, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_BASE_HIGH_WRITE_G(g_fpm_hw_cfg.fpm_base_high, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_SIZE_WRITE_G(g_fpm_hw_cfg.fpm_token_size, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);

    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_SHIFT_WRITE_G(g_fpm_hw_cfg.fpm_token_shift, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_ADD_SHIFT_WRITE_G(g_fpm_hw_cfg.fpm_token_add_shift, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_INV_MANT_WRITE_G(g_fpm_hw_cfg.fpm_token_inv_mant, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_INV_EXP_WRITE_G(g_fpm_hw_cfg.fpm_token_inv_exp, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);

#if CHIP_VER >= RDP_GEN_60
    RDD_FPM_GLOBAL_CFG_DDR_TOKEN_INFO_LOW_WRITE_G(g_fpm_hw_cfg.ddr_token_info_low, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_DDR_TOKEN_INFO_HIGH_WRITE_G(g_fpm_hw_cfg.ddr_token_info_high, RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
#endif
}

void rdd_fpm_pool_number_mapping_cfg(uint16_t fpm_base_token_size)
{
    uint8_t i;

#if !defined(PKTRUNNER_IMPL2)
    uint8_t headers_per_fpm;
#endif
    uint8_t num_of_tokens_pool[4];

    switch (fpm_base_token_size)
    {
    case FPM_BUF_SIZE_256:
        g_fpm_hw_cfg.fpm_token_shift = 7;
        g_fpm_hw_cfg.fpm_token_add_shift = 7;         /* multiply 1*2^8 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 1;
        g_fpm_hw_cfg.fpm_token_inv_exp = 8;           /* divide by 256 */
        break;

    case FPM_BUF_SIZE_512:
        g_fpm_hw_cfg.fpm_token_shift = 8;
        g_fpm_hw_cfg.fpm_token_add_shift = 8;         /* multiply 1*2^9 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 1;
        g_fpm_hw_cfg.fpm_token_inv_exp = 9;           /* divide by 512 */
        break;

    case FPM_BUF_SIZE_1K:
        g_fpm_hw_cfg.fpm_token_shift = 9;
        g_fpm_hw_cfg.fpm_token_add_shift = 9;         /* multiply 1*2^10 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 1;
        g_fpm_hw_cfg.fpm_token_inv_exp = 10;          /* divide by 1024 */
        break;

    case FPM_BUF_SIZE_2K:
        g_fpm_hw_cfg.fpm_token_shift = 10;
        g_fpm_hw_cfg.fpm_token_add_shift = 10;        /* multiply 1*2^11 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 1;
        g_fpm_hw_cfg.fpm_token_inv_exp = 11;          /* divide by 2048 */
        break;

    case FPM_BUF_SIZE_320:
        g_fpm_hw_cfg.fpm_token_shift = 8;
        g_fpm_hw_cfg.fpm_token_add_shift = 6;         /* multiply 320=10*2^5 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 0xCCCD;
        g_fpm_hw_cfg.fpm_token_inv_exp = 24;          /* divide by 320 */
        break;

    case FPM_BUF_SIZE_640:
        g_fpm_hw_cfg.fpm_token_shift = 9;
        g_fpm_hw_cfg.fpm_token_add_shift = 7;         /* multiply 640=10*2^6 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 0xCCCD;
        g_fpm_hw_cfg.fpm_token_inv_exp = 25;          /* divide by 640 */
        break;

    case FPM_BUF_SIZE_1280:
        g_fpm_hw_cfg.fpm_token_shift = 10;
        g_fpm_hw_cfg.fpm_token_add_shift = 8;         /* multiply 1280=10*2^7 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 0xCCCD;        
        g_fpm_hw_cfg.fpm_token_inv_exp = 26;          /* divide by 1280 */
        break;

    case FPM_BUF_SIZE_2560:
        g_fpm_hw_cfg.fpm_token_shift = 11;
        g_fpm_hw_cfg.fpm_token_add_shift = 9;         /* multiply 2560=10*2^8 */
        g_fpm_hw_cfg.fpm_token_inv_mant = 0xCCCD;     
        g_fpm_hw_cfg.fpm_token_inv_exp = 27;          /* divide by 2560 */
        break;

    default:
        BDMF_TRACE_ERR("Unsupported FPM buffer size %d", fpm_base_token_size);
    }

    for (i = 0; i < 4; i++)
    {
        num_of_tokens_pool[i] = drv_xpm_get_token_num_by_pool(i);
    }

    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_NUM_POOL0_WRITE_G(num_of_tokens_pool[0],
        RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_NUM_POOL1_WRITE_G(num_of_tokens_pool[1],
        RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_NUM_POOL2_WRITE_G(num_of_tokens_pool[2],
        RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);
    RDD_FPM_GLOBAL_CFG_FPM_TOKEN_NUM_POOL3_WRITE_G(num_of_tokens_pool[3],
        RDD_FPM_GLOBAL_CFG_ADDRESS_ARR, 0);

    /*
        Converting number of buffers to pool id
    */

    for (i = 0; i < RDD_FPM_POOL_NUMBER_MAPPING_TABLE_SIZE; i++)
    {
        if (i < num_of_tokens_pool[FPM_POOL_ID_3])
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_3,
                              RDD_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
        else if (i < num_of_tokens_pool[FPM_POOL_ID_2])
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_2,
                              RDD_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
        else if (i < num_of_tokens_pool[FPM_POOL_ID_1])
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_1,
                              RDD_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
        else
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_0,
                              RDD_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
    }



#if !defined(PKTRUNNER_IMPL2)
    /*
        This is a mapping function from number of flooding replications to FPM pool number
        according to configured fpm_base_token_size. The pool number is calculated using the
        configured fpm base token size - usually 512 bytes, the replication header size and the pool
        indication indexing (0:8 1:4 2:2 3:1 FPMs).
    */

    /* How many headers are in an FPM */
    headers_per_fpm = fpm_base_token_size / RDD_MCAST_FPM_HEADER_SLOT_HEADER_MAX_SIZE_NUMBER;

    /* Since FW holds replications_number = (replication number - 1) we set the thresholds accordingly.
       We assume table was initialized with zeros (8 FPMs) */
    for (i = 0; i < RDD_FLOODING_HEADER_FPM_POOL_NUMBER_MAPPING_TABLE_SIZE; i++)
    {
        if (i < headers_per_fpm)
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_3,
              RDD_FLOODING_HEADER_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
        else if (i < 2 * headers_per_fpm)
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_2,
              RDD_FLOODING_HEADER_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
        else if (i < 4 * headers_per_fpm)
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_1,
              RDD_FLOODING_HEADER_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
        else if (i < 8 * headers_per_fpm)
            RDD_FPM_POOL_NUMBER_POOL_NUMBER_WRITE_G(FPM_POOL_ID_0,
              RDD_FLOODING_HEADER_FPM_POOL_NUMBER_MAPPING_TABLE_ADDRESS_ARR, i);
    }
#endif
}

#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
void rdd_max_pkt_len_table_init(void)
{
    /* index 0 in the table is used by invalid pathstat_idx and dummy flows (natc_miss bypass) */
    RDD_BYTES_2_BITS_WRITE_G(DUMMY_MAX_PKT_LEN, RDD_MAX_PKT_LEN_TABLE_ADDRESS_ARR, 0);
}
#endif

void rdd_multicast_filter_cfg(rdpa_mcast_filter_method mcast_prefix_filter)
{
    if (mcast_prefix_filter == rdpa_mcast_filter_method_mac || mcast_prefix_filter == rdpa_mcast_filter_method_mac_and_ip)
    	RDD_IPTV_CLASSIFICATION_CFG_ENTRY_DA_PREFIX_MODE_MAC_WRITE_G(1, RDD_IPTV_CLASSIFICATION_CFG_TABLE_ADDRESS_ARR, 0);
    else
    	RDD_IPTV_CLASSIFICATION_CFG_ENTRY_DA_PREFIX_MODE_MAC_WRITE_G(0, RDD_IPTV_CLASSIFICATION_CFG_TABLE_ADDRESS_ARR, 0);


    if (mcast_prefix_filter == rdpa_mcast_filter_method_ip || mcast_prefix_filter == rdpa_mcast_filter_method_mac_and_ip)
        RDD_IPTV_CLASSIFICATION_CFG_ENTRY_DA_PREFIX_MODE_IP_WRITE_G(1, RDD_IPTV_CLASSIFICATION_CFG_TABLE_ADDRESS_ARR, 0);
    else
        RDD_IPTV_CLASSIFICATION_CFG_ENTRY_DA_PREFIX_MODE_IP_WRITE_G(0, RDD_IPTV_CLASSIFICATION_CFG_TABLE_ADDRESS_ARR, 0);

    if (mcast_prefix_filter == rdpa_mcast_filter_method_none)
    {
        RDD_IPTV_CLASSIFICATION_CFG_ENTRY_DA_PREFIX_MODE_MAC_WRITE_G(0, RDD_IPTV_CLASSIFICATION_CFG_TABLE_ADDRESS_ARR, 0);
        RDD_IPTV_CLASSIFICATION_CFG_ENTRY_DA_PREFIX_MODE_IP_WRITE_G(0, RDD_IPTV_CLASSIFICATION_CFG_TABLE_ADDRESS_ARR, 0);
    }
}

void rdd_iptv_status_cfg(bdmf_boolean iptv_status)
{
    RDD_IPTV_CLASSIFICATION_CFG_ENTRY_IPTV_EN_WRITE_G(iptv_status, RDD_IPTV_CLASSIFICATION_CFG_TABLE_ADDRESS_ARR, 0);
}

bdmf_error_t rdd_iptv_lkp_miss_action_cfg(rdpa_forward_action new_lookup_miss_action)
{
    if (new_lookup_miss_action == rdpa_forward_action_drop)
    {
        RDD_SYSTEM_CONFIGURATION_ENTRY_IPTV_LOOKUP_MISS_ACTION_WRITE_G(0, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    }
    else if (new_lookup_miss_action == rdpa_forward_action_host)
    {
        RDD_SYSTEM_CONFIGURATION_ENTRY_IPTV_LOOKUP_MISS_ACTION_WRITE_G(1, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    }
    else
        return BDMF_ERR_PARM;

    return BDMF_ERR_OK;
}

void rdd_ecn_remark_enable_cfg(bdmf_boolean ecn_remark_enable)
{
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
    RDD_ECN_IPV6_REMARK_ENTRY_ENABLED_WRITE_G(ecn_remark_enable, RDD_ECN_IPV6_REMARK_TABLE_ADDRESS_ARR, 0);
#endif
}

bdmf_boolean rdd_ecn_remark_enable_get(void)
{
    bdmf_boolean ecn_remark_enable = 0;
#if defined(BCM_PON_XRDP) && !defined(RDP_UFC)
    RDD_ECN_IPV6_REMARK_ENTRY_ENABLED_READ_G(ecn_remark_enable, RDD_ECN_IPV6_REMARK_TABLE_ADDRESS_ARR, 0);
#endif
    return ecn_remark_enable;
}

void rdd_tcp_ack_priority_flow_set(bdmf_boolean enable)
{
 #if (CHIP_VER >= RDP_GEN_60)
    int i, rc = BDMF_ERR_OK;
 #endif

    RDD_BTRACE("enable = %d\n", (int)enable);

    RDD_SYSTEM_CONFIGURATION_ENTRY_TCP_PURE_ACK_FLOWS_WRITE_G(enable, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);

#if (CHIP_VER >= RDP_GEN_60)
    /* configure parser for pure ack detection */
    for (i = 0; !rc && i < NUM_OF_RNR_QUAD; i++)
    {
        rc = drv_rnr_quad_parser_pure_ack_set(i, enable);
    }

    if (rc)
        BDMF_TRACE_ERR("Failed to set pure ack in runner\n");
#endif
}

bdmf_boolean rdd_tcp_ack_priority_flow_get(void)
{
    bdmf_boolean enable = 0;

    RDD_SYSTEM_CONFIGURATION_ENTRY_TCP_PURE_ACK_FLOWS_READ_G(enable, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    return enable;
}

void rdd_system_congestion_ctrl_enable(bdmf_boolean enable)
{
#if defined(BCM_DSL_XRDP)
    RDD_SYSTEM_CONFIGURATION_ENTRY_CONGESTION_CTRL_WRITE_G(enable, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
#endif
}

bdmf_boolean rdd_system_congestion_ctrl_get(void)
{
#if defined(BCM_DSL_XRDP)
    bdmf_boolean enable;

    RDD_SYSTEM_CONFIGURATION_ENTRY_CONGESTION_CTRL_READ_G(enable, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
    return enable;
#else
    /* for BCM_PON_XRDP, congestion ctrl is always enabled */
    return 1;
#endif
}

#if defined(TM_C_CODE)
static uint8_t ds_bbh_queue_mapping_vector[RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_NUMBER] = {};

void bbh_queue_to_bbh_queue_desc_mapping_init(rdp_runner_image_e runner_image)
{
    uint8_t max_bbh_queue_mapping_index;
    uint8_t max_tm_index, i, j;
#if defined(TM_CORE_LOAD_BALANCING)
#if defined(BCM63146)
    uint8_t bbh_queue_desc_idx_default[2] = {RDD_US_CHANNEL_OFFSET_ETHWAN,
                                             RDD_US_CHANNEL_OFFSET_DSL};
#else
    uint8_t bbh_queue_desc_idx_default[3] = {RDD_US_CHANNEL_OFFSET_ETHWAN,
                                             RDD_US_CHANNEL_OFFSET_ETHWAN_1,
                                             RDD_US_CHANNEL_OFFSET_TCONT};
#endif
#else
    uint8_t bbh_queue_desc_idx_default[3] = {0, 0, 0};
#endif

    DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *ds_entry = RDD_DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(get_runner_idx(runner_image));
    max_bbh_queue_mapping_index = RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_NUMBER;
    max_tm_index = RDD_DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_SIZE;

#if defined(TM_CORE_LOAD_BALANCING)
    if (runner_image == us_tm_runner_image)
    {
        US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *us_entry =
                RDD_US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(
                        get_runner_idx(runner_image));

        max_tm_index = RDD_US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_SIZE;
        for (j = 0; j < max_tm_index; j++)
        {
            for (i = 0; i < max_bbh_queue_mapping_index; i++)
            {
                RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(
                        bbh_queue_desc_idx_default[j], &us_entry->entry[j], i);
            }
        }
        return;
    }
#endif
        
    for (j = 0; j < max_tm_index; j++)
    {
        for (i = 0; i < max_bbh_queue_mapping_index; i++)
        {
            RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(
                    bbh_queue_desc_idx_default[j], &ds_entry->entry[j], i);
        }
    }
}

uint8_t rdd_bbh_queue_to_bbh_queue_desc_mapping_set(rdpa_port_type type, uint32_t index, uint8_t bbh_queue)
{
    static uint8_t first_time = 1;
    uint8_t core_index = port_mapping_tx_runner_core_get(type, index);
    uint8_t tm_index = port_mapping_tm_ds_index_get(type, index);
    DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *ds_entry;
    US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *us_entry;
    rdpa_traffic_dir dir;
#if defined(MULTIPLE_TM_ON_RNR_CORE) && !defined(TM_CORE_LOAD_BALANCING)
    uint8_t i;
#endif

    dir = port_mapping_tm_index_get(type, index);

#if !defined(MULTIPLE_TM_ON_RNR_CORE)
    /* tm per core (index should be zero) */
    tm_index = 0;
#endif
    if (first_time)
    {
        bbh_queue_to_bbh_queue_desc_mapping_init(ds_tm_runner_image);
#if ((!defined(MULTIPLE_TM_ON_RNR_CORE) && defined(MULTIPLE_BBH_TX_LAN) && (CHIP_VER < RDP_GEN_100)))
        bbh_queue_to_bbh_queue_desc_mapping_init(ds_tm_1_runner_image);
        bbh_queue_to_bbh_queue_desc_mapping_init(ds_tm_2_runner_image);
#endif
#if defined(TM_CORE_LOAD_BALANCING)
        bbh_queue_to_bbh_queue_desc_mapping_init(us_tm_runner_image);
#endif
        first_time = 0;
    }

    if (dir == rdpa_dir_us)
    {
        us_entry = RDD_US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(core_index);
        /*us_entry->entry.index[bbh_queue] = bbh_queue;*/
#if defined(TM_CORE_LOAD_BALANCING)
        if (type == rdpa_port_emac)
        {
            /* The queue descriptor mapping index needs to be unique across BBH_TX_LAN and BBH_TX_LAN_1.
             * It also needs to account for a relative offset when LAN and WAN are sharing the same TM BBH
             * queue table. */
            index = port_mapping_channel_get(type, index);
            RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(index, &us_entry->entry[tm_index], bbh_queue);
            return index; 
        }
        else
        {
            RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(bbh_queue, &us_entry->entry[TM_INDEX_DSL_OR_PON],
                bbh_queue - port_mapping_channel_get(type, index));
            return bbh_queue; 
        }
#else
        {
            RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(bbh_queue, &us_entry->entry, bbh_queue);
            return bbh_queue; 
        }
#endif
    }

    ds_entry = RDD_DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(core_index);

#if defined(TM_CORE_LOAD_BALANCING)
    /* value (index) needs to be unique across BBH_TX_LAN and BBH_TX_LAN_1 */
    RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(index, &ds_entry->entry[tm_index], bbh_queue);
    return index; 
#elif !defined(MULTIPLE_TM_ON_RNR_CORE)
    /* 6888 each tm has seperate core */
    RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(bbh_queue, &ds_entry->entry[tm_index], bbh_queue);
    return bbh_queue; 
#else
    /* find empty index */
    for (i = 0; i < RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_NUMBER; i++)
    {
        if (!ds_bbh_queue_mapping_vector[i])
        {
            /*ds_entry->entry[tm_index].index[bbh_queue] = i;*/
            RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(i, &ds_entry->entry[tm_index], bbh_queue);
            ds_bbh_queue_mapping_vector[i] = 1;
            return i;
        }
    }
    return -1;
#endif
}

uint8_t rdd_bbh_queue_to_bbh_queue_desc_mapping_get(rdpa_port_type type, uint32_t channel_id, uint8_t bbh_queue)
{
    uint8_t core_index = port_mapping_tx_runner_core_get(type, channel_id);
    uint8_t tm_index = port_mapping_get_tm_index_by_channel_id(type, channel_id);
    DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *ds_entry;
    US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *us_entry;
    uint8_t val;
    rdpa_traffic_dir dir;
    dir = port_mapping_tm_index_get(type, channel_id);

    if (dir == rdpa_dir_us)
    {
        us_entry = RDD_US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(core_index);
        RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_READ(val, &us_entry->entry, bbh_queue);
        return val;
    }
    else
    {
#if !defined(MULTIPLE_TM_ON_RNR_CORE)
        /* tm per core (index should be zero) */
        tm_index = 0;
#endif
        ds_entry = RDD_DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(core_index);
        RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_READ(val, &ds_entry->entry[tm_index], bbh_queue);
        return val;
    }
}

void rdd_bbh_queue_to_bbh_queue_desc_mapping_clr(rdpa_port_type type, uint32_t index, uint8_t bbh_queue)
{
    US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *us_entry = RDD_US_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(get_runner_idx(us_tm_runner_image));
    uint8_t tm_index = port_mapping_tm_ds_index_get(type, index);
    DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_STRUCT *ds_entry;
    uint8_t core_index = port_mapping_tx_runner_core_get(type, index);
    uint8_t val;
    rdpa_traffic_dir dir;
    ds_entry = RDD_DS_TM_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_TABLE_PTR(core_index);
    dir = port_mapping_tm_index_get(type, index);

#if !defined(MULTIPLE_TM_ON_RNR_CORE)
    /* tm per core (index should be zero) */
    tm_index = 0;
#endif

    if (dir == rdpa_dir_us)
    {
        RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(0, &us_entry->entry, bbh_queue);
        return;
    }
    else
    {
        uint8_t i;

        for (i = 0; i < RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_NUMBER; i++)
        {
            RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_READ(val, &ds_entry->entry[tm_index], bbh_queue);
            if (val == i)
            {
                RDD_BBH_QUEUE_TO_BBH_QUEUE_DESC_MAPPING_ENTRY_INDEX_WRITE(0, &ds_entry->entry[tm_index], bbh_queue);
                ds_bbh_queue_mapping_vector[i] = 0;
                return;
            }
        }
    }
    BDMF_TRACE_ERR("[%s] Can't find Relative_BBH_Queue. tm_idx:%d; bbh_queue:%d; direction: %d\n", __FUNCTION__, tm_index, bbh_queue, dir);
    return;
}
#endif

#ifdef DBG_TASK_ENTRY_POINT
void rdd_dbg_power_measure_mode_set(int enable)
{
    RDD_BTRACE("rdd_dbg_power_measure_mode_set = %d\n", enable);

    RDD_SYSTEM_CONFIGURATION_ENTRY_DBG_POWER_MEASURE_MODE_WRITE_G(enable, RDD_SYSTEM_CONFIGURATION_ADDRESS_ARR, 0);
}
#endif

#if defined(XRDP_FLUSH_STALE_PACKETS)
static void _rdd_fw_flush_thresholds_set(uint32_t fw_flush_table_addr_array[], uint8_t pd_limit,
                                         uint8_t pi2_start_thr, uint8_t pi2_stop_thr)
{
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_PD_LIMIT_WRITE_G(pd_limit, fw_flush_table_addr_array, 0);
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_PI2_START_THRESHOLD_WRITE_G(pi2_start_thr, fw_flush_table_addr_array, 0);
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_PI2_STOP_THRESHOLD_WRITE_G(pi2_stop_thr, fw_flush_table_addr_array, 0);
}

static void _rdd_fw_flush_thresholds_get(uint32_t fw_flush_table_addr_array[], uint8_t *pd_limit,
                                         uint8_t *pi2_start_thr, uint8_t *pi2_stop_thr)
{
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_PD_LIMIT_READ_G(*pd_limit, fw_flush_table_addr_array, 0);
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_PI2_START_THRESHOLD_READ_G(*pi2_start_thr, fw_flush_table_addr_array, 0);
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_PI2_STOP_THRESHOLD_READ_G(*pi2_stop_thr, fw_flush_table_addr_array, 0);
}

static void rdd_fw_flush_thresholds_set_defaults(void)
{
    _rdd_fw_flush_thresholds_set(RDD_SQ_TM_FW_FLUSH_TABLE_ADDRESS_ARR, FW_FLUSH_PD_LIMIT,
                                 FW_FLUSH_PI2_START_THRESHOLD, FW_FLUSH_PI2_STOP_THRESHOLD);
#if defined(BCM_PON_XRDP) || defined(BCM6813)
    _rdd_fw_flush_thresholds_set(RDD_PON_TM_FW_FLUSH_TABLE_ADDRESS_ARR, FW_FLUSH_PD_LIMIT,
                                 FW_FLUSH_PI2_START_THRESHOLD, FW_FLUSH_PI2_STOP_THRESHOLD);
#endif
    _rdd_fw_flush_thresholds_set(RDD_ETH_TM_FW_FLUSH_TABLE_ADDRESS_ARR, FW_FLUSH_PD_LIMIT,
                                 FW_FLUSH_PI2_START_THRESHOLD, FW_FLUSH_PI2_STOP_THRESHOLD);
}

#define FW_FLUSH_PARAM_NUM 3

static int rdd_fw_flush_thresholds(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint8_t pd_limit, pi2_start, pi2_stop;

    if (n_parms == 0)
    {
        _rdd_fw_flush_thresholds_get(RDD_ETH_TM_FW_FLUSH_TABLE_ADDRESS_ARR, &pd_limit, &pi2_start, &pi2_stop);
        bdmf_session_print(session, "pd_limit %d pi2 start/stop %d/%d msec.\n", pd_limit, pi2_start, pi2_stop);
    }
    else if (n_parms == FW_FLUSH_PARAM_NUM)
    {
        pd_limit = parm[0].value.number;
        pi2_start = parm[1].value.number;
        pi2_stop = parm[2].value.number;

        if (pi2_start <= pi2_stop)
        {
            bdmf_session_print(session, "default start threshold must be higher than stop threshold\n");
            return BDMF_ERR_PARM;
        }

        _rdd_fw_flush_thresholds_set(RDD_SQ_TM_FW_FLUSH_TABLE_ADDRESS_ARR,  pd_limit, pi2_start, pi2_stop);
#if defined(BCM_PON_XRDP) || defined(BCM6813)
        _rdd_fw_flush_thresholds_set(RDD_PON_TM_FW_FLUSH_TABLE_ADDRESS_ARR, pd_limit, pi2_start, pi2_stop);
#endif
        _rdd_fw_flush_thresholds_set(RDD_ETH_TM_FW_FLUSH_TABLE_ADDRESS_ARR, pd_limit, pi2_start, pi2_stop);
    }
    else
    {
        bdmf_session_print(session, "must have %d parameters\n", FW_FLUSH_PARAM_NUM);
        return BDMF_ERR_PARM;
    }

    return BDMF_ERR_OK;
}

void rdd_fw_flush_shell_cmds_init(bdmfmon_handle_t rdd_dir)
{
    BDMFMON_MAKE_CMD(rdd_dir, "fwflush_thr", "FW Flush thresholds get/set", rdd_fw_flush_thresholds,
        BDMFMON_MAKE_PARM_RANGE_DEFVAL("pd_limit", "maximum number of PDs to flush consecutively (zero means no limit)",
                                       BDMFMON_PARM_UNUMBER, 0, 0, FW_FLUSH_MAX_PD_LIMIT, FW_FLUSH_PD_LIMIT),
        BDMFMON_MAKE_PARM_RANGE_DEFVAL("pi2_start_thr", "threshold to start flushing (units of 1.024 msec)",
                                       BDMFMON_PARM_UNUMBER, 0, 0, FW_FLUSH_PI2_MAX_THRESHOLD, FW_FLUSH_PI2_START_THRESHOLD),
        BDMFMON_MAKE_PARM_RANGE_DEFVAL("pi2_stop_thr", "threshold to stop flushing (units of 1.024 msec)",
                                       BDMFMON_PARM_UNUMBER, 0, 0, FW_FLUSH_PI2_MAX_THRESHOLD, FW_FLUSH_PI2_STOP_THRESHOLD));
}

void rdd_fw_flush_enable(bdmf_boolean enable)
{
    static int first_time = 1;

    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_ENABLED_WRITE_G(enable, RDD_ETH_TM_FW_FLUSH_TABLE_ADDRESS_ARR, 0);
#if defined(BCM_PON_XRDP) || defined(BCM6813)
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_ENABLED_WRITE_G(enable, RDD_PON_TM_FW_FLUSH_TABLE_ADDRESS_ARR, 0);
#endif
    RDD_FW_FLUSH_ENTRY_FLUSH_CFG_ENABLED_WRITE_G(enable, RDD_SQ_TM_FW_FLUSH_TABLE_ADDRESS_ARR, 0);

    if (first_time)
    {
        rdd_fw_flush_thresholds_set_defaults();
        first_time = 0;
    }
}
#endif /* XRDP_FLUSH_STALE_PACKETS */

