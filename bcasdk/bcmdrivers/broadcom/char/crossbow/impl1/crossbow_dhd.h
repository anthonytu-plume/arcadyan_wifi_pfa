/*
* <:copyright-BRCM:2023:proprietary:standard
* 
*    Copyright (c) 2023 Broadcom 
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
*******************************************************************************
* File Name  : crossbow_dhd.h
*
* Description: Crossbow DHD Offload definitions
*
*******************************************************************************
*/

#ifndef __CROSSBOW_DHD_H__
#define __CROSSBOW_DHD_H__

#if defined(__KERNEL__)
#include "archer_dhd_helper.h"
#include "mpm.h"
#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
#include "bcm_async_queue.h"
#endif
#endif

//#define CC_CROSSBOW_DHD_LEGACY

// Must be consecutive
#define CROSSBOW_FW_DHD_SOCKET_ID_RADIO_0    12
#define CROSSBOW_FW_DHD_SOCKET_ID_RADIO_1    13
#define CROSSBOW_FW_DHD_SOCKET_ID_RADIO_2    14
typedef enum {
    FR_FORMAT_WI_WI64 = 0,
    FR_FORMAT_WI_CWI32,
    FR_FORMAT_WI_CWI64,
    FR_FORMAT_WI_ACWI32,
    FR_FORMAT_WI_ACWI64,
    FR_FORMAT_WI_HWSPC,
    FR_FORMAT_MAX
} crossbow_dhd_flow_ring_format_t;

typedef enum {
    DHD_MSG_TYPE_FLOW_RING_FLUSH,
    DHD_MSG_TYPE_FLOW_RING_SET_DISABLED,
    DHD_MSG_TYPE_FLOW_RING_SET_ENABLED,
    DHD_MSG_TYPE_FLOW_RING_CACHE_FLUSH,
    DHD_MSG_TYPE_FLOW_RING_UPDATE,
    DHD_MSG_TYPE_FLOW_RING_DONE,
    DHD_MSG_TYPE_MAX
} crossbow_dhd_message_type_t;

typedef struct {
    uint16_t length         : 15;
    uint16_t is_jumbo_frame : 1;
} crossbow_dhd_rx_complete_mscs_jumbo_t;

typedef struct {
    uint16_t length         : 12;
    uint16_t tid            : 3;
    uint16_t is_jumbo_frame : 1;
} crossbow_dhd_rx_complete_mscs_normal_t;

typedef union {
    crossbow_dhd_rx_complete_mscs_jumbo_t jumbo;
    crossbow_dhd_rx_complete_mscs_normal_t normal;
    uint16_t u16;
} crossbow_dhd_rx_complete_mscs_t;

typedef union {
    struct {
        crossbow_dhd_rx_complete_mscs_t mscs;
        uint8_t ssid;
        uint8_t unused;
    };
    uint32_t u32;
} crossbow_dhd_rx_complete_user_value_t;

typedef union {
    struct {
        uint32_t flow_ring_id   : 16;
        uint32_t wifi_priority  : 3;
        uint32_t timestamp_flag : 1;
        uint32_t seqnum         : 12; // flowid_override
    };
    uint32_t u32;
} crossbow_dhd_tx_post_user_value_t;

// Must match NBuffPtrType_t
#define DHD_TX_POST_BUFFER_TYPE_SKB   0  // request_id cannot be equal to 0
#define DHD_TX_POST_BUFFER_TYPE_HOST  1
#define DHD_TX_POST_BUFFER_TYPE_MPM   2
#define DHD_TX_POST_BUFFER_TYPE_FKB   3

#define CROSSBOW_DHD_IS_TX_HOST_BUFFER(_request_id)                     \
    ( (_request_id).buffer_type == DHD_TX_POST_BUFFER_TYPE_HOST )

typedef union {
    struct {
        uint32_t xaddr_lo : 8;
        uint32_t xaddr_hi : 24;
    };
    uint32_t xaddr;
} crossbow_dhd_mpm_buffer_t;

typedef union {
    struct {
        // Common to all Buffer Types
        uint32_t buffer_type    : 2;
        uint32_t timestamp_flag : 1;
        uint32_t pcap_flags     : 3;
        uint32_t reserved       : 2;
        // DHD_TX_POST_BUFFER_TYPE_HOST only
        uint32_t drop           : 1;
        uint32_t src_queue_id   : 3;  // crossbow_pd_src_queue_id_t
        uint32_t buffer_id      : 20; // see ARCHER_DHD_TX_BUFFER_TABLE_SIZE_LOG2
    };
    crossbow_dhd_mpm_buffer_t mpm_buffer;
    uint32_t u32;
} crossbow_dhd_request_id_t;

typedef struct {
    crossbow_dhd_request_id_t request_id;
    union {
        struct {
            uint16_t timestamp;
            struct {
                uint16_t flow_ring_id : 15;
                uint16_t drop : 1;
            };
        };
        uint32_t info;
    };
#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT) || defined(CC_CROSSBOW_FW_DHD_PCAP)
    uint16_t packet_addr_lo;
    uint16_t sequence_number;
#endif
} crossbow_dhd_tx_complete_queue_t;

#define CROSSBOW_DHD_TX_COMPLETE_PCAP_QUEUE_SIZE  (1 << 12)

typedef struct {
    crossbow_dhd_request_id_t request_id;
    uint16_t packet_addr_lo;
    uint16_t sequence_number;
} crossbow_dhd_tx_complete_pcap_entry_t;

typedef union {
    struct {
        uint16_t sdu_flags : 4;
        uint16_t sdu_id    : 4;
        uint16_t sdu_cnt   : 4;
        uint16_t reserved  : 4;
    };
    uint16_t u16;
} crossbow_dhd_rx_complete_pcap_flags_t;

typedef union {
    struct {
        union {
            struct {
                uint32_t xaddr_lo : 8;
                uint32_t xaddr_hi : 24;
            };
            uint32_t xaddr;
        } mpm_buffer;

        uint16_t data_offset;
        uint16_t data_length;

        crossbow_dhd_rx_complete_pcap_flags_t flags;
        uint16_t sequence_number;
    };
    uint32_t u32[3];
} crossbow_dhd_rx_complete_pcap_entry_t;

static inline crossbow_dhd_mpm_buffer_t
crossbow_dhd_request_id_mpm_buffer(crossbow_dhd_request_id_t request_id)
{
    crossbow_dhd_mpm_buffer_t mpm_buffer =
        { .xaddr = request_id.mpm_buffer.xaddr };

    mpm_buffer.xaddr_lo = 0;

    return mpm_buffer;
}

#if defined(__KERNEL__)

#if IS_ENABLED(CONFIG_BCM_DHD_CROSSBOW)

typedef struct {
    volatile void *rx_post_fr_base_ptr; // OK
    volatile void *rx_complete_fr_base_ptr; // OK
    volatile void *tx_complete_fr_base_ptr; // OK
    volatile uint16_t *rx_post_fr_wr_idx_ptr; // OK
    volatile uint16_t *rx_post_fr_rd_idx_ptr; // OK
    volatile uint16_t *rx_complete_fr_wr_idx_ptr; // OK
    volatile uint16_t *rx_complete_fr_rd_idx_ptr; // OK
    volatile uint16_t *tx_complete_fr_wr_idx_ptr; // OK
    volatile uint16_t *tx_complete_fr_rd_idx_ptr; // OK
    rdpa_dhd_flring_cache_t *flring_cache; // OK
    int nbr_of_flow_rings; // OK
    volatile uint8_t *tx_post_fr_rd_idx_base_ptr; // OK
    volatile uint8_t *tx_post_fr_wr_idx_base_ptr; // OK
    int fr_ptrs_size_shift; // OK
    crossbow_dhd_flow_ring_format_t fr_format;
    int add_llcsnap_header; // OK
    uint32_t rxoffl; // OK
    uint32_t txoffl; // OK
    uint32_t radio_idx; // OK
    rdpa_cpu_rxq_cfg_t rxq_cfg;
#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
    bcm_async_queue_t tx_complete_pcap_queue;
#endif
    struct {
        uint32_t packets;
        uint32_t discards;
    } tx_stats;
    struct {
        uint32_t packets;
    } rx_stats;
} crossbow_dhd_radio_t;

typedef struct {
    crossbow_dhd_radio_t radio[RDPA_MAX_DHD_OFFL_RADIOS];
    mpm_ring_index_t alloc_ring_index;
} crossbow_dhd_t;

extern crossbow_dhd_t crossbow_dhd_g;

int rdd_dhd_hlp_cfg(uint32_t radio_idx, rdpa_dhd_init_cfg_t *init_cfg, int enable);

int rdp_drv_rx_post_init(uint32_t radio_idx, int num_items);

int rdp_drv_dhd_rx_post_uninit(uint32_t radio_idx, uint32_t *num_items);

int rdp_drv_dhd_rx_post_reinit(uint32_t radio_idx);

int rdp_drv_dhd_helper_flow_ring_flush(uint32_t radio_idx, uint32_t read_idx_flow_ring_id);

int rdp_drv_dhd_helper_flow_ring_enable_set(uint32_t radio_idx, uint32_t flow_ring_idx, int enable);

int rdp_drv_dhd_helper_flow_ring_update_set(uint32_t radio_idx, uint32_t msg_data_u32);

int rdp_drv_dhd_helper_dhd_complete_ring_create(uint32_t radio_idx, uint32_t ring_size);

int rdp_drv_dhd_helper_dhd_complete_ring_destroy(uint32_t radio_idx, uint32_t ring_size);

uint32_t rdp_drv_dhd_helper_ssid_tx_dropped_packets_get(uint32_t radio_idx, uint32_t ssid);

int rdp_drv_dhd_cpu_tx(const rdpa_dhd_tx_post_info_t *info, void *buffer, uint32_t pkt_length);

int rdp_drv_dhd_cpu_rx(uint32_t radio_idx, rdpa_cpu_rx_info_t *info);

void rdp_drv_dhd_complete_wakeup(uint32_t radio_idx, int is_tx_complete);

int rdp_drv_dhd_helper_dhd_complete_message_get(rdpa_dhd_complete_data_t *dhd_complete_info);

#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
int rdp_drv_dhd_helper_dhd_pcap_packet_get(rdpa_dhd_pcap_data_t *dhd_pcap_info);

int rdp_drv_dhd_helper_dhd_pcap_cfg_set(uint32_t radio_idx, rdpa_dhd_pcap_cfg_t *pcap_cfg);
#endif

int rdp_drv_dhd_cpu_tx_send_message(uint32_t msg_type, uint32_t radio_idx,
                                    uint32_t read_idx_flow_ring_idx);

void rdp_drv_dhd_helper_wakeup_information_get(rdpa_dhd_wakeup_info_t *wakeup_info);

int rdp_drv_rx_post_init(uint32_t radio_idx, int num_items);

int rdp_drv_dhd_rx_post_uninit(uint32_t radio_idx, uint32_t *num_items);

void rdp_drv_dhd_helper_wakeup_information_get(rdpa_dhd_wakeup_info_t *wakeup_info);

void crossbow_dhd_cpu_message_lock(uint32_t radio_idx);

void crossbow_dhd_cpu_message_unlock(uint32_t radio_idx);

int crossbow_dhd_cpu_rx_empty(uint32_t radio_idx);

int crossbow_dhd_radio_config(uint32_t radio_idx, rdpa_dhd_init_cfg_t *init_cfg);

#if defined(RDPA_DHD_HELPER_FEATURE_PCAP_SUPPORT)
int crossbow_dhd_rx_complete_pcap_queue_empty(uint32_t radio_idx);

void crossbow_dhd_rx_complete_pcap_queue_read(uint32_t radio_idx,
                                              crossbow_dhd_rx_complete_pcap_entry_t *entry_p);

void crossbow_dhd_rx_complete_pcap_queue_update(uint32_t radio_idx);

void crossbow_dhd_tx_complete_queue_update(uint32_t radio_idx);
#endif

int crossbow_dhd_tx_complete_queue_empty(uint32_t radio_idx);

void crossbow_dhd_tx_complete_queue_read(uint32_t radio_idx,
                                         crossbow_dhd_tx_complete_queue_t *entry_p);

void crossbow_dhd_tx_complete_queue_update(uint32_t radio_idx);

void crossbow_dhd_tx_complete_isr(int cm7_index, uint32_t radio_idx);

void crossbow_dhd_tx_complete_queue_dump(struct seq_file *s, uint32_t radio_idx);

int crossbow_dhd_rx_offload_is_enabled(uint32_t radio_idx);

int crossbow_dhd_tx_offload_is_enabled(uint32_t radio_idx);

#if defined(CC_CROSSBOW_FW_DHD_LEGACY)
void crossbow_dhd_register_read_isr(int cm7_index);
#endif

void crossbow_dhd_stats(struct seq_file *s, int flow_ring_dump);

int crossbow_dhd_construct(void);

void crossbow_dhd_destruct(void);

int crossbow_dhd_driver_construct(void);

void crossbow_dhd_driver_destruct(void);

#endif /* CONFIG_BCM_DHD_CROSSBOW */

#endif /* __KERNEL__ */

#endif /* __CROSSBOW_DHD_H__ */
