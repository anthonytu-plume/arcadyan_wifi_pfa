/*
* <:copyright-BRCM:2024:proprietary:standard
*
*    Copyright (c) 2024 Broadcom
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


#include "rdd_defs.h"
#include "rdp_cpu_ring.h"
#include "rdp_mm.h"
#include "rdp_drv_score.h"
#include "rdd_init.h"
#include "rdp_drv_xpm.h"
#include "rdp_drv_qm.h"

ring_descriptor_t g_score_msg_ring_desc = {};
ring_descriptor_t g_qstat_ring_desc = {};
ring_descriptor_t g_bnl_ring_desc = {};


#define DWORD_ALIGN(size)  ((size + 7) & ~7)

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

/* Initialize SCORE ring in runnner */
static void rdp_drv_score_msg_ring_init(ring_descriptor_t  *descriptor, uint32_t *mem_arr, bdmf_phys_addr_t phy_addr)
{
    uint32_t addr_hi, addr_lo;
    bdmf_phys_addr_t intr_phy_addr;

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phy_addr);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_LOW_WRITE_G(addr_lo, mem_arr, 0);
    RDD_CPU_RING_DESCRIPTOR_BASE_ADDR_HIGH_WRITE_G((addr_hi & 0xff), mem_arr, 0);

    RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, mem_arr, 0);
    RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, mem_arr, 0);
    RDD_CPU_RING_DESCRIPTOR_DROP_COUNTER_WRITE_G(0, mem_arr, 0);
    RDD_CPU_RING_DESCRIPTOR_SIZE_OF_ENTRY_WRITE_G(
        descriptor->size_of_entry >> SCORE_RING_ENTRY_SIZE_4_RESOLUTION, mem_arr, 0);
    RDD_CPU_RING_DESCRIPTOR_NUMBER_OF_ENTRIES_WRITE_G(
        descriptor->num_of_entries >> SCORE_RING_SIZE_64_RESOLUTION, mem_arr, 0);

    intr_phy_addr = rdd_get_cpu_intc_addr(data_trace_runner_image);

    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, intr_phy_addr);

    RDD_DDR_ADDRESS_HIGH_WRITE_G((addr_hi & 0xff), RDD_SCORE_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);
    RDD_DDR_ADDRESS_LOW_WRITE_G(addr_lo, RDD_SCORE_INTERRUPT_ID_DDR_ADDR_ADDRESS_ARR, 0);
}

/* Creates SCORE rdpa ring and propagates ring descriptor to runnner */
int rdp_drv_score_ring_create(uint32_t ring_size, score_ring_type_t ring_type)
{
    ring_descriptor_t  *descriptor = NULL;
    bdmf_phys_addr_t phy_addr;
    uint32_t entry_size, ring_alloc_size;
    uint32_t *mem_arr = NULL;

    switch(ring_type)
    {
        case SCORE_MSG_RING:
            descriptor = &g_score_msg_ring_desc;
            entry_size = sizeof(SCORE_MSG_RING_ENTRY_STRUCT);
            mem_arr = RDD_SCORE_MSG_RING_DESCRIPTOR_TABLE_ADDRESS_ARR;
            break;

        case SCORE_QSTAT_RING:
            descriptor = &g_qstat_ring_desc;
            entry_size = sizeof(SCORE_QSTAT_RING_ENTRY_STRUCT);
            mem_arr = RDD_SCORE_QSTAT_RING_DESCRIPTOR_TABLE_ADDRESS_ARR;
            break;

        case SCORE_BNL_RING:
            descriptor = &g_bnl_ring_desc;
            entry_size = sizeof(SCORE_BNL_RING_ENTRY_STRUCT);
            mem_arr = RDD_SCORE_BNL_RING_DESCRIPTOR_TABLE_ADDRESS_ARR;
            break;

        default:
            BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: Unsupported ring type %d\n", ring_type);
    }


    if (entry_size % 4)
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: can't create SCORE ring type: %d with entry_size (%d) not multipy of 4\n", ring_type, entry_size);
    }

    if (!ring_size)
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: can't create SCORE ring type: %d with 0 size\n", ring_type);
    }

    /* for SCORE ring, it has to be power of 2 */
    if (((ring_size - 1) & ring_size) != 0)
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: can't create SCORE ring type %d with size (%d) that's not power of 2\n",
                       ring_type, ring_size);
    }

    /*set ring parameters*/
    descriptor->ring_id = ring_type;
    descriptor->num_of_entries = ring_size;
    descriptor->num_of_entries_mask = descriptor->num_of_entries - 1; /* used for fast modulus operation */
    descriptor->size_of_entry = entry_size;

    /*allocate ring descriptors - must be non-cacheable memory*/
    ring_alloc_size = (descriptor->size_of_entry * descriptor->num_of_entries);

    /* allocate 16bit for write_index */
    ring_alloc_size += DWORD_ALIGN(sizeof(descriptor->shadow_write_idx));

    descriptor->base = (void *)rdp_mm_aligned_alloc(ring_alloc_size, &phy_addr);
    if (descriptor->base == NULL)
    {
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "failed to allocate memory for SCORE msg ring\n");
    }

    descriptor->write_idx = (uint16_t *)descriptor->base;
    *descriptor->write_idx = 0;

    BDMF_TRACE_NOTE(
        "Done initializing SCORE Ring %d Base=%px num of entries= %d RDD Base=0x%lx descriptor=%px\n",
        descriptor->ring_id, descriptor->base, descriptor->num_of_entries, (unsigned long)phy_addr, descriptor);

    descriptor->shadow_read_idx = 0;
    descriptor->shadow_write_idx = 0;

    rdp_drv_score_msg_ring_init(descriptor, mem_arr, phy_addr);

    return BDMF_ERR_OK;
}

/* frees allocated ring and resets descriptor in SRAM */
int rdp_drv_score_ring_destroy(uint32_t ring_size, score_ring_type_t ring_type)
{
    ring_descriptor_t *descriptor = NULL;
    uint32_t ring_alloc_size;
    uint32_t *mem_arr = NULL;

    switch(ring_type)
    {
        case SCORE_MSG_RING:
            descriptor = &g_score_msg_ring_desc;
            mem_arr = RDD_SCORE_MSG_RING_DESCRIPTOR_TABLE_ADDRESS_ARR;
            break;

        case SCORE_QSTAT_RING:
            descriptor = &g_qstat_ring_desc;
            mem_arr = RDD_SCORE_QSTAT_RING_DESCRIPTOR_TABLE_ADDRESS_ARR;
            break;

        case SCORE_BNL_RING:
            descriptor = &g_bnl_ring_desc;
            mem_arr = RDD_SCORE_BNL_RING_DESCRIPTOR_TABLE_ADDRESS_ARR;
            break;

        default:
            BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: Unsupported ring type %d\n", ring_type);
    }

    if (!descriptor->base)
        return BDMF_ERR_ALREADY;

    ring_alloc_size = descriptor->size_of_entry * ring_size;
    ring_alloc_size += DWORD_ALIGN(sizeof(descriptor->shadow_write_idx));

    rdp_mm_aligned_free((void *)descriptor->base, ring_alloc_size);

    descriptor->shadow_read_idx = 0;
    descriptor->shadow_write_idx = 0;
    descriptor->ring_id = 0;
    descriptor->num_of_entries = 0;
    descriptor->num_of_entries_mask = 0;
    descriptor->size_of_entry   = 0;

    rdp_drv_score_msg_ring_init(descriptor, mem_arr, 0);

    descriptor->base = 0;

    return 0;
}


/* RDPA callback to return information about
*  next SCORE message
*/
int rdp_drv_score_msg_info_get(rdpa_score_data_t *score_msg_info)
{
    /* Read entry from SCORE ring and fill rdpa_score_data_t structure */
    int rc = BDMF_ERR_OK;

    ring_descriptor_t *descriptor = &g_score_msg_ring_desc;

    SCORE_MSG_RING_ENTRY_STRUCT *entry_ptr;

    if (descriptor->shadow_read_idx == descriptor->shadow_write_idx)
    {
        descriptor->shadow_write_idx = __swap2bytes(*(descriptor->write_idx));
        /* ring entries must be read only after the FW write index: the entry address does not depend
         * on it, so without a barrier the CPU may load a stale entry (also on non-cacheable memory) */
        DMA_RMB();
    }

    RDD_BTRACE("read_ptr=%d, write_ptr=%d\n", descriptor->shadow_read_idx,
        descriptor->shadow_write_idx);

    if (descriptor->shadow_read_idx != descriptor->shadow_write_idx)
    {
        /* First 16 bits of the ring are used for the write index. The rest of the memory is for the ring entries */
        entry_ptr = (SCORE_MSG_RING_ENTRY_STRUCT *)((uint8_t *)descriptor->base +
            DWORD_ALIGN(sizeof(descriptor->shadow_write_idx)) + descriptor->shadow_read_idx*descriptor->size_of_entry);

        RDD_SCORE_MSG_RING_ENTRY_PENDING_MSG_BITMASK_READ_DDR_H(score_msg_info->pending_msg_bitmask, entry_ptr);
        RDD_SCORE_MSG_RING_ENTRY_IRQ_CNT_READ_DDR_H(score_msg_info->irq_cnt, entry_ptr);

        rc = BDMF_ERR_OK;

        descriptor->shadow_read_idx++;
        /* num_of_entries should be power of 2 */
        descriptor->shadow_read_idx &= descriptor->num_of_entries_mask;

        /* Update read index for FW */
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_SCORE_MSG_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
    }
    else
    {
        rc = BDMF_ERR_NO_MORE;
    }

    return rc;
}

int rdp_drv_score_qstat_info_get(rdpa_qstat_data_t *score_qstat_info)
{
    /* Read entry from QSTAT ring and fill rdpa_qstat_data_t structure */
    int rc = BDMF_ERR_OK;
    ring_descriptor_t *descriptor = &g_qstat_ring_desc;
    SCORE_QSTAT_RING_ENTRY_STRUCT *entry_ptr;
    uint8_t qstat_source_type;
    uint16_t time_egress_128us, latency_128us;

    memset(score_qstat_info, 0, sizeof(rdpa_qstat_data_t));

    if (descriptor->shadow_read_idx == descriptor->shadow_write_idx)
    {
        descriptor->shadow_write_idx = __swap2bytes(*(descriptor->write_idx));
        /* ring entries must be read only after the FW write index: the entry address does not depend
         * on it, so without a barrier the CPU may load a stale entry (also on non-cacheable memory) */
        DMA_RMB();
    }

    RDD_BTRACE("read_ptr=%d, write_ptr=%d\n", descriptor->shadow_read_idx,
        descriptor->shadow_write_idx);

    if (descriptor->shadow_read_idx != descriptor->shadow_write_idx)
    {
        /* First 16 bits of the ring are used for the write index. The rest of the memory is for the ring entries */
        entry_ptr = (SCORE_QSTAT_RING_ENTRY_STRUCT *)((uint8_t *)descriptor->base +
            DWORD_ALIGN(sizeof(descriptor->shadow_write_idx)) + descriptor->shadow_read_idx*descriptor->size_of_entry);

        RDD_SCORE_QSTAT_RING_ENTRY_TS_READ_DDR_H(score_qstat_info->timestamp, entry_ptr);

        time_egress_128us = (uint16_t)(score_qstat_info->timestamp >> QSTAT_INGRESS_TS_SHIFT);

        RDD_SCORE_QSTAT_RING_ENTRY_STREAM_KEY_READ_DDR_H(score_qstat_info->score_stream_key, entry_ptr);
        RDD_SCORE_QSTAT_RING_ENTRY_TYPE_READ_DDR_H(qstat_source_type, entry_ptr);

        if (qstat_source_type == QSTAT_SOURCE_INGRESS_TS)
        {
            score_qstat_info->type = QSTAT_TYPE_INGRESS_TS_INFO;

            RDD_SCORE_QSTAT_RING_ENTRY_LENGTH_READ_DDR_H(score_qstat_info->packet_len, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_REPORTS_DROPPED_READ_DDR_H(score_qstat_info->packets_dropped, entry_ptr);
        }
        else if (qstat_source_type == QSTAT_SOURCE_WIRED)
        {
            score_qstat_info->type = QSTAT_TYPE_WIRED_INFO;
            RDD_SCORE_QSTAT_RING_ENTRY_QM_QUEUE_READ_DDR_H(score_qstat_info->wired.qm_queue, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_WIRED_LATENCY_READ_DDR_H(score_qstat_info->wired.pkt_latency, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_PACKET_LENGTH_READ_DDR_H(score_qstat_info->wired.pkt_length, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_CQ_REMARK_READ_DDR_H(score_qstat_info->wired.cq_latency_remark, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_LQ_REMARK_READ_DDR_H(score_qstat_info->wired.lq_latency_remark, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_AQM_DROP_READ_DDR_H(score_qstat_info->wired.aqm_drop, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_LAQM_READ_DDR_H(score_qstat_info->wired.lq, entry_ptr);

            /*calculate and move to 128us format to common processing in the driver */
            if (!score_qstat_info->wired.lq)
            {
                /* non-LQ is in 1.024ms units */
                latency_128us = score_qstat_info->wired.pkt_latency << 3;
            }
            else
            {
                /* LQ is already in 128us units */
                latency_128us = score_qstat_info->wired.pkt_latency;
            }
            score_qstat_info->ts_ingress = time_egress_128us - latency_128us;
            score_qstat_info->ts_egress = time_egress_128us;

            /* FW packet count is zero-based */
            RDD_SCORE_QSTAT_RING_ENTRY_NUM_PACKETS_READ_DDR_H(score_qstat_info->wired.pkt_count, entry_ptr);
            score_qstat_info->wired.pkt_count++;
        }
        else /* WLAN_DHD (NIC not possible here) */
        {
            uint32_t qstat_id_latency;

            score_qstat_info->type = QSTAT_TYPE_WLAN_DHD_INFO;

            RDD_SCORE_QSTAT_RING_ENTRY_QSTAT_ID_LATENCY_READ_DDR_H(qstat_id_latency, entry_ptr);
            score_qstat_info->wlan_dhd.radio_idx = RDD_SCORE_QSTAT_RING_ENTRY_RADIO_IDX_L_READ(qstat_id_latency);
            score_qstat_info->wlan_dhd.fr_idx = RDD_SCORE_QSTAT_RING_ENTRY_FR_IDX_L_READ(qstat_id_latency);
            score_qstat_info->wlan_dhd.pkt_latency = RDD_SCORE_QSTAT_RING_ENTRY_PKT_LATENCY_L_READ(qstat_id_latency);

            RDD_SCORE_QSTAT_RING_ENTRY_BQ_LATENCY_READ_DDR_H(score_qstat_info->wlan_dhd.bq_latency, entry_ptr);
            RDD_SCORE_QSTAT_RING_ENTRY_BQ_AMOUNT_READ_DDR_H(score_qstat_info->wlan_dhd.bq_amount, entry_ptr);

            /*DHD is in 128us units */
            score_qstat_info->ts_ingress = time_egress_128us - score_qstat_info->wlan_dhd.pkt_latency;
            score_qstat_info->ts_egress = time_egress_128us;
        }

        rc = BDMF_ERR_OK;

        descriptor->shadow_read_idx++;
        /* num_of_entries should be power of 2 */
        descriptor->shadow_read_idx &= descriptor->num_of_entries_mask;

        /* Update read index for FW */
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_SCORE_QSTAT_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
    }
    else
    {
        rc = BDMF_ERR_NO_MORE;
    }

    return rc;
}

int rdp_drv_score_bnl_info_get(rdpa_bnl_data_t *bnl_info)
{
    /* Read entry from BNL ring and fill rdpa_bnl_data_t structure */
    int rc = BDMF_ERR_OK;
    ring_descriptor_t *descriptor = &g_bnl_ring_desc;
    SCORE_REPORT_HEADER_STRUCT *score_report_ptr;
    score_stream_key_t stream_key;
    BNL_DATA_ENTRY_STRUCT *entry_ptr;

    if (descriptor->shadow_read_idx == descriptor->shadow_write_idx)
    {
        descriptor->shadow_write_idx = __swap2bytes(*(descriptor->write_idx));
        /* ring entries must be read only after the FW write index: the entry address does not depend
         * on it, so without a barrier the CPU may load a stale entry (also on non-cacheable memory) */
        DMA_RMB();
    }

    RDD_BTRACE("read_ptr=%d, write_ptr=%d\n", descriptor->shadow_read_idx,
        descriptor->shadow_write_idx);

    if (descriptor->shadow_read_idx != descriptor->shadow_write_idx)
    {
        /* First 16 bits of the ring are used for the write index. The rest of the memory is for the ring entries */
        score_report_ptr = (SCORE_REPORT_HEADER_STRUCT *)((uint8_t *)descriptor->base +
            DWORD_ALIGN(sizeof(descriptor->shadow_write_idx)) + descriptor->shadow_read_idx*descriptor->size_of_entry);
        entry_ptr = (BNL_DATA_ENTRY_STRUCT *)((uint8_t *)score_report_ptr + sizeof(SCORE_REPORT_HEADER_STRUCT));

        RDD_SCORE_REPORT_HEADER_STREAM_KEY_READ_DDR_H(stream_key.val, score_report_ptr);
        bnl_info->score_stream_dir = stream_key.direction;
        bnl_info->score_stream_incarn = stream_key.incarn;
        bnl_info->score_stream_idx = stream_key.idx;
        RDD_SCORE_REPORT_HEADER_TIMESTAMP_READ_DDR_H(bnl_info->timestamp, score_report_ptr);

        RDD_BNL_DATA_ENTRY_PROTOCOL_IS_TCP_READ_DDR_H(bnl_info->protocol_is_tcp, entry_ptr);
        RDD_BNL_DATA_ENTRY_TCP_PURE_ACK_READ_DDR_H(bnl_info->tcp_pure_ack, entry_ptr);
        RDD_BNL_DATA_ENTRY_UDP_SPIN_BIT_READ_DDR_H(bnl_info->udp_spin_bit, entry_ptr);
        RDD_BNL_DATA_ENTRY_TCP_SEQ_READ_DDR_H(bnl_info->tcp_seq, entry_ptr);
        RDD_BNL_DATA_ENTRY_TCP_ACK_READ_DDR_H(bnl_info->tcp_ack, entry_ptr);
        RDD_BNL_DATA_ENTRY_TCP_TSVAL_READ_DDR_H(bnl_info->tcp_tsval, entry_ptr);
        RDD_BNL_DATA_ENTRY_TCP_TSECR_READ_DDR_H(bnl_info->tcp_tsecr, entry_ptr);

        rc = BDMF_ERR_OK;

        descriptor->shadow_read_idx++;
        /* num_of_entries should be power of 2 */
        descriptor->shadow_read_idx &= descriptor->num_of_entries_mask;

        /* Update read index for FW */
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_SCORE_BNL_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, 0);
    }
    else
    {
        rc = BDMF_ERR_NO_MORE;
    }

    return rc;
}

