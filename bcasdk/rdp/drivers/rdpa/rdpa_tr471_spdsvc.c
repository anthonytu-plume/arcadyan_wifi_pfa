/*
* <:copyright-BRCM:2014-2022:proprietary:standard
*
*    Copyright (c) 2014-2022 Broadcom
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

/*
 * rdpa_spdsvc.c
 *
 *  Created on: May 7, 2014
 *      Author: mdemaria
 */


#include <bdmf_dev.h>
#include <rdpa_api.h>
#include "rdpa_int.h"
#include <rdd.h>
#include "rdpa_spdtest_common_ex.h"
#include "rdpa_tr471_spdsvc.h"
#include "rdd_tcpspdtest.h"
#include "xrdp_autogens.h"
#include "rdd_spdsvc.h"
#include "rdd_cpu_rx.h"
#include "rdpa_cpu_ex.h"

extern int (*f_tr471_spdsvc_tx_complete_check)(void);


bdmf_type_handle rdpa_tr471_spdsvc_drv(void);

/* TR-471 spdsvc object private data */
typedef struct {
    uint32_t index;
    rdpa_tr471_spdsvc_tx_start_t tx_start_params;
    spdt_ref_pkt_container_t container;
    bdmf_boolean tx_test_in_progress_flag;
    rdpa_tr471_spdsvc_rx_pkt_id_t rx_pkt_id;
    uint8_t intr_idx;
} tr471_spdsvc_drv_priv_t;

static struct bdmf_object *tr471_spdsvc_object[TR471_MAX_NUM_OF_HW_STREAMS] = {};


/*
 * TR-471 spdsvc attribute access
 */
static bdmf_error_t ref_pkt_set(rdpa_tr471_spdsvc_tx_start_t *tx_start_params, spdt_ref_pkt_container_t *container,
    rdpa_spdtest_ref_pkt_t *ref_pkt)
{
    bdmf_error_t rc;
    uint16_t csum;
    uint16_t bn_ptr;
    uint8_t stream_idx = tx_start_params->hw_stream_idx;

     if (stream_idx >= TR471_MAX_NUM_OF_HW_STREAMS)
     {
         BDMF_TRACE_RET(BDMF_ERR_RANGE, "Invalid hw_stream_idx %d (max %d)\n", stream_idx, TR471_MAX_NUM_OF_HW_STREAMS);
     }

    /* XXX: Change pkt offset so UDP payload offset can be aligned to 8 */
    RDD_PKTGEN_TX_STREAM_ENTRY_ENTRY_PARMS_UDP_PAYLOAD_OFFSET_WRITE_G(
        ref_pkt->udp.payload_offset + RDD_PACKET_HEADROOM_OFFSET, RDD_PKTGEN_TX_STREAM_TABLE_ADDRESS_ARR, stream_idx);

    csum = htons(*(uint16_t *)((char *)ref_pkt->data + ref_pkt->udp.payload_offset - 2));
    RDD_PKTGEN_TX_STREAM_ENTRY_ENTRY_PARMS_UDP_CSUM_WRITE_G(csum, RDD_PKTGEN_TX_STREAM_TABLE_ADDRESS_ARR, stream_idx);

    /* Update reference packet header. XXX: Move to rdd_pktgen and rename */
    rdd_tcpspdtest_engine_ref_pkt_hdr_set(MIN(ref_pkt->size,
        RDD_SPDTEST_ENGINE_REF_PKT_HDR_HDR_NUMBER - RDD_PACKET_HEADROOM_OFFSET), RDD_PACKET_HEADROOM_OFFSET,
        ref_pkt->data, stream_idx);


    rdd_ag_pktgen_tx_pktgen_curr_sbpm_hdr_ptr_get(stream_idx, &bn_ptr);

    /* Initialize pktgen settings */
#if defined(BCM6837)
    spdt_tx_defs_init(SPDSVC_GEN_THREAD_NUMBER, QM_QUEUE_PKTGEN_REPROCESSING_UDP, SPDTEST_TR471_SPDSVC);
#else
    spdt_tx_defs_init(SPDSVC_GEN_THREAD_NUMBER, QM_QUEUE_PKTGEN_REPROCESSING, SPDTEST_TR471_SPDSVC);    
#endif

    if ((tx_start_params->is_first_burst) || (container->pkt[stream_idx].size < ref_pkt->size))
    {
        rc = spdt_tx_ref_pkt_set(container, stream_idx, ref_pkt, 1, SPDTEST_TR471_SPDSVC);

        if (rc)
        {
            spdt_tx_stream_ref_pkts_free(container, stream_idx);
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL,
                "Failed to allocate SBPMs for reference packet header, rc = %d, stream_idx = %d\n", rc, stream_idx);
        }
    }
    else
    {
        rdd_ag_pktgen_tx_pktgen_curr_sbpm_hdr_ptr_set(stream_idx, bn_ptr);
    }

    return 0;
}

static bdmf_error_t ref_pkt_create(rdpa_tr471_spdsvc_tx_start_t *tx_start_params, spdt_ref_pkt_container_t *container)
{
    rdpa_spdtest_ref_pkt_t reference_packet;
    uint32_t sub_len = tx_start_params->payload_length ?
        tx_start_params->payload_length : tx_start_params->addon_length;

    if (!tx_start_params->packet_ptr ||
        sub_len > tx_start_params->packet_length ||
        (tx_start_params->packet_length - sub_len) < 2)
    {
        BDMF_TRACE_RET(BDMF_ERR_RANGE,
            "Invalid tx_start packet params (ptr=%p, len=%u, payload_len=%u, addon_len=%u)\n",
            tx_start_params->packet_ptr, tx_start_params->packet_length,
            tx_start_params->payload_length, tx_start_params->addon_length);
    }

    reference_packet.size = tx_start_params->packet_length;
    reference_packet.data = tx_start_params->packet_ptr;
    if (tx_start_params->payload_length)
    {
        reference_packet.udp.payload_offset = tx_start_params->packet_length - tx_start_params->payload_length;
    }
    else
    {
        reference_packet.udp.payload_offset = tx_start_params->packet_length - tx_start_params->addon_length;
    }

    return ref_pkt_set(tx_start_params, container, &reference_packet);
}

static int get_spdsvc_gen_core(void)
{
    return get_runner_idx(spdsvc_gen_runner_image);
}

static bdmf_error_t start_test(rdpa_tr471_spdsvc_tx_start_t *tx_start_params, spdt_ref_pkt_container_t *container)
{
    rdpa_udpspdtest_tx_params_t tx_params;
    uint32_t index = tx_start_params->hw_stream_idx;
    int spdt_type = SPDTEST_TR471_SPDSVC;
    uint16_t wan_flow;
    uint16_t last_packet_size;
    uint16_t last_packet_start_idx;
    SPDTEST_GEN_CFG_STRUCT *gencfg;
    int i;

    wan_flow = spdt_tx_get_wan_flow();
    RDD_PKTGEN_TX_STREAM_ENTRY_ENTRY_PARMS_WAN_FLOW_WRITE_G(wan_flow, RDD_PKTGEN_TX_STREAM_TABLE_ADDRESS_ARR, index);

    /* Speed Test params */
    tx_params.kbps = 20000000;
    tx_params.mbs = 1000;
    tx_params.total_packets_to_send = tx_start_params->total_burst_size;

    if (tx_start_params->payload_length && tx_start_params->addon_length)
        last_packet_size = tx_start_params->packet_length - tx_start_params->payload_length + tx_start_params->addon_length;
    else
        last_packet_size = tx_start_params->packet_length;

    last_packet_start_idx = tx_params.total_packets_to_send - tx_start_params->full_length_burst_size;

    rdd_udpspdt_tx_params_set(tx_params.kbps, tx_params.mbs, tx_start_params->packet_length,
        tx_params.total_packets_to_send, last_packet_start_idx, last_packet_size, TR471_TIMER_PERIOD_TICKS, index);

    for (i = 0; i < TR471_MAX_NUM_OF_HW_STREAMS; i++)
    {
        /* set same type for all streams to overcome assumption of stream0 always first */
        RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(spdt_type, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, i);
    }

    RDD_SPDTEST_GEN_CFG_IS_ENDLESS_TX_WRITE_G(tx_params.total_packets_to_send ? 0 : 1,
        RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);

    WMB();

    RDD_SPDTEST_GEN_CFG_NOT_VALID_LICENSE_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);

    gencfg = &(RDD_SPDTEST_GEN_PARAM_PTR(get_spdsvc_gen_core()))->entry[index];
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE(1, gencfg);

    /* Kick speed service task */
    WMB();

    /* index % PROJ_DEFS_NUMBER_OF_SPDTEST_TX_TASKS spreads streams across the generator's parallel
     * TX tasks (dual-task on RDP_GEN_100/CRDP); degenerates to task 0 where only one TX task exists */
    ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(spdsvc_gen_runner_image),
        SPDSVC_GEN_THREAD_NUMBER + (index % PROJ_DEFS_NUMBER_OF_SPDTEST_TX_TASKS));

    return 0;
}

static bdmf_error_t tr471_spdsvc_tx_start(rdpa_tr471_spdsvc_tx_start_t *tx_start_params, spdt_ref_pkt_container_t *container)
{
    bdmf_error_t rc;

    rc = ref_pkt_create(tx_start_params, container);
    if (rc)
        return rc;

    return start_test(tx_start_params, container);
}

/* "tx_start" attribute "read" callback */
static int tr471_spdsvc_attr_tx_start_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);

    rdpa_tr471_spdsvc_tx_start_t *tx_start_params_p = (rdpa_tr471_spdsvc_tx_start_t *)val;

    *tx_start_params_p = tr471_spdsvc_data_p->tx_start_params;

    return 0;
}

static bdmf_boolean tr471_spdsvc_is_tx_test_in_progress(uint8_t index)
{
    SPDTEST_GEN_CFG_STRUCT *gencfg = &(RDD_SPDTEST_GEN_PARAM_PTR(get_spdsvc_gen_core()))->entry[index];
    uint8_t is_on;

    RDD_SPDTEST_GEN_CFG_IS_ON_READ(is_on, gencfg);

    return (bdmf_boolean) is_on;
}

static bdmf_error_t tr471_spdsvc_license_check(uint8_t index)
{
    SPDTEST_GEN_CFG_STRUCT *gencfg = &(RDD_SPDTEST_GEN_PARAM_PTR(get_spdsvc_gen_core()))->entry[index];
    uint8_t not_valid_license;

    RDD_SPDTEST_GEN_CFG_NOT_VALID_LICENSE_READ(not_valid_license, gencfg);

    if (not_valid_license)
    {
        BDMF_TRACE_ERR("TR-471 license check failed\n");
        return BDMF_ERR_NOT_SUPPORTED;
    }

    return BDMF_ERR_OK;
}

/* Check completed Tx streams from ISR context. Returns bitmask of completed stream indices. */
int tr471_spdsvc_tx_complete_check(void)
{
    int i, completed = 0;
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_obj_p;

    for (i = 0; i < TR471_MAX_NUM_OF_HW_STREAMS; i++)
    {
        if (tr471_spdsvc_object[i])
        {
            tr471_spdsvc_obj_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(tr471_spdsvc_object[i]);
            if (tr471_spdsvc_obj_p->tx_test_in_progress_flag == 1)
            {
                tr471_spdsvc_obj_p->tx_test_in_progress_flag = 0;
                completed |= (1 << i);
            }
        }
    }
    return completed;
}

/* Programs this stream's interrupt ID into its RDD entry */
static int tr471_tx_complete_callback_init(uint8_t index)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(tr471_spdsvc_object[index]);

    RDD_SPDTEST_GEN_CFG_INTERRUPT_ID_WRITE_G(tr471_spdsvc_data_p->intr_idx, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);
    return BDMF_ERR_OK;
}

/* "tx_start" attribute "write" callback */
static int tr471_spdsvc_attr_tx_start_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    bdmf_error_t rc;
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tr471_spdsvc_tx_start_t *tx_start_params_p = (rdpa_tr471_spdsvc_tx_start_t *)val;

    rc = tr471_spdsvc_license_check(tr471_spdsvc_data_p->index);
    if (rc)
        return rc;

    if (tr471_spdsvc_data_p->tx_test_in_progress_flag == 1)
    {
        BDMF_TRACE_ERR("TR-471 Tx test is already running: index: %d\n", tr471_spdsvc_data_p->index);
        return BDMF_ERR_PARM;
    }

    /* prevent possible task wakeup during setup */
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, tx_start_params_p->hw_stream_idx);

    tr471_spdsvc_data_p->tx_start_params = *tx_start_params_p;
    /* Set the in-progress flag before kicking off the runner generator to avoid race condition
     * It is possible that before we come back to set the flag, runner already finished generation
     * and ISR set the flag = 0 and then this get to run to set flag = 1 */
    tr471_spdsvc_data_p->tx_test_in_progress_flag = 1;

    rc = tr471_spdsvc_tx_start(&tr471_spdsvc_data_p->tx_start_params, &tr471_spdsvc_data_p->container);
    if (rc)
        tr471_spdsvc_data_p->tx_test_in_progress_flag = 0;

    return rc;
}

/* "is_tx_test_in_progress" attribute "read" callback */
static int tr471_spdsvc_attr_is_tx_test_in_progress_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean *is_tx_test_in_progress = (bdmf_boolean *)val;

    *is_tx_test_in_progress = tr471_spdsvc_is_tx_test_in_progress(tr471_spdsvc_data_p->index);

    if (tr471_spdsvc_data_p->tx_test_in_progress_flag != *is_tx_test_in_progress)
    {
        BDMF_TRACE_INFO("TR-471 Tx test in progress flags in FW do not match with driver\n");
    }

    return 0;
}

/* "is_tx_test_in_progress" attribute "write" callback */
static int tr471_spdsvc_attr_is_tx_test_in_progress_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);
    bdmf_boolean *is_tx_test_in_progress = (bdmf_boolean *)val;

    *is_tx_test_in_progress = tr471_spdsvc_is_tx_test_in_progress(tr471_spdsvc_data_p->index);

    if (tr471_spdsvc_data_p->tx_test_in_progress_flag != *is_tx_test_in_progress)
    {
        tr471_spdsvc_data_p->tx_test_in_progress_flag = *is_tx_test_in_progress;
        BDMF_TRACE_INFO("TX test in progress flags are now aligned to FW version\n");
    }
    return 0;
}

/* "tx_done" attribute "write" callback */
static int tr471_spdsvc_attr_tx_done_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);

    if (tr471_spdsvc_data_p->tx_test_in_progress_flag == 1)
    {
        BDMF_TRACE_ERR("TR-471 Tx test is still running\n");
        return BDMF_ERR_PARM;
    }

    spdt_tx_stream_ref_pkts_free(&tr471_spdsvc_data_p->container, tr471_spdsvc_data_p->index);

    return 0;
}

/* "rx_pkt_id" attribute "write" callback */
static int tr471_spdsvc_attr_rx_pkt_id_write(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    const void *val, uint32_t size)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tr471_spdsvc_rx_pkt_id_t *rx_pkt_id_p = (rdpa_tr471_spdsvc_rx_pkt_id_t *)val;
    uint32_t dst_ipaddr, src_ipaddr;

    tr471_spdsvc_data_p->rx_pkt_id = *rx_pkt_id_p;

    if (rx_pkt_id_p->dst_ipaddr.family == bdmf_ip_family_ipv4)
        dst_ipaddr = rx_pkt_id_p->dst_ipaddr.addr.ipv4;
    else
        rdd_crc_ipv6_addr_calc(&rx_pkt_id_p->dst_ipaddr, &dst_ipaddr);

    if (rx_pkt_id_p->src_ipaddr.family == bdmf_ip_family_ipv4)
        src_ipaddr = rx_pkt_id_p->src_ipaddr.addr.ipv4;
    else
        rdd_crc_ipv6_addr_calc(&rx_pkt_id_p->src_ipaddr, &src_ipaddr);

    RDD_TR471_SPDSVC_RX_PKT_ID_DST_IPADDR_WRITE_G(dst_ipaddr, RDD_TR471_SPDSVC_RX_PKT_ID_TABLE_ADDRESS_ARR, tr471_spdsvc_data_p->index);
    RDD_TR471_SPDSVC_RX_PKT_ID_SRC_IPADDR_WRITE_G(src_ipaddr, RDD_TR471_SPDSVC_RX_PKT_ID_TABLE_ADDRESS_ARR, tr471_spdsvc_data_p->index);
    RDD_TR471_SPDSVC_RX_PKT_ID_DST_PORT_WRITE_G(rx_pkt_id_p->dst_port, RDD_TR471_SPDSVC_RX_PKT_ID_TABLE_ADDRESS_ARR, tr471_spdsvc_data_p->index);
    RDD_TR471_SPDSVC_RX_PKT_ID_SRC_PORT_WRITE_G(rx_pkt_id_p->src_port, RDD_TR471_SPDSVC_RX_PKT_ID_TABLE_ADDRESS_ARR, tr471_spdsvc_data_p->index);

    return 0;
}

/* "rx_pkt_id" attribute "read" callback */
static int tr471_spdsvc_attr_rx_pkt_id_read(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index,
    void *val, uint32_t size)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tr471_spdsvc_rx_pkt_id_t *rx_pkt_id_p = (rdpa_tr471_spdsvc_rx_pkt_id_t *)val;

    *rx_pkt_id_p = tr471_spdsvc_data_p->rx_pkt_id;

    return 0;
}

/*  tr471_spdsvc_tx_start aggregate type */
struct bdmf_aggr_type tr471_spdsvc_tx_start_type = {
    .name = "tr471_spdsvc_tx_start", .struct_name = "rdpa_tr471_spdsvc_tx_start_t",
    .help = "TR-471 Speed Service transmit start",
    .size = sizeof(rdpa_tr471_spdsvc_tx_start_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "total_burst_size", .help = "number of packets to send",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tr471_spdsvc_tx_start_t, total_burst_size),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "full_length_burst_size", .help = "number of full length packets to send",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tr471_spdsvc_tx_start_t, full_length_burst_size),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "payload_length", .help = "UDP payload length w/o header",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tr471_spdsvc_tx_start_t, payload_length),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "addon_length", .help = "UDP payload length of runt packets w/o header",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tr471_spdsvc_tx_start_t, addon_length),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "packet_length", .help = "packet length",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tr471_spdsvc_tx_start_t, packet_length),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
    	{ .name = "packet_ptr", .help = "pointer to packet data starting at IP header",
          .type = bdmf_attr_pointer, .size = sizeof(void *),
          .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
          .offset = offsetof(rdpa_tr471_spdsvc_tx_start_t, packet_ptr),
    	},
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tr471_spdsvc_tx_start_type);

/*  tr471_spdsvc_rx_pkt_id aggregate type */
struct bdmf_aggr_type tr471_spdsvc_rx_pkt_id_type = {
    .name = "tr471_spdsvc_rx_pkt_id", .struct_name = "rdpa_tr471_spdsvc_rx_pkt_id_t",
    .help = "TR-471 Speed Service Rx Packet Identification Information",
    .size = sizeof(rdpa_tr471_spdsvc_rx_pkt_id_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "src_ipaddr", .help = "source IP address used in TR-471 Rx test",
          .type = bdmf_attr_ip_addr, .size = sizeof(bdmf_ip_t),
          .offset = offsetof(rdpa_tr471_spdsvc_rx_pkt_id_t, src_ipaddr),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "dst_ipaddr", .help = "destination IP address used in TR-471 Rx test",
          .type = bdmf_attr_ip_addr, .size = sizeof(bdmf_ip_t),
          .offset = offsetof(rdpa_tr471_spdsvc_rx_pkt_id_t, dst_ipaddr),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "src_port", .help = "source UDP port used in TR-471 Rx test",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tr471_spdsvc_rx_pkt_id_t, src_port),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "dst_port", .help = "destination UDP port used in TR-471 Rx test",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tr471_spdsvc_rx_pkt_id_t, dst_port),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tr471_spdsvc_rx_pkt_id_type);

/* Object attribute descriptors */
static struct bdmf_attr tr471_spdsvc_attrs[] = {
    { .name = "index", .help = "stream index",
        .type = bdmf_attr_number, .size = sizeof(uint32_t),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG | BDMF_ATTR_KEY,
        .offset = offsetof(tr471_spdsvc_drv_priv_t, index)
    },
    { .name = "tx_start", .help = "start Tx test", /* .array_size = 1, */
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tr471_spdsvc_tx_start",
      .flags = BDMF_ATTR_CONFIG | BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_NOLOCK,
      .write = tr471_spdsvc_attr_tx_start_write, .read = tr471_spdsvc_attr_tx_start_read
    },
    { .name = "is_tx_test_in_progress", .help = "check if Tx test in progress",
      .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
      .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
      .write = tr471_spdsvc_attr_is_tx_test_in_progress_write,
      .read = tr471_spdsvc_attr_is_tx_test_in_progress_read
    },
    { .name = "tx_done", .help = "Tx Test is done",
      .type = bdmf_attr_number, .size = sizeof(uint32_t),
      .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
      .write = tr471_spdsvc_attr_tx_done_write
    },
    { .name = "rx_pkt_id", .help = "Rx Packet Indentification Information",
      .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tr471_spdsvc_rx_pkt_id",
      .flags = BDMF_ATTR_CONFIG | BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_NOLOCK,
      .write = tr471_spdsvc_attr_rx_pkt_id_write, .read = tr471_spdsvc_attr_rx_pkt_id_read
    },
    { .name = "tr471_intr_idx", .help = "runner interrupt index allocated for TR-471 TX complete ring",
      .type = bdmf_attr_number, .size = sizeof(uint8_t),
      .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE_INIT | BDMF_ATTR_CONFIG,
      .offset = offsetof(tr471_spdsvc_drv_priv_t, intr_idx)
    },
    BDMF_ATTR_LAST
};


static int tr471_spdsvc_post_init(struct bdmf_object *mo);
static void tr471_spdsvc_destroy(struct bdmf_object *mo);
static int tr471_spdsvc_drv_init(struct bdmf_type *drv);
static void tr471_spdsvc_drv_exit(struct bdmf_type *drv);
int rdpa_tr471_spdsvc_get(bdmf_number _index_, bdmf_object_handle *_obj_);

struct bdmf_type tr471_spdsvc_drv = {
    .name = "tr471_spdsvc",
    .parent = "system",
    .description = "Runner TR-471 Speed Service Manager",
    .drv_init = tr471_spdsvc_drv_init,
    .drv_exit = tr471_spdsvc_drv_exit,
    .post_init = tr471_spdsvc_post_init,
    .destroy = tr471_spdsvc_destroy,
    .extra_size = sizeof(tr471_spdsvc_drv_priv_t),
    .aattr = tr471_spdsvc_attrs,
    .max_objs = TR471_MAX_NUM_OF_HW_STREAMS,
    .flags = BDMF_DRV_FLAG_NOLOCK_ON_CREATE,
};
DECLARE_BDMF_TYPE(rdpa_tr471_spdsvc, tr471_spdsvc_drv);

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */
static int tr471_spdsvc_post_init(struct bdmf_object *mo)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);

    if (tr471_spdsvc_data_p->index >= TR471_MAX_NUM_OF_HW_STREAMS)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "index %d is out of range\n", (int)tr471_spdsvc_data_p->index);

    /* set object name */
    if (tr471_spdsvc_object[tr471_spdsvc_data_p->index])
    {
        BDMF_TRACE_RET(BDMF_ERR_ALREADY,
            "TR471 %d is already configured\n", (int)tr471_spdsvc_data_p->index);
    }

    /* save pointer to the tr471_spdsvc object */
    tr471_spdsvc_object[tr471_spdsvc_data_p->index] = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "tr471_spdsvc/index=%d", tr471_spdsvc_data_p->index);

    /* disable console trace */
    bdmf_trace_level_set(&tr471_spdsvc_drv, bdmf_trace_level_error);

    spdt_tx_stream_sbpm_bn_reset(&tr471_spdsvc_data_p->container, tr471_spdsvc_data_p->index);

    tr471_tx_complete_callback_init(tr471_spdsvc_data_p->index);

    return 0;
}

static void tr471_spdsvc_destroy(struct bdmf_object *mo)
{
    tr471_spdsvc_drv_priv_t *tr471_spdsvc_data_p = (tr471_spdsvc_drv_priv_t *)bdmf_obj_data(mo);

    tr471_spdsvc_object[tr471_spdsvc_data_p->index] = NULL;
}

/* Init/exit module. Cater for GPL layer */
static int tr471_spdsvc_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_tr471_spdsvc_drv = rdpa_tr471_spdsvc_drv;
    f_rdpa_tr471_spdsvc_get = rdpa_tr471_spdsvc_get;
    f_tr471_spdsvc_tx_complete_check = tr471_spdsvc_tx_complete_check;
#endif
    return 0;
}

static void tr471_spdsvc_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_tr471_spdsvc_drv = NULL;
    f_rdpa_tr471_spdsvc_get = NULL;
    f_tr471_spdsvc_tx_complete_check = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get TR-471 spdsvc object by key
 * \param[in] _index_    Object key
 * \param[out] TR-471 spdsvc object    Object handle
 * \return    0=OK or error <0
 */
int rdpa_tr471_spdsvc_get(bdmf_number _index_, bdmf_object_handle *_obj_)
{
    if ((unsigned long)_index_ >= TR471_MAX_NUM_OF_HW_STREAMS)
        return BDMF_ERR_RANGE;
    if (!tr471_spdsvc_object[_index_] || tr471_spdsvc_object[_index_]->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(tr471_spdsvc_object[_index_]);
    *_obj_ = tr471_spdsvc_object[_index_];
    return 0;
}

