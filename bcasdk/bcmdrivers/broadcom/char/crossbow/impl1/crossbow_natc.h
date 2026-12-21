/*
  <:copyright-BRCM:2023:proprietary:standard

  Copyright (c) 2023 Broadcom 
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
* File Name  : crossbow_natc.h
*
* Description: This file contains the System Port NATC structure definitions
*
*******************************************************************************
*/

#ifndef __CROSSBOW_NATC_H__
#define __CROSSBOW_NATC_H__

struct seq_file;

/*************************************************************************
 * 
 * All structures defined in this header file are in Big Endian format
 *
 *************************************************************************/

#if defined(__KERNEL__)
#include "cmdlist_api.h"
#else
#define CMDLIST_CMD_LIST_SIZE_MAX        128
#define CMDLIST_CMD_LIST_SIZE_MAX_16     (CMDLIST_CMD_LIST_SIZE_MAX / 2)
#define CMDLIST_CMD_LIST_SIZE_MAX_32     (CMDLIST_CMD_LIST_SIZE_MAX / 4)
#endif

#define CROSSBOW_NATC_CACHE_SIZE           512 // entries
#define CROSSBOW_NATC_TABLE_SIZE_LOG2_MIN  13
#define CROSSBOW_NATC_TABLE_SIZE_LOG2_MAX  18

#define CROSSBOW_FLOW_TABLE_TAIL_SIZE       7
#define CROSSBOW_FLOW_TABLE_SIZE            crossbow_natc_flow_table_size()
#define CROSSBOW_FLOW_MAX                   CROSSBOW_FLOW_TABLE_SIZE

#define CROSSBOW_FLOW_MCAST_BITMAP_SIZE     64
#define CROSSBOW_FLOW_MCAST_BITMAP_SIZE_32  (CROSSBOW_FLOW_MCAST_BITMAP_SIZE / 32)
#define CROSSBOW_FLOW_MCAST_CLIENTS_MAX     (CROSSBOW_FLOW_MCAST_BITMAP_SIZE - 1)

#define CROSSBOW_NATC_CONTEXT_STORAGE_SIZE ( sizeof(crossbow_natc_table_context_t) )

#define CROSSBOW_NATC_FIXED_CONTEXT_LENGTH                      \
    offsetof(struct crossbow_natc_table_context_s, cmdlist)

typedef enum {
    CROSSBOW_NATC_NUM_OF_KEYS_KEY_0 = 0,
    CROSSBOW_NATC_NUM_OF_KEYS_KEY_1,
    CROSSBOW_NATC_NUM_OF_KEYS_BOTH_KEYS,
    CROSSBOW_NATC_NUM_OF_KEYS_MAX
} crossbow_natc_num_of_keys_t;

typedef union {
    struct {
        uint64_t packets : 28;
        uint64_t bytes   : 36;
    };
    uint32_t u32[2];
    uint64_t u64;
} crossbow_natc_stats_t;

/* Forwarding Info */

#define CROSSBOW_SVQ_ID_IS_VALID(_svq_id)       \
    ( (_svq_id) != CROSSBOW_SVQ_ID_INVALID )

#if defined(__KERNEL__)
#if !defined(CONFIG_BLOG)
typedef struct blogRnr_t {
    uint32_t            flow_prio            : 2;/* flow priority (normal,high, exclusive) - used for packet buffer reservation */
    uint32_t            ssid                 : 4;/* SSID */
    uint32_t            priority             : 3;/* Tx Priority */
    uint32_t            llcsnap_flag         : 1;/* llcsnap_flag */
    uint32_t            radio_idx            : 2;/* Radio index */
    uint32_t            flowring_idx         :16;/* Tx flowring index */
    uint32_t            is_wmf_enabled       : 1;/* =1 if wmf enabled */
    uint32_t            is_wfd               : 1;/* rnr (is_wfd=0) */
    uint32_t            is_tx_hw_acc_en      : 1;/* =1 if WLAN Transmit is capable of HW Acceleartion */
    uint32_t            is_rx_hw_acc_en      : 1;/* =1 if WLAN Receive is capable of HW Acceleration */
} BlogRnr_t;
#endif

typedef union {
    wlFlowInf_t wfd;
    BlogRnr_t rnr;
    uint32_t u32;
} crossbow_wq_fwd_wlan_t;
#endif

#define CROSSBOW_POLICER_ID_INVALID  0xFF

#define CROSSBOW_SVQ_ID_INVALID  0x1F

#if defined(CC_CROSSBOW_NATC_SW_DEFINED_CONTEXT_88B)
#define CROSSBOW_NATC_CONTEXT_STORAGE_FLOW_CONTEXT  88  // crossbow_natc_context_t
#else
#define CROSSBOW_NATC_CONTEXT_STORAGE_FLOW_CONTEXT  56
#endif

typedef enum {
    CROSSBOW_TXQ_BM_DDR_IF_NO_PDB = 0,
    CROSSBOW_TXQ_BM_DISCARD_IF_NO_PDB,
    CROSSBOW_TXQ_BM_DDR_FORCE,
    CROSSBOW_TXQ_BM_MAX
} crossbow_txq_bm_t;

typedef enum {
    CROSSBOW_PACKET_LOCATION_PDB = 0,
    CROSSBOW_PACKET_LOCATION_DTCM,
    CROSSBOW_PACKET_LOCATION_HEADER_DTCM_PAYLOAD_PDB,
    CROSSBOW_PACKET_LOCATION_HEADER_DTCM_PAYLOAD_DDR,
    CROSSBOW_PACKET_LOCATION_DDR,
    CROSSBOW_PACKET_LOCATION_MAX
} crossbow_packet_location_t;

typedef struct
{
    union {
        struct {
            uint32_t session_id : 6;
            uint32_t pkt_mod    : 1;
            uint32_t is_enc     : 1;
            uint32_t reserved   : 24;
        };
        uint32_t u32;
    };
} crossbow_wq_fwd_uspu_t;

typedef union {
    struct {
        struct {
            uint32_t dst_queue_type   : 3; // crossbow_pd_queue_type_t
            uint32_t dst_queue_id     : 6;
            uint32_t reserved_0       : 2;
            uint32_t svq_id           : 5; // CROSSBOW_SVQ_ID_INVALID
            uint32_t txq_bm           : 2; // crossbow_txq_bm_t
            uint32_t packet_location  : 3; // crossbow_packet_location_t
            /* 0 is a VALID policer index: PIDX 0 is the first slot allocated,
             * and it is what tc index 1 maps to. "No policer" is
             * CROSSBOW_POLICER_ID_INVALID, so any path that builds a flow
             * context must set this field explicitly - a memset() alone
             * selects PIDX 0. Same caveat as svq_id above.
             */
            uint32_t policer_id       : 8; // CROSSBOW_POLICER_ID_INVALID
            uint32_t l3_type          : 1; // 0=IPv4, 1=IPv6
            uint32_t aqm              : 2;
        };

        union {
            struct {
                uint32_t dtq_ethtype_offset_16 : 5; // 2-Byte Offset in WQ Header
                uint32_t rsb_id                : 1;
                uint32_t suppress_status       : 1;
                uint32_t dtq_mode              : 1; // 0: enet_header; 1: nbuff_addr
                uint32_t reserved_1            : 8;
                uint32_t telemetry_flow_id     : 16;
            };
#if defined(CC_CROSSBOW_FW_DV) && defined(CC_CROSSBOW_FW_DV_VPQ)
            struct {
                uint32_t reserved_2            : 13;
                uint32_t vpq_id                : 3;
                uint32_t reserved_3            : 16;
            };
#endif
        };

        struct {
            uint32_t ipv4_checksum : 16;
            uint32_t ip_tos        : 8;
            uint32_t ip_offset     : 8;
        };

        union {
            uint32_t user_value;
#if defined(__KERNEL__)
            crossbow_wq_fwd_wlan_t wlan;
#endif
            crossbow_wq_fwd_uspu_t uspu;
        };

        union {
            uint32_t user_value_1;
            uint32_t uspu_tos;
        };
    };
    uint32_t u32[5];
    uint64_t u64[2];
} crossbow_wq_fwd_t;

typedef enum {
    CROSSBOW_EGRESS_PHY_ENET_LAN,
    CROSSBOW_EGRESS_PHY_ENET_WAN,
    CROSSBOW_EGRESS_PHY_WLAN,
    CROSSBOW_EGRESS_PHY_GDX,
    CROSSBOW_EGRESS_PHY_CRYPTO,
    CROSSBOW_EGRESS_PHY_MAX
} crossbow_egress_phy_t;

typedef struct {
    uint32_t bitmap[CROSSBOW_FLOW_MCAST_BITMAP_SIZE_32];
} crossbow_natc_context_mcast_t;

/* SCORE telemetry identity for this flow. score_key is SCORE's 16-bit stream
 * key (idx:10 incarn:3 dir:1 to_wan:1, unchanged from blog_score_key_t);
 * dcp_bitmap selects Data Collection Profiles (bits 0-7 SDR, bit 8 QSTAT,
 * bit 9 BNL). Firmware matches a DCP against this bitmap, not "any flow hit". */
typedef struct {
    uint16_t score_key;
    uint16_t dcp_bitmap;
} crossbow_natc_context_telemetry_t;

typedef struct {
    uint32_t flowid;
    uint32_t key_mask;
    union {
        struct {
            uint8_t key_offset;
            uint8_t inner_pkt_offset;
            union {
                struct {
                    uint8_t reserved_0      : 7;
                    uint8_t is_inner_hdr_l3 : 1;  /* inner hdr is 1: L3, 0: L2 */
                };
                uint8_t u8;
            };
            uint8_t reserved_1;
        };
        uint32_t u32_2;
    };
} crossbow_natc_context_tunnel_t;

typedef union {
    struct {
        union {
            struct {
                uint32_t is_tunnel       : 1;
                uint32_t is_inner_flow   : 1;
                uint32_t rx_max_pktlen   : 14;
                uint32_t is_routed       : 1;
                uint32_t llcsnap_flag    : 1;
                uint32_t reserved_0      : 5;
                uint32_t ingress_wan     : 1;
                uint32_t egress_phy_dhd  : 1;  // DoX
                uint32_t egress_phy      : 3;  // crossbow_egress_phy_t
                uint32_t egress_port     : 4;  // SYSPORT_FLOW_PORTS_MAX
            };
            uint32_t u32_0;
        };

        union {
            struct {
                uint32_t outer_vid         : 12; // CC_CROSSBOW_FW_FPI
                uint32_t outer_vid_check   : 1;  // CC_CROSSBOW_FW_FPI
                uint32_t eth_addr_check    : 1;  // CC_CROSSBOW_FW_FPI
                uint32_t reserved_1        : 5;
                uint32_t dpi_queue         : 5;  // fwd.svq_id
                uint32_t drop              : 1;  // Drop packet
                uint32_t mcast_fwd_trap    : 1;  // MCAST Forward and Trap packet
                uint32_t pathstat_index    : 6;  // CROSSBOW_PATHSTAT_TABLE_SIZE
            };
            uint32_t u32_1;
        };

        union {
            struct {
                union {
                    struct {
                        crossbow_wq_fwd_t fwd;
                    } ucast;

                    crossbow_natc_context_mcast_t mcast;
                };
                crossbow_natc_context_telemetry_t telemetry;
            };
            crossbow_natc_context_tunnel_t tunnel;
        };

#if defined(CC_CROSSBOW_FW_FPI)
        union {
            struct {
                BlogEthAddr_t da;
                BlogEthAddr_t sa;
            };
            uint32_t u32[3];
        } eth_addr;
#endif /* CC_CROSSBOW_FW_FPI */

#if defined(CC_CROSSBOW_FW_DV) && defined(CC_CROSSBOW_FW_DV_VRQ)
        struct {
            uint16_t vrq_bitmap;
            uint16_t vrq_gp;
        };
#endif
    };

    uint8_t u8[CROSSBOW_NATC_CONTEXT_STORAGE_FLOW_CONTEXT];
} crossbow_natc_context_t;

typedef struct {
    uint32_t u32[CMDLIST_CMD_LIST_SIZE_MAX_32];
} crossbow_cmdlist_t;

typedef struct crossbow_natc_table_context_s {
    crossbow_natc_stats_t stats;
    crossbow_natc_context_t context;
    crossbow_cmdlist_t cmdlist;
} crossbow_natc_table_context_t;

typedef struct {
    uint32_t value    : 18; // Flow Hit: DDR Hash Table Index; Flow Miss: DDR Hash Value
    uint32_t reserved : 13;
    uint32_t hit      : 1;  // 0=Miss, 1=Hit
} crossbow_natc_result_t;

#if !defined(__KERNEL__)
#define CROSSBOW_NATC_TABLE_MAX               8
#define CROSSBOW_NATC_TABLE_ENTRIES_LOG2_MIN  13
#define CROSSBOW_NATC_TABLE_ENTRIES_LOG2_MAX  18

typedef struct {
    int entries_log2;
    int key_size; // Bytes
} crossbow_natc_config_table_t;

typedef struct {
    crossbow_natc_config_table_t table[CROSSBOW_NATC_TABLE_MAX];
    int flow_context_length; // Bytes
} crossbow_natc_config_t;

int crossbow_natc_config_set(crossbow_natc_config_t *config_p);

void crossbow_natc_config_get(crossbow_natc_config_t *config_p);
#endif

int crossbow_natc_flow_pointer(int table_index,
                               crossbow_rsb_flow_tuple_t **user_key_pp,
                               crossbow_natc_context_t **user_context_pp);

int crossbow_natc_flow_cmdlist_pointer(int table_index,
                                       crossbow_cmdlist_t **cmdlist_pp);

int crossbow_natc_flow_get(int table_index,
                           crossbow_rsb_flow_tuple_t *user_key_p,
                           crossbow_natc_context_t *user_context_p);

int crossbow_natc_flow_find(crossbow_rsb_flow_tuple_t const *user_key_p,
                            int *table_index_p);

int crossbow_natc_flow_add(crossbow_rsb_flow_tuple_t *user_key_p,
                           crossbow_natc_context_t *user_context_p,
                           uint32_t *cmdlist_p, int cmdlist_length,
                           int *table_index_p);

int crossbow_natc_flow_delete(int table_index);

int crossbow_natc_flow_stats_get(int table_index,
                                 crossbow_natc_stats_t *stats_p);

int crossbow_natc_flow_flush(int table_index);

int crossbow_natc_flow_stats_reset(int table_index);

int crossbow_natc_flow_invalidate(int table_index);

uint32_t crossbow_natc_hash(const void *hash_data, int size, int table_entries_log2);

int crossbow_natc_flow_table_size(void);

int crossbow_natc_context_storage_size(void);

crossbow_natc_context_t *crossbow_natc_flow_context_get(uint8_t *context_storage_p);

crossbow_cmdlist_t *crossbow_natc_cmdlist_get(uint8_t *context_storage_p);

static inline int crossbow_natc_context_length(int variable_context_length_16)
{
    return (variable_context_length_16 + 1) * 16;
}

static inline int crossbow_natc_icpe_cmdlist_length(int variable_context_length_16)
{
    return (crossbow_natc_context_length(variable_context_length_16) -
            CROSSBOW_NATC_FIXED_CONTEXT_LENGTH);
}

static inline int crossbow_natc_variable_context_length_16(int cmdlist_length)
{
    int context_length = CROSSBOW_NATC_FIXED_CONTEXT_LENGTH + cmdlist_length;
    int variable_context_length_16 = ((context_length / 16) +
                                      ((context_length % 16) ? 1 : 0)) - 1;
    return variable_context_length_16;
}

int crossbow_natc_variable_context_length_16_model(int cmdlist_length);

void crossbow_natc_reg_dump(struct seq_file *s);

void crossbow_natc_stats_dump(struct seq_file *s);

int crossbow_natc_init(void);

int crossbow_natc_construct(void);

#endif  /* __CROSSBOW_NATC_H__ */
