/*
* <:copyright-BRCM:2018:proprietary:standard
*
*    Copyright (c) 2018 Broadcom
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

#include "bdmf_dev.h"
#include "rdpa_udpspdtest.h"
#include "rdpa_tcpspdtest.h"
#include "rdpa_udpspdtest_ex.h"
#include "rdpa_spdtest_common_ex.h"
#include "rdd_spdsvc.h"
#include "rdd_ag_cpu_rx.h"
#include "rdd_ag_spdsvc_gen.h"
#include "rdd_ag_pktgen_tx.h"
#include "rdd_tcpspdtest.h"
#include "xrdp_autogens.h"
#include "rdpa_port_int.h"
#if CHIP_VER >= RDP_GEN_100
#include "hw_defs.h"
#endif

extern struct bdmf_object *udpspdtest_object;

int udpspdtest_pre_init_ex(struct bdmf_object *mo)
{
    udpspdtest_drv_priv_t *spdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;

#if (CHIP_VER >= RDP_GEN_100) && !defined(RDP_SIM)
    int tx_task;
    uint16_t bn;

    for (tx_task = 0; tx_task < PROJ_DEFS_NUMBER_OF_SPDTEST_TX_TASKS; tx_task++)
    {
        rc = drv_sbpm_alloc(&bn);
        rc = rc ? rc : rdd_ag_pktgen_tx_pktgen_sbpm_prealloc_set(tx_task, bn, 1);
    }

    if (rc)
        return rc;

#endif

    spdt_tx_sbpm_bn_reset(&spdtest->ref_pkt);
    return rc;
}

void udpspdtest_destroy_ex(struct bdmf_object *mo)
{
    udpspdtest_drv_priv_t *spdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);

    spdt_tx_ref_pkts_free(&spdtest->ref_pkt, SPDTEST_UDP_BASIC);
}

int udpspdtest_attr_cfg_write_ex(rdpa_udpspdtest_proto_t proto, bdmf_index index)
{
    switch (proto)
    {
    case rdpa_udpspdtest_proto_basic:
        RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(SPDTEST_UDP_BASIC, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);
        break;
    case rdpa_udpspdtest_proto_iperf3:
        RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(SPDTEST_UDP_IPERF3, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);
        break;
    default:
        BDMF_TRACE_ERR("Unknown UDP Protoco (%d), resetting", (int)proto);
        RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(SPDTEST_NONE, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);
        break;
    }

    return 0;
}

int is_stream_running(bdmf_index index)
{
    uint8_t is_on;

    if (index < 0 || index > UDPSPTD_MAX_NUM_OF_STREAMS)
        return 0;

    RDD_SPDTEST_GEN_CFG_IS_ON_READ_G(is_on, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);

    return is_on;
}

int udpspdtest_attr_rx_params_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    rdpa_udpspdtest_rx_params_t *rx_params = (rdpa_udpspdtest_rx_params_t *)val;
    udpspdtest_drv_priv_t *udpspdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    struct bdmf_object *flows_obj = NULL;
    rdpa_spdsvc_analyzer_t *analyzer_p = (rdpa_spdsvc_analyzer_t *)rx_params;
    int rc = 0;

    if (is_stream_running(index))
    {
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Cannot set/reset rx parameters for a running stream (idx = %d)\n",
            (int)index);
    }

    if (!rx_params || bdmf_ip_is_zero(&rx_params->local_ip_addr))
        return rc;

    rc = flow_object_get(&flows_obj);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to retrieve flows object, rc %d\n", rc);
        return rc;
    }

    /* Delete existing flows. Can be invoked in two siturations: either we got empty RX params struct, or we
     * got a new one, so we should clean up previously configured flows. For empty struct we allow either NULL or empty
     * local_ip_addr (as NULL pointer cannot be forwarded from the user-space auto-generated APIs) */
    spdt_analyzer_flows_delete(flows_obj, &udpspdtest->rx_params[index]);

    rdd_udpspdt_stream_rx_stat_table_reset((uint32_t)index);
    memset(&udpspdtest->accumulative_stat[index], 0, sizeof(rdpa_udpspdtest_stat_t));

    rc = spdt_analyzer_flows_add(flows_obj, index, analyzer_p, 0);
    if (rc)
    {
        BDMF_TRACE_ERR("Failed to create US flow for UDP Speed Test, rc %d\n", rc);
        goto exit;
    }

    memcpy(&udpspdtest->rx_params[index], rx_params, sizeof(rdpa_udpspdtest_rx_params_t));

exit:
    if (flows_obj)
        bdmf_put(flows_obj);

    return rc;
}

int udpspdtest_attr_rx_start_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    uint8_t stream_idx = *(uint8_t *)val;

    RDD_SPDTEST_GEN_CFG_NOT_VALID_LICENSE_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, stream_idx);
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(1, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, stream_idx);

    return 0;
}

int udpspdtest_attr_rx_stop_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    int rc;
    uint8_t stream_idx = *(uint8_t *)val;
    udpspdtest_drv_priv_t *udpspdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    struct bdmf_object *flows_obj;

    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, stream_idx);

    rc = flow_object_get(&flows_obj);
    if (!rc)
    {
        spdt_analyzer_flows_delete(flows_obj, &udpspdtest->rx_params[stream_idx]);
        bdmf_put(flows_obj);
    }
    return 0;
}

int udpspdtest_attr_engine_ref_pkt_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    /* TODO: */
    return 0;
}

static int __udpspdtest_engine_ref_pkt_set(udpspdtest_drv_priv_t *udpspdtest,
    rdpa_spdtest_ref_pkt_t *ref_pkt, bdmf_index index)
{
    int i, rc;
    uint16_t csum, payload_offset;

    /* XXX: Change pkt offset so UDP payload offset can be aligned to 8 */
    payload_offset = ref_pkt->udp.payload_offset + RDD_PACKET_HEADROOM_OFFSET;

#if CHIP_VER >= RDP_GEN_100
#define ALLIGN_BITS 1 /* supports 16bit alligned packet modification */
#else
#define ALLIGN_BITS 3 /* supports 32bit alligned packet modification */
#endif

    if (payload_offset & ALLIGN_BITS)
        BDMF_TRACE_RET(BDMF_ERR_INTERNAL, "Unsupported speedtest packet alligment\n");

    RDD_PKTGEN_TX_STREAM_ENTRY_ENTRY_PARMS_UDP_PAYLOAD_OFFSET_WRITE_G(
        ref_pkt->udp.payload_offset + RDD_PACKET_HEADROOM_OFFSET, RDD_PKTGEN_TX_STREAM_TABLE_ADDRESS_ARR, index);

    csum = htons(*(uint16_t *)((char *)ref_pkt->data + ref_pkt->udp.payload_offset - 2));
    RDD_PKTGEN_TX_STREAM_ENTRY_ENTRY_PARMS_UDP_CSUM_WRITE_G(csum, RDD_PKTGEN_TX_STREAM_TABLE_ADDRESS_ARR, index);

    /* Update reference packet header. XXX: Move to rdd_pktgen and rename */
    rdd_tcpspdtest_engine_ref_pkt_hdr_set(MIN(ref_pkt->size,
        RDD_SPDTEST_ENGINE_REF_PKT_HDR_HDR_NUMBER - RDD_PACKET_HEADROOM_OFFSET), RDD_PACKET_HEADROOM_OFFSET,
        ref_pkt->data, (uint8_t)index);

    /* In current design, for all stream we use the same packet pattern and the same packet pool */
    udpspdtest->ref_pkt_usecount++;
    if (udpspdtest->ref_pkt_usecount > 1)
        return 0; /* Already set */

    /* Initialize pktgen settings */
#if defined(BCM6837)
    spdt_tx_defs_init(SPDSVC_GEN_THREAD_NUMBER, QM_QUEUE_PKTGEN_REPROCESSING_UDP, SPDTEST_UDP_BASIC);
#else
    spdt_tx_defs_init(SPDSVC_GEN_THREAD_NUMBER, QM_QUEUE_PKTGEN_REPROCESSING, SPDTEST_UDP_BASIC);
#endif

    for (i = 0; i < PKTGEN_TX_NUM_OF_DATA_PKTS; i++)
    {
        rc = spdt_tx_ref_pkt_set(&udpspdtest->ref_pkt, i, ref_pkt, 0, SPDTEST_UDP_BASIC);
        if (rc)
        {
            if (i > 0)
                spdt_tx_ref_pkts_free(&udpspdtest->ref_pkt, SPDTEST_UDP_BASIC);
            BDMF_TRACE_RET(BDMF_ERR_INTERNAL,
                "Failed to allocate SBPMs for reference packet header, rc = %d, i = %d\n", rc, i);
        }
    }
    return 0;
}

int udpspdtest_attr_engine_ref_pkt_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    udpspdtest_drv_priv_t *udpspdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_spdtest_ref_pkt_t *ref_pkt = (rdpa_spdtest_ref_pkt_t *)val;

    if (is_stream_running(index))
    {
        BDMF_TRACE_RET(BDMF_ERR_ALREADY, "Cannot change running stream %d settings\n", (int)index);
    }

    return __udpspdtest_engine_ref_pkt_set(udpspdtest, ref_pkt, index);
}

int udpspdtest_attr_tx_params_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    udpspdtest_drv_priv_t *udpspdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);

    if (is_stream_running(index))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Cannot change running stream %d settings\n", (int)index);

    memcpy(&udpspdtest->tx_params[index], val, sizeof(rdpa_udpspdtest_tx_params_t));
    if (!udpspdtest->tx_params[index].mbs)
        udpspdtest->tx_params[index].mbs = RDPA_UDPSPDTEST_DEF_MBS; /* Enough spare to transmit single packet. */

    return 0;
}

int udpspdtest_tx_start(const rdpa_cpu_tx_info_t *info, int to_wan, bdmf_sysb sysb)
{
    udpspdtest_drv_priv_t *udpspdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(udpspdtest_object);
    rdpa_udpspdtest_tx_params_t *tx_params;
    rdd_udpspdt_stream_tx_stat_t tx_stat = {};
    uint32_t index;
    int spdt_type;
    uint16_t wan_flow;
    uint32_t kbps;

    spdt_type = spdt_so_mark_to_test_type(info->spdt_so_mark);
    if (spdt_type == SPDTEST_NONE)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Unsupported SO mark 0x%x\n", info->spdt_so_mark);

    index = info->spdt_so_mark & RDPA_SPDT_STREAM_ID_MASK;
    if (is_stream_running(index))
        BDMF_TRACE_RET(BDMF_ERR_PARM, "Stream %d is already running\n", (int)index);

#if !defined(BUFMNG_HW_QM_SUPPORT)
    if (udpspdtest->ref_pkt_usecount == 1) /* first stream, init fpm budget */
    {
        spdt_tx_fpm_ug_budget_set(to_wan);
    }
#endif
    wan_flow = spdt_tx_get_wan_flow();

    RDD_PKTGEN_TX_STREAM_ENTRY_ENTRY_PARMS_WAN_FLOW_WRITE_G(wan_flow, RDD_PKTGEN_TX_STREAM_TABLE_ADDRESS_ARR, index);

    /* Speed Test params */

    /* As first implementaion, with single stream support, we re-use the speed service generator. */
    tx_params = &udpspdtest->tx_params[index];

    if (sysb)
    {
        /*
        * Fix the bitrate to accommodate for the header overhead. This is a workaround and a full
        * fix may be performed in the future in speed service in the runner code [].
        */
        kbps = DIV_U64((uint64_t)tx_params->kbps * (uint64_t)udpspdtest->ref_pkt.pkt[0].size,
               udpspdtest->ref_pkt.pkt[0].size - (skb_transport_offset(sysb) + LAYER4_HEADER_UDP_HDR_LENGTH));
    }
    else
    {
        kbps = tx_params->kbps;
    }

    rdd_udpspdt_tx_params_set(kbps, tx_params->mbs, udpspdtest->ref_pkt.pkt[0].size,
        tx_params->total_packets_to_send, 0, 0, SPDSVC_TIMER_PERIOD_TICKS, index);

    RDD_SPDTEST_GEN_CFG_TEST_TYPE_WRITE_G(spdt_type, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);
    RDD_SPDTEST_GEN_CFG_IS_ENDLESS_TX_WRITE_G(tx_params->total_packets_to_send ? 0 : 1,
        RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);

    RDD_SPDTEST_GEN_CFG_IPERF3_64BIT_PKTID_WRITE_G(tx_params->iperf3_64bit_counters, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR,
        index);

    /* Reset TX statistics */
    memset(&udpspdtest->accumulative_stat[index], 0, sizeof(rdpa_udpspdtest_stat_t));
    rdd_ag_spdsvc_gen_udpspdt_stream_tx_stat_set((uint32_t)index, &tx_stat);

    WMB();

    RDD_SPDTEST_GEN_CFG_NOT_VALID_LICENSE_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(1, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, index);

    /* Kick speed service task */
    WMB();

    ag_drv_rnr_regs_cfg_cpu_wakeup_set(get_runner_idx(spdsvc_gen_runner_image), SPDSVC_GEN_THREAD_NUMBER + (index % PROJ_DEFS_NUMBER_OF_SPDTEST_TX_TASKS));
    return 0;
}

int udpspdtest_attr_tx_start_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    rdpa_cpu_tx_info_t info = {};
    uint32_t spdt_so_mark = *(uint32_t *)val;

    info.spdt_so_mark = spdt_so_mark;
    return udpspdtest_tx_start(&info, 0, NULL);
}

int udpspdtest_attr_tx_stop_write_ex(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    udpspdtest_drv_priv_t *udpspdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    uint8_t stream_idx = *(uint8_t *)val;

    if (!is_stream_running(stream_idx))
    {
        return 0; /* Double-stop on same stream, ignore */
    }

#ifndef RDP_UFC
    RDD_SPDTEST_GEN_CFG_IS_ENDLESS_TX_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, stream_idx);
#endif
    RDD_SPDTEST_GEN_CFG_IS_ON_WRITE_G(0, RDD_SPDTEST_GEN_PARAM_ADDRESS_ARR, stream_idx);

    WMB();

    udpspdtest->ref_pkt_usecount--;
    if (udpspdtest->ref_pkt_usecount)
        return 0; /* Not the last stream, don't release */

    /* All streams stopped, release the reference packet */
    spdt_tx_ref_pkts_free(&udpspdtest->ref_pkt, SPDTEST_UDP_BASIC);

    return 0;
}

static uint32_t time_usec_calc(uint32_t ts_first, uint32_t ts_last_0, uint32_t ts_last_1)
{
    uint64_t ts_last;
    uint32_t time_usec;

    ts_last = ts_last_1;
    ts_last <<= 32;
    ts_last += ts_last_0;

    time_usec = (uint32_t)((ts_last - ts_first) / TIMER_TICKS_PER_USEC);
    return time_usec;
}

static void udp_basic_rx_flow_stat_get(bdmf_index index, rdpa_udpspdtest_stat_t *stat)
{
    UDPSPDT_STREAM_RX_STAT_STRUCT rx_stat = {};

    rdd_udpspdt_stream_rx_stat_table_get((uint32_t)index, &rx_stat);

    stat->basic.rx_time_usec = time_usec_calc(rx_stat.ts_first, rx_stat.ts_last_0, rx_stat.ts_last_1);

    stat->basic.rx_bytes = (uint64_t)(rx_stat.rx_bytes_1) << 32 | rx_stat.rx_bytes_0;
    stat->basic.rx_packets = (uint64_t)(rx_stat.rx_packets_1) << 32 | rx_stat.rx_packets_0;
    stat->iperf3_ext.out_of_order_pkts = (uint64_t)(rx_stat.iperf3_rx_out_of_order_1) << 32 |
        rx_stat.iperf3_rx_out_of_order_0;
    stat->iperf3_ext.error_cnt_pkts = (uint64_t)(rx_stat.iperf3_rx_packet_lost_1) << 32 |
        rx_stat.iperf3_rx_packet_lost_0;
}

static void udp_tx_flow_stat_get(bdmf_index index, rdpa_udpspdtest_stat_t *stat)
{
    rdd_udpspdt_stream_tx_stat_t tx_stat;

    rdd_ag_spdsvc_gen_udpspdt_stream_tx_stat_get((uint32_t)index, &tx_stat);

    /* XXX: Add support for throughput bytes count */

    stat->basic.tx_packets = tx_stat.tx_packets_1;
    stat->basic.tx_packets <<= 32;
    stat->basic.tx_packets |= tx_stat.tx_packets_0;
    stat->basic.tx_discards = tx_stat.tx_no_sbpm;

    stat->basic.tx_time_usec = time_usec_calc(tx_stat.first_ts, tx_stat.last_ts_0, tx_stat.last_ts_1);

    /* Iperf3 TX extention */
    stat->iperf3_ext.tx_time_sec = tx_stat.iperf3_ts_sec;
    stat->iperf3_ext.tx_time_usec = tx_stat.iperf3_ts_usec;
}

#ifdef __KERNEL__
#define DUMP_FMT "%llu"
#else
#define DUMP_FMT "%lu"
#endif

static void basic_flow_stat_dump(rdpa_udpspdtest_stat_t *stat, char *title, uint32_t index)
{
    if (bdmf_global_trace_level < bdmf_trace_level_debug)
        return;

    bdmf_trace("%s RX Stats[%d]:\n", title, index);
    bdmf_trace("\tRX Packets: " DUMP_FMT "\n", stat->basic.rx_packets);
    bdmf_trace("\tRX Bytes: " DUMP_FMT "\n", stat->basic.rx_bytes);
    bdmf_trace("\tRX time (usec) %u\n\n", stat->basic.rx_time_usec);

    bdmf_trace("%s TX Stats[%d]:\n", title, index);
    bdmf_trace("\tTX Packets: " DUMP_FMT "\n", stat->basic.tx_packets);
    bdmf_trace("\tTX Discards: " DUMP_FMT "\n", (uint64_t)stat->basic.tx_discards);
    bdmf_trace("=======================================\n");
}

int udpspdtest_attr_flow_stat_read_ex(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index, void *val,
    uint32_t size)
{
    udpspdtest_drv_priv_t *udpspdtest = (udpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_udpspdtest_stat_t *stat = (rdpa_udpspdtest_stat_t *)val;
    rdpa_udpspdtest_stat_t new_stat = {}, *prev_stat;

    memset(stat, 0, sizeof(rdpa_udpspdtest_stat_t));

    stat->basic.running = is_stream_running(index);

    prev_stat = &udpspdtest->accumulative_stat[index];
    basic_flow_stat_dump(prev_stat, "Previous", (uint32_t)index);

    udp_basic_rx_flow_stat_get(index, &new_stat);
    udp_tx_flow_stat_get(index, &new_stat);
    basic_flow_stat_dump(&new_stat, "Last accumulative", (uint32_t)index);

    /* RX: Calc delta statistics */
    stat->basic.rx_time_usec = new_stat.basic.rx_time_usec - prev_stat->basic.rx_time_usec;
    stat->basic.rx_bytes = new_stat.basic.rx_bytes - prev_stat->basic.rx_bytes;
    stat->basic.rx_packets = new_stat.basic.rx_packets - prev_stat->basic.rx_packets;
    basic_flow_stat_dump(stat, "Clear on read (relative)", (uint32_t)index);

    /* TX: Calc delta statistics */
    stat->basic.tx_packets = new_stat.basic.tx_packets - prev_stat->basic.tx_packets;
    stat->basic.tx_discards = new_stat.basic.tx_discards - prev_stat->basic.tx_discards;
    stat->basic.tx_time_usec = new_stat.basic.tx_time_usec - prev_stat->basic.tx_time_usec;

    /* Iperf3 extention */
    stat->iperf3_ext.tx_time_sec = new_stat.iperf3_ext.tx_time_sec;
    stat->iperf3_ext.tx_time_usec = new_stat.iperf3_ext.tx_time_usec;
    /* Iperf3 extention RX: Calc delta statistics */
    stat->iperf3_ext.error_cnt_pkts = new_stat.iperf3_ext.error_cnt_pkts - prev_stat->iperf3_ext.error_cnt_pkts;
    stat->iperf3_ext.out_of_order_pkts = new_stat.iperf3_ext.out_of_order_pkts - prev_stat->iperf3_ext.out_of_order_pkts;

    /* Update new accumulative stat for the next iteration */
    memcpy(&(udpspdtest->accumulative_stat[index]), &new_stat, sizeof(rdpa_udpspdtest_stat_t));

    return 0;
}

