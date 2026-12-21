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
#ifndef __BLOG_H_INCLUDED__
#define __BLOG_H_INCLUDED__


/* Blog.h FOR PYTHON PKTRUNNER EXTENSION   */
/*-----------------------------------------*/

/* 
* <:copyright-BRCM:2003:DUAL/GPL:standard
* 
*    Copyright (c) 2003 Broadcom 
*    All Rights Reserved
* 
* Unless you and Broadcom execute a separate written software license
* agreement governing use of this software, this software is licensed
* to you under the terms of the GNU General Public License version 2
* (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
* with the following added to such license:
* 
*    As a special exception, the copyright holders of this software give
*    you permission to link this software with independent modules, and
*    to copy and distribute the resulting executable under terms of your
*    choice, provided that you also meet, for each linked independent
*    module, the terms and conditions of the license of that module.
*    An independent module is a module which is not derived from this
*    software.  The special exception does not apply to any modifications
*    of the software.
* 
* Not withstanding the above, under no circumstances may you combine
* this software in any way with any other Broadcom software provided
* under a license other than the GPL, without Broadcom's express prior
* written consent.
* 
:>
*/

/*
 *******************************************************************************
 *
 * File Name  : pktrnr_blog.h
 *
 * Description:
 *
 * This is a smaller copy of the file found in comengine/kernel...
 * It contains only the necessary fields to run PktRunner.
 * If it fails compilation it is because PktRunner is now
 * using new fields from Blog.h.  Modify this file and add
 * the new fields.
 *
 *******************************************************************************
 */

#define BLOG_VERSION            "v3.0"

#include "pktrunner_blog_rule.h"

extern const uint8_t    rfc2684HdrLength[];

#define BLOG_DECL(x) x,
#define BLOG_NULL                   ((Blog_t*)NULL)

/*
 *------------------------------------------------------------------------------
 * RFC 2684 header logging.
 * CAUTION: 0'th enum corresponds to either header was stripped or zero length
 *          header. VC_MUX_PPPOA and VC_MUX_IPOA have 0 length RFC2684 header.
 *          PTM does not have an rfc2684 header.
 *------------------------------------------------------------------------------
 */
typedef enum {
        BLOG_DECL(RFC2684_NONE)         /*                               */
        BLOG_DECL(LLC_SNAP_ETHERNET)    /* AA AA 03 00 80 C2 00 07 00 00 */
        BLOG_DECL(LLC_SNAP_ROUTE_IP)    /* AA AA 03 00 00 00 08 00       */
        BLOG_DECL(LLC_ENCAPS_PPP)       /* FE FE 03 CF                   */
        BLOG_DECL(VC_MUX_ETHERNET)      /* 00 00                         */
        BLOG_DECL(VC_MUX_IPOA)          /*                               */
        BLOG_DECL(VC_MUX_PPPOA)         /*                               */
        BLOG_DECL(PTM)                  /*                               */
        BLOG_DECL(RFC2684_MAX)
} Rfc2684_t;


/*
 *------------------------------------------------------------------------------
 * Denotes the type of physical interface and the presence of a preamble.
 *------------------------------------------------------------------------------
 */
typedef enum {
    BLOG_DECL(BLOG_NOPHY) /* index 0 placeholder for non-bloggable interface */
    BLOG_DECL(BLOG_XTMPHY)
    BLOG_DECL(BLOG_ENETPHY)
    BLOG_DECL(BLOG_GPONPHY)
    BLOG_DECL(BLOG_EPONPHY)
    BLOG_DECL(BLOG_USBPHY)
    BLOG_DECL(BLOG_WLANPHY)
    BLOG_DECL(BLOG_GENPHY)
    BLOG_DECL(BLOG_TCP_LOCALPHY)
    BLOG_DECL(BLOG_SPU_DS)
    BLOG_DECL(BLOG_SPU_US)
    BLOG_DECL(BLOG_SPDTST)
    BLOG_DECL(BLOG_WGPHY)
    BLOG_DECL(BLOG_MAXPHY)
} BlogPhy_t;

/* No blog.c/strBlogPhy in the RDP_SIM build (no real kernel blog module to
 * export it from), so mirror the real linux/blog.h blog_phy_str() helper
 * here instead of duplicating an extern array with no .c to define it in. */
static inline const char * blog_phy_str(uint8_t phyHdrType)
{
    switch (phyHdrType)
    {
        case BLOG_NOPHY:        return "NOPHY";
        case BLOG_XTMPHY:       return "XTM";
        case BLOG_ENETPHY:      return "ENET";
        case BLOG_GPONPHY:      return "GPON";
        case BLOG_EPONPHY:      return "EPON";
        case BLOG_USBPHY:       return "USB";
        case BLOG_WLANPHY:      return "WLAN";
        case BLOG_GENPHY:       return "GEN";
        case BLOG_TCP_LOCALPHY: return "TCP_LOCAL";
        case BLOG_SPU_DS:       return "SPU_DS";
        case BLOG_SPU_US:       return "SPU_US";
        case BLOG_SPDTST:       return "SPDTST";
        case BLOG_WGPHY:        return "WG";
        default:                return "UNKNOWN";
    }
}


/*
 *------------------------------------------------------------------------------
 * Logging of a maximum 4 "virtual" network devices that a flow can traverse.
 * Virtual devices are interfaces that do not perform the actual DMA transfer.
 * E.g. an ATM interface would be referred to as a physical interface whereas
 * a ppp interface would be referred to as a Virtual interface.
 *------------------------------------------------------------------------------
 */
#define MAX_VIRT_DEV           7

/*
 *------------------------------------------------------------------------------
 * Denotes the tos mode.
 *------------------------------------------------------------------------------
 */
typedef enum {
    BLOG_DECL(BLOG_TOS_FIXED)
    BLOG_DECL(BLOG_TOS_INHERIT)
    BLOG_DECL(BLOG_TOS_MAX)
} BlogTos_t;

/*
 * -----------------------------------------------------------------------------
 * Support accleration of L2, L3 packets.
 *
 * When acceleration support is enabled system wide, the default to be used may
 * be set in CC_BLOG_SUPPORT_ACCEL_MODE which gets saved in blog_support_accel_mode_g.
 * One may change the default (at runtime) by invoking blog_support_accel_mode().
 * -----------------------------------------------------------------------------
 */


/* Traffic type */
typedef enum {
    BLOG_DECL(BlogTraffic_IPV4_UCAST)
    BLOG_DECL(BlogTraffic_IPV6_UCAST)
    BLOG_DECL(BlogTraffic_IPV4_MCAST)
    BLOG_DECL(BlogTraffic_IPV6_MCAST)
    BLOG_DECL(BlogTraffic_Layer2_Flow)
    BLOG_DECL(BlogTraffic_MAX)
} BlogTraffic_t;


#define BLOG_SET_PHYHDR(a, b)   ( (((a) & 0xf) << 4) | ((b) & 0xf) )
#define BLOG_GET_PHYTYPE(a)     ( (a) & 0xf )
#define BLOG_GET_PHYLEN(a)      ( (a) >> 4 )

#define BLOG_PHYHDR_MASK        0xff
#define BLOG_SET_HW_ACT(a)      ( ((a) & 0xf) << 8 )
#define BLOG_GET_HW_ACT(a)      ( (a) >> 8 )



/*
 * -----------------------------------------------------------------------------
 *                      Section: Definition of a Blog_t
 * -----------------------------------------------------------------------------
 */


#define BLOG_ENCAP_MAX          6       /* Maximum number of L2 encaps        */
#define BLOG_HDRSZ_MAX          32      /* Maximum size of L2 encaps          */

typedef enum {
        BLOG_DECL(GRE_ETH)             /* e.g. BLOG_XTMPHY, BLOG_GPONPHY     */
        BLOG_DECL(BCM_XPHY)             /* e.g. BLOG_XTMPHY, BLOG_GPONPHY     */
        BLOG_DECL(BCM_SWC)              /* BRCM LAN Switch Tag/Header         */
        BLOG_DECL(ETH_802x)             /* Ethernet                           */
        BLOG_DECL(VLAN_8021Q)           /* Vlan 8021Q (incld stacked)         */
        BLOG_DECL(PPPoE_2516)           /* PPPoE RFC 2516                     */
        BLOG_DECL(PPP_1661)             /* PPP RFC 1661                       */
        BLOG_DECL(PLD_IPv4)             /* Payload IPv4                       */
        BLOG_DECL(PLD_IPv6)             /* Payload IPv6                       */
        BLOG_DECL(PPTP)                 /* PPTP Header                        */
        BLOG_DECL(L2TP)                 /* L2TP Header                        */
        BLOG_DECL(GRE)                  /* GRE Header                         */
        BLOG_DECL(ESP)                  /* ESP Header                         */
        BLOG_DECL(DEL_IPv4)             /* Outer IPv4                         */
        BLOG_DECL(DEL_IPv6)             /* Outer IPv6                         */
        BLOG_DECL(DEL_L2)               /* L2 DEL                             */
        BLOG_DECL(PLD_L2)               /* L2 PLD                             */
        BLOG_DECL(HDR0_IPv4)            /* IPv4 Inner Header 0                */
        BLOG_DECL(HDR0_IPv6)            /* IPv6 Inner Header 0                */
        BLOG_DECL(HDR0_L2)              /* L2 Inner Header 0                  */
        BLOG_DECL(GREoESP_type)         /* GRE over ESP type                  */
        BLOG_DECL(GREoESP_type_resvd)   /* GRE over ESP type                  */
        BLOG_DECL(GREoESP)              /* GRE over ESP                       */
        BLOG_DECL(NPT6)                 /* NPT6                               */
        BLOG_DECL(PASS_THRU)            /* pass-through                       */
        BLOG_DECL(DEL_DST_OPTS)         /* Delivery IPv6 Dest options         */
        BLOG_DECL(PLD_DST_OPTS)         /* Payload IPv6 Dest options          */
        BLOG_DECL(LLC_SNAP)             /* LLC_SNAP                           */
        BLOG_DECL(VXLAN)                /* VXLAN Header                       */
        BLOG_DECL(GRE_ETH_IPv4)         /* L2 GRE inner header type IPv4      */
        BLOG_DECL(GRE_ETH_IPv6)         /* L2 GRE inner header type IPv6      */        
        BLOG_DECL(ESPoUDP)              /* ESP tunnel over UDP                */
        BLOG_DECL(unused)               /* unused                             */
        BLOG_DECL(PROTO_MAX)
} BlogEncap_t;

#define BLOG_CHAN_INVALID   0xFF

#define HDR_BMAP_IPV4           1
#define HDR_BMAP_IPV6           2
#define HDR_BMAP_L2             3

/* GREoESP flag indicates whether it is GRE over ESP, or ESP over GRE */
#define BLOG_ESPoGRE            0
#define BLOG_GREoESP            1

#define BLOG_GREoESP_44         0
#define BLOG_GREoESP_64         1
#define BLOG_GREoESP_46         2
#define BLOG_GREoESP_66         3

#define BLOG_ESPoGRE_44         0
#define BLOG_ESPoGRE_64         1
#define BLOG_ESPoGRE_46         2
#define BLOG_ESPoGRE_66         3

#define BLOG_ESP_MODE_TUNNEL    0
#define BLOG_ESP_MODE_TRANSPORT 1

#define BLOG_ESP_SPI_LEN        4
#define BLOG_ESP_SEQNUM_LEN     4
#define BLOG_ESP_SEQNUM_HI_LEN  4
#define BLOG_ESP_PADLEN_LEN     1
#define BLOG_ESP_NEXT_PROTO_LEN 1

typedef struct {
    uint8_t         channel;        /* e.g. port number, txchannel, ... */

    union {
        struct {
            uint8_t         phyHdrLen   : 4;
            uint8_t         phyHdrType  : 4;
        };
        uint8_t             phyHdr;
    };

    union {
        struct {
                uint32_t         GRE_ETH     : 1;    /* Ethernet over GRE */
                uint32_t         BCM_XPHY    : 1;    /* e.g. BCM_XTM */
                uint32_t         BCM_SWC     : 1;
                uint32_t         ETH_802x    : 1;
                uint32_t         VLAN_8021Q  : 1;
                uint32_t         PPPoE_2516  : 1;
                uint32_t         PPP_1661    : 1;
                uint32_t         PLD_IPv4    : 1;

                uint32_t         PLD_IPv6    : 1;
                uint32_t         PPTP        : 1;
                uint32_t         L2TP        : 1;
                uint32_t         GRE         : 1;
                uint32_t         ESP         : 1;
                uint32_t         DEL_IPv4    : 1;
                uint32_t         DEL_IPv6    : 1;
                uint32_t         DEL_L2      : 1;

                uint32_t         PLD_L2      : 1;
                uint32_t         HDR0_IPv4   : 1;
                uint32_t         HDR0_IPv6   : 1;
                uint32_t         HDR0_L2     : 1;
                uint32_t         GREoESP_type: 2;
                uint32_t         GREoESP     : 1;
                uint32_t         NPT6        : 1;

                uint32_t         PASS_THRU   : 1;
                uint32_t         DEL_DST_OPTS: 1; /* Delivery IPv6 Ext Hdr Dest Options */
                uint32_t         PLD_DST_OPTS: 1; /* Payload IPv6 Ext Hdr Dest Options */
                uint32_t         LLC_SNAP    : 1;
                uint32_t         VXLAN       : 1;
                uint32_t         GRE_ETH_IPv4: 1;    /* GRE inner header type IPv4 */
                uint32_t         GRE_ETH_IPv6: 1;    /* GRE inner header type IPv6 */                
                uint32_t         ESPoUDP     : 1;

        }               bmap;/* as per order of BlogEncap_t enums declaration */
        uint32_t        hdrs;
    }; 
} BlogInfo_t;

/*
 *------------------------------------------------------------------------------
 * Buffer to log IP Tuple.
 * Packed: 1 16byte cacheline.
 *------------------------------------------------------------------------------
 */
typedef struct {
    uint16_t   source;
    uint16_t   dest;
} ports_t;
 

struct blogTuple_t {
    uint32_t        saddr;          /* IP header saddr */
    uint32_t        daddr;          /* IP header daddr */

    union {
        ports_t     port;
        uint32_t    ports;
        struct
        {
            uint16_t    unused;
            uint16_t    gre_callid;
        };
        uint32_t    esp_spi;
    };

    uint8_t         ttl;            /* IP header ttl */
    uint8_t         tos;            /* IP header tos */
    uint16_t        check;          /* checksum: rx tuple=l3, tx tuple=l4 */

};
typedef struct blogTuple_t BlogTuple_t;

#define NEXTHDR_IPV4 IPPROTO_IPIP
#define FLOW_LKUP_PROTO(blog_p)      (blog_p->is_tunnel ? blog_p->tunnel.match.protocol : blog_p->key.protocol)

/* MARCOS from Linux/blog.h */
#define BLOG_RX_L2(b)               (blog_p->rx.info.bmap.PLD_L2 && !b->rx.unknown_ucast)
#define BLOG_RX_MCAST(b)            (b->rx.multicast)
#define BLOG_RX_UCAST(b)            (!b->rx.multicast && !b->rx.unknown_ucast)
#define BLOG_RX_UNKNOWN_UCAST(b)    (!b->rx.multicast && b->rx.unknown_ucast)
#define BLOG_IS_MASTER(b)           ((BLOG_RX_UNKNOWN_UCAST(b) || b->rx.multicast) && b->client_id == BLOG_MCAST_MASTER_CLIENT_ID)
#define BLOG_RX_MCAST_MASTER(b)     (b->rx.multicast && b->client_id == BLOG_MCAST_MASTER_CLIENT_ID)

#define GRE_MAX_HDR_LEN  (sizeof(struct ipv6hdr) + BLOG_HDRSZ_MAX + BLOG_GRE_HDR_LEN)

#define HDRS_IPinIP     ((1<<GRE) | (1<<PLD_IPv4) | (1<<PLD_IPv6) | (1<<PLD_L2) | \
                         (1<<HDR0_IPv4) | (1<<HDR0_IPv6) | (1<<HDR0_L2) |  \
                         (1<<DEL_IPv4) | (1<<DEL_IPv6) | (1<<DEL_L2) | (1<<VXLAN))

#define HDRS_EIPinIP    (HDRS_IPinIP | (1<<GREoESP) | (3<<GREoESP_type) | (1<<ESP) | (1<<ESPoUDP)) 

#define HDRS_IP4in4     ((1<<PLD_IPv4) | (1<<DEL_IPv4))
#define HDRS_IP6in4     ((1<<PLD_IPv6) | (1<<DEL_IPv4))
#define HDRS_IP4in6     ((1<<PLD_IPv4) | (1<<DEL_IPv6))
#define HDRS_IP6in6     ((1<<PLD_IPv6) | (1<<DEL_IPv6))
#define HDRS_GIP4       ((1<<PLD_IPv4) | (1<<GRE))
#define HDRS_GIP6       ((1<<PLD_IPv6) | (1<<GRE))
#define HDRS_GL2        ((1<<PLD_L2) | (1<<GRE))
#define HDRS_EIP4       ((1<<PLD_IPv4) | (1<<ESP))
#define HDRS_IP2in4     ((1<<PLD_L2) | (1<<DEL_IPv4))
#define HDRS_IP2in6     ((1<<PLD_L2) | (1<<DEL_IPv6))
#define HDRS_EIP4in6    ((1<<PLD_IPv4) | (1<<DEL_IPv6) | (1<<ESP))
#define HDRS_EIP6in6    ((1<<PLD_IPv6) | (1<<DEL_IPv6) | (1<<ESP))
#define HDRS_2in2       ((1<<PLD_L2) | (1<<DEL_L2))

#define RX_IP4in6(b)    (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_IP4in6)
#define RX_IP6in4(b)    (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_IP6in4)
#define TX_IP4in6(b)    (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_IP4in6)
#define TX_IP6in4(b)    (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_IP6in4)
#define RX_L2inL2(b)    (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_2in2)
#define TX_NONE(b)      (((b)->tx.info.hdrs & HDRS_IPinIP)==0)

#define RX_IPV4(b)      ((b)->rx.info.bmap.PLD_IPv4)
#define TX_IPV4(b)      ((b)->tx.info.bmap.PLD_IPv4)
#define RX_IPV6(b)      ((b)->rx.info.bmap.PLD_IPv6)
#define TX_IPV6(b)      ((b)->tx.info.bmap.PLD_IPv6)
#define RX_IPV4_DEL(b)  ((b)->rx.info.bmap.DEL_IPv4)
#define TX_IPV4_DEL(b)  ((b)->tx.info.bmap.DEL_IPv4)
#define RX_IPV6_DEL(b)  ((b)->rx.info.bmap.DEL_IPv6)
#define TX_IPV6_DEL(b)  ((b)->tx.info.bmap.DEL_IPv6)
#define PT(b)           ((b)->tx.info.bmap.PASS_THRU)

#define TX_PHY_TYPE(b)  ((b)->tx.info.phyHdrType)
#define RX_PHY_TYPE(b)  ((b)->rx.info.phyHdrType)

#define RX_GRE(b)       ((b)->rx.info.bmap.GRE)
#define TX_GRE(b)       ((b)->tx.info.bmap.GRE)
#define RX_ESP(b)       ((b)->rx.info.bmap.ESP)
#define TX_ESP(b)       ((b)->tx.info.bmap.ESP)
#define RX_ESPoUDP(b)   ((b)->rx.info.bmap.ESPoUDP)
#define TX_ESPoUDP(b)   ((b)->tx.info.bmap.ESPoUDP)
#define ESPoUDP(b)      ((b)->rx.info.bmap.ESPoUDP || (b)->tx.info.bmap.ESPoUDP)
#define PT_ESPoUDP(b)   (RX_ESPoUDP(b) && TX_ESPoUDP(b))
#define PT_ESPv4oUDP(b)   (RX_IPV4(b) && (b)->esp_over_udp_pt)
#define PT_ESPv6oUDP(b)   (RX_IPV6(b) && (b)->esp_over_udp_pt)
#define IS_ESPoUDP_SPU_DS(b)  ( RX_ESPoUDP(b) && TX_ESPoUDP(b) && (TX_PHY_TYPE(b) == BLOG_SPU_DS) )
#define IS_ESPoUDP_SPU_US(b)  ( RX_ESPoUDP(b) && TX_ESPoUDP(b) && (RX_PHY_TYPE(b) == BLOG_SPU_US) )
#define RX_ESPv4oUDP(b)   (RX_IPV4(b) && ((RX_ESP(b) && !RX_ESPoUDP(b) && TX_ESPoUDP(b)) || (b)->esp_over_udp_pt))
#define TX_ESPv4oUDP(b)   (TX_IPV4(b) && (TX_ESPoUDP(b) || (b)->esp_over_udp_pt))
#define RX_ESPv6oUDP(b)   (RX_IPV6(b) && ((RX_ESP(b) && !RX_ESPoUDP(b) && TX_ESPoUDP(b)) || (b)->esp_over_udp_pt))
#define TX_ESPv6oUDP(b)   (TX_IPV6(b) && ((RX_ESPoUDP(b) && TX_ESPoUDP(b)) || (b)->esp_over_udp_pt))
#define RX_GRE_ETH(b)   ((b)->rx.info.bmap.GRE_ETH)
#define TX_GRE_ETH(b)   ((b)->tx.info.bmap.GRE_ETH)
#define TX_VXLAN(b)     ((b)->tx.info.bmap.VXLAN)
#define RX_VXLAN(b)     ((b)->rx.info.bmap.VXLAN)
#define VXLAN(b)        (TX_VXLAN(b) || RX_VXLAN(b))

#define RX_IPV4ONLY(b)  (((b)->rx.info.hdrs & HDRS_IPinIP)==(1 << PLD_IPv4))
#define TX_IPV4ONLY(b)  (((b)->tx.info.hdrs & HDRS_IPinIP)==(1 << PLD_IPv4))
#define RX_IPV6ONLY(b)  (((b)->rx.info.hdrs & HDRS_IPinIP)==(1 << PLD_IPv6))
#define TX_IPV6ONLY(b)  (((b)->tx.info.hdrs & HDRS_IPinIP)==(1 << PLD_IPv6))
#define RX_L2ONLY(b)    (((b)->rx.info.hdrs & HDRS_IPinIP)==(1 << PLD_L2))
#define TX_L2ONLY(b)    (((b)->tx.info.hdrs & HDRS_IPinIP)==(1 << PLD_L2))

#define CHK_RX_GIPV4(b)    (((b)->rx.info.hdrs & ((1 << DEL_IPv4) | (1 << PLD_IPv4))) && RX_GRE(b))
#define CHK_RX_GIPV6(b)    (((b)->rx.info.hdrs & ((1 << DEL_IPv6) | (1 << PLD_IPv6))) && RX_GRE(b))


#define RX_IPV4_OUTER(b) (RX_IPV4ONLY(b) || RX_IPV4_DEL(b))
#define TX_IPV4_OUTER(b) (TX_IPV4ONLY(b) || TX_IPV4_DEL(b))
#define PT4(b)          (RX_IPV4ONLY(b) && TX_IPV4ONLY(b) && PT(b))

#define RX_IPV6_OUTER(b) (RX_IPV6ONLY(b) || RX_IPV6_DEL(b))
#define TX_IPV6_OUTER(b) (TX_IPV6ONLY(b) || TX_IPV6_DEL(b))
#define PT6(b)          (RX_IPV6ONLY(b) && TX_IPV6ONLY(b) && PT(b))

#define HDRS_IPV4       ((1 << PLD_IPv4) | (1 << DEL_IPv4))
#define HDRS_IPV6       ((1 << PLD_IPv6) | (1 << DEL_IPv6))

/* RX/TX is ESPv4 */
#define RX_E4(b)        (((b)->rx.info.hdrs & HDRS_EIPinIP)==((1 << PLD_IPv4)|(1 << ESP)))
#define TX_E4(b)        (((b)->tx.info.hdrs & HDRS_EIPinIP)==((1 << PLD_IPv4)|(1 << ESP)))

/* RX/TX ESPv4 over DSLite tunnel WAN side */
#define RX_E4in6(b)    (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP4in6)
#define TX_E4in6(b)    (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP4in6)

/* ESPv4 pass-thru over DSLite tunnel */
#define EoT4in6UP(b)  (RX_E4(b) && TX_E4in6(b))
#define EoT4in6DN(b)  (RX_E4in6(b) && TX_E4(b))

#define HDRS_GIP4in4    ((1<<GRE) | HDRS_IP4in4)
#define HDRS_GIP6in4    ((1<<GRE) | HDRS_IP6in4)
#define HDRS_GIP2in4    ((1<<GRE) | HDRS_IP2in4)

#define HDRS_GIP4in6    ((1<<GRE) | HDRS_IP4in6)
#define HDRS_GIP6in6    ((1<<GRE) | HDRS_IP6in6)
#define HDRS_GIP2in6    ((1<<GRE) | HDRS_IP2in6)

#define RX_GIPV4ONLY(b)  (((b)->rx.info.hdrs & HDRS_IPinIP)== HDRS_GIP4)
#define TX_GIPV4ONLY(b)  (((b)->tx.info.hdrs & HDRS_IPinIP)== HDRS_GIP4)
#define RX_GIPV6ONLY(b)  (((b)->rx.info.hdrs & HDRS_IPinIP)== HDRS_GIP6)
#define TX_GIPV6ONLY(b)  (((b)->tx.info.hdrs & HDRS_IPinIP)== HDRS_GIP6)
#define RX_GL2ONLY(b)   (((b)->rx.info.hdrs & HDRS_IPinIP)== HDRS_GL2)
#define TX_GL2ONLY(b)   (((b)->tx.info.hdrs & HDRS_IPinIP)== HDRS_GL2)

#define RX_GIP4in4(b)   (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_GIP4in4)
#define TX_GIP4in4(b)   (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_GIP4in4)
#define RX_GIP6in4(b)   (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_GIP6in4)
#define TX_GIP6in4(b)   (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_GIP6in4)
#define RX_GIP2in4(b)   (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_GIP2in4)
#define TX_GIP2in4(b)   (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_GIP2in4)
#define RX_GIP46in4(b)  (RX_GIP4in4(b) || RX_GIP6in4(b))
#define TX_GIP46in4(b)  (TX_GIP4in4(b) || TX_GIP6in4(b))

#define RX_GIP4in6(b)   (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_GIP4in6)
#define TX_GIP4in6(b)   (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_GIP4in6)
#define RX_GIP6in6(b)   (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_GIP6in6)
#define TX_GIP6in6(b)   (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_GIP6in6)
#define RX_GIP2in6(b)   (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_GIP2in6)
#define TX_GIP2in6(b)   (((b)->tx.info.hdrs & HDRS_IPinIP)==HDRS_GIP2in6)
#define RX_GIP46in6(b)  (RX_GIP4in6(b) || RX_GIP6in6(b))
#define TX_GIP46in6(b)  (TX_GIP4in6(b) || TX_GIP6in6(b))

#define T4in6UP(b)     (TX_IP4in6(b) && (RX_IPV4ONLY(b) || RX_GIP4in4(b) || RX_GIP4in6(b)))
#define T4in6DN(b)     (RX_IP4in6(b) && (TX_IPV4ONLY(b) || TX_GIP4in4(b) || TX_GIP4in6(b)))
#define T4in6DN_NoRxVx(b)   (T4in6DN(b) && !RX_VXLAN(b))

#define T6in4UP(b)      (TX_IP6in4(b) && (RX_IPV6ONLY(b) || RX_GIP6in4(b) || RX_GIP6in6(b)))
#define T6in4DN(b)      (RX_IP6in4(b) && (TX_IPV6ONLY(b) || TX_GIP6in4(b) || TX_GIP6in6(b)))

#define CHK4in6(b)      (T4in6UP(b) || T4in6DN(b))
#define CHK6in4(b)      (T6in4UP(b) || T6in4DN(b)) 
#define CHK4to4(b)      (RX_IPV4ONLY(b) && TX_IPV4ONLY(b))
#define CHK6to6(b)      (RX_IPV6ONLY(b) && TX_IPV6ONLY(b))


#define TG4in4UP(b)     (TX_GIP4in4(b) && (RX_IPV4ONLY(b) || RX_IPV6ONLY(b) || RX_IP4in6(b)))
#define TG4in4DN(b)     (RX_GIP4in4(b) && (TX_IPV4ONLY(b) || TX_IPV6ONLY(b) || TX_IP4in6(b)))
#define TG6in4UP(b)     (TX_GIP6in4(b) && (RX_IPV4ONLY(b) || RX_IPV6ONLY(b) || RX_IP6in4(b)))
#define TG6in4DN(b)     (RX_GIP6in4(b) && (TX_IPV4ONLY(b) || TX_IPV6ONLY(b) || TX_IP6in4(b)))
#define TG2in4UP(b)     (RX_L2ONLY(b) && TX_GIP2in4(b))
#define TG2in4DN(b)     (RX_GIP2in4(b) && TX_L2ONLY(b))

#define TGL2_4in6UP(b)  (RX_L2ONLY(b) && TX_GRE_ETH(b) && TX_GIP2in6(b) && !((b)->tx.info.bmap.GRE_ETH_IPv6) && ((b)->tx.info.bmap.GRE_ETH_IPv4))
#define TGL2_4in6DN(b)  (RX_GRE_ETH(b) && RX_GIP2in6(b) && TX_L2ONLY(b) && !((b)->rx.info.bmap.GRE_ETH_IPv6) && ((b)->rx.info.bmap.GRE_ETH_IPv4))
#define TGL2_6in6UP(b)  (RX_L2ONLY(b) && TX_GRE_ETH(b) && TX_GIP2in6(b) && ((b)->tx.info.bmap.GRE_ETH_IPv6) && !((b)->tx.info.bmap.GRE_ETH_IPv4))
#define TGL2_6in6DN(b)  (RX_GRE_ETH(b) && RX_GIP2in6(b) && TX_L2ONLY(b) && ((b)->rx.info.bmap.GRE_ETH_IPv6) && !((b)->rx.info.bmap.GRE_ETH_IPv4))
#define TGL2_6in4UP(b)  (RX_L2ONLY(b) && TX_GRE_ETH(b) && TX_GIP2in4(b) && ((b)->tx.info.bmap.GRE_ETH_IPv6) && !((b)->tx.info.bmap.GRE_ETH_IPv4))
#define TGL2_6in4DN(b)  (RX_GRE_ETH(b) && RX_GIP2in4(b) && TX_L2ONLY(b) && ((b)->rx.info.bmap.GRE_ETH_IPv6) && !((b)->rx.info.bmap.GRE_ETH_IPv4))

#define TG4in6UP(b)     (TX_GIP4in6(b) && (RX_IPV4ONLY(b) || RX_IPV6ONLY(b) || RX_IP4in6(b)))
#define TG4in6DN(b)     (RX_GIP4in6(b) && (TX_IPV4ONLY(b) || TX_IPV6ONLY(b) || TX_IP4in6(b)))
#define TG6in6UP(b)     (TX_GIP6in6(b) && (RX_IPV4ONLY(b) || RX_IPV6ONLY(b) || RX_IP6in4(b)))
#define TG6in6DN(b)     (RX_GIP6in6(b) && (TX_IPV4ONLY(b) || TX_IPV6ONLY(b) || TX_IP6in4(b)))
#define TG2in6UP(b)     (RX_L2ONLY(b) && TX_GIP2in6(b))
#define TG2in6DN(b)     (RX_GIP2in6(b) && TX_L2ONLY(b))

#define TG24in4UP(b)    (TG4in4UP(b) || TG2in4UP(b))
#define TG24in4DN(b)    (TG4in4DN(b) || TG2in4DN(b))

#define TG24in6UP(b)    (TG4in6UP(b) || TG2in6UP(b))
#define TG24in6DN(b)    (TG4in6DN(b) || TG2in6DN(b))

#define CHKG4in4(b)     (TG4in4UP(b) || TG4in4DN(b))
#define CHKG6in4(b)     (TG6in4UP(b) || TG6in4DN(b))
#define CHKG2in4(b)     (TG2in4UP(b) || TG2in4DN(b))
#define CHKG46in4UP(b)  (TG4in4UP(b) || TG6in4UP(b))
#define CHKG46in4DN(b)  (TG4in4DN(b) || TG6in4DN(b))
#define CHKG46in4(b)    (CHKG4in4(b) || CHKG6in4(b))
#define CHKG246in4UP(b) (TG4in4UP(b) || TG6in4UP(b) || TG2in4UP(b))
#define CHKG246in4DN(b) (TG4in4DN(b) || TG6in4DN(b) || TG2in4DN(b))
#define CHKG246in4(b)   (CHKG4in4(b) || CHKG6in4(b) || CHKG2in4(b))

#define CHKG4in6(b)     (TG4in6UP(b) || TG4in6DN(b))
#define CHKG6in6(b)     (TG6in6UP(b) || TG6in6DN(b))
#define CHKG2in6(b)     (TG2in6UP(b) || TG2in6DN(b))
#define CHKG46in6UP(b)  (TG4in6UP(b) || TG6in6UP(b))
#define CHKG46in6DN(b)  (TG4in6DN(b) || TG6in6DN(b))
#define CHKG46in6(b)    (CHKG4in6(b) || CHKG6in6(b))
#define CHKG246in6UP(b) (TG4in6UP(b) || TG6in6UP(b) || TG2in6UP(b))
#define CHKG246in6DN(b) (TG4in6DN(b) || TG6in6DN(b) || TG2in6DN(b))
#define CHKG246in6(b)   (CHKG4in6(b) || CHKG6in6(b) || CHKG2in6(b))

#define PTG4(b)         (RX_GIPV4ONLY(b) && TX_GIPV4ONLY(b) && PT(b))
#define PTG6(b)         (RX_GIPV6ONLY(b) && TX_GIPV6ONLY(b) && PT(b))
#define TITO_RX_GIP246in4_TX_GIP246in4(b)        (!PT(b) && ((RX_GIP4in4(b) && TX_GIP4in4(b)) || \
                            (RX_GIP6in4(b) && TX_GIP6in4(b))))
#define TITO_RX_GIP246in6_TX_GIP246in6(b)        (!PT(b) && ((RX_GIP4in6(b) && TX_GIP4in6(b)) || \
                            (RX_GIP6in6(b) && TX_GIP6in6(b))))
#define TITO_RX_GIP246in6_TX_GIP246in4(b)        (!PT(b) && ((RX_GIP4in6(b) && TX_GIP4in4(b)) || \
                            (RX_GIP6in6(b) && TX_GIP6in4(b))))
#define TITO_RX_GIP246in4_TX_GIP246in6(b)        (!PT(b) && ((RX_GIP4in4(b) && TX_GIP4in6(b)) || \
                            (RX_GIP6in4(b) && TX_GIP6in6(b))))

#define L2ACCEL_PTG(b)  (RX_GL2ONLY(b) && TX_GL2ONLY(b))

#define HDRS_EIP4in4    ((1<<ESP) | HDRS_IP4in4)
#define HDRS_EIP6in4    ((1<<ESP) | HDRS_IP6in4)

#define RX_EIPV4ONLY(b)  (((b)->rx.info.hdrs & HDRS_EIPinIP)== HDRS_EIP4)
#define TX_EIPV4ONLY(b)  (((b)->tx.info.hdrs & HDRS_EIPinIP)== HDRS_EIP4)

#define RX_EIP4in4(b)   (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP4in4)
#define TX_EIP4in4(b)   (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP4in4)
#define RX_EIP6in4(b)   (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP6in4)
#define TX_EIP6in4(b)   (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP6in4)

#define TE4in4UP(b)     (RX_IPV4ONLY(b) && TX_EIP4in4(b))
#define TE4in4DN(b)     (RX_EIP4in4(b) && TX_IPV4ONLY(b))
#define TE6in4UP(b)     (RX_IPV6ONLY(b) && TX_EIP6in4(b))
#define TE6in4DN(b)     (RX_EIP6in4(b) && TX_IPV6ONLY(b))

#define CHKE46in4UP(b)  (TE4in4UP(b) || TE6in4UP(b))
#define CHKE46in4DN(b)  (TE4in4DN(b) || TE6in4DN(b))

#define CHKE4in4(b)     (TE4in4UP(b) || TE4in4DN(b))
#define CHKE6in4(b)     (TE6in4UP(b) || TE6in4DN(b))
#define CHKE46in4(b)    (CHKE4in4(b) || CHKE6in4(b))

#define PTE4(b)         (RX_EIPV4ONLY(b) && TX_EIPV4ONLY(b))

#define RX_EIP4in6(b)   (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP4in6)
#define TX_EIP4in6(b)   (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP4in6)
#define RX_EIP6in6(b)   (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP6in6)
#define TX_EIP6in6(b)   (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_EIP6in6)

#define TE4in6UP(b)     (RX_IPV4ONLY(b) && TX_EIP4in6(b))
#define TE4in6DN(b)     (RX_EIP4in6(b) && TX_IPV4ONLY(b))
#define TE6in6UP(b)     (RX_IPV6ONLY(b) && TX_EIP6in6(b))
#define TE6in6DN(b)     (RX_EIP6in6(b) && TX_IPV6ONLY(b))

#define CHKE46in6UP(b)  (TE4in6UP(b) || TE6in6UP(b))
#define CHKE46in6DN(b)  (TE4in6DN(b) || TE6in6DN(b))
#define CHKE4in6(b)     (TE4in6UP(b) || TE4in6DN(b))
#define CHKE6in6(b)     (TE6in6UP(b) || TE6in6DN(b))
#define CHKE46in6(b)    (CHKE4in6(b) || CHKE6in6(b))


#define HDRS_404        (1<<DEL_IPv4|1<<PLD_IPv4)
#define HDRS_464        (1<<DEL_IPv4|1<<HDR0_IPv6|1<<PLD_IPv4)
#define HDRS_606        (1<<DEL_IPv6|1<<PLD_IPv6)
#define HDRS_646        (1<<DEL_IPv6|1<<HDR0_IPv4|1<<PLD_IPv4)

#define RX_404(b)       (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_404)
#define RX_464(b)       (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_464)
#define RX_606(b)       (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_606)
#define RX_646(b)       (((b)->rx.info.hdrs & HDRS_IPinIP)==HDRS_646)


#define HDRS_444        (1<<DEL_IPv4|1<<HDR0_IPv4|1<<PLD_IPv4)
#define HDRS_644        (1<<DEL_IPv4|1<<HDR0_IPv4|1<<PLD_IPv6)
#define HDRS_244        (1<<DEL_IPv4|1<<HDR0_IPv4|1<<PLD_L2)


/* GRE over ESP */
#define HDRS_4oG4oE4    (BLOG_GREoESP_44<<GREoESP_type|1<<GREoESP|1<<ESP|1<<GRE|HDRS_444)
#define HDRS_6oG4oE4    (BLOG_GREoESP_44<<GREoESP_type|1<<GREoESP|1<<ESP|1<<GRE|HDRS_644)
#define HDRS_2oG4oE4    (BLOG_GREoESP_44<<GREoESP_type|1<<GREoESP|1<<ESP|1<<GRE|HDRS_244)
/* HDRS_GE2 excludes IP Hdrs */
#define HDRS_GE2        (BLOG_GREoESP_44<<GREoESP_type|1<<GREoESP|1<<ESP|1<<GRE|1<<PLD_L2)

#define RX_4oG4oE4(b)   (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_4oG4oE4)
#define TX_4oG4oE4(b)   (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_4oG4oE4)
#define RX_6oG4oE4(b)   (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_6oG4oE4)
#define TX_6oG4oE4(b)   (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_6oG4oE4)
#define RX_2oG4oE4(b)   (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_2oG4oE4)
#define TX_2oG4oE4(b)   (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_2oG4oE4)
#define RX_GoEo2(b)     (((b)->rx.info.hdrs & HDRS_EIPinIP)==HDRS_GE2)
#define TX_GoEo2(b)     (((b)->tx.info.hdrs & HDRS_EIPinIP)==HDRS_GE2)

#define T4oG4oE4UP(b)    (RX_IPV4ONLY(b) && TX_4oG4oE4(b))
#define T4oG4oE4DN(b)    (RX_4oG4oE4(b) && TX_IPV4ONLY(b))
#define T6oG4oE4UP(b)    (RX_IPV6ONLY(b) && TX_6oG4oE4(b))
#define T6oG4oE4DN(b)    (RX_6oG4oE4(b) && TX_IPV6ONLY(b))
#define T2oG4oE4UP(b)    (RX_L2ONLY(b) && (TX_2oG4oE4(b) || TX_GoEo2(b)))
#define T2oG4oE4DN(b)    ((RX_2oG4oE4(b) || RX_GoEo2(b)) && TX_L2ONLY(b))

#define CHK4oG4oE4UP(b)  (T4oG4oE4UP(b))
#define CHK4oG4oE4DN(b)  (T4oG4oE4DN(b))
#define CHK4oG4oE4(b)    (CHK4oG4oE4UP(b) || CHK4oG4oE4DN(b))

#define CHK6oG4oE4UP(b)  (T6oG4oE4UP(b))
#define CHK6oG4oE4DN(b)  (T6oG4oE4DN(b))
#define CHK6oG4oE4(b)    (CHK6oG4oE4UP(b) || CHK6oG4oE4DN(b))

#define CHK46oG4oE4DN(b) (CHK4oG4oE4DN(b) || CHK6oG4oE4DN(b))
#define CHK46oG4oE4UP(b) (CHK4oG4oE4UP(b) || CHK6oG4oE4UP(b))
#define CHK46oG4oE4(b)   (CHK4oG4oE4(b) || CHK6oG4oE4(b))

#define CHK2oG4oE4UP(b)  (T2oG4oE4UP(b))
#define CHK2oG4oE4DN(b)  (T2oG4oE4DN(b))
#define CHK2oG4oE4(b)    (CHK2oG4oE4UP(b) || CHK2oG4oE4DN(b))


#define CHK246oG4oE4UP(b) (CHK4oG4oE4UP(b) || CHK6oG4oE4UP(b) || CHK2oG4oE4UP(b))
#define CHK246oG4oE4DN(b) (CHK4oG4oE4DN(b) || CHK6oG4oE4DN(b) || CHK2oG4oE4DN(b))
#define CHK246oG4oE4(b)   (CHK4oG4oE4(b) || CHK6oG4oE4(b) || CHK2oG4oE4(b))

#define BLOG_RX_GRE_KEY_ENABLED(blog_p)   (RX_GRE(blog_p) && \
        (blog_p->grerx.gre_flags.u16 & BLOG_GRE_FLAGS_KEY_ENABLE))


#define RX_PPTP(b)       ((b)->rx.info.bmap.PPTP)
#define TX_PPTP(b)       ((b)->tx.info.bmap.PPTP)

#define RX_L2TP(b)       ((b)->rx.info.bmap.L2TP)
#define TX_L2TP(b)       ((b)->tx.info.bmap.L2TP)

#define RX_L2TPV2(b)  RX_L2TP(b)
#define TX_L2TPV2(b)  TX_L2TP(b)

#define CHK_RX_L2TPV2_UDP4(b)    (((b)->rx.info.hdrs & ((1 << DEL_IPv4) | (1 << PLD_IPv4))) && RX_L2TPV2(b))
#define CHK_TX_L2TPV2_UDP4(b)    (((b)->rx.info.hdrs & ((1 << DEL_IPv4) | (1 << PLD_IPv4))) && TX_L2TPV2(b))

#define RX_PPPOE(b)       ((b)->rx.info.bmap.PPPoE_2516)
#define TX_PPPOE(b)       ((b)->tx.info.bmap.PPPoE_2516)
#define PT_PPPOE(b)       (RX_PPPOE(b) && TX_PPPOE(b))

#define MAPT_UP(b)       ((RX_IPV4ONLY(b) || RX_GIP4in4(b)) && TX_IPV6ONLY(b))
#define MAPT_DN(b)       (RX_IPV6ONLY(b) && (TX_IPV4ONLY(b) || TX_GIP4in4(b)))
#define MAPT(b)          (MAPT_DN(b) || MAPT_UP(b))

#define RX_V4VXLAN(b)   ((b)->rx.info.bmap.DEL_IPv4 && RX_VXLAN(b))
#define TX_V4VXLAN(b)   ((b)->tx.info.bmap.DEL_IPv4 && TX_VXLAN(b))

#define RX_V6VXLAN(b)   ((b)->rx.info.bmap.DEL_IPv6 && RX_VXLAN(b))
#define TX_V6VXLAN(b)   ((b)->tx.info.bmap.DEL_IPv6 && TX_VXLAN(b))

/* Tunnels with IPv4 outer header */
#define RX_V4TUNNEL(b)    (CHKG246in4DN(b) || T6in4DN(b) || RX_V4VXLAN(b) || RX_PPTP(b) || \
        RX_L2TPV2_UDP4(b) || PT_ESPv4oUDP(b) || CHKE46in4DN(b) || CHKE46in6DN(b) || CHK246oG4oE4DN(b))

#define TX_V4TUNNEL(b)    (CHKG246in4UP(b) || T6in4UP(b) || TX_V4VXLAN(b) || TX_PPTP(b) || \
        TX_L2TPV2_UDP4(b) || PT_ESPv4oUDP(b) || CHKE46in4UP(b) || CHKE46in6UP(b) || CHK246oG4oE4UP(b))


/* Tunnels with IPv6 outer header */
#define RX_V6TUNNEL(b) (T4in6DN(b) || TG24in6DN(b) || TG6in6DN(b) || RX_V6VXLAN(b) || PT_ESPv6oUDP(b) || \
        CHKE46in4DN(b) || CHKE46in6DN(b))

#define TX_V6TUNNEL(b)  (T4in6UP(b) || TG24in6UP(b) || TG6in6UP(b) || TX_V6VXLAN(b) || PT_ESPv6oUDP(b) || \
        CHKE46in4UP(b) || CHKE46in6UP(b))


#define BLOG_V4_DEL_TUNNEL_FLOW(b)  ((b)->is_tunnel && (b)->rx.info.bmap.DEL_IPv4)
#define BLOG_V4_PLD_TUNNEL_FLOW(b)  ((b)->is_tunnel && PT_ESPv4oUDP(b))
#define BLOG_V4_TUNNEL_FLOW(b)      (BLOG_V4_DEL_TUNNEL_FLOW(b) || BLOG_V4_PLD_TUNNEL_FLOW(b))
#define BLOG_V4_NON_TUNNEL_FLOW(b)  (!(b)->is_tunnel && (b)->rx.info.bmap.PLD_IPv4)
#define BLOG_V4_FLOW(b)             (BLOG_V4_NON_TUNNEL_FLOW(b) || BLOG_V4_TUNNEL_FLOW(b))

#define BLOG_V6_DEL_TUNNEL_FLOW(b)  ((b)->is_tunnel && (b)->rx.info.bmap.DEL_IPv6)
#define BLOG_V6_PLD_TUNNEL_FLOW(b)  ((b)->is_tunnel && PT_ESPv6oUDP(b))
#define BLOG_V6_TUNNEL_FLOW(b)      (BLOG_V6_DEL_TUNNEL_FLOW(b) || BLOG_V6_PLD_TUNNEL_FLOW(b))
#define BLOG_V6_NON_TUNNEL_FLOW(b)  (!(b)->is_tunnel && (b)->rx.info.bmap.PLD_IPv6)
#define BLOG_V6_FLOW(b)             (BLOG_V6_NON_TUNNEL_FLOW(b) || BLOG_V6_TUNNEL_FLOW(b))

#define BLOG_L2_DEL_TUNNEL_FLOW(b)  ((b)->is_tunnel && (b)->rx.info.bmap.DEL_L2)
#define BLOG_L2_TUNNEL_FLOW(b)      BLOG_L2_DEL_TUNNEL_FLOW(b)
#define BLOG_L2_NON_TUNNEL_FLOW(b)  (!(b)->is_tunnel && (b)->rx.info.bmap.PLD_L2)
#define BLOG_L2_FLOW(b)             (BLOG_L2_NON_TUNNEL_FLOW(b) || BLOG_L2_TUNNEL_FLOW(b))

#define PKT_IPV6_GET_TOS_WORD(word)       \
   ((ntohl(word) & 0x0FF00000) >> 20)

#define PKT_IPV6_SET_TOS_WORD(word, tos)  \
   (word = htonl((ntohl(word) & 0xF00FFFFF) | ((tos << 20) & 0x0FF00000)))

   
   
typedef struct ip6_addr {
    union {
        uint8_t     p8[16];
        uint16_t    p16[8];
        uint32_t    p32[4];
    };
} ip6_addr_t;


/*
 *------------------------------------------------------------------------------
 * Buffer to log IPv6 Tuple.
 * Packed: 3 16byte cachelines
 *------------------------------------------------------------------------------
 */
struct blogTupleV6_t {
    union {
        uint32_t    word0;
    };

    union {
        uint32_t    word1;
        struct {
            uint16_t length; 
            uint8_t next_hdr; 
            uint8_t rx_hop_limit;
        };
    };

    ip6_addr_t      saddr;
    ip6_addr_t      daddr;

    union {
        ports_t     port;
        uint32_t    ports;
        uint32_t    esp_spi;
    };

    union {
        struct {
            uint16_t    unused2;    /* may be used for extending IPv6 ID */
            uint16_t    ipid;       /* 6in4 Upstream IPv4 identification */
        };
        uint32_t   word2;
    };

    union {
        struct {
            uint8_t     exthdrs:6;  /* Bit field of IPv6 extension headers */
            uint8_t     fragflag:1; /* 6in4 Upstream IPv4 fragmentation flag */
            uint8_t     tunnel:1;   /* Indication of IPv6 tunnel */
            uint8_t     tx_hop_limit;
            uint8_t     unused;
            uint8_t     rx_tos;  /* RX traffic class */
        };
        uint32_t   word3;
    };
 
    union {      
        struct {
            uint8_t nextHdr; uint8_t hdrLen; uint16_t data16;
            uint32_t data32;
        };
        uint64_t ip6_ExtHdr;
    }; 

    ip6_addr_t      addr_npt6;
};
typedef struct blogTupleV6_t BlogTupleV6_t;

#define BLOG_GRE_FLAGS_SEQ_ENABLE   0x1000
#define BLOG_GRE_FLAGS_KEY_ENABLE   0x2000

typedef union blogGreFlags {
    uint16_t    u16;
    struct {
            uint16_t ver    : 3;
            uint16_t flags  : 4;
            uint16_t ackIe  : 1;
            uint16_t recurIe: 3;
            uint16_t srcRtIe: 1;
            uint16_t seqIe  : 1;
            uint16_t keyIe  : 1;
            uint16_t rtgIe  : 1;
            uint16_t csumIe : 1;
    };
} BlogGreFlags_t;

struct blogGre_t {
    BlogGreFlags_t  gre_flags;
    union {
        uint16_t    u16;
        struct {
                uint16_t vtag_num   :  4;
                uint16_t reserved   :  6;
                uint16_t fragflag   :  1;
                uint16_t hlen       :  5;
        };
    };
    uint16_t    ipid;
    uint16_t    l2_hlen;
    uint8_t     l2hdr[ BLOG_HDRSZ_MAX ];    /* Data of all L2 headers */
	
    union { //pptp
        struct {
            uint16_t    keyLen;     
            uint16_t    keyId;      
        }; 
        uint32_t    key;
    };
    uint32_t            seqNum; 
    uint32_t            ackNum;
    uint16_t            pppInfo;
    uint16_t            pppProto;	
};
typedef struct blogGre_t BlogGre_t;


typedef enum {
        BLOG_DECL(BLOG_UPDATE_DPI_QUEUE)     /* DPI Queue assignment has changed */
        BLOG_DECL(BLOG_UPDATE_BITMAP)        /* Multicast client bitmap has changed */
        BLOG_DECL(BLOG_UPDATE_FWD_AND_TRAP)  /* fwd_and_trap bit has changed */
        BLOG_DECL(BLOG_UPDATE_BITMAP_FWD_AND_TRAP)  /* Mcast client bitmap and 
                                                fwd_and_trap bit have changed */
        BLOG_DECL(BLOG_UPDATE_LAG_HASH_PORT) /* LAG hash egress port has changed */
        BLOG_DECL(BLOG_UPDATE_SCOREINFO)     /* update scoreinfo in hw flow */
        BLOG_DECL(BLOG_UPDATE_MAX)
} BlogUpdate_t;

/*
 *------------------------------------------------------------------------------
 * Buffer to log Layer 2 and IP Tuple headers.
 * Packed: 4 16byte cachelines
 *------------------------------------------------------------------------------
 */
typedef enum group_type {
    group_type_mcast,
    group_type_unknown_ucast,
    group_type_max
} blog_group_type_t;

struct blogHeader_t {
    uint32_t        saddr;          /* IP header saddr */
    uint32_t        daddr;          /* IP header daddr */
    BlogTuple_t         tuple;                     /* L3+L4 IP Tuple log */
    BlogInfo_t          info;
    
    /* not support struct in bdmf */
    uint8_t             vlan_8021ad;     /* 8021AD stacked */
    uint8_t             unknown_ucast;     /* device type */
    uint8_t             multicast;     /* multicast flag */
    uint8_t             fkbInSkb;     /* fkb from skb */
    uint8_t             count;     /* # of L2 encapsulations */
    
    uint8_t             length;                    /* L2 header total length */
    uint8_t             encap[ BLOG_ENCAP_MAX ];   /* All L2 header types */
    uint8_t             l2hdr[ BLOG_HDRSZ_MAX ];   /* Data of all L2 headers */

    struct {
        uint8_t             unused;
        uint8_t             len_offset;
        union {
            uint16_t        frame_len;
            int16_t         len_delta;
        };
    } llc_snap;
};

typedef struct blogHeader_t BlogHeader_t;           /* L2 and L3+4 tuple */

union blogWfd_t {
    uint32_t    u32;
    struct {
        uint32_t            reserved0            : 3;/* unused */
        uint32_t            llcsnap_flag         : 1;
        uint32_t            priority             : 4;/* Tx Priority */
        uint32_t            wfd_prio             : 1;/* 0=high, 1=low */
        uint32_t            wfd_idx              : 2;/* WFD idx */
        uint32_t            is_chain             : 1;/* is_chain=1 */
        uint32_t            chain_idx            :16;/* Tx chain index */
        uint32_t            is_wmf_enabled       : 1;/* unused for unicast, 0 for flow per SSID, 1 for flow per client */
        uint32_t            is_wfd               : 1;/* is_wfd=1 */
        uint32_t            is_tx_hw_acc_en      : 1;/* =1 if WLAN Transmit is capable of HW Acceleartion */
        uint32_t            is_rx_hw_acc_en      : 1;/* =1 if WLAN Receive is capable of HW Acceleration */
    } nic_ucast;

    struct {
        uint32_t            is_l4s               : 1;/* L4S enabled flow */
        uint32_t            priority             : 3;/* Tx Priority */
        uint32_t            ssid                 : 4;/* SSID for WLAN, keep it the same location as mcast */
        uint32_t            wfd_prio             : 1;/* 0=high, 1=low */
        uint32_t            wfd_idx              : 2;/* WFD idx */
        uint32_t            is_chain             : 1;/* is_chain=0 */
        uint32_t            reserved1            : 2;/* unused */
        uint32_t            flowring_idx         :14;/* Tx flowring index; 14 bits: max 16383 >> MAX_DHD_TX_FLOWS */
        uint32_t            is_wmf_enabled       : 1;/* unused for unicast, =1 for flow per client */
        uint32_t            is_wfd               : 1;/* is_wfd=1 */
        uint32_t            is_tx_hw_acc_en      : 1;/* =1 if WLAN Transmit is capable of HW Acceleartion */
        uint32_t            is_rx_hw_acc_en      : 1;/* =1 if WLAN Receive is capable of HW Acceleration */
    } dhd_ucast;

    struct {
        uint32_t            reserved0            : 4;/* unused */
        uint32_t            ssid                 : 4;/* SSID, keep it the same location as dhd_ucast */
        uint32_t            wfd_prio             : 1;/* 0=high, 1=low */
        uint32_t            wfd_idx              : 2;/* WFD idx */
        uint32_t            is_chain             : 1;/* is_chain=0 */
        uint32_t            sta_id               :16;/* uniq wifi sta identifier, NIC max 2048*/
        uint32_t            is_wmf_enabled       : 1;/* unused for unicast, 0 for flow per SSID, 1 for flow per client */
        uint32_t            is_wfd               : 1;/* is_wfd=1 */
        uint32_t            is_tx_hw_acc_en      : 1;/* =1 if WLAN Transmit is capable of HW Acceleartion */
        uint32_t            is_rx_hw_acc_en      : 1;/* =1 if WLAN Receive is capable of HW Acceleration */
    } mcast;
};
typedef union blogWfd_t BlogWfd_t;

struct blogRnr_t {
    uint32_t            flow_prio            : 2;/* flow priority (normal,high, exclusive) - used for packet buffer reservation */
    uint32_t            ssid                 : 4;/* SSID */
    uint32_t            priority             : 3;/* Tx Priority */
    uint32_t            llcsnap_flag         : 1;/* llcsnap_flag */
    uint32_t            radio_idx            : 2;/* Radio index */
    uint32_t            reserved             : 1;/* unused */
    uint32_t            is_l4s               : 1;/* L4S enabled flow in DHD Runner offload */
    uint32_t            flowring_idx         :14;/* Tx flowring index; 14 bits: max 16383 >> MAX_DHD_TX_FLOWS */
    uint32_t            is_wmf_enabled       : 1;/* =1 if wmf enabled */
    uint32_t            is_wfd               : 1;/* rnr (is_wfd=0) */
    uint32_t            is_tx_hw_acc_en      : 1;/* =1 if WLAN Transmit is capable of HW Acceleartion */
    uint32_t            is_rx_hw_acc_en      : 1;/* =1 if WLAN Receive is capable of HW Acceleration */
};

typedef struct blogRnr_t BlogRnr_t;

/* GDX device blog info */
struct blog_gdx {
    union {
        uint32_t u32;
        struct {
            BE_DECL(
               uint32_t            unused       : 12;
               uint32_t            gdx_idx      :  2;/* GDX device index */
               uint32_t            is_gdx_tx    :  1;/* GDX device */
               uint32_t            gdx_prio     :  1;/* 0=high, 1=low */
               uint32_t            gdx_ifid     : 16;/* interface id */
               )
            LE_DECL(
               uint32_t            gdx_ifid     : 16;/* interface id */
               uint32_t            gdx_prio     :  1;/* 0=high, 1=low */
               uint32_t            is_gdx_tx    :  1;/* GDX device */
               uint32_t            gdx_idx      :  2;/* GDX device index */
               uint32_t            unused       : 12;
               )
        };
    };
};

typedef struct blog_gdx blog_gdx_t;

/* Coarse hash key: L1, L3, L4 hash */
union blogHash_t {
    uint32_t        match;
    struct {
        union {
            struct {
                uint8_t  tcp_pure_ack : 1;
                uint8_t  unused       : 7;
            };
            uint8_t ext_match;
        };
        uint8_t     protocol;           /* IP protocol */
        uint16_t    reserved;
    };
};

typedef union blogHash_t BlogHash_t;


typedef void *pNBuff_t;
#define PNBUFF_NULL                 ((pNBuff_t)NULL)
#define ____cacheline_aligned
typedef union {
    uint32_t word;
    struct
    {
        BE_DECL(
                uint32_t incarn  :  3; /* Allocation instance identification */
                uint32_t self    : 29; /* Index into static allocation table */
               )
        LE_DECL(
                uint32_t self    : 29; /* Index into static allocation table */
                uint32_t incarn  :  3; /* Allocation instance identification */
               )
    };
} BlogKeyFc_t;

typedef union {
    uint32_t word;
    struct
    {
        BE_DECL(
                uint32_t resvd  : 16;
                uint32_t intf   :  8;
                uint32_t client :  8;
               )
        LE_DECL(
                uint32_t client :  8;
                uint32_t intf   :  8;
                uint32_t resvd  : 16;
               )
    };
} BlogKeyMc_t;

typedef union blogL2tpFlags {
    uint16_t    u16;
    struct
    {
        BE_DECL(
                uint16_t type       : 1;
                uint16_t lenBit     : 3;
                uint16_t seqBit     : 2;
                uint16_t offsetBit  : 1;
                uint16_t priority   : 1;
                uint16_t reserved   : 4;
                uint16_t version    : 4;
               )
        LE_DECL(
                uint16_t version    : 4;
                uint16_t reserved   : 4;
                uint16_t priority   : 1;
                int16_t offsetBit   : 1;
                uint16_t seqBit     : 2;
                uint16_t lenBit     : 3;
                uint16_t type       : 1;
               )
    };
} BlogL2tpFlags_t;
struct blogL2tp_t
{
    BlogL2tpFlags_t  l2tp_flags;
    uint16_t    length;
    uint16_t    tunnelId;
    uint16_t    sessionId;
    uint16_t    seqNum;
    uint16_t    expSeqNum;
    uint16_t    offsetSize;
    uint16_t    offsetPad;
    union
    {
        uint16_t    u16;
        struct
        {
            BE_DECL(
                    uint16_t reserved   : 10;
                    uint16_t fragflag   :  1;
                    uint16_t hlen       :  5;
                   )
            LE_DECL(
                    uint16_t hlen       :  5;
                    uint16_t fragflag   :  1;
                    uint16_t reserved   : 10;
                   )
        };
    };
    uint16_t    ipid;
    uint16_t    unused;
    uint16_t    udpLen;
    uint16_t    udpCheck;
    uint16_t    pppInfo;
    uint16_t    pppProto;

};
typedef struct blogL2tp_t BlogL2tp_t;


#define BLOG_PPP_ADDR_CTL       0xFF03
#define BLOG_L2TP_PPP_LEN       4   /* used when PPP address and control is 0xFF03 */
#define BLOG_L2TP_PPP_LEN2      2   /* used when PPP address and control is NOT 0xFF03 */
#define BLOG_L2TP_PORT          1701

/*
 *------------------------------------------------------------------------------
 * TCP ACK flow prioritization.
 * Any of the parameters given below can be changed based on the requirements. 
 * The len parameter is IPv4/6 total/payload length and does not include any 
 * L2 fields (like MAC DA, SA, EthType, VLAN, etc.)
 *------------------------------------------------------------------------------
 */
#define BLOG_TCPACK_IPV4_LEN   64   /* IPv4 total len value for pure TCP ACK  */
#define BLOG_TCPACK_IPV6_LEN   32   /* IPv6 len value for pure TCP ACK        */
#define BLOG_TCPACK_MAX_COUNT   4   /* max # of back-to-back TCP ACKs received
                                       after which the ACK flow is prioritized */
#define BLOG_TCPACK_XTM_PRIO    1   /* TCP ACK packets will be sent to priority 1
                                       queue. If the queue does not exist,
                                       packets will be sent to the default queue,
                                       which is the first queue configured for
                                       the interface. */

#define MAX_NUM_VLAN_TAG        2

#define BLOG_BITS_PER_WORD		32
#if (BLOG_BITS_PER_WORD != 32)
#error "BLOG_BITS_PER_WORD should be 32"
#endif

#define BLOG_MCAST_CLIENT_BITMAP_MAX_WORDS 8
#define BLOG_MCAST_CLIENT_BITMAP_SIZE (BLOG_MCAST_CLIENT_BITMAP_MAX_WORDS * BLOG_BITS_PER_WORD)
#define BLOG_GROUP_MASTER_CLIENT_ID 0

/* Blog VXLAN constants - must be defined before BlogVxlan_t structure */
#define BLOG_VXLAN_HDR_LEN      8
#define BLOG_UDP_HDR_LEN        8
#define BLOG_VXLAN_TUNNEL_MAX_LEN (BLOG_HDRSZ_MAX + BLOG_IPV6_HDR_LEN + BLOG_UDP_HDR_LEN + BLOG_VXLAN_HDR_LEN)

struct blogVxlan_t
{
    uint32_t vni;
    union
    {
        uint16_t u16;
        struct
        {
            BE_DECL(
                    uint16_t reserved   :  6;
                    uint16_t ipv6       :  1;
                    uint16_t ipv4       :  1;
                    uint16_t length     :  8;
                   )
            LE_DECL(
                    uint16_t length     :  8;
                    uint16_t ipv4       :  1;
                    uint16_t ipv6       :  1;
                    uint16_t reserved   :  6;
                   )
        };
    };
    uint8_t     l2len;
    uint8_t     outer_tos;
    uint8_t     tunnel_data[BLOG_VXLAN_TUNNEL_MAX_LEN];
};
typedef struct blogVxlan_t BlogVxlan_t;

#define BLOG_ESP_SPI_LEN         4
#define BLOG_ESP_SEQNUM_LEN      4

struct blogEsp_t {
    uint32_t    u32;    
    union {
        uint16_t    u16;
        struct {
            BE_DECL(
                uint16_t icvsize    :  7;
                uint16_t pmtudiscen :  1;
                uint16_t ipv6       :  1;
                uint16_t ipv4       :  1;
                uint16_t fragflag   :  1;
                uint16_t ivsize     :  5;
            )
            LE_DECL(
                uint16_t ivsize     :  5;
                uint16_t fragflag   :  1;
                uint16_t ipv4       :  1;
                uint16_t ipv6       :  1;
                uint16_t pmtudiscen :  1;
                uint16_t icvsize    :  7;
            )
        };
    };
    uint16_t    ipid;
    void        *dst_p;
    void        *secPath_p;
};
typedef struct blogEsp_t BlogEsp_t;

typedef struct {
    uint8_t inner_esp : 1;
    uint8_t is_offload : 1;
    uint8_t is_esn : 1;
    uint8_t gcm_esn : 1;
    uint8_t unused : 4;
} spu_bits_t;

typedef struct {
    uint8_t is_tcp:1;
    uint8_t is_hw:1;
    uint8_t is_dir_upload:1;
    uint8_t stream_idx:2;
    uint8_t unused:3;
} spdtst_bits_t;

typedef union blog_score_key {
    uint16_t key;
    struct {
        BE_DECL(
                uint16_t rsvd:1;
                uint16_t to_wan:1;
                uint16_t dir:1;
                uint16_t incarn:3;
                uint16_t idx:10;
        )
        LE_DECL(
                uint16_t idx:10;
                uint16_t incarn:3;
                uint16_t dir:1;
                uint16_t to_wan:1;
                uint16_t rsvd:1;
        )
    };
} blog_score_key_t;


typedef struct {
    blog_score_key_t score_key;          /* score trace key */
    uint16_t         score_dcp_bitmask;  /* score data collection profile bitmask*/
} blog_score_info_t;


typedef union {
    uint8_t u8;
    struct {
        uint8_t unused0: 7;
        uint8_t is_inner_hdr_l3: 1;  /* inner hdr is 1: L3, 0: L2 */
    };
} blog_tunnel_flags_t;

typedef struct blog_tunnel_outer_ctxt {
    uint32_t flowid;
    uint32_t key_mask;
    uint8_t key_offset;
    uint8_t inner_pkt_offset;
    blog_tunnel_flags_t flags;
    uint8_t ipid_cntr_id;
} blog_tunnel_outer_ctxt_t;

typedef struct blog_tunnel_inner_key {
    uint32_t flowid;
    uint32_t key;
    uint32_t key_mask;
    uint8_t inner_pkt_offset;
    blog_tunnel_flags_t flags;
} blog_tunnel_inner_key_t;

#define BLOG_TUNNEL_FLOWID              0
#define BLOG_TUNNEL_KEY_DEFAULT         0
#define BLOG_TUNNEL_KEY_OFFSET_DEFAULT  0

#define BLOG_VXLAN_TUNNEL_KEY_MASK      0xFFFFFF00
#define BLOG_GRE_TUNNEL_KEY_MASK        0xFFFFFFFF

typedef struct blog_tunnel_tuple {
    blog_tunnel_outer_ctxt_t outer;
    blog_tunnel_inner_key_t inner;
    uint32_t   hash;
    BlogHash_t match;
    union {
        struct {
            uint16_t source;     /* L4 source port */
            uint16_t dest;       /* L4 dest port */
        } port;
        uint32_t ports; /* Used by ESPoUDP inner flows to save tunnel L4 ports */
    };
} blog_tunnel_t;

/* FPE flow info structure constants */
#define RDPA_BLOG_FPE_LABEL_MAX         8       /* Maximum number of labels for FPE */

/*
 *------------------------------------------------------------------------------
 * Flow Processing Engine (FPE) information structure
 * This structure holds flow-specific data for FPE command list generation
 * and packet modification testing in the simulation/UT environment.
 *------------------------------------------------------------------------------
 */
typedef struct
{
    uint16_t    label_entries;          /* Number of valid label entries */
    uint16_t    labels[RDPA_BLOG_FPE_LABEL_MAX];  /* Flow label indices */
    
} rdpa_blog_flow_info_t;

#define BLOG_RX_DEV_P(b) b->rx_dev_p
#define BLOG_TX_DEV_P(b) b->tx_dev_p

/*
 *  *------------------------------------------------------------------------------
 *  Buffer log structure.
 *  ------------------------------------------------------------------------------
 */

struct blog_t {
    BlogHash_t          key;            /* Coarse hash search key */
    uint32_t            hash;           /* hash */
    union {
        uint32_t        wl;
        struct {
            uint32_t            reserved             : 30;
            uint32_t            is_tx_hw_acc_en      : 1;/* =1 if WLAN Transmit is capable of HW Acceleartion */
            uint32_t            is_rx_hw_acc_en      : 1;/* =1 if WLAN Receive is capable of HW Acceleration */
        } wl_hw_support;
        BlogWfd_t       wfd;
        BlogRnr_t       rnr;
    };
    
    union {
        uint8_t             spdtst;
        spdtst_bits_t       spdtst_bits;
    };

    BlogEthAddr_t       src_mac;
    BlogEthAddr_t       dst_mac;

    uint8_t             vtag_num;
    uint8_t             outer_vtag_num;
    uint8_t             vtag_tx_num;
    uint8_t             ucast_vtag_num;
    uint16_t            eth_type;

    union {
        uint32_t        flags;
        struct {
            uint32_t    fwd_and_trap:1;
            uint32_t    group_fwd_exception: 1;
            uint32_t    is_routed:   1;
            uint32_t    _rsvd_fc_hybrid_removed: 1;
            uint32_t    l2_mode:     1;
            uint32_t    is_ssm:      1;
            uint32_t    pkt_drop:    1; /* Driver indicates this packet will be dropped */
            uint32_t    unused2:     1;

            uint32_t    l2_pppoe:    1; /* L2 packet is PPPoE */
            uint32_t    l2_ipv6:     1; /* L2 packet is IPv6  */
            uint32_t    l2_ipv4:     1; /* L2 packet is IPv4  */
            uint32_t    is_mapt_us:  1; /* MAP-T Upstream flow */   
            uint32_t    is_df:       1; /* IPv4 DF flag set */
            uint32_t    ptm_us_bond: 1; /* PTM US Bonding Mode */
            uint32_t    lag_port:    2; /* LAG port when trunking is done by internal switch/runner */

            uint32_t    tos_mode_us: 1; /* ToS mode for US: fixed, inherit */
            uint32_t    tos_mode_ds: 1; /* ToS mode for DS: fixed, inherit */
            uint32_t    has_pppoe:   1;
            uint32_t    ack_done:    1; /* TCP ACK prio decision made */
            uint32_t    ack_cnt:     4; /* back to back TCP ACKs for prio */

            uint32_t    nf_dir_pld:  1;
            uint32_t    nf_dir_del:  1;
            uint32_t    nf_ct_skip_ref_dec:  1; /* when set don't decrement ct refcnt */
            uint32_t    pop_pppoa:   1;
            uint32_t    insert_eth:  1;
            uint32_t    iq_prio:     1;
            uint32_t    mc_sync:     1;
            uint32_t    rtp_seq_chk: 1; /* RTP sequence check enable       */
        };
    };
    union {
        uint32_t        flags2;
        struct {
        BE_DECL(
            uint32_t    unused:          15;
            uint32_t    fpe_enabled:     1;
 
            uint32_t    pkt_accel_mode:  1;
            uint32_t    inner_l2_mode:   1; /* L2 mode */
            uint32_t    inner_l2_ipv4:   1; /* L2 packet is IPv4  */
            uint32_t    inner_l2_ipv6:   1; /* L2 packet is IPv6  */
            uint32_t    inner_l2_pppoe:  1; /* L2 packet is PPPoE */
            uint32_t    brcm_tag:        1;
            uint32_t    esp_over_udp_pt: 1;
            uint32_t    is_inner_flow:   1;

            uint32_t    is_tunnel:       1;
            uint32_t    esp_mode:         1;
            uint32_t    is_tr471_flow:    1;
            uint32_t    fpi_mode:         2;
            uint32_t    hw_cso:           1;
            uint32_t    mcast_dev_added:  1;
            uint32_t    force_l2_hdr_copy:     1;
        )
        LE_DECL(
            uint32_t    force_l2_hdr_copy:     1;
            uint32_t    mcast_dev_added:  1;
            uint32_t    hw_cso:           1;
            uint32_t    fpi_mode:         2;
            uint32_t    is_tr471_flow:    1;
            uint32_t    esp_mode:         1;
            uint32_t    is_tunnel:       1;

            uint32_t    is_inner_flow:   1;
            uint32_t    esp_over_udp_pt: 1;
            uint32_t    brcm_tag:        1;
            uint32_t    inner_l2_pppoe:  1; /* L2 packet is PPPoE */
            uint32_t    inner_l2_ipv6:   1; /* L2 packet is IPv6  */
            uint32_t    inner_l2_ipv4:   1; /* L2 packet is IPv4  */
            uint32_t    inner_l2_mode:   1; /* L2 mode */
            uint32_t    pkt_accel_mode:  1;

            uint32_t    fpe_enabled:     1;
            uint32_t    unused:          15;
        )
        };
    };

    unsigned long       mark;           /* NF mark value on tx */
    unsigned long       bcmmark;           /* NF mark value on tx */
    uint32_t            priority;       /* Tx  priority */
    blogRule_t          * blogRule_p;   /* List of Blog Rules */
    union
    {
        struct
        {
            uint32_t dosAttack : 16;
            uint32_t dscp2pbit :  1;
            uint32_t dscp2q    :  1;
            uint32_t outVtagCk :  1;
            uint32_t spGre     :  1;
            uint32_t ipFragOk  :  1;
            uint32_t ignoreIpDf:  1;
            uint32_t insertIpid:  1;
            uint32_t reserved  :  9;
        };
        uint32_t feature;       /* Feature set for per-packet modification */
    };

    int8_t tunl_l2tx_adj;   /* L2 TX adjustment when dealing with tunnel */

    /* vtag[] stored in network order to improve fcache performance */
    uint32_t            vtag[MAX_NUM_VLAN_TAG];
    uint32_t            outer_vtag[MAX_NUM_VLAN_TAG];
    uint32_t            ucast_vtag;

    BlogTupleV6_t       tupleV6;        /* L3+L4 IP Tuple log */
    BlogTupleV6_t       del_tupleV6;    /* Del GRE L3+L4 IP Tuple log */

    BlogHeader_t        tx;             /* Transmit path headers */
    BlogHeader_t        rx;             /* Receive path headers */

    void                *rx_dev_p;      /* RX physical network device */
    void                *tx_dev_p;      /* TX physical network device */

    union {
        uint8_t         spu_bits;
        spu_bits_t      spu;
    };

    BlogTuple_t         *grerx_tuple_p;
    BlogTuple_t         *gretx_tuple_p;

    BlogTuple_t         rx_tuple[1];    /* RX L3+L4 IP Tuple log */
    BlogTuple_t         tx_tuple[1];    /* TX L3+L4 IP Tuple log */

    union
    {
        struct
        {
            BlogGre_t grerx;
            BlogGre_t gretx;
        };

        struct
        {
            BlogL2tp_t l2tptx;
        };

        BlogVxlan_t     vxlan;
    };

    struct {
        BlogEsp_t esprx;
        BlogEsp_t esptx;
    };

    BlogTuple_t         delrx_tuple;    /* Del proto RX L3+L4 IP Tuple log */
    BlogTuple_t         deltx_tuple;    /* Del proto TX L3+L4 IP Tuple log */

    uint16_t            rx_max_pktlen;
    uint8_t             dpi_queue;
    uint8_t             hw_pathstat_idx;    /* HWACC Pathstat index */
    uint16_t            tx_max_pktlen;       /* max packet size */
    blog_gdx_t          gdx;
    uint8_t             client_id;
    uint16_t            group_bitmap_idx; /* index into mcast bitmap pool */
    blog_group_type_t   group_type;

    uint32_t        spdt_so_mark;
    blog_score_info_t score_info;

    blog_tunnel_t   tunnel;

    /* UT test input flow info */
    rdpa_blog_flow_info_t  flow_info;

    /* UT test generated FPE commands */
    void            *fpe_p;
};

typedef struct blog_t Blog_t;
// typedef struct blog_t Blog;


#if defined(CONFIG_BCM_PON_XRDP)
#define BLOG_MCAST_BITMAP_POOL_SIZE     1024   /* PON # of mcast groups */
#else
#define BLOG_MCAST_BITMAP_POOL_SIZE     128    /* DSL # of mcast groups */
#endif

#define BLOG_MCAST_MASTER_CLIENT_ID  0

/*
 *------------------------------------------------------------------------------
 * blog_mcast_client_bitmap_t:
 * There is one such structure allocated for each multicast flow.
 *------------------------------------------------------------------------------
 */
typedef struct {
    uint32_t bitmap[BLOG_MCAST_CLIENT_BITMAP_MAX_WORDS];
} blog_mcast_client_bitmap_t;

/*
 *------------------------------------------------------------------------------
 * Blog-specific macros and constants required by fcache_fpe.c
 * Check kernel/bcmkernel/include/linux/blog.h and blog_net.h
 *------------------------------------------------------------------------------
 */

/* BLOG_OFFSETOF - offset calculation for Blog structure members */
#define BLOG_OFFSETOF(stype, member)     ((size_t) &((struct stype *)0)->member)

/* Blog IP constants */
#define BLOG_IP_FLAG_DF         0x4000      /* Do Not Fragment */
#define BLOG_IPPROTO_IPV6       41          /* IPv6-in-IPv4 tunnelling */

/* Blog PPP constants */
#define BLOG_PPP_IPV4           0x0021      /* IPv4 in PPP */

/* Blog TOS direction constants */
#define BLOG_DIR_RX_TOS         0
#define BLOG_DIR_TX_TOS         1

/* Blog GRE header length macros */
#define FC_GRE4_TXHDR_LEN(b)    (BLOG_IPV4_HDR_LEN + (b)->gretx.hlen)
#define FC_GRE6_TXHDR_LEN(b)    (BLOG_IPV6_HDR_LEN + (b)->gretx.hlen)

/* Blog L2TP helper macros */
#define FC_L2TP_PPP_LEN(l2tp_p)  (((l2tp_p)->pppInfo == BLOG_PPP_ADDR_CTL) ? BLOG_L2TP_PPP_LEN : BLOG_L2TP_PPP_LEN2)

/* Blog ESP header length macros */
#define BLOG_ESP4_RXHDR_LEN(b)  \
    (BLOG_IPV4_HDR_LEN + BLOG_ESP_SPI_LEN + BLOG_ESP_SEQNUM_LEN + (b)->esprx.ivsize)

#define BLOG_ESP4_TXHDR_LEN(b)  \
    (BLOG_IPV4_HDR_LEN + BLOG_ESP_SPI_LEN + BLOG_ESP_SEQNUM_LEN + (b)->esptx.ivsize)

#define FC_ESP4_RXHDR_LEN           BLOG_ESP4_RXHDR_LEN
#define FC_ESP4_TXHDR_LEN(b)        BLOG_ESP4_TXHDR_LEN(b)

/* Blog VXLAN port constant */
#define BLOG_VXLAN_PORT         4789

#endif /* defined(__BLOG_H_INCLUDED__) */

