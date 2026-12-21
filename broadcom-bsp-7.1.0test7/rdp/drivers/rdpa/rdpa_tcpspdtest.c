/*
* <:copyright-BRCM:2014-2015:proprietary:standard
*
*    Copyright (c) 2014-2015 Broadcom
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
 * rdpa_tcpspdtest.c
 *
 *  Created on: December 19, 2017
 *      Author: ilanb
 */


#include <bdmf_dev.h>
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
#include <linux/cache.h>
#include <linux/slab.h>
#endif
#include "rdpa_api.h"
#include "rdpa_egress_tm_inline.h"
#include "rdpa_cpu_ex.h"
#include "rdpa_tcpspdtest.h"
#include "rdpa_tcpspdtest_ex.h"
#include "rdd_tcpspdtest.h"
#include "rdpa_spdtest_common_ex.h"
#include "rdp_mm.h"
#include "rdd_defs.h"

#define RDD_TCPSPDTEST_STREAM_TABLE_SIZE_REDEFINE    RDD_TCPSPDTEST_STREAM_TABLE_SIZE
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)

/*
 * Cache-line layout for tcpspdtest rings.
 *
 * The 8-byte management header (write_offset | read_offset) lives at the very
 * end of cache line 0 (offset L1_CACHE_BYTES - 8 inside the kmalloc'd buffer)
 * so that the data array (metadata entries) starts on the next cache line.
 * That isolates the driver's cache-line flush of the header from the metadata
 * entries: the flush only writes back the header line, never clobbering
 * metadata that the firmware may have updated since cache load.
 *
 * Layout inside the kmalloc'd buffer:
 *
 *   +---- cache line 0 -----------+---- cache line 1 ------+--------------+
 *   | pad (L1_CACHE_BYTES - 8) | 8B hdr | metadata entries ... data ...   |
 *   +-----------------------------+------------------------+--------------+
 *   ^                             ^
 *   real_alloc                    mem_ptr (= real_alloc + RDPA_TCPSPDTEST_RING_HDR_PAD)
 *                                 ^-- this is the address handed to FW
 */
#define RDPA_TCPSPDTEST_RING_HDR_PAD    (L1_CACHE_BYTES - sizeof(uint64_t))

static inline void *rdpa_tcpspdtest_ring_alloc(uint32_t size)
{
    void *real_alloc = kmalloc(size + RDPA_TCPSPDTEST_RING_HDR_PAD, GFP_KERNEL);

    if (!real_alloc)
        return NULL;

    memset(real_alloc, 0, size + RDPA_TCPSPDTEST_RING_HDR_PAD);
    return (void *)((uintptr_t)real_alloc + RDPA_TCPSPDTEST_RING_HDR_PAD);
}

static inline void rdpa_tcpspdtest_ring_free(void *mem_ptr)
{
    if (mem_ptr)
        kfree((void *)((uintptr_t)mem_ptr - RDPA_TCPSPDTEST_RING_HDR_PAD));
}
#endif
static struct bdmf_object *tcpspdtest_object;
DEFINE_BDMF_FASTLOCK(ref_pkt_lock); /* Lock between kthreads */

/** find tcpspdtest object */
static int tcpspdtest_get(struct bdmf_type *drv, struct bdmf_object *owner, const char *discr, struct bdmf_object **pmo)
{
    if (!tcpspdtest_object)
    {
        return BDMF_ERR_NOENT;
    }

    *pmo = tcpspdtest_object;

    return 0;
}

/*
 * tcpspdtest attribute access
 */

/* "engine global info" attribute "write" callback */
static int tcpspdtest_attr_engine_global_info_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    /* tcpspdtest_drv_priv_t *tcpspdtest_data_p = (tcpspdtest_drv_priv_t *)bdmf_obj_data(tcpspdtest_object); */
    rdpa_tcpspdtest_engine_global_info_t *global_info = (rdpa_tcpspdtest_engine_global_info_t *)val;
    TCPSPDTEST_ENGINE_GLOBAL_INFO_STRUCT rdd_global_info;
    int rc;

    /* tcpspdtest_data_p->engine_global_info = *global_info; */

    switch (global_info->field)
    {
        case RDPA_TCPSPDTEST_FIELD_GLOBAL_INFO_FW_WAKEUP_VECTOR:
            return rdd_tcpspdtest_engine_global_info_set_dn_pkt_drop_fw_wakeup_vector(global_info->fw_wakeup_stream_idx);

        case RDPA_TCPSPDTEST_FIELD_GLOBAL_INFO_ALL:
            break;
    }

    /* don't set .num_streams, .stream_vector global variables. it's managed by rdd and fw.
    rdd_global_info.num_streams = global_info->num_streams;
    rdd_global_info.stream_vector = global_info->stream_vector; */

    rdd_global_info.up_bucket_tokens = global_info->up_bucket_tokens;
    rdd_global_info.up_bucket_full_tokens = global_info->up_bucket_full_tokens;
    rdd_global_info.up_bucket_tokens_fill_rate = global_info->up_bucket_tokens_fill_rate;
    rdd_global_info.up_tx_stream_cnt = 0;
    rdd_global_info.up_next_stream_id = 0;
    /* rdd_global_info.up_is_timer_active = 0; - write by fw rd by rdd */

    rc = rdd_tcpspdtest_engine_global_info_set(&rdd_global_info);

    return rc;
}

/* "engine global info" attribute "read" callback */
static int tcpspdtest_attr_engine_global_info_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tcpspdtest_engine_global_info_t *global_info = (rdpa_tcpspdtest_engine_global_info_t *)val;
    TCPSPDTEST_ENGINE_GLOBAL_INFO_STRUCT rdd_global_info;
    int rc;

    rc = rdd_tcpspdtest_engine_global_info_get(&rdd_global_info);

    global_info->num_streams = rdd_global_info.num_streams;

    global_info->up_bucket_tokens = rdd_global_info.up_bucket_tokens;
    global_info->up_bucket_full_tokens = rdd_global_info.up_bucket_full_tokens;
    global_info->up_bucket_tokens_fill_rate = rdd_global_info.up_bucket_tokens_fill_rate;
    /* global_info->up_tx_stream_cnt = rdd_global_info.up_tx_stream_cnt; */
    /* global_info->up_next_stream_id = rdd_global_info.up_next_stream_id; */
    /* global_info->up_is_timer_active = rdd_global_info.up_is_timer_active; */

    if (global_info->num_streams != tcpspdtest->num_of_active_streams)
    {
        BDMF_TRACE_ERR("Global Info read,number of streams state error ! (%d - %d)\n", global_info->num_streams, tcpspdtest->num_of_active_streams);
        return BDMF_ERR_STATE;
    }

    return rc;
}

/* "engine connection info" attribute "write" callback */
static int tcpspdtest_attr_engine_conn_info_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    /* tcpspdtest_drv_priv_t *tcpspdtest_data_p = (tcpspdtest_drv_priv_t *)bdmf_obj_data(tcpspdtest_object); */
    rdpa_tcpspdtest_engine_conn_info_t *conn_info = (rdpa_tcpspdtest_engine_conn_info_t *)val;

    return rdpa_tcpspdtest_attr_engine_conn_info_write_ex(mo, index, conn_info);
}

/* "engine connonection info" attribute "read" callback */
static int tcpspdtest_attr_engine_conn_info_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    /* tcpspdtest_drv_priv_t *tcpspdtest_data_p = (tcpspdtest_drv_priv_t *)bdmf_obj_data(tcpspdtest_object); */
    rdpa_tcpspdtest_engine_conn_info_t *conn_info = (rdpa_tcpspdtest_engine_conn_info_t *)val;
    TCPSPDTEST_ENGINE_CONN_INFO_STRUCT rdd_conn_info;
    PKTGEN_TX_STREAM_ENTRY_STRUCT pktgen_tx_stream;
    int rc;

    rc = rdd_tcpspdtest_engine_conn_info_get(&rdd_conn_info, &pktgen_tx_stream, (uint8_t)index);

    conn_info->l2_hdr_len = pktgen_tx_stream.entry_parms.l2_hdr_len;
    conn_info->l3_hdr_len = pktgen_tx_stream.entry_parms.l3_hdr_len;
    conn_info->l3_protocol = pktgen_tx_stream.entry_parms.l3_protocol;
    conn_info->tx_hdr_len = pktgen_tx_stream.entry_parms.tx_hdr_len;
    conn_info->cpu_rx_rdd_queue = rdd_conn_info.cpu_rx_rdd_queue;
    conn_info->up_tx_mss = rdd_conn_info.up_tx_mss;
    conn_info->up_tx_max_pd_len = rdd_conn_info.up_tx_max_pd_len;
    /* conn_info->up_peer_rx_scale = rdd_conn_info.up_peer_rx_scale; */

    return rc;
}

/* "engine tcb" attribute "write" callback */
static int tcpspdtest_attr_engine_tcb_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    /* tcpspdtest_drv_priv_t *tcpspdtest_data_p = (tcpspdtest_drv_priv_t *)bdmf_obj_data(tcpspdtest_object); */
    rdpa_tcpspdtest_engine_tcb_t *tcb = (rdpa_tcpspdtest_engine_tcb_t *)val;
    TCPSPDTEST_ENGINE_TCB_STRUCT rdd_tcb;

    /* tcpspdtest_data_p->engine_tcb = *tcb; */

    switch (tcb->field)
    {
        case RDPA_TCPSPDTEST_FIELD_TCB_STAT:
            rdd_tcb.ack_seq = tcb->ack_seq;
            rdd_tcb.tx_seq = tcb->tx_seq;
            return rdd_tcpspdtest_engine_tcb_set_seqs(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_EXPECTED_BYTES:
            rdd_tcb.expected_bytes_1 = (uint32_t)tcb->expected_bytes;
            rdd_tcb.expected_bytes = (uint32_t)(tcb->expected_bytes >> 32);
            return rdd_tcpspdtest_engine_tcb_set_expected_bytes(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_SACK_BYTES:
            rdd_tcb.up_sack_bytes = tcb->up_sack_bytes;
            return rdd_tcpspdtest_engine_tcb_set_sack_bytes(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_DROP_DRIVER_WAKEUP:
            rdd_tcb.dn_is_pkt_drop_driver_wakeup = tcb->dn_is_pkt_drop_driver_wakeup ? 1 : 0;
            return rdd_tcpspdtest_engine_tcb_set_dn_is_pkt_drop_driver_wakeup(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_BYTES:
            rdd_tcb.rx_bytes_1 = (uint32_t)tcb->rx_bytes;
            rdd_tcb.rx_bytes = (uint32_t)(tcb->rx_bytes >> 32);
            return rdd_tcpspdtest_engine_tcb_set_bytes(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_RTO_EVENT:
            rdd_tcb.up_rto_event = tcb->up_rto_event ? 1 : 0;
            return rdd_tcpspdtest_engine_tcb_set_rto_event(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_RTO_RETRANS_WR_CNTR:
            rdd_tcb.up_rto_retrans_wr_cntr = tcb->up_rto_retrans_wr_cntr;
            return rdd_tcpspdtest_engine_tcb_set_rto_retrans_wr_cntr(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_CWND_MAX:
            rdd_tcb.up_cwnd_max = tcb->up_cwnd_max;
            return rdd_tcpspdtest_engine_tcb_set_cwnd_max(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_CWND_RTT_FACTOR:
            rdd_tcb.up_cwnd_rtt_factor = tcb->up_cwnd_rtt_factor;
            return rdd_tcpspdtest_engine_tcb_set_cwnd_rtt_factor(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_CWND_CONTROL:
            rdd_tcb.up_cwnd_control = tcb->up_cwnd_control;
            return rdd_tcpspdtest_engine_tcb_set_cwnd_control(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_RWND_EST:
            rdd_tcb.rwnd_est = tcb->rwnd_est;
            return rdd_tcpspdtest_engine_tcb_set_rwnd_est(&rdd_tcb, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_TCB_CWND:
        case RDPA_TCPSPDTEST_FIELD_TCB_ALL:
            break;
    }

    rdd_tcb.rx_pkts = 0;
    rdd_tcb.txed_pkts = 0;
    rdd_tcb.freed_pkts = 0;
    rdd_tcb.ack_seq = tcb->ack_seq;
    rdd_tcb.tx_seq = tcb->tx_seq;
    rdd_tcb.bad_pkts = 0;
    rdd_tcb.src_port = tcb->src_port;
    rdd_tcb.no_dispatcher_credits = 0;
    rdd_tcb.no_pktgen_tx_credits = 0;

    /* BUG_ARRAY_NOT_ALLOWED_IN_MIDDLE_OF_TABLE - use array when bug is fixed */
    rdd_tcb.rx_bytes_1 = (uint32_t)tcb->rx_bytes;
    rdd_tcb.rx_bytes = (uint32_t)(tcb->rx_bytes >> 32);
    rdd_tcb.expected_bytes_1 = (uint32_t)tcb->expected_bytes;
    rdd_tcb.expected_bytes = (uint32_t)(tcb->expected_bytes >> 32);

    rdd_tcb.up_to_send_bytes_1 = (uint32_t)tcb->up_to_send_bytes;
    rdd_tcb.up_to_send_bytes = (uint32_t)(tcb->up_to_send_bytes >> 32);
    rdd_tcb.up_cwnd = tcb->up_cwnd;
    rdd_tcb.up_cwnd_thr = tcb->up_cwnd_thr;
    rdd_tcb.up_cwnd_initial = tcb->up_cwnd_initial;
    rdd_tcb.up_cwnd_max = tcb->up_cwnd_max;
    rdd_tcb.up_cwnd_budget = tcb->up_cwnd;
    rdd_tcb.up_cwnd_control = RDPA_TCPSPDTEST_CWND_DYN_CONTROL_NONE;
    rdd_tcb.up_last_ack_seq = tcb->up_last_ack_seq;
    rdd_tcb.up_last_ack_time = 0;
    rdd_tcb.up_sack_bytes = 0;
    rdd_tcb.up_dup_ack_cnt = 0;
    rdd_tcb.up_dup_ack_seq_done = 0;
    rdd_tcb.up_dup_ack_total_pkts_cnt = 0;
    rdd_tcb.up_fast_retrans_cnt = 0;
    rdd_tcb.up_err_dn_pkt_cnt = 0;
    rdd_tcb.dn_err_up_pkt_cnt = 0;
    rdd_tcb.up_cwnd_rtt_factor = tcb->up_cwnd_rtt_factor;
    rdd_tcb.err_dst_port_cnt = 0;
    rdd_tcb.rwnd_est = tcb->rwnd_est;
    rdd_tcb.dynack_thr = tcb->dynack_thr;
    rdd_tcb.dynack_thr_cnt = 0;
    rdd_tcb.dynack_thr_max = tcb->dynack_thr_max;
    rdd_tcb.dynack_thr_upd_rate_cnt = 0;
    rdd_tcb.up_fast_retrans_trig_cnt = 0;
    rdd_tcb.up_dup_ack_state = TCPSPDTEST_DUP_ACK_STATE_NONE;
    rdd_tcb.dn_is_pkt_drop_driver_wakeup = 0;
    rdd_tcb.dn_is_pkt_drop_force_ack = 0;
    rdd_tcb.up_is_rx_win_stop = 0;
    rdd_tcb.up_is_timeout = 0;
    rdd_tcb.up_rto_event = 0;
    rdd_tcb.up_rto_retrans_wr_cntr = 0;
    rdd_tcb.up_rto_retrans_rd_cntr = 0;
    rdd_tcb.is_stream_active = 0;
    rdd_tcb.is_upload = tcb->is_upload;

    return rdd_tcpspdtest_engine_tcb_set(&rdd_tcb, (uint8_t)index);
}

/* "engine tcb" attribute "read" callback */
static int tcpspdtest_attr_engine_tcb_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    /* tcpspdtest_drv_priv_t *tcpspdtest_data_p = (tcpspdtest_drv_priv_t *)bdmf_obj_data(tcpspdtest_object); */
    rdpa_tcpspdtest_engine_tcb_t *tcb = (rdpa_tcpspdtest_engine_tcb_t *)val;
    TCPSPDTEST_ENGINE_TCB_STRUCT rdd_tcb;
    int rc;


    switch (tcb->field)
    {
        case RDPA_TCPSPDTEST_FIELD_TCB_STAT:
        {
            rc = rdd_tcpspdtest_engine_tcb_get_stat(&rdd_tcb, (uint8_t)index, tcb->is_upload);
            tcb->ack_seq = rdd_tcb.ack_seq;
            tcb->tx_seq = rdd_tcb.tx_seq;
            tcb->up_last_ack_time = rdd_tcb.up_last_ack_time;
            if (tcb->is_upload)
            {
                tcb->up_last_ack_seq = rdd_tcb.up_last_ack_seq;
                tcb->up_dup_ack_cnt = rdd_tcb.up_dup_ack_total_pkts_cnt;
            }
            return rc;
        }

        case RDPA_TCPSPDTEST_FIELD_TCB_BYTES:
        {
            rc = rdd_tcpspdtest_engine_tcb_get_bytes(&rdd_tcb, (uint8_t)index);
            tcb->rx_bytes = rdd_tcb.rx_bytes;
            tcb->rx_bytes <<= 32;
            tcb->rx_bytes |= rdd_tcb.rx_bytes_1;
            return rc;
        }

        case RDPA_TCPSPDTEST_FIELD_TCB_DROP_DRIVER_WAKEUP:
            rc = rdd_tcpspdtest_engine_tcb_get_dn_is_pkt_drop_driver_wakeup(&rdd_tcb, (uint8_t)index);
            tcb->dn_is_pkt_drop_driver_wakeup = rdd_tcb.dn_is_pkt_drop_driver_wakeup;
            return rc;

        case RDPA_TCPSPDTEST_FIELD_TCB_CWND:
            rc = rdd_tcpspdtest_engine_tcb_get_cwnd(&rdd_tcb, (uint8_t)index);
            tcb->up_cwnd = rdd_tcb.up_cwnd;
            return rc;

        case RDPA_TCPSPDTEST_FIELD_TCB_EXPECTED_BYTES:
        case RDPA_TCPSPDTEST_FIELD_TCB_SACK_BYTES:
        case RDPA_TCPSPDTEST_FIELD_TCB_RTO_EVENT:
        case RDPA_TCPSPDTEST_FIELD_TCB_RTO_RETRANS_WR_CNTR:
        case RDPA_TCPSPDTEST_FIELD_TCB_CWND_MAX:
        case RDPA_TCPSPDTEST_FIELD_TCB_CWND_RTT_FACTOR:
        case RDPA_TCPSPDTEST_FIELD_TCB_CWND_CONTROL:
        case RDPA_TCPSPDTEST_FIELD_TCB_RWND_EST:
        case RDPA_TCPSPDTEST_FIELD_TCB_ALL:
            break;
    }

    rc = rdd_tcpspdtest_engine_tcb_get(&rdd_tcb, (uint8_t)index);

    tcb->rx_pkts = rdd_tcb.rx_pkts;
    tcb->txed_pkts = rdd_tcb.txed_pkts;
    tcb->freed_pkts = rdd_tcb.freed_pkts;
    tcb->ack_seq = rdd_tcb.ack_seq;
    tcb->tx_seq = rdd_tcb.tx_seq;
    tcb->bad_pkts = rdd_tcb.bad_pkts;
    /* tcb->src_port = rdd_tcb.src_port; */
    tcb->no_dispatcher_credits = rdd_tcb.no_dispatcher_credits;
    tcb->no_pktgen_tx_credits = rdd_tcb.no_pktgen_tx_credits;

    /* BUG_ARRAY_NOT_ALLOWED_IN_MIDDLE_OF_TABLE - use array when bug is fixed */
    tcb->rx_bytes = rdd_tcb.rx_bytes;
    tcb->rx_bytes <<= 32;
    tcb->rx_bytes |= rdd_tcb.rx_bytes_1;
    tcb->expected_bytes = rdd_tcb.expected_bytes;
    tcb->expected_bytes <<= 32;
    tcb->expected_bytes |= rdd_tcb.expected_bytes_1;

    tcb->up_to_send_bytes = rdd_tcb.up_to_send_bytes;
    tcb->up_to_send_bytes <<= 32;
    tcb->up_to_send_bytes |= rdd_tcb.up_to_send_bytes_1;
    tcb->up_cwnd = rdd_tcb.up_cwnd;
    tcb->up_cwnd_thr = rdd_tcb.up_cwnd_thr;
    tcb->up_cwnd_initial = rdd_tcb.up_cwnd_initial;
    tcb->up_cwnd_max = rdd_tcb.up_cwnd_max;
    /* tcb->up_cwnd_budget = rdd_tcb.up_cwnd_budget; */
    /* tcb->up_cwnd_control = rdd_tcb.up_cwnd_control; */
    tcb->up_last_ack_seq = rdd_tcb.up_last_ack_seq;
    tcb->up_last_ack_time = rdd_tcb.up_last_ack_time;
    /* tcb->up_sack_bytes = rdd_tcb.up_sack_bytes; */
    /* tcb->up_dup_ack_cnt = rdd_tcb.up_dup_ack_cnt; */
    /* tcb->up_dup_ack_seq_done = rdd_tcb.up_dup_ack_seq_done; */
    /* tcb->up_dup_ack_total_pkts_cnt = rdd_tcb.up_dup_ack_total_pkts_cnt; */
    /* tcb->up_fast_retrans_cnt = rdd_tcb.up_fast_retrans_cnt; */
    /* tcb->up_err_dn_pkt_cnt = rdd_tcb.up_err_dn_pkt_cnt; */
    /* tcb->dn_err_up_pkt_cnt = rdd_tcb.dn_err_up_pkt_cnt; */
    /* tcb->up_cwnd_rtt_factor = rdd_tcb.up_cwnd_rtt_factor; */
    /* tcb->err_dst_port_cnt = rdd_tcb.err_dst_port_cnt; */
    tcb->rwnd_est = rdd_tcb.rwnd_est;
    /* tcb->dynack_thr = rdd_tcb.dynack_thr; */
    /* tcb->dynack_thr_cnt = rdd_tcb.dynack_thr_cnt; */
    /* tcb->dynack_thr_max = rdd_tcb.dynack_thr_max; */
    /* tcb->dynack_thr_upd_rate_cnt = rdd_tcb.dynack_thr_upd_rate_cnt; */
    /* tcb->up_fast_retrans_trig_cnt = rdd_tcb.up_fast_retrans_trig_cnt; */
    /* tcb->up_dup_ack_state = rdd_tcb.up_dup_ack_state; */
    /* tcb->dn_is_pkt_drop_driver_wakeup = rdd_tcb.dn_is_pkt_drop_driver_wakeup; */
    /* tcb->dn_is_pkt_drop_force_ack = rdd_tcb.dn_is_pkt_drop_force_ack; */
    /* tcb->up_is_rx_win_stop = rdd_tcb.up_is_rx_win_stop; */
    /* tcb->up_is_timeout = rdd_tcb.up_is_timeout; */
    /* tcb->up_rto_event = rdd_tcb.up_rto_event; */
    /* tcb->is_stream_active = rdd_tcb.is_stream_active; */
    /* tcb->is_upload = rdd_tcb.is_upload; */

    return rc;
}

/* "engine reference packet header" attribute "write" callback */
static int tcpspdtest_attr_engine_ref_pkt_hdr_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    rdpa_tcpspdtest_engine_ref_pkt_hdr_t *ref_pkt_hdr = (rdpa_tcpspdtest_engine_ref_pkt_hdr_t *)val;

    return rdd_tcpspdtest_engine_ref_pkt_hdr_set(ref_pkt_hdr->size, ref_pkt_hdr->offset, ref_pkt_hdr->hdr, (uint8_t)index);
}

/* "engine reference packet header" attribute "read" callback */
static int tcpspdtest_attr_engine_ref_pkt_hdr_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    rdpa_tcpspdtest_engine_ref_pkt_hdr_t *ref_pkt_hdr = (rdpa_tcpspdtest_engine_ref_pkt_hdr_t *)val;

    return rdd_tcpspdtest_engine_ref_pkt_hdr_get(&ref_pkt_hdr->size, &ref_pkt_hdr->offset, ref_pkt_hdr->hdr, (uint8_t)index, RDD_SPDTEST_ENGINE_REF_PKT_HDR_HDR_NUMBER);
}

/* "engine pkt drop" attribute "write" callback */
static int tcpspdtest_attr_engine_pkt_drop_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    rdpa_tcpspdtest_engine_pkt_drop_t *pkt_drop = (rdpa_tcpspdtest_engine_pkt_drop_t *)val;
    TCPSPDTEST_ENGINE_PKT_DROP_STRUCT rdd_pkt_drop;

    switch (pkt_drop->field)
    {
        case RDPA_TCPSPDTEST_FIELD_PKT_DROP_STATE:
            rdd_pkt_drop.drop_state = pkt_drop->drop_state;
            return rdd_tcpspdtest_engine_pkt_drop_state_set(&rdd_pkt_drop, (uint8_t)index);

        case RDPA_TCPSPDTEST_FIELD_PKT_DROP_ALL:
            break;
    }

    return rdd_tcpspdtest_engine_pkt_drop_set(NULL, (uint8_t)index);
}

/* "engine reference packet header" attribute "read" callback */
static int tcpspdtest_attr_engine_pkt_drop_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    rdpa_tcpspdtest_engine_pkt_drop_t *pkt_drop = (rdpa_tcpspdtest_engine_pkt_drop_t *)val;
    TCPSPDTEST_ENGINE_PKT_DROP_STRUCT rdd_pkt_drop;
    int rc;

    rc = rdd_tcpspdtest_engine_pkt_drop_get(&rdd_pkt_drop, (uint8_t)index);

    pkt_drop->drop_state = rdd_pkt_drop.drop_state;
    pkt_drop->is_win_full = rdd_pkt_drop.is_win_full;
    pkt_drop->num_errs = rdd_pkt_drop.num_errs;
    pkt_drop->wr_ofs = rdd_pkt_drop.wr_ofs;
    pkt_drop->rd_ofs = rdd_pkt_drop.rd_ofs;

    return rc;
}

static int tcpspdtest_attr_engine_ring_add(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index *index, const void *val, uint32_t size)
{
    bdmf_phys_addr_t phy_addr;
    uint32_t addr_high, addr_low;
    rdpa_tcpspdtest_engine_ring_t *ring = (rdpa_tcpspdtest_engine_ring_t *)val;
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    TCPSPDTEST_ENGINE_RING_STRUCT rdd_ring;

    if (tcpspdtest->engine_ring[*index].rto_tx_seq.mem_ptr)
        return -1;

#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    /* Allocate ring tx_seq memory (cacheable; driver handles flush/inv).
     * Extra L1 cache line padded at front so the 8B header sits at the end of
     * cache line 0 and metadata starts at the next cache line.
     */
    ring->rto_tx_seq.mem_ptr = rdpa_tcpspdtest_ring_alloc(RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_SIZE);
#else
    /* Allocate ring tx_seq memory */
    ring->rto_tx_seq.mem_ptr = (void *)rdp_mm_aligned_alloc(RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_SIZE, &phy_addr);
#endif
    if (!ring->rto_tx_seq.mem_ptr)
    {
        BDMF_TRACE_ERR("Failed ! to allocate ddr ring tx_seq memory\n");
        return -1;
    }

    memset(ring->rto_tx_seq.mem_ptr, 0, RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_SIZE);
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    bdmf_dcache_flush((unsigned long)ring->rto_tx_seq.mem_ptr, RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_SIZE);
    phy_addr = virt_to_phys(ring->rto_tx_seq.mem_ptr);
#endif
    tcpspdtest->engine_ring[*index].rto_tx_seq.mem_ptr = ring->rto_tx_seq.mem_ptr;

    GET_ADDR_HIGH_LOW(addr_high, addr_low, phy_addr);

    BDMF_TRACE_DBG("[%lu]: alloc rto_tx_seq ring ddr memory:%p, addr_high:0x%08x, addr_low:0x%08x, size:%u\n", *index, ring->rto_tx_seq.mem_ptr,
                   addr_high, addr_low, RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_SIZE);

    rdd_ring.rto_tx_seq_addr_low = addr_low;
    rdd_ring.rto_tx_seq_addr_high = addr_high;
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    /* Allocate ring retrans memory (cacheable, cache-line padded) */
    ring->rto_retrans.mem_ptr = rdpa_tcpspdtest_ring_alloc(RDPA_TCPSPDTEST_RING_RTO_RETRANS_SIZE);
#else
    /* Allocate ring retrans memory */
    ring->rto_retrans.mem_ptr = (void *)rdp_mm_aligned_alloc(RDPA_TCPSPDTEST_RING_RTO_RETRANS_SIZE, &phy_addr);
#endif
    if (!ring->rto_retrans.mem_ptr)
    {
        BDMF_TRACE_ERR("Failed ! to allocate ddr ring retrans memory\n");
        return -1;
    }

    memset(ring->rto_retrans.mem_ptr, 0, RDPA_TCPSPDTEST_RING_RTO_RETRANS_SIZE);

#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    phy_addr = virt_to_phys(ring->rto_retrans.mem_ptr);
    bdmf_dcache_flush((unsigned long)ring->rto_retrans.mem_ptr, RDPA_TCPSPDTEST_RING_RTO_RETRANS_SIZE);
#endif
    tcpspdtest->engine_ring[*index].rto_retrans.mem_ptr = ring->rto_retrans.mem_ptr;

    GET_ADDR_HIGH_LOW(addr_high, addr_low, phy_addr);

    BDMF_TRACE_DBG("[%lu]: alloc rto_retrans ring ddr memory:%p, addr_high:0x%08x, addr_low:0x%08x, size:%u\n", *index, ring->rto_retrans.mem_ptr,
                   addr_high, addr_low, RDPA_TCPSPDTEST_RING_RTO_RETRANS_SIZE);

    rdd_ring.rto_retrans_addr_low = addr_low;
    rdd_ring.rto_retrans_addr_high = addr_high;
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    /* Allocate ring sack opt memory (cacheable, cache-line padded) */
    ring->sack_opt.mem_ptr = rdpa_tcpspdtest_ring_alloc(RDPA_TCPSPDTEST_RING_SACK_OPT_SIZE);
#else
    /* Allocate ring sack opt memory */
    ring->sack_opt.mem_ptr = (void *)rdp_mm_aligned_alloc(RDPA_TCPSPDTEST_RING_SACK_OPT_SIZE, &phy_addr);
#endif
    if (!ring->sack_opt.mem_ptr)
    {
        BDMF_TRACE_ERR("Failed ! to allocate ddr ring sack opt memory\n");
        return -1;
    }

    memset(ring->sack_opt.mem_ptr, 0, RDPA_TCPSPDTEST_RING_SACK_OPT_SIZE);
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    bdmf_dcache_flush((unsigned long)ring->sack_opt.mem_ptr, RDPA_TCPSPDTEST_RING_SACK_OPT_SIZE);
    phy_addr = virt_to_phys(ring->sack_opt.mem_ptr);
#endif

    tcpspdtest->engine_ring[*index].sack_opt.mem_ptr = ring->sack_opt.mem_ptr;

    GET_ADDR_HIGH_LOW(addr_high, addr_low, phy_addr);

    BDMF_TRACE_DBG("[%lu]: alloc sack_opt ring ddr memory:%p, addr_high:0x%08x, addr_low:0x%08x, size:%u\n", *index, ring->sack_opt.mem_ptr,
                   addr_high, addr_low, RDPA_TCPSPDTEST_RING_SACK_OPT_SIZE);

    rdd_ring.sack_opt_addr_low = addr_low;
    rdd_ring.sack_opt_addr_high = addr_high;

    rdd_tcpspdtest_engine_ring_set(&rdd_ring, *index);

    return 0;
}

static int tcpspdtest_attr_engine_ring_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;
 
    if (!tcpspdtest->engine_ring[index].rto_tx_seq.mem_ptr || !tcpspdtest->engine_ring[index].rto_retrans.mem_ptr ||
        !tcpspdtest->engine_ring[index].sack_opt.mem_ptr)
        rc = -1;
 
    if (tcpspdtest->engine_ring[index].rto_tx_seq.mem_ptr)
    {
        BDMF_TRACE_DBG("[%lu]: free rto_tx_seq ring ddr memory:%p, size:%u\n", index, tcpspdtest->engine_ring[index].rto_tx_seq.mem_ptr, RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_SIZE);
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
        rdpa_tcpspdtest_ring_free(tcpspdtest->engine_ring[index].rto_tx_seq.mem_ptr);
#else
        rdp_mm_aligned_free(tcpspdtest->engine_ring[index].rto_tx_seq.mem_ptr, RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_SIZE);
#endif
        tcpspdtest->engine_ring[index].rto_tx_seq.mem_ptr = NULL;
    }

    if (tcpspdtest->engine_ring[index].rto_retrans.mem_ptr)
    {
        BDMF_TRACE_DBG("[%lu]: free rto_retrans ring ddr memory:%p, size:%u\n", index, tcpspdtest->engine_ring[index].rto_retrans.mem_ptr, RDPA_TCPSPDTEST_RING_RTO_RETRANS_SIZE);
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
        rdpa_tcpspdtest_ring_free(tcpspdtest->engine_ring[index].rto_retrans.mem_ptr);
#else
        rdp_mm_aligned_free(tcpspdtest->engine_ring[index].rto_retrans.mem_ptr, RDPA_TCPSPDTEST_RING_RTO_RETRANS_SIZE);
#endif
        tcpspdtest->engine_ring[index].rto_retrans.mem_ptr = NULL;
    }

    if (tcpspdtest->engine_ring[index].sack_opt.mem_ptr)
    {
        BDMF_TRACE_DBG("[%lu]: free sack_opt ring ddr memory:%p, size:%u\n", index, tcpspdtest->engine_ring[index].sack_opt.mem_ptr, RDPA_TCPSPDTEST_RING_SACK_OPT_SIZE);
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
        rdpa_tcpspdtest_ring_free(tcpspdtest->engine_ring[index].sack_opt.mem_ptr);
#else
        rdp_mm_aligned_free(tcpspdtest->engine_ring[index].sack_opt.mem_ptr, RDPA_TCPSPDTEST_RING_SACK_OPT_SIZE);
#endif
        tcpspdtest->engine_ring[index].sack_opt.mem_ptr = NULL;
    }

    return rc;
}

static int tcpspdtest_attr_engine_ring_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return rdd_tcpspdtest_engine_ring_set(NULL, (uint8_t)index);
}

static int tcpspdtest_attr_engine_ring_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    rdpa_tcpspdtest_engine_ring_t *ring = (rdpa_tcpspdtest_engine_ring_t *)val;
    TCPSPDTEST_ENGINE_RING_STRUCT rdd_ring;
    int rc;

    rc = rdd_tcpspdtest_engine_ring_get(&rdd_ring, (uint8_t)index);

    ring->rto_tx_seq.addr_low = rdd_ring.rto_tx_seq_addr_low;
    ring->rto_tx_seq.addr_high = rdd_ring.rto_tx_seq_addr_high;
    ring->rto_tx_seq.send_cnt = rdd_ring.rto_tx_seq_send_cnt;
    ring->rto_tx_seq.drop_cnt = rdd_ring.rto_tx_seq_drop_cnt;

    ring->rto_retrans.addr_low = rdd_ring.rto_retrans_addr_low;
    ring->rto_retrans.addr_high = rdd_ring.rto_retrans_addr_high;
    ring->rto_retrans.receive_cnt = rdd_ring.rto_retrans_receive_cnt;

    ring->sack_opt.addr_low = rdd_ring.sack_opt_addr_low;
    ring->sack_opt.addr_high = rdd_ring.sack_opt_addr_high;
    ring->sack_opt.send_cnt = rdd_ring.sack_opt_send_cnt;
    ring->sack_opt.drop_cnt = rdd_ring.sack_opt_drop_cnt;

    return rc;
}

static int tcpspdtest_attr_engine_ring_dn_add(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index *index, const void *val, uint32_t size)
{
    bdmf_phys_addr_t phy_addr;
    uint32_t addr_high, addr_low;
    rdpa_tcpspdtest_engine_ring_dn_t *ring = (rdpa_tcpspdtest_engine_ring_dn_t *)val;
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    TCPSPDTEST_ENGINE_RING_STRUCT rdd_ring;

    if (tcpspdtest->engine_ring_dn[*index].pkt_drop_rx_seq.mem_ptr)
        return -1;

#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    /* Allocate ring pkt_drop_rx_seq memory (cacheable, cache-line padded) */
    ring->pkt_drop_rx_seq.mem_ptr = rdpa_tcpspdtest_ring_alloc(RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE);
#else
    /* Allocate ring pkt_drop_rx_seq memory */
    ring->pkt_drop_rx_seq.mem_ptr = (void *)rdp_mm_aligned_alloc(RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE, &phy_addr);
#endif
    if (!ring->pkt_drop_rx_seq.mem_ptr)
    {
        BDMF_TRACE_ERR("Failed ! to allocate ddr ring dn pkt_drop_rx_seq memory\n");
        return -1;
    }

    memset(ring->pkt_drop_rx_seq.mem_ptr, 0, RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE);
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
    bdmf_dcache_flush((unsigned long)ring->pkt_drop_rx_seq.mem_ptr, RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE);
    phy_addr = virt_to_phys(ring->pkt_drop_rx_seq.mem_ptr);
#endif
    tcpspdtest->engine_ring_dn[*index].pkt_drop_rx_seq.mem_ptr = ring->pkt_drop_rx_seq.mem_ptr;


    GET_ADDR_HIGH_LOW(addr_high, addr_low, phy_addr);

    BDMF_TRACE_DBG("[%lu]: alloc dn_pkt_drop_rx_seq ring ddr memory:%p, addr_high:0x%08x, addr_low:0x%08x, size:%u\n", *index, ring->pkt_drop_rx_seq.mem_ptr,
                   addr_high, addr_low, RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE);

    rdd_ring.pkt_drop_rx_seq_addr_low = addr_low;
    rdd_ring.pkt_drop_rx_seq_addr_high = addr_high;

    rdd_tcpspdtest_engine_ring_dn_set(&rdd_ring, *index);

    return 0;
}

static int tcpspdtest_attr_engine_ring_dn_delete(struct bdmf_object *mo, struct bdmf_attr *ad, bdmf_index index)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    int rc = 0;
 
    if (!tcpspdtest->engine_ring_dn[index].pkt_drop_rx_seq.mem_ptr)
        rc = -1;
 
    if (tcpspdtest->engine_ring_dn[index].pkt_drop_rx_seq.mem_ptr)
    {
        BDMF_TRACE_DBG("[%lu]: free pkt_drop_rx_seq ring ddr memory:%p, size:%u\n", index, tcpspdtest->engine_ring_dn[index].pkt_drop_rx_seq.mem_ptr,
                       RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE);
#if !defined(CONFIG_BCM_GLB_COHERENCY) && defined(__KERNEL__)
        rdpa_tcpspdtest_ring_free(tcpspdtest->engine_ring_dn[index].pkt_drop_rx_seq.mem_ptr);
#else
        rdp_mm_aligned_free(tcpspdtest->engine_ring_dn[index].pkt_drop_rx_seq.mem_ptr, RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE);
#endif
        tcpspdtest->engine_ring_dn[index].pkt_drop_rx_seq.mem_ptr = NULL;
    }

    return rc;
}

static int tcpspdtest_attr_engine_ring_dn_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    return rdd_tcpspdtest_engine_ring_dn_set(NULL, (uint8_t)index);
}

static int tcpspdtest_attr_engine_ring_dn_read(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, void *val, uint32_t size)
{
    rdpa_tcpspdtest_engine_ring_dn_t *ring = (rdpa_tcpspdtest_engine_ring_dn_t *)val;
    TCPSPDTEST_ENGINE_RING_STRUCT rdd_ring;
    int rc;

    rc = rdd_tcpspdtest_engine_ring_dn_get(&rdd_ring, (uint8_t)index);

    ring->pkt_drop_rx_seq.addr_low = rdd_ring.pkt_drop_rx_seq_addr_low;
    ring->pkt_drop_rx_seq.addr_high = rdd_ring.pkt_drop_rx_seq_addr_high;
    ring->pkt_drop_rx_seq.send_cnt = rdd_ring.pkt_drop_rx_seq_send_cnt;
    ring->pkt_drop_rx_seq.drop_cnt = rdd_ring.pkt_drop_rx_seq_drop_cnt;

    return rc;
}

static int tcpspdtest_attr_engine_ref_pkt_read(struct bdmf_object *mo,
    struct bdmf_attr *ad, bdmf_index index, void *val, uint32_t size)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_spdtest_ref_pkt_t *ref_pkt = (rdpa_spdtest_ref_pkt_t *)val;

    *ref_pkt = tcpspdtest->engine_ref_pkt.pkt[index];
    return 0;
}

/* "engine reference packet header" attribute "write" callback */
static int tcpspdtest_attr_engine_ref_pkt_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_spdtest_ref_pkt_t *ref_pkt = (rdpa_spdtest_ref_pkt_t *)val;
    int i, rc = 0;

    bdmf_fastlock_lock(&ref_pkt_lock);
    tcpspdtest->engine_ref_pkt.ref++;

    /* The function maybe be called several times while pkt ref should be init once */
    if (tcpspdtest->engine_ref_pkt.ref > 1)
    {
        bdmf_fastlock_unlock(&ref_pkt_lock);
        BDMF_TRACE_DBG("[%hhu] ref pkt already initialized\n", (uint8_t)index);
        return 0;
    }

    for (i = 0; i < TCPSPDTEST_NUM_OF_DATA_PKTS && !rc; i++)
        rc |= spdt_tx_ref_pkt_set(&tcpspdtest->engine_ref_pkt, i, ref_pkt, 0, SPDTEST_TCP);

    bdmf_fastlock_unlock(&ref_pkt_lock);

    return rc;
}

static void tcpspdtest_ref_pkts_free(struct bdmf_object *mo)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);

    bdmf_fastlock_lock(&ref_pkt_lock);
    tcpspdtest->engine_ref_pkt.ref--;

    if (tcpspdtest->engine_ref_pkt.ref < 0)
        BDMF_TRACE_ERR("Failed ! tcpspdtest->engine_ref_pkt.ref %d is lower than zero, should never happened\n", tcpspdtest->engine_ref_pkt.ref);

    if (!tcpspdtest->engine_ref_pkt.ref)
        spdt_tx_ref_pkts_free(&tcpspdtest->engine_ref_pkt, SPDTEST_TCP);

    bdmf_fastlock_unlock(&ref_pkt_lock);
}

static int tcpspdtest_attr_engine_ref_pkts_clr_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    tcpspdtest_ref_pkts_free(mo);
    return 0;
}

#define TEST_PKT_SIZE 256
static int tcpspdtest_attr_engine_ref_pkt_test_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    uint8_t *data;
    rdpa_spdtest_ref_pkt_t ref_pkt;
    int rc;

    data = (uint8_t *)bdmf_alloc(TEST_PKT_SIZE);
    if (!data)
        return BDMF_ERR_NOMEM;

    memset(data, 0xa, TEST_PKT_SIZE);
    memcpy(data, val, MIN(size, TEST_PKT_SIZE));
    bdmf_session_hexdump(NULL, data, 0, TEST_PKT_SIZE);
    ref_pkt.data = data;
    ref_pkt.size = TEST_PKT_SIZE;

    rc = tcpspdtest_attr_engine_ref_pkt_write(mo, ad, index, &ref_pkt, sizeof(rdpa_spdtest_ref_pkt_t));
    bdmf_free(data);
    return rc;
}

/* "tx_start" attribute "write" callback */
static int tcpspdtest_attr_start_stream_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tcpspdtest_stream_info_t *stream_info = (rdpa_tcpspdtest_stream_info_t *)val;
    int rc;

#ifdef CONFIG_PKTGEN_UT
    if (stream_info.is_upload)
    {
        rdpa_tcpspdtest_ut_pktgen_tx_wakeup_ex();
        return 0;
    }
#endif

    rc = rdd_tcpspdtest_engine_start_stream(stream_info->stream_idx, stream_info->is_upload, tcpspdtest->num_of_active_streams);
    if (rc)
    {
        tcpspdtest->num_of_active_streams = 0;
        return rc;
    }

    tcpspdtest->num_of_active_streams++;

    return rc;
}

/* "tx_stop" attribute "write" callback */
static int tcpspdtest_attr_stop_stream_write(struct bdmf_object *mo, struct bdmf_attr *ad,
    bdmf_index index, const void *val, uint32_t size)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);
    rdpa_tcpspdtest_stream_info_t *stream_info = (rdpa_tcpspdtest_stream_info_t *)val;
    int rc;

    if (!tcpspdtest->num_of_active_streams)
        return BDMF_ERR_PARM;

    rc = rdd_tcpspdtest_engine_stop_stream(stream_info->stream_idx, stream_info->is_upload, tcpspdtest->num_of_active_streams);
    if (rc)
    {
        tcpspdtest->num_of_active_streams = 0;
        return rc;
    }

    tcpspdtest->num_of_active_streams--;

    return rc;
}

/*  Engine global info aggregate type */
struct bdmf_aggr_type tcpspdtest_engine_global_info_type = {
    .name = "tcpspdtest_engine_global_info", .struct_name = "rdpa_tcpspdtest_engine_global_info_t",
    .help = "Tcp Speed Test Global Info",
    .size = sizeof(rdpa_tcpspdtest_engine_global_info_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "num_streams", .help = "Number of tcp streams",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_global_info_t, num_streams),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "bucket_full_tokens", .help = "Upload number of full leaky bucket tokens",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_global_info_t, up_bucket_full_tokens),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "bucket_fill_rate", .help = "Upload leaky bucket tokens per timer tick",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_global_info_t, up_bucket_tokens_fill_rate),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_engine_global_info_type);

/*  Engine connection info aggregate type */
struct bdmf_aggr_type tcpspdtest_engine_conn_info_type = {
    .name = "tcpspdtest_engine_conn_info", .struct_name = "rdpa_tcpspdtest_engine_conn_info_t",
    .help = "Tcp Speed Test Connection Info",
    .size = sizeof(rdpa_tcpspdtest_engine_conn_info_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "l2_hdr_len", .help = "l2 header len",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_conn_info_t, l2_hdr_len),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "l3_hdr_len", .help = "l3 header len",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_conn_info_t, l3_hdr_len),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "l3_protocol", .help = "l3 protocol",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_conn_info_t, l3_protocol),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "tx_hdr_len", .help = "tx header len learned during tcp connection",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_conn_info_t, tx_hdr_len),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "cpu_rx_rdd_queue", .help = "cpu rx rdd queue num",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_conn_info_t, cpu_rx_rdd_queue),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "up_tx_mss", .help = "Tcp upload tx mss",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_conn_info_t, up_tx_mss),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "up_tx_max_pd_len", .help = "Upload tcp max pd len",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_conn_info_t, up_tx_max_pd_len),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_engine_conn_info_type);

/*  Engine tcb aggregate type */
struct bdmf_aggr_type tcpspdtest_engine_tcb_type = {
    .name = "tcpspdtest_engine_tcb", .struct_name = "rdpa_tcpspdtest_engine_tcb_t",
    .help = "Tcp Speed Test TCB",
    .size = sizeof(rdpa_tcpspdtest_engine_tcb_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "rx_p", .help = "received packets counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, rx_pkts),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "tx_p", .help = "num of txed packets",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, txed_pkts),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "free_p", .help = "num of freed packets",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, freed_pkts),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "bad_p", .help = "num of received packets with unexpected seq",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, bad_pkts),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "n_dc", .help = "num of tx no dispatcher credits",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, no_dispatcher_credits),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "n_pc", .help = "num of no pktgen_tx credits",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, no_pktgen_tx_credits),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "rx_b", .help = "Num of received bytes",
          .type = bdmf_attr_number, .size = sizeof(uint64_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, rx_bytes),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "exp_b", .help = "Num of expected bytes",
          .type = bdmf_attr_number, .size = sizeof(uint64_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, expected_bytes),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "tosnd_b", .help = "Upload num of remaining transmit bytes",
          .type = bdmf_attr_number, .size = sizeof(uint64_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, up_to_send_bytes),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "rwnd_e", .help = "Receive window estimated",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, rwnd_est),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "cwnd", .help = "Upload tcp tx congestion window",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, up_cwnd),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "cwnd_t", .help = "Upload tcp tx congestion window threshold",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, up_cwnd_thr),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "cwnd_i", .help = "Upload initial tcp tx congestion window",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, up_cwnd_initial),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "cwnd_m", .help = "Upload max tcp tx congestion window",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_tcb_t, up_cwnd_max),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_engine_tcb_type);

/*  Engine reference packet header aggregate type */
struct bdmf_aggr_type tcpspdtest_engine_ref_pkt_hdr_type = {
    .name = "tcpspdtest_engine_ref_pkt_hdr", .struct_name = "rdpa_tcpspdtest_engine_ref_pkt_hdr_t",
    .help = "Tcp Speed Test Reference Packet Header",
    .size = sizeof(rdpa_tcpspdtest_engine_ref_pkt_hdr_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "size", .help = "Reference packet header size",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ref_pkt_hdr_t, size),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "offset", .help = "Reference packet header offset",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ref_pkt_hdr_t, offset),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
    	{ .name = "hdr", .help = "Reference packet header array",
    	  .type = bdmf_attr_buffer, .size = (RDD_SPDTEST_ENGINE_REF_PKT_HDR_HDR_NUMBER * sizeof(uint8_t)),
    	  .offset = offsetof(rdpa_tcpspdtest_engine_ref_pkt_hdr_t, hdr),
    	  .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_HEX_FORMAT
    	},
      BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_engine_ref_pkt_hdr_type);

/*  Engine packet drop handling aggregate type */
struct bdmf_aggr_type tcpspdtest_engine_pkt_drop_type = {
    .name = "tcpspdtest_engine_pkt_drop", .struct_name = "rdpa_tcpspdtest_engine_pkt_drop_t",
    .help = "Tcp Speed Test Packet Drop Handling",
    .size = sizeof(rdpa_tcpspdtest_engine_pkt_drop_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "drop_state", .help = "Packet drop state",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_pkt_drop_t, drop_state),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "is_win_full", .help = "Is sequence window full",
          .type = bdmf_attr_number, .size = sizeof(uint8_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_pkt_drop_t, is_win_full),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "num_errs", .help = "Num of err events. one event for multiple burst lost",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_pkt_drop_t, num_errs),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "wr_ofs", .help = "Write offset for good frames window during pkt drops",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_pkt_drop_t, wr_ofs),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "rd_ofs", .help = "Read offset for good frames window during pkt drops",
          .type = bdmf_attr_number, .size = sizeof(uint16_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_pkt_drop_t, rd_ofs),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_engine_pkt_drop_type);

/*  Engine Ring handling aggregate type */
struct bdmf_aggr_type tcpspdtest_engine_ring_type = {
    .name = "tcpspdtest_engine_ring", .struct_name = "rdpa_tcpspdtest_engine_ring_t",
    .help = "Tcp Speed Test Engine Ring Handling",
    .size = sizeof(rdpa_tcpspdtest_engine_ring_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "ring_rto_tx_seq_send_cnt", .help = "ring rto_tx_seq send counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ring_t, rto_tx_seq.send_cnt),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "ring_rto_tx_seq_drop_cnt", .help = "ring rto_tx_seq drop counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ring_t, rto_tx_seq.drop_cnt),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "ring_rto_retrans_receive_cnt", .help = "ring rto_retrans receive counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ring_t, rto_retrans.receive_cnt),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "ring_sack_opt_send_cnt", .help = "ring sack_opt send counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ring_t, sack_opt.send_cnt),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "ring_sack_opt_drop_cnt", .help = "ring sack_opt drop counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ring_t, sack_opt.drop_cnt),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_engine_ring_type);

/*  Engine Ring handling aggregate type */
struct bdmf_aggr_type tcpspdtest_engine_ring_dn_type = {
    .name = "tcpspdtest_engine_ring_dn", .struct_name = "rdpa_tcpspdtest_engine_ring_dn_t",
    .help = "Tcp Speed Test Engine Ring Dn Handling",
    .size = sizeof(rdpa_tcpspdtest_engine_ring_dn_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "ring_pkt_drop_rx_seq_send_cnt", .help = "ring pkt_drop_rx_seq send counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ring_dn_t, pkt_drop_rx_seq.send_cnt),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        { .name = "ring_pkt_drop_rx_seq_drop_cnt", .help = "ring pkt_drop_rx_seq drop counter",
          .type = bdmf_attr_number, .size = sizeof(uint32_t),
          .offset = offsetof(rdpa_tcpspdtest_engine_ring_dn_t, pkt_drop_rx_seq.drop_cnt),
          .flags = BDMF_ATTR_MANDATORY | BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_engine_ring_dn_type);

/*  cpu_stream_info aggregate type */
struct bdmf_aggr_type tcpspdtest_stream_info_type = {
    .name = "tcpspdtest_stream_info", .struct_name = "rdpa_tcpspdtest_stream_info_t",
    .help = "TCP Speed Test Stream info",
    .size = sizeof(rdpa_tcpspdtest_stream_info_t),
    .fields = (struct bdmf_attr[]) {
        { .name = "stream_idx", .help = "Stream ID",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .offset = offsetof(rdpa_tcpspdtest_stream_info_t, stream_idx)
        },
        { .name = "is_upload", .help = "Is Upload",
            .type = bdmf_attr_number, .size = sizeof(uint8_t),
            .offset = offsetof(rdpa_tcpspdtest_stream_info_t, is_upload)
        },
        BDMF_ATTR_LAST
    }
};
DECLARE_BDMF_AGGREGATE_TYPE(tcpspdtest_stream_info_type);


/* Object attribute descriptors */
static struct bdmf_attr tcpspdtest_attrs[] = {
    { .name = "engine_global_info", .help = "Tcp speed test engine global info",
       .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_engine_global_info",
       .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
       .read = tcpspdtest_attr_engine_global_info_read, .write = tcpspdtest_attr_engine_global_info_write
    },
    { .name = "engine_conn_info", .help = "Tcp speed test engine connection info",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_engine_conn_info",
        .array_size = RDD_TCPSPDTEST_STREAM_TABLE_SIZE_REDEFINE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .read = tcpspdtest_attr_engine_conn_info_read, .write = tcpspdtest_attr_engine_conn_info_write
    },
    { .name = "engine_tcb", .help = "Tcp speed test engine TCB",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_engine_tcb",
        .array_size = RDD_TCPSPDTEST_STREAM_TABLE_SIZE_REDEFINE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_NOLOCK,
        .read = tcpspdtest_attr_engine_tcb_read, .write = tcpspdtest_attr_engine_tcb_write
    },
    { .name = "engine_ref_pkt_hdr", .help = "Tcp speed test engine reference packet header",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_engine_ref_pkt_hdr",
        .array_size = RDD_TCPSPDTEST_STREAM_TABLE_SIZE_REDEFINE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .read = tcpspdtest_attr_engine_ref_pkt_hdr_read, .write = tcpspdtest_attr_engine_ref_pkt_hdr_write
    },
    { .name = "engine_pkt_drop", .help = "Tcp speed test engine packet drop",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_engine_pkt_drop",
        .array_size = RDD_TCPSPDTEST_STREAM_TABLE_SIZE_REDEFINE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .read = tcpspdtest_attr_engine_pkt_drop_read, .write = tcpspdtest_attr_engine_pkt_drop_write
    },
    { .name = "engine_ring", .help = "Tcp speed test engine ring",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_engine_ring",
        .array_size = RDD_TCPSPDTEST_STREAM_TABLE_SIZE_REDEFINE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .add = tcpspdtest_attr_engine_ring_add, .del = tcpspdtest_attr_engine_ring_delete,
        .read = tcpspdtest_attr_engine_ring_read, .write = tcpspdtest_attr_engine_ring_write
    },
    { .name = "engine_ring_dn", .help = "Tcp speed test engine ring_dn",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_engine_ring_dn",
        .array_size = RDD_TCPSPDTEST_STREAM_TABLE_SIZE,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE,
        .add = tcpspdtest_attr_engine_ring_dn_add, .del = tcpspdtest_attr_engine_ring_dn_delete,
        .read = tcpspdtest_attr_engine_ring_dn_read, .write = tcpspdtest_attr_engine_ring_dn_write
    },
    { .name = "engine_ref_pkt", .help = "Tcp speed test engine reference packet (upload)",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "spdtest_ref_pkt",
        .array_size = PKTGEN_TX_NUM_OF_DATA_PKTS,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_WRITE,
        .read = tcpspdtest_attr_engine_ref_pkt_read,
        .write = tcpspdtest_attr_engine_ref_pkt_write
    },
    { .name = "engine_ref_pkts_clr",
        .help = "Clear all tcp speed test engine reference packet (end of the test)",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean),
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_NO_VALUE,
        .write = tcpspdtest_attr_engine_ref_pkts_clr_write
    },
    { .name = "start_stream", .help = "Start stream download/upload",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_stream_info",
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = tcpspdtest_attr_start_stream_write
    },
    { .name = "stop_stream", .help = "Stop stream download/upload",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "tcpspdtest_stream_info",
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_CONFIG,
        .write = tcpspdtest_attr_stop_stream_write
    },
    { .name = "engine_ref_pkt_test", .help = "Set engine_ref_pkt_test from CLI for testing (debug purpose)",
        .type = bdmf_attr_buffer, .array_size = PKTGEN_TX_NUM_OF_DATA_PKTS,
        .size = 256,
        .flags = BDMF_ATTR_WRITE | BDMF_ATTR_NO_AUTO_GEN,
        .write = tcpspdtest_attr_engine_ref_pkt_test_write
    },
    { .name = "is_on", .help = "TCP speed test mode (on/off)",
        .type = bdmf_attr_boolean, .size = sizeof(bdmf_boolean), .offset = offsetof(tcpspdtest_drv_priv_t, is_on),
        .flags = BDMF_ATTR_READ | BDMF_ATTR_CONFIG | BDMF_ATTR_WRITE,
        .write = tcpspdtest_attr_is_on_write_ex
    },

    BDMF_ATTR_LAST
};

static int tcpspdtest_pre_init(struct bdmf_object *mo);
static int tcpspdtest_post_init(struct bdmf_object *mo);
static void tcpspdtest_destroy(struct bdmf_object *mo);
static int tcpspdtest_drv_init(struct bdmf_type *drv);
static void tcpspdtest_drv_exit(struct bdmf_type *drv);
int rdpa_tcpspdtest_get(bdmf_object_handle *_obj_);

struct bdmf_type tcpspdtest_drv = {
    .name = "tcpspdtest",
    .parent = "system",
    .description = "Runner Tcp Speed Test",
    .drv_init = tcpspdtest_drv_init,
    .drv_exit = tcpspdtest_drv_exit,
    .pre_init = tcpspdtest_pre_init,
    .post_init = tcpspdtest_post_init,
    .destroy = tcpspdtest_destroy,
    .get = tcpspdtest_get,
    .extra_size = sizeof(tcpspdtest_drv_priv_t),
    .aattr = tcpspdtest_attrs,
    .max_objs = 1,
    .flags = BDMF_DRV_FLAG_NOLOCK_ON_CREATE,
};
DECLARE_BDMF_TYPE(rdpa_tcpspdtest, tcpspdtest_drv);

/** This optional callback is called called at object init time
 *  before initial attributes are set.
 *  If function returns error code !=0, object creation is aborted
 */
static int tcpspdtest_pre_init(struct bdmf_object *mo)
{
    tcpspdtest_drv_priv_t *tcpspdtest = (tcpspdtest_drv_priv_t *)bdmf_obj_data(mo);

    memset(tcpspdtest, 0, sizeof(tcpspdtest_drv_priv_t));
    return tcpspdtest_pre_init_ex(mo);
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
static int tcpspdtest_post_init(struct bdmf_object *mo)
{
    int rc;

    rc = tcpspdtest_post_init_ex(mo);
    if (rc)
        return rc;

    /* save pointer to the tcpspdtest object */
    tcpspdtest_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "tcpspdtest");

    /* disable console trace */
    bdmf_trace_level_set(&tcpspdtest_drv, bdmf_trace_level_error);

    /* initialize driver private structures */

    return 0;
}

static void tcpspdtest_destroy(struct bdmf_object *mo)
{
    tcpspdtest_ref_pkts_free(mo);
    tcpspdtest_object = NULL;
}

/* Init/exit module. Cater for GPL layer */
static int tcpspdtest_drv_init(struct bdmf_type *drv)
{
    if (RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_ELEMENT_SIZE != TCPSPDTEST_RING_RTO_TX_SEQ_ELEMENT_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_RTO_TX_SEQ_ELEMENT_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_ELEMENT_SIZE,
                       TCPSPDTEST_RING_RTO_TX_SEQ_ELEMENT_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_RDD_SIZE != TCPSPDTEST_RING_RTO_TX_SEQ_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_RTO_TX_SEQ_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_RDD_SIZE,
                       TCPSPDTEST_RING_RTO_TX_SEQ_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_COALESCING_THR != TCPSPDTEST_RING_RTO_TX_SEQ_COALESCING_THR)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_RTO_TX_SEQ_COALESCING_THR mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_RTO_TX_SEQ_COALESCING_THR,
                       TCPSPDTEST_RING_RTO_TX_SEQ_COALESCING_THR);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_RTO_RETRANS_ELEMENT_SIZE != TCPSPDTEST_RING_RTO_RETRANS_ELEMENT_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_RTO_RETRANS_ELEMENT_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_RTO_RETRANS_ELEMENT_SIZE,
                       TCPSPDTEST_RING_RTO_RETRANS_ELEMENT_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_RTO_RETRANS_RDD_SIZE != TCPSPDTEST_RING_RTO_RETRANS_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_RTO_RETRANS_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_RTO_RETRANS_RDD_SIZE,
                       TCPSPDTEST_RING_RTO_RETRANS_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_SACK_OPT_ELEMENT_SIZE != TCPSPDTEST_RING_SACK_OPT_ELEMENT_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_SACK_OPT_ELEMENT_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_SACK_OPT_ELEMENT_SIZE,
                       TCPSPDTEST_RING_SACK_OPT_ELEMENT_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_SACK_OPT_RDD_SIZE != TCPSPDTEST_RING_SACK_OPT_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_SACK_OPT_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_SACK_OPT_RDD_SIZE,
                       TCPSPDTEST_RING_SACK_OPT_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_ELEMENT_SIZE != TCPSPDTEST_RING_PKT_DROP_RX_SEQ_ELEMENT_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_PKT_DROP_RX_SEQ_ELEMENT_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_ELEMENT_SIZE,
                       TCPSPDTEST_RING_PKT_DROP_RX_SEQ_ELEMENT_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_RDD_SIZE != TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_PKT_DROP_RX_SEQ_RDD_SIZE,
                       TCPSPDTEST_RING_PKT_DROP_RX_SEQ_SIZE);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_NO_ERR != TCPSPDTEST_RING_PKT_DROP_STATE_NO_ERR)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_PKT_DROP_STATE_NO_ERR mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_NO_ERR,
                       TCPSPDTEST_RING_PKT_DROP_STATE_NO_ERR);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXING != TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXING)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXING mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXING,
                       TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXING);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXED != TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXED)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXED mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXED,
                       TCPSPDTEST_RING_PKT_DROP_STATE_DRIVER_FIXED);
        return BDMF_ERR_INTERNAL;
    }

    if (RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_STREAM_ENDED != TCPSPDTEST_RING_PKT_DROP_STATE_STREAM_ENDED)
    {
        BDMF_TRACE_ERR("TCPSPDTEST_RING_PKT_DROP_STATE_STREAM_ENDED mismatch: "
                       "RDPA %u, RDD %u\n",
                       RDPA_TCPSPDTEST_RING_PKT_DROP_STATE_STREAM_ENDED,
                       TCPSPDTEST_RING_PKT_DROP_STATE_STREAM_ENDED);
        return BDMF_ERR_INTERNAL;
    }

#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_tcpspdtest_drv = rdpa_tcpspdtest_drv;
    f_rdpa_tcpspdtest_get = rdpa_tcpspdtest_get;
#endif
    return 0;
}

static void tcpspdtest_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_tcpspdtest_drv = NULL;
    f_rdpa_tcpspdtest_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get tcpspdtest object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_tcpspdtest_get(bdmf_object_handle *_obj_)
{
    if (!tcpspdtest_object || tcpspdtest_object->state == bdmf_state_deleted)
        return BDMF_ERR_NOENT;
    bdmf_get(tcpspdtest_object);
    *_obj_ = tcpspdtest_object;
    return 0;
}
