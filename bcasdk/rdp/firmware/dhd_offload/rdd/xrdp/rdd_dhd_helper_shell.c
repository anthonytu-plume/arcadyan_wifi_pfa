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



#include "bdmf_shell.h"
#include "rdd.h"
#include "dhd_defs.h"
#include "rdpa_dhd_helper_basic.h"
#include "rdp_drv_proj_cntr.h"
#include "rdd_dhd_helper.h"
#include "rdp_drv_dhd.h"


extern void *g_dhd_tx_post_mgmt_fr_base_ptr[RDPA_MAX_DHD_OFFL_RADIOS];
extern uint32_t g_dhd_tx_post_mgmt_arr_entry_count[RDPA_MAX_DHD_OFFL_RADIOS];

bdmfmon_enum_val_t bdmfmon_enum_switch_table[] = {
    { .name = "off", .val = 0},
    { .name = "on", .val = 1},
    { .name = "read", .val = 2},
    { .name = "reset", .val = 3},
    BDMFMON_ENUM_LAST
};

#define MAKE_BDMF_SHELL_CMD_NOPARM(dir, cmd, help, cb) \
    bdmfmon_cmd_add(dir, cmd, cb, help, NULL, NULL)

#define MAKE_BDMF_SHELL_CMD(dir, cmd, help, cb, parms...)   \
{                                                           \
    static bdmfmon_cmd_parm_t cmd_parms[] = {               \
        parms,                                              \
        BDMFMON_PARM_LIST_TERMINATOR                        \
    };                                                      \
    bdmfmon_cmd_add(dir, cmd, cb, help, NULL, cmd_parms); \
}

extern void rdpa_common_update_cntr_results_uint32_offset(void *stat_buf, void *accumulated_buf, uint32_t stat_offset_in_bytes, uint32_t buf_size, uint32_t cntr_result);
extern void rdpa_common_update_cntr_results_uint32(uint32_t *stat_buf, uint32_t *accumulative_stat_buf, uint32_t cntr_result);
extern void rdpa_common_reset_cntr_results_uint32(void *accumulative_stat_buf, uint32_t stat_offset_in_bytes);
rdpa_dhd_data_stat_t *rdpa_get_accumulative_dhd_data_stat(uint32_t radio_idx);

static DHD_COMPLETE_COMMON_RADIO_ENTRY_STRUCT *get_dhd_complete_radio_entry(uint32_t radio_idx)
{
    DHD_COMPLETE_COMMON_RADIO_DATA_STRUCT *radio_instance_table_ptr;

    radio_instance_table_ptr = (DHD_COMPLETE_COMMON_RADIO_DATA_STRUCT *)RDD_DHD_COMPLETE_COMMON_RADIO_DATA_PTR(get_runner_idx(dhd_complete_runner_image));

#if (RDPA_MAX_DHD_OFFL_RADIOS == 1)
    return &radio_instance_table_ptr->entry;
#else
    return &radio_instance_table_ptr->entry[radio_idx];
#endif
}

static int _rdd_print_dhd_tx_post_desc(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    void *desc_ptr;

    uint32_t radio_idx, ring_id, desc_num, desc_id;
    uint32_t val, num_items;
    rdpa_dhd_flring_cache_t *entry_ptr;
    char tx_post_cwi32_format_header[128] = { "if_id    request_id   eth_hdr_0    eth_hdr_1    eth_hdr_2    eth_hdr_3  flags    addr_low     data_len  flow_info\n" };
    char tx_post_hwspc_format_header[128] = { "if_id    request_id   eth_type  flags    addr_low  addr_hi   data_len  flow_info\n" };

    char **str_format;
    char *tx_post_format_str_single[] = {     "msg_type                 = 0x%4.4x\n",
                                              "if_id                    = 0x%4.4x\n",
                                              "request_id               = 0x%8.8x\n",
                                              "tx_eth_hdr_0             = 0x%8.8x\n",
                                              "tx_eth_hdr_1             = 0x%8.8x\n",
                                              "tx_eth_hdr_2             = 0x%8.8x\n",
                                              "tx_eth_hdr_3             = 0x%4.4x\n",
                                              "flags                    = 0x%4.4x\n",
                                              "data_buf_addr_low        = 0x%8.8x\n",
                                              "data_buf_addr_hi         = 0x%8.8x\n",
                                              "data_len                 = 0x%4.4x\n",
                                              "flow_info                = 0x%4.4x\n"};

    char *tx_post_format_str_multi[] = {      "0x%4.4x   ",
                                              "0x%4.4x   ",
                                              "0x%8.8x   ",
                                              "0x%8.8x   ",
                                              "0x%8.8x   ",
                                              "0x%8.8x   ",
                                              "0x%4.4x     ",
                                              "0x%4.4x   ",
                                              "0x%8.8x   ",
                                              "0x%8.8x   ",
                                              "0x%4.4x    ",
                                              "0x%4.4x\n"};


    radio_idx = (uint32_t)parm[0].value.unumber;
    ring_id = (uint32_t)parm[1].value.unumber;
    desc_num = (uint32_t)parm[2].value.unumber;
    num_items = (uint32_t)parm[3].value.number;

    str_format = (num_items == 1) ? tx_post_format_str_single : tx_post_format_str_multi;

    entry_ptr = (rdpa_dhd_flring_cache_t *)g_dhd_tx_post_mgmt_fr_base_ptr[radio_idx] + ring_id;

    bdmf_session_print(session, "TX POST descriptor\n");

    if (num_items > 1)
    {
        if (flow_ring_format[radio_idx] == FR_FORMAT_WI_CWI32)
        {
            bdmf_session_print(session, "%s", tx_post_cwi32_format_header);
        }
        else
        {
            bdmf_session_print(session, "%s", tx_post_hwspc_format_header);
        }
    }

    for (desc_id = desc_num; desc_id < desc_num + num_items; desc_id++)
    {
        switch (flow_ring_format[radio_idx])
        {
            case FR_FORMAT_WI_CWI32: /* Compact Work Item with 32b haddr */
            {
    #ifdef PHYS_ADDR_64BIT
                desc_ptr =
                    (DHD_TX_POST_DESCRIPTOR_CWI32_STRUCT *)RDD_PHYS_TO_VIRT(((uint64_t)__swap4bytes(entry_ptr->base_addr_high) << 32) +
                    __swap4bytes(entry_ptr->base_addr_low)) + desc_id;
    #else
                desc_ptr = (DHD_TX_POST_DESCRIPTOR_CWI32_STRUCT *)RDD_PHYS_TO_VIRT(__swap4bytes(entry_ptr->base_addr_low)) + desc_id;
    #endif
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_IF_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[1], val);
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[2], val);
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_TX_ETH_HDR_0_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[3], val);
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_TX_ETH_HDR_1_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[4], val);
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_TX_ETH_HDR_2_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[5], val);
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_TX_ETH_HDR_3_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[6], val);
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_FLAGS_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[7], val);
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_DATA_BUF_ADDR_LOW_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[8], __swap4bytes(val));
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_DATA_LEN_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[10], __swap2bytes(val));
                RDD_DHD_TX_POST_DESCRIPTOR_CWI32_FLOW_INFO_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[11], __swap2bytes(val));
                break;
            }

            case FR_FORMAT_WI_HWSPC: /* HWSPC Work Item */
            {
    #ifdef PHYS_ADDR_64BIT
                desc_ptr =
                    (DHD_TX_POST_DESCRIPTOR_HWSPC_STRUCT *)RDD_PHYS_TO_VIRT(((uint64_t)__swap4bytes(entry_ptr->base_addr_high) << 32) +
                    __swap4bytes(entry_ptr->base_addr_low)) + desc_id;
    #else
                desc_ptr = (DHD_TX_POST_DESCRIPTOR_HWSPC_STRUCT *)RDD_PHYS_TO_VIRT(__swap4bytes(entry_ptr->base_addr_low)) + desc_id;
    #endif
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_IF_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[1], val);
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[2], val);
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_ETH_TYPE_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[6], val);
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_FLAGS_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[7], val);
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_LOW_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[8], __swap4bytes(val));
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_HIGH_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[9], __swap4bytes(val));
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_DATA_LEN_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[10], __swap2bytes(val));
                RDD_DHD_TX_POST_DESCRIPTOR_HWSPC_FLOW_INFO_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[11], __swap2bytes(val));
                break;
            }
        } /* switch item_type */
    }

    return 0;
}

static int _rdd_print_dhd_tx_complete_desc(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    DHD_COMPLETE_COMMON_RADIO_ENTRY_STRUCT *radio_instance_entry_ptr;
    void *desc_ptr;
    uint32_t desc_num, desc_id, radio_idx;
    bdmf_phys_addr_t base_ptr;
    void *ring_va;
    uint32_t addr_lo, addr_hi;
    uint32_t val, num_items;

    char tx_cmpl_cwi32_ext_format_header[128] = { "request_id   fr_id      if_id    pcap_flags  bq_drain  data_addr_lsb16\n" };
    char tx_cmpl_cwi32_format_header[128] = { "request_id   fr_id      if_id    pcap_flags  bq_drain\n" };

    char **str_format;
    char *tx_cmpl_format_str_single[] = {     "request_id            = 0x%8.8x\n",
                                              "flow_ring_id          = 0x%4.4x\n",
                                              "if_id                 = 0x%4.4x\n",
                                              "pcap_flags            = 0x%4.4x\n",
                                              "bq_drain              = 0x%4.4x\n",
                                              "data_addr_lsb16       = 0x%4.4x\n"};


    char *tx_cmpl_format_str_multi[] = {      "0x%8.8x   ",
                                              "0x%4.4x     ",
                                              "0x%4.4x   ",
                                              "0x%4.4x      ",
                                              "0x%4.4x    ",
                                              "0x%4.4x  "};




    radio_idx = (uint32_t)parm[0].value.unumber;
    desc_num = (uint32_t)parm[1].value.unumber;
    num_items = (uint32_t)parm[2].value.number;

    str_format = (num_items == 1) ? tx_cmpl_format_str_single : tx_cmpl_format_str_multi;

    radio_instance_entry_ptr = get_dhd_complete_radio_entry(radio_idx);

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_LOW_READ(addr_lo, radio_instance_entry_ptr);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_TX_COMPLETE_FR_BASE_PTR_HIGH_READ(addr_hi, radio_instance_entry_ptr);

#ifdef PHYS_ADDR_64BIT
    base_ptr = ((uint64_t)addr_hi << 32) + addr_lo;
#else
    addr_hi = 0;
    base_ptr = addr_lo | addr_hi;
#endif

    bdmf_session_print(session, "TX COMPLETE descriptor\n");

    ring_va = g_dhd_complete_priv[radio_idx].tx_cmpl_ring_base;
    if (!ring_va)
    {
        bdmf_session_print(session, "TX Complete ring of radio %u is not configured (base_ptr 0x%llx)\n", radio_idx, (unsigned long long)base_ptr);
        return BDMF_ERR_NOENT;
    }

    if (num_items > 1)
    {
        if (tx_cmpl_ext[radio_idx] == 1)
        {
            bdmf_session_print(session, "%s", tx_cmpl_cwi32_ext_format_header);
        }
        else
        {
            bdmf_session_print(session, "%s", tx_cmpl_cwi32_format_header);
        }
    }

    for (desc_id = desc_num; desc_id < desc_num + num_items; desc_id++)
    {
        switch (tx_cmpl_ext[radio_idx])
        {
            case 1: /* Extended WI */
            {
                desc_ptr = (DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT_STRUCT *)ring_va + desc_id;

                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[0], val);
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT_FLOW_RING_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[1], __swap2bytes(val));
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT_IF_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[2], val);
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT_PCAP_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[3], val);
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT_BQ_DRAIN_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[4], val);
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_EXT_DATA_BUF_ADDR_LSB16_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[5], val);
                bdmf_session_print(session, "\n");
                break;
            }

            case 0: /* Normal WI */
            {
                desc_ptr = (DHD_TX_COMPLETE_DESCRIPTOR_CWI32_STRUCT *)ring_va + desc_id;

                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[0], val);
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_FLOW_RING_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[1], __swap2bytes(val));
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_IF_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[2], val);
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_PCAP_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[3], val);
                RDD_DHD_TX_COMPLETE_DESCRIPTOR_CWI32_BQ_DRAIN_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[4], val);
                bdmf_session_print(session, "\n");
                break;
            }
        }
    } /* switch item_type */

    return 0;
}

static int _rdd_print_dhd_rx_complete_desc(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    DHD_COMPLETE_COMMON_RADIO_ENTRY_STRUCT  *radio_instance_entry_ptr;
    void  *desc_ptr;
    uint32_t desc_num, desc_id, radio_idx;
    bdmf_phys_addr_t base_ptr;
    void *ring_va;
    uint32_t addr_lo, addr_hi;
    uint32_t val, num_items;

    char rx_cmpl_cwi32_format_header[128] = { "if_id    request_id   mscs_info   data_offset   flags\n" };

    char **str_format;
    char *rx_cmpl_format_str_single[] = {     "msg_type        = 0x%4.4x\n",
                                              "if_id           = 0x%4.4x\n",
                                              "request_id      = 0x%8.8x\n",
                                              "hdr_status      = 0x%4.4x\n",
                                              "flow_ring_id    = 0x%4.4x\n",
                                              "data_len        = 0x%4.4x\n",
                                              "data_offset     = 0x%4.4x\n",
                                              "flags           = 0x%4.4x\n",
                                              "rx_status_0     = 0x%8.8x\n",
                                              "rx_status_1     = 0x%8.8x\n",
                                              "dma_done_mark   = 0x%8.8x\n",
                                              "mscs_info       = 0x%4.4x\n"};


    char *rx_cmpl_format_str_multi[] = {      "0x%4.4x     ",
                                              "0x%4.4x   ",
                                              "0x%8.8x   ",
                                              "0x%4.4x      ",
                                              "0x%4.4x   ",
                                              "0x%4.4x     ",
                                              "0x%4.4x        ",
                                              "0x%4.4x  ",
                                              "0x%8.8x ",
                                              "0x%8.8x ",
                                              "0x%8.8x",
                                              "0x%4.4x      "};

    radio_idx = (uint32_t)parm[0].value.unumber;
    desc_num = (uint32_t)parm[1].value.unumber;
    num_items = (uint32_t)parm[2].value.number;

    str_format = (num_items == 1) ? rx_cmpl_format_str_single : rx_cmpl_format_str_multi;

    radio_instance_entry_ptr = get_dhd_complete_radio_entry(radio_idx);

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_LOW_READ(addr_lo, radio_instance_entry_ptr);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_COMPLETE_FR_BASE_PTR_HIGH_READ(addr_hi, radio_instance_entry_ptr);

#ifdef PHYS_ADDR_64BIT
    base_ptr = ((uint64_t)addr_hi << 32) + addr_lo;
#else
    addr_hi = 0;
    base_ptr = addr_lo | addr_hi;
#endif

    bdmf_session_print(session, "RX COMPLETE descriptor\n");

    /* Use the VA cached at configuration time: the ring is a separate DMA allocation, so RDD_PHYS_TO_VIRT(base_ptr) is not valid */
    ring_va = g_dhd_complete_priv[radio_idx].rx_cmpl_ring_base;
    if (!ring_va)
    {
        bdmf_session_print(session, "RX Complete ring of radio %u is not configured (base_ptr 0x%llx)\n", radio_idx, (unsigned long long)base_ptr);
        return BDMF_ERR_NOENT;
    }

    if (num_items > 1)
    {
        bdmf_session_print(session, "%s", rx_cmpl_cwi32_format_header);
    }

    for (desc_id = desc_num; desc_id < desc_num + num_items; desc_id++)
    {
        switch (flow_ring_format[radio_idx])
        {
            case FR_FORMAT_WI_CWI32: /* Compact Work Item with 32b haddr */
            {
                desc_ptr = (DHD_RX_COMPLETE_DESCRIPTOR_CWI32_STRUCT *)ring_va + desc_id;
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32_IF_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[1], val);
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[2], val);
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32_MSCS_INFO_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[11], __swap2bytes(val));
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32_DATA_OFFSET_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[6], val);
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_CWI32_FLAGS_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[7], val);
                bdmf_session_print(session, "\n");
                break;
            }

            case FR_FORMAT_WI_HWSPC: /* HWSPC Work Item */
            {
                desc_ptr = (DHD_RX_COMPLETE_DESCRIPTOR_HWSPC_STRUCT *)ring_va + desc_id;
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_HWSPC_IF_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[1], val);
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_HWSPC_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[2], val);
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_HWSPC_MSCS_INFO_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[11], __swap2bytes(val));
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_HWSPC_DATA_OFFSET_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[6], val);
                RDD_DHD_RX_COMPLETE_DESCRIPTOR_HWSPC_FLAGS_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[7], val);
                bdmf_session_print(session, "\n");
                break;
            }
        } /* switch item_type */
    }

    return 0;
}

static int _rdd_print_dhd_rx_post_desc(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    DHD_COMPLETE_COMMON_RADIO_ENTRY_STRUCT  *radio_instance_entry_ptr;
    void                                     *desc_ptr;
    uint32_t                                 desc_num, desc_id, radio_idx;
    bdmf_phys_addr_t                         base_ptr;
    void                                     *ring_va;
    uint32_t                                 addr_lo, addr_hi;
    uint32_t val, num_items;

    char rx_post_cwi32_format_header[128] = { "request_id   data_buf_addr\n" };

    char **str_format;
    char *rx_post_format_str_single[] = {     "msg_type        = 0x%4.4x\n",
                                              "if_id           = 0x%4.4x\n",
                                              "hdr_flags       = 0x%4.4x\n",
                                              "epoch           = 0x%4.4x\n",
                                              "request_id      = 0x%8.8x\n",
                                              "meta_buf_len    = 0x%4.4x\n",
                                              "data_len        = 0x%4.4x\n",
                                              "meta_addr_low   = 0x%8.8x\n",
                                              "meta_addr_high  = 0x%8.8x\n",
                                              "data_addr_low   = 0x%8.8x\n",
                                              "data_addr_high  = 0x%8.8x\n",
                                              "data_buf_addr   = 0x%8.8x\n"};

    char *rx_post_format_str_multi[] = {      "0x%4.4x     ",
                                              "0x%4.4x      ",
                                              "0x%4.4x   ",
                                              "0x%4.4x  ",
                                              "0x%8.8x   ",
                                              "0x%4.4x        ",
                                              "0x%4.4x    ",
                                              "0x%8.8x     ",
                                              "0x%8.8x      ",
                                              "0x%8.8x     ",
                                              "0x%8.8x",
                                              "0x%8.8x"};

    radio_idx = (uint32_t)parm[0].value.unumber;
    desc_num = (uint32_t)parm[1].value.unumber;
    num_items = (uint32_t)parm[2].value.number;

    str_format = (num_items == 1) ? rx_post_format_str_single : rx_post_format_str_multi;

    radio_instance_entry_ptr = get_dhd_complete_radio_entry(radio_idx);

    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_BASE_PTR_LOW_READ(addr_lo, radio_instance_entry_ptr);
    RDD_DHD_COMPLETE_COMMON_RADIO_ENTRY_RX_POST_FR_BASE_PTR_HIGH_READ(addr_hi, radio_instance_entry_ptr);

#ifdef PHYS_ADDR_64BIT
    base_ptr = ((uint64_t)addr_hi << 32) + addr_lo;
#else
    addr_hi = 0;
    base_ptr = addr_lo | addr_hi;
#endif

    bdmf_session_print(session, "RX POST descriptor\n");

    /* Use the VA cached at configuration time: the ring is a separate DMA allocation, so RDD_PHYS_TO_VIRT(base_ptr) is not valid */
    ring_va = g_dhd_rx_post_ring_priv[radio_idx].ring_base;
    if (!ring_va)
    {
        bdmf_session_print(session, "RX Post ring of radio %u is not configured (base_ptr 0x%llx)\n", radio_idx, (unsigned long long)base_ptr);
        return BDMF_ERR_NOENT;
    }

    if (num_items > 1)
    {
        bdmf_session_print(session, "%s", rx_post_cwi32_format_header);
    }

    for (desc_id = desc_num; desc_id < desc_num + num_items; desc_id++)
    {
        switch (flow_ring_format[radio_idx])
        {
            case FR_FORMAT_WI_CWI32: /* Compact Work Item with 32b haddr */
            {
                desc_ptr = (DHD_RX_POST_DESCRIPTOR_CWI32_STRUCT *)ring_va + desc_id;
                RDD_DHD_RX_POST_DESCRIPTOR_CWI32_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[4], val);
                RDD_DHD_RX_POST_DESCRIPTOR_CWI32_DATA_BUF_ADDR_LOW_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[11], __swap4bytes(val));
                bdmf_session_print(session, "\n");
                break;
            }

            case FR_FORMAT_WI_HWSPC: /* HWSPC Work Item */
            {
                desc_ptr = (DHD_RX_POST_DESCRIPTOR_HWSPC_STRUCT *)ring_va + desc_id;
                RDD_DHD_RX_POST_DESCRIPTOR_HWSPC_REQUEST_ID_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[4], val);
                RDD_DHD_RX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_LOW_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[9], __swap4bytes(val));
                RDD_DHD_RX_POST_DESCRIPTOR_HWSPC_DATA_BUF_ADDR_HIGH_READ_DDR_H(val, desc_ptr);
                bdmf_session_print(session, str_format[10], __swap4bytes(val));
                bdmf_session_print(session, "\n");
                break;
            }
        } /* switch item_type */
    }

    return 0;
}


static int _rdd_print_dhd_general_counters(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t radio_idx;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    rdpa_dhd_data_stat_t result_to_print = {};
    rdpa_dhd_data_stat_t *accumulative_buf;
    uint32_t total_used_by_radio = 0;

    radio_idx = (uint32_t)parm[0].value.unumber;

    bdmf_session_print(session, "General DHD counters\n");

    bdmf_session_print(session, "Radio %u\n", radio_idx);

    accumulative_buf = rdpa_get_accumulative_dhd_data_stat(radio_idx);
    if (!accumulative_buf)
        return BDMF_ERR_PARM;

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_POST_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_post_packets, &accumulative_buf->dhd_tx_post_packets, (uint32_t)cntr_arr[0]);

    bdmf_session_print(session, "\tTX_POST packets = %u\n", result_to_print.dhd_tx_post_packets);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_COMPLETE_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_complete_packets, &accumulative_buf->dhd_tx_complete_packets, (uint32_t)cntr_arr[0]);

    bdmf_session_print(session, "\tTX_COMPLETE packets = %u\n", result_to_print.dhd_tx_complete_packets);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_CMPL_DUMMY_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_cmpl_dummy_packets, &accumulative_buf->dhd_tx_cmpl_dummy_packets, (uint32_t)cntr_arr[0]);

    bdmf_session_print(session, "\tTX_COMPLETE dummy packets = %u\n", result_to_print.dhd_tx_cmpl_dummy_packets);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_RX_COMPLETE_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_rx_complete_packets, &accumulative_buf->dhd_rx_complete_packets, (uint32_t)cntr_arr[0]);

    bdmf_session_print(session, "\tRX_COMPLETE packets = %u\n", result_to_print.dhd_rx_complete_packets);

    result_to_print.dhd_tx_high_prio_fpm_used = 0;
    result_to_print.dhd_tx_fpm_used = 0;
    result_to_print.dhd_tx_total_fpm_used = 0;

#ifdef BUFMNG_HW_RUNNER_SUPPORT
    ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_0_CNTR + radio_idx*2, &result_to_print.dhd_tx_fpm_used);
    ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_HIGH_0_CNTR + radio_idx*2, &result_to_print.dhd_tx_high_prio_fpm_used);
    ag_drv_cnpl_cnpl_stat_ctrs_val_get(BUF_MNG_WLAN_RX_0_CNTR + radio_idx, &result_to_print.dhd_rx_fpm_used);
#else
    drv_cntr_counter_read(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_TX_FPM_USED_0 + radio_idx, cntr_arr);
    result_to_print.dhd_tx_fpm_used = (uint32_t)cntr_arr[0];
    drv_cntr_counter_read(CNTR_GROUP_SYNC_CTR, SYNC_CTR_GROUP_DHD_RX_FPM_USED_0 + radio_idx, cntr_arr);
    result_to_print.dhd_rx_fpm_used = (uint32_t)cntr_arr[0];
#endif
    total_used_by_radio = result_to_print.dhd_tx_fpm_used + result_to_print.dhd_tx_high_prio_fpm_used;
    rdd_dhd_helper_tx_total_fpm_used_get(radio_idx, total_used_by_radio, &result_to_print.dhd_tx_total_fpm_used);

    bdmf_session_print(session, "\tTx FPM in use (norm:high:total) = %u:%u:%u\n", result_to_print.dhd_tx_fpm_used,
                       result_to_print.dhd_tx_high_prio_fpm_used, result_to_print.dhd_tx_total_fpm_used);

    bdmf_session_print(session, "\tHost buffers in use = %u\n", rdp_drv_dhd_get_num_avail_host_buffers(radio_idx));

    bdmf_session_print(session, "\tRx FPM buffers in use = %u\n", result_to_print.dhd_rx_fpm_used);

#ifdef DHD_PCAP_SUPPORT
    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_PCAP_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_pcap_packets, &accumulative_buf->dhd_tx_pcap_packets, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_RX_PCAP_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_rx_pcap_packets, &accumulative_buf->dhd_rx_pcap_packets, (uint32_t)cntr_arr[0]);

    if (result_to_print.dhd_tx_pcap_packets)
    {
        bdmf_session_print(session, "\tPCAP Tx packets = %u\n", result_to_print.dhd_tx_pcap_packets);
    }
    if (result_to_print.dhd_rx_pcap_packets)
    {
        bdmf_session_print(session, "\tPCAP Rx packets = %u\n", result_to_print.dhd_rx_pcap_packets);
    }
#endif

    return 0;
}


static int _rdd_print_dhd_drop_counters(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t radio_idx, i, cntr_id, non_zero = 0;
    uint64_t cntr_arr[MAX_NUM_OF_COUNTERS_PER_READ] = {};
    rdpa_dhd_ssid_tx_dropped_t result_ssid;
    rdpa_dhd_data_stat_t result_to_print;
    rdpa_dhd_data_stat_t *accumulative_buf;
    uint32_t dhd_tx_fr_full_0_ac_offset[] =
    {
        offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_bk_full),
        offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_be_full),
        offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_vi_full),
        offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_vo_full),
        offsetof(rdpa_dhd_data_stat_t, dhd_tx_fr_ac_bc_mc_full)
    };

    radio_idx = (uint32_t)parm[0].value.unumber;

    bdmf_session_print(session, "SSID drop counters\n");

    bdmf_session_print(session, "Radio %u\n", radio_idx);

    accumulative_buf = rdpa_get_accumulative_dhd_data_stat(radio_idx);

    if (!accumulative_buf)
        return BDMF_ERR_PARM;

    non_zero = 0;
    for (i = 0; i < DHD_MAX_SSID_NUM; i++)
    {
        cntr_id = DHD_CNTR_DHD_TX_DROP_0_SSID_0 + radio_idx*DHD_MAX_SSID_NUM + i; /*here should be 16 to keep hw/sw counters allignment*/
        drv_cntr_counter_read(CNTR_GROUP_DHD_CNTRS, cntr_id, cntr_arr);
        result_ssid[i] = (uint32_t)cntr_arr[0]; /*not supported accumulation for this counter*/
        if (result_ssid[i])
        {
          non_zero = 1;
          bdmf_session_print(session, "\tSSID%d = %u\n", i, result_ssid[i]);
        }
    }

    if (!non_zero)
    {
      bdmf_session_print(session, "\tNo Drops for any SSID\n");
    }

    bdmf_session_print(session, "AC Flow Ring Full counters\n");


    bdmf_session_print(session, "Radio %u\n", radio_idx);

    non_zero = 0;
    for (i = 0; i < 5; i++)
    {
    	uint32_t cntr_val;
        cntr_id = DHD_CNTR_DHD_TX_FR_FULL_0_AC_0 + radio_idx*5 + i;
        drv_cntr_counter_read(CNTR_GROUP_DHD_CNTRS, cntr_id, cntr_arr);
        rdpa_common_update_cntr_results_uint32_offset(&result_to_print, accumulative_buf, dhd_tx_fr_full_0_ac_offset[i], sizeof(rdpa_dhd_data_stat_t), (uint32_t)cntr_arr[0]);
        cntr_val = *(uint32_t *)((uint8_t *)&result_to_print + dhd_tx_fr_full_0_ac_offset[i]);
        if (cntr_val)
        {
          non_zero = 1;
          bdmf_session_print(session, "\tAC%u = %u\n", i, cntr_val);
        }
    }
    if (!non_zero)
    {
      bdmf_session_print(session, "\tNo Drops for any AC\n");
    }

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_DROP_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_drop_packets, &accumulative_buf->dhd_tx_drop_packets, (uint32_t)cntr_arr[0]);
    bdmf_session_print(session, "\tTotal runner packets drops = %u\n", result_to_print.dhd_tx_drop_packets);

    result_to_print.dhd_tx_host_drop_packets = rdp_drv_dhd_get_num_dropped_host_pkts(radio_idx);
    bdmf_session_print(session, "\tTotal host packets drops = %u\n", result_to_print.dhd_tx_host_drop_packets);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_BQ_TX_DROP_PKTS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_bq_tx_drop_packets, &accumulative_buf->dhd_bq_tx_drop_packets, (uint32_t)cntr_arr[0]);
    bdmf_session_print(session, "\tTotal AQM packets drops = %u\n", result_to_print.dhd_bq_tx_drop_packets);

    drv_cntr_counter_read(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_RX_ALLOC_FAIL_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_rx_alloc_fail, &accumulative_buf->dhd_rx_alloc_fail, (uint32_t)cntr_arr[0]);
    bdmf_session_print(session, "\tFPM alloc failed for radio %u = %u\n", radio_idx, result_to_print.dhd_rx_alloc_fail);

    drv_cntr_counter_read(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_FPM_DROP_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_fpm_drop, &accumulative_buf->dhd_tx_fpm_drop, (uint32_t)cntr_arr[0]);
    bdmf_session_print(session, "\tFPM congestion normal prio drops for radio %u = %u\n", radio_idx, result_to_print.dhd_tx_fpm_drop);

    drv_cntr_counter_read(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_HIGH_PRIO_FPM_DROP_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_high_prio_fpm_drop, &accumulative_buf->dhd_tx_high_prio_fpm_drop, (uint32_t)cntr_arr[0]);
    bdmf_session_print(session, "\tFPM congestion high prio and mcast drops for radio %u = %u\n", radio_idx, result_to_print.dhd_tx_high_prio_fpm_drop);

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    drv_cntr_counter_read(CNTR_GROUP_DHD_CNTRS, DHD_CNTR_DHD_TX_RDC_DROP_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_rdc_drop, &accumulative_buf->dhd_tx_rdc_drop, (uint32_t)cntr_arr[0]);
    bdmf_session_print(session, "\tRunner DQM control drops for radio %u = %u\n", radio_idx, result_to_print.dhd_tx_rdc_drop);
#endif

#ifdef DHD_PCAP_SUPPORT
    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_TX_PCAP_DROPS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_tx_pcap_drops, &accumulative_buf->dhd_tx_pcap_drops, (uint32_t)cntr_arr[0]);

    drv_cntr_counter_read(CNTR_GROUP_GENERAL, GENERAL_COUNTER_DHD_RX_PCAP_DROPS_0 + radio_idx, cntr_arr);
    rdpa_common_update_cntr_results_uint32(&result_to_print.dhd_rx_pcap_drops, &accumulative_buf->dhd_rx_pcap_drops, (uint32_t)cntr_arr[0]);

    bdmf_session_print(session, "\tPCAP Tx drops = %u\n", result_to_print.dhd_tx_pcap_drops);
    bdmf_session_print(session, "\tPCAP Rx drops = %u\n", result_to_print.dhd_rx_pcap_drops);
#endif

    return 0;
}

static int _rdd_print_dhd_flow_rings_cache(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t radio_idx, i, print_all, db_idx;
    DHD_FLOW_RING_CACHE_LKP_ENTRY_STRUCT *cache_lkp_ptr, cache_lkp;
    DHD_FLOW_RING_CACHE_CTX_ENTRY_STRUCT *cache_ctx_ptr, ctx_entry;
    DHD_AUX_INFO_CACHE_ENTRY_STRUCT *aux_info_ptr, aux_info = {};
    uint32_t aqm_mode = 0, max_phy_ring_items = 0, aqm_drop_counter = 0, aqm_cur_delay = 0;
    uint32_t l4s_mark_counter = 0, bq_l_num_entries = 0;

    radio_idx = (uint32_t)parm[0].value.unumber;
    print_all = (uint32_t)parm[1].value.number;

    db_idx = rdd_dhd_helper_get_db_idx(radio_idx);
    bdmf_session_print(session, "FlowRings Cache radio = %d, db_idx = %d\n", radio_idx, db_idx);

    cache_lkp_ptr = (DHD_FLOW_RING_CACHE_LKP_ENTRY_STRUCT *)RDD_DHD_FLOW_RING_CACHE_LKP_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));
    cache_ctx_ptr = (DHD_FLOW_RING_CACHE_CTX_ENTRY_STRUCT *)RDD_DHD_FLOW_RING_CACHE_CTX_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));
    aux_info_ptr = (DHD_AUX_INFO_CACHE_ENTRY_STRUCT *)RDD_DHD_AUX_INFO_CACHE_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));

    bdmf_session_print(session,
        "Index  Radio   Ring_ID  Inv  Base        PhySize  TotalSize   Flags       SSID  RD_Idx  WR_Idx  BQ_cnt  AQM_Mode  MaxPhyItems  AQM_drops   CurDelay  L4S_BQ_cnt  L4S_marks\n");
    bdmf_session_print(session,
        "==========================================================================================================================================================================\n");


    cache_lkp_ptr += db_idx*16;
    cache_ctx_ptr += db_idx*16;
    aux_info_ptr += db_idx*16;

    for (i = 0; i < 16; i++, cache_lkp_ptr++, cache_ctx_ptr++, aux_info_ptr++)
    {
        /* Read Flowring cache entry */
        RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_FLOW_RING_ID_READ(cache_lkp.flow_ring_id, cache_lkp_ptr);
        RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_INVALID_READ(cache_lkp.invalid, cache_lkp_ptr);
        if ((print_all) || (!cache_lkp.invalid))
        {
            bdmf_session_print(session, "%-5d  %-5d   %-7d  %-3d  ", i, radio_idx, cache_lkp.flow_ring_id, cache_lkp.invalid);

            /* Read FlowRing context entry */
            RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_FLOW_RING_BASE_LOW_READ(ctx_entry.flow_ring_base_low, cache_ctx_ptr);
            RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_SIZE_READ(ctx_entry.size, cache_ctx_ptr);
            RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_FLAGS_READ(ctx_entry.flags, cache_ctx_ptr);
            RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_SSID_READ(ctx_entry.ssid, cache_ctx_ptr);
            RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_RD_IDX_READ(ctx_entry.rd_idx, cache_ctx_ptr);
            RDD_DHD_FLOW_RING_CACHE_CTX_ENTRY_WR_IDX_READ(ctx_entry.wr_idx, cache_ctx_ptr);

            RDD_DHD_AUX_INFO_CACHE_ENTRY_BACKUP_NUM_ENTRIES_READ(aux_info.backup_num_entries, aux_info_ptr);
            RDD_DHD_AUX_INFO_CACHE_ENTRY_PHY_SIZE_READ(aux_info.phy_size, aux_info_ptr);

    #ifdef XRDP_WLAN_AQM
            RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_MODE_READ(aqm_mode, aux_info_ptr);
            RDD_DHD_AUX_INFO_CACHE_ENTRY_MAX_PHY_RING_ITEMS_READ(max_phy_ring_items, aux_info_ptr);
            RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_DROP_COUNTER_READ(aqm_drop_counter, aux_info_ptr);
            RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_CUR_DELAY_READ(aqm_cur_delay, aux_info_ptr);
    #endif
    #ifdef XRDP_WLAN_L4S
            RDD_DHD_AUX_INFO_CACHE_ENTRY_BQ_L_NUM_ENTRIES_READ(bq_l_num_entries, aux_info_ptr);
            RDD_DHD_AUX_INFO_CACHE_ENTRY_L4S_MARK_COUNTER_READ(l4s_mark_counter, aux_info_ptr);
    #endif

            bdmf_session_print(session, "0x%-8x  %-7d  %-9d   0x%-8x  %-4d  %-6d  %-6d  %-6d  %-6d    %-9d    %-9d   %-8d  %-10d  %-9d\n",
                ctx_entry.flow_ring_base_low, aux_info.phy_size, ctx_entry.size, ctx_entry.flags, ctx_entry.ssid, ctx_entry.rd_idx, ctx_entry.wr_idx,
                aux_info.backup_num_entries, aqm_mode, max_phy_ring_items, aqm_drop_counter, (aqm_cur_delay*128)/1000, bq_l_num_entries, l4s_mark_counter);
        }
    }

    return 0;
}

static int _rdd_print_dhd_flow_rings_ddr(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    int i;
    uint32_t radio_idx, drop_cntr = 0, delay = 0, aqm_mode = 0, max_phy_ring_items = 0, l4s_mark_cntr = 0, bq_l_cnt = 0;
    rdpa_dhd_flring_cache_t *entry_ptr;

    radio_idx = (uint32_t)parm[0].value.unumber;

    entry_ptr = (rdpa_dhd_flring_cache_t *)g_dhd_tx_post_mgmt_fr_base_ptr[radio_idx];
    if (!entry_ptr)
    {
        bdmf_session_print(session, "ERROR: Radio ring pointer is uninitialized.\n");
        return -1;
    }

    bdmf_session_print(session, "Total of %d rings allocated.  Displaying enabled rings only.\n", g_dhd_tx_post_mgmt_arr_entry_count[radio_idx]);
    bdmf_session_print(session, "Ring_ID  Radio  Base         PhySize  TotalSize  Flags         SSID  BQ_cnt  AQM_Mode  MaxPhyItems  AQM_drops   "
                       "CurDelay  L4S_BQ_cnt  L4S_marks\n");
    bdmf_session_print(session, "================================================================================================================"
                       "===============================\n");

    for (i = 2; i < g_dhd_tx_post_mgmt_arr_entry_count[radio_idx]; i++)
    {
        /* Short circuit if we come across an uninitialized ring descriptor */
        if (!entry_ptr[i].base_addr_low)
        {
            bdmf_session_print(session, "Invalid base address found, exitting.\n");
            break;
        }

        if (!(__swap2bytes(entry_ptr[i].flags) & FLOW_RING_FLAG_DISABLED))
        {
#ifdef XRDP_WLAN_AQM
            drop_cntr = (entry_ptr[i].aqm_drop_counter[0] << 16) + (entry_ptr[i].aqm_drop_counter[1] << 8) + entry_ptr[i].aqm_drop_counter[2];
            delay = (__swap2bytes(entry_ptr[i].aqm_cur_delay))*128/1000;
            aqm_mode = entry_ptr[i].aqm_mode;
            max_phy_ring_items = __swap2bytes(entry_ptr[i].max_phy_ring_items);
#endif
#ifdef RDPA_DHD_HELPER_FEATURE_L4S_SUPPORT
            bq_l_cnt = __swap2bytes(entry_ptr[i].bq_l_num_entries);
            l4s_mark_cntr = (entry_ptr[i].l4s_mark_counter[0] << 16) + (entry_ptr[i].l4s_mark_counter[1] << 8) + entry_ptr[i].l4s_mark_counter[2];
#endif

            bdmf_session_print(session, "%7d  %5d  0x%08x   %-7d  %-8d   0x%-10x  %-4d  %-6d  %-6d    %-9d    %-9d   %-8d  %-10d  %-9d\n",
                i,
                radio_idx,
                __swap4bytes(entry_ptr[i].base_addr_low),
                __swap2bytes(entry_ptr[i].phy_ring_size),
                __swap2bytes(entry_ptr[i].items),
                __swap2bytes(entry_ptr[i].flags) & ~FLOW_RING_FLAG_SSID_MASK,
                (__swap2bytes(entry_ptr[i].flags) & FLOW_RING_FLAG_SSID_MASK) >> FLOW_RING_FLAG_SSID_SHIFT,
                __swap2bytes(entry_ptr[i].backup_num_entries),
                aqm_mode,
                max_phy_ring_items,
                drop_cntr,
                delay,
                bq_l_cnt,
                l4s_mark_cntr);
        }
    }
    return 0;
}

static int _rdd_set_dhd_fpm_th(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t  low_th, high_th, excl_th;

    low_th = (uint32_t)parm[0].value.unumber;
    high_th = (uint32_t)parm[1].value.unumber;
    excl_th = (uint32_t)parm[2].value.unumber;

    return rdd_dhd_helper_fpm_thresholds_set(low_th, high_th, excl_th);
}

static int _rdd_get_dhd_fpm_th(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t low_th, high_th, excl_th;
    uint32_t used;

    rdd_dhd_helper_fpm_thresholds_get(&low_th, &high_th, &excl_th);
    rdd_dhd_helper_tx_total_fpm_used_get(BDMF_ERR_PARM, 0, &used);

    bdmf_session_print(session, "DHD FPM low threshold = %d, high threshold = %d, excl threshold = %d, used = %d\n", low_th, high_th, excl_th, used);

    return 0;
}

#if defined(BUFMNG_HW_RUNNER_SUPPORT)
static int _rdd_get_dhd_dqm_hwm(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t hwm[4], val;
    uint32_t *entry;

    int core_id, i;

    for (i = 0; i < 4; i++)
    {
        hwm[i] = 0;

        /* search for max value on all cores */
        for (core_id = 0; core_id < NUM_OF_RUNNER_CORES; core_id++)
        {
            if (RDD_BUFMNG_STATUS_TABLE_ADDRESS_ARR[core_id] == INVALID_TABLE_ADDRESS)
                continue;

            entry = (uint32_t *)(DEVICE_ADDRESS((rdp_runner_core_addr[core_id] + RDD_BUFMNG_STATUS_TABLE_ADDRESS_ARR[core_id])));

            RDD_BUFMNG_STATUS_ENTRY_MAX_DHD_TX_QUEUE_OCCUPANCY_READ(val, entry, i);

            hwm[i] = hwm[i] < val ? val : hwm[i];
        }
    }

    bdmf_session_print(session, "DHD Tx Post DQM high-water marks = %d:%d:%d:%d\n", hwm[0], hwm[1], hwm[2], hwm[3]);

    return 0;
}
#endif

static int _rdd_set_dhd_coalescing_params(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint16_t  radio_idx, coal_thresh, coal_timeout;

    radio_idx = (uint32_t)parm[0].value.unumber;
    coal_thresh = (uint32_t)parm[1].value.unumber;
    coal_timeout = (uint32_t)parm[2].value.unumber;

    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_MAX_COUNT_WRITE_G(coal_thresh, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);
    RDD_DHD_POST_COMMON_RADIO_ENTRY_COALESCING_TIMEOUT_WRITE_G(coal_timeout, RDD_DHD_POST_COMMON_RADIO_DATA_ADDRESS_ARR, radio_idx);

    return 0;
}

#ifdef XRDP_WLAN_AQM
static int _rdd_dhd_aqm(bdmf_session_handle session, const bdmfmon_cmd_parm_t parm[], uint16_t n_parms)
{
    uint32_t  radio_idx, switch_val, fr_id, max_items, i, db_idx;
    uint32_t aqm_mode = 0, max_phy_ring_items = 0, found, drop_cnt, prob, sel_prob, cur_delay, prev_delay, bq_cnt;
#ifdef XRDP_WLAN_L4S
    uint32_t bq_l_cnt = 0, l4s_marks = 0, wdrr_credit_raw = 0;
#endif
    DHD_FLOW_RING_CACHE_LKP_ENTRY_STRUCT *cache_lkp_ptr, cache_lkp;
    DHD_AUX_INFO_CACHE_ENTRY_STRUCT *aux_info_ptr;

    radio_idx = (uint32_t)parm[0].value.unumber;
    fr_id = (uint32_t)parm[1].value.number;
    switch_val = (uint32_t)parm[2].value.number;
    max_items = (uint32_t)parm[3].value.number;

    cache_lkp_ptr = (DHD_FLOW_RING_CACHE_LKP_ENTRY_STRUCT *)RDD_DHD_FLOW_RING_CACHE_LKP_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));
    aux_info_ptr = (DHD_AUX_INFO_CACHE_ENTRY_STRUCT *)RDD_DHD_AUX_INFO_CACHE_TABLE_PTR(get_runner_idx(dhd_tx_post_runner_image));
    db_idx = rdd_dhd_helper_get_db_idx(radio_idx);

    cache_lkp_ptr += db_idx*16;
    aux_info_ptr += db_idx*16;

    found = 0;
    for (i = 0; i < 16; i++, cache_lkp_ptr++, aux_info_ptr++)
    {
        /* Read Flowring cache entry */
        RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_FLOW_RING_ID_READ(cache_lkp.flow_ring_id, cache_lkp_ptr);
        RDD_DHD_FLOW_RING_CACHE_LKP_ENTRY_INVALID_READ(cache_lkp.invalid, cache_lkp_ptr);

        if ((!cache_lkp.invalid) && (cache_lkp.flow_ring_id == fr_id))
        {
            found = 1;
            break;
        }
    }

    if (!found)
    {
        bdmf_session_print(session, "Radio = %d, FR_id = %d not found in cache\n", radio_idx, fr_id);
        return 0;
    }

    if (switch_val == 2) /* read */
    {
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_MODE_READ(aqm_mode, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_MAX_PHY_RING_ITEMS_READ(max_phy_ring_items, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_DROP_COUNTER_READ(drop_cnt, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_PROBABILITY_READ(prob, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_PACKET_SELECT_PROBABILITY_READ(sel_prob, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_CUR_DELAY_READ(cur_delay, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_PREV_DELAY_READ(prev_delay, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_BACKUP_NUM_ENTRIES_READ(bq_cnt, aux_info_ptr);

        bdmf_session_print(session, "Radio: %d, FR_id: %d, mode: %d, max_phy: %d, bq_cnt: %d, drop_cnt: %d, cur_delay: %d, prev_delay: %d, prob: %d, sel_prob: %d\n",
                           radio_idx, fr_id, aqm_mode, max_phy_ring_items, bq_cnt, drop_cnt, cur_delay, prev_delay, prob, sel_prob);
#ifdef XRDP_WLAN_L4S
        RDD_DHD_AUX_INFO_CACHE_ENTRY_BQ_L_NUM_ENTRIES_READ(bq_l_cnt, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_L4S_MARK_COUNTER_READ(l4s_marks, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_WDRR_CREDIT_READ(wdrr_credit_raw, aux_info_ptr);
        bdmf_session_print(session, "  L4S: bq_l_cnt: %d, l4s_marks: %d, wdrr_credit: %d\n",
                           bq_l_cnt, l4s_marks, (int8_t)wdrr_credit_raw);
#endif
    }
    else if (switch_val == 0)
    {
        /* disable AQM */
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_MODE_WRITE(0, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_MAX_PHY_RING_ITEMS_WRITE(0, aux_info_ptr);
    }
    else
    {
        /* enable AQM */
        RDD_DHD_AUX_INFO_CACHE_ENTRY_AQM_MODE_WRITE(1, aux_info_ptr);
        RDD_DHD_AUX_INFO_CACHE_ENTRY_MAX_PHY_RING_ITEMS_WRITE(max_items, aux_info_ptr);
    }

    return 0;
}
#endif

void rdd_dhd_helper_shell_cmds_init(bdmfmon_handle_t rdd_dir)
{
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pdtxp", "print DHD TX POST descriptor", _rdd_print_dhd_tx_post_desc,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("ring_id", "ring id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("desc_id", "desc id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_DEFVAL("num_items", "number of items", BDMFMON_PARM_NUMBER, 0, 1));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pdrxp",   "print DHD RX POST descriptor", _rdd_print_dhd_rx_post_desc,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("desc_id", "desc id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_DEFVAL("num_items", "number of items", BDMFMON_PARM_NUMBER, 0, 1));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pdtxc",   "print DHD TX COMPLETE descriptor", _rdd_print_dhd_tx_complete_desc,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("desc_id", "desc id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_DEFVAL("num_items", "number of items", BDMFMON_PARM_NUMBER, 0, 1));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pdrxc",   "print DHD RX COMPLETE descriptor", _rdd_print_dhd_rx_complete_desc,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("desc_id", "desc id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_DEFVAL("num_items", "number of items", BDMFMON_PARM_NUMBER, 0, 1));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pddc",   "print DHD drop counters", _rdd_print_dhd_drop_counters,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pdfrc",   "print DHD Flow Rings cache", _rdd_print_dhd_flow_rings_cache,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_DEFVAL("print_all", "print all entries", BDMFMON_PARM_NUMBER, 0, 0));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pdfrd",  "print DHD Flow Rings from ddr", _rdd_print_dhd_flow_rings_ddr,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "pdgc",   "print DHD general counters", _rdd_print_dhd_general_counters,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0));
    MAKE_BDMF_SHELL_CMD(rdd_dir, "sdfl",   "set DHD FPM thresholds", _rdd_set_dhd_fpm_th,
        BDMFMON_MAKE_PARM("low_prio_limit", "low_prio_limit", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("high_prio_limit", "high_prio_limit", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("excl_prio_limit", "excl_prio_limit", BDMFMON_PARM_NUMBER, 0));
    MAKE_BDMF_SHELL_CMD_NOPARM(rdd_dir, "gdfl",  "get DHD FPM thresholds", _rdd_get_dhd_fpm_th);
#if defined(BUFMNG_HW_RUNNER_SUPPORT)
    MAKE_BDMF_SHELL_CMD_NOPARM(rdd_dir, "dhwm",  "get DHD TX POST DQM high-water marks", _rdd_get_dhd_dqm_hwm);
#endif
    MAKE_BDMF_SHELL_CMD(rdd_dir, "sdcp",   "set DHD coalescing parameters", _rdd_set_dhd_coalescing_params,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("coal_thresh", "number of doorbells to coalesce", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("coal_timeout", "coalescing timeout (msec)", BDMFMON_PARM_NUMBER, 0));
#ifdef XRDP_WLAN_AQM
    MAKE_BDMF_SHELL_CMD(rdd_dir, "daqm",   "DHD AQM settings", _rdd_dhd_aqm,
        BDMFMON_MAKE_PARM("radio_idx", "radio index", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM("ring_id", "ring id", BDMFMON_PARM_NUMBER, 0),
        BDMFMON_MAKE_PARM_ENUM_DEFVAL("switch", "aqm switch", bdmfmon_enum_switch_table, 0, "read"),
        BDMFMON_MAKE_PARM_DEFVAL("max_phy_entries", "max entries in phy FR", BDMFMON_PARM_NUMBER, 0, 0));
#endif
}

