/*
* <:copyright-BRCM:2014:proprietary:standard
*
*    Copyright (c) 2014 Broadcom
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
 *
*/

#include "rdd_defs.h"
#include "rdp_drv_dhd.h"
#include "rdp_drv_fwspc.h"
#include "rdd_init.h"
#include "data_path_init.h"

#ifdef FWSPC_SUPPORT

/*#define FWSPC_DEBUG*/

extern rdd_dhd_complete_ring_priv_t g_dhd_complete_priv[RDPA_MAX_DHD_OFFL_RADIOS];
extern bool rdpa_cpu_buffer_is_hw_buffer(void *buffer_ptr);

/* FWSPC per-radio SPC rings, indexed [ring_type - rdpa_dhd_cpu_fwspc_in_req][radio] */
ring_descriptor_t g_dhd_fwspc_ring_desc[RDPA_DHD_FWSPC_RINGS_PER_RADIO][RDPA_MAX_DHD_OFFL_RADIOS] = {};

static uint32_t rdp_drv_dhd_fwspc_in_ring_full_counter[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static uint32_t rdp_drv_dhd_fwspc_out_ring_full_counter[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static uint32_t rdp_drv_dhd_fwspc_in_blocked_counter[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static uint32_t rdp_drv_dhd_fwspc_out_blocked_counter[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static uint32_t g_dhd_fwspc_debug_mode[RDPA_MAX_DHD_OFFL_RADIOS] = {};

ring_descriptor_t *rdp_drv_dhd_fwspc_ring_desc(rdpa_dhd_ring_type_t ring_type, uint32_t radio_idx)
{
    /* 4 consequent ring types */
    return &g_dhd_fwspc_ring_desc[ring_type - rdpa_dhd_cpu_fwspc_in_req][radio_idx];
}

/* ======================================================================================
 * --- FWSPC debug-mode host-side message/WKB validator ---------------------------------
 *
 * fwspc_debug_mode (runtime, default off - walks
 * an outgoing SPC_IN/SPC_OUT request the same way the Runner firmware will, checking every
 * field/pointer before the message is handed off, and blocks (instead of sending) anything
 * that looks wrong.
 */

#define RDP_DRV_DHD_FWSPC_ASSIST_KNOWN_MASK (RDPA_FWSPC_ASSIST_AUDIT | RDPA_FWSPC_ASSIST_ETYPE | \
    RDPA_FWSPC_ASSIST_AGGR | RDPA_FWSPC_ASSIST_PVMAP | RDPA_FWSPC_ASSIST_STATS | RDPA_FWSPC_ASSIST_CPU_FORMAT)


#define RDP_DRV_DHD_FWSPC_MAX_CHAIN          64

/* link/next/pktlist_head|tail_paddr: host-domain VA, pv64-encoded (low 2 bits are an
 * encoding tag, not part of the address) - clear them; no p2v (that's Runner-only). */
static inline void *rdp_drv_dhd_fwspc_pv64_to_va(uint32_t low, uint32_t high)
{
    uint64_t va = ((uint64_t)high << 32) | (low & ~(uint32_t)FWSPC_PV64_WKB_LO2_MASK);

    return (void *)(uintptr_t)va;
}

/* frag_data[]/wkb::data: same host-native VA storage as the pv64 fields, no tag to mask. */
static inline void *rdp_drv_dhd_fwspc_plain_to_va(uint32_t low, uint32_t high)
{
    uint64_t va = ((uint64_t)high << 32) | low;

    return (void *)(uintptr_t)va;
}

/* Raw dump of the 32B message, word-by-word, exactly as it sits in host memory - no
 * interpretation. Called whenever a message-level check fails, alongside a dump of
 * every field the validator decoded from it. */
static void rdp_drv_dhd_fwspc_debug_dump_msg(uint32_t radio_idx, const char *what, const rdpa_fwspc_msg_t *msg)
{
    BDMF_TRACE_ERR("FWSPC debug: radio %u %s msg raw bytes:"
        " w0=%08x w1=%08x w2=%08x w3=%08x w4=%08x w5=%08x w6=%08x w7=%08x\n",
        radio_idx, what,
        msg->word[0], msg->word[1], msg->word[2], msg->word[3],
        msg->word[4], msg->word[5], msg->word[6], msg->word[7]);
}

static void rdp_drv_dhd_fwspc_debug_dump_in_req_fields(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg,
    uint32_t trans_cmd, uint32_t fifo_depth, uint32_t fifo_wi_index, uint32_t sdu_threshold,
    uint32_t assist_enables, uint32_t max_sdu_num, uint32_t max_pdu_length, uint32_t pdu_bound,
    uint32_t fifo_base_paddr_low, uint32_t fifo_base_paddr_high)
{
    rdp_drv_dhd_fwspc_debug_dump_msg(radio_idx, "IN_REQ", msg);
    BDMF_TRACE_ERR("FWSPC debug: radio %u IN_REQ fields as read: trans_cmd=%u fifo_depth=%u "
        "fifo_wi_index=%u sdu_threshold=%u assist_enables=0x%x max_sdu_num=%u max_pdu_length=%u "
        "pdu_bound=%u fifo_base_paddr=0x%08x%08x\n",
        radio_idx, trans_cmd, fifo_depth, fifo_wi_index, sdu_threshold, assist_enables,
        max_sdu_num, max_pdu_length, pdu_bound, fifo_base_paddr_high, fifo_base_paddr_low);
}

/* IN_REQ (SPC_IN/TxPost) validation - mirrors fwspc_in_process_request()'s WI walk. */
static int rdp_drv_dhd_fwspc_debug_validate_in_req(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
    DHD_TX_POST_DESCRIPTOR_HWSPC_STRUCT *fifo_va;
    uint64_t fifo_base_pa, p2v_offset;
    uint32_t fifo_depth, fifo_wi_index, sdu_threshold, assist_enables;
    uint32_t max_sdu_num, max_pdu_length, pdu_bound;
    uint32_t fifo_base_paddr_low, fifo_base_paddr_high;
    uint32_t trans_cmd, wi_idx, wi_cnt;
    uint16_t raw16;
    uint32_t raw32;
    const char *err = NULL;

    /* Read every message-level field up front, before any check, so that whichever
     * check fails first, the diagnostic dump below always has everything decoded. */
    RDD_DHD_FWSPC_IN_REQ_TRANS_CMD_READ_DDR_H(trans_cmd, msg);
    RDD_DHD_FWSPC_IN_REQ_FIFO_DEPTH_READ_DDR_H(raw16, msg);      fifo_depth     = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_REQ_FIFO_WI_INDEX_READ_DDR_H(raw16, msg);   fifo_wi_index  = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_REQ_SDU_THRESHOLD_READ_DDR_H(raw16, msg);   sdu_threshold  = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_REQ_ASSIST_ENABLES_READ_DDR_H(raw16, msg);  assist_enables = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_REQ_MAX_PDU_LENGTH_READ_DDR_H(raw16, msg);  max_pdu_length = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_REQ_PDU_BOUND_READ_DDR_H(raw16, msg);       pdu_bound      = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_REQ_MAX_SDU_NUM_READ_DDR_H(max_sdu_num, msg);   /* bitfield, no swap */
    RDD_DHD_FWSPC_IN_REQ_FIFO_BASE_PADDR_LOW_READ_DDR_H(raw32, msg);   fifo_base_paddr_low  = __swap4bytes(raw32);
    RDD_DHD_FWSPC_IN_REQ_FIFO_BASE_PADDR_HIGH_READ_DDR_H(raw32, msg);  fifo_base_paddr_high = __swap4bytes(raw32);

    if (trans_cmd != FWSPC_TRANS_CMD_TXPOST)
    {
        err = "trans_cmd != TXPOST";
        goto fail;
    }
    if (fifo_depth == 0 || (fifo_depth & (fifo_depth - 1)) != 0)
    {
        err = "fifo_depth not a nonzero power of 2";
        goto fail;
    }
    if (fifo_wi_index >= fifo_depth)
    {
        err = "fifo_wi_index >= fifo_depth";
        goto fail;
    }
    if (sdu_threshold == 0 || max_sdu_num == 0 || max_pdu_length == 0 || pdu_bound == 0)
    {
        err = "zero sdu_threshold/max_sdu_num/max_pdu_length/pdu_bound";
        goto fail;
    }
    if (assist_enables & ~(uint32_t)RDP_DRV_DHD_FWSPC_ASSIST_KNOWN_MASK)
    {
        err = "assist_enables has unknown bits";
        goto fail;
    }

    /* fifo_base_paddr is flow-ring memory */
    fifo_base_pa = ((uint64_t)fifo_base_paddr_high << 32) | fifo_base_paddr_low;
    fifo_va = (DHD_TX_POST_DESCRIPTOR_HWSPC_STRUCT *)RDD_PHYS_TO_VIRT(fifo_base_pa);
    if (!fifo_va || ((uintptr_t)fifo_va & 0x7) != 0)   /* DHD_TX_POST_DESCRIPTOR_HWSPC_STRUCT is aligned(8) */
    {
        err = "fifo_base_paddr decodes to invalid/misaligned VA";
        goto fail;
    }

    p2v_offset = (uint64_t)(uintptr_t)p_dpi_cfg->rdp_ddr_pkt_base_virt -
        (uint64_t)p_dpi_cfg->rdp_ddr_pkt_base_phys;

    wi_idx = fifo_wi_index;
    for (wi_cnt = 0; wi_cnt < sdu_threshold; wi_cnt++)
    {
        void *wi = &fifo_va[wi_idx];
        void *pyld_va;
        uint64_t data_buf_pa;
        uint32_t data_len, pyld_off, data_buf_addr_low, data_buf_addr_high;

        wi_idx = (wi_idx + 1) & (fifo_depth - 1);

        /* wi is dongle-DMA'd flow-ring memory (non-coherent)  */
        bdmf_dcache_inv((unsigned long)wi, sizeof(DHD_TX_POST_DESCRIPTOR_HWSPC_STRUCT));
        RMB();

        RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_DATA_LEN_READ_DDR_H(raw16, wi);             data_len = __swap2bytes(raw16);
        RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_DATA_BUF_PYLD_OFFSET_READ_DDR_H(raw16, wi); pyld_off = __swap2bytes(raw16);
        RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_LOW_READ_DDR_H(raw32, wi);    data_buf_addr_low  = __swap4bytes(raw32);
        RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_HIGH_READ_DDR_H(raw32, wi);   data_buf_addr_high = __swap4bytes(raw32);
        data_buf_pa = ((uint64_t)data_buf_addr_high << 32) | data_buf_addr_low;
        pyld_va = (void *)(uintptr_t)(data_buf_pa + pyld_off + p2v_offset);

        if (data_len && !rdpa_cpu_buffer_is_hw_buffer(pyld_va))
        {
            BDMF_TRACE_ERR("FWSPC debug: radio %u IN_REQ WI#%u data buffer VA %p len %u not a "
                "valid FPM buffer\n", radio_idx, wi_cnt, pyld_va, data_len);
            goto dump_and_fail;
        }
    }

    return BDMF_ERR_OK;

fail:
    BDMF_TRACE_ERR("FWSPC debug: radio %u IN_REQ message-level check failed: %s\n", radio_idx, err);

dump_and_fail:
    rdp_drv_dhd_fwspc_debug_dump_in_req_fields(radio_idx, msg, trans_cmd, fifo_depth, fifo_wi_index,
        sdu_threshold, assist_enables, max_sdu_num, max_pdu_length, pdu_bound,
        fifo_base_paddr_low, fifo_base_paddr_high);
    return BDMF_ERR_PARM;
}

/* Completion-ring bound/overflow check for one OUT_REQ, shared by TXCPLE/RXCPLE. */
static int rdp_drv_dhd_fwspc_debug_check_cmpl_ring(uint32_t radio_idx, uint32_t is_tx,
    uint32_t fifo_wr_idx, uint32_t total_entries)
{
    rdd_dhd_complete_ring_priv_t *priv = &g_dhd_complete_priv[radio_idx];
    uint32_t ring_size = is_tx ? priv->tx_cmpl_ring_size : priv->rx_cmpl_ring_size;
    uint16_t *rd_idx_addr = is_tx ? priv->tx_rd_idx_addr : priv->rx_rd_idx_addr;
    uint32_t rd_idx, occupied, free;

    if (ring_size == 0)
        return BDMF_ERR_OK;   /* completion ring not wired yet - nothing to check */

    if (fifo_wr_idx >= ring_size || total_entries >= ring_size)
    {
        BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ fifo_wr_idx %u/total_entries %u vs "
            "%s_cmpl ring_size %u\n", radio_idx, fifo_wr_idx, total_entries, is_tx ? "tx" : "rx", ring_size);
        return BDMF_ERR_PARM;
    }

    /* Invalidate to read the dongle-updated value from DDR (non-coherent), same
     * convention as rdp_drv_dhd_rx_post_uninit()'s rd_idx_addr read. */
    bdmf_dcache_inv((unsigned long)rd_idx_addr, sizeof(uint16_t));
    RMB();
    rd_idx = *rd_idx_addr;

    occupied = (fifo_wr_idx - rd_idx) & (ring_size - 1);
    free = ring_size - 1 - occupied;

    if (total_entries > free)
    {
        BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ would overflow %s_cmpl ring "
            "(wr=%u rd=%u size=%u entries=%u)\n", radio_idx, is_tx ? "tx" : "rx",
            fifo_wr_idx, rd_idx, ring_size, total_entries);
        return BDMF_ERR_PARM;
    }

    return BDMF_ERR_OK;
}

/* WKB frag_len[]/frag_data[] are arrays and have no working indexed _READ_DDR_H macro  */
#define RDP_DRV_DHD_FWSPC_WKB_FRAG_LEN_BASE   48   /* frag_len[i]:  base + i*2 */
#define RDP_DRV_DHD_FWSPC_WKB_FRAG_DATA_BASE  64   /* frag_data[i]: base + i*4 */

/* Dump one WKB's raw bytes (first 32B header) plus every decoded header field */
static void rdp_drv_dhd_fwspc_debug_dump_wkb(uint32_t radio_idx, const void *wkb_va)
{
    const uint32_t *w32 = (const uint32_t *)wkb_va;
    uint32_t next_low, next_high, link_low, link_high, data_low, data_high;
    uint32_t prio, subunit, flags, frag_flags, frag_num;
    uint16_t len, frag_totlen;
    uint32_t raw32;
    uint16_t raw16;

    if (!wkb_va)
    {
        BDMF_TRACE_ERR("FWSPC debug: radio %u WKB dump skipped, VA is NULL\n", radio_idx);
        return;
    }

    BDMF_TRACE_ERR("FWSPC debug: radio %u WKB %p raw bytes[0..7]:"
        " w0=%08x w1=%08x w2=%08x w3=%08x w4=%08x w5=%08x w6=%08x w7=%08x\n",
        radio_idx, wkb_va, w32[0], w32[1], w32[2], w32[3], w32[4], w32[5], w32[6], w32[7]);

    RDD_DHD_WKB_NEXT_LOW_READ_DDR_H(raw32, wkb_va);  next_low  = __swap4bytes(raw32);
    RDD_DHD_WKB_NEXT_HIGH_READ_DDR_H(raw32, wkb_va); next_high = __swap4bytes(raw32);
    RDD_DHD_WKB_LINK_LOW_READ_DDR_H(raw32, wkb_va);  link_low  = __swap4bytes(raw32);
    RDD_DHD_WKB_LINK_HIGH_READ_DDR_H(raw32, wkb_va); link_high = __swap4bytes(raw32);
    RDD_DHD_WKB_DATA_LOW_READ_DDR_H(raw32, wkb_va);  data_low  = __swap4bytes(raw32);
    RDD_DHD_WKB_DATA_HIGH_READ_DDR_H(raw32, wkb_va); data_high = __swap4bytes(raw32);
    RDD_DHD_WKB_PRIO_READ_DDR_H(prio, wkb_va);          /* bitfield, no swap */
    RDD_DHD_WKB_SUBUNIT_READ_DDR_H(subunit, wkb_va);    /* bitfield, no swap */
    RDD_DHD_WKB_FLAGS_READ_DDR_H(flags, wkb_va);        /* single byte, no swap */
    RDD_DHD_WKB_LEN_READ_DDR_H(raw16, wkb_va);          len = __swap2bytes(raw16);
    RDD_DHD_WKB_FRAG_FLAGS_READ_DDR_H(frag_flags, wkb_va);  /* single byte, no swap */
    RDD_DHD_WKB_FRAG_NUM_READ_DDR_H(frag_num, wkb_va);      /* single byte, no swap */
    RDD_DHD_WKB_FRAG_TOTLEN_READ_DDR_H(raw16, wkb_va);  frag_totlen = __swap2bytes(raw16);

    BDMF_TRACE_ERR("FWSPC debug: radio %u WKB %p fields: next=0x%08x%08x link=0x%08x%08x "
        "data=0x%08x%08x prio=%u subunit=%u flags=0x%x len=%u frag_flags=0x%x frag_num=%u "
        "frag_totlen=%u\n", radio_idx, wkb_va, next_high, next_low, link_high, link_low,
        data_high, data_low, prio, subunit, flags, len, frag_flags, frag_num, frag_totlen);
}

static void rdp_drv_dhd_fwspc_debug_dump_out_req_fields(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg,
    uint32_t trans_cmd, uint32_t pdu_count, uint32_t assist_enables, uint32_t fifo_wr_idx,
    uint32_t pktlist_head_paddr_low, uint32_t pktlist_head_paddr_high)
{
    rdp_drv_dhd_fwspc_debug_dump_msg(radio_idx, "OUT_REQ", msg);
    BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ fields as read: trans_cmd=%u pdu_count=%u "
        "assist_enables=0x%x fifo_wr_idx=%u pktlist_head_paddr=0x%08x%08x\n",
        radio_idx, trans_cmd, pdu_count, assist_enables, fifo_wr_idx,
        pktlist_head_paddr_high, pktlist_head_paddr_low);
}

/* OUT_REQ (SPC_OUT/TxCPLE+RxCPLE) validation - mirrors fwspc_out_process_request()'s
 * LDR/FTE walk. */
static int rdp_drv_dhd_fwspc_debug_validate_out_req(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
    void *visited[RDP_DRV_DHD_FWSPC_MAX_CHAIN];
    uint32_t visited_cnt = 0, total_entries = 0;
    uint32_t pdu_count, assist_enables, cpu_format, fifo_wr_idx;
    uint32_t pktlist_head_paddr_low, pktlist_head_paddr_high;
    uint32_t trans_cmd, is_tx;
    void *ldr_va;
    uint32_t ldr_ix;
    uint16_t raw16;
    uint32_t raw32;
    int rc;
    const char *err = NULL;

    /* Read every message-level field up front, before any check, so that whichever
     * check fails first, the diagnostic dump below always has everything decoded. */
    RDD_DHD_FWSPC_OUT_REQ_TRANS_CMD_READ_DDR_H(trans_cmd, msg);
    RDD_DHD_FWSPC_OUT_REQ_PDU_COUNT_READ_DDR_H(raw16, msg);      pdu_count      = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_REQ_ASSIST_ENABLES_READ_DDR_H(raw16, msg); assist_enables = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_REQ_FIFO_WR_IDX_READ_DDR_H(raw16, msg);    fifo_wr_idx    = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_REQ_PKTLIST_HEAD_PADDR_LOW_READ_DDR_H(raw32, msg);   pktlist_head_paddr_low  = __swap4bytes(raw32);
    RDD_DHD_FWSPC_OUT_REQ_PKTLIST_HEAD_PADDR_HIGH_READ_DDR_H(raw32, msg);  pktlist_head_paddr_high = __swap4bytes(raw32);
    cpu_format = assist_enables & RDPA_FWSPC_ASSIST_CPU_FORMAT;

    if (trans_cmd != FWSPC_TRANS_CMD_TXCPLE && trans_cmd != FWSPC_TRANS_CMD_RXCPLE)
    {
        err = "trans_cmd not TXCPLE/RXCPLE";
        goto fail;
    }
    is_tx = (trans_cmd == FWSPC_TRANS_CMD_TXCPLE);

    if (pdu_count == 0 || pdu_count > RDP_DRV_DHD_FWSPC_MAX_CHAIN)
    {
        err = "pdu_count out of range";
        goto fail;
    }
    if (assist_enables & ~(uint32_t)RDP_DRV_DHD_FWSPC_ASSIST_KNOWN_MASK)
    {
        err = "assist_enables has unknown bits";
        goto fail;
    }

    ldr_va = rdp_drv_dhd_fwspc_pv64_to_va(pktlist_head_paddr_low, pktlist_head_paddr_high);

    for (ldr_ix = 0; ldr_ix < pdu_count; ldr_ix++)
    {
        uint32_t next_low = 0, next_high = 0, ldr_link_low = 0, ldr_link_high = 0;
        uint32_t hop, frag_ix, visit_i, frag_num;

        for (hop = 0; ; hop++)
        {
            if (hop >= RDP_DRV_DHD_FWSPC_MAX_CHAIN || visited_cnt >= RDP_DRV_DHD_FWSPC_MAX_CHAIN)
            {
                BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ WKB chain exceeds max length %u (cycle?)\n",
                    radio_idx, RDP_DRV_DHD_FWSPC_MAX_CHAIN);
                goto dump_and_fail;
            }

            if (!rdpa_cpu_buffer_is_hw_buffer(ldr_va) ||
                !rdpa_cpu_buffer_is_hw_buffer((uint8_t *)ldr_va + FWSPC_WKB_SIZE - 1))
            {
                BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ WKB VA %p not an FPM buffer, hop %u, ldr_ix %u, pdu_count %u\n",
                    radio_idx, ldr_va, hop, ldr_ix, pdu_count);
                goto dump_and_fail;
            }

            /* ldr_va is now confirmed to be a mapped FPM buffer  */
            bdmf_dcache_inv((unsigned long)ldr_va, FWSPC_WKB_SIZE);
            RMB();

            if (((uintptr_t)ldr_va & (FWSPC_WKB_SIZE - 1)) != 0)
            {
                BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ WKB VA %p not 256B-aligned\n",
                    radio_idx, ldr_va);
                goto dump_wkb_and_fail;
            }

            for (visit_i = 0; visit_i < visited_cnt; visit_i++)
            {
                if (visited[visit_i] == ldr_va)
                {
                    BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ WKB chain revisits VA %p (cycle)\n",
                        radio_idx, ldr_va);
                    goto dump_wkb_and_fail;
                }
            }
            visited[visited_cnt++] = ldr_va;

            RDD_DHD_WKB_FRAG_NUM_READ_DDR_H(frag_num, ldr_va);   /* single byte, no swap */
            if (frag_num > FWSPC_WKB_FRAG_MAX)
            {
                BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ WKB frag_num %u exceeds max %u\n",
                    radio_idx, frag_num, FWSPC_WKB_FRAG_MAX);
                goto dump_wkb_and_fail;
            }

            for (frag_ix = 0; frag_ix < frag_num; frag_ix++)
            {
                void *frag_va;
                uint32_t frag_len, frag_data_low, frag_data_high;
                uint16_t raw16f;
                uint32_t raw32f;

                if (cpu_format && frag_ix == 0)
                {
                    RDD_DHD_WKB_DATA_LOW_READ_DDR_H(raw32f, ldr_va);  frag_data_low  = __swap4bytes(raw32f);
                    RDD_DHD_WKB_DATA_HIGH_READ_DDR_H(raw32f, ldr_va); frag_data_high = __swap4bytes(raw32f);
                    RDD_DHD_WKB_LEN_READ_DDR_H(raw16f, ldr_va);       frag_len       = __swap2bytes(raw16f);
                }
                else
                {
                    uint32_t data_off = RDP_DRV_DHD_FWSPC_WKB_FRAG_DATA_BASE + frag_ix * 8;
                    uint32_t len_off  = RDP_DRV_DHD_FWSPC_WKB_FRAG_LEN_BASE + frag_ix * 2;

                    MREAD_32_DDR_H((uint8_t *)ldr_va + data_off, raw32f);       frag_data_low  = __swap4bytes(raw32f);
                    MREAD_32_DDR_H((uint8_t *)ldr_va + data_off + 4, raw32f);   frag_data_high = __swap4bytes(raw32f);
                    MREAD_16_DDR_H((uint8_t *)ldr_va + len_off, raw16f);        frag_len       = __swap2bytes(raw16f);
                }
                frag_va = rdp_drv_dhd_fwspc_plain_to_va(frag_data_low, frag_data_high);

                if (frag_len && !rdpa_cpu_buffer_is_hw_buffer(frag_va))
                {
                    BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ WKB frag#%u VA %p len %u not a "
                        "valid FPM buffer\n", radio_idx, frag_ix, frag_va, frag_len);
                    goto dump_wkb_and_fail;
                }
            }

            total_entries += frag_num;

            /* link is only meaningful on the LDR itself (hop 0) - FTE continuation WKBs
             * (hop > 0) legitimately carry link=0, so snapshot once and never overwrite,
             * same as fwspc_out.c's ldr_link_low/high snapshot before its FTE walk. */
            if (hop == 0)
            {
                RDD_DHD_WKB_LINK_LOW_READ_DDR_H(raw32, ldr_va);  ldr_link_low  = __swap4bytes(raw32);
                RDD_DHD_WKB_LINK_HIGH_READ_DDR_H(raw32, ldr_va); ldr_link_high = __swap4bytes(raw32);
            }

            RDD_DHD_WKB_NEXT_LOW_READ_DDR_H(raw32, ldr_va);  next_low  = __swap4bytes(raw32);
            RDD_DHD_WKB_NEXT_HIGH_READ_DDR_H(raw32, ldr_va); next_high = __swap4bytes(raw32);

            if (next_low == 0 && next_high == 0)
                break;

            ldr_va = rdp_drv_dhd_fwspc_pv64_to_va(next_low, next_high);
        }

        if (ldr_ix + 1 < pdu_count)
        {
            if (ldr_link_low == 0 && ldr_link_high == 0)
            {
                BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ LDR has NULL link, ldr_ix %u, pdu_count %u\n",
                    radio_idx, ldr_ix, pdu_count);

                goto dump_wkb_and_fail;
            }
            ldr_va = rdp_drv_dhd_fwspc_pv64_to_va(ldr_link_low, ldr_link_high);
        }
    }

    rc = rdp_drv_dhd_fwspc_debug_check_cmpl_ring(radio_idx, is_tx, fifo_wr_idx, total_entries);
    if (rc != BDMF_ERR_OK)
        goto dump_and_fail;

    return BDMF_ERR_OK;

fail:
    BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_REQ message-level check failed: %s\n", radio_idx, err);
    goto dump_and_fail;

dump_wkb_and_fail:
    rdp_drv_dhd_fwspc_debug_dump_wkb(radio_idx, ldr_va);

dump_and_fail:
    rdp_drv_dhd_fwspc_debug_dump_out_req_fields(radio_idx, msg, trans_cmd, pdu_count, assist_enables,
        fifo_wr_idx, pktlist_head_paddr_low, pktlist_head_paddr_high);
    return BDMF_ERR_PARM;
}


/* Dispatch + blocked-message counting, called from rdp_drv_dhd_fwspc_req_send() when
 * fwspc_debug_mode is on for this radio. */
static int rdp_drv_dhd_fwspc_debug_validate(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type,
    const rdpa_fwspc_msg_t *msg)
{
    int rc;

    if (ring_type == rdpa_dhd_cpu_fwspc_in_req)
    {
        rc = rdp_drv_dhd_fwspc_debug_validate_in_req(radio_idx, msg);
        if (rc != BDMF_ERR_OK)
            rdp_drv_dhd_fwspc_in_blocked_counter[radio_idx]++;
    }
    else
    {
        rc = rdp_drv_dhd_fwspc_debug_validate_out_req(radio_idx, msg);
        if (rc != BDMF_ERR_OK)
            rdp_drv_dhd_fwspc_out_blocked_counter[radio_idx]++;
    }

    return rc;
}

int rdp_drv_dhd_fwspc_req_send(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type, const rdpa_fwspc_msg_t *msg)
{
    ring_descriptor_t *descriptor = rdp_drv_dhd_fwspc_ring_desc(ring_type, radio_idx);
    uint16_t read_idx = 0;
    uint8_t *entry_ptr;
    rdpa_fwspc_msg_t poisoned_msg;
    int val_rc = BDMF_ERR_OK;

    if (!descriptor->base)
        return BDMF_ERR_STATE;

    if (g_dhd_fwspc_debug_mode[radio_idx])
    {
        val_rc = rdp_drv_dhd_fwspc_debug_validate(radio_idx, ring_type, msg);

        if (val_rc != BDMF_ERR_OK)
        {
            /* Don't just drop it - still hand the Runner a message so its request
             * ring's read_idx advances and the slot is consumed (mirrors the ring's
             * own contract: one send call, one entry). Clear trans_cmd (byte 0,
             * bits 0-5) to an unused value; fwspc_out_process_request()'s trans_cmd
             * check then rejects it and safely skips (advances req->read_idx,
             * touches nothing else) instead of acting on possibly-corrupt content.
             * Still report the validation failure to our own caller below. */
            poisoned_msg = *msg;
            ((uint8_t *)&poisoned_msg)[0] &= ~(uint8_t)0x3F;
            msg = &poisoned_msg;
        }
    }

    /* full? refresh the Runner-published read index and re-check */
    if (((descriptor->shadow_write_idx + 1) & descriptor->num_of_entries_mask) == descriptor->shadow_read_idx)
    {
        if (ring_type == rdpa_dhd_cpu_fwspc_in_req)
            RDD_CPU_RING_DESCRIPTOR_READ_IDX_READ_G(read_idx, RDD_DHD_FWSPC_IN_REQ_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
        else
            RDD_CPU_RING_DESCRIPTOR_READ_IDX_READ_G(read_idx, RDD_DHD_FWSPC_OUT_REQ_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
        descriptor->shadow_read_idx = read_idx;
        if (((descriptor->shadow_write_idx + 1) & descriptor->num_of_entries_mask) == descriptor->shadow_read_idx)
        {
            if (ring_type == rdpa_dhd_cpu_fwspc_in_req)
                rdp_drv_dhd_fwspc_in_ring_full_counter[radio_idx]++;
            else
                rdp_drv_dhd_fwspc_out_ring_full_counter[radio_idx]++;
            return BDMF_ERR_NORES;
        }
    }

    entry_ptr = (uint8_t *)descriptor->base + descriptor->shadow_write_idx * descriptor->size_of_entry;
    memcpy(entry_ptr, msg, descriptor->size_of_entry);
    bdmf_dcache_flush((unsigned long)entry_ptr, descriptor->size_of_entry);

    descriptor->shadow_write_idx = (descriptor->shadow_write_idx + 1) & descriptor->num_of_entries_mask;
#ifndef CONFIG_BCM_CACHE_COHERENCY
#ifndef RDP_SIM
    dma_wmb();
#endif
#else
    wmb();
#endif
    if (ring_type == rdpa_dhd_cpu_fwspc_in_req)
    {
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, RDD_DHD_FWSPC_IN_REQ_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
        rdp_runner_cpu_task_wakeup(get_runner_idx(fwspc_runner_image), FWSPC_IN_THREAD_NUMBER);
    }
    else
    {
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, RDD_DHD_FWSPC_OUT_REQ_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
        rdp_runner_cpu_task_wakeup(get_runner_idx(fwspc_runner_image), FWSPC_OUT_THREAD_NUMBER);
    }

    return val_rc;
}


#ifdef FWSPC_DEBUG
/* Dump every field of one IN_CNF (SPC_IN/TxPost response) message */
static void rdp_drv_dhd_fwspc_debug_dump_in_cnf(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
    uint32_t trans_cmd, need_resp, invalid, trans_id, tagged;
    uint32_t trans_arg16, assist_enables, rdwr_count, pdu_count, sdu_count, octet_count;
    uint32_t reason_code, rc_parm_ifid;
    uint32_t pktlist_head_paddr_low, pktlist_head_paddr_high;
    uint32_t pktlist_tail_paddr_low, pktlist_tail_paddr_high;
    uint16_t raw16;
    uint32_t raw32;

    RDD_DHD_FWSPC_IN_CNF_TRANS_CMD_READ_DDR_H(trans_cmd, msg);
    RDD_DHD_FWSPC_IN_CNF_NEED_RESP_READ_DDR_H(need_resp, msg);
    RDD_DHD_FWSPC_IN_CNF_INVALID_READ_DDR_H(invalid, msg);
    RDD_DHD_FWSPC_IN_CNF_TRANS_ID_READ_DDR_H(trans_id, msg);
    RDD_DHD_FWSPC_IN_CNF_TAGGED_READ_DDR_H(tagged, msg);
    RDD_DHD_FWSPC_IN_CNF_REASON_CODE_READ_DDR_H(reason_code, msg);
    RDD_DHD_FWSPC_IN_CNF_RC_PARM_IFID_READ_DDR_H(rc_parm_ifid, msg);
    RDD_DHD_FWSPC_IN_CNF_TRANS_ARG16_READ_DDR_H(raw16, msg);       trans_arg16    = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_CNF_ASSIST_ENABLES_READ_DDR_H(raw16, msg);    assist_enables = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_CNF_RDWR_COUNT_READ_DDR_H(raw16, msg);        rdwr_count     = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_CNF_PDU_COUNT_READ_DDR_H(raw16, msg);         pdu_count      = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_CNF_SDU_COUNT_READ_DDR_H(raw16, msg);         sdu_count      = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_CNF_OCTET_COUNT_READ_DDR_H(raw16, msg);       octet_count    = __swap2bytes(raw16);
    RDD_DHD_FWSPC_IN_CNF_PKTLIST_HEAD_PADDR_LOW_READ_DDR_H(raw32, msg);  pktlist_head_paddr_low  = __swap4bytes(raw32);
    RDD_DHD_FWSPC_IN_CNF_PKTLIST_HEAD_PADDR_HIGH_READ_DDR_H(raw32, msg); pktlist_head_paddr_high = __swap4bytes(raw32);
    RDD_DHD_FWSPC_IN_CNF_PKTLIST_TAIL_PADDR_LOW_READ_DDR_H(raw32, msg);  pktlist_tail_paddr_low  = __swap4bytes(raw32);
    RDD_DHD_FWSPC_IN_CNF_PKTLIST_TAIL_PADDR_HIGH_READ_DDR_H(raw32, msg); pktlist_tail_paddr_high = __swap4bytes(raw32);

    BDMF_TRACE_ERR("FWSPC debug: radio %u IN_CNF msg raw bytes:"
        " w0=%08x w1=%08x w2=%08x w3=%08x w4=%08x w5=%08x w6=%08x w7=%08x\n",
        radio_idx, msg->word[0], msg->word[1], msg->word[2], msg->word[3],
        msg->word[4], msg->word[5], msg->word[6], msg->word[7]);
    BDMF_TRACE_ERR("FWSPC debug: radio %u IN_CNF fields: trans_cmd=%u need_resp=%u invalid=%u "
        "trans_id=%u tagged=%u trans_arg16=0x%x assist_enables=0x%x rdwr_count=%u pdu_count=%u "
        "sdu_count=%u octet_count=%u reason_code=0x%x rc_parm_ifid=%u "
        "pktlist_head_paddr=0x%08x%08x pktlist_tail_paddr=0x%08x%08x\n",
        radio_idx, trans_cmd, need_resp, invalid, trans_id, tagged, trans_arg16, assist_enables,
        rdwr_count, pdu_count, sdu_count, octet_count, reason_code, rc_parm_ifid,
        pktlist_head_paddr_high, pktlist_head_paddr_low, pktlist_tail_paddr_high, pktlist_tail_paddr_low);
}

/* Dump every field of one OUT_CNF (SPC_OUT/cple response) message - same approach as
 * rdp_drv_dhd_fwspc_debug_dump_in_cnf() above. */
static void rdp_drv_dhd_fwspc_debug_dump_out_cnf(uint32_t radio_idx, const rdpa_fwspc_msg_t *msg)
{
    uint32_t trans_cmd, need_resp, invalid, trans_id, tagged;
    uint32_t trans_arg16, assist_enables, acpe_assist, pdu_count, sdu_count, total_octets;
    uint32_t fifo_wr_idx, fifo_id, fifo_depth;
    uint32_t fifo_base_paddr_low, fifo_base_paddr_high;
    uint16_t raw16;
    uint32_t raw32;

    RDD_DHD_FWSPC_OUT_CNF_TRANS_CMD_READ_DDR_H(trans_cmd, msg);
    RDD_DHD_FWSPC_OUT_CNF_NEED_RESP_READ_DDR_H(need_resp, msg);
    RDD_DHD_FWSPC_OUT_CNF_INVALID_READ_DDR_H(invalid, msg);
    RDD_DHD_FWSPC_OUT_CNF_TRANS_ID_READ_DDR_H(trans_id, msg);
    RDD_DHD_FWSPC_OUT_CNF_TAGGED_READ_DDR_H(tagged, msg);
    RDD_DHD_FWSPC_OUT_CNF_TRANS_ARG16_READ_DDR_H(raw16, msg);      trans_arg16    = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_ASSIST_ENABLES_READ_DDR_H(raw16, msg);   assist_enables = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_ACPE_ASSIST_READ_DDR_H(raw16, msg);      acpe_assist    = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_PDU_COUNT_READ_DDR_H(raw16, msg);        pdu_count      = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_SDU_COUNT_READ_DDR_H(raw16, msg);        sdu_count      = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_FIFO_WR_IDX_READ_DDR_H(raw16, msg);      fifo_wr_idx    = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_FIFO_ID_READ_DDR_H(raw16, msg);          fifo_id        = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_FIFO_DEPTH_READ_DDR_H(raw16, msg);       fifo_depth     = __swap2bytes(raw16);
    RDD_DHD_FWSPC_OUT_CNF_TOTAL_OCTETS_READ_DDR_H(raw32, msg);     total_octets   = __swap4bytes(raw32);
    RDD_DHD_FWSPC_OUT_CNF_FIFO_BASE_PADDR_LOW_READ_DDR_H(raw32, msg);   fifo_base_paddr_low  = __swap4bytes(raw32);
    RDD_DHD_FWSPC_OUT_CNF_FIFO_BASE_PADDR_HIGH_READ_DDR_H(raw32, msg);  fifo_base_paddr_high = __swap4bytes(raw32);

    BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_CNF msg raw bytes:"
        " w0=%08x w1=%08x w2=%08x w3=%08x w4=%08x w5=%08x w6=%08x w7=%08x\n",
        radio_idx, msg->word[0], msg->word[1], msg->word[2], msg->word[3],
        msg->word[4], msg->word[5], msg->word[6], msg->word[7]);
    BDMF_TRACE_ERR("FWSPC debug: radio %u OUT_CNF fields: trans_cmd=%u need_resp=%u invalid=%u "
        "trans_id=%u tagged=%u trans_arg16=0x%x assist_enables=0x%x acpe_assist=0x%x pdu_count=%u "
        "sdu_count=%u total_octets=%u fifo_wr_idx=%u fifo_id=%u fifo_depth=%u "
        "fifo_base_paddr=0x%08x%08x\n",
        radio_idx, trans_cmd, need_resp, invalid, trans_id, tagged, trans_arg16, assist_enables,
        acpe_assist, pdu_count, sdu_count, total_octets, fifo_wr_idx, fifo_id, fifo_depth,
        fifo_base_paddr_high, fifo_base_paddr_low);
}
#endif /* FWSPC_DEBUG */

int rdp_drv_dhd_fwspc_cnf_get(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type, rdpa_fwspc_msg_t *msg)
{
    ring_descriptor_t *descriptor = rdp_drv_dhd_fwspc_ring_desc(ring_type, radio_idx);
    uint8_t *entry_ptr;

    if (!descriptor->base)
        return BDMF_ERR_STATE;

    if (descriptor->shadow_read_idx == descriptor->shadow_write_idx)
    {
        bdmf_dcache_inv((unsigned long)descriptor->write_idx, sizeof(uint16_t));
        descriptor->shadow_write_idx = __swap2bytes(*(descriptor->write_idx)) & descriptor->num_of_entries_mask;
        RMB();
    }

    RDD_BTRACE("read_ptr=%d, write_ptr=%d\n", descriptor->shadow_read_idx,
        descriptor->shadow_write_idx);

    if (descriptor->shadow_read_idx == descriptor->shadow_write_idx)
        return BDMF_ERR_ALREADY;   /* ring drained - no more confirmations */

    entry_ptr = (uint8_t *)descriptor->base + sizeof(descriptor->shadow_write_idx) +
        descriptor->shadow_read_idx * descriptor->size_of_entry;
    bdmf_dcache_inv((unsigned long)entry_ptr, descriptor->size_of_entry);
    RMB();
    memcpy(msg, entry_ptr, descriptor->size_of_entry);

#ifdef FWSPC_DEBUG
    if (ring_type == rdpa_dhd_cpu_fwspc_in_cnf)
        rdp_drv_dhd_fwspc_debug_dump_in_cnf(radio_idx, msg);
    else
        rdp_drv_dhd_fwspc_debug_dump_out_cnf(radio_idx, msg);
#endif /* FWSPC_DEBUG */

    descriptor->shadow_read_idx = (descriptor->shadow_read_idx + 1) & descriptor->num_of_entries_mask;
    if (ring_type == rdpa_dhd_cpu_fwspc_in_cnf)
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_DHD_FWSPC_IN_CNF_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);
    else
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_DHD_FWSPC_OUT_CNF_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    return BDMF_ERR_OK;
}

uint32_t rdp_drv_dhd_fwspc_get_in_ring_full(uint32_t radio_idx)
{
    return rdp_drv_dhd_fwspc_in_ring_full_counter[radio_idx];
}

uint32_t rdp_drv_dhd_fwspc_get_out_ring_full(uint32_t radio_idx)
{
    return rdp_drv_dhd_fwspc_out_ring_full_counter[radio_idx];
}

uint32_t rdp_drv_dhd_fwspc_get_in_blocked(uint32_t radio_idx)
{
    return rdp_drv_dhd_fwspc_in_blocked_counter[radio_idx];
}

uint32_t rdp_drv_dhd_fwspc_get_out_blocked(uint32_t radio_idx)
{
    return rdp_drv_dhd_fwspc_out_blocked_counter[radio_idx];
}

void rdp_drv_dhd_fwspc_debug_mode_set(uint32_t radio_idx, uint32_t debug_mode)
{
    g_dhd_fwspc_debug_mode[radio_idx] = debug_mode;
}

void rdp_drv_dhd_fwspc_ring_full_reset(uint32_t radio_idx)
{
    rdp_drv_dhd_fwspc_in_ring_full_counter[radio_idx] = 0;
    rdp_drv_dhd_fwspc_out_ring_full_counter[radio_idx] = 0;
    rdp_drv_dhd_fwspc_in_blocked_counter[radio_idx] = 0;
    rdp_drv_dhd_fwspc_out_blocked_counter[radio_idx] = 0;
}

#endif /* FWSPC_SUPPORT */
