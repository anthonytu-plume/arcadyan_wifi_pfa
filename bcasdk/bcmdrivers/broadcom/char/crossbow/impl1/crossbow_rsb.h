/*
  <:copyright-BRCM:2024:proprietary:standard

  Copyright (c) 2024 Broadcom 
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
* File Name  : crossbow_rsb.h
*
* Description: This file contains the Crossbow Gen2 RSB structure definition
*
*******************************************************************************
*/

#ifndef __CROSSBOW_RSB_H__
#define __CROSSBOW_RSB_H__

/******************************************
 * RSB Definitions (little-endian format)
 ******************************************/

#define CROSSBOW_RSB_VLAN_TAGS_MAX   7

typedef enum {
    CROSSBOW_RSB_FLOW_TYPE_UNKNOWN = 0,
    CROSSBOW_RSB_FLOW_TYPE_UCAST_L3,
    CROSSBOW_RSB_FLOW_TYPE_UCAST_L2,
    CROSSBOW_RSB_FLOW_TYPE_MCAST,
    CROSSBOW_RSB_FLOW_TYPE_MAX
} crossbow_rsb_flow_type_t;

#define CROSSBOW_RSB_CHECKSUM_OK(_rsb_p)                        \
    ( !(_rsb_p)->parse_fail && (_rsb_p)->checksum_status )

#define CROSSBOW_RSB_IP_FRAGMENT(_rsb_p)                \
    ( (_rsb_p)->ip_mf || (_rsb_p)->ip_frag_offset )

#define CROSSBOW_RSB_IP_FIRST_FRAGMENT(_rsb_p)          \
    ( (_rsb_p)->ip_mf && !(_rsb_p)->ip_frag_offset )

typedef enum {
    CROSSBOW_RSB_PHY_ENET = 0,
    CROSSBOW_RSB_PHY_ACQ,
    CROSSBOW_RSB_PHY_RESERVED_0,
    CROSSBOW_RSB_PHY_RESERVED_1,
    CROSSBOW_RSB_PHY_MAX
} crossbow_rsb_phy_t;

typedef union {
    struct {
        uint8_t ingress_port : 3; // Ethernet LAN source port
        uint8_t ingress_phy : 2; // Source PHY, defined in crossbow_rsb_phy_t
        uint8_t flow_type : 2; // Flow Type, defined in crossbow_rsb_flow_type_t
        uint8_t valid : 1; // Hash Table = Valid Entry; RSB = Tuple was built successfully
    };
    uint8_t u8;
} crossbow_rsb_flow_header_t;

/**********************************************************************************
  L3 Flow Classification Tuple
    - Destination MAC Address == Host MAC Address
**********************************************************************************/
typedef struct {
    struct {
        uint8_t variable_context_length_16 : 4; // NATC Context Size in 16B increments
        uint8_t tcp_pure_ack               : 1;
        uint8_t reserved                   : 3;
    };
    uint8_t ip_protocol; // IP protocol Number (IPv4/IPv6)
    uint8_t ip_tos; // IPv4 ToS / IPv6 TC
    crossbow_rsb_flow_header_t header;
    uint32_t ip_dst_addr; // Destination IPv4 Address / CRC32 of Destination IPv6 Address
    union {
        struct {
            uint16_t dst_port; // TCP/UDP Destination port
            uint16_t src_port; // TCP/UDP Source port
        };
        uint32_t u32;
    } l4_ports;
    uint32_t ip_src_addr; // Source IPv4 Address / CRC32 of Source IPv6 Address
} crossbow_rsb_flow_ucast_l3_t; // 16 bytes

/**********************************************************************************
  L2 Flow Classification Tuple
    - Destination MAC Address != Host MAC Address
**********************************************************************************/
typedef struct {
    struct {
        uint8_t variable_context_length_16 : 4; // NATC Context Size in 16B increments
        uint8_t tcp_pure_ack               : 1;
        uint8_t reserved0                  : 3;
    };
    struct {
        uint8_t reserved1    : 2;
        uint8_t ethertype_id : 6; // Ethertype ID: HW CAM: 16-bit wide, 64 entries
    };
    uint8_t ip_tos; // IPv4 ToS / IPv6 TC
    crossbow_rsb_flow_header_t header;
    uint32_t dst_mac_crc32; // CRC32 of Destination MAC Address
    uint32_t src_mac_crc32; // CRC32 of Source MAC Address (optional)
    uint32_t vlan_tag_crc32; // CRC32 of the first two vlan tags (all fields)
} crossbow_rsb_flow_ucast_l2_t; // 16 bytes

/**********************************************************************************
  Multicast Flow Classification Tuple
    - Multicast Flows are always identified based on ip_dst_addr range,
      NOT based on Destination MAC Address
**********************************************************************************/
typedef struct {
    struct {
        uint8_t variable_context_length_16 : 4; // NATC Context Size in 16B increments
        uint8_t nbr_of_vlans               : 3; // CROSSBOW_RSB_VLAN_TAGS_MAX
        uint8_t reserved                   : 1;
    };
    uint8_t ip_protocol; // IP protocol Number (IPv4/IPv6)
    uint8_t ip_tos;
    crossbow_rsb_flow_header_t header;
    uint32_t ip_dst_addr; // Destination IPv4 Address / CRC32 of Destination IPv6 Address
    union {
        struct {
            uint32_t client_id     : 8; // SW defined field (HW sets to zero)
            /* ---------------- Hash ---------------- */
            uint32_t inner_vlan_id : 12; // VLAN ID of inner VLAN Tag (zero if nbr_of_vlans <= 1)
            uint32_t outer_vlan_id : 12; // VLAN ID of outer VLAN Tag (zero if nbr_of_vlans == 0)
        };
        uint32_t misc;
    };
    uint32_t ip_src_addr; // Source IPv4 Address / CRC32 of Source IPv6 Address
} crossbow_rsb_flow_mcast_t; // 16 bytes

typedef union {
    struct {
        union {
            struct {
                union {
                    struct {
                        struct {
                            uint8_t variable_context_length_16 : 4; // NATC Context Size in 16B increments
                            uint8_t reserved0                  : 4;
                        };
                        uint8_t reserved1;
                        uint8_t reserved2;
                        crossbow_rsb_flow_header_t header;
                    };
                    uint32_t u32_0;
                };
                uint32_t u32_1;
            };
            uint64_t u64_0;
        };
        union {
            struct {
                uint32_t u32_2;
                uint32_t u32_3;
            };
            uint64_t u64_1;
        };
    };
    crossbow_rsb_flow_ucast_l3_t ucast_l3;
    crossbow_rsb_flow_ucast_l2_t ucast_l2;
    crossbow_rsb_flow_mcast_t mcast;
} crossbow_rsb_flow_tuple_t; // 16 bytes

typedef enum {
    CROSSBOW_RSB_L3_TYPE_UNKNOWN = 0,
    CROSSBOW_RSB_L3_TYPE_IPV4,
    CROSSBOW_RSB_L3_TYPE_IPV6,
    CROSSBOW_RSB_L3_TYPE_MAX
} crossbow_rsb_l3_type_t;

typedef enum {
    L4_TYPE_UNKNOWN = 0,
    L4_TYPE_UDP,
    L4_TYPE_TCP,
    L4_TYPE_TCP_PURE_ACK,
    L4_TYPE_UDP_LITE,
    L4_TYPE_IPSEC_ESP,
    L4_TYPE_IPSEC_AH,
    L4_TYPE_GRE,
    L4_TYPE_MAX
} crossbow_rsb_l4_type_t;

typedef enum {
    CROSSBOW_RSB_PKT_TYPE_UCAST = 0,
    CROSSBOW_RSB_PKT_TYPE_BCAST,
    CROSSBOW_RSB_PKT_TYPE_MCAST_IP,
    CROSSBOW_RSB_PKT_TYPE_MCAST_L2,
    CROSSBOW_RSB_PKT_TYPE_MAX
} crossbow_rsb_pkt_type_t;

// RSB Structure - Stored in Rx buffer 32 bytes prior to SOP
typedef struct {
    union {
        struct {
            uint32_t l4_type         : 3; // Defined in crossbow_rsb_l4_type_t
            uint32_t mlt_index       : 6; // CROSSBOW_MLT_CAM_SIZE, overlaps reason_code
            uint32_t mlt_hit         : 1; // CROSSBOW_MLT_CAM_SIZE
            uint32_t pkt_type        : 2; // crossbow_rsb_pkt_type_t
            uint32_t parse_fail      : 1;
            uint32_t checksum_status : 1;
            uint32_t pppoe           : 1;
            uint32_t nbr_of_vlans    : 3; // Number of VLAN Tags (CROSSBOW_RSB_VLAN_TAGS_MAX)
            uint32_t length          : 14; // L3 Length or Packet Length after padding removal
        };
        uint32_t rx_info;
    };

    union {
        struct {
            uint32_t ip_frag_offset : 13;
            uint32_t ip_mf          : 1;
            uint32_t ip_df          : 1;
            uint32_t llc_snap       : 1;
            uint32_t reserved       : 16;
        };
        uint32_t ip_info_0;
    };

    union {
        struct {
            uint16_t ip_length; // IPv4 Total Length / IPv6 Payload Length
            uint8_t ip_tos; // IPv4 ToS / IPv6 TC field
#define CROSSBOW_RSB_IP_OFFSET_MAX  ( (1 << 8) - 1 )
            uint8_t ip_offset; // IPv4/v6 Header Offset from SOP;
        };
        uint32_t ip_info_1;
    };

    uint16_t tuple_crc16; // CRC16 of tuple

    union {
// tcp_rst_syn_fin, ttl_expired, ip_options, ip_routing
#define CROSSBOW_RSB_FLAGS_EXCEPTION_UCAST  0x17
// ip_options, ip_routing
#define CROSSBOW_RSB_FLAGS_EXCEPTION_MCAST  0x14
        struct {
            // Headers found during packet parsing
            // Pre-classification checks
            uint16_t tcp_rst_syn_fin     : 1; // Set if TCP RST or SYN or FIN flags are set
            uint16_t ttl_expired         : 1; // Set when IPv4 TTL / IPv6 Hop Limit <= 1
            uint16_t ip_options          : 1; // IPv4 options || IPv6 Hop-by-Hop options
            uint16_t ip_dst_options      : 1;
            uint16_t ip_routing          : 1;
            uint16_t ip_version_mismatch : 1;
            uint16_t l3_type             : 2; // Defined in crossbow_rsb_l3_type_t
#define CROSSBOW_RSB_L4_OFFSET_MAX  ( (1 << 8) - 1 )
            uint16_t l4_offset           : 8;
        };
        uint16_t flags;
    };

    crossbow_rsb_flow_tuple_t tuple; // 16 bytes
} crossbow_rsb_t; // 32 bytes

typedef union {
    struct {
        BlogEthAddr_t dst_mac;
        BlogEthAddr_t src_mac;
        uint8_t nbr_of_vlans;
        BlogVlanHdr_t vlan[CROSSBOW_RSB_VLAN_TAGS_MAX];
    } l2;
    struct {
        struct {
            uint32_t is_ipv6       : 1;
            uint32_t unused        : 31;
        };
        struct {
            BlogIpv6Addr_t src_addr;
            BlogIpv6Addr_t dst_addr;
        } ipv6;
        struct {
            struct {
                uint32_t is_inner_flow : 1;
                uint32_t unused        : 31;
            };
            union {
                struct {
                    uint16_t dst_port; // TCP/UDP Destination port
                    uint16_t src_port; // TCP/UDP Source port
                };
                uint32_t u32;
            } l4_ports;
            uint32_t key;
        } tunnel;
    } l3;
} crossbow_rsb_flow_tuple_info_t;

const char *crossbow_rsb_flow_type_name(unsigned int flow_type);
const char *crossbow_rsb_phy_name(unsigned int ingress_phy);
const char *crossbow_rsb_l3_type_name(unsigned int l3_type);

struct seq_file;

char *crossbow_rsb_l4_type_name(crossbow_rsb_t *rsb_p);

void crossbow_rsb_mem_dump(struct seq_file *s, void *p, int length);

void __crossbow_rsb_tuple_dump(struct seq_file *s,
                               crossbow_rsb_flow_tuple_t *tuple_p,
                               crossbow_rsb_flow_tuple_info_t *tuple_info_p,
                               const char *ingress_phy_name_override);

static inline void crossbow_rsb_tuple_dump(crossbow_rsb_flow_tuple_t *tuple_p,
                                           crossbow_rsb_flow_tuple_info_t *tuple_info_p)
{
    __crossbow_rsb_tuple_dump(NULL, tuple_p, tuple_info_p, NULL);
}

void crossbow_rsb_dump(struct seq_file *s, crossbow_rsb_t *rsb_p,
                       crossbow_rsb_flow_tuple_info_t *tuple_info_p);

#endif  /* __CROSSBOW_RSB_H__ */
