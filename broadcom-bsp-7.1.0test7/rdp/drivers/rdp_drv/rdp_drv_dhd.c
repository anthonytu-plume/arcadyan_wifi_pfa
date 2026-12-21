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
*/


#include "rdd_defs.h"
#include "rdp_drv_dhd.h"
#include "rdp_drv_xpm.h"
#include "rdd_init.h"
#include "rdp_drv_xpm.h"
#include "data_path_init.h"



extern FPM_GLOBAL_CFG_STRUCT g_fpm_hw_cfg;
extern bdmf_boolean llcsnap_enable[RDPA_MAX_DHD_OFFL_RADIOS];
extern DHD_RADIO_CONFIG_STRUCT g_dhd_radio_config[RDPA_MAX_DHD_OFFL_RADIOS];
extern int flow_ring_format[RDPA_MAX_DHD_OFFL_RADIOS];
extern DHD_HW_CONFIGURATION_STRUCT g_dhd_hw_config;
extern void* dongle_wakeup_register[2];

DEFINE_BDMF_FASTLOCK(wlan_ucast_lock);

typedef struct {
    void         *cpu_tx_skb_pointer;
    uint16_t     free_skb_index;
} rdp_drv_dhd_index_fifo_t;

extern rdd_dhd_rx_post_ring_t g_dhd_rx_post_ring_priv[RDPA_MAX_DHD_OFFL_RADIOS];
extern rdd_dhd_complete_ring_priv_t g_dhd_complete_priv[RDPA_MAX_DHD_OFFL_RADIOS];
extern bool rdpa_cpu_buffer_is_hw_buffer(void *buffer_ptr);

static uint32_t rdp_drv_dhd_skb_free_indexes_release_ptr[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static uint32_t rdp_drv_dhd_skb_free_indexes_head_ptr[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static uint32_t rdp_drv_dhd_skb_free_indexes_cntr[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static uint32_t rdp_drv_dhd_no_free_skb_counter[RDPA_MAX_DHD_OFFL_RADIOS] = {};
static rdp_drv_dhd_index_fifo_t **rdp_drv_dhd_skb_fifo_table = NULL;
ring_descriptor_t g_dhd_complete_ring_desc[RDPA_MAX_DHD_OFFL_RADIOS] = {};
ring_descriptor_t g_dhd_cpu_tx_post_ring_desc[RDPA_MAX_DHD_OFFL_RADIOS] = {};
ring_descriptor_t g_dhd_pcap_tx_ring_desc[RDPA_MAX_DHD_OFFL_RADIOS] = {};
ring_descriptor_t g_dhd_pcap_rx_ring_desc[RDPA_MAX_DHD_OFFL_RADIOS] = {};

#define DOT11_LLC_SNAP_HDR_LEN 8
#define SNAP_HDR_LEN 6

/* Copy 14B ethernet header: 32bit aligned source and destination. */
#define edasacopy32(s, d) \
do { \
    ((uint32_t *)(d))[0] = ((const uint32_t *)(s))[0]; \
    ((uint32_t *)(d))[1] = ((const uint32_t *)(s))[1]; \
    ((uint32_t *)(d))[2] = ((const uint32_t *)(s))[2]; \
} while (0)

static const union {
    uint32_t u32;
    uint16_t u16[2];
    uint8_t u8[4];
} _ctl_oui3 = { .u8 = {0x00, 0x00, 0x00, 0x03} };

#define ETHER_TYPE_WORD         6
/** LLCSNAP: OUI[2] setting for Bridge Tunnel (Apple ARP and Novell IPX) */
#define ETHER_TYPE_APPLE_ARP    0x80f3 /* Apple Address Resolution Protocol */
#define ETHER_TYPE_NOVELL_IPX   0x8137 /* Novel IPX Protocol */

#define BRIDGE_TUNNEL_OUI2      0xf8 /* OUI[2] value for Bridge Tunnel */

#define IS_BRIDGE_TUNNEL(et) \
    (((et) == ETHER_TYPE_APPLE_ARP) || ((et) == ETHER_TYPE_NOVELL_IPX))

#define MIN_PACKET_LENGTH_WITHOUT_CRC  60

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
#include "rdd_spdsvc.h"
int spdsvc_free_index = BDMF_INDEX_UNASSIGNED;
#endif


/* Initialize skb index databases and variables */
void rdp_drv_dhd_skb_fifo_tbl_init(void)
{
    uint16_t i, radio_idx;

    /* allocate Free Indexes table */
    rdp_drv_dhd_skb_fifo_table = (rdp_drv_dhd_index_fifo_t **)bdmf_alloc(sizeof(rdp_drv_dhd_index_fifo_t *) * RDPA_MAX_DHD_OFFL_RADIOS);

    for (radio_idx = 0; radio_idx < RDPA_MAX_DHD_OFFL_RADIOS; radio_idx++)
    {
        rdp_drv_dhd_skb_fifo_table[radio_idx] = (rdp_drv_dhd_index_fifo_t *)bdmf_alloc(sizeof(rdp_drv_dhd_index_fifo_t) * RDD_CPU_TX_SKB_LIMIT_DEFAULT);

        /* Fill free indexes FIFO */
        for (i = 0; i < RDD_CPU_TX_SKB_LIMIT_DEFAULT; i++)
        {
            /* put invalid released index for debug */
            rdp_drv_dhd_skb_fifo_table[radio_idx][i].free_skb_index = i;
            rdp_drv_dhd_skb_fifo_table[radio_idx][i].cpu_tx_skb_pointer = NULL;
        }

        /* update rdd free indexes counter */
        rdp_drv_dhd_skb_free_indexes_cntr[radio_idx] = RDD_CPU_TX_SKB_LIMIT_DEFAULT;
        rdp_drv_dhd_skb_free_indexes_head_ptr[radio_idx] = 0;
        rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx] = 0;

        /* counts problems , when no free skb index was available */
        rdp_drv_dhd_no_free_skb_counter[radio_idx] = 0;
    }
}

uint32_t rdp_drv_dhd_get_num_avail_host_buffers(uint32_t radio_idx)
{
    return RDD_CPU_TX_SKB_LIMIT_DEFAULT - rdp_drv_dhd_skb_free_indexes_cntr[radio_idx];
}

uint32_t rdp_drv_dhd_get_num_dropped_host_pkts(uint32_t radio_idx)
{
    return rdp_drv_dhd_no_free_skb_counter[radio_idx];
}

/* Allocate FPM tokens and fills RxPost FlowRing */
int rdp_drv_rx_post_init(uint32_t radio_idx, rdpa_dhd_init_cfg_t *init_cfg, int32_t num_items)
{
    rdd_dhd_rx_post_ring_t *ring_info = &g_dhd_rx_post_ring_priv[radio_idx];
    uint32_t num_items_tokens;
    uint32_t fpm_buffer_number;
    uint32_t  rx_cnt_val = 0;
#ifndef BUFMNG_HW_RUNNER_SUPPORT
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
#endif
    uintptr_t write_ptr;
    int i, rc;

    RDD_BTRACE("radio_idx = %d, init_cfg = %px\n", radio_idx, init_cfg);

    if (num_items < 0)
    {
        /* Ring init */
        num_items = ring_info->ring_size - 1;
    }

    num_items_tokens = num_items*g_dhd_radio_config[radio_idx].rx_post_num_tokens;
    ring_info->prealloc_fpm_tokens += num_items_tokens;

#ifdef BUFMNG_HW_RUNNER_SUPPORT
    rc = ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_RX_0_CNTR + radio_idx, &rx_cnt_val);
    rx_cnt_val += num_items_tokens;
    rc = rc ? rc : ag_drv_cnpl_buf_mng_counters_cfg_stat_cntr_init_set(BUF_MNG_WLAN_RX_0_CNTR + radio_idx, rx_cnt_val);
#else
    drv_cntr_counter_read(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_RX_FPM_USED_0 + radio_idx, cntr_arr);
    rx_cnt_val = (uint32_t)cntr_arr[0];
    rx_cnt_val += num_items_tokens;
    drv_cnpl_counter_set(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_COUNTER, CNPL_GROUP_SYNC_CTR_CNTRS, SYNC_CTR_GROUP_DHD_RX_FPM_USED_0 + radio_idx, rx_cnt_val);
#endif

    for (i = 0, write_ptr = (uintptr_t)init_cfg->rx_post_flow_ring_base_addr; i < num_items; i++)
    {

        /* Buffer allocation for DHD RX Post counts as XRDP-used, so we only
         * need to check the hard XOFF threshold. */
        rc = drv_xpm_check_threshold(0, 0);
        if (rc)
            return rc;

        rc = drv_xpm_alloc_buffer(drv_xpm_get_buf_size_by_pool(g_dhd_radio_config[radio_idx].rx_post_xpm_pool_id), &fpm_buffer_number, 0);
        if (rc)
            return rc;
        fpm_buffer_number &= FPM_INDEX_MASK;
        /* Fill entry in RXPost ring with new fpm token , ignore pool_number in fpm_buffer_number*/
        rdd_rx_post_descr_init(radio_idx, (uint8_t *)write_ptr, fpm_buffer_number);

        /* Suport for various RxPost Work Item Formats */
        switch (flow_ring_format[radio_idx])
        {
            case FR_FORMAT_WI_CWI32: /* Compact Work Item with 32b haddr */
            {
                /* Flush descriptor to DDR so dongle DMA sees it (non-coherent) */
                bdmf_dcache_flush((unsigned long)write_ptr, sizeof(DHD_RX_POST_DESCRIPTOR_CWI32_STRUCT));

                write_ptr += sizeof(DHD_RX_POST_DESCRIPTOR_CWI32_STRUCT);

                break;
            }

            case FR_FORMAT_WI_HWSPC: /* HW_SPC format */
            {
                /* Flush descriptor to DDR so dongle DMA sees it (non-coherent) */
                bdmf_dcache_flush((unsigned long)write_ptr, sizeof(DHD_RX_POST_DESCRIPTOR_HWSPC_STRUCT));

                write_ptr += sizeof(DHD_RX_POST_DESCRIPTOR_HWSPC_STRUCT);

                break;
            }

            default :
            {
                bdmf_print("ERROR: flow ring format: %d not supported\n", flow_ring_format[radio_idx]);

                BUG();
            }
        } /* switch item_type */

    }

    /* Update RX_post WR/RD index both in SRAM and DDR */
    *ring_info->rd_idx_addr = 0;

    /* Ensure rd_idx store is visible before wr_idx store (dongle ordering) */
    WMB();
    *ring_info->wr_idx_addr = num_items;

    /* Flush shared indices to DDR so dongle/Runner see updated values */
    bdmf_dcache_flush((unsigned long)ring_info->rd_idx_addr, sizeof(uint16_t));
    bdmf_dcache_flush((unsigned long)ring_info->wr_idx_addr, sizeof(uint16_t));

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_WR_IDX_WRITE_G(__swap2bytes(num_items), RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    /* send a doorbell to HWA to update wr index */
    /* do not send for now - maybe HWA not up yet*/
    if (init_cfg->dongle_wakeup_hwa)
    {
      /* *((uint32_t*) dongle_wakeup_register[1]) = (((*ring_info->wr_idx_addr) << INDEX_VAL_SHIFT) | (DMA_TYPE_HWA_RXPOST << DMA_TYPE_SHIFT));  */
    }

    /* Start refill in runner */
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_REFILL_ENABLE_WRITE_G(1, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    return 0;
}


/* Frees FPM tokens from RxPost FlowRing */
int rdp_drv_dhd_rx_post_uninit(uint32_t radio_idx, rdpa_dhd_init_cfg_t *init_cfg, int32_t *num_items)
{
    uint32_t fpm_buffer_number;
    uint32_t  rx_cnt_val = 0;
#ifndef BUFMNG_HW_RUNNER_SUPPORT
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
#endif
    uint8_t *descr_ptr;
    int rc = 0;
    uint16_t start, end;
    rdd_dhd_rx_post_ring_t *ring_info = &g_dhd_rx_post_ring_priv[radio_idx];

    RDD_BTRACE("radio_idx = %d, init_cfg = %px\n", radio_idx, init_cfg);

    /* Stop refill in runner */
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_REFILL_ENABLE_WRITE_G(0, RDD_DHD_COMPLETE_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    /*  When function called dongle not supposed to send rxcomplete packets anymore
        But runner could process last ones. Temporary add delay to avoid race between runner and host*/
	mdelay(100);

    /* Invalidate shared indices from CPU cache to read Runner/dongle-updated
     * values from DDR (non-coherent). RMB ensures loads below see fresh data. */
    bdmf_dcache_inv((unsigned long)ring_info->wr_idx_addr, sizeof(uint16_t));
    bdmf_dcache_inv((unsigned long)ring_info->rd_idx_addr, sizeof(uint16_t));
    RMB();

    end = *ring_info->wr_idx_addr;
    *num_items = 0;

    start = *ring_info->rd_idx_addr;


    /* check dongle-DMA-written indices to ring bounds to prevent OOB descriptor access */
    if (unlikely(start >= ring_info->ring_size) || (end >= ring_info->ring_size))
    {
        BDMF_TRACE_ERR("Corrupted rx_post rd/wrindex rd_idx=%d, wr_idx=%d, ring_size=%d:\n", start, end, ring_info->ring_size);
        return 0;
    }

    while (start != end)
    {
        descr_ptr = init_cfg->rx_post_flow_ring_base_addr;

        /* Suport for various RxPost Work Item Formats */
        switch (flow_ring_format[radio_idx])
        {
            case FR_FORMAT_WI_CWI32: /* Compact Work Item with 32b haddr */
            {
                descr_ptr += (sizeof(DHD_RX_POST_DESCRIPTOR_CWI32_STRUCT) * start);
                RDD_DHD_RX_POST_DESCRIPTOR_CWI32_REQUEST_ID_READ_DDR_H(fpm_buffer_number, descr_ptr);
                break;
            }

            case FR_FORMAT_WI_HWSPC: /* HW_SPC format */
            {
                descr_ptr += (sizeof(DHD_RX_POST_DESCRIPTOR_HWSPC_STRUCT) * start);
                RDD_DHD_RX_POST_DESCRIPTOR_HWSPC_REQUEST_ID_READ_DDR_H(fpm_buffer_number, descr_ptr);
                break;
            }

            default :
            {
                bdmf_print("ERROR: flow ring format: %d not supported\n", flow_ring_format[radio_idx]);

                BUG();
            }
        } /* switch item_type */


        fpm_buffer_number &= DHD_RX_POST_VALID_REQ_ID_MASK;

#if CHIP_VER >= RDP_GEN_62
        rc = drv_xpm_free_buffer(drv_xpm_get_buf_size_by_pool(g_dhd_radio_config[radio_idx].rx_post_xpm_pool_id), fpm_buffer_number);
#else
        /* Set length 0 to bypass FPM buffer check FREE_TOKEN_INDEX_OUT_OF_RANGE */
        rc = drv_xpm_free_buffer(0, fpm_buffer_number);
#endif

        if (rc)
            BDMF_TRACE_NOTE("Error releasing FPM num %d, rc = %d\n", fpm_buffer_number, rc);

        (*num_items)++;

        start++;
        if (unlikely(start == ring_info->ring_size))
            start = 0;

    }

#ifdef BUFMNG_HW_RUNNER_SUPPORT
    rc = ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_RX_0_CNTR + radio_idx, &rx_cnt_val);
    rx_cnt_val -= *num_items * g_dhd_radio_config[radio_idx].rx_post_num_tokens;
    rc = rc ? rc : ag_drv_cnpl_buf_mng_counters_cfg_stat_cntr_init_set(BUF_MNG_WLAN_RX_0_CNTR + radio_idx, rx_cnt_val);
#else
    drv_cntr_counter_read(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_RX_FPM_USED_0 + radio_idx, cntr_arr);
    rx_cnt_val = (uint32_t)cntr_arr[0];
    rx_cnt_val -= *num_items * g_dhd_radio_config[radio_idx].rx_post_num_tokens;
    drv_cnpl_counter_set(CNPL_ACC, CNPL_ACC_HW_BLOCK_ID_COUNTER, CNPL_GROUP_SYNC_CTR_CNTRS, SYNC_CTR_GROUP_DHD_RX_FPM_USED_0 + radio_idx, rx_cnt_val);
#endif

    ring_info->prealloc_fpm_tokens -= *num_items * g_dhd_radio_config[radio_idx].rx_post_num_tokens;

    return 0;
}

/* Refills FPM tokens from RxPost FlowRing */
int rdp_drv_dhd_rx_post_reinit(uint32_t radio_idx, rdpa_dhd_init_cfg_t *init_cfg)
{
  int32_t num_items;
  int rc = 0;

  /* First phase - just empty and refill the ring */
  rc = rdp_drv_dhd_rx_post_uninit(radio_idx, init_cfg, &num_items);

  rc = rc ? rc: rdp_drv_rx_post_init(radio_idx, init_cfg, num_items);

  return 0;
}

/* Sends message to runner via QM */
static int rdp_drv_dhd_cpu_tx_send_message(uint32_t message_type, uint32_t radio_idx, uint32_t read_idx_flow_ring_idx)
{
    int rc = 0;
    uint8_t  cpu_msg_done = 0;
    int32_t  timeout = 100000;
    rdpa_dhd_msg_data_t  params = (rdpa_dhd_msg_data_t)read_idx_flow_ring_idx;

    DHD_CPU_QM_DESCRIPTOR_STRUCT cpu_tx_descriptor = {};

    RDD_BTRACE("message_type=%d, radio_idx=%d, flow_ring_idx=%d, read_idx=%d, idx_valid=%d\n", message_type, radio_idx, params.flowring_idx, params.read_idx, params.idx_valid);

    memset(&cpu_tx_descriptor, 0, sizeof(cpu_tx_descriptor));

    cpu_tx_descriptor.cpu_msg = 1;
    cpu_tx_descriptor.cpu_msg_type = message_type;
    cpu_tx_descriptor.flow_ring_id = params.flowring_idx;

    cpu_tx_descriptor.valid = 1;
    cpu_tx_descriptor.read_idx = params.read_idx;
    cpu_tx_descriptor.idx_valid = params.idx_valid;

    /* reset msg done responce before sending message to runner */
    RDD_DHD_POST_COMMON_RADIO_ENTRY_CPU_MSG_DONE_WRITE_G(0, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    rc = rdp_drv_dhd_cpu_tx_validate_occupancy(radio_idx, &cpu_tx_descriptor);
    if (!rc)
        rdp_drv_dhd_cpu_tx_descriptor_send(radio_idx, &cpu_tx_descriptor);
    else
      return rc;

    do
    {
        RDD_DHD_POST_COMMON_RADIO_ENTRY_CPU_MSG_DONE_READ_G(cpu_msg_done, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    } while ((cpu_msg_done == 0) && (timeout-- > 0));

    if (timeout <= 0)
    {
      bdmf_print("ERROR: rdp_drv_dhd_cpu_tx_send_message failed: message_type=%d, radio_idx=%d, flow_ring_idx=%d\n", message_type, radio_idx, params.flowring_idx);
    }

    return 0;
}

/* sending "flush" rings message */
int rdp_drv_dhd_helper_flow_ring_flush(uint32_t radio_idx, uint32_t read_idx_flow_ring_id)
{
    rdpa_dhd_msg_data_t  params = (rdpa_dhd_msg_data_t)read_idx_flow_ring_id;

    RDD_BTRACE("radio_idx=%d, flow_ring_idx=%d, read_idx=%d, idx_valid=%d\n", radio_idx, params.flowring_idx, params.read_idx, params.idx_valid);

    LOG_EVENT(dhd_set, radio_idx, ev_fr_flush, params.flowring_idx);
    return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_FLUSH, radio_idx, read_idx_flow_ring_id);
}

/* sending "update" rings message */
int rdp_drv_dhd_helper_flow_ring_update(uint32_t radio_idx, uint32_t update_param)
{
    rdpa_dhd_msg_data_t  params = (rdpa_dhd_msg_data_t)update_param;

    RDD_BTRACE("radio_idx=%d, flow_ring_idx=%d, idx_valid=%d\n", radio_idx, params.flowring_idx, params.idx_valid);

    LOG_EVENT(dhd_set, radio_idx, ev_fr_update, params.flowring_idx);
    return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_UPDATE, radio_idx, update_param);
}

/* sending "ring disable" rings message */
int rdp_drv_dhd_helper_flow_ring_enable_set(uint32_t radio_idx, uint32_t flow_ring_idx, bdmf_boolean enable)
{
    RDD_BTRACE("radio_idx=%d, flow_ring_idx=%d, enable=%d\n", radio_idx, flow_ring_idx, enable);

    if (enable)
    {
        LOG_EVENT(dhd_set, radio_idx, ev_fr_enable, flow_ring_idx);
        return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_SET_ENABLED, radio_idx, flow_ring_idx);
    }

    LOG_EVENT(dhd_set, radio_idx, ev_fr_disable, flow_ring_idx);
    return rdp_drv_dhd_cpu_tx_send_message(DHD_MSG_TYPE_FLOW_RING_SET_DISABLED, radio_idx, flow_ring_idx);
}

extern uintptr_t xrdp_virt2phys(const ru_block_rec *ru_block, uint8_t addr_idx);

/* Returns task information to be propagated to the dongle to wakeup runner directly */
void rdp_drv_dhd_helper_wakeup_information_get(rdpa_dhd_wakeup_info_t *wakeup_info)
{
    uint64_t complete_wakeup_register;

    RDD_BTRACE("wakeup_info = %px\n", wakeup_info);

    complete_wakeup_register = xrdp_virt2phys(&RU_BLK(RNR_REGS), get_runner_idx(dhd_complete_runner_image)) + RU_REG_OFFSET(RNR_REGS, CFG_CPU_WAKEUP) ;

    wakeup_info->tx_complete_wakeup_register = (uint64_t)(complete_wakeup_register);
    wakeup_info->tx_complete_wakeup_value = DHD_TX_COMPLETE_0_THREAD_NUMBER + g_dhd_hw_config.radio_to_db_idx_map[wakeup_info->radio_idx];

    wakeup_info->rx_complete_wakeup_register = (uint64_t)(complete_wakeup_register);
    wakeup_info->rx_complete_wakeup_value = DHD_RX_COMPLETE_0_THREAD_NUMBER + g_dhd_hw_config.radio_to_db_idx_map[wakeup_info->radio_idx];
}

static int rdp_drv_dhd_ring_get(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type, ring_descriptor_t  **descriptor,
                                uint32_t *ring_size, uint32_t *entry_size)
{
    switch(ring_type)
    {
        case rdpa_dhd_cpu_tx:
            *descriptor = &g_dhd_cpu_tx_post_ring_desc[radio_idx];

            /* To prevent ring overflow set ring size as max number of available indexes */
            /* To avoid changes in DHD and backward compatibility issues, just override value */
            *ring_size = RDD_CPU_TX_SKB_LIMIT_DEFAULT;
            *entry_size = sizeof(DHD_CPU_QM_DESCRIPTOR_STRUCT);
            break;

        case rdpa_dhd_cpu_tx_cmpl:
            *descriptor = &g_dhd_complete_ring_desc[radio_idx];

            /* To prevent ring overflow set ring size as max number of available indexes */
            /* To avoid changes in DHD and backward compatibility issues, just override value */
            *ring_size = RDD_CPU_TX_SKB_LIMIT_DEFAULT;
            *entry_size = sizeof(DHD_COMPLETE_RING_ENTRY_STRUCT);
            break;

        case rdpa_dhd_cpu_pcap_tx:
            *descriptor = &g_dhd_pcap_tx_ring_desc[radio_idx];
            *entry_size = sizeof(DHD_PCAP_RING_ENTRY_STRUCT);
            break;

        case rdpa_dhd_cpu_pcap_rx:
            *descriptor = &g_dhd_pcap_rx_ring_desc[radio_idx];
            *entry_size = sizeof(DHD_PCAP_RING_ENTRY_STRUCT);
            break;

#ifdef FWSPC_SUPPORT
        case rdpa_dhd_cpu_fwspc_in_req:
            *descriptor = rdp_drv_dhd_fwspc_ring_desc(ring_type, radio_idx);
            *entry_size = sizeof(DHD_FWSPC_IN_REQ_STRUCT);
            break;
        case rdpa_dhd_cpu_fwspc_in_cnf:
            *descriptor = rdp_drv_dhd_fwspc_ring_desc(ring_type, radio_idx);
            *entry_size = sizeof(DHD_FWSPC_IN_CNF_STRUCT);
            break;
        case rdpa_dhd_cpu_fwspc_out_req:
            *descriptor = rdp_drv_dhd_fwspc_ring_desc(ring_type, radio_idx);
            *entry_size = sizeof(DHD_FWSPC_OUT_REQ_STRUCT);
            break;
        case rdpa_dhd_cpu_fwspc_out_cnf:
            *descriptor = rdp_drv_dhd_fwspc_ring_desc(ring_type, radio_idx);
            *entry_size = sizeof(DHD_FWSPC_OUT_CNF_STRUCT);
            break;
#endif

        default:
            *descriptor = NULL;
            BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: Unsupported ring type\n");
    }

    return BDMF_ERR_OK;
}
/* Creates DHD rdpa ring and propagates ring descriptor to runnner */
int rdp_drv_dhd_helper_ring_create(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type, uint32_t ring_size)
{
    ring_descriptor_t  *descriptor = NULL;
    bdmf_phys_addr_t phy_addr;
    uint32_t entry_size, ring_alloc_size;
    int rc = BDMF_ERR_OK;

    rc = rdp_drv_dhd_ring_get(radio_idx, ring_type, &descriptor, &ring_size, &entry_size);
    if (rc)
        return rc;

    if (!ring_size)
    {
        BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: can't create ring with 0 size\n");
    }


    /* for DHD ring, it has to be power of 2 */
    if (((ring_size - 1) & ring_size) != 0)
        BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: can't create ring type:%d, with size (%d) that's not power of 2\n", ring_type, ring_size);

    /*set ring parameters*/

    descriptor->ring_id = radio_idx;
    descriptor->num_of_entries = ring_size;
    descriptor->num_of_entries_mask = descriptor->num_of_entries - 1; /* used for fast modulus operation */
    descriptor->size_of_entry   = entry_size;

    /*allocate ring descriptors - must be non-cacheable memory*/
    ring_alloc_size = (descriptor->size_of_entry * descriptor->num_of_entries);
    /* allocate 16bit for write_index */
    if (ring_type == rdpa_dhd_cpu_tx_cmpl
#ifdef FWSPC_SUPPORT
        /* FWSPC cnf (response) rings are Runner-produced (H2S): inline 16-bit write index at base */
        || ring_type == rdpa_dhd_cpu_fwspc_in_cnf || ring_type == rdpa_dhd_cpu_fwspc_out_cnf
#endif
        )
        ring_alloc_size += sizeof(descriptor->shadow_write_idx);

    descriptor->base = (void *)rdp_mm_aligned_alloc(ring_alloc_size, &phy_addr);
    if (descriptor->base == NULL)
    {
        BDMF_TRACE_RET(BDMF_ERR_NOMEM, "failed to allocate memory for DHD CPU Tx Post ring descriptor, radio_idx: %d\n", radio_idx);
    }

    descriptor->write_idx = (uint16_t *)descriptor->base;
    *descriptor->write_idx = 0;
    /* Defensive flush: ensure initial write_idx=0 is visible in DDR before
     * Runner starts using this ring (ring is dma_alloc_coherent but flush
     * is harmless on non-cacheable mappings and covers other allocator paths) */
    bdmf_dcache_flush((unsigned long)descriptor->write_idx, sizeof(uint16_t));

    BDMF_TRACE_NOTE(
        "Done initializing DHD CPU Ring type:%d ring_id:%d Base=%px num of entries= %d RDD Base=0x%lx descriptor=%px",
        ring_type, descriptor->ring_id, descriptor->base, descriptor->num_of_entries, (unsigned long)phy_addr, descriptor);

    descriptor->shadow_read_idx = 0;
    descriptor->shadow_write_idx = 0;

    switch(ring_type)
    {
        case rdpa_dhd_cpu_tx:
                rdd_dhd_cpu_tx_post_ring_init(radio_idx, descriptor, phy_addr);
            break;

        case rdpa_dhd_cpu_tx_cmpl:
                rdd_dhd_complete_ring_init(radio_idx, descriptor, phy_addr);
            break;
#ifdef DHD_PCAP_SUPPORT
        case rdpa_dhd_cpu_pcap_tx:
                rdd_dhd_pcap_tx_ring_init(radio_idx, descriptor, phy_addr);
            break;

        case rdpa_dhd_cpu_pcap_rx:
                rdd_dhd_pcap_rx_ring_init(radio_idx, descriptor, phy_addr);
            break;
#endif
#ifdef FWSPC_SUPPORT
        case rdpa_dhd_cpu_fwspc_in_req:
        case rdpa_dhd_cpu_fwspc_in_cnf:
        case rdpa_dhd_cpu_fwspc_out_req:
        case rdpa_dhd_cpu_fwspc_out_cnf:
                rdd_dhd_fwspc_ring_init(radio_idx, ring_type, descriptor, phy_addr);
            break;
#endif
        default:
            BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: Unsupported ring type\n");
    }

    return BDMF_ERR_OK;
}

/* frees allocated ring and resets descriptor in SRAM */
int rdp_drv_dhd_helper_ring_destroy(uint32_t radio_idx, rdpa_dhd_ring_type_t ring_type, uint32_t ring_size)
{
    ring_descriptor_t *descriptor = NULL;
    int rc = BDMF_ERR_OK;
    uint32_t entry_size, ring_alloc_size;

    rc = rdp_drv_dhd_ring_get(radio_idx, ring_type, &descriptor, &ring_size, &entry_size);
    if (rc)
        return rc;

    RDD_BTRACE("radio_idx = %d, ring_size = %d\n", radio_idx, ring_size);

    /* create an array of ring elements */
    if (!descriptor->base)
        return BDMF_ERR_ALREADY;

    ring_alloc_size = descriptor->size_of_entry * ring_size;
    if (ring_type == rdpa_dhd_cpu_tx_cmpl
#ifdef FWSPC_SUPPORT
        /* FWSPC cnf (response) rings are Runner-produced (H2S): inline 16-bit write index at base */
        || ring_type == rdpa_dhd_cpu_fwspc_in_cnf || ring_type == rdpa_dhd_cpu_fwspc_out_cnf
#endif
        )
        ring_alloc_size += sizeof(descriptor->shadow_write_idx);

    descriptor->shadow_read_idx = 0;
    descriptor->shadow_write_idx = 0;
    descriptor->ring_id = 0;
    descriptor->num_of_entries = 0;
    descriptor->num_of_entries_mask = 0;
    descriptor->size_of_entry   = 0;

    switch(ring_type)
    {
        case rdpa_dhd_cpu_tx:
                rdd_dhd_cpu_tx_post_ring_init(radio_idx, descriptor, 0);
            break;

        case rdpa_dhd_cpu_tx_cmpl:
                rdd_dhd_complete_ring_init(radio_idx, descriptor, 0);
            break;
#ifdef DHD_PCAP_SUPPORT
        case rdpa_dhd_cpu_pcap_tx:
                rdd_dhd_pcap_tx_ring_init(radio_idx, descriptor, 0);
            break;

        case rdpa_dhd_cpu_pcap_rx:
                rdd_dhd_pcap_rx_ring_init(radio_idx, descriptor, 0);
            break;
#endif
#ifdef FWSPC_SUPPORT
        case rdpa_dhd_cpu_fwspc_in_req:
        case rdpa_dhd_cpu_fwspc_in_cnf:
        case rdpa_dhd_cpu_fwspc_out_req:
        case rdpa_dhd_cpu_fwspc_out_cnf:
                rdd_dhd_fwspc_ring_init(radio_idx, ring_type, descriptor, 0);
            break;
#endif
        default:
            BDMF_TRACE_RET(BDMF_ERR_PARM, "ERROR: Unsupported ring type\n");
    }

    /* Ensure Runner-SRAM descriptor clear is globally visible before freeing
     * the ring buffer, so Runner cannot DMA into freed memory. */
    WMB();
    rdp_mm_aligned_free((void *)descriptor->base, ring_alloc_size);

    descriptor->base = 0;

    return 0;
}

/* Reads number of dropped packets for given ssid/radio pair */
uint32_t rdp_drv_dhd_helper_ssid_tx_dropped_packets_get(uint32_t radio_idx, uint32_t ssid)
{
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    uint32_t cntr_id;

    RDD_BTRACE("radio_idx = %d, ssid = %d\n", radio_idx, ssid);

    cntr_id = DHD_CNTR_DHD_TX_DROP_0_SSID_0 + radio_idx*16 + ssid;
    drv_cntr_counter_read(CNTR_GROUP_DHD_CNTRS, cntr_id, cntr_arr);
    return (uint32_t)cntr_arr[0];
}

/* Prepares PD to send to QM */
static void rdp_drv_dhd_cpu_tx_set_packet_descriptor(const rdpa_dhd_tx_post_info_t *info, void* data, DHD_CPU_QM_DESCRIPTOR_STRUCT *cpu_tx_descriptor,
    int32_t free_index, uint16_t pkt_length)
{
    bdmf_phys_addr_t phy_addr;
    uint32_t addr_hi, addr_lo;

    phy_addr = RDD_VIRT_TO_PHYS(data);
    GET_ADDR_HIGH_LOW(addr_hi, addr_lo, phy_addr);

    cpu_tx_descriptor->cpu_msg = 0;
    cpu_tx_descriptor->cpu_msg_type = 0;
    cpu_tx_descriptor->flow_ring_id = info->flow_ring_id;
    cpu_tx_descriptor->valid = 1;
    cpu_tx_descriptor->packet_length = pkt_length;
    cpu_tx_descriptor->pkt_id = free_index;
    cpu_tx_descriptor->abs_ptr2 = ((addr_hi & 0xff) << (32 - DHD_CPU_QM_DESCRIPTOR_ABS_PTR1_F_WIDTH)) | (addr_lo >> (DHD_CPU_QM_DESCRIPTOR_ABS_PTR1_F_WIDTH));
    cpu_tx_descriptor->radio_idx = info->radio_idx;
    cpu_tx_descriptor->seqnum = info->seqnum;
    cpu_tx_descriptor->abs_ptr1 = addr_lo;

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
    cpu_tx_descriptor->spdsvc = info->is_spdsvc_setup_packet;
#endif
}


#if defined(CONFIG_CPU_RX_FROM_XPM)
void rdp_drv_dhd_convert_bufmng_cnt(const rdpa_dhd_tx_post_info_t *info, DHD_CPU_QM_DESCRIPTOR_STRUCT *cpu_tx_descriptor, bdmf_sysb sysb)
{
    ddr_token_info_t *token_info;
    uint8_t *pdata;
    int32_t token_idx;

    if (cpu_tx_descriptor->bufmng_cnt)
    {
        /* If is_fpm_buf is set, it means bdmf_sysb_data_hw_recycle_prep was called and the skb was released.
         * In that case, we must use fpm_idx instead of calling bdmf_sysb_to_pktbuf(sysb).
         * If is_fpm_buf is not set, the skb was not released, so we can safely use bdmf_sysb_to_pktbuf(sysb). */
        if (cpu_tx_descriptor->is_fpm_buf)
        {
            /* skb was already released, use stored fpm_idx */
            token_idx = cpu_tx_descriptor->fpm_idx;
        }
        else
        {
            /* skb was not released, we can safely use bdmf_sysb_to_pktbuf */
            pdata = (uint8_t *)bdmf_sysb_to_pktbuf(sysb);
            token_idx = drv_xpm_buffer_virt_to_id(pdata);
            BUG_ON(token_idx < 0);
        }

        token_info = drv_xpm_ddr_token_info_get((uint32_t)token_idx);
        BUG_ON(!token_info || token_info->bufmng_cnt_id == BDMF_INDEX_UNASSIGNED);

        /* re-assign bufmng cnt id */
        drv_xpm_bufmng_update_cpu_free_cnt(token_info->bufmng_cnt_id, token_info->pool_id);
        token_info->bufmng_cnt_id = BUF_MNG_WLAN_0_CNTR + info->radio_idx*2;

        /* Order store to token_info before flush; flush pushes metadata to DDR
         * so Runner reads correct bufmng_cnt_id (non-coherent) */
        WMB();
        bdmf_dcache_flush((unsigned long)token_info, sizeof(ddr_token_info_t));
    }
}
#endif

static uint8_t *add_llc_snap_header(bdmf_sysb sysb, uint32_t *pkt_length_p)
{
    uint16_t eth_type;
    uint8_t *source, *dest;
    uint16_t pkt_length = *pkt_length_p;

    /* LLCSNAP insertion */
    source = (uint8_t *) bdmf_sysb_data(sysb);
    dest = source - DOT11_LLC_SNAP_HDR_LEN;

    pkt_length += DOT11_LLC_SNAP_HDR_LEN;
    eth_type = ((uint16_t *)(source))[ETHER_TYPE_WORD];

    edasacopy32(source, dest);

    /* default oui */
    ((uint32_t *)(dest))[4] = htonl(_ctl_oui3.u32);

    /* ethernet payload length: 2B */
    ((uint16_t *)(dest))[6] = htons(pkt_length - RDD_LAYER2_HEADER_MINIMUM_LENGTH);

    /* dsap = 0xaa ssap = 0xaa: 2B copy */
    ((uint16_t *)(dest))[7] = (uint16_t)0xAAAA; /* no need for __swap2bytes */

    /* Set OUI[2] for Bridge Tunnel */
    if (IS_BRIDGE_TUNNEL(eth_type))
    {
        ((uint8_t *)(dest))[19] = BRIDGE_TUNNEL_OUI2;
    }

    *pkt_length_p = pkt_length;
    return dest;
}

#define DHD_BACKUP_ENTRY_SIZE 24

/* Send packet to dongler callback
*  assigns skb_index from the pull and sends message to runner
*  with data_ptr , pkt_id via QM
*/
int rdp_drv_dhd_cpu_tx_descriptor_prepare(const rdpa_dhd_tx_post_info_t *info, bdmf_sysb sysb, uint32_t *pkt_length,
    DHD_CPU_QM_DESCRIPTOR_STRUCT *cpu_tx_descriptor, int check_hw_buffer, void **data_ptr)
{
    uint32_t free_index = (uint32_t)BDMF_INDEX_UNASSIGNED;
    uint8_t *dest;
    uint32_t radio_idx = info->radio_idx;

    RDD_BTRACE("info = %px (radio_idx = %d, flow_ring_id = %d, ssid_if_idx = %d), buffer = %px, pkt_length = %d, rdp_drv_dhd_skb_free_indexes_cntr = %d\n", info,
        radio_idx, info->flow_ring_id, info->ssid_if_idx, sysb, *pkt_length, rdp_drv_dhd_skb_free_indexes_cntr[radio_idx]);


    if (llcsnap_enable[radio_idx])
    {
        dest = add_llc_snap_header(sysb, pkt_length);
    }
    else
    {
        dest = (uint8_t *) bdmf_sysb_data(sysb);
    }

#ifdef DHD_LEGACY_BQ_MEM
    /* Flush packet data to DDR so Runner DMA can read it (non-coherent) */
    bdmf_dcache_flush((unsigned long)dest, *pkt_length);
#else
    /* Flush packet data + headroom backup area to DDR (non-coherent).
     * Also invalidates cache lines so CPU won't later evict dirty lines over
     * the DHD_BACKUP_ENTRY that Runner firmware writes in the headroom. */
    bdmf_dcache_flush((unsigned long)(dest - DHD_BACKUP_ENTRY_SIZE),
                      *pkt_length + DHD_BACKUP_ENTRY_SIZE);
#endif

    cpu_tx_descriptor->is_fpm_buf = 0;
    cpu_tx_descriptor->bufmng_cnt = 0;

#ifndef RDP_SIM
    cpu_tx_descriptor->wifi_priority = buf_wifi_priority_get(sysb);
#endif

#if defined(CONFIG_CPU_RX_FROM_XPM)
    {
        uint8_t *pdata;
        ddr_token_info_t *token_info;
        int32_t token_idx;

        /* Use bdmf_sysb_to_pktbuf to get the buffer base. This function uses skb->head (which
         * is stable and doesn't change) rather than skb->data (which can be modified, e.g., by
         * add_llc_snap_header). In _ReadPacketFromRing, info->data = BCM_PSTART_TO_PDATA(buffer_base).
         * In dol_hlpr_alloc_skb, skb->head = info->data - BCM_PKT_HEADROOM = buffer_base + 64.
         * So skb->head points to buffer_base + BCM_PKT_HEADROOM_OFFSET, not the buffer base.
         * bdmf_sysb_to_pktbuf applies BCM_PHEAD_TO_PSTART(skb->head) to convert it back to buffer_base. */
        pdata = (uint8_t *)bdmf_sysb_to_pktbuf(sysb);

        /* check if XPM buffer and get fpm_pool */
        if ((check_hw_buffer) && (rdpa_cpu_buffer_is_hw_buffer((void *)pdata)))
        {
            cpu_tx_descriptor->bufmng_cnt = 1;

            /* Fill FPM info */
            /* Since rdpa_cpu_buffer_is_hw_buffer returned true, invalid token_idx is a bug */
            token_idx = drv_xpm_buffer_virt_to_id(pdata);
            BUG_ON(token_idx < 0);
            token_info = drv_xpm_ddr_token_info_get((uint32_t)token_idx);
            BUG_ON(!token_info || token_info->bufmng_cnt_id == BDMF_INDEX_UNASSIGNED);
            cpu_tx_descriptor->fpm_pool = token_info->pool_id;

            if (likely(bdmf_sysb_data_hw_recycle_prep(sysb)))
            {
                /* skb free success , data(FPM)  will be freed by runner */
                rdp_drv_dhd_cpu_tx_set_packet_descriptor(info, (void *)dest, cpu_tx_descriptor, token_idx, *pkt_length);
                cpu_tx_descriptor->is_fpm_buf = 1;
                cpu_tx_descriptor->fpm_idx = token_idx;
            }
        }
    }
#endif

    bdmf_fastlock_lock(&wlan_ucast_lock);

    /* FPM buffers will be released by runner on tx_complete */
    if (!cpu_tx_descriptor->is_fpm_buf)
    {
        if  (unlikely(rdp_drv_dhd_skb_free_indexes_cntr[radio_idx] == 0))
        {
            rdp_drv_dhd_no_free_skb_counter[radio_idx]++;
            bdmf_fastlock_unlock(&wlan_ucast_lock);

            RDD_BTRACE("index overflow, total_no_free_indx_counter = %d\n", rdp_drv_dhd_no_free_skb_counter[radio_idx]);
            return BDMF_ERR_OVERFLOW;
        }

        /* get skb pointer list free index */
        free_index = rdp_drv_dhd_skb_fifo_table[radio_idx][rdp_drv_dhd_skb_free_indexes_head_ptr[radio_idx]].free_skb_index;

        if (unlikely(free_index >= RDD_CPU_TX_SKB_LIMIT_DEFAULT))
        {
            bdmf_print("ERROR: RDD_cpu_tx  allocated SKB: idx=0x%x, head_ptr=0x%x\n", free_index,
                  rdp_drv_dhd_skb_free_indexes_head_ptr[radio_idx]);
            bdmf_fastlock_unlock(&wlan_ucast_lock);

            BUG();
        }

        rdp_drv_dhd_skb_free_indexes_head_ptr[radio_idx] = (rdp_drv_dhd_skb_free_indexes_head_ptr[radio_idx] + 1) &
            (RDD_CPU_TX_SKB_LIMIT_DEFAULT - 1);

        rdp_drv_dhd_skb_free_indexes_cntr[radio_idx]--;

        /* save buffer ptr and data ptr */
        rdp_drv_dhd_skb_fifo_table[radio_idx][free_index].cpu_tx_skb_pointer = (void *)sysb;

        rdp_drv_dhd_cpu_tx_set_packet_descriptor(info, (void *)dest, cpu_tx_descriptor, free_index, *pkt_length);
    }

    *data_ptr = (void *)dest;

    bdmf_fastlock_unlock(&wlan_ucast_lock);

    return 0;
}

#if defined(RDP_UFC)
/* prepare packet descriptor for cpu_tx */
int rdp_drv_ring_cpu_tx_sq_dhd_descriptor_prepare(const rdpa_dhd_tx_post_info_t *info, bdmf_sysb sysb, uint32_t  pkt_length,
    RING_CPU_TX_DESCRIPTOR_STRUCT *ring_cpu_tx_descriptor)
{
    uint8_t *dest;
    uint32_t radio_idx = info->radio_idx;
    uintptr_t data_phys_addr;
    uintptr_t sysb_phys_addr;

    RDD_BTRACE("info = %px (radio_idx = %d, flow_ring_id = %d, ssid_if_idx = %d), buffer = %px, pkt_length = %d, rdp_drv_dhd_skb_free_indexes_cntr = %d\n", info,
        radio_idx, info->flow_ring_id, info->ssid_if_idx, sysb, pkt_length, rdp_drv_dhd_skb_free_indexes_cntr[radio_idx]);

    if (llcsnap_enable[radio_idx])
    {
        dest = add_llc_snap_header(sysb, &pkt_length);
    }
    else
    {
        dest = (uint8_t *) bdmf_sysb_data(sysb);
    }

    /* Flush packet data to DDR so Runner DMA can read it (non-coherent) */
    bdmf_dcache_flush((unsigned long)dest, pkt_length);

    data_phys_addr = RDD_VIRT_TO_PHYS(dest);
    sysb_phys_addr = RDD_VIRT_TO_PHYS(sysb);
    GET_ADDR_HIGH_LOW(ring_cpu_tx_descriptor->pkt_buf_ptr_high, ring_cpu_tx_descriptor->pkt_buf_ptr_low, data_phys_addr);
    GET_ADDR_HIGH_LOW(ring_cpu_tx_descriptor->sk_buf_ptr_high, ring_cpu_tx_descriptor->sk_buf_ptr_low, sysb_phys_addr);

    ring_cpu_tx_descriptor->is_egress = 1;
    ring_cpu_tx_descriptor->packet_length = pkt_length;
    ring_cpu_tx_descriptor->fpm_fallback = 1;
    ring_cpu_tx_descriptor->sbpm_copy = 0;
    ring_cpu_tx_descriptor->abs = 1;
    ring_cpu_tx_descriptor->is_service_queue = 1;
    ring_cpu_tx_descriptor->is_dhd_sq = 1;
    ring_cpu_tx_descriptor->dhd_sq_flowring_8_0 = info->flow_ring_id;
    ring_cpu_tx_descriptor->dhd_sq_flowring_9 = info->flow_ring_id >> 9;
    ring_cpu_tx_descriptor->dhd_sq_radio_idx = info->radio_idx;
#ifndef RDP_SIM
    ring_cpu_tx_descriptor->dhd_sq_wifi_priority = buf_wifi_priority_get(sysb);
    ring_cpu_tx_descriptor->service_queue_id = bdmf_sysb_sq_id_mark_get((bdmf_sysb)sysb);
#endif

    return 0;
}
#endif

int rdp_drv_dhd_cpu_tx_validate_occupancy(uint32_t radio_idx, DHD_CPU_QM_DESCRIPTOR_STRUCT *cpu_tx_descriptor)
{
    ring_descriptor_t *descriptor = &g_dhd_cpu_tx_post_ring_desc[radio_idx];
    uint16_t read_idx;

    /* num_of_entries should be power of 2 */
    if (((descriptor->shadow_write_idx + 1) & descriptor->num_of_entries_mask) == descriptor->shadow_read_idx)
    {
        /* Rings looks full - update read index from runner */
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_READ_G(read_idx, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

        descriptor->shadow_read_idx = read_idx;

        if (((descriptor->shadow_write_idx + 1) & descriptor->num_of_entries_mask) == descriptor->shadow_read_idx)
        {
            /* Ring really full - fail sending packet */
            return BDMF_ERR_OVERFLOW;
        }
    }

    return BDMF_ERR_OK;
}

void rdp_drv_dhd_cpu_tx_descriptor_send(uint32_t radio_idx, DHD_CPU_QM_DESCRIPTOR_STRUCT *cpu_tx_descriptor)
{
    ring_descriptor_t *descriptor = &g_dhd_cpu_tx_post_ring_desc[radio_idx];
    DHD_CPU_QM_DESCRIPTOR_STRUCT *entry_ptr;

    RDD_BTRACE("read_ptr=%d, write_ptr=%d\n", descriptor->shadow_read_idx, descriptor->shadow_write_idx);

    entry_ptr = (DHD_CPU_QM_DESCRIPTOR_STRUCT *)(descriptor->base + descriptor->shadow_write_idx*descriptor->size_of_entry);

    swap_4_words((uint32_t *)cpu_tx_descriptor, (uint32_t *)entry_ptr);

    /* Flush ring entry to DDR so Runner sees it (ring is dma_alloc_coherent
     * memory — defensive flush, harmless on non-cacheable mappings) */
    bdmf_dcache_flush((unsigned long)entry_ptr, sizeof(DHD_CPU_QM_DESCRIPTOR_STRUCT));

    descriptor->shadow_write_idx = (descriptor->shadow_write_idx + 1) & descriptor->num_of_entries_mask;

    /* Ensure ring entry store + flush has reached DDR before Runner reads it.
     * Non-coherent: dsb st waits for cache-maintenance completion (dmb only orders).
     * Coherent: wmb() ensures store ordering through the coherency fabric. */
#ifndef CONFIG_BCM_CACHE_COHERENCY
#ifndef RDP_SIM
    dma_wmb();
#endif
#else
    wmb();
#endif
    RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_WRITE_G(descriptor->shadow_write_idx, RDD_DHD_CPU_TX_POST_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    rdp_runner_cpu_task_wakeup(get_runner_idx(dhd_tx_post_runner_image), DHD_TX_POST_0_THREAD_NUMBER + g_dhd_hw_config.radio_to_db_idx_map[radio_idx]);
}

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
void rdp_drv_dhd_spdsvc_free_index_set(uint16_t free_index)
{
    bdmf_fastlock_lock(&wlan_ucast_lock);
    spdsvc_free_index = free_index;
    bdmf_fastlock_unlock(&wlan_ucast_lock);
}
#endif

void rdd_drv_dhd_free_index_return(uint32_t radio_idx, DHD_CPU_QM_DESCRIPTOR_STRUCT *cpu_tx_descriptor)
{
    bdmf_fastlock_lock(&wlan_ucast_lock);
    if (!cpu_tx_descriptor->is_fpm_buf)
    {
        rdp_drv_dhd_skb_fifo_table[radio_idx][rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx]].free_skb_index  = cpu_tx_descriptor->pkt_id;
        rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx]++;
        rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx] &= (RDD_CPU_TX_SKB_LIMIT_DEFAULT - 1);
    }

    bdmf_fastlock_unlock(&wlan_ucast_lock);
}

/* RDPA callback to return information about
*  next complete from Tx complete message
*  function pulls next complete message from CPU ring,
*  returns index to pool, free skb in case packet was dropped and
*  returns skb pointer with buffer type otherwise
*/
int rdp_drv_dhd_helper_dhd_complete_message_get(rdpa_dhd_complete_data_t *dhd_complete_info)
{
    /* Read entry from DHD tx complete ring and fill dhd_complete_info structure */
    int rc = BDMF_ERR_OK;
    ring_descriptor_t *descriptor = &g_dhd_complete_ring_desc[dhd_complete_info->radio_idx];
    DHD_COMPLETE_RING_ENTRY_STRUCT *entry_ptr;
    uint32_t request_id_buffer_type, drop_ind = 1;
    uint16_t index_to_free = 0;
    uint8_t buf_type = 0;
    void *txp = 0;
    uint32_t radio_idx = dhd_complete_info->radio_idx;
#if defined(CONFIG_CPU_RX_FROM_XPM)
    uint32_t no_budget = 0;
#endif

    bdmf_fastlock_lock(&wlan_ucast_lock);

    if (descriptor->shadow_read_idx == descriptor->shadow_write_idx)
    {
        /* Invalidate Runner-written write_idx from cache to get fresh DDR value */
        bdmf_dcache_inv((unsigned long)descriptor->write_idx, sizeof(uint16_t));
        descriptor->shadow_write_idx = __swap2bytes(*(descriptor->write_idx)) & descriptor->num_of_entries_mask;
        /* Ensure write_idx load completes before reading ring entries below */
        RMB();
    }

    /* coverity[sleep] - False positive: bdmf_trace is verified to be atomic in this context */
    RDD_BTRACE("read_ptr=%d, write_ptr=%d\n", descriptor->shadow_read_idx,
        descriptor->shadow_write_idx);

    while ((descriptor->shadow_read_idx != descriptor->shadow_write_idx) && (drop_ind))
    {
        /* First 16 bits of the ring are used for the write index. The rest of the memory is for the ring entries */
        entry_ptr = (DHD_COMPLETE_RING_ENTRY_STRUCT *)((uint8_t *)descriptor->base +
            sizeof(descriptor->shadow_write_idx) + descriptor->shadow_read_idx*descriptor->size_of_entry);

        /* Invalidate entry from cache to read Runner-written completion data */
        bdmf_dcache_inv((unsigned long)entry_ptr, sizeof(DHD_COMPLETE_RING_ENTRY_STRUCT));
        /* Ensure invalidate completes before reading entry fields */
        RMB();

        RDD_DHD_COMPLETE_RING_ENTRY_RING_VALUE_READ_DDR_H(request_id_buffer_type, entry_ptr);
        buf_type = RDD_DHD_COMPLETE_RING_ENTRY_BUFFER_TYPE_L_READ(request_id_buffer_type);

        if (buf_type == DHD_TX_POST_HOST_BUFFER_VALUE)
        {
            /* It is a buffer from offloaded ring - release an index and pass the ptr to DHD */
            index_to_free = request_id_buffer_type & (RDD_CPU_TX_SKB_LIMIT_DEFAULT - 1);

#if defined(CONFIG_BCM_SPDSVC_SUPPORT)
            if (index_to_free == spdsvc_free_index)
            {
                BDMF_TRACE_NOTE("spdsvc packet returns idx = %d\n", index_to_free);
                spdsvc_free_index = -1;
#if (CHIP_VER < RDP_GEN_100)
                rdd_wlan_spdsvc_gen_complete();
#endif
            }
#endif

            RDD_DHD_COMPLETE_RING_ENTRY_DROP_READ_DDR_H(drop_ind, entry_ptr);

            /* Debug feature - pointer validity check */
            if (likely(rdp_drv_dhd_skb_fifo_table[radio_idx][index_to_free].cpu_tx_skb_pointer != NULL))
            {
                /* free index in SW ring*/
                rdp_drv_dhd_skb_fifo_table[radio_idx][rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx]].free_skb_index  = index_to_free;

                /* set ptr to SKB buffer ptr + indication of HOST_BUFFER value */
                txp = (void *)(rdp_drv_dhd_skb_fifo_table[radio_idx][index_to_free].cpu_tx_skb_pointer);
                rdp_drv_dhd_skb_fifo_table[radio_idx][index_to_free].cpu_tx_skb_pointer = NULL;

                /* increment counters */
                rdp_drv_dhd_skb_free_indexes_cntr[radio_idx]++;
                rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx]++;
                rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx] &= (RDD_CPU_TX_SKB_LIMIT_DEFAULT - 1);
            }
            else
            {
                txp = 0;
                BDMF_TRACE_NOTE("ERROR: rdd dhd helper radio_idx=%d: release of not allocated SKB: idx=%d, ptr=%d\n", radio_idx, index_to_free,
                    rdp_drv_dhd_skb_free_indexes_release_ptr[radio_idx]);
                rc = BDMF_ERR_ALREADY;
#ifdef RDP_SIM
                rc = BDMF_ERR_INTERNAL;
#endif
            }

            if ((drop_ind) && (txp))
            {
#if defined(CONFIG_CPU_RX_FROM_XPM)
                //RDD_BTRACE("Packet dropped, ptr=%px\n", txp);
                RDD_DHD_COMPLETE_RING_ENTRY_NO_BUDGET_READ_DDR_H(no_budget, entry_ptr);
                /* avoid bufmng decrement on release if dropped due to no budget */
                if (no_budget)
                {
                    uint8_t *pdata;

                    /* Use bdmf_sysb_to_pktbuf to get the buffer base. This function uses skb->head (which
                     * is stable and doesn't change) rather than skb->data (which can be modified).
                     * In _ReadPacketFromRing, info->data = BCM_PSTART_TO_PDATA(buffer_base).
                     * In dol_hlpr_alloc_skb, skb->head = info->data - BCM_PKT_HEADROOM = buffer_base + 64.
                     * So skb->head points to buffer_base + BCM_PKT_HEADROOM_OFFSET, not the buffer base.
                     * bdmf_sysb_to_pktbuf applies BCM_PHEAD_TO_PSTART(skb->head) to convert it back to buffer_base. */
                    pdata = (uint8_t *)bdmf_sysb_to_pktbuf(txp);

                    if (likely(rdpa_cpu_buffer_is_hw_buffer((void *)pdata)))
                    {
                        ddr_token_info_t *token_info;
                        int32_t token_idx;

                        /* Since rdpa_cpu_buffer_is_hw_buffer returned true, invalid token_idx is a bug */
                        token_idx = drv_xpm_buffer_virt_to_id(pdata);
                        BUG_ON(token_idx < 0);
                        token_info = drv_xpm_ddr_token_info_get((uint32_t)token_idx);
                        BUG_ON(!token_info || token_info->bufmng_cnt_id == BDMF_INDEX_UNASSIGNED);
                        token_info->bufmng_cnt_id = BDMF_INDEX_UNASSIGNED;
                    }
                }
#endif
               bdmf_sysb_free((bdmf_sysb)txp);
            }
        }
        else
        {
            txp = 0;
            drop_ind = 0;
        }

        descriptor->shadow_read_idx++;
        /* num_of_entries should be power of 2 */
        descriptor->shadow_read_idx &= descriptor->num_of_entries_mask;
    }

    if (drop_ind)
    {
        rc = BDMF_ERR_ALREADY;
    }
    else
    {
        if (txp == NULL)
        {
            BDMF_TRACE_NOTE("Unexpected Tx Complete NULL ptr: radio_idx = %d, read_idx = %d, request_id = %x\n",
                            radio_idx, descriptor->shadow_read_idx, dhd_complete_info->request_id);
            rc = BDMF_ERR_ALREADY;
        }

        /* Set the return parameters. */
        dhd_complete_info->request_id = request_id_buffer_type;
        dhd_complete_info->buf_type = buf_type;
        dhd_complete_info->txp = txp;
        RDD_DHD_COMPLETE_RING_ENTRY_STATUS_READ_DDR_H(dhd_complete_info->status, entry_ptr);
        RDD_DHD_COMPLETE_RING_ENTRY_FLOW_RING_ID_READ_DDR_H(dhd_complete_info->flow_ring_id, entry_ptr);
    }

    /* Update read index for FW */
    RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE_G(descriptor->shadow_read_idx, RDD_DHD_CPU_RECYCLE_RING_DESCRIPTOR_TABLE_ADDRESS_ARR, radio_idx);

    bdmf_fastlock_unlock(&wlan_ucast_lock);

    return rc;
}

/* RDPA callback to return next captured Tx/Rx packet
*/
int rdp_drv_dhd_helper_dhd_pcap_packet_get(rdpa_dhd_pcap_data_t *dhd_pcap_info)
{
#ifdef DHD_PCAP_SUPPORT
    /* Read entry from DHD tx complete ring and fill dhd_complete_info structure */
    int rc = BDMF_ERR_OK;
    ring_descriptor_t *descriptor;
    uint32_t radio_idx = dhd_pcap_info->radio_idx;
    CPU_RING_DESCRIPTOR_STRUCT *entry;
    DHD_PCAP_RING_ENTRY_STRUCT *entry_ptr;
    uint32_t info, info1, info2, pool_id;

    if (dhd_pcap_info->pcap_type == PCAP_TX_COPY_PKT)
    {
        entry = ((CPU_RING_DESCRIPTOR_STRUCT *)RDD_DHD_PCAP_TX_RING_DESCRIPTOR_TABLE_PTR(get_runner_idx(dhd_complete_runner_image))) + radio_idx;
        descriptor = &g_dhd_pcap_tx_ring_desc[radio_idx];
    }
    else
    {
        entry = ((CPU_RING_DESCRIPTOR_STRUCT *)RDD_DHD_PCAP_RX_RING_DESCRIPTOR_TABLE_PTR(get_runner_idx(dhd_complete_runner_image))) + radio_idx;
        descriptor = &g_dhd_pcap_rx_ring_desc[radio_idx];
    }

    if (descriptor->shadow_read_idx == descriptor->shadow_write_idx)
    {
        /* Read Runner-updated write_idx from SRAM */
        RDD_CPU_RING_DESCRIPTOR_WRITE_IDX_READ(descriptor->shadow_write_idx, entry);
        /* Ensure write_idx load completes before reading ring entries below */
        RMB();
    }

    RDD_BTRACE("read_ptr=%d, write_ptr=%d\n", descriptor->shadow_read_idx,
        descriptor->shadow_write_idx);

    if (descriptor->shadow_read_idx != descriptor->shadow_write_idx)
    {
        entry_ptr = (DHD_PCAP_RING_ENTRY_STRUCT *)(descriptor->base + descriptor->shadow_read_idx*descriptor->size_of_entry);

        /* Invalidate entry from cache to read Runner-written PCAP data */
        bdmf_dcache_inv((unsigned long)entry_ptr, sizeof(DHD_PCAP_RING_ENTRY_STRUCT));
        /* Ensure invalidate completes before reading entry fields */
        RMB();

        RDD_DHD_PCAP_RING_ENTRY_INFO2_READ_DDR_H(info2, entry_ptr);
        RDD_DHD_PCAP_RING_ENTRY_PKT_ID_LEN_READ_DDR_H(info1, entry_ptr);
        RDD_DHD_PCAP_RING_ENTRY_INFO_READ_DDR_H(info, entry_ptr);

        dhd_pcap_info->pkt_offset = RDD_DHD_PCAP_RING_ENTRY_SOP_OFFSET_L_READ(info);
        dhd_pcap_info->flags = RDD_DHD_PCAP_RING_ENTRY_STATUS_L_READ(info);
        pool_id = RDD_DHD_PCAP_RING_ENTRY_POOL_ID_L_READ(info);
        dhd_pcap_info->buf_type = RDPA_DHD_TX_POST_BPM_BUFFER_VALUE;
        dhd_pcap_info->data_buf_len = drv_xpm_get_buf_size_by_pool(pool_id);
        dhd_pcap_info->pkt_id = RDD_DHD_PCAP_RING_ENTRY_PKT_ID_L_READ(info1);
        dhd_pcap_info->pkt_len = RDD_DHD_PCAP_RING_ENTRY_PKT_LEN_L_READ(info1);
        dhd_pcap_info->seq_num = RDD_DHD_PCAP_RING_ENTRY_SEQ_NUM_L_READ(info2);

        dhd_pcap_info->txp = (uint8_t *)drv_xpm_buffer_id_to_virt(dhd_pcap_info->pkt_id);

        /* Invalidate XPM packet buffer to read Runner-written packet data (non-coherent) */
        bdmf_dcache_inv((unsigned long)dhd_pcap_info->txp, dhd_pcap_info->data_buf_len);

        RDD_BTRACE("pcap_packet_get %s: sop: %d, flags: %d, xpm_size: %d, pkt_id: 0x%x, ptr: %px\n",
                        dhd_pcap_info->pcap_type == PCAP_TX_COPY_PKT ? "TX" : "RX",
                        dhd_pcap_info->pkt_offset, dhd_pcap_info->flags,
                        dhd_pcap_info->data_buf_len, dhd_pcap_info->pkt_id, dhd_pcap_info->txp);

        RDD_BTRACE_BUF("PCAP pkt", dhd_pcap_info->txp + dhd_pcap_info->pkt_offset, 128);

        descriptor->shadow_read_idx++;
        /* num_of_entries should be power of 2 */
        descriptor->shadow_read_idx &= descriptor->num_of_entries_mask;

        /* Update read index for runner */
        RDD_CPU_RING_DESCRIPTOR_READ_IDX_WRITE(descriptor->shadow_read_idx, entry);
    }
    else
    {
        rc = BDMF_ERR_ALREADY;
    }

    return rc;
#else
    return BDMF_ERR_ALREADY;
#endif
}
