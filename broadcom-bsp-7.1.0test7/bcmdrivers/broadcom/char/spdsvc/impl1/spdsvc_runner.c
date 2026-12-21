/*
  <:copyright-BRCM:2015:proprietary:standard

     Copyright (c) 2015 Broadcom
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

/*
*******************************************************************************
* File Name  : spdsvc_runner.c
*
* Description: This file contains the Runner implementation of the
*              Broadcom Speed Service Driver.
*
*******************************************************************************
*/

#include <linux/module.h>
#include <linux/jiffies.h>
#include <linux/delay.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/bcm_log.h>
#include <rdpa_api.h>
#include "spdsvc.h"
#include "spdsvc_tr471.h"

typedef struct {
    bdmf_object_handle spdsvc_class;
    int spdsvc_class_created_here;
    bdmf_index analyzer_index;
    bdmf_index generator_index;
    bdmf_object_handle spdsvc_tr471_class[SPDSVC_TR471_MAX_HW_CONN];
    int spdsvc_tr471_class_created_here;
    bdmf_index intr_idx;
} spdsvc_hw_t;

static spdsvc_hw_t spdsvc_hw_g = {  .spdsvc_class = NULL,
                                    .spdsvc_class_created_here = 0,
                                    .analyzer_index = BDMF_INDEX_UNASSIGNED,
                                    .generator_index = BDMF_INDEX_UNASSIGNED,
                                    .spdsvc_tr471_class = {},
                                    .spdsvc_tr471_class_created_here = 0,
                                    .intr_idx = BDMF_INDEX_UNASSIGNED };


int spdsvc_hw_analyzer_enable(spdsvc_socket_t *socket_p)
{
    rdpa_spdsvc_analyzer_t rdpa_analyzer;
    bdmf_index analyzer_index;
    int ret;
    int idx;

    if(spdsvc_hw_g.analyzer_index != BDMF_INDEX_UNASSIGNED)
    {
        __logError("Runner HW Analyzer already running");

        return -1;
    }

    if(socket_p->local_ip_addr.family == SPDSVC_FAMILY_IPV4 &&
       socket_p->remote_ip_addr.family == SPDSVC_FAMILY_IPV4)
    {
        rdpa_analyzer.local_ip_addr.family = bdmf_ip_family_ipv4;
        rdpa_analyzer.local_ip_addr.addr.ipv4 = socket_p->local_ip_addr.ipv4.u32;

        rdpa_analyzer.remote_ip_addr.family = bdmf_ip_family_ipv4;
        rdpa_analyzer.remote_ip_addr.addr.ipv4 = socket_p->remote_ip_addr.ipv4.u32;
    }
    else if(socket_p->local_ip_addr.family == SPDSVC_FAMILY_IPV6 &&
            socket_p->remote_ip_addr.family == SPDSVC_FAMILY_IPV6)
    {
        rdpa_analyzer.local_ip_addr.family = bdmf_ip_family_ipv6;
        memcpy(rdpa_analyzer.local_ip_addr.addr.ipv6.data, socket_p->local_ip_addr.ipv6.u8, sizeof(bdmf_ipv6_t));

        rdpa_analyzer.remote_ip_addr.family = bdmf_ip_family_ipv6;
        memcpy(rdpa_analyzer.remote_ip_addr.addr.ipv6.data, socket_p->remote_ip_addr.ipv6.u8, sizeof(bdmf_ipv6_t));
    }
    else
    {
        __logError("Unsupported IP adress family: %u, %u",
                   socket_p->local_ip_addr.family, socket_p->remote_ip_addr.family);

        return -1;
    }

    rdpa_analyzer.local_port_nbr = socket_p->local_port_nbr;
    rdpa_analyzer.remote_port_nbr = socket_p->remote_port_nbr;

    for (idx = 0; idx < ARRAY_SIZE(rdpa_analyzer.flow_index); idx++)
        rdpa_analyzer.flow_index[idx] = BDMF_INDEX_UNASSIGNED;

    ret = rdpa_spdsvc_analyzer_add(spdsvc_hw_g.spdsvc_class,
                                   &analyzer_index,
                                   &rdpa_analyzer);
    if (!ret)
        spdsvc_hw_g.analyzer_index = analyzer_index;

    return ret;
}

int spdsvc_hw_analyzer_disable(void)
{
    int ret;

    if(spdsvc_hw_g.analyzer_index == BDMF_INDEX_UNASSIGNED)
    {
        __logError("Runner HW Analyzer not running");

        return -1;
    }

    ret = rdpa_spdsvc_analyzer_delete(spdsvc_hw_g.spdsvc_class, spdsvc_hw_g.analyzer_index);

    spdsvc_hw_g.analyzer_index = BDMF_INDEX_UNASSIGNED;

    return ret;
}

int spdsvc_hw_generator_enable(spdsvc_generator_t *generator_p)
{
    rdpa_spdsvc_generator_t rdpa_generator;
    bdmf_index generator_index;
    int ret;

    if(spdsvc_hw_g.generator_index != BDMF_INDEX_UNASSIGNED)
    {
        __logError("Runner HW Generator already running");

        return -1;
    }

    rdpa_generator.kbps = generator_p->kbps;
    rdpa_generator.mbs = generator_p->mbs;
    rdpa_generator.copies = generator_p->copies;
    rdpa_generator.total_length = generator_p->total_length;
    rdpa_generator.test_time_ms = generator_p->test_time_ms;

    ret = rdpa_spdsvc_generator_add(spdsvc_hw_g.spdsvc_class,
                                    &generator_index,
                                    &rdpa_generator);
    if (!ret)
        spdsvc_hw_g.generator_index = generator_index;

    return ret;
}

int spdsvc_hw_tr471_generator_enable(void *param_p)
{
    int ret = 0 ;

    spdsvc_tr471_generator_t *spdsvc_tr471_gen_params = param_p;
    rdpa_tr471_spdsvc_tx_start_t rdpa_tr471_params;
    uint8_t hw_stream_idx = TR471_HW_STREAM_IDX(spdsvc_tr471_gen_params->connindex);

    rdpa_tr471_params.total_burst_size = spdsvc_tr471_gen_params->total_burst_size;
    rdpa_tr471_params.full_length_burst_size = spdsvc_tr471_gen_params->full_length_burst_size;
    rdpa_tr471_params.payload_length = spdsvc_tr471_gen_params->payload_length;
    rdpa_tr471_params.addon_length = spdsvc_tr471_gen_params->addon_length;
    rdpa_tr471_params.packet_length = spdsvc_tr471_gen_params->packet_length;
    rdpa_tr471_params.packet_ptr = spdsvc_tr471_gen_params->packet_ptr;
    rdpa_tr471_params.is_first_burst = spdsvc_tr471_gen_params->is_first_burst;
    rdpa_tr471_params.hw_stream_idx = hw_stream_idx;

    ret = rdpa_tr471_spdsvc_tx_start_set(spdsvc_hw_g.spdsvc_tr471_class[hw_stream_idx], &rdpa_tr471_params);
    return(ret);
}

int spdsvc_hw_generator_disable(void)
{
    int ret;

    if(spdsvc_hw_g.generator_index == BDMF_INDEX_UNASSIGNED)
    {
        __logError("Runner HW Generator not running");

        return -1;
    }

    ret = rdpa_spdsvc_generator_delete(spdsvc_hw_g.spdsvc_class, spdsvc_hw_g.generator_index);

    spdsvc_hw_g.generator_index = BDMF_INDEX_UNASSIGNED;

    return ret;
}

int spdsvc_hw_tr471_generator_disable(int connindex)
{
    uint8_t hw_stream_idx = TR471_HW_STREAM_IDX(connindex);
    rdpa_tr471_spdsvc_tx_done_set(spdsvc_hw_g.spdsvc_tr471_class[hw_stream_idx], 0);

    return 0;
}

int spdsvc_hw_get_result(spdsvc_result_t *result_p)
{
    rdpa_spdsvc_result_t rdpa_result;
    int ret;

    if (SPDSVC_MODE_TR471 == spdsvc_g.mode)
    {
        memset(result_p, 0, sizeof(*result_p));
        ret = 0;
    }
    else
    {
        ret = rdpa_spdsvc_result_get(spdsvc_hw_g.spdsvc_class, &rdpa_result);
        if(!ret)
        {
            result_p->running = rdpa_result.running;
            result_p->rx_packets = rdpa_result.rx_packets;
            result_p->rx_bytes = rdpa_result.rx_bytes;
            result_p->rx_time_usec = rdpa_result.rx_time_usec;
            result_p->tx_packets = rdpa_result.tx_packets;
            result_p->tx_discards = rdpa_result.tx_discards;
        }
    }

    SPDSVCLOG_DEBUG("running %u, rx_packets %u, rx_bytes %u, rx_time_usec %u, tx_packets %u, tx_discards %u",
               result_p->running, result_p->rx_packets, result_p->rx_bytes, result_p->rx_time_usec,
               result_p->tx_packets, result_p->tx_discards);

    return ret;
}

int spdsvc_hw_tr471_analyzer_enable(spdsvc_tuple_t *tuple_p, int connindex)
{
    rdpa_tr471_spdsvc_rx_pkt_id_t rx_pkt_id;
    uint8_t hw_stream_idx = TR471_HW_STREAM_IDX(connindex);

    if (tuple_p->family == SPDSVC_FAMILY_IPV4)
    {
        rx_pkt_id.src_ipaddr.family = rx_pkt_id.dst_ipaddr.family = bdmf_ip_family_ipv4;
        rx_pkt_id.src_ipaddr.addr.ipv4 = ntohl(tuple_p->source_ip_addr.ipv4.u32);
        rx_pkt_id.dst_ipaddr.addr.ipv4 = ntohl(tuple_p->dest_ip_addr.ipv4.u32);
    }
    else
    {
        rx_pkt_id.src_ipaddr.family = rx_pkt_id.dst_ipaddr.family = bdmf_ip_family_ipv6;
        memcpy(rx_pkt_id.src_ipaddr.addr.ipv6.data, tuple_p->source_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
        memcpy(rx_pkt_id.dst_ipaddr.addr.ipv6.data, tuple_p->dest_ip_addr.ipv6.u8, sizeof(spdsvc_ipv6_addr_t));
        SPDSVCLOG_DEBUG("\nS - dest_ip_addr: p " IP6HEX " == t " IP6HEX "\n"
                "source_ip_addr: p " IP6HEX " == t " IP6HEX "\n",
                IP6(rx_pkt_id.dst_ipaddr.addr.ipv6.data), IP6(tuple_p->dest_ip_addr.ipv6.u8),
                IP6(rx_pkt_id.src_ipaddr.addr.ipv6.data), IP6(tuple_p->source_ip_addr.ipv6.u8));
    }

    rx_pkt_id.src_port = ntohs(tuple_p->udp_source_port);
    rx_pkt_id.dst_port = ntohs(tuple_p->udp_dest_port);

    rdpa_tr471_spdsvc_rx_pkt_id_set(spdsvc_hw_g.spdsvc_tr471_class[hw_stream_idx], &rx_pkt_id);

    return 0;
}

int spdsvc_hw_tr471_analyzer_disable(int connindex)
{
    rdpa_tr471_spdsvc_rx_pkt_id_t rx_pkt_id;
    uint8_t hw_stream_idx = TR471_HW_STREAM_IDX(connindex);
    
    memset(&rx_pkt_id, 0, sizeof(rx_pkt_id));
    rdpa_tr471_spdsvc_rx_pkt_id_set(spdsvc_hw_g.spdsvc_tr471_class[hw_stream_idx], &rx_pkt_id);
    return 0;
}

int spdsvc_hw_tr471_is_tx_in_progress(int connindex)
{
    bdmf_boolean tr471_in_progress = 0;
    int err = 0;
    uint8_t hw_stream_idx = TR471_HW_STREAM_IDX(connindex);

    err = rdpa_tr471_spdsvc_is_tx_test_in_progress_get(spdsvc_hw_g.spdsvc_tr471_class[hw_stream_idx], &tr471_in_progress);
    return ( (!err && tr471_in_progress) ? 1 : 0 );
}

static void spdsvc_hw_tx_complete_callback(unsigned long param)
{
    spdsvc_hw_tr471_tx_complete_cb((int)param);
}

static int tr471_tx_isr_wrapper(int irq, void *priv)
{
    spdsvc_hw_t *hw = (spdsvc_hw_t *)priv;
    int completed, i;

    rdpa_rnr_int_disable(hw->intr_idx);
    rdpa_rnr_int_clear(hw->intr_idx);

    completed = tr471_spdsvc_tx_complete_check();
    if (!completed)
    {
        BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "TR-471 Tx test unsolicited intr\n");
    }
    else
    {
        for (i = 0; i < SPDSVC_TR471_MAX_HW_CONN; i++)
        {
            if (completed & (1 << i))
                spdsvc_hw_tx_complete_callback(i);
        }
    }

    rdpa_rnr_int_enable(hw->intr_idx);
    return BDMF_IRQ_HANDLED;
}

int __init spdsvc_hw_construct(void)
{
    int ret = 0;
    int i;
    bdmf_object_handle system_obj = NULL;

    rdpa_system_get(&system_obj);

    BDMF_MATTR_ALLOC(spdsvc_attrs, rdpa_spdsvc_drv());

    ret = rdpa_spdsvc_get(&spdsvc_hw_g.spdsvc_class);
    if (ret)
    {
        ret = bdmf_new_and_set(rdpa_spdsvc_drv(), NULL, spdsvc_attrs, &spdsvc_hw_g.spdsvc_class);
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa spdsvc_hw_g.spdsvc_class object does not exist and can't be created.\n");
            goto exit;
        }

        spdsvc_hw_g.spdsvc_class_created_here = 1;
    }

    __print("Speed Service Runner Layer Initialized\n");

    /* TODO -- remove chip define and replace with define about presense of RDPA_TR471_SPDSVC_OBJECT */
    {
        bdmf_index intr_idx;

        /* Allocate the one shared interrupt for all TR471 TX complete streams */
        ret = rdpa_system_rnr_irq_add(system_obj, &intr_idx, &(rdpa_rnr_irq_t){});
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "Unable to alloc interrupt for TR471 TX Complete.\n");
            goto exit;
        }
        ret = rdpa_system_rnr_irq_set(system_obj, intr_idx,
            &(rdpa_rnr_irq_t){ .isr = tr471_tx_isr_wrapper,
                                .priv = &spdsvc_hw_g,
                                .name = "tr471" });
        if (ret)
        {
            BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "Unable to connect interrupt for TR471 TX Complete.\n");
            rdpa_system_rnr_irq_delete(system_obj, intr_idx);
            goto exit;
        }
        spdsvc_hw_g.intr_idx = intr_idx;
        rdpa_rnr_int_enable((uint8_t)intr_idx);

        for (i = 0; i < SPDSVC_TR471_MAX_HW_CONN; i++)
        {
            BDMF_MATTR_ALLOC(tr471_spdsvc_attrs, rdpa_tr471_spdsvc_drv());
            rdpa_tr471_spdsvc_index_set(tr471_spdsvc_attrs, i);
            rdpa_tr471_spdsvc_tr471_intr_idx_set(tr471_spdsvc_attrs, (bdmf_number)intr_idx);
            ret = bdmf_new_and_set(rdpa_tr471_spdsvc_drv(), NULL, tr471_spdsvc_attrs,
                                   &spdsvc_hw_g.spdsvc_tr471_class[i]);
            BDMF_MATTR_FREE(tr471_spdsvc_attrs);
            if (ret)
            {
                BCM_LOG_ERROR(BCM_LOG_ID_PKTRUNNER, "rdpa spdsvc_hw_g.spdsvc_tr471_class object does not exist and can't be created.\n");
                goto exit;
            }
            spdsvc_hw_g.spdsvc_tr471_class_created_here = 1;
        }

    }

exit:
    BDMF_MATTR_FREE(spdsvc_attrs);
    bdmf_put(system_obj);

    if (ret)
        spdsvc_hw_destruct();

    return ret;
}

void __exit spdsvc_hw_destruct(void)
{
    int i;
    bdmf_object_handle system_obj = NULL;

    if (spdsvc_hw_g.intr_idx != BDMF_INDEX_UNASSIGNED)
    {
        rdpa_rnr_int_disable((uint8_t)spdsvc_hw_g.intr_idx);

        rdpa_system_get(&system_obj);
        rdpa_system_rnr_irq_delete(system_obj, spdsvc_hw_g.intr_idx);
        bdmf_put(system_obj);
        spdsvc_hw_g.intr_idx = BDMF_INDEX_UNASSIGNED;
    }


    if (spdsvc_hw_g.spdsvc_class)
    {
        if (spdsvc_hw_g.spdsvc_class_created_here)
        {
            bdmf_destroy(spdsvc_hw_g.spdsvc_class);

            spdsvc_hw_g.spdsvc_class_created_here = 0;
        }
        else
        {
            bdmf_put(spdsvc_hw_g.spdsvc_class);
        }
        spdsvc_hw_g.spdsvc_class = NULL;
    }

    /* Destroy object 0 last as it contains common properties for all */
    for (i = SPDSVC_TR471_MAX_HW_CONN - 1; i >= 0; i--)
    {
        if (spdsvc_hw_g.spdsvc_tr471_class[i])
        {
            if (spdsvc_hw_g.spdsvc_tr471_class_created_here)
            {
                bdmf_destroy(spdsvc_hw_g.spdsvc_tr471_class[i]);
            }
            else
            {
                bdmf_put(spdsvc_hw_g.spdsvc_tr471_class[i]);
            }
            spdsvc_hw_g.spdsvc_tr471_class[i] = NULL;
        }
    }


    spdsvc_hw_g.spdsvc_tr471_class_created_here = 0;
}
