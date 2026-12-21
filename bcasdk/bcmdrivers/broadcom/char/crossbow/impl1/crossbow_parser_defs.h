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
* File Name  : crossbow_parser_defs.h
*
* Description: This file contains the Crossbow Gen2 Parser definitions
*
*******************************************************************************
*/

#ifndef __CROSSBOW_PARSER_DEFS_H__
#define __CROSSBOW_PARSER_DEFS_H__

#if defined(CC_CROSSBOW_PARSER_CONFIG_DEFAULTS)
#define CROSSBOW_PARSER_CONFIG_SRC_MAC_ENABLE           1
#define CROSSBOW_PARSER_CONFIG_PCP_ENABLE               1
#define CROSSBOW_PARSER_CONFIG_DEI_ENABLE               1
#define CROSSBOW_PARSER_CONFIG_VLAN_TPID_0              BLOG_ETH_QINQ1
#define CROSSBOW_PARSER_CONFIG_VLAN_TPID_1              BLOG_ETH_QINQ2
#define CROSSBOW_PARSER_CONFIG_VLAN_TPID_2              BLOG_ETH_P_8021Q
#define CROSSBOW_PARSER_CONFIG_VLAN_TPID_3              BLOG_ETH_P_8021Q
#define CROSSBOW_PARSER_CONFIG_UCAST_L2_VLAN_MAX        CROSSBOW_RSB_VLAN_TAGS_MAX
#define CROSSBOW_PARSER_CONFIG_UCAST_L2_VLAN_CALC_MODE  1
#define CROSSBOW_PARSER_CONFIG_UCAST_L2_TOS_UNKNOWN     0xFF
#define CROSSBOW_PARSER_CONFIG_UCAST_L2_TOS_MASK        0xFF
#define CROSSBOW_PARSER_CONFIG_UCAST_L3_TOS_MASK        0xFF
#define CROSSBOW_PARSER_CONFIG_MCAST_TOS_MASK           0xFF
#if defined(__KERNEL__)
#define CROSSBOW_PARSER_TUPLE_TCP_PURE_ACK_ENABLED      crossbow_parser_tcp_pure_ack_get()
#else
#define CROSSBOW_PARSER_TUPLE_TCP_PURE_ACK_ENABLED      1
#endif
#else /* !CC_CROSSBOW_PARSER_CONFIG_DEFAULTS */
#include "crossbow_parser_config.h" 
#endif /* CC_CROSSBOW_PARSER_CONFIG_DEFAULTS */

/* IPv4 Multicast range: 224.0.0.0 to 239.255.255.255 (E0.*.*.* to EF.*.*.*) */
#define CROSSBOW_PARSER_MCAST_IPV4_SHIFT  24
#define CROSSBOW_PARSER_MCAST_IPV4_MASK   0xF0
#define CROSSBOW_PARSER_MCAST_IPV4_VAL    0xE0

#define CROSSBOW_PARSER_IS_MCAST_IPV4(_addr)                             \
    ( (((_addr) >> CROSSBOW_PARSER_MCAST_IPV4_SHIFT) &                   \
       CROSSBOW_PARSER_MCAST_IPV4_MASK) == CROSSBOW_PARSER_MCAST_IPV4_VAL )

/* IPv6 Multicast range:  FF00::/8  */
#define CROSSBOW_PARSER_MCAST_IPV6_VAL   0xFF

#define CROSSBOW_PARSER_IS_MCAST_IPV6(_msb_addr)         \
    ( (_msb_addr)  == CROSSBOW_PARSER_MCAST_IPV6_VAL)

#define CROSSBOW_PARSER_IPV6_GET_VERSION(_ver_tos)       \
    ( ((_ver_tos) & 0xF000) >> 12 )

#define CROSSBOW_PARSER_IPV6_GET_TOS(_ver_tos)   \
    ( ((_ver_tos) & 0x0FF0) >> 4 )

/**********************************************************************************
 *
 * Crossbow Hash Functions
 *
 **********************************************************************************/

#if !defined(CC_CROSSBOW_FW_HASH_ENGINE)

#include "crossbow_hash_functions.h"

static inline void crossbow_parser_crc32(uint32_t *crc32_p, void *buffer, int size)
{
    *crc32_p = crossbow_hash_crc32((const uint8_t*)buffer, size, (uint32_t)0xfffffffful);
}

static inline void crossbow_parser_crc16(uint16_t *crc16_p, void *buffer, int size)
{
    *crc16_p = crossbow_hash_crc16((const uint8_t*)buffer, size, (uint16_t)0xffffu);
}

static inline void crossbow_parser_crc_init(void)
{
    crossbow_hash_functions_init();
}

#endif /* CC_CROSSBOW_FW_HASH_ENGINE */

static inline void
crossbow_parser_ucast_tuple_crc16(uint16_t *crc16_p, crossbow_rsb_flow_tuple_t *tuple_p)
{
    crossbow_parser_crc16(crc16_p, tuple_p, sizeof(crossbow_rsb_flow_tuple_t));
}

static inline void
crossbow_parser_mcast_tuple_crc16(uint16_t *crc16_p, crossbow_rsb_flow_tuple_t *tuple_p)
{
    int data_size = 9; // Bytes

    crossbow_parser_crc16(crc16_p, tuple_p, data_size);
}

#endif  /* __CROSSBOW_PARSER_DEFS_H__ */
