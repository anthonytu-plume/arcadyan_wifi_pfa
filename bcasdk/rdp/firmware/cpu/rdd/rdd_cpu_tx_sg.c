/*
* <:copyright-BRCM:2022:proprietary:standard
* 
*    Copyright (c) 2022 Broadcom 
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

#include "rdd.h"
#include "rdd_cpu_tx_sg.h"
#include "rdp_drv_cntr.h"

#if defined(CONFIG_RUNNER_CPU_TX_FRAG_GATHER)

uint32_t  g_cpu_tx_abs_skb_counter = 0;
uint32_t  g_cpu_tx_abs_frag_skb_counter = 0;
uint32_t  g_cpu_tx_abs_non_frag_skb_counter = 0;
uint32_t  g_cpu_tx_abs_frag_skb_error_counter = 0;

void rdd_sg_context_get(SG_CONTEXT_ENTRY_STRUCT *sg_context_ptr, uint8_t task_index)
{
    if (task_index < 2)
    {
        RDD_SG_CONTEXT_ENTRY_NR_FRAGS_READ_G(sg_context_ptr->nr_frags, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_TOTAL_LEN_READ_G(sg_context_ptr->total_len, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_CSUM_SOP_READ_G(sg_context_ptr->csum_sop, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_CSUM_OFFSET_READ_G(sg_context_ptr->csum_offset, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_OFFLOAD_REQ_ID_MISMATCH_READ_G(sg_context_ptr->offload_req_id_mismatch, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_WAKEUP_REENABLE_READ_G(sg_context_ptr->wakeup_reenable, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_RX_FRAG_PACKETS_READ_G(sg_context_ptr->rx_frag_packets, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_TX_FRAG_PACKETS_READ_G(sg_context_ptr->tx_frag_packets, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_TX_FRAG_OCTETS_READ_G(sg_context_ptr->tx_frag_octets, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_DROPPED_PACKETS_READ_G(sg_context_ptr->dropped_packets, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_DROPPED_NO_FPM_READ_G(sg_context_ptr->dropped_no_fpm, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_DROPPED_NO_SBPM_READ_G(sg_context_ptr->dropped_no_sbpm, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_DROPPED_SRAM_COPY_FAILED_READ_G(sg_context_ptr->dropped_sram_copy_failed, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_DROPPED_INVALID_SG_DESC_READ_G(sg_context_ptr->dropped_invalid_sg_desc, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_DROPPED_INVALID_FRAG_LEN_READ_G(sg_context_ptr->dropped_invalid_frag_len, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_CONTEXT_ENTRY_DROPPED_CSUM_FAILED_READ_G(sg_context_ptr->dropped_csum_failed, RDD_SG_CONTEXT_TABLE_ADDRESS_ARR, task_index);
    }
#if defined(CONFIG_CPU_TX_MCORE)
    else
    {
        RDD_SG_CONTEXT_ENTRY_NR_FRAGS_READ_G(sg_context_ptr->nr_frags, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_TOTAL_LEN_READ_G(sg_context_ptr->total_len, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_CSUM_SOP_READ_G(sg_context_ptr->csum_sop, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_CSUM_OFFSET_READ_G(sg_context_ptr->csum_offset, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_OFFLOAD_REQ_ID_MISMATCH_READ_G(sg_context_ptr->offload_req_id_mismatch, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_WAKEUP_REENABLE_READ_G(sg_context_ptr->wakeup_reenable, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_RX_FRAG_PACKETS_READ_G(sg_context_ptr->rx_frag_packets, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_TX_FRAG_PACKETS_READ_G(sg_context_ptr->tx_frag_packets, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_TX_FRAG_OCTETS_READ_G(sg_context_ptr->tx_frag_octets, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_DROPPED_PACKETS_READ_G(sg_context_ptr->dropped_packets, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_DROPPED_NO_FPM_READ_G(sg_context_ptr->dropped_no_fpm, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_DROPPED_NO_SBPM_READ_G(sg_context_ptr->dropped_no_sbpm, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_DROPPED_SRAM_COPY_FAILED_READ_G(sg_context_ptr->dropped_sram_copy_failed, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_DROPPED_INVALID_SG_DESC_READ_G(sg_context_ptr->dropped_invalid_sg_desc, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_DROPPED_INVALID_FRAG_LEN_READ_G(sg_context_ptr->dropped_invalid_frag_len, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_CONTEXT_ENTRY_DROPPED_CSUM_FAILED_READ_G(sg_context_ptr->dropped_csum_failed, RDD_SG_CONTEXT_MCORE_TABLE_ADDRESS_ARR, 0);
    }
#endif
}

void rdd_sg_desc_get(SG_DESC_ENTRY_STRUCT *sg_desc_ptr, uint8_t task_index)
{
    uint32_t nr_frags;

    if (task_index < 2)
    {    
        RDD_SG_DESC_ENTRY_TOTAL_LEN_READ_G(sg_desc_ptr->total_len, RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_DESC_ENTRY_IS_ALLOCATED_READ_G(sg_desc_ptr->is_allocated, RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_DESC_ENTRY_NR_FRAGS_READ_G(sg_desc_ptr->nr_frags, RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_DESC_ENTRY_IS_CSUM_OFFLOAD_READ_G(sg_desc_ptr->is_csum_offload, RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_DESC_ENTRY_CSUM_SOP_READ_G(sg_desc_ptr->csum_sop, RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index);
        RDD_SG_DESC_ENTRY_CSUM_OFFSET_READ_G(sg_desc_ptr->csum_offset, RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index);
    
        for (nr_frags = 0; nr_frags < RUNNER_CPU_TX_MAX_SG_FRAGS; nr_frags++)
        {
            RDD_SG_DESC_ENTRY_FRAG_DATA_READ_G(sg_desc_ptr->frag_data[nr_frags*2], RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index, nr_frags);
            RDD_SG_DESC_ENTRY_FRAG_DATA_READ_G(sg_desc_ptr->frag_data[nr_frags*2+1], RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index, nr_frags);
            RDD_SG_DESC_ENTRY_FRAG_LEN_READ_G(sg_desc_ptr->frag_len[nr_frags], RDD_SG_DESC_TABLE_ADDRESS_ARR, task_index, nr_frags);
        }
    }
#if defined(CONFIG_CPU_TX_MCORE)
    else
    {
        RDD_SG_DESC_ENTRY_TOTAL_LEN_READ_G(sg_desc_ptr->total_len, RDD_SG_DESC_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_DESC_ENTRY_IS_ALLOCATED_READ_G(sg_desc_ptr->is_allocated, RDD_SG_DESC_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_DESC_ENTRY_NR_FRAGS_READ_G(sg_desc_ptr->nr_frags, RDD_SG_DESC_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_DESC_ENTRY_IS_CSUM_OFFLOAD_READ_G(sg_desc_ptr->is_csum_offload, RDD_SG_DESC_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_DESC_ENTRY_CSUM_SOP_READ_G(sg_desc_ptr->csum_sop, RDD_SG_DESC_MCORE_TABLE_ADDRESS_ARR, 0);
        RDD_SG_DESC_ENTRY_CSUM_OFFSET_READ_G(sg_desc_ptr->csum_offset, RDD_SG_DESC_MCORE_TABLE_ADDRESS_ARR, 0);
    }
#endif
}

int rdd_sg_debug_info_disp(bdmf_session_handle session)
{
    SG_CONTEXT_ENTRY_STRUCT sg_context = {};
    SG_DESC_ENTRY_STRUCT sg_desc = {};
    uint32_t i = 0, j, rnr_tx_frag_pkt = 0;

#if !defined(CPU_TX_SINGLE_TASK)
    for (i = 0; i < CPU_TX_TASK_NUMBER; i++)
#endif
    {
        rdd_sg_context_get(&sg_context, i);
        rnr_tx_frag_pkt += sg_context.tx_frag_packets;

        bdmf_session_print(session, "\n###### Runner cpu_tx_%d SG Counters #####\n", i);
        bdmf_session_print(session, "Rx sg frag packets           : %10u\n", (uint32_t) sg_context.rx_frag_packets);
        bdmf_session_print(session, "Tx sg frag packets           : %10u\n", (uint32_t) sg_context.tx_frag_packets);
        bdmf_session_print(session, "Tx sg frag octets            : %10u\n", (uint32_t) sg_context.tx_frag_octets);
        bdmf_session_print(session, "sg total dropped packets     : %10u\n", (uint32_t) sg_context.dropped_packets);
        bdmf_session_print(session, "dropped no SBPM buffer       : %10u\n", (uint32_t) sg_context.dropped_no_sbpm);
        bdmf_session_print(session, "dropped no FPM buffer        : %10u\n", (uint32_t) sg_context.dropped_no_fpm);
        bdmf_session_print(session, "dropped sram copy failed     : %10u\n", (uint32_t) sg_context.dropped_sram_copy_failed);
        bdmf_session_print(session, "dropped invalid sg_desc      : %10u\n", (uint32_t) sg_context.dropped_invalid_sg_desc);
        bdmf_session_print(session, "dropped invalid frag length  : %10u\n", (uint32_t) sg_context.dropped_invalid_frag_len);
        bdmf_session_print(session, "dropped csum offload failed  : %10u\n", (uint32_t) sg_context.dropped_csum_failed);

        bdmf_session_print(session, "\n###### Runner cpu_tx_%d SG Context #####\n", i);
        bdmf_session_print(session, "nr_frags            :   %8u  total_len       : %8u\n", sg_context.nr_frags, sg_context.total_len);
        bdmf_session_print(session, "csum_sop            :   %8u  csum_offset     : %8u\n", sg_context.csum_sop, sg_context.csum_offset);
        bdmf_session_print(session, "Offload_req_id      :   %8u  req_id_mismatch : %8u\n", sg_context.offload_req_id, sg_context.offload_req_id_mismatch);

        rdd_sg_desc_get(&sg_desc, i);

        bdmf_session_print(session, "\n###### Runner cpu_tx_%d SG Desc Context #####\n", i);
        bdmf_session_print(session, "is_allocated: %d total_len: %d, nr_frags: %d\n", sg_desc.is_allocated, sg_desc.total_len, sg_desc.nr_frags);
        bdmf_session_print(session, "is_csum_offload: %d csum_sop: %d, csum_offset: %d\n", sg_desc.is_csum_offload, sg_desc.csum_sop, sg_desc.csum_offset);

        for (j = 0; j < RUNNER_CPU_TX_MAX_SG_FRAGS; j++)
        {
            bdmf_session_print(session, "frag_%d: data 0x%04x %8x, len %u\n", j, sg_desc.frag_data[j*2+1], sg_desc.frag_data[j*2], sg_desc.frag_len[j]);
        }
    }

#ifndef RDP_SIM
    bdmf_session_print(session, "\n %d free SG_DESC entries out of total %d entries\n",
                                bdmf_runner_check_sg_desc_pool(), RUNNER_MAX_SG_DESC);
#endif

    bdmf_session_print(session, "###### Linux HOST SG Counters #####\n\n");
    bdmf_session_print(session, "CPU_TX total abs skb number  : %u\n", g_cpu_tx_abs_skb_counter);
    bdmf_session_print(session, "Sent abs non_sg skb number   : %u\n", g_cpu_tx_abs_non_frag_skb_counter);
    bdmf_session_print(session, "Sent abs frag skb/sg number  : %u\n", g_cpu_tx_abs_frag_skb_counter);
    bdmf_session_print(session, "frag skb error               : %u\n", g_cpu_tx_abs_frag_skb_error_counter);

    bdmf_session_print(session, "Frag/GSO skb segment ratio   : %u\n", rnr_tx_frag_pkt / g_cpu_tx_abs_frag_skb_counter);
    bdmf_session_print(session, "Fragment packet average len  : %u\n\n", sg_context.tx_frag_octets / sg_context.tx_frag_packets);

    return 0;
}
#endif /* CONFIG_RUNNER_SG */


#if defined(CONFIG_CPU_TX_MCORE)
extern uint32_t g_cpu_tx_mcore_off;
extern uint32_t cpu_ring_sel;
extern uint32_t cpu_tx_wkup_cnt, cpu_tx_mcore_wkup_cnt;

void rdd_rnr_cntr_get(RNR_COUNTER_REPLY_ENTRY_STRUCT *rnr_cntr_ptr, uint8_t task_index)
{
    if (task_index < 2)
    {
        RDD_RNR_COUNTER_REPLY_ENTRY_COUNTER_RT_VAL_READ_G(rnr_cntr_ptr->counter_rt_val, RDD_CPU_TX_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, task_index);
        RDD_RNR_COUNTER_REPLY_ENTRY_RNR_SYNC_CNT_VAL_READ_G(rnr_cntr_ptr->rnr_sync_cnt_val, RDD_CPU_TX_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, task_index);
        RDD_RNR_COUNTER_REPLY_ENTRY_RECV_TOTAL_PKT_READ_G(rnr_cntr_ptr->recv_total_pkt, RDD_CPU_TX_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, task_index);
        RDD_RNR_COUNTER_REPLY_ENTRY_SENT_TOTAL_PKT_READ_G(rnr_cntr_ptr->sent_total_pkt, RDD_CPU_TX_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, task_index);
    }
    else
    {
        RDD_RNR_COUNTER_REPLY_ENTRY_COUNTER_RT_VAL_READ_G(rnr_cntr_ptr->counter_rt_val, RDD_CPU_TX_MCORE_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, 0);
        RDD_RNR_COUNTER_REPLY_ENTRY_RNR_SYNC_CNT_VAL_READ_G(rnr_cntr_ptr->rnr_sync_cnt_val, RDD_CPU_TX_MCORE_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, 0);
        RDD_RNR_COUNTER_REPLY_ENTRY_RECV_TOTAL_PKT_READ_G(rnr_cntr_ptr->recv_total_pkt, RDD_CPU_TX_MCORE_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, 0);
        RDD_RNR_COUNTER_REPLY_ENTRY_SENT_TOTAL_PKT_READ_G(rnr_cntr_ptr->sent_total_pkt, RDD_CPU_TX_MCORE_RNR_CTR_REPLY_TABLE_ADDRESS_ARR, 0);
    }
}

int rdd_sync_cntr_display(bdmf_session_handle session)
{
    RNR_COUNTER_REPLY_ENTRY_STRUCT *rnr_cntr_ptr;    
    RNR_COUNTER_REPLY_ENTRY_STRUCT rnr_cntr = {};    
    uint32_t i = 0, idx;
    uint32_t total_pkt_sent = 0;
    uint32_t total_pkt_recv = 0;

    bdmf_session_print(session, "\n");
    rnr_cntr_ptr = &rnr_cntr;

    for (i = 0; i < CPU_TX_TASK_NUMBER; i++)
    {
        rdd_rnr_cntr_get(rnr_cntr_ptr, i);
        idx = rnr_cntr_ptr->rnr_sync_cnt_val;
        if (i < 2)
            bdmf_session_print(session, "C0_T%u: ", i); 
        else
            bdmf_session_print(session, "C1_T0: "); 
    
        bdmf_session_print(session, "cnt_val %u, idx %u, pkt_recv %u, pkt_sent %u, RT_cnt_val %u\n", idx, idx % 3, 
                             rnr_cntr_ptr->recv_total_pkt, rnr_cntr_ptr->sent_total_pkt, rnr_cntr_ptr->counter_rt_val);

        total_pkt_recv += rnr_cntr_ptr->recv_total_pkt;
        total_pkt_sent += rnr_cntr_ptr->sent_total_pkt;
    }    

    bdmf_session_print(session, "\ncpu_ring_sel: %u, cpu_tx_wakeup %u, mcore_wakeup %u\n", cpu_ring_sel, cpu_tx_wkup_cnt, cpu_tx_mcore_wkup_cnt);
    bdmf_session_print(session, "total_wakeup %u, mcore_wakeup*2 %u\n", cpu_tx_wkup_cnt + cpu_tx_mcore_wkup_cnt, cpu_tx_mcore_wkup_cnt * 2);
    bdmf_session_print(session, "total_pkt_recv %u, total_pkt_sent %u\n", total_pkt_recv, total_pkt_sent);
    return 0;
}

int rdd_sync_cntr_clear(bdmf_session_handle session)
{
    drv_cntr_counter_clr(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_CPU_TX_PKT_SYNC_CNT);
    cpu_ring_sel = 0;
    return 0;
}

int rdd_cpu_tx_mcore_cfg(bdmf_session_handle session, uint32_t enable)
{
    SYSTEM_CONFIGURATION_STRUCT *entry;

    /* reverse enable=0/1 logic, as config is mcore_off */
    enable = enable ? 0 : 1;

    /* runner cpu_tx core level control */
    entry = RDD_SYSTEM_CONFIGURATION_PTR(get_runner_idx(cpu_tx_runner_image));
    RDD_SYSTEM_CONFIGURATION_ENTRY_CPU_TX_MCORE_OFF_WRITE(enable, entry); 
    entry = RDD_SYSTEM_CONFIGURATION_PTR(get_runner_idx(cpu_tx_mcore_runner_image));
    RDD_SYSTEM_CONFIGURATION_ENTRY_CPU_TX_MCORE_OFF_WRITE(enable, entry); 

    /* rdpa driver layer control */
    g_cpu_tx_mcore_off = enable;
    return 0;
}

#endif /* CONFIG_CPU_TX_MCORE */

