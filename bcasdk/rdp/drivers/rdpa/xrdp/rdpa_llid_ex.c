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
* :>
*/

/*
 * rdpa_llid.c
 *
 * EPON LLID driver
 */

#ifdef EPON
#include <bdmf_dev.h>
#include "rdpa_api.h"
#include "rdpa_common.h"
#include "rdpa_int.h"
#include "rdpa_ingress_class_int.h"
#include "rdd.h"
#include "rdpa_llid_ex.h"
#include "rdd_runner_proj_defs.h"
#include "rdp_drv_bbh_rx.h"
#include "rdp_drv_bbh_tx.h"
#include "rdp_drv_proj_cntr.h"

/* LLID counters shadow — split by type to avoid generic void* offset arithmetic */
#if CHIP_VER < RDP_GEN_101 /* no ingress CNPL (no LLID) */
static uint32_t accumulative_rx_llid_rx_packets[RX_FLOW_COUNTERS_NUM] = {};
static uint64_t accumulative_rx_llid_rx_bytes[RX_FLOW_COUNTERS_NUM]   = {};
#endif
static uint32_t accumulative_rx_llid_rx_discard[RX_FLOW_COUNTERS_NUM] = {};
static uint32_t accumulative_tx_llid_tx_packets[TX_FLOW_COUNTERS_NUM] = {};
static uint64_t accumulative_tx_llid_tx_bytes[TX_FLOW_COUNTERS_NUM]   = {};

extern bdmf_object_handle llid_objects[RDPA_EPON_MAX_LLID];

#ifndef RDD_TM_PON_FLOW_ID
#define RDD_TM_PON_FLOW_ID(_llid)      (_llid)
#endif

static int rdpa_rdd_tx_flow_cfg(uint32_t wan_flow, uint32_t wan_port, bdmf_boolean crc_calc_en, bdmf_boolean enable)
{
    int rc = BDMF_ERR_OK;
#ifndef BBH_TX_HW_LLID_COUNTER
    uint32_t cntr_id;
#endif

    rdd_tx_flow_enable(wan_flow, rdpa_dir_us, enable);

    if (enable)
    {
#if (CHIP_VER < RDP_GEN_100)
        uint32_t data = 0;

        data = wan_port | (crc_calc_en << 16);
        rc = ag_drv_bbh_tx_wan_configurations_flow2port_set(BBH_TX_WAN_ID, data, wan_flow, 1);
#else
        rc = ag_drv_crdp_egr_bbh_tx_idx_to_gem_translate_table_entry_set(
            0,              /* bbh_tx_id: 0 for PON egress BBH TX */
            wan_flow / 8,       /* instance: 0-7 */
            wan_flow % 8,          /* gem_translate_table: entry 0-7 */
            wan_flow,       /* flow: Flow ID */
            0,       /* ? */
            1               /* valid: Enable entry */
        );
#endif
#ifndef BBH_TX_HW_LLID_COUNTER
        rdpa_cntr_id_alloc(CNTR_GROUP_TX_FLOW, &cntr_id);
        rdd_tm_flow_cntr_cfg(wan_flow, cntr_id);
#endif
    }
    else
    {
#ifndef BBH_TX_HW_LLID_COUNTER
        rdpa_cntr_id_dealloc(CNTR_GROUP_TX_FLOW, NONE_CNTR_SUB_GROUP_ID, wan_flow);
        rdd_tm_flow_cntr_cfg(wan_flow, TX_FLOW_CNTR_GROUP_INVLID_CNTR);
#endif
    }

    return rc;
}

/* Set llid channel */
int llid_set_channel_ex(llid_drv_priv_t *llid)
{
     int rc;

    /* assign free channel */
    rc = llid_set_l1_channel(llid);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "llid_set_l1_channel()--> %d\n", rc);
    
    rc = rdpa_rdd_tx_flow_cfg(LLID_CHANNEL_SW2HW(llid->channel), 0, 1, 1);

    return rc;
}

void llid_destroy_ex(llid_drv_priv_t *llid)
{
    if (llid->channel >= 0)
    {
        rdpa_rdd_tx_flow_cfg(LLID_CHANNEL_SW2HW(llid->channel), 0, 0, 0);
    }
}

int llid_attr_counters_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    llid_drv_priv_t *llid = (llid_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_gem_stat_t *stat = (rdpa_gem_stat_t *)val;
    int rc = 0;
    uint32_t cntr_id;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
#if (CHIP_VER >= RDP_GEN_62) && (CHIP_VER < RDP_GEN_100)
    uint32_t data0, data1;
#endif

    if ((unsigned)index >= llid_total_chan_num)
        return BDMF_ERR_NO_MORE;

    if (llid->channel < 0)
        return BDMF_ERR_NOENT;
        
    if (RDPA_EPON_CTRL_CH_INDEX == llid->index)
    {
        rc = rdd_rx_flow_cntr_id_get(llid->index, &cntr_id);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could get counter id for llid flow %ld. err: %d\n", llid->index, rc);
#if (CHIP_VER < RDP_GEN_62)
        rc = drv_cntr_counter_read(CNTR_GROUP_RX_FLOW, cntr_id, cntr_arr);
        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR flow counters for LLID flow %ld. err: %d\n", llid->index, rc);

        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets), &accumulative_rx_llid_rx_packets[cntr_id], (uint32_t)cntr_arr[0]);
        rdpa_common_update_cntr_results_uint64(&(stat->rx_bytes), &accumulative_rx_llid_rx_bytes[cntr_id], cntr_arr[1]);
        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets_discard), &accumulative_rx_llid_rx_discard[cntr_id], (uint32_t)cntr_arr[2]);
#else
        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets_discard), &accumulative_rx_llid_rx_discard[cntr_id], (uint32_t)cntr_arr[0]);

#if (CHIP_VER < RDP_GEN_100)
        ag_drv_bbh_rx_wan_flow_counters_gemctrrd_set(BBH_ID_PON, llid->index, 1);
        ag_drv_bbh_rx_wan_flow_counters_gemctrrd0_get(BBH_ID_PON, &data0);
        ag_drv_bbh_rx_wan_flow_counters_gemctrrd1_get(BBH_ID_PON, &data1);

        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets), &accumulative_rx_llid_rx_packets[cntr_id], data0 >> 4);
        rdpa_common_update_cntr_results_uint64(&(stat->rx_bytes), &accumulative_rx_llid_rx_bytes[cntr_id], ((((uint64_t)(data0 & 0xF)) << 32) + (uint64_t)data1));
#else
#if CHIP_VER < RDP_GEN_101 /* no ingress CNPL (no LLID) */
        /* gen 100 rx llid handling*/
        rc = drv_cnpl_counter_read(CNPL_ING, CNPL_ING_HW_BLOCK_ID_PON_GEM_COUNTER, cntr_arr, 0, llid->index, 1);

        if (rc)
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read rx CNTR flow counters for GEM flow %ld. err: %d\n", llid->index, rc);

        rdpa_common_update_cntr_results_uint32(&(stat->rx_packets), &accumulative_rx_llid_rx_packets[cntr_id], (uint32_t)cntr_arr[0]);
        rdpa_common_update_cntr_results_uint64(&(stat->rx_bytes), &accumulative_rx_llid_rx_bytes[cntr_id], cntr_arr[1]);
#endif
#endif /*(CHIP_VER < RDP_GEN_100)*/
#endif
    }
    else
    {
        /* RX counters should be counted on the control flow only, data flow counters should be reset */
        stat->rx_packets = 0;
        stat->rx_bytes = 0;
        stat->rx_packets_discard = 0;
    }

#ifndef BBH_TX_HW_LLID_COUNTER
    cntr_id = rdd_tm_flow_cntr_id_get(LLID_CHANNEL_SW2HW(llid->channel));

    rc = drv_cntr_counter_read(CNTR_GROUP_TX_FLOW, cntr_id, cntr_arr);
    if (rc)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Could not read CNTR flow counters for LLID flow %ld. err: %d\n", llid->index, rc);

    rdpa_common_update_cntr_results_uint32(&(stat->tx_packets), &accumulative_tx_llid_tx_packets[cntr_id], (uint32_t)cntr_arr[0]);
    rdpa_common_update_cntr_results_uint64(&(stat->tx_bytes), &accumulative_tx_llid_tx_bytes[cntr_id], cntr_arr[1]);
#else
    ag_drv_bbh_tx_wan_configurations_gemctrrd_set(BBH_TX_WAN_ID, RDD_TM_PON_FLOW_ID(llid->index), 1);
    ag_drv_bbh_tx_wan_configurations_gemctrrd0_get(BBH_TX_WAN_ID, &data0);
    ag_drv_bbh_tx_wan_configurations_gemctrrd1_get(BBH_TX_WAN_ID, &data1);

    rdpa_common_update_cntr_results_uint32(&(stat->tx_packets), &accumulative_tx_llid_tx_packets[llid->index], data0 >> 4);
    rdpa_common_update_cntr_results_uint64(&(stat->tx_bytes), &accumulative_tx_llid_tx_bytes[llid->index], (((uint64_t)(data0 & 0xF)) << 32) + (uint64_t)data1);
#endif

    stat->tx_packets_discard = 0;

    return rc;
}

#endif /* EPON */

