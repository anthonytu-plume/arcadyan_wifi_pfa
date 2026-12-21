/*
* <:copyright-BRCM:2017:proprietary:standard
*
*    Copyright (c) 2017 Broadcom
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
 :>
*/

#ifdef RDP_SIM /* Don't include this file if not RDP_SIM */

#include <bdmf_dev.h>
#include <rdpa_api.h>
#include "rdpa_int.h"
#include "rdpa_port_int.h"
#include <rdd.h>
#include "rdpa_rdd_inline.h"
#include "pktrunner_rdpa_sim.h"
#include "rdpa_blog.h"
#include "bcm_pkt_lengths.h"
#if defined(RDP_UFC) || defined(BCM63158)
#include "fcache_fpe.h"
#endif

#ifdef __KERNEL__
  #error "This file is not intended to be compiled into Kernel space.  It is for UT simulation only\n"
#endif

/* For UT builds: Access to pktrunner prepend function */
extern int fhwPktRunner_get_prepend(Blog_t *blog_p, BCM_HwAccelPrepend_t *prepend_p);

/* ############################################################### */
/* Code called from pktrunner to retrieve info                     */
/* ############################################################### */


typedef struct {
    uint32_t bitmap_pool_p[20];        /* ptr to array of managed bitmaps */
    uint32_t status_bitmap_p[20];      /* alloc/free status of each bitmap */
    uint16_t num_bitmaps;           /* max number of bitmaps in the pool */
    uint16_t num_bitmaps_words;     /* max number of bitmaps-words in the pool */
    uint16_t bitmap_size;           /* size of each bitmap  */
    uint16_t bitmap_size_words;     /* size of each bitmap in words */
    uint16_t last_bitmap_idx;       /* last bitmap index that was allocated */
    uint16_t avail_bitmap_cnt;      /* Currently available bitmap count */
} bitmap_pool_info_t;

bitmap_pool_info_t pools[2];

/*
 *------------------------------------------------------------------------------
 * Function     : bcm_bitmap_pool_copy_bitmap
 * Description  : copies the bitmap to provided storage
 * Input        : p = Pointer to pool
 *              : bitmap_idx = index to the bitmap
 *              : dst_p = pointer to destination memory
 *              : dst_size_words = size of dst memory in words
 * Return       : Returns 0 if success
 *              : Returns -1 if failure.
 *------------------------------------------------------------------------------
 */
int blog_copy_group_client_bitmap(blog_group_type_t group_type, uint16_t bitmap_idx, uint32_t *dst_p, uint32_t dst_size_words)
{
    bitmap_pool_info_t *pool_p = (bitmap_pool_info_t *)&pools[group_type];
    if ( pool_p->num_bitmaps > bitmap_idx )
    {
        /* Destination always need to be equal/bigger than source */
        if ( pool_p->bitmap_size_words <= dst_size_words )
        {
            uint32_t *src_p = &pool_p->bitmap_pool_p[bitmap_idx * pool_p->bitmap_size_words];
            int array_idx = 0;
            /* TODO - check if memcpy would be better */
            for (; array_idx < dst_size_words; array_idx++)
            {
                if ( array_idx < pool_p->bitmap_size_words )
                {
                    dst_p[array_idx] = src_p[array_idx];
                }
                else
                {
                    dst_p[array_idx] = 0;
                }
            }
            return 0;
        }

    }
    BDMF_TRACE_ERR("Failure to copy the bitmap for index<%d> src-size <%d> dst-size <%d> ",
                      bitmap_idx, pool_p->bitmap_size_words, dst_size_words);
    return -1;
}

uint16_t blog_getTxMtu(Blog_t *blog_p)
{
    bdmf_number mtu;
    int rc;

    if (!blog_p->tx_dev_p)
        return 0;

    rc = rdpa_port_max_pkt_size_get(blog_p->tx_dev_p, &mtu);
    if (rc || !mtu)
        mtu = BCM_MAX_PKT_LEN_MTU_BASED; /* If not set, use default. */

    /* net_device MTU excludes L2 and CRC */
    if (mtu < BCM_MAX_MTU_EXTRA_SIZE)
        return 0;

    return (uint16_t)mtu - BCM_MAX_MTU_EXTRA_SIZE;
}

int rdpa_blog_is_wan_port(Blog_t *blog_p, int is_rx)
{
    bdmf_object_handle port_obj;
    port_drv_priv_t *port = NULL;

    port_obj = is_rx ? blog_p->rx_dev_p : blog_p->tx_dev_p;
    if (!port_obj)
        return 0;
    port = (port_drv_priv_t *)bdmf_obj_data(port_obj);
    return port->is_wan;
}

const uint8_t rfc2684HdrLength[RFC2684_MAX] =
{
     0, /* header was already stripped. :                               */
    10, /* LLC_SNAP_ETHERNET            : AA AA 03 00 80 C2 00 07 00 00 */
     8, /* LLC_SNAP_ROUTE_IP            : AA AA 03 00 00 00 08 00       */
     4, /* LLC_ENCAPS_PPP               : FE FE 03 CF                   */
     2, /* VC_MUX_ETHERNET              : 00 00                         */
     0, /* VC_MUX_IPOA                  :                               */
     0, /* VC_MUX_PPPOA                 :                               */
     0, /* PTM                          :                               */
};


/* ############################################################### */
/* PktRunner and Blog Support Code For Adding a Flow               */
/* ############################################################### */

int fhwPktRunnerActivate(Blog_t *blog_p, uint32_t *flow_index_p, uint32_t key_in);


/* Blog data type support types, functions and data */

/* If addr is ipv6 then copy address to dst.
   otherwise set dst to zeros. */
static void v6_address_from_bdmf(uint8_t *dst, bdmf_ip_t *addr)
{
    if (addr->family == bdmf_ip_family_ipv6)
        memcpy(dst, &(addr->addr.ipv6.data[0]), 16);
    else
        memset(dst, 0, 16);
}


/* If addr is ipv4 then copy address to dst.
   otherwise set dst to zeros. */
static void v4_address_from_bdmf(uint32_t *dst, bdmf_ip_t *addr)
{
    if (addr->family == bdmf_ip_family_ipv4)
        *dst = htonl(addr->addr.ipv4);
    else
        *dst = 0;
}


/* If addr is ipv6 then copy address to dst.
   otherwise set dst to zeros. */
static void v6_bdmf_from_address(bdmf_ip_t *addr, uint8_t *src)
{
    addr->family = bdmf_ip_family_ipv6;
    memcpy(&(addr->addr.ipv6.data[0]), src, 16);
}


/* If addr is ipv4 then copy address to dst.
   otherwise set dst to zeros. */
static void v4_bdmf_from_address(bdmf_ip_t *addr, uint32_t *src)
{
    addr->family = bdmf_ip_family_ipv4;
    addr->addr.ipv4 = *src;
}


/* ############################################################### */
/* BDMF Blog Object Private Data & Structures                      */
/* ############################################################### */

static struct bdmf_object *blog_object;

typedef struct blog_list_s blog_list_t;
typedef struct blog_rule_list_s blog_rule_list_t;

/* blog object private data */
typedef struct {
    blog_list_t *blog_list_head;
    blog_rule_list_t *blog_rule_list_head;
} blog_drv_priv_t;


/* ############################################################### */
/* Sparse List Support for Blog List                               */
/* ############################################################### */

struct blog_list_s {
    Blog_t *blog_p;
    blog_list_t *next;
    uint32_t index;
    int flow_idx;
};

static blog_list_t **find_ptr_to_blog_entry_by_index(blog_drv_priv_t *context, uint32_t index)
{
    blog_list_t **p = &(context->blog_list_head);
    while (*p)
    {
        if ((*p)->index == index)
            return p;

        p = &((*p)->next);
    }
    return NULL;
}


/* ############################################################### */
/* Sparse List Support for Blog Rules                              */
/* ############################################################### */


struct blog_rule_list_s {
    blogRule_t       *blog_rule_p;
    blog_rule_list_t *next;
    uint32_t          index;
};

static blog_rule_list_t **find_ptr_to_blog_rule_entry_by_index(blog_drv_priv_t *context, uint32_t index)
{
    blog_rule_list_t **p = &(context->blog_rule_list_head);
    while (*p)
    {
        if ((*p)->index == index)
            return p;

        p = &((*p)->next);
    }
    return NULL;
}

static blog_rule_list_t **find_ptr_to_blog_rule_entry_by_rule_p(blog_drv_priv_t *context, blogRule_t * blog_rule_p)
{
    blog_rule_list_t **p = &(context->blog_rule_list_head);
    while (*p)
    {
        if ((*p)->blog_rule_p == blog_rule_p)
            return p;

        p = &((*p)->next);
    }
    return NULL;
}


static inline void blog_clr(Blog_t *blog_p)
{
    memset((void *)blog_p, 0, sizeof(Blog_t));
    /* clear phyHdr, count, bmap, and channel */
    blog_p->vtag[0] = 0xFFFFFFFF;
    blog_p->vtag[1] = 0xFFFFFFFF;
    /* blog_p->wl = 0;   wl not currently defined for RDPA blog_t. */ /* Clear the WL-METADATA */
    blog_p->dpi_queue = ~0;
    blog_p->spdtst = 0;
}

/* ############################################################### */
/* Blog Attribute                                                  */
/* ############################################################### */

static int blog_attr_entry_write(struct bdmf_object *mo,
                                 struct bdmf_attr *ad,
                                 bdmf_index index,
                                 const void *val,
                                 uint32_t size)
{
    blog_drv_priv_t *context = (blog_drv_priv_t *)bdmf_obj_data(blog_object);
    rdpa_blog_entry_t *blog_val = (rdpa_blog_entry_t *)val;
    Blog_t *blog_p;
    blog_list_t *blog_list_p;
    uint32_t flow_idx;
    int rval = BDMF_ERR_OK;

    /* if the index already exists then don't continue */
    if (find_ptr_to_blog_entry_by_index(context, index))
    {
        return BDMF_ERR_ALREADY;
    }

    /* allocate necessary structures */
    blog_p = (Blog_t *)calloc(1, sizeof(Blog_t));
    if (!blog_p)
        return BDMF_ERR_NORES;

    blog_list_p = (blog_list_t *)calloc(1, sizeof(blog_list_t));
    if (!blog_list_p)
    {
        free(blog_p);
        return BDMF_ERR_NORES;
    }

    blog_clr(blog_p);

    /* Copy all of the blog data: */
    blog_p->wfd.u32          = blog_val->wfd_rnr;
    blog_p->key.match        = blog_val->key;
    memcpy(&blog_p->src_mac, &blog_val->src_mac, sizeof(bdmf_mac_t));
    memcpy(&blog_p->dst_mac, &blog_val->dst_mac, sizeof(bdmf_mac_t));
    blog_p->vtag_num         = blog_val->vtag_num;
    blog_p->vtag[0]          = swap4bytes(blog_val->vtag0);
    blog_p->vtag[1]          = swap4bytes(blog_val->vtag1);
    blog_p->outer_vtag_num   = blog_val->outer_vtag_num;
    blog_p->vtag_tx_num      = blog_val->vtag_tx_num;
    blog_p->ucast_vtag_num   = blog_val->ucast_vtag_num;
    blog_p->is_routed        = blog_val->is_routed;
    blog_p->client_id        = blog_val->client_id;
    blog_p->group_bitmap_idx = blog_val->group_bitmap_idx;
    blog_p->eth_type         = swap2bytes(blog_val->eth_type);
    blog_p->lag_port         = blog_val->lag_port;
    blog_p->ack_cnt          = blog_val->ack_cnt;
    blog_p->mark             = blog_val->mark;
    blog_p->bcmmark          = blog_val->bcmmark;
    blog_p->is_df            = 1;
    blog_p->rx_max_pktlen    = blog_val->rx_max_pktlen ? blog_val->rx_max_pktlen : 1514;
    /* for service queue testing 0 is disabled */
    if(blog_val->dpi_queue)
        blog_p->dpi_queue        = blog_val->dpi_queue;
    else
        blog_p->dpi_queue        = 32;   /* disable service queue */
    blog_p->priority         = blog_val->priority;
    blog_p->fwd_and_trap     = blog_val->fwd_and_trap;
    blog_p->is_routed     = blog_val->is_routed;

    if (blog_val->rx.unknown_ucast)
        blog_p->group_type = group_type_unknown_ucast;

    if (blog_val->rx.info.L2TP || blog_val->tx.info.L2TP)
    {
        int is_tx = blog_val->tx.info.L2TP;
        blog_p->l2tptx.l2tp_flags.u16 = blog_val->l2tptx.l2tp_flags;
        blog_p->l2tptx.length     = blog_val->l2tptx.length;
        blog_p->l2tptx.tunnelId   = blog_val->l2tptx.tunnelId;
        blog_p->l2tptx.sessionId  = blog_val->l2tptx.sessionId;
        blog_p->l2tptx.seqNum     = blog_val->l2tptx.seqNum;
        blog_p->l2tptx.expSeqNum  = blog_val->l2tptx.expSeqNum;
        blog_p->l2tptx.offsetSize = blog_val->l2tptx.offsetSize;
        blog_p->l2tptx.offsetPad  = blog_val->l2tptx.offsetPad;
        blog_p->l2tptx.hlen       = blog_val->l2tptx.hlen;
        blog_p->l2tptx.fragflag   = blog_val->l2tptx.fragflag;
        blog_p->l2tptx.ipid       = blog_val->l2tptx.ipid;
        blog_p->l2tptx.udpLen     = blog_val->l2tptx.udpLen;
        blog_p->l2tptx.udpCheck   = blog_val->l2tptx.udpCheck;
        blog_p->l2tptx.pppInfo    = blog_val->l2tptx.pppInfo;
        blog_p->l2tptx.pppProto   = blog_val->l2tptx.pppProto;

        if (is_tx)
        {
            v4_address_from_bdmf(&(blog_p->deltx_tuple.saddr), &(blog_val->deltx_tuple.header.src_ip));
            v4_address_from_bdmf(&(blog_p->deltx_tuple.daddr), &(blog_val->deltx_tuple.header.dst_ip));
            blog_p->deltx_tuple.port.source  = htons(blog_val->deltx_tuple.header.src_port);
            blog_p->deltx_tuple.port.dest    = htons(blog_val->deltx_tuple.header.dst_port);
            blog_p->deltx_tuple.ttl          = blog_val->deltx_tuple.header.ttl;
            blog_p->deltx_tuple.tos          = blog_val->deltx_tuple.tos;
            blog_p->deltx_tuple.check        = htons(blog_val->deltx_tuple.check);
        }
        else
        {
            v4_address_from_bdmf(&(blog_p->delrx_tuple.saddr), &(blog_val->delrx_tuple.header.src_ip));
            v4_address_from_bdmf(&(blog_p->delrx_tuple.daddr), &(blog_val->delrx_tuple.header.dst_ip));
            blog_p->delrx_tuple.port.source  = htons(blog_val->delrx_tuple.header.src_port);
            blog_p->delrx_tuple.port.dest    = htons(blog_val->delrx_tuple.header.dst_port);
            blog_p->delrx_tuple.ttl          = blog_val->delrx_tuple.header.ttl;
            blog_p->delrx_tuple.tos          = blog_val->delrx_tuple.tos;
            blog_p->delrx_tuple.check        = htons(blog_val->delrx_tuple.check);
        }
    }
    blog_p->tunl_l2tx_adj = blog_val->tunl_l2tx_adj;
    if (blog_val->tx.info.VXLAN || blog_val->rx.info.VXLAN)
    {
        blog_p->vxlan.vni        = blog_val->vxlan.vni;
        blog_p->vxlan.ipv6       = blog_val->vxlan.ipv6;
        blog_p->vxlan.ipv4       = blog_val->vxlan.ipv4;
        blog_p->vxlan.length     = blog_val->vxlan.length;
        blog_p->vxlan.l2len      = blog_val->vxlan.l2len;
        blog_p->vxlan.outer_tos  = blog_val->vxlan.outer_tos;

        if (blog_val->rx.info.VXLAN)
        {
            v4_address_from_bdmf(&(blog_p->delrx_tuple.saddr), &(blog_val->delrx_tuple.header.src_ip));
            v4_address_from_bdmf(&(blog_p->delrx_tuple.daddr), &(blog_val->delrx_tuple.header.dst_ip));
            blog_p->delrx_tuple.port.source  = htons(blog_val->delrx_tuple.header.src_port);
            blog_p->delrx_tuple.port.dest    = htons(blog_val->delrx_tuple.header.dst_port);
            blog_p->delrx_tuple.ttl          = blog_val->delrx_tuple.header.ttl;
            blog_p->delrx_tuple.tos          = blog_val->delrx_tuple.tos;
            blog_p->delrx_tuple.check        = htons(blog_val->delrx_tuple.check);
        }
        else
            memcpy(&(blog_p->vxlan.tunnel_data[0]), &(blog_val->vxlan.tunnel_data[0]), (BLOG_VXLAN_TUNNEL_MAX_LEN * sizeof(uint8_t)));
    }
#if (CHIP_VER >= RDP_GEN_60)
    else if (blog_val->tx.info.GRE)
    {
        blog_p->gretx.gre_flags.u16  = blog_val->gretx.gre_flags;
        blog_p->gretx.ipid       = blog_val->gretx.ipid;
        blog_p->gretx.hlen       = blog_val->gretx.hlen;
        blog_p->gretx.l2_hlen    = blog_val->gretx.l2_hlen;
        blog_p->gretx.key        = blog_val->gretx.key;
        blog_p->gretx.seqNum     = blog_val->gretx.seqNum;
        blog_p->gretx.ackNum     = blog_val->gretx.ackNum;
        blog_p->gretx.pppInfo    = blog_val->gretx.pppInfo;
        blog_p->gretx.pppProto   = blog_val->gretx.pppProto;
        memcpy(&(blog_p->gretx.l2hdr[0]), &(blog_val->gretx.l2hdr[0]), (BLOG_HDRSZ_MAX * sizeof(uint8_t)));

        v4_address_from_bdmf(&(blog_p->deltx_tuple.saddr), &(blog_val->deltx_tuple.header.src_ip));
        v4_address_from_bdmf(&(blog_p->deltx_tuple.daddr), &(blog_val->deltx_tuple.header.dst_ip));
        blog_p->deltx_tuple.port.source  = htons(blog_val->deltx_tuple.header.src_port);
        blog_p->deltx_tuple.port.dest    = htons(blog_val->deltx_tuple.header.dst_port);
        blog_p->deltx_tuple.ttl          = blog_val->deltx_tuple.header.ttl;
        blog_p->deltx_tuple.tos          = blog_val->deltx_tuple.tos;
        blog_p->deltx_tuple.check        = htons(blog_val->deltx_tuple.check);
        
        /* Set gretx_tuple_p to point to deltx_tuple for GRE tunnels */
        blog_p->gretx_tuple_p = &blog_p->deltx_tuple;
    }
    else if (blog_val->rx.info.GRE)
    {
        blog_p->grerx.gre_flags.u16  = blog_val->grerx.gre_flags;
        blog_p->grerx.hlen       = blog_val->grerx.hlen;
        blog_p->grerx.l2_hlen    = blog_val->grerx.l2_hlen;
        blog_p->grerx.key        = blog_val->grerx.key;
        blog_p->grerx.seqNum     = blog_val->grerx.seqNum;
        blog_p->grerx.ackNum     = blog_val->grerx.ackNum;
        blog_p->grerx.pppInfo    = blog_val->grerx.pppInfo;
        blog_p->grerx.pppProto   = blog_val->grerx.pppProto;
        memcpy(&(blog_p->grerx.l2hdr[0]), &(blog_val->grerx.l2hdr[0]), (BLOG_HDRSZ_MAX * sizeof(uint8_t)));

        v4_address_from_bdmf(&(blog_p->delrx_tuple.saddr), &(blog_val->delrx_tuple.header.src_ip));
        v4_address_from_bdmf(&(blog_p->delrx_tuple.daddr), &(blog_val->delrx_tuple.header.dst_ip));
        blog_p->delrx_tuple.port.source  = htons(blog_val->delrx_tuple.header.src_port);
        blog_p->delrx_tuple.port.dest    = htons(blog_val->delrx_tuple.header.dst_port);
        blog_p->delrx_tuple.ttl          = blog_val->delrx_tuple.header.ttl;
        blog_p->delrx_tuple.tos          = blog_val->delrx_tuple.tos;
        blog_p->delrx_tuple.check        = htons(blog_val->delrx_tuple.check);
    }
#else
    else
    {
        blog_p->grerx.hlen       = blog_val->grerx_hlen;
        blog_p->gretx.hlen       = blog_val->gretx_hlen;
        blog_p->grerx.l2_hlen    = blog_val->grerx_l2_hlen;
        blog_p->gretx.l2_hlen    = blog_val->gretx_l2_hlen;

        blog_p->gretx.gre_flags.u16  = blog_val->gretx.gre_flags;
        blog_p->gretx.ipid       = blog_val->gretx.ipid;

        blog_p->gretx.hlen       = blog_val->gretx.hlen;
        blog_p->gretx.l2_hlen    = blog_val->gretx.l2_hlen;
        blog_p->gretx.key        = blog_val->gretx.key;
        memcpy(&(blog_p->gretx.l2hdr[0]), &(blog_val->gretx.l2hdr[0]), (BLOG_HDRSZ_MAX * sizeof(uint8_t)));

        v4_address_from_bdmf(&(blog_p->deltx_tuple.saddr), &(blog_val->deltx_tuple.header.src_ip));
        v4_address_from_bdmf(&(blog_p->deltx_tuple.daddr), &(blog_val->deltx_tuple.header.dst_ip));
        blog_p->deltx_tuple.port.source  = htons(blog_val->deltx_tuple.header.src_port);
        blog_p->deltx_tuple.port.dest    = htons(blog_val->deltx_tuple.header.dst_port);
        blog_p->deltx_tuple.ttl          = blog_val->deltx_tuple.header.ttl;
        blog_p->deltx_tuple.tos          = blog_val->deltx_tuple.tos;
        blog_p->deltx_tuple.check        = htons(blog_val->deltx_tuple.check);
    }
#endif

    if (blog_val->blog_rule_count)
    {
        blog_rule_list_t **blog_rule_list_pp;
        blog_rule_list_pp = find_ptr_to_blog_rule_entry_by_index(context, blog_val->blog_rule_index);

        if (blog_rule_list_pp)
        {
            blog_p->blogRule_p  = (*blog_rule_list_pp)->blog_rule_p;
        }
        else
        {
            rval = BDMF_ERR_STATE;
        }
    }
    else
    {
        blog_p->blogRule_p  = 0;
    }

    blog_p->l2_pppoe        = (blog_val->l2_pppoe != 0);
    blog_p->pkt_drop        = (blog_val->pkt_drop != 0);
    blog_p->l2_ipv6         = (blog_val->l2_ipv6 != 0);
    blog_p->l2_ipv4         = (blog_val->l2_ipv4 != 0);
    blog_p->l2_mode         = (blog_val->l2_mode != 0);
    blog_p->ptm_us_bond     = (blog_val->ptm_us_bond != 0);
    blog_p->tos_mode_us     = (blog_val->tos_mode_us != 0);
    blog_p->tos_mode_ds     = (blog_val->tos_mode_ds != 0);
    blog_p->has_pppoe       = (blog_val->has_pppoe != 0);
    blog_p->ack_done        = (blog_val->ack_done != 0);
    blog_p->nf_dir_pld      = (blog_val->nf_dir_pld != 0);
    blog_p->nf_dir_del      = (blog_val->nf_dir_del != 0);
    blog_p->pop_pppoa       = (blog_val->pop_pppoa != 0);
    blog_p->insert_eth      = (blog_val->insert_eth != 0);
    blog_p->iq_prio         = (blog_val->iq_prio != 0);
    blog_p->mc_sync         = (blog_val->mc_sync != 0);
    blog_p->rtp_seq_chk     = (blog_val->rtp_seq_chk != 0);

    v6_address_from_bdmf(&(blog_p->tupleV6.saddr.p8[0]), &(blog_val->tupleV6.header.src_ip));
    v6_address_from_bdmf(&(blog_p->tupleV6.daddr.p8[0]), &(blog_val->tupleV6.header.dst_ip));

    if ((blog_val->rx.info.NPT6) || (blog_val->tx.info.NPT6))
    {
        v6_address_from_bdmf(&(blog_p->tupleV6.addr_npt6.p8[0]), &(blog_val->tupleV6.addr_npt6));
    }
    blog_p->tupleV6.port.source   = htons(blog_val->tupleV6.header.src_port);
    blog_p->tupleV6.port.dest     = htons(blog_val->tupleV6.header.dst_port);
    blog_p->tupleV6.next_hdr      = blog_val->tupleV6.prot;
    blog_p->tupleV6.rx_hop_limit  = blog_val->tupleV6.header.ttl;
    blog_p->tupleV6.rx_tos        = blog_val->tupleV6.rx_tos;
    if (blog_p->key.protocol == IPPROTO_ESP)
        blog_p->tupleV6.esp_spi  = blog_val->tupleV6.esp_spi;

    blog_p->tupleV6.word0         = htonl(blog_val->tupleV6.word0);
    blog_p->tupleV6.length        = blog_val->tupleV6.length;
    blog_p->tupleV6.exthdrs       = blog_val->tupleV6.exthdrs;
    blog_p->tupleV6.fragflag      = (blog_val->tupleV6.fragflag != 0);
    blog_p->tupleV6.tunnel        = (blog_val->tupleV6.tunnel != 0);
    blog_p->tupleV6.tx_hop_limit  = blog_val->tupleV6.tx_hop_limit;
    blog_p->tupleV6.ipid          = blog_val->tupleV6.ipid;

    v6_address_from_bdmf(&(blog_p->del_tupleV6.saddr.p8[0]), &(blog_val->delrx_tupleV6.header.src_ip));
    v6_address_from_bdmf(&(blog_p->del_tupleV6.daddr.p8[0]), &(blog_val->delrx_tupleV6.header.dst_ip));

    blog_p->del_tupleV6.port.source   = htons(blog_val->delrx_tupleV6.header.src_port);
    blog_p->del_tupleV6.port.dest     = htons(blog_val->delrx_tupleV6.header.dst_port);
    blog_p->del_tupleV6.next_hdr      = blog_val->delrx_tupleV6.prot;
    blog_p->del_tupleV6.rx_hop_limit  = blog_val->delrx_tupleV6.header.ttl;
    blog_p->del_tupleV6.rx_tos        = blog_val->delrx_tupleV6.rx_tos;
    if (blog_p->key.protocol == IPPROTO_ESP)
        blog_p->tupleV6.esp_spi  =          blog_val->delrx_tupleV6.esp_spi;

    blog_p->del_tupleV6.word0         = htonl(blog_val->delrx_tupleV6.word0);
    blog_p->del_tupleV6.length        = blog_val->delrx_tupleV6.length;
    blog_p->del_tupleV6.exthdrs       = blog_val->delrx_tupleV6.exthdrs;
    blog_p->del_tupleV6.fragflag      = (blog_val->delrx_tupleV6.fragflag != 0);
    blog_p->del_tupleV6.tunnel        = (blog_val->delrx_tupleV6.tunnel != 0);
    blog_p->del_tupleV6.tx_hop_limit  = blog_val->delrx_tupleV6.tx_hop_limit;
    blog_p->del_tupleV6.ipid          = blog_val->delrx_tupleV6.ipid;


    v4_address_from_bdmf(&(blog_p->rx.tuple.saddr), &(blog_val->rx.tuple.header.src_ip));
    v4_address_from_bdmf(&(blog_p->rx.tuple.daddr), &(blog_val->rx.tuple.header.dst_ip));
    blog_p->rx.tuple.port.source  = htons(blog_val->rx.tuple.header.src_port);
    blog_p->rx.tuple.port.dest    = htons(blog_val->rx.tuple.header.dst_port);
    blog_p->rx.tuple.ttl          = blog_val->rx.tuple.header.ttl;
    blog_p->rx.tuple.tos          = blog_val->rx.tuple.tos;
    blog_p->rx.tuple.check        = htons(blog_val->rx.tuple.check);
    blog_p->rx.info.channel       = blog_val->rx.info.channel;
    blog_p->rx.info.phyHdrLen     = blog_val->rx.info.phy_hdr_len;
    blog_p->rx.info.phyHdrType    = blog_val->rx.info.phy_hdr_type;
    blog_p->rx.info.bmap.GRE_ETH       = (blog_val->rx.info.GRE_ETH != 0);
    blog_p->rx.info.bmap.BCM_XPHY      = (blog_val->rx.info.BCM_XPHY != 0);
    blog_p->rx.info.bmap.BCM_SWC       = (blog_val->rx.info.BCM_SWC != 0);
    blog_p->rx.info.bmap.ETH_802x      = (blog_val->rx.info.ETH_802x != 0);
    blog_p->rx.info.bmap.VLAN_8021Q    = (blog_val->rx.info.VLAN_8021Q != 0);
    blog_p->rx.info.bmap.PPPoE_2516    = (blog_val->rx.info.PPPoE_2516 != 0);
    blog_p->rx.info.bmap.PPP_1661      = (blog_val->rx.info.PPP_1661 != 0);
    blog_p->rx.info.bmap.PLD_IPv4      = (blog_val->rx.info.PLD_IPv4 != 0);
    if (blog_p->rx.info.bmap.PLD_IPv4)
    {
        blog_p->rx.info.hdrs |= (1 << PLD_IPv4);
    }
    blog_p->rx.info.bmap.PLD_IPv6      = (blog_val->rx.info.PLD_IPv6 != 0);
    if (blog_p->rx.info.bmap.PLD_IPv6)
    {
        blog_p->rx.info.hdrs |= (1 << PLD_IPv6);
    }

    blog_p->rx.info.bmap.PPTP          = (blog_val->rx.info.PPTP != 0);
    blog_p->rx.info.bmap.L2TP          = (blog_val->rx.info.L2TP != 0);
    blog_p->rx.info.bmap.GRE           = (blog_val->rx.info.GRE != 0);
    blog_p->rx.info.bmap.ESP           = (blog_val->rx.info.ESP != 0);
    blog_p->rx.info.bmap.DEL_IPv4      = (blog_val->rx.info.DEL_IPv4 != 0);
    blog_p->rx.info.bmap.DEL_IPv6      = (blog_val->rx.info.DEL_IPv6 != 0);
    blog_p->rx.info.bmap.PLD_L2        = (blog_val->rx.info.PLD_L2 != 0);
    if (blog_p->rx.info.bmap.PLD_L2)
    {
        blog_p->rx.info.hdrs |= (1 << PLD_L2);
    }

    blog_p->rx.info.bmap.VXLAN         = (blog_val->rx.info.VXLAN != 0);
    blog_p->rx.info.bmap.LLC_SNAP      = (blog_val->rx.info.LLC_SNAP != 0);
    blog_p->rx.info.bmap.NPT6          = (blog_val->rx.info.NPT6 != 0);
    blog_p->rx.multicast          = (blog_val->rx.multicast != 0);
    blog_p->rx.unknown_ucast      = (blog_val->rx.unknown_ucast != 0);
    blog_p->rx.fkbInSkb           = (blog_val->rx.fkbInSkb != 0);
    blog_p->rx.count              = blog_val->rx.count;
    blog_p->rx.length             = blog_val->rx.length;
    memcpy(&(blog_p->rx.encap[0]), &(blog_val->rx.encap[0]), (BLOG_ENCAP_MAX * sizeof(uint8_t)));
    memcpy(&(blog_p->rx.l2hdr[0]), &(blog_val->rx.l2hdr[0]), (BLOG_HDRSZ_MAX * sizeof(uint8_t)));

    v4_address_from_bdmf(&(blog_p->tx.tuple.saddr), &(blog_val->tx.tuple.header.src_ip));
    v4_address_from_bdmf(&(blog_p->tx.tuple.daddr), &(blog_val->tx.tuple.header.dst_ip));
    blog_p->tx.tuple.port.source  = htons(blog_val->tx.tuple.header.src_port);
    blog_p->tx.tuple.port.dest    = htons(blog_val->tx.tuple.header.dst_port);
    blog_p->tx.tuple.ttl          = blog_val->tx.tuple.header.ttl;
    blog_p->tx.tuple.tos          = blog_val->tx.tuple.tos;
    blog_p->tx.tuple.check        = htons(blog_val->tx.tuple.check);
    blog_p->tx.info.channel       = blog_val->tx.info.channel;
    blog_p->tx.info.phyHdrLen     = blog_val->tx.info.phy_hdr_len;
    blog_p->tx.info.phyHdrType    = blog_val->tx.info.phy_hdr_type;
    blog_p->tx.info.bmap.GRE_ETH       = (blog_val->tx.info.GRE_ETH != 0);
    blog_p->tx.info.bmap.BCM_XPHY      = (blog_val->tx.info.BCM_XPHY != 0);
    blog_p->tx.info.bmap.BCM_SWC       = (blog_val->tx.info.BCM_SWC != 0);
    blog_p->tx.info.bmap.ETH_802x      = (blog_val->tx.info.ETH_802x != 0);
    blog_p->tx.info.bmap.VLAN_8021Q    = (blog_val->tx.info.VLAN_8021Q != 0);
    blog_p->tx.info.bmap.PPPoE_2516    = (blog_val->tx.info.PPPoE_2516 != 0);
    blog_p->tx.info.bmap.PPP_1661      = (blog_val->tx.info.PPP_1661 != 0);
    blog_p->tx.info.bmap.PLD_IPv4      = (blog_val->tx.info.PLD_IPv4 != 0);
    if (blog_p->tx.info.bmap.PLD_IPv4)
    {
        blog_p->tx.info.hdrs |= (1 << PLD_IPv4);
    }

    blog_p->tx.info.bmap.PLD_IPv6      = (blog_val->tx.info.PLD_IPv6 != 0);
    if (blog_p->tx.info.bmap.PLD_IPv6)
    {
        blog_p->tx.info.hdrs |= (1 << PLD_IPv6);
    }

    blog_p->tx.info.bmap.PPTP          = (blog_val->tx.info.PPTP != 0);
    blog_p->tx.info.bmap.L2TP          = (blog_val->tx.info.L2TP != 0);
    blog_p->tx.info.bmap.GRE           = (blog_val->tx.info.GRE != 0);
    blog_p->tx.info.bmap.ESP           = (blog_val->tx.info.ESP != 0);
    blog_p->tx.info.bmap.DEL_IPv4      = (blog_val->tx.info.DEL_IPv4 != 0);
    blog_p->tx.info.bmap.DEL_IPv6      = (blog_val->tx.info.DEL_IPv6 != 0);
    blog_p->tx.info.bmap.PLD_L2        = (blog_val->tx.info.PLD_L2 != 0);
    if (blog_p->tx.info.bmap.PLD_L2)
    {
        blog_p->tx.info.hdrs |= (1 << PLD_L2);
    }

    blog_p->tx.info.bmap.VXLAN         = (blog_val->tx.info.VXLAN != 0);
    blog_p->tx.info.bmap.LLC_SNAP      = (blog_val->tx.info.LLC_SNAP != 0);
    blog_p->tx.info.bmap.NPT6          = (blog_val->tx.info.NPT6 != 0);
    blog_p->tx.multicast          = (blog_val->tx.multicast != 0);
    blog_p->tx.unknown_ucast      = (blog_val->tx.unknown_ucast != 0);
    blog_p->tx.fkbInSkb           = (blog_val->tx.fkbInSkb != 0);
    blog_p->tx.count              = blog_val->tx.count;
    blog_p->tx.length             = blog_val->tx.length;
    memcpy(&(blog_p->tx.encap[0]), &(blog_val->tx.encap[0]), (BLOG_ENCAP_MAX * sizeof(uint8_t)));
    memcpy(&(blog_p->tx.l2hdr[0]), &(blog_val->tx.l2hdr[0]), (BLOG_HDRSZ_MAX * sizeof(uint8_t)));

    blog_p->dosAttack = blog_val->feature_set.dosAttack;
    blog_p->dscp2pbit = blog_val->feature_set.dscp2pbit;
    blog_p->dscp2q    = blog_val->feature_set.dscp2q;
    blog_p->outVtagCk = blog_val->feature_set.outVtagCk;
    blog_p->spGre     = blog_val->feature_set.spGre;
    blog_p->ipFragOk  = blog_val->feature_set.ipFragOk;
    blog_p->ignoreIpDf = blog_val->feature_set.ignoreIpDf;
    blog_p->insertIpid = blog_val->feature_set.insertIpid;
    blog_p->reserved  = 0;

    blog_p->is_ssm = 0;
    if (ntohs(blog_p->eth_type) == 0x86DD) /* IPv6? */
    {
        if (!( ( blog_p->tupleV6.saddr.p32[0] == 0 ) &&
               ( blog_p->tupleV6.saddr.p32[1] == 0 ) &&
               ( blog_p->tupleV6.saddr.p32[2] == 0 ) &&
               ( blog_p->tupleV6.saddr.p32[3] == 0 ) ))
        {
            blog_p->is_ssm = 1;
        }
    }
    else
    {
        if (blog_p->rx.tuple.saddr != 0)
        {
            blog_p->is_ssm = 1;
        }
    }

    blog_p->rx_dev_p   = blog_val->rx_dev_p;
    blog_p->tx_dev_p   = blog_val->tx_dev_p;

    blog_p->is_tunnel = blog_val->is_tunnel;
    blog_p->is_inner_flow = blog_val->is_inner_flow;
    blog_p->tunnel.outer.inner_pkt_offset = blog_val->tunnel_outer_ctxt_inner_pkt_offset;
    blog_p->tunnel.outer.flowid = blog_val->tunnel_outer_ctxt_inner_flowid;
    blog_p->tunnel.outer.key_mask = htonl(blog_val->tunnel_outer_ctxt_inner_key_mask);
    blog_p->tunnel.outer.key_offset = blog_val->tunnel_outer_ctxt_inner_key_offset;
    blog_p->tunnel.outer.flags.is_inner_hdr_l3 = blog_val->tunnel_outer_ctxt_is_inner_hdr_l3;
    blog_p->tunnel.inner.key = htonl(blog_val->tunnel_inner_key);
    blog_p->tunnel.inner.key_mask = htonl(blog_val->tunnel_inner_key_mask);
    blog_p->tunnel.inner.flowid = blog_val->tunnel_inner_flowid;
    blog_p->tunnel.inner.inner_pkt_offset = blog_val->tunnel_inner_pkt_offset;
    blog_p->tunnel.inner.flags.is_inner_hdr_l3 = blog_val->tunnel_inner_is_hdr_l3;
    blog_p->tunnel.outer.ipid_cntr_id = blog_val->tunnel_ipid_cntr_id;

    BDMF_TRACE_INFO("To active flow: is_tunnel=%d, inner_offset=%u, "
                    "is_inner_l3=%u, flowid=%u, "
                    "key_mask(network order)=0x%08x, key_offset=%u\n",
                    blog_p->is_tunnel,
                    blog_p->tunnel.outer.inner_pkt_offset,
                    blog_p->tunnel.outer.flags.is_inner_hdr_l3,
                    blog_p->tunnel.outer.flowid,
                    blog_p->tunnel.outer.key_mask,
                    blog_p->tunnel.outer.key_offset);

    /* rdpa_blog -> pktrunner, keep network order to match with Linux blog convension */
    if (blog_p->is_inner_flow)
        BDMF_TRACE_INFO("Inner tunnel flow with key info: flowid=%u, "
                        "key(network order)=0x%08x, mask(network order)=0x%08x"
                        "is_hdr_l3=%u, inner_offset=%u\n",
                        blog_p->tunnel.inner.flowid, blog_p->tunnel.inner.key,
                        blog_p->tunnel.inner.key_mask,
                        blog_p->tunnel.inner.flags.is_inner_hdr_l3,
                        blog_p->tunnel.inner.inner_pkt_offset);

    /* Handle flow_info for FPE testing */
    memcpy((void *)&blog_p->flow_info, (void *)&blog_val->flow_info, sizeof(rdpa_blog_flow_info_t));
    blog_p->fpe_enabled = blog_val->fpe_enabled;

    /* Handle SCORE fields */
    blog_p->score_info.score_key.idx = blog_val->score_stream_id;
    blog_p->score_info.score_key.incarn    = blog_val->score_stream_incarn;
    blog_p->score_info.score_key.dir       = blog_val->score_stream_dir;
    blog_p->score_info.score_dcp_bitmask   = blog_val->score_dcp_bitmask;
        
    BDMF_TRACE_INFO("UT input flow_info: label_entries=%u\n",
                        blog_val->flow_info.label_entries);
    BDMF_TRACE_INFO("FPE flow_info: label_entries=%u\n",
                        blog_p->flow_info.label_entries);

    /* After blog populated, create FPE command list via flow label */
#if defined(RDP_UFC) || defined(BCM63158)
    if (!rval && blog_p->fpe_enabled)
    {
        rval = fc_create_fpe_cmdlist(blog_p, 
                                      (uint16_t *)&blog_p->flow_info.labels[0],
                                      blog_p->flow_info.label_entries,
                                      (fc_fpe_get_prepend_fn_t)fhwPktRunner_get_prepend);
        if (rval)
        {
            BDMF_TRACE_ERR("Failed to create FPE command list\n");
        }
        else
        {
            BDMF_TRACE_INFO("FPE command list created successfully\n");
        }
    }
#endif

    if (!rval)
    {
        /* Activate the flow in PktRunner */
        rval = fhwPktRunnerActivate(blog_p, &flow_idx, FHW_TUPLE_INVALID);

        if (rval)
        {
            free(blog_list_p);
            free(blog_p);
            return BDMF_ERR_STATE;
        }

        /* Entry was activated, let's add it to our tracking list: */
        blog_list_p->index      = index;
        blog_list_p->flow_idx   = flow_idx;
        blog_list_p->blog_p     = blog_p;
        blog_list_p->next       = context->blog_list_head;
        context->blog_list_head = blog_list_p;
    }

    return rval;
}

static int blog_attr_entry_delete(struct bdmf_object *mo,
                                  struct bdmf_attr *ad,
                                  bdmf_index index)
{
    return BDMF_ERR_OK;
}

static int blog_attr_entry_read(struct bdmf_object *mo,
                                struct bdmf_attr *ad,
                                bdmf_index index,
                                void *val,
                                uint32_t size)
{
    blog_drv_priv_t *context = (blog_drv_priv_t *)bdmf_obj_data(blog_object);
    rdpa_blog_entry_t *blog_val = (rdpa_blog_entry_t *)val;
    Blog_t *blog_p;
    uint32_t myIndex = (uint32_t) index;
    blog_list_t **blog_list_pp;

    /* if the index doesn't exist then don't continue */
    blog_list_pp = find_ptr_to_blog_entry_by_index(context, myIndex);

    if (!blog_list_pp)
    {
        return BDMF_ERR_NOENT;
    }

    /* allocate necessary structures */
    blog_p = (Blog_t *)(*blog_list_pp)->blog_p;
    if (!blog_p)
        return BDMF_ERR_NOENT;

    /* Copy all of the blog data: */
    blog_val->wfd_rnr                   = blog_p->wfd.u32;
    blog_val->key                       = blog_p->key.match;
    memcpy(&blog_val->src_mac, &blog_p->src_mac, sizeof(bdmf_mac_t));
    memcpy(&blog_val->dst_mac, &blog_p->dst_mac, sizeof(bdmf_mac_t));
    blog_val->vtag_num                  = blog_p->vtag_num;
    blog_val->vtag0                     = swap4bytes(blog_p->vtag[0]);
    blog_val->vtag1                     = swap4bytes(blog_p->vtag[1]);
    blog_val->outer_vtag_num            = blog_p->outer_vtag_num;
    blog_val->vtag_tx_num               = blog_p->vtag_tx_num;
    blog_val->ucast_vtag_num            = blog_p->ucast_vtag_num;
    blog_val->is_routed                 = blog_p->is_routed;
    blog_val->client_id                 = blog_p->client_id;
    blog_val->group_bitmap_idx          = blog_p->group_bitmap_idx;
    blog_val->eth_type                  = swap2bytes(blog_p->eth_type);
    blog_val->lag_port                  = blog_p->lag_port;
    blog_val->ack_cnt                   = blog_p->ack_cnt;
    blog_val->mark                      = blog_p->mark;
    blog_val->priority                  = blog_p->priority;
    blog_val->fwd_and_trap              = blog_p->fwd_and_trap;
    blog_val->is_routed                 = blog_p->is_routed;
    blog_val->grerx_hlen                = blog_p->grerx.hlen;
    blog_val->gretx_hlen                = blog_p->gretx.hlen;
    blog_val->grerx_l2_hlen             = blog_p->grerx.l2_hlen;
    blog_val->gretx_l2_hlen             = blog_p->gretx.l2_hlen;

    blog_val->is_tunnel                 = blog_p->is_tunnel;
    blog_val->tunnel_outer_ctxt_is_inner_hdr_l3 = blog_p->tunnel.outer.flags.is_inner_hdr_l3;
    blog_val->tunnel_outer_ctxt_inner_pkt_offset = blog_p->tunnel.outer.inner_pkt_offset;
    blog_val->tunnel_outer_ctxt_inner_flowid = blog_p->tunnel.outer.flowid;
    blog_val->tunnel_outer_ctxt_inner_key_mask = blog_p->tunnel.outer.key_mask;
    blog_val->tunnel_outer_ctxt_inner_key_offset = blog_p->tunnel.outer.key_offset;

    blog_val->is_inner_flow             = blog_p->is_inner_flow;
    blog_val->tunnel_inner_flowid       = blog_p->tunnel.inner.flowid;
    blog_val->tunnel_inner_key          = blog_p->tunnel.inner.key;
    blog_val->tunnel_inner_key_mask     = blog_p->tunnel.inner.key_mask;
    blog_val->tunnel_inner_pkt_offset   = blog_p->tunnel.inner.inner_pkt_offset;
    blog_val->tunnel_inner_is_hdr_l3    = blog_p->tunnel.inner.flags.is_inner_hdr_l3;

    blog_val->tunnel_ipid_cntr_id       = blog_p->tunnel.outer.ipid_cntr_id;
    blog_val->score_stream_id           = blog_p->score_info.score_key.idx;
    blog_val->score_stream_incarn       = blog_p->score_info.score_key.incarn;
    blog_val->score_stream_dir          = blog_p->score_info.score_key.dir;
    blog_val->score_dcp_bitmask         = blog_p->score_info.score_dcp_bitmask;

    blog_val->blog_rule_index = 0;
    blog_val->blog_rule_count = 0;
    if (blog_p->blogRule_p)
    {
        blog_rule_list_t **blog_rule_list_pp;
        blog_rule_list_pp = find_ptr_to_blog_rule_entry_by_rule_p(context, blog_p->blogRule_p);
        if (blog_rule_list_pp)
        {
            blog_val->blog_rule_index = (*blog_rule_list_pp)->index;
            blog_val->blog_rule_count = 1;
        }
    }

    blog_val->l2_pppoe                  = blog_p->l2_pppoe;
    blog_val->pkt_drop                  = blog_p->pkt_drop;
    blog_val->l2_ipv6                   = blog_p->l2_ipv6;
    blog_val->l2_ipv4                   = blog_p->l2_ipv4;
    blog_val->l2_mode                   = blog_p->l2_mode;
    blog_val->ptm_us_bond               = blog_p->ptm_us_bond;
    blog_val->tos_mode_us               = blog_p->tos_mode_us;
    blog_val->tos_mode_ds               = blog_p->tos_mode_ds;
    blog_val->has_pppoe                 = blog_p->has_pppoe;
    blog_val->ack_done                  = blog_p->ack_done;
    blog_val->nf_dir_pld                = blog_p->nf_dir_pld;
    blog_val->nf_dir_del                = blog_p->nf_dir_del;
    blog_val->pop_pppoa                 = blog_p->pop_pppoa;
    blog_val->insert_eth                = blog_p->insert_eth;
    blog_val->iq_prio                   = blog_p->iq_prio;
    blog_val->mc_sync                   = blog_p->mc_sync;
    blog_val->rtp_seq_chk               = blog_p->rtp_seq_chk;

    v6_bdmf_from_address(&(blog_val->tupleV6.header.src_ip), &(blog_p->tupleV6.saddr.p8[0]));
    v6_bdmf_from_address(&(blog_val->tupleV6.header.dst_ip), &(blog_p->tupleV6.daddr.p8[0]));

    if ((blog_p->rx.info.bmap.NPT6) || (blog_p->tx.info.bmap.NPT6))
    {
        v6_bdmf_from_address(&(blog_val->tupleV6.addr_npt6), &(blog_p->tupleV6.addr_npt6.p8[0]));
    }

    blog_val->tupleV6.header.src_port   = blog_p->tupleV6.port.source;
    blog_val->tupleV6.header.dst_port   = blog_p->tupleV6.port.dest;
    blog_val->tupleV6.prot              = blog_p->tupleV6.next_hdr;
    blog_val->tupleV6.header.ttl        = blog_p->tupleV6.rx_hop_limit;
    blog_val->tupleV6.esp_spi           = blog_p->tupleV6.esp_spi;
    blog_val->tupleV6.rx_tos            = blog_p->tupleV6.rx_tos;

    blog_val->tupleV6.word0             = blog_p->tupleV6.word0;
    blog_val->tupleV6.length            = blog_p->tupleV6.length;
    blog_val->tupleV6.exthdrs           = blog_p->tupleV6.exthdrs;
    blog_val->tupleV6.fragflag          = blog_p->tupleV6.fragflag;
    blog_val->tupleV6.tunnel            = blog_p->tupleV6.tunnel;
    blog_val->tupleV6.tx_hop_limit      = blog_p->tupleV6.tx_hop_limit;
    blog_val->tupleV6.ipid              = blog_p->tupleV6.ipid;


    v4_bdmf_from_address(&(blog_val->rx.tuple.header.src_ip), &(blog_p->rx.tuple.saddr));
    v4_bdmf_from_address(&(blog_val->rx.tuple.header.dst_ip), &(blog_p->rx.tuple.daddr));

    blog_val->rx.tuple.header.src_port = blog_p->rx.tuple.port.source;
    blog_val->rx.tuple.header.dst_port = blog_p->rx.tuple.port.dest;
    blog_val->rx.tuple.header.ttl      = blog_p->rx.tuple.ttl;
    blog_val->rx.tuple.tos             = blog_p->rx.tuple.tos;
    blog_val->rx.tuple.check           = blog_p->rx.tuple.check;
    blog_val->rx.info.channel          = blog_p->rx.info.channel;
    blog_val->rx.info.phy_hdr_len      = blog_p->rx.info.phyHdrLen;
    blog_val->rx.info.phy_hdr_type     = blog_p->rx.info.phyHdrType;

    blog_val->rx.info.GRE_ETH        = blog_p->rx.info.bmap.GRE_ETH;
    blog_val->rx.info.BCM_XPHY       = blog_p->rx.info.bmap.BCM_XPHY;
    blog_val->rx.info.BCM_SWC        = blog_p->rx.info.bmap.BCM_SWC;
    blog_val->rx.info.ETH_802x       = blog_p->rx.info.bmap.ETH_802x;
    blog_val->rx.info.VLAN_8021Q     = blog_p->rx.info.bmap.VLAN_8021Q;
    blog_val->rx.info.PPPoE_2516     = blog_p->rx.info.bmap.PPPoE_2516;
    blog_val->rx.info.PPP_1661       = blog_p->rx.info.bmap.PPP_1661;
    blog_val->rx.info.PLD_IPv4       = blog_p->rx.info.bmap.PLD_IPv4;
    blog_val->rx.info.PLD_IPv6       = blog_p->rx.info.bmap.PLD_IPv6;
    blog_val->rx.info.PPTP           = blog_p->rx.info.bmap.PPTP;
    blog_val->rx.info.L2TP           = blog_p->rx.info.bmap.L2TP;
    blog_val->rx.info.GRE            = blog_p->rx.info.bmap.GRE;
    blog_val->rx.info.ESP            = blog_p->rx.info.bmap.ESP;
    blog_val->rx.info.DEL_IPv4       = blog_p->rx.info.bmap.DEL_IPv4;
    blog_val->rx.info.DEL_IPv6       = blog_p->rx.info.bmap.DEL_IPv6;
    blog_val->rx.info.PLD_L2         = blog_p->rx.info.bmap.PLD_L2;
    blog_val->rx.info.LLC_SNAP       = blog_p->rx.info.bmap.LLC_SNAP;
    blog_val->rx.info.NPT6           = blog_p->rx.info.bmap.NPT6;
    blog_val->rx.multicast           = blog_p->rx.multicast;
    blog_val->rx.unknown_ucast       = blog_p->rx.unknown_ucast;
    blog_val->rx.fkbInSkb            = blog_p->rx.fkbInSkb;
    blog_val->rx.count                 = blog_p->rx.count;
    blog_val->rx.length                = blog_p->rx.length;
    memcpy(&(blog_val->rx.encap[0]), &(blog_p->rx.encap[0]), (BLOG_ENCAP_MAX * sizeof(uint8_t)));
    memcpy(&(blog_val->rx.l2hdr[0]), &(blog_p->rx.l2hdr[0]), (BLOG_HDRSZ_MAX * sizeof(uint8_t)));

    blog_val->feature_set.dosAttack  =  blog_p->dosAttack;
    blog_val->feature_set.dscp2pbit  =  blog_p->dscp2pbit;
    blog_val->feature_set.dscp2q     =  blog_p->dscp2q;
    blog_val->feature_set.outVtagCk  =  blog_p->outVtagCk;
    blog_val->feature_set.spGre      =  blog_p->spGre;
    blog_val->feature_set.ipFragOk   =  blog_p->ipFragOk;
    blog_val->feature_set.ignoreIpDf =  blog_p->ignoreIpDf;
    blog_val->feature_set.insertIpid =  blog_p->insertIpid;

    v4_bdmf_from_address(&(blog_val->tx.tuple.header.src_ip), &(blog_p->tx.tuple.saddr));
    v4_bdmf_from_address(&(blog_val->tx.tuple.header.dst_ip), &(blog_p->tx.tuple.daddr));
    blog_val->tx.tuple.header.src_port = blog_p->tx.tuple.port.source;
    blog_val->tx.tuple.header.dst_port = blog_p->tx.tuple.port.dest;
    blog_val->tx.tuple.header.ttl      = blog_p->tx.tuple.ttl;
    blog_val->tx.tuple.tos             = blog_p->tx.tuple.tos;
    blog_val->tx.tuple.check           = blog_p->tx.tuple.check;
    blog_val->tx.info.channel          = blog_p->tx.info.channel;
    blog_val->tx.info.phy_hdr_len      = blog_p->tx.info.phyHdrLen;
    blog_val->tx.info.phy_hdr_type     = blog_p->tx.info.phyHdrType;
    blog_val->tx.info.GRE_ETH          = blog_p->tx.info.bmap.GRE_ETH;
    blog_val->tx.info.BCM_XPHY         = blog_p->tx.info.bmap.BCM_XPHY;
    blog_val->tx.info.BCM_SWC          = blog_p->tx.info.bmap.BCM_SWC;
    blog_val->tx.info.ETH_802x         = blog_p->tx.info.bmap.ETH_802x;
    blog_val->tx.info.VLAN_8021Q       = blog_p->tx.info.bmap.VLAN_8021Q;
    blog_val->tx.info.PPPoE_2516       = blog_p->tx.info.bmap.PPPoE_2516;
    blog_val->tx.info.PPP_1661         = blog_p->tx.info.bmap.PPP_1661;
    blog_val->tx.info.PLD_IPv4         = blog_p->tx.info.bmap.PLD_IPv4;
    blog_val->tx.info.PLD_IPv6         = blog_p->tx.info.bmap.PLD_IPv6;
    blog_val->tx.info.PPTP             = blog_p->tx.info.bmap.PPTP;
    blog_val->tx.info.L2TP             = blog_p->tx.info.bmap.L2TP;
    blog_val->tx.info.GRE              = blog_p->tx.info.bmap.GRE;
    blog_val->tx.info.ESP              = blog_p->tx.info.bmap.ESP;
    blog_val->tx.info.DEL_IPv4         = blog_p->tx.info.bmap.DEL_IPv4;
    blog_val->tx.info.DEL_IPv6         = blog_p->tx.info.bmap.DEL_IPv6;
    blog_val->tx.info.PLD_L2           = blog_p->tx.info.bmap.PLD_L2;
    blog_val->tx.info.LLC_SNAP         = blog_p->tx.info.bmap.LLC_SNAP;
    blog_val->tx.info.NPT6             = blog_p->tx.info.bmap.NPT6;
    blog_val->tx.multicast             = blog_p->tx.multicast;
    blog_val->tx.unknown_ucast         = blog_p->tx.unknown_ucast;
    blog_val->tx.fkbInSkb              = blog_p->tx.fkbInSkb;
    blog_val->tx.count                 = blog_p->tx.count;
    blog_val->tx.length                = blog_p->tx.length;
    memcpy(&(blog_val->tx.encap[0]), &(blog_p->tx.encap[0]), (BLOG_ENCAP_MAX * sizeof(uint8_t)));
    memcpy(&(blog_val->tx.l2hdr[0]), &(blog_p->tx.l2hdr[0]), (BLOG_HDRSZ_MAX * sizeof(uint8_t)));
    blog_val->rx_dev_p = blog_p->rx_dev_p;
    blog_val->tx_dev_p = blog_p->tx_dev_p;

    return BDMF_ERR_OK;
}


/* ############################################################### */
/* Blog Rule Attribute                                             */
/* ############################################################### */

static int blog_rule_attr_entry_add(struct bdmf_object *mo,
                               struct bdmf_attr *ad,
                               bdmf_index *index,
                               const void *val,
                               uint32_t size)
{
    blog_drv_priv_t *context = (blog_drv_priv_t *)bdmf_obj_data(blog_object);
    rdpa_blog_rule_t *blog_rule_val = (rdpa_blog_rule_t *)val;
    blogRule_t *blog_rule_p;
    uint32_t myIndex = (uint32_t) *index;
    blog_rule_list_t *blog_rule_list_p;

    /* if the index already exists then don't continue */
    if (find_ptr_to_blog_rule_entry_by_index(context, myIndex))
    {
        return BDMF_ERR_ALREADY;
    }

    /* allocate necessary structures */
    blog_rule_p = (blogRule_t *)calloc(1, sizeof(blogRule_t));
    if (!blog_rule_p)
        return BDMF_ERR_NORES;

    blog_rule_list_p = (blog_rule_list_t *)calloc(1, sizeof(blog_rule_list_t));
    if (!blog_rule_list_p)
    {
        free(blog_rule_p);
        return BDMF_ERR_NORES;
    }

    /* Copy all of the blog rule data: */
    blog_rule_p->filter.nbrOfVlanTags        = blog_rule_val->filter.nbr_of_vlan_tags;
    blog_rule_p->filter.hasPppoeHeader       = blog_rule_val->filter.has_pppoe_header;
    blog_rule_p->filter.ipv4.value.tos       = blog_rule_val->filter.ipv4_tos_value;
    blog_rule_p->filter.ipv4.mask.tos        = blog_rule_val->filter.ipv4_tos_mask;
    blog_rule_p->filter.ipv4.value.ip_proto  = blog_rule_val->filter.ipv4_ip_proto_value;
    blog_rule_p->filter.ipv4.mask.ip_proto   = blog_rule_val->filter.ipv4_ip_proto_mask;
    blog_rule_p->filter.ipv6.value.tclass    = blog_rule_val->filter.ipv6_tclass_value;
    blog_rule_p->filter.ipv6.mask.tclass     = blog_rule_val->filter.ipv6_tclass_mask;
    blog_rule_p->filter.ipv6.value.nxtHdr    = blog_rule_val->filter.ipv6_next_hdr_value;
    blog_rule_p->filter.ipv6.mask.nxtHdr     = blog_rule_val->filter.ipv6_next_hdr_mask;
    blog_rule_p->filter.skb.priority         = blog_rule_val->filter.skb_priority;
    blog_rule_p->filter.skb.markFlowId       = blog_rule_val->filter.skb_mark_flow_id;
    blog_rule_p->filter.skb.markPort         = blog_rule_val->filter.skb_mark_port;
    blog_rule_p->filter.flags                = blog_rule_val->filter.flags;

    blog_rule_p->actionCount      = blog_rule_val->action_count;

    /* Blog Rule Action is a special case.  Normally it is an array of structures,
       but because rdpa can not handle embedded arrays, it is specified as a buffer.
       As such we need to 'intellegently' extract the fields from the buffer.

       The buffer length of each command is variable depending on the command
       given in the 'cmd' field.  The next command follows immediately in the next
       byte.

       The structure is given in uint8_t bytes where the index 'n' is the index
       of the current 'cmd' byte.

       buffer[n+0] = blogRuleAction_t.cmd
       buffer[n+1] = blogRuleAction_t.toTag

       The next 6 bytes of buffer are dependend on the value of 'cmd':

           if cmd == BLOG_RULE_CMD_NOP
           or cmd == BLOG_RULE_CMD_POP_PPPOE_HDR
           or cmd == BLOG_RULE_CMD_DECR_TTL

               No parameters

           if cmd == BLOG_RULE_CMD_SET_MAC_DA
           or cmd == BLOG_RULE_CMD_SET_MAC_SA
           or cmd == BLOG_RULE_CMD_SET_STA_MAC_ADDRESS

               buffer[n+2] == MSB of MAC address
               buffer[...]
               buffer[n+7] == LSB of MAC address

           if cmd == BLOG_RULE_CMD_SET_VID

               buffer[n+2] == MSB of VID
               buffer[n+3] == LSB of VID

           ALL Other 'cmd' values are not supported.
    */

    {
        int n = 0;
        int count = 0;

        while (count < blog_rule_val->action_count)
        {
            blog_rule_p->action[count].cmd   = blog_rule_val->action[n];
            blog_rule_p->action[count].toTag = blog_rule_val->action[n+1];
            switch(blog_rule_p->action[count].cmd)
            {
                case BLOG_RULE_CMD_NOP:
                case BLOG_RULE_CMD_DROP:
                case BLOG_RULE_CMD_DECR_HOP_LIMIT:
                case BLOG_RULE_CMD_PUSH_VLAN_HDR:
                case BLOG_RULE_CMD_POP_VLAN_HDR:
                case BLOG_RULE_CMD_POP_PPPOE_HDR:
                case BLOG_RULE_CMD_DECR_TTL:
                    n += 2;
                    break;

                case BLOG_RULE_CMD_SET_MAC_DA:
                case BLOG_RULE_CMD_SET_MAC_SA:
                case BLOG_RULE_CMD_SET_STA_MAC_ADDRESS:
                    blog_rule_p->action[count].macAddr[0] = blog_rule_val->action[n+2];
                    blog_rule_p->action[count].macAddr[1] = blog_rule_val->action[n+3];
                    blog_rule_p->action[count].macAddr[2] = blog_rule_val->action[n+4];
                    blog_rule_p->action[count].macAddr[3] = blog_rule_val->action[n+5];
                    blog_rule_p->action[count].macAddr[4] = blog_rule_val->action[n+6];
                    blog_rule_p->action[count].macAddr[5] = blog_rule_val->action[n+7];
                    n += 8;
                    break;

                case BLOG_RULE_CMD_SET_VID:
                case BLOG_RULE_CMD_COPY_VID:
                case BLOG_RULE_CMD_SET_ETHERTYPE:
                case BLOG_RULE_CMD_SET_PBITS:
                case BLOG_RULE_CMD_SET_DEI:
                case BLOG_RULE_CMD_SET_VLAN_PROTO:
                case BLOG_RULE_CMD_SET_DSCP:
                case BLOG_RULE_CMD_COPY_PBITS:
                case BLOG_RULE_CMD_COPY_DEI:
                case BLOG_RULE_CMD_COPY_VLAN_PROTO:
                case BLOG_RULE_CMD_SET_SKB_MARK_QUEUE:
                    blog_rule_p->action[count].vid = ((uint16_t) blog_rule_val->action[n+3] << 8) | (uint16_t) blog_rule_val->action[n+2];
                    n += 4;
                    break;

                default:

                    return BDMF_ERR_STATE;
            }
            ++count;
        }
    }

    if (blog_rule_val->next_rule == -1)
    {
        blog_rule_p->next_p = 0;
    }
    else
    {
        blog_rule_list_t **blog_rule_list_pp;
        blog_rule_list_pp = find_ptr_to_blog_rule_entry_by_index(context, blog_rule_val->next_rule);
        if (blog_rule_list_pp)
        {
            blog_rule_p->next_p = (*blog_rule_list_pp)->blog_rule_p;
        }
        else
        {
        }
    }

    /* Let's add it to our tracking list: */
    blog_rule_list_p->index         = myIndex;
    blog_rule_list_p->blog_rule_p   = blog_rule_p;
    blog_rule_list_p->next          = context->blog_rule_list_head;
    context->blog_rule_list_head    = blog_rule_list_p;

    return BDMF_ERR_OK;
}


static int blog_rule_attr_entry_delete(struct bdmf_object *mo,
                                  struct bdmf_attr *ad,
                                  bdmf_index index)
{
    return BDMF_ERR_OK;
}

static int blog_rule_attr_entry_read(struct bdmf_object *mo,
                                struct bdmf_attr *ad,
                                bdmf_index index,
                                void *val,
                                uint32_t size)
{
    blog_drv_priv_t *context = (blog_drv_priv_t *)bdmf_obj_data(blog_object);
    rdpa_blog_rule_t *blog_rule_val = (rdpa_blog_rule_t *)val;
    blogRule_t *blog_rule_p;
    uint32_t myIndex = index;
    blog_rule_list_t **blog_rule_list_pp;

    /* if the index doesn't exist then don't continue */
    blog_rule_list_pp = find_ptr_to_blog_rule_entry_by_index(context, myIndex);

    if (!blog_rule_list_pp)
    {
        return BDMF_ERR_NOENT;
    }

    /* allocate necessary structures */
    blog_rule_p = (blogRule_t *)(*blog_rule_list_pp)->blog_rule_p;
    if (!blog_rule_p)
    {
        return BDMF_ERR_NOENT;
    }

    /* Copy all of the blog rule data: */
    blog_rule_val->filter.nbr_of_vlan_tags      = blog_rule_p->filter.nbrOfVlanTags;
    blog_rule_val->filter.has_pppoe_header      = blog_rule_p->filter.hasPppoeHeader;
    blog_rule_val->filter.ipv4_tos_value        = blog_rule_p->filter.ipv4.value.tos;
    blog_rule_val->filter.ipv4_tos_mask         = blog_rule_p->filter.ipv4.mask.tos;
    blog_rule_val->filter.ipv4_ip_proto_value   = blog_rule_p->filter.ipv4.value.ip_proto;
    blog_rule_val->filter.ipv4_ip_proto_mask    = blog_rule_p->filter.ipv4.mask.ip_proto;
    blog_rule_val->filter.ipv6_tclass_value     = blog_rule_p->filter.ipv6.value.tclass;
    blog_rule_val->filter.ipv6_tclass_mask      = blog_rule_p->filter.ipv6.mask.tclass;
    blog_rule_val->filter.ipv6_next_hdr_value   = blog_rule_p->filter.ipv6.value.nxtHdr;
    blog_rule_val->filter.ipv6_next_hdr_mask    = blog_rule_p->filter.ipv6.mask.nxtHdr;
    blog_rule_val->filter.skb_priority          = blog_rule_p->filter.skb.priority;
    blog_rule_val->filter.skb_mark_flow_id      = blog_rule_p->filter.skb.markFlowId;
    blog_rule_val->filter.skb_mark_port         = blog_rule_p->filter.skb.markPort;
    blog_rule_val->filter.flags                 = blog_rule_p->filter.flags;

    blog_rule_val->action_count                 = blog_rule_p->actionCount;

    /* NOTE:
       See comments above in blog_rule_attr_entry_add for this structure:
    */
    {
        int n = 0;
        int count = 0;

        while (count < blog_rule_val->action_count)
        {
            blog_rule_val->action[n]   = blog_rule_p->action[count].cmd;
            blog_rule_val->action[n+1] = blog_rule_p->action[count].toTag;
            switch(blog_rule_p->action[count].cmd)
            {
                case BLOG_RULE_CMD_NOP:
                case BLOG_RULE_CMD_POP_PPPOE_HDR:
                case BLOG_RULE_CMD_DECR_TTL:
                    n += 2;
                    break;

                case BLOG_RULE_CMD_SET_MAC_DA:
                case BLOG_RULE_CMD_SET_MAC_SA:
                case BLOG_RULE_CMD_SET_STA_MAC_ADDRESS:
                    blog_rule_val->action[n+2] = blog_rule_p->action[count].macAddr[0];
                    blog_rule_val->action[n+3] = blog_rule_p->action[count].macAddr[1];
                    blog_rule_val->action[n+4] = blog_rule_p->action[count].macAddr[2];
                    blog_rule_val->action[n+5] = blog_rule_p->action[count].macAddr[3];
                    blog_rule_val->action[n+6] = blog_rule_p->action[count].macAddr[4];
                    blog_rule_val->action[n+7] = blog_rule_p->action[count].macAddr[5];
                    n += 8;
                    break;

                case BLOG_RULE_CMD_SET_VID:
                case BLOG_RULE_CMD_COPY_VID:
                    blog_rule_val->action[n+2] = (uint8_t)(blog_rule_p->action[count].vid >> 8);
                    blog_rule_val->action[n+3] = (uint8_t)(blog_rule_p->action[count].vid & 0xFF);
                    n += 4;
                    break;

                default:
                    return BDMF_ERR_STATE;
            }
            ++count;
        }
    }

    return BDMF_ERR_OK;
}


/* Blog Rule Filter type */
struct bdmf_aggr_type rdpa_blog_rule_filter_type = {
    .name = "rdpa_blog_rule_filter", .struct_name = "rdpa_blog_rule_filter_t",
    .help = "Blog Rule Filter Structure",
    .size = sizeof(rdpa_blog_rule_filter_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "nbr_of_vlan_tags", .help = "Count of VLAN Tags", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, nbr_of_vlan_tags),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "has_pppoe_header", .help = "Has PPPOE Header (1/0)", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, has_pppoe_header),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv4_tos_mask", .help = "v4 tos filter mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv4_tos_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv4_tos_value", .help = "v4 tos filter value", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv4_tos_value),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv4_ip_proto_mask", .help = "v4 ip protocol filter mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv4_ip_proto_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv4_ip_proto_value", .help = "v4 ip protocol filter value", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv4_ip_proto_value),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv6_tclass_mask", .help = "v6 traffic class filter mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv6_tclass_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv6_tclass_value", .help = "v6 traffic class filter value", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv6_tclass_value),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv6_next_hdr_mask", .help = "v6 next header filter mask", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv6_next_hdr_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv6_next_hdr_value", .help = "v6 next header filter value", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, ipv6_next_hdr_value),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "skb_priority", .help = "skb priority filter", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, skb_priority),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "skb_mark_flow_id", .help = "skb mark flow id filter", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, skb_mark_flow_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "skb_mark_port", .help = "skb mark port filter", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, skb_mark_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "flags", .help = "skb mark port filter", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_filter_t, flags),
            .flags = BDMF_ATTR_UNSIGNED
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(rdpa_blog_rule_filter_type);


/* Blog Rule Type */
struct bdmf_aggr_type rdpa_blog_rule_type = {
    .name = "rdpa_blog_rule", .struct_name = "rdpa_blog_rule_t",
    .help = "Blog Rule Structure",
    .size = sizeof(rdpa_blog_rule_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "filter", .help = "Blog Rule Filter", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "rdpa_blog_rule_filter", .offset = offsetof(rdpa_blog_rule_t, filter)
        },
        { .name = "next_rule", .help = "Index of next rule (converted to linked list)", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_t, next_rule),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "action_count", .help = "Count of actions in the list", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_rule_t, action_count),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "action", .help = "Blog rule actions", .size = (BLOG_RULE_ACTION_MAX * BLOG_RULE_ACTION_SIZE * sizeof(uint8_t)),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_blog_rule_t, action),
            .flags = BDMF_ATTR_HEX_FORMAT
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(rdpa_blog_rule_type);

struct bdmf_aggr_type rdpa_blog_info_type = {
    .name = "rdpa_blog_info", .struct_name = "rdpa_blog_info_t",
    .help = "Blog Info Structure",
    .size = sizeof(rdpa_blog_info_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "channel", .help = "Port Number / Tx Channel", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_info_t, channel),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "phyHdrLen", .help = "Phy Header Length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_info_t, phy_hdr_len),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "phyHdrType", .help = "Phy Header Type", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_info_t, phy_hdr_type),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "GRE_ETH", .help = "GRE_ETH Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, GRE_ETH),
        },
        { .name = "BCM_XPHY", .help = "BCM_XPHY Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, BCM_XPHY),
        },
        { .name = "BCM_SWC", .help = "BCM_SWC Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, BCM_SWC),
        },
        { .name = "ETH_802x", .help = "ETH_802x Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, ETH_802x),
        },
        { .name = "VLAN_8021Q", .help = "VLAN_8021Q Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, VLAN_8021Q),
        },
        { .name = "PPPoE_2516", .help = "PPPoE_2516 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, PPPoE_2516),
        },
        { .name = "PPP_1661", .help = "PPP_1661 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, PPP_1661),
        },
        { .name = "PLD_IPv4", .help = "PLD_IPv4 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, PLD_IPv4),
        },
        { .name = "PLD_IPv6", .help = "PLD_IPv6 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, PLD_IPv6),
        },
        { .name = "PPTP", .help = "PPTP Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, PPTP),
        },
        { .name = "L2TP", .help = "L2TP Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, L2TP),
        },
        { .name = "GRE", .help = "GRE Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, GRE),
        },
        { .name = "ESP", .help = "ESP Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, ESP),
        },
        { .name = "DEL_IPv4", .help = "DEL_IPv4 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, DEL_IPv4),
        },
        { .name = "DEL_IPv6", .help = "DEL_IPv6 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, DEL_IPv6),
        },
        { .name = "PLD_L2", .help = "PLD_L2 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, PLD_L2),
        },
        { .name = "VXLAN", .help = "VXLAN Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, VXLAN),
        },
        { .name = "NPT6", .help = "NPT6 Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, NPT6),
        },
        { .name = "LLC_SNAP", .help = "LLC_SNAP Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_info_t, LLC_SNAP),
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(rdpa_blog_info_type);


/*  blog_ip_tuple_shared aggregate type */
struct bdmf_aggr_type blog_ip_tuple_shared_type = {
    .name = "blog_ip_tuple_shared", .struct_name = "rdpa_blog_ip_tuple_shared_t",
    .help = "Blog IP Header v4/v6 Shared Fields",
    .size = sizeof(rdpa_blog_ip_tuple_shared_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "src_ip", .help = "Source IPv4/IPv6 Address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_blog_ip_tuple_shared_t, src_ip)
        },
        { .name = "dst_ip", .help = "Destination IPv4/IPv6 Address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_blog_ip_tuple_shared_t, dst_ip)
        },
        { .name = "src_port", .help = "Source Port", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ip_tuple_shared_t, src_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "dst_port", .help = "Destination Port", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ip_tuple_shared_t, dst_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ttl", .help = "TTL/Hop Count", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ip_tuple_shared_t, ttl),
            .flags = BDMF_ATTR_UNSIGNED
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_ip_tuple_shared_type);



/*  blog_ipv4_tuple aggregate type */
struct bdmf_aggr_type blog_ipv4_tuple_type = {
    .name = "blog_ipv4_tuple", .struct_name = "rdpa_blog_ipv4_tuple_t",
    .help = "Blog IPv4 Tuple",
    .size = sizeof(rdpa_blog_ipv4_tuple_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "header", .help = "Blog IP Header", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_ip_tuple_shared", .offset = offsetof(rdpa_blog_ipv4_tuple_t, header)
        },
        { .name = "tos", .help = "Type of Service / DSCP-ECN", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv4_tuple_t, tos),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "check", .help = "Checksum", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv4_tuple_t, check),
            .flags = BDMF_ATTR_UNSIGNED
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_ipv4_tuple_type);



/*  blog_ipv6_tuple aggregate type */
struct bdmf_aggr_type blog_ipv6_tuple_type = {
    .name = "blog_ipv6_tuple", .struct_name = "rdpa_blog_ipv6_tuple_t",
    .help = "Blog IPv6 Tuple",
    .size = sizeof(rdpa_blog_ipv6_tuple_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "header", .help = "Blog IP Header", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_ip_tuple_shared", .offset = offsetof(rdpa_blog_ipv6_tuple_t, header)
        },
        { .name = "prot", .help = "IPv6 Next Header",
            .type = bdmf_attr_number, .size = sizeof(uint8_t), .offset = offsetof(rdpa_blog_ipv6_tuple_t, prot),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "word0", .help = "word0", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv6_tuple_t, word0),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "length", .help = "Total Length", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv6_tuple_t, length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tx_hop_limit", .help = "Tx Packet Hop Limit", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv6_tuple_t, tx_hop_limit),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "exthdrs", .help = "Bit field of IPv6 extension headers", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv6_tuple_t, exthdrs),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rx_tos", .help = "RX TOS", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv6_tuple_t, rx_tos),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "fragflag", .help = "6in4 Upstream IPv4 fragmentation flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_ipv6_tuple_t, fragflag),
        },
        { .name = "tunnel", .help = "Indication of IPv6 tunnel", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_ipv6_tuple_t, tunnel),
        },
        { .name = "ipid", .help = "6in4 Upstream IPv4 identification", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv6_tuple_t, ipid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "addr_npt6", .help = "nat IPv6 Address", .size = sizeof(bdmf_ip_t),
            .type = bdmf_attr_ip_addr, .offset = offsetof(rdpa_blog_ipv6_tuple_t, addr_npt6)
        },
        { .name = "esp_spi", .help = "esp spi", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_ipv6_tuple_t, esp_spi)
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_ipv6_tuple_type);


/*  blog_header aggregate type */
struct bdmf_aggr_type blog_header_type = {
    .name = "blog_header", .struct_name = "rdpa_blog_header_t",
    .size=sizeof(rdpa_blog_header_t),
    .help = "Blog Header",
    .size = sizeof(rdpa_blog_header_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "tuple", .help = "Blog IP v4 Tuple", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_ipv4_tuple", .offset = offsetof(rdpa_blog_header_t, tuple)
        },
        { .name = "info", .help = "Blog Information & Flags", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "rdpa_blog_info", .offset = offsetof(rdpa_blog_header_t, info)
        },
        { .name = "unknown_ucast", .help = "l2 flood", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_header_t, unknown_ucast),
        },
        { .name = "multicast", .help = "GRE Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_header_t, multicast),
        },
        { .name = "fkbInSkb", .help = "FKB in SKB", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_header_t, fkbInSkb),
        },
        { .name = "count", .help = "Bit field of IPv6 extension headers", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_header_t, count),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "length", .help = "L2 header total length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_header_t, length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "encap", .help = "All L2 header types", .size = (BLOG_ENCAP_MAX * sizeof(uint8_t)),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_blog_header_t, encap),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        { .name = "l2hdr", .help = "Data of all L2 headers", .size = (BLOG_HDRSZ_MAX * sizeof(uint8_t)),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_blog_header_t, l2hdr),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_header_type);

/*  blog_feature_set aggregate type */
struct bdmf_aggr_type blog_feature_set_type = {
    .name = "blog_feature_set", .struct_name = "rdpa_blog_feature_set_t",
    .size = sizeof(rdpa_blog_feature_set_t),
    .help = "Feature set for per-packet modification",
    .fields = (struct bdmf_attr[])
    {
        { .name = "dosAttack", .help = "dosAttack", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_feature_set_t, dosAttack),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "dscp2pbit", .help = "dscp2pbit", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_feature_set_t, dscp2pbit),
        },
        { .name = "dscp2q", .help = "dscp2q", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_feature_set_t, dscp2q),
        },
        { .name = "outVtagCk", .help = "outVtagCk", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_feature_set_t, outVtagCk),
        },
        { .name = "spGre", .help = "special mode GRE", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_feature_set_t, spGre),
        },
        { .name = "ipFragOk", .help = "ipFragOk", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_feature_set_t, ipFragOk),
        },
        { .name = "ignoreIpDf", .help = "ignoreIpDf", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_feature_set_t, ignoreIpDf),
        },
        { .name = "insertIpid", .help = "insertIpid", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_feature_set_t, insertIpid),
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_feature_set_type);

/*  blog_gre aggregate type */
struct bdmf_aggr_type blog_gre_type = {
    .name = "blog_gre", .struct_name = "rdpa_blog_gre_t",
    .help = "Blog GRE",
    .fields = (struct bdmf_attr[])
    {
        { .name = "gre_flags", .help = "gre flags", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, gre_flags),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "hlen", .help = "hlen", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, hlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipid", .help = "ipid", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, ipid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "l2_hlen", .help = "l2_hlen", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, l2_hlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "l2hdr", .help = "Data of all L2 headers", .size = (BLOG_HDRSZ_MAX * sizeof(uint8_t)),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_blog_gre_t, l2hdr),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        { .name = "key", .help = "key", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, key),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "seqNum", .help = "seqNum", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, seqNum),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ackNum", .help = "ackNum", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, ackNum),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "pppInfo", .help = "pppInfo", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, pppInfo),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "pppProto", .help = "pppProto", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_gre_t, pppProto),
            .flags = BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_gre_type);

/*  blog_l2tp aggregate type */
struct bdmf_aggr_type blog_l2tp_type = {
    .name = "blog_l2tp", .struct_name = "rdpa_blog_l2tp_t",
    .help = "Blog L2TP",
    .fields = (struct bdmf_attr[])
    {
        { .name = "l2tp_flags", .help = "l2tp flags", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, l2tp_flags),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "length", .help = "length", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnelId", .help = "tunnelId", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, tunnelId),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "sessionId", .help = "sessionId", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, sessionId),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "seqNum", .help = "seqNum", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, seqNum),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "expSeqNum", .help = "expSeqNum", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, expSeqNum),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "offsetSize", .help = "offsetSize", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, offsetSize),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "offsetPad", .help = "offsetPad", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, offsetPad),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "hlen", .help = "hlen", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, hlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "udpLen", .help = "udpLen", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, udpLen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "udpCheck", .help = "udpCheck", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, udpCheck),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipid", .help = "ipid", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, ipid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "pppInfo", .help = "pppInfo", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, pppInfo),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "pppProto", .help = "pppProto", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_l2tp_t, pppProto),
            .flags = BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};

DECLARE_BDMF_AGGREGATE_TYPE(blog_l2tp_type);

/*  blog_vxlan aggregate type */
struct bdmf_aggr_type blog_vxlan_type = {
    .name = "blog_vxlan", .struct_name = "rdpa_blog_vxlan_t",
    .help = "Blog VXLAN",
    .fields = (struct bdmf_attr[])
    {
        { .name = "vni", .help = "vni", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_vxlan_t, vni),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv6", .help = "ipv6", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_vxlan_t, ipv6),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ipv4", .help = "ipv4", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_vxlan_t, ipv4),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "length", .help = "tunnel length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_vxlan_t, length),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "l2len", .help = "L2 length", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_vxlan_t, l2len),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_data", .help = "Data of tunnel header", .size = (BLOG_VXLAN_TUNNEL_MAX_LEN * sizeof(uint8_t)),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_blog_vxlan_t, tunnel_data),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        { .name = "outer_tos", .help = "outer TOS", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_vxlan_t, outer_tos),
            .flags = BDMF_ATTR_UNSIGNED
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_vxlan_type);

/*  blog_flow_info aggregate type for FPE testing */
struct bdmf_aggr_type blog_flow_info_type = {
    .name = "blog_flow_info", .struct_name = "rdpa_blog_flow_info_t",
    .help = "Blog Flow Info for FPE command list testing",
    .fields = (struct bdmf_attr[])
    {
        { .name = "label_entries", .help = "Number of valid label entries", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_flow_info_t, label_entries),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "labels", .help = "Label array (uint16_t indices)", .size = (RDPA_BLOG_FPE_LABEL_MAX * sizeof(uint16_t)),
            .type = bdmf_attr_buffer, .offset = offsetof(rdpa_blog_flow_info_t, labels),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_flow_info_type);

struct bdmf_aggr_type blog_entry_type =
{
    .name = "blog_entry", .struct_name = "rdpa_blog_entry_t",
    .help = "Blog entry", .size = sizeof(rdpa_blog_entry_t),
    .fields = (struct bdmf_attr[])
    {
        { .name = "wfd_rnr", .help = "WFD Flags", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, wfd_rnr),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "key", .help = "Key/Protocol", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, key),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "src_mac", .help = "SRC MAC", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr,
            .offset = offsetof(rdpa_blog_entry_t, src_mac)
        },
        { .name = "dst_mac", .help = "DST MAC", .size = sizeof(bdmf_mac_t),
            .type = bdmf_attr_ether_addr,
            .offset = offsetof(rdpa_blog_entry_t, dst_mac)
        },
        { .name = "vtag_num", .help = "VTAG Number", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, vtag_num),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "outer_vtag_num", .help = "outer VTAG Number", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, outer_vtag_num),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "vtag_tx_num", .help = "VTAG tx Number", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, vtag_tx_num),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ucast_vtag_num", .help = "ucast VTAG Number", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, ucast_vtag_num),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "eth_type", .help = "Ether Type", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, eth_type),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "lag_port", .help = "LAG port when trunking is done by internal switch/runner", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, lag_port),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "ack_cnt", .help = "Back to back TCP ACKs for prio", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, ack_cnt),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "is_tunnel", .help = "is tunnel", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, is_tunnel),
        },
        { .name = "is_inner_flow", .help = "is tunnel inner flow", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, is_inner_flow),
        },
        { .name = "l2_pppoe", .help = "L2 packet is PPPoE", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, l2_pppoe),
        },
        { .name = "l2_ipv6", .help = "L2 packet is IPv6", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, l2_ipv6),
        },
        { .name = "l2_ipv4", .help = "L2 packet is IPv4", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, l2_ipv4),
        },
        { .name = "l2_mode", .help = "L2 mode", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, l2_mode),
        },
        { .name = "ptm_us_bond", .help = "PTM US Bonding Mode", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, ptm_us_bond),
        },
        { .name = "tos_mode_us", .help = "ToS mode for US: fixed, inherit", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, tos_mode_us),
        },
        { .name = "tos_mode_ds", .help = "ToS mode for DS: fixed, inherit", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, tos_mode_ds),
        },
        { .name = "has_pppoe", .help = "PPPoE Flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, has_pppoe),
        },
        { .name = "ack_done", .help = "TCP ACK prio decision made", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, ack_done),
        },
        { .name = "nf_dir_pld", .help = "??", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, nf_dir_pld),
        },
        { .name = "nf_dir_del", .help = "??", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, nf_dir_del),
        },
        { .name = "pop_pppoa", .help = "POP PPPoA flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, pop_pppoa),
        },
        { .name = "insert_eth", .help = "Insert ethernet flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, insert_eth),
        },
        { .name = "iq_prio", .help = "IQ priority flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, iq_prio),
        },
        { .name = "mc_sync", .help = "mc sync flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, mc_sync),
        },
        { .name = "rtp_seq_chk", .help = "RTP seq check flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, rtp_seq_chk),
        },
        { .name = "fwd_and_trap", .help = "Forward & Trap flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, fwd_and_trap),
        },
        { .name = "pkt_drop", .help = "drop packet", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, pkt_drop),
        },
        { .name = "is_routed", .help = "is routed", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, is_routed),
        },
        { .name = "fpe_enabled", .help = "FPE enabled flag", .size = sizeof(bdmf_boolean),
            .type = bdmf_attr_boolean, .offset = offsetof(rdpa_blog_entry_t, fpe_enabled),
        },
        { .name = "mark", .help = "NF mark value on tx", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, mark),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "bcmmark", .help = "NF bcmmark value on tx", .size = sizeof(uint64_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, bcmmark),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "rx_max_pktlen", .help = "RX MAX packet length", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, rx_max_pktlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "dpi_queue", .help = "DPI queue", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, dpi_queue),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "priority", .help = "Tx priority", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, priority),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "blog_rule_count", .help = "Count of blog rules in this blog entry (currently 0 or 1)",
            .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, blog_rule_count),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "blog_rule_index", .help = "Index of the first blog rule for this blog entry",
            .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, blog_rule_index),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "vtag0", .help = "Outer VLAN Tag", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, vtag0),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        { .name = "vtag1", .help = "Inner VLAN Tag", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, vtag1),
            .flags = BDMF_ATTR_HEX_FORMAT
        },
        { .name = "grerx_hlen", .help = "RX Packet GRE protocol length", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, grerx_hlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "gretx_hlen", .help = "TX Packet GRE protocol length", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, gretx_hlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "grerx_l2_hlen", .help = "L2GRE RX Packet inner L2 header length", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, grerx_l2_hlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "gretx_l2_hlen", .help = "L2GRE TX Packet inner L2 header length", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, gretx_l2_hlen),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunl_l2tx_adj", .help = "L2 TX length adjustment when dealing with tunnel",
            .size = sizeof(int8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunl_l2tx_adj)
        },
        { .name = "client_id", .help = "l2 flood client id", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, client_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "group_bitmap_idx", .help = "l2 flood bitmap idx", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, group_bitmap_idx),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tupleV6", .help = "Blog IP v6 Tuple", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_ipv6_tuple", .offset = offsetof(rdpa_blog_entry_t, tupleV6)
        },
        { .name = "delrx_tupleV6", .help = "Delivery IP v6 Tuple", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_ipv6_tuple", .offset = offsetof(rdpa_blog_entry_t, delrx_tupleV6)
        },
        { .name = "tx", .help = "TX Header Information", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_header", .offset = offsetof(rdpa_blog_entry_t, tx)
        },
        { .name = "rx", .help = "RX Header Information", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_header", .offset = offsetof(rdpa_blog_entry_t, rx)
        },
        { .name = "gretx", .help = "Blog GRE TX", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_gre", .offset = offsetof(rdpa_blog_entry_t, gretx)
        },
        { .name = "grerx", .help = "Blog GRE RX", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_gre", .offset = offsetof(rdpa_blog_entry_t, grerx)
        },
        { .name = "l2tptx", .help = "Blog L2TP TX", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_l2tp", .offset = offsetof(rdpa_blog_entry_t, l2tptx)
        },
        { .name = "deltx_tuple", .help = "Delivery TX tuple", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_ipv4_tuple", .offset = offsetof(rdpa_blog_entry_t, deltx_tuple)
        },
        { .name = "delrx_tuple", .help = "Delivery RX tuple", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_ipv4_tuple", .offset = offsetof(rdpa_blog_entry_t, delrx_tuple)
        },
        { .name = "vxlan", .help = "Blog vxlan", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_vxlan", .offset = offsetof(rdpa_blog_entry_t, vxlan)
        },
        { .name = "tx_port", .help = "TX RDPA port object",
            .type = bdmf_attr_object, .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "port",
            .offset = offsetof(rdpa_blog_entry_t, tx_dev_p)
        },
        { .name = "rx_port", .help = "RX RDPA port object",
            .type = bdmf_attr_object, .size = sizeof(bdmf_object_handle), .ts.ref_type_name = "port",
            .offset = offsetof(rdpa_blog_entry_t, rx_dev_p)
        },
        { .name = "feature_set", .help = "Feature set for per-packet modification", .type = bdmf_attr_aggregate,
            .ts.aggr_type_name = "blog_feature_set", .offset = offsetof(rdpa_blog_entry_t, feature_set)
        },
        { .name = "tunnel_outer_ctxt_is_inner_hdr_l3", .help = "Tunnel next header is L3", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_outer_ctxt_is_inner_hdr_l3),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_outer_ctxt_inner_pkt_offset", .help = "Outer tunnel flow->inner packet offset", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_outer_ctxt_inner_pkt_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_outer_ctxt_inner_key_offset", .help = "Outer tunnel flow->inner key offset", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_outer_ctxt_inner_key_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_outer_ctxt_inner_key_mask", .help = "Outer tunnel flow->inner key mask", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_outer_ctxt_inner_key_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_outer_ctxt_inner_flowid", .help = "Outer tunnel flow->inner flowID", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_outer_ctxt_inner_flowid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_inner_flowid", .help = "Inner tunnel flow->flowID", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_inner_flowid),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_inner_key", .help = "Inner tunnel flow->tunnel key", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_inner_key),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_inner_key_mask", .help = "Inner tunnel flow->tunnel key mask", .size = sizeof(uint32_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_inner_key_mask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_inner_pkt_offset", .help = "Inner tunnel flow->packet offset", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_inner_pkt_offset),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_inner_is_hdr_l3", .help = "Inner tunnel flow->is header L3", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_inner_is_hdr_l3),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "tunnel_ipid_cntr_id", .help = "IP->ID counter ID used for new header created due to tunnel", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, tunnel_ipid_cntr_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "flow_info", .help = "FPE flow info for cmdlist generation and testing", .size = sizeof(rdpa_blog_flow_info_t),
            .type = bdmf_attr_aggregate, .ts.aggr_type_name = "blog_flow_info",
            .offset = offsetof(rdpa_blog_entry_t, flow_info)
        },
        { .name = "score_stream_id", .help = "SCORE stream ID; non-zero enables is_score in driver", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, score_stream_id),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "score_dcp_bitmask", .help = "SCORE Data Collection profiles bitmask", .size = sizeof(uint16_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, score_dcp_bitmask),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "score_stream_incarn", .help = "SCORE stream incarnation", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, score_stream_incarn),
            .flags = BDMF_ATTR_UNSIGNED
        },
        { .name = "score_stream_dir", .help = "SCORE stream direction", .size = sizeof(uint8_t),
            .type = bdmf_attr_number, .offset = offsetof(rdpa_blog_entry_t, score_stream_dir),
            .flags = BDMF_ATTR_UNSIGNED
        },

        BDMF_ATTR_LAST
    },
};
DECLARE_BDMF_AGGREGATE_TYPE(blog_entry_type);


/* Object attribute descriptors */
static struct bdmf_attr blog_attrs[] = {
    { .name = "entry", .help = "Blog entry containing all data needed by pktrunner to create flow.",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "blog_entry", .array_size = 64,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_NO_RANGE_CHECK,
        .write = blog_attr_entry_write, .del = blog_attr_entry_delete,
        .read = blog_attr_entry_read
    },
    { .name = "rule", .help = "Blog rules which are referenced by blogs.",
        .type = bdmf_attr_aggregate, .ts.aggr_type_name = "rdpa_blog_rule", .array_size = 64,
        .flags = BDMF_ATTR_READ | BDMF_ATTR_WRITE | BDMF_ATTR_NO_RANGE_CHECK,
        .add = blog_rule_attr_entry_add, .del = blog_rule_attr_entry_delete,
        .read = blog_rule_attr_entry_read
    },
    BDMF_ATTR_LAST
};


static int blog_post_init(struct bdmf_object *mo);
static void blog_destroy(struct bdmf_object *mo);
static int blog_drv_init(struct bdmf_type *drv);
static void blog_drv_exit(struct bdmf_type *drv);
int rdpa_blog_get(bdmf_object_handle *_obj_);

struct bdmf_type blog_drv = {
    .name = "blog",
    .parent = "system",
    .description = "UT Simulation Packet Runner Blog Manager",
    .drv_init = blog_drv_init,
    .drv_exit = blog_drv_exit,
    .post_init = blog_post_init,
    .destroy = blog_destroy,
    .extra_size = sizeof(blog_drv_priv_t),
    .aattr = blog_attrs,
    .max_objs = 1,
};
DECLARE_BDMF_TYPE(rdpa_blog, blog_drv);

/** This optional callback is called at object init time
 * after initial attributes are set.
 * Its work is:
 * - make sure that all necessary attributes are set and make sense
 * - allocate dynamic resources if any
 * - assign object name if not done in pre_init
 * - finalise object creation
 * If function returns error code !=0, object creation is aborted
 */

int runnerProto_construct(void);
#if defined(PKTRUNNER_IMPL2)
int __init cmdlist_construct(void);
#endif

static int blog_post_init(struct bdmf_object *mo)
{
    blog_drv_priv_t *context = (blog_drv_priv_t *)bdmf_obj_data(mo);
    int32_t i;

    /* save pointer to the blog object */
    blog_object = mo;

    /* set object name */
    snprintf(mo->name, sizeof(mo->name), "blog");

    context->blog_list_head = NULL;
    context->blog_rule_list_head = NULL;

#if defined(PKTRUNNER_IMPL2)
    cmdlist_construct();
#endif
    runnerProto_construct();

    pools[group_type_unknown_ucast].num_bitmaps = 6;
#if defined(PKTRUNNER_IMPL2)
    pools[group_type_unknown_ucast].bitmap_size_words = 2;
    pools[group_type_unknown_ucast].bitmap_pool_p[0] = 0;
    pools[group_type_unknown_ucast].bitmap_pool_p[1] = 0;
    pools[group_type_unknown_ucast].bitmap_pool_p[2] = 0x02;
    pools[group_type_unknown_ucast].bitmap_pool_p[3] = 0;
    pools[group_type_unknown_ucast].bitmap_pool_p[4] = 0x06;
    pools[group_type_unknown_ucast].bitmap_pool_p[5] = 0;
    pools[group_type_unknown_ucast].bitmap_pool_p[6] = 0x0E;
    pools[group_type_unknown_ucast].bitmap_pool_p[7] = 0;
    pools[group_type_unknown_ucast].bitmap_pool_p[8] = 0x1E;
    pools[group_type_unknown_ucast].bitmap_pool_p[9] = 0;
    pools[group_type_unknown_ucast].bitmap_pool_p[10] = 0x3E;
    pools[group_type_unknown_ucast].bitmap_pool_p[11] = 0;
#else
    pools[group_type_unknown_ucast].bitmap_size_words = 1;
    pools[group_type_unknown_ucast].bitmap_pool_p[0] = 0;
    pools[group_type_unknown_ucast].bitmap_pool_p[1] = 0x02;
    pools[group_type_unknown_ucast].bitmap_pool_p[2] = 0x06;
    pools[group_type_unknown_ucast].bitmap_pool_p[3] = 0x0E;
    pools[group_type_unknown_ucast].bitmap_pool_p[4] = 0x1E;
    pools[group_type_unknown_ucast].bitmap_pool_p[5] = 0x3E;
#endif
    pools[group_type_unknown_ucast].bitmap_size = pools[group_type_unknown_ucast].bitmap_size_words * sizeof(uint32_t);
    pools[group_type_unknown_ucast].last_bitmap_idx  = 5;

    for (i = 0; i < pools[group_type_unknown_ucast].num_bitmaps; i++)
    {
        pools[group_type_unknown_ucast].status_bitmap_p[i] = 1;
    }

    return 0;
}

static void blog_destroy(struct bdmf_object *mo)
{
    bdmf_trace_level_set(&blog_drv, bdmf_trace_level_info);
    blog_object = NULL;
    bdmf_trace_level_set(&blog_drv, bdmf_trace_level_error);
}

/* Init/exit module. Cater for GPL layer */
static int blog_drv_init(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_blog_drv = rdpa_blog_drv;
    f_rdpa_blog_get = rdpa_blog_get;
#endif
    return 0;
}

static void blog_drv_exit(struct bdmf_type *drv)
{
#ifdef BDMF_DRIVER_GPL_LAYER
    f_rdpa_blog_drv = NULL;
    f_rdpa_blog_get = NULL;
#endif
}

/***************************************************************************
 * Functions declared in auto-generated header
 **************************************************************************/

/** Get blog object by key
 * \return  Object handle or NULL if not found
 */
int rdpa_blog_get(bdmf_object_handle *_obj_)
{
    if (!blog_object)
        return BDMF_ERR_NOENT;
    bdmf_get(blog_object);
    *_obj_ = blog_object;
    return 0;
}

blog_accel_mode_set_t blog_accel_mode_set_fn = NULL;


/***************************************************************************
 * Supporting function ported from blog.c
 **************************************************************************/

uint8_t blog_get_l2_rx_tos(Blog_t *blog_p)
{
    uint8_t l2_tos;

    if (blog_p->l2_ipv6 || blog_p->inner_l2_ipv6)
        l2_tos = blog_p->tupleV6.rx_tos;
    else
        l2_tos = blog_p->rx.tuple.tos; /* including Non-IP flow */

    return l2_tos;
}

uint8_t blog_get_l2_tx_tos(Blog_t *blog_p)
{
    uint8_t l2_tos;

    if (blog_p->l2_ipv6 || blog_p->inner_l2_ipv6)
        l2_tos = PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0);
    else
        l2_tos = blog_p->tx.tuple.tos; /* including Non-IP flow */

    return l2_tos;
}

uint8_t blog_get_tos( Blog_t * blog_p, int dir )
{
    uint8_t tos_val = 0x0;

    /* tunnel outer flow (only has rx_tos) */
    if (blog_p->is_tunnel)
    {
        if (RX_VXLAN(blog_p))
            tos_val = blog_p->vxlan.outer_tos;

        else if (blog_p->rx.info.bmap.DEL_IPv6)
            tos_val = blog_p->del_tupleV6.rx_tos;

        else if (blog_p->rx.info.bmap.DEL_IPv4)
            tos_val = blog_p->delrx_tuple.tos;

        else if (RX_ESPv4oUDP(blog_p))
            tos_val = blog_p->rx.tuple.tos;

        else
        {
            /* There is no DEL_L2 or others */
            BDMF_TRACE_ERR("[__getTosValue] TUNNEL DEL_L2 not valid");
            assert(0);
        }
    }

    /* tunnel inner flow */
    else if (blog_p->is_inner_flow)
    {
        if (dir == BLOG_DIR_RX_TOS)
        {
            if (blog_p->rx.info.bmap.PLD_IPv6)
                tos_val = blog_p->tupleV6.rx_tos;

            else if (blog_p->rx.info.bmap.PLD_IPv4)
                tos_val = blog_p->rx.tuple.tos;

            else if (blog_p->rx.info.bmap.PLD_L2 && blog_p->inner_l2_ipv6)
                tos_val = blog_p->tupleV6.rx_tos;

            else if (blog_p->rx.info.bmap.PLD_L2 && blog_p->inner_l2_ipv4)
                tos_val = blog_p->rx.tuple.tos;

            else /* PLD_L2 and non_IP */
                tos_val = blog_p->rx.tuple.tos;
        }
        else /* BLOG_DIR_TX_TOS */
        {
            if (blog_p->tx.info.bmap.PLD_IPv6)
                tos_val = PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0);

            else if (blog_p->tx.info.bmap.PLD_IPv4)
                tos_val = blog_p->tx.tuple.tos;

            else /* PLD_L2 */
                tos_val = blog_p->inner_l2_ipv6 ? PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0) : blog_p->tx.tuple.tos;
        }
    }

    /* normal flow */
    else
    {
        if (dir == BLOG_DIR_RX_TOS)
        {
            if (blog_p->rx.info.bmap.PLD_IPv6)
                tos_val = blog_p->tupleV6.rx_tos;

            else if (blog_p->rx.info.bmap.PLD_IPv4)
                tos_val = blog_p->rx.tuple.tos;

            else /* PLD_L2 */
                tos_val = blog_p->l2_ipv6 ? blog_p->tupleV6.rx_tos : blog_p->rx.tuple.tos;
        }
        else /* BLOG_DIR_TX_TOS */
        {
            if (blog_p->tx.info.bmap.PLD_IPv6)
                tos_val = PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0);

            else if (blog_p->tx.info.bmap.PLD_IPv4)
                tos_val = blog_p->tx.tuple.tos;

            else /* PLD_L2 */
                tos_val = blog_p->l2_ipv6 ? PKT_IPV6_GET_TOS_WORD(blog_p->tupleV6.word0) : blog_p->tx.tuple.tos;
        }
    }

    return tos_val;
}

#endif /* RDP_SIM */
