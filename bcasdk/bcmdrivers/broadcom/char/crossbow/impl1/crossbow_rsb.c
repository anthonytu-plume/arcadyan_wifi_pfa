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
* File Name  : crossbow_rsb.c
*
* Description: This file contains the Crossbow Gen2 RSB support functions
*
*******************************************************************************
*/

#if defined(CC_CROSSBOW_FW_BUILD)
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "crossbow_fw.h"
#else /* !CC_CROSSBOW_FW_BUILD */
#if defined(__KERNEL__)
#include <linux/module.h>
#include <linux/blog_net.h>
#include <linux/seq_file.h>
#else
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define CONFIG_BCM_KF_BLOG
#include "blog_net.h"
#undef CONFIG_BCM_KF_BLOG
#endif
#include "sysport_print.h"
#include "crossbow_rsb.h"
#endif /* CC_CROSSBOW_FW_BUILD */

#if defined(__KERNEL__)
const char *crossbow_ingress_phy_name(crossbow_rsb_flow_header_t *header_p);
#endif

const char *crossbow_rsb_flow_type_name(unsigned int flow_type)
{
    if(flow_type < CROSSBOW_RSB_FLOW_TYPE_MAX)
    {
        const char *flow_type_name[CROSSBOW_RSB_FLOW_TYPE_MAX] =
        {
            "UNKNOWN",
            "UCAST_L3",
            "UCAST_L2",
            "MCAST"
        };

        return flow_type_name[flow_type];
    }
    else
    {
        return "OUT_OF_RANGE";
    }
}

const char *crossbow_rsb_phy_name(unsigned int ingress_phy)
{
    if(ingress_phy < CROSSBOW_RSB_PHY_MAX)
    {
        const char *phy_name[CROSSBOW_RSB_PHY_MAX] =
        {
            "ENET",
            "ACQ",
            "RESERVED_0",
            "RESERVED_1"
        };

        return phy_name[ingress_phy];
    }
    else
    {
        return "OUT_OF_RANGE";
    }
}

const char *crossbow_rsb_l3_type_name(unsigned int l3_type)
{
    if(l3_type < CROSSBOW_RSB_L3_TYPE_MAX)
    {
        const char *l3_type_name[CROSSBOW_RSB_L3_TYPE_MAX] =
        {
            "UNKNOWN",
            "IPV4",
            "IPV6"
        };

        return l3_type_name[l3_type];
    }
    else
    {
        return "OUT_OF_RANGE";
    }
}

void crossbow_rsb_mem_dump(struct seq_file *s, void *p, int length)
{
    uint8_t *mem_p = (uint8_t *)p;
    int i;

    xbow_print(s, "addr <0x%px>, length <%d>\n", mem_p, length);

    for(i=0; i<length; ++i)
    {
        if((i != 0) && ((i % 16) == 0))
        {
            xbow_print(s, "\n");
        }
        xbow_print(s, "%02X ", *(mem_p + i));
    }

    xbow_print(s, "\n");
}

#define CROSSBOW_RSB_UCAST_L2_ETHERTYPE_FMT "ethertype_id %d"
#define CROSSBOW_RSB_UCAST_L2_ETHERTYPE_VAL(_ucast_l2_p) ( (_ucast_l2_p)->ethertype_id )

#define CROSSBOW_RSB_UCAST_L2_TCP_PURE_ACK_FMT "tcp_pure_ack %d, "
#define CROSSBOW_RSB_UCAST_L2_TCP_PURE_ACK_VAL(_ucast_l2_p) ( (_ucast_l2_p)->tcp_pure_ack )

#define CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_FMT "tcp_pure_ack %d, "
#define CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_VAL(_ucast_l3_p) ( (_ucast_l3_p)->tcp_pure_ack )

void __crossbow_rsb_tuple_dump(struct seq_file *s,
                               crossbow_rsb_flow_tuple_t *tuple_p,
                               crossbow_rsb_flow_tuple_info_t *tuple_info_p,
                               const char *ingress_phy_name_override)
{
    crossbow_rsb_flow_header_t *header_p = &tuple_p->header;
    const char *ingress_phy_name;

    if(ingress_phy_name_override)
    {
        ingress_phy_name = ingress_phy_name_override;
    }
    else
    {
#if defined(__KERNEL__)
        ingress_phy_name = crossbow_ingress_phy_name(header_p);
#else
        ingress_phy_name = crossbow_rsb_phy_name(header_p->ingress_phy);
#endif
    }

    xbow_print(s, "valid %d, flow_type %s (%d), ingress_phy %s (%d), ingress_port %d\n",
               header_p->valid, crossbow_rsb_flow_type_name(header_p->flow_type),
               header_p->flow_type,
               ingress_phy_name, header_p->ingress_phy, header_p->ingress_port);

    switch(header_p->flow_type)
    {
        case CROSSBOW_RSB_FLOW_TYPE_UNKNOWN:
            break;

        case CROSSBOW_RSB_FLOW_TYPE_UCAST_L3:
        {
            crossbow_rsb_flow_ucast_l3_t *ucast_l3_p = &tuple_p->ucast_l3;

            if(tuple_info_p)
            {
                union {
                    struct {
                        uint16_t dst_port; // TCP/UDP Destination port
                        uint16_t src_port; // TCP/UDP Source port
                    };
                    uint32_t u32;
                } l4_ports;

                if(tuple_info_p->l3.tunnel.is_inner_flow)
                {
                    l4_ports.u32 = tuple_info_p->l3.tunnel.l4_ports.u32;
                }
                else
                {
                    l4_ports.u32 = ucast_l3_p->l4_ports.u32;
                }

                if(tuple_info_p->l3.is_ipv6)
                {
                    xbow_print(s, CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_FMT
                               "ip_protocol %d, ip_tos 0x%02x\n"
                               "IPv6 src_addr " BLOG_IPV6_ADDR_FMT " (0x%08x)\n"
                               "IPv6 dst_addr " BLOG_IPV6_ADDR_FMT " (0x%08x)\n"
                               "src_port 0x%04x, dst_port 0x%04x (0x%08x)\n",
                               CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_VAL(ucast_l3_p),
                               ucast_l3_p->ip_protocol, ucast_l3_p->ip_tos,
                               BLOG_IPV6_ADDR(tuple_info_p->l3.ipv6.src_addr.u8),
                               ucast_l3_p->ip_src_addr,
                               BLOG_IPV6_ADDR(tuple_info_p->l3.ipv6.dst_addr.u8),
                               ucast_l3_p->ip_dst_addr,
                               l4_ports.src_port, l4_ports.dst_port,
                               ucast_l3_p->l4_ports.u32);
                }
                else
                {
                    xbow_print(s, CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_FMT
                               "ip_protocol %d, ip_tos 0x%02x\n"
                               "IPv4 src_addr " BLOG_IPV4_ADDR_FMT "\n"
                               "IPv4 dst_addr " BLOG_IPV4_ADDR_FMT "\n"
                               "src_port 0x%04x, dst_port 0x%04x (0x%08x)\n",
                               CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_VAL(ucast_l3_p),
                               ucast_l3_p->ip_protocol, ucast_l3_p->ip_tos,
                               BLOG_IPV4_ADDR_HOST(ucast_l3_p->ip_src_addr),
                               BLOG_IPV4_ADDR_HOST(ucast_l3_p->ip_dst_addr),
                               l4_ports.src_port, l4_ports.dst_port,
                               ucast_l3_p->l4_ports.u32);
                }
            }
            else
            {
                xbow_print(s, CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_FMT
                           "ip_protocol %d, ip_tos 0x%02x\n"
                           "ip_src_addr " BLOG_IPV4_ADDR_FMT " (0x%08x)\n"
                           "ip_dst_addr " BLOG_IPV4_ADDR_FMT " (0x%08x)\n"
                           "src_port 0x%04x, dst_port 0x%04x\n",
                           CROSSBOW_RSB_UCAST_L3_TCP_PURE_ACK_VAL(ucast_l3_p),
                           ucast_l3_p->ip_protocol, ucast_l3_p->ip_tos,
                           BLOG_IPV4_ADDR_HOST(ucast_l3_p->ip_src_addr),
                           ucast_l3_p->ip_src_addr,
                           BLOG_IPV4_ADDR_HOST(ucast_l3_p->ip_dst_addr),
                           ucast_l3_p->ip_dst_addr,
                           ucast_l3_p->l4_ports.src_port, ucast_l3_p->l4_ports.dst_port);
            }

            break;
        }

        case CROSSBOW_RSB_FLOW_TYPE_UCAST_L2:
        {
            crossbow_rsb_flow_ucast_l2_t *ucast_l2_p = &tuple_p->ucast_l2;

            if(tuple_info_p)
            {
                int i;

                xbow_print(s, CROSSBOW_RSB_UCAST_L2_TCP_PURE_ACK_FMT
                           "ip_tos 0x%02x, " CROSSBOW_RSB_UCAST_L2_ETHERTYPE_FMT "\n"
                           "dst_mac " BLOG_ETH_ADDR_FMT " (0x%08x)\n"
                           "src_mac " BLOG_ETH_ADDR_FMT " (0x%08x)\n"
                           "nbr_of_vlans %d (0x%08x)\n",
                           CROSSBOW_RSB_UCAST_L2_TCP_PURE_ACK_VAL(ucast_l2_p),
                           ucast_l2_p->ip_tos,
                           CROSSBOW_RSB_UCAST_L2_ETHERTYPE_VAL(ucast_l2_p),
                           BLOG_ETH_ADDR(tuple_info_p->l2.dst_mac), ucast_l2_p->dst_mac_crc32,
                           BLOG_ETH_ADDR(tuple_info_p->l2.src_mac), ucast_l2_p->src_mac_crc32,
                           tuple_info_p->l2.nbr_of_vlans, ucast_l2_p->vlan_tag_crc32);

                for(i=0; i<tuple_info_p->l2.nbr_of_vlans; ++i)
                {
                    BlogVlanHdr_t vlan;

                    vlan.u16[0] = ntohs(tuple_info_p->l2.vlan[i].u16[0]);
                    vlan.u16[1] = ntohs(tuple_info_p->l2.vlan[i].u16[1]);

                    xbow_print(s, "VLAN[%d] " BLOG_VLAN_HDR_FMT "\n", i, BLOG_VLAN_HDR(vlan));
                }
            }
            else
            {
                xbow_print(s, CROSSBOW_RSB_UCAST_L2_TCP_PURE_ACK_FMT
                           "ip_tos 0x%02x, " CROSSBOW_RSB_UCAST_L2_ETHERTYPE_FMT "\n"
                           "dst_mac_crc32 0x%08x, src_mac_crc32 0x%08x\n"
                           "vlan_tag_crc32 0x%08x\n",
                           CROSSBOW_RSB_UCAST_L2_TCP_PURE_ACK_VAL(ucast_l2_p),
                           ucast_l2_p->ip_tos, CROSSBOW_RSB_UCAST_L2_ETHERTYPE_VAL(ucast_l2_p),
                           ucast_l2_p->dst_mac_crc32,
                           ucast_l2_p->src_mac_crc32, ucast_l2_p->vlan_tag_crc32);
            }

            break;
        }

        case CROSSBOW_RSB_FLOW_TYPE_MCAST:
        {
#ifdef mcast_p
#undef mcast_p
#endif
            crossbow_rsb_flow_mcast_t *mcast_p = &tuple_p->mcast;

            if(tuple_info_p)
            {
                if(tuple_info_p->l3.is_ipv6)
                {
                    xbow_print(s, "client_id %d, ip_protocol %d, ip_tos 0x%02x\n"
                               "IPv6 src_addr " BLOG_IPV6_ADDR_FMT " (0x%08x)\n"
                               "IPv6 dst_addr " BLOG_IPV6_ADDR_FMT " (0x%08x)\n"
                               "nbr_of_vlans %d, outer_vlan_id %d, inner_vlan_id %d\n",
                               mcast_p->client_id, mcast_p->ip_protocol, mcast_p->ip_tos,
                               BLOG_IPV6_ADDR(tuple_info_p->l3.ipv6.src_addr.u8),
                               mcast_p->ip_src_addr,
                               BLOG_IPV6_ADDR(tuple_info_p->l3.ipv6.dst_addr.u8),
                               mcast_p->ip_dst_addr,
                               mcast_p->nbr_of_vlans,
                               mcast_p->outer_vlan_id, mcast_p->inner_vlan_id);
                }
                else
                {
                    xbow_print(s, "client_id %d, ip_protocol %d, ip_tos 0x%02x\n"
                               "IPv4 src_addr " BLOG_IPV4_ADDR_FMT "\n"
                               "IPv4 dst_addr " BLOG_IPV4_ADDR_FMT "\n"
                               "nbr_of_vlans %d, outer_vlan_id %d, inner_vlan_id %d\n",
                               mcast_p->client_id, mcast_p->ip_protocol, mcast_p->ip_tos,
                               BLOG_IPV4_ADDR_HOST(mcast_p->ip_src_addr),
                               BLOG_IPV4_ADDR_HOST(mcast_p->ip_dst_addr),
                               mcast_p->nbr_of_vlans,
                               mcast_p->outer_vlan_id, mcast_p->inner_vlan_id);
                }
            }
            else
            {
                xbow_print(s, "client_id %d, ip_protocol %d, ip_tos 0x%02x\n"
                           "ip_src_addr " BLOG_IPV4_ADDR_FMT " (0x%08x)\n"
                           "ip_dst_addr " BLOG_IPV4_ADDR_FMT " (0x%08x)\n"
                           "nbr_of_vlans %d, outer_vlan_id %d, inner_vlan_id %d\n",
                           mcast_p->client_id, mcast_p->ip_protocol, mcast_p->ip_tos,
                           BLOG_IPV4_ADDR_HOST(mcast_p->ip_src_addr),
                           mcast_p->ip_src_addr, BLOG_IPV4_ADDR_HOST(mcast_p->ip_dst_addr),
                           mcast_p->ip_dst_addr, mcast_p->nbr_of_vlans,
                           mcast_p->outer_vlan_id, mcast_p->inner_vlan_id);
            }

            break;
        }

        default:
            /* We should never get here */
            xbow_print(s, "Internal Error\n");
    }
}

char *crossbow_rsb_l4_type_name(crossbow_rsb_t *rsb_p)
{
    switch(rsb_p->l4_type)
    {
        case L4_TYPE_UNKNOWN:
            return (char *)"UNKNOWN";

        case L4_TYPE_UDP:
            return (char *)"UDP";

        case L4_TYPE_TCP:
            return (char *)"TCP";

        case L4_TYPE_TCP_PURE_ACK:
            return (char *)"TCP_PURE_ACK";

        case L4_TYPE_UDP_LITE:
            return (char *)"UDP_LITE";

        case L4_TYPE_IPSEC_ESP:
            return (char *)"IPSEC_ESP";

        case L4_TYPE_IPSEC_AH:
            return (char *)"IPSEC_AH";

        case L4_TYPE_GRE:
            return (char *)"GRE";

        default:
            return (char *)"*** ERROR ***";
    }
}

void crossbow_rsb_dump(struct seq_file *s, crossbow_rsb_t *rsb_p,
                       crossbow_rsb_flow_tuple_info_t *tuple_info_p)
{
    crossbow_rsb_flow_tuple_t *tuple_p = &rsb_p->tuple;

    xbow_print(s, "\nRSB\n");

    crossbow_rsb_mem_dump(s, rsb_p, sizeof(crossbow_rsb_t));

    xbow_print(s, "\nRSB Parsing Info\n");

    xbow_print(s, "mlt_hit %u, mlt_index %u, pkt_type %u, l3_type %s (%u), l4_type %s\n"
               "parse_fail %u, checksum_status %u, length %u\n",
               rsb_p->mlt_hit, rsb_p->mlt_index, rsb_p->pkt_type,
               crossbow_rsb_l3_type_name(rsb_p->l3_type), rsb_p->l3_type,
               crossbow_rsb_l4_type_name(rsb_p), rsb_p->parse_fail,
               rsb_p->checksum_status, rsb_p->length);

    xbow_print(s, "ip_offset %u, ip_tos 0x%02x, ip_length %u, l4_offset %u\n"
               "ip_frag_offset %u, ip_mf %u, ip_df %u\n",
               rsb_p->ip_offset, rsb_p->ip_tos, rsb_p->ip_length, rsb_p->l4_offset,
               rsb_p->ip_frag_offset, rsb_p->ip_mf, rsb_p->ip_df);

    xbow_print(s, "nbr_of_vlans %u, pppoe %u, llc_snap %u\n"
               "ip_version_mismatch %u, ip_options %u, ip_dst_options %u, ip_routing %u\n",
               rsb_p->nbr_of_vlans, rsb_p->pppoe, rsb_p->llc_snap,
               rsb_p->ip_version_mismatch, rsb_p->ip_options,
               rsb_p->ip_dst_options, rsb_p->ip_routing);

    xbow_print(s, "ttl_expired %u, tcp_rst_syn_fin %u, tuple_crc16 0x%04x\n",
               rsb_p->ttl_expired, rsb_p->tcp_rst_syn_fin, rsb_p->tuple_crc16);

    xbow_print(s, "\nRSB Tuple\n");

    __crossbow_rsb_tuple_dump(s, tuple_p, tuple_info_p, NULL);
}
