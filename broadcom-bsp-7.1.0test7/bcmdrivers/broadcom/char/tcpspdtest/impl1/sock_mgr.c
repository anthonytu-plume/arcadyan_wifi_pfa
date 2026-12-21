/*
<:copyright-BRCM:2018:DUAL/GPL:standard

   Copyright (c) 2018 Broadcom 
   All Rights Reserved

Unless you and Broadcom execute a separate written software license
agreement governing use of this software, this software is licensed
to you under the terms of the GNU General Public License version 2
(the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
with the following added to such license:

   As a special exception, the copyright holders of this software give
   you permission to link this software with independent modules, and
   to copy and distribute the resulting executable under terms of your
   choice, provided that you also meet, for each linked independent
   module, the terms and conditions of the license of that module.
   An independent module is a module which is not derived from this
   software.  The special exception does not apply to any modifications
   of the software.

Not withstanding the above, under no circumstances may you combine
this software in any way with any other Broadcom software provided
under a license other than the GPL, without Broadcom's express prior
written consent.

:>
*/

/*
*******************************************************************************
* File Name  : sock_mgr.c
*
* Description: This file contains the Broadcom Tcp Speed Test Socket Manager Implementation.
*
*  Created on: Dec 6, 2016
*      Author: yonatani, ilanb
*******************************************************************************
*/

#include <linux/netfilter.h>
#include <linux/netfilter_ipv4.h>
#include <linux/netfilter_ipv6.h>
#include <linux/icmp.h>
#include <linux/workqueue.h>
#include <linux/bcm_log.h>
#include <linux/percpu.h>
#include <net/netfilter/nf_conntrack.h>
#include "tcpspdtest.h"
#include "tcp_engine_api.h"
#include "tcpspdtest_defs.h"
#include "sock_mgr.h"
#ifdef CONFIG_BCM_XRDP
#include "rdpa_udpspdtest.h"
#include "rdpa_ag_udpspdtest.h"
#include <net/udp.h>
#include <net/ip6_checksum.h>
#endif
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0))
#include <linux/net_namespace.h>
#endif
#include "spdsvc_defs.h"
#include "rdpa_drv.h"
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
extern void bcm_tcp_get_info(struct sock *sk, struct tcp_info *info);
#endif


#define WAIT_LOOP 100
#define WAIT_MSEC 50
#define WQ_DELAY_MSEC 200
#define WQ_RETRIES 9
#define SOCKET_START_DELAY_MSEC 2000
#define NUM_RST_PKTS 20
void bcm_tcp_send_active_reset(struct sock *sk, gfp_t priority);
extern void bcm_dev_hold(void *dev);

typedef int (*hijack_tcp_in)(uint8_t stream_idx, void *);
typedef int (*hijack_tcp_out)(uint8_t stream_idx, void *, uint8_t);

/******************************************** Defines ********************************************/
#define TCP_MAX_MSS 1460
#define SPDT_NUM_OF_LISTENERS (SPDT_NUM_OF_STREAMS)

/**************************************** Global / Static ****************************************/
static atomic_t nf_hook_prtcl[SPDT_NUM_OF_STREAMS] = {ATOMIC_INIT(0)};
atomic_t connected_streams = ATOMIC_INIT(0);
atomic_t hook_ref = ATOMIC_INIT(0);

struct sock_mgr_work_data {
    struct delayed_work work;
    int                 stream_idx;
    uint8_t             iteration;
    struct socket       *sock;
    atomic_t            running;
};

typedef struct
{
    struct socket *listen_sock;
    __be16 port;
    int fd;
    int ref;
} listen_sock_t;

static listen_sock_t tcp_listener[SPDT_NUM_OF_LISTENERS];
static struct sock_mgr_work_data *stream_delay_work[SPDT_NUM_OF_STREAMS];

extern tcp_engine_conn_config_t conn_config_tcpspd;

static inline __be16 tcpspd_sock_mgr_tcp_get_port(struct sockaddr_storage *sa)
{
	return sa->ss_family == AF_INET
		? ((struct sockaddr_in *)sa)->sin_port
		: ((struct sockaddr_in6 *)sa)->sin6_port;
}

/**************************************** Implementation *****************************************/
/* TODO:REPLACE with HASH table!!! */
static int8_t get_stream_idx(struct sk_buff *skb, uint32_t hooknum)
{
    int stream_idx;
    uint16_t server_port;
    uint16_t local_port;
    struct iphdr *iph4;
    struct ipv6hdr *ipv6h;
    struct tcphdr *tcph;

    for (stream_idx = 0; stream_idx < SPDT_NUM_OF_STREAMS; stream_idx++)
    {
        tcph = NULL;
        if (g_tcpspd[stream_idx].srv_socket && skb->sk && skb->sk == g_tcpspd[stream_idx].srv_socket->sk)
        {
            if (NF_INET_LOCAL_OUT == hooknum)
            {
                /* for tunnels */
                /* checking if the data fit to inner or outer, if it is outer return -1 */
                if (ip_hdr(skb)->version == 6)
                {
                    ipv6h = (struct ipv6hdr *)skb->data;

                    if(g_tcpspd[stream_idx].stream_params.conn_params.server_addr.ss_family != AF_INET6)
                        return -1;

                    if (ipv6_hdr(skb)->nexthdr != NEXTHDR_TCP)
                        return -1;

                    if (memcmp(&ipv6h->daddr, &((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin6_addr, sizeof(struct in6_addr)))
                        return -1;

                    tcph = (struct tcphdr *)(ipv6h + 1);
                    server_port = ntohs(((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin6_port);
                }
                else if (ip_hdr(skb)->version == 4)
                {
                    iph4 = (struct iphdr *)skb->data;

                    if (g_tcpspd[stream_idx].stream_params.conn_params.server_addr.ss_family != AF_INET)
                        return -1;

                    if (ip_hdr(skb)->protocol != IPPROTO_TCP)
                        return -1;

                    if (iph4->daddr != ((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin_addr.s_addr)
                        return -1;
    
                    tcph = (struct tcphdr *)((uint8_t *)iph4 + (iph4->ihl << 2));
                    server_port = ntohs(((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin_port);
                }

                if (!tcph || (ntohs(tcph->dest) != server_port))
                   return -1;
            }

            return stream_idx;
        }
        /* go over all opened listeners and check if the skb src&dst port is match to one of them */
        /* skb->sk may be null if the socket associated with that socket buffer (skb) is not set yet */
        /* for examle, may happen with tunnel on the rx syn packet */
        else if ((atomic_read(&g_tcpspd[stream_idx].wait_listen_stream_status) == TCPSPD_LISTEN_STATE_DONE) ||
                 (!skb->sk && (NF_INET_LOCAL_IN == hooknum)))
        {
            if (ip_hdr(skb)->version == 6)
            {
                ipv6h = (struct ipv6hdr *)skb->data;

                if(g_tcpspd[stream_idx].stream_params.conn_params.server_addr.ss_family != AF_INET6)
                    return -1;

                if (ipv6_hdr(skb)->nexthdr != NEXTHDR_TCP)
                    return -1;

                if (hooknum == NF_INET_LOCAL_IN)
                {
                    if ((memcmp(&ipv6h->saddr, &((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin6_addr, sizeof(struct in6_addr))) ||
                         memcmp(&ipv6h->daddr, &((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)->sin6_addr, sizeof(struct in6_addr)))
                        return -1;
                }
                else
                {
                    if ((memcmp(&ipv6h->saddr, &((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)->sin6_addr, sizeof(struct in6_addr))) ||
                         memcmp(&ipv6h->daddr, &((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin6_addr, sizeof(struct in6_addr)))
                        return -1;
                }

                tcph = (struct tcphdr *)(ipv6h + 1);
                server_port = ntohs(((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin6_port);
                local_port = ntohs(((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)->sin6_port);
            }
            else if (ip_hdr(skb)->version == 4)
            {
                uint32_t server_ip = ((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin_addr.s_addr;
                uint32_t local_ip = ((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)->sin_addr.s_addr;

                iph4 = (struct iphdr *)skb->data;

                if (g_tcpspd[stream_idx].stream_params.conn_params.server_addr.ss_family != AF_INET)
                    return -1;

                if (ip_hdr(skb)->protocol != IPPROTO_TCP)
                    return -1;

                if ((hooknum == NF_INET_LOCAL_IN && ((server_ip != iph4->saddr) || (local_ip != iph4->daddr))) ||
                    (hooknum == NF_INET_LOCAL_OUT && ((server_ip != iph4->daddr) || (local_ip != iph4->saddr))))
                    return -1;

                tcph = (struct tcphdr *)((uint8_t *)iph4 + (iph4->ihl << 2));
                server_port = ntohs(((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin_port);
                local_port = ntohs(((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)->sin_port);
            }

            if (!tcph)
                return -1;

            if ((hooknum == NF_INET_LOCAL_IN && (server_port == ntohs(tcph->source)) && (local_port == ntohs(tcph->dest))) ||
                (hooknum == NF_INET_LOCAL_OUT && (server_port == ntohs(tcph->dest)) && (local_port == ntohs(tcph->source))))
                return stream_idx;
        }
    }

    /* not found */
    return -1;
}

/* Check if there is a listen stream waiting, if the skb is for the listen stream port create new stream */
static int8_t nf_hook_check_listen_stream(struct sk_buff *skb, uint32_t hooknum)
{
    uint8_t *iph = (uint8_t *)skb->data;
    struct tcphdr *tcph = NULL;
    uint16_t ethertype;
    int8_t stream_idx = -1;
    struct iphdr *iph4;
    struct ipv6hdr *ipv6h;

    /* connect listen port is done only while getting syn packet on rx packet  */
    if (NF_INET_LOCAL_OUT == hooknum)
        return -1;

    if (ip_hdr(skb)->version == 6)
    {
        ethertype = ETH_P_IPV6;

        if (ipv6_hdr(skb)->nexthdr != NEXTHDR_TCP)
            return -1;

        ipv6h = (struct ipv6hdr *)iph;
        tcph = (struct tcphdr *)(ipv6h + 1);
    }
    else if (ip_hdr(skb)->version == 4)
    {
        ethertype = ETH_P_IP;

        if (ip_hdr(skb)->protocol != IPPROTO_TCP)
            return -1;

        iph4 = (struct iphdr *)iph;
        tcph = (struct tcphdr *)((uint8_t *)iph4 + (iph4->ihl << 2)); 
    }

    if (!tcph || !tcph->syn)
        return -1;

    /* go over all streams which in "listen" mode and check if the pkt dst port is belong to one of them
     * if yes, it will update this stream listener with the server port(which we couldn't know till now) 
     * and will moved wait_listen_stream_status from listen state to TCPSPD_LISTEN_STATE_DONE
     */
    for (stream_idx = 0; stream_idx < SPDT_NUM_OF_STREAMS; stream_idx++)
    {
        if (g_tcpspd[stream_idx].state == TCPSPD_STATE_LISTENING &&
           (tcph->dest == tcpspd_sock_mgr_tcp_get_port(&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)) &&
           (atomic_cmpxchg(&g_tcpspd[stream_idx].wait_listen_stream_status, TCPSPD_LISTEN_STATE_ON, TCPSPD_LISTEN_STATE_DONE) == TCPSPD_LISTEN_STATE_ON))
        {
            if (ethertype == ETH_P_IP)
            {
                g_tcpspd[stream_idx].stream_params.conn_params.server_addr.ss_family = AF_INET;
                g_tcpspd[stream_idx].stream_params.conn_params.local_addr.ss_family = AF_INET;
                ((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin_port = tcph->source;
                ((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin_addr.s_addr = iph4->saddr;
                ((struct sockaddr_in *)&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)->sin_addr.s_addr = iph4->daddr;
            }
            else
            {
                g_tcpspd[stream_idx].stream_params.conn_params.server_addr.ss_family = AF_INET6;
                g_tcpspd[stream_idx].stream_params.conn_params.local_addr.ss_family = AF_INET6;
                ((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin6_port = tcph->source;
                memcpy(&((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.server_addr)->sin6_addr, &ipv6h->saddr, sizeof(struct in6_addr));
                memcpy(&((struct sockaddr_in6 *)&g_tcpspd[stream_idx].stream_params.conn_params.local_addr)->sin6_addr, &ipv6h->daddr, sizeof(struct in6_addr));
            }

            return stream_idx;
        }
    }

    /* not found */
    return -1;
}

/* Check valid packet before hijacked */
static int8_t nf_hook_tcp_check_valid(struct sk_buff *skb, uint32_t hooknum)
{
    int8_t stream_idx;

    if (!skb)
        return -1;

    /* Handle our socket only, and only TCP packets (our socket might send ARPs as well) */
    stream_idx = get_stream_idx(skb, hooknum);
    if (stream_idx < 0)
        goto out;

    tc_debug("match stream_idx=%d\n", stream_idx);

    return stream_idx;
out:
    /* nf_hook_check_listen_stream isn't using skb->sk */
    stream_idx = nf_hook_check_listen_stream(skb, hooknum);
    tc_debug("listen match stream_idx=%d\n", stream_idx);

    return stream_idx;
}

extern int tcpspd_engine_packet_rcv(void *buff);

int _tcp_recv(pNBuff_t nbuff, BlogFcArgs_t *fc_args)
{
    tcpspd_engine_packet_rcv(nbuff);

    /* FKB->data needs to be cache invalidated before getting
     * freed, or else it would cause recycled buffer issue */
    nbuff_flushfree(nbuff);

    return 0;
}

static const struct net_device_ops _spdtst_netdev_ops = {
    .ndo_open               = NULL,
    .ndo_stop               = NULL,
    .ndo_start_xmit         = (HardStartXmitFuncP)_tcp_recv,
    .ndo_set_mac_address    = NULL,
    .ndo_do_ioctl           = NULL,
    .ndo_tx_timeout         = NULL,
    .ndo_get_stats          = NULL,
    .ndo_change_mtu         = NULL 
};

static DEFINE_PER_CPU(int, cpu_refcnt);

struct net_device *_spdtst_netdev = 0;

static void __sock_mgr_netdev_setup(struct net_device *dev)
{
    dev->netdev_ops     = &_spdtst_netdev_ops;
    dev->mtu            = 1500;
    dev->pcpu_refcnt    = &cpu_refcnt;
}

static void tcpspeedtest_on_set(uint8_t enabled, uint8_t stream_idx)
{
    tcpspd_engine_set_test_on_off(enabled, stream_idx);
}

static uint8_t spdtst_blog(uint8_t stream_idx, int is_tcp)
{
    union {
        spdtst_bits_t bits;
        uint8_t val;
    } spdtst;

    spdtst.val = 0;
    spdtst.bits.is_tcp = is_tcp; /* Used to distinguish TCP SpeedService from other flavours */
    spdtst.bits.is_hw = STREAM_IS_HWACCEL(stream_idx); /* Used by fcachehw */
    spdtst.bits.is_dir_upload = (g_tcpspd[stream_idx].action == SPDT_DIR_TX); 
    spdtst.bits.stream_idx = stream_idx;

    return spdtst.val;
}

static void _nf_hook_in_tcp(uint8_t stream_idx, struct sk_buff *skb)
{
    tcpspd_engine_hijack_hook_conn_learn(stream_idx, skb->data, 0, 1);
}

static void _nf_hook_out_tcp(uint8_t stream_idx, struct sk_buff *skb)
{
    BlogAction_t action;
    BlogFcArgs_t fcArgs={};
    uint8_t spdtst;

    if (!tcpspd_engine_hijack_hook_conn_learn(stream_idx, skb->data, 1, 0) && skb->sk &&
        skb->sk->sk_state == TCP_ESTABLISHED)
    {
        spdtst = spdtst_blog(stream_idx, 1);

        action = blog_sinit(skb, _spdtst_netdev, TYPE_ETH, 0, BLOG_SPDTST, &fcArgs);
        tc_debug("blog_sinit() action=%d blog=%p\n", action, skb->blog_p);

        if (skb->blog_p)
        {
            skb->blog_p->spdtst = spdtst;
            skb->blog_p->iq_prio = BLOG_IQ_PRIO_HIGH;
        }
    }
}

/* Netfilter IPv4/6 In/Out hooks for TCP */
static unsigned int _nf_hook_in_out_tcp(uint32_t hooknum, struct sk_buff *skb, const struct nf_hook_state *state,
    hijack_tcp_in hijack_tcp_in, hijack_tcp_out hijack_tcp_out)
{
    int rc = NF_ACCEPT;
    int8_t stream_idx;

    /* Discard not valid packets */
    stream_idx = nf_hook_tcp_check_valid(skb, hooknum);
    if (stream_idx < 0)
        return NF_ACCEPT;

    /* learning stream */
    if (!tcpspd_engine_is_sock_learned(stream_idx) && (NF_INET_LOCAL_OUT == hooknum))
    {
        skb_push(skb, ETH_HLEN);
        _nf_hook_out_tcp(stream_idx, skb);
        skb_pull(skb, ETH_HLEN);
    }
    else if (NF_INET_LOCAL_IN == hooknum)
    {
        skb_push(skb, ETH_HLEN);
        _nf_hook_in_tcp(stream_idx, skb);
        skb_pull(skb, ETH_HLEN);
    }

    tc_debug("[%hhu] tcp state:%d, hooknum:%d\n", stream_idx, skb->sk ? skb->sk->sk_state : -1, hooknum);

    if (!tcpspd_engine_is_sock_learned(stream_idx))
    {
        /* remove blog_p to avoid fcache automatic learning during server mode syn\syn_ack */
        if (skb->blog_p)
            blog_skip(skb, blog_skip_reason_ct_tcp_state_ignore);
        return rc;
    }

    /* If we got packet during engine data transfer it mean we need to disconnect or during disconnect in progress */
    /* should be before checking tcpspd_engine_is_state_up because it may change it return value */
    if ((NF_INET_LOCAL_IN == hooknum) && tcpspd_engine_is_state_up(stream_idx))
    {
        if (tcpspd_engine_is_fin_rst(stream_idx,  skb_network_header(skb)))
        {
            if (tcpspd_engine_disconnect(stream_idx, skb_network_header(skb)))
                return NF_DROP;
        }
    }

    /*
     * sniffing stream:
     * 1. before engine is up sniffing save pkt information
     * 2. after disconnected the sniffing fixing seq&ack numbers
     * from/to the linux
     * 
     * should be after checking disconnect because disconnect may set tcpspd_engine_is_state_up value
     */
    if (!tcpspd_engine_is_state_up(stream_idx))
    {
        if (NF_INET_LOCAL_OUT == hooknum)
            rc = hijack_tcp_out(stream_idx, skb_network_header(skb), skb->ip_summed);
        else if (NF_INET_LOCAL_IN == hooknum)
            rc = hijack_tcp_in(stream_idx, skb_network_header(skb));
        if (rc != NF_ACCEPT)
            return rc;
    }

    /*
     * Hijack packet for prtcl sniffing 
     * should be before add_flow checking because it may change its value
     * should be after sniffing function like hijack_tcp_in, because it may trigger other sw to continue
     * and it has to update the sequence first
     */
    if (tcpspd_sock_mgr_get_nf_hook_prtcl(stream_idx))
    {
        int nf_rc;

        if (tcpspd_prtcl_nf_hook(stream_idx, skb, hooknum, &nf_rc))
            return nf_rc;
    }

    /* Delete blog created by while add_flow is zero to avoid wrong learning not by speedtest
       Created blog sent the received packets directly to linux tcp layer skipping ip layer and netfilter hooks */
    if ((NF_INET_LOCAL_IN == hooknum) && !tcpspd_engine_cpu_flow_learn_get(stream_idx))
    {
        if (skb->blog_p)
        {
            tc_debug("[%hhu] blog_skip %px\n", stream_idx, skb->blog_p);
            blog_skip(skb, blog_skip_reason_ct_tcp_state_ignore);
        }
        
        if (tcpspd_engine_is_state_up(stream_idx))
        {
            skb_push(skb, ETH_HLEN);
            tcpspd_engine_packet_rcv(SKBUFF_2_PNBUFF(skb));
            skb_pull(skb, ETH_HLEN);
            return NF_DROP;
        }
    }

    if ((NF_INET_LOCAL_IN == hooknum) && tcpspd_engine_cpu_flow_learn_get(stream_idx) && skb->blog_p)
    {
        BlogAction_t action;
        struct net_device *tmpdev;
        uint8_t l2_hdr[ETH_HLEN] = {};
        uint16_t ethertype = (ip_hdr(skb)->version == 6) ? ETH_P_IPV6 : ETH_P_IP;

        skb->blog_p->spdtst = spdtst_blog(stream_idx, 1);
        skb->blog_p->iq_prio = BLOG_IQ_PRIO_HIGH;
        tc_debug("[%hhu] blog_emit() skb=%px blog=%px\n", stream_idx, skb, skb->blog_p);

        skb_push(skb, ETH_HLEN);
        *(uint16_t *)(l2_hdr + (ETH_ALEN << 1)) = htons(ethertype);
        memcpy(skb->data, l2_hdr, ETH_HLEN);

        tmpdev = skb->dev;
        skb->dev = _spdtst_netdev;
        action = blog_emit(skb, skb->dev, TYPE_ETH, 0, BLOG_SPDTST);
        skb->dev = tmpdev;
        tcpspd_engine_cpu_flow_learn_set(stream_idx, 0);
        tcpspd_engine_packet_rcv(SKBUFF_2_PNBUFF(skb));
        skb_pull(skb, ETH_HLEN);
        return NF_DROP;
    }

    return rc;
}

/* Netfilter IPv4 In/Out hooks for TCP */
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
static unsigned int nf_hook_in_out_tcp(const struct nf_hook_ops *ops, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_tcp(ops->hooknum, skb, state, tcpspd_engine_hijack_tcp_in, tcpspd_engine_hijack_tcp_out);
}

/* Netfilter IPv6 In/Out hooks for TCP */
static unsigned int nf_hook_in_out6_tcp(const struct nf_hook_ops *ops, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_tcp(ops->hooknum, skb, state, tcpspd_engine_hijack_tcp_in6, tcpspd_engine_hijack_tcp_out6);
}
#else
static unsigned int nf_hook_in_out_tcp(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_tcp(*(uint32_t *)priv, skb, state, tcpspd_engine_hijack_tcp_in, tcpspd_engine_hijack_tcp_out);
}

/* Netfilter IPv6 In/Out hooks for TCP */
static unsigned int nf_hook_in_out6_tcp(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_tcp(*(uint32_t *)priv, skb, state, tcpspd_engine_hijack_tcp_in6, tcpspd_engine_hijack_tcp_out6);
}
#endif

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
static unsigned int nf_hook_icmp_in(const struct nf_hook_ops *ops, struct sk_buff *skb, const struct nf_hook_state *state)
#else
static unsigned int nf_hook_icmp_in(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
#endif
{
    struct iphdr *iph;
    struct icmphdr *icmph;

    if (!skb || !skb_network_header(skb))
        return NF_ACCEPT;
    iph = ip_hdr(skb);
    if (iph->protocol != IPPROTO_ICMP)
        return NF_ACCEPT;
    if (skb->len < (skb_network_offset(skb) + (iph->ihl << 2) + sizeof(struct icmphdr)))
        return NF_ACCEPT;
    icmph = (struct icmphdr *)((char *)iph + (iph->ihl << 2));
    if (icmph->type == ICMP_ECHOREPLY)
    {
        if (0 == tcp_engine_ping_reply((void *)iph, ntohs(icmph->un.echo.sequence), ntohs(icmph->un.echo.id)))
        {
            consume_skb(skb);
            return NF_STOLEN;
        }
    }

    return NF_ACCEPT;
}

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
static unsigned int nf_hook_icmp6_in(const struct nf_hook_ops *ops, struct sk_buff *skb, const struct nf_hook_state *state)
#else
static unsigned int nf_hook_icmp6_in(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
#endif
{
    struct ipv6hdr *ipv6h;
    struct icmp6hdr *icmp6h;

    if (!skb || !skb_network_header(skb))
        return NF_ACCEPT;
    ipv6h = ipv6_hdr(skb);
    if (ipv6h->nexthdr != NEXTHDR_ICMP)
        return NF_ACCEPT;
    if (skb->len < (skb_network_offset(skb) + sizeof(struct ipv6hdr) + sizeof(struct icmp6hdr)))
        return NF_ACCEPT;
    icmp6h = (struct icmp6hdr *)((char *)ipv6h + sizeof(struct ipv6hdr));
    if (icmp6h->icmp6_type == ICMPV6_ECHO_REPLY)
    {
        if (0 == tcp_engine_ping_reply((void *)ipv6h, ntohs(icmp6h->icmp6_sequence), ntohs(icmp6h->icmp6_identifier)))
        {
            consume_skb(skb);
            return NF_STOLEN;
        }
    }

    return NF_ACCEPT;
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0))
static uint32_t nf_hks_tcp_priv[] =  {
    NF_INET_LOCAL_OUT,
    NF_INET_LOCAL_IN,
    NF_INET_LOCAL_OUT,
    NF_INET_LOCAL_IN
};
#endif

/* Netfilter declare hooks for TCP */
static struct nf_hook_ops nf_hks_tcp[] = {
    {
        .hook = nf_hook_in_out_tcp,
        .hooknum = NF_INET_LOCAL_OUT,
        .pf = NFPROTO_IPV4,
        .priority = NF_IP_PRI_FIRST,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_tcp_priv[0]
#endif
    }, /* net filter OUT hook options */
    {
        .hook = nf_hook_in_out_tcp,
        .hooknum = NF_INET_LOCAL_IN,
        .pf = NFPROTO_IPV4,
        .priority = NF_IP_PRI_FILTER - 1,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_tcp_priv[1]
#endif
    }, /* net filter IN hook options */
    {
        .hook = nf_hook_in_out6_tcp,
        .hooknum = NF_INET_LOCAL_OUT,
        .pf = NFPROTO_IPV6,
        .priority = NF_IP6_PRI_FIRST,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_tcp_priv[2]
#endif
    }, /* net filter OUT hook options */
    {
        .hook = nf_hook_in_out6_tcp,
        .hooknum = NF_INET_LOCAL_IN,
        .pf = NFPROTO_IPV6,
        .priority = NF_IP6_PRI_FILTER - 1,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_tcp_priv[3]
#endif
    }, /* net filter IN hook options */
};

static struct nf_hook_ops nf_hk_icmp = {
    .hook     = nf_hook_icmp_in,
    .hooknum  = NF_INET_LOCAL_IN,
    .pf       = NFPROTO_IPV4,
    .priority = NF_IP_PRI_FILTER - 1,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
    .owner    = THIS_MODULE
#else
    .priv     = NULL
#endif
};

static struct nf_hook_ops nf_hk_icmp6 = {
    .hook     = nf_hook_icmp6_in,
    .hooknum  = NF_INET_LOCAL_IN,
    .pf       = NFPROTO_IPV6,
    .priority = NF_IP6_PRI_FILTER - 1,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
    .owner    = THIS_MODULE
#else
    .priv     = NULL
#endif
};

#ifdef CONFIG_BCM_XRDP
/* Netfilter IPv4/6 In/Out hooks for UDP */
static int _nf_hook_in_out_udp_create_blog(struct sk_buff *skb, uint8_t stream_idx, int is_v6)
{
    BlogAction_t action;
    struct udphdr *uh = udp_hdr(skb);
    int udp_len;
    __wsum csum;
    BlogFcArgs_t fc_args={};

    /* Recalculate UDP checksum */
    skb->ip_summed = CHECKSUM_NONE;
    if (is_v6)
    {
        struct ipv6hdr *ipv6h = ipv6_hdr(skb);
        int cs_base_buf_len;

        udp_len = skb->len - ETH_HLEN - sizeof(struct ipv6hdr);
        uh->check = 0;
        cs_base_buf_len = udp_len - ETH_HLEN - sizeof(struct ipv6hdr);
        if (cs_base_buf_len < 0)
            cs_base_buf_len = udp_len;
        csum = csum_partial(skb_transport_header(skb), cs_base_buf_len, 0);

        uh->check = csum_ipv6_magic(&ipv6h->saddr, &ipv6h->daddr, udp_len, IPPROTO_UDP, csum);
        
        tc_debug("Calculated checksum for len %d = 0x%x, src_addr = %pI6, dst_addr = %pI6, skb_len = %d\n",
            udp_len, htons(uh->check), &(ipv6h->saddr), &(ipv6h->daddr), skb->len);
    }
    else
    {
        struct iphdr *iph = ip_hdr(skb);

        uh->check = 0;
        udp_len = skb->len - ETH_HLEN - sizeof(struct iphdr);
        csum = csum_partial(skb_network_header(skb), skb->len - ETH_HLEN, 0);
        uh->check = csum_tcpudp_magic(iph->saddr, iph->daddr, udp_len, IPPROTO_UDP, csum);

        tc_debug("Calculated checksum for len %d = 0x%x, src_addr = %pI4, dst_addr = %pI4, skb->len = %d\n",
            udp_len, htons(uh->check), &(iph->saddr), &(iph->daddr), skb->len);
    }
    if (uh->check == 0)
        uh->check = CSUM_MANGLED_0;
    skb->ip_summed = CHECKSUM_UNNECESSARY;

    action = blog_sinit(skb, _spdtst_netdev, TYPE_ETH, 0, BLOG_SPDTST, &fc_args);
    tc_debug("blog_sinit() action=%d blog=%px\n", action, skb->blog_p);
    if (skb->blog_p)
    {
        skb->blog_p->iq_prio = BLOG_IQ_PRIO_HIGH;
    }

    return 0;
}

static int _nf_hook_in_out_udp_set_ref_pkt(struct sk_buff *skb, uint8_t stream_idx, int is_v6)
{
    rdpa_spdtest_ref_pkt_t ref_pkt;
    bdmf_object_handle bdmf_udpspdtest_obj_h;
    struct udphdr *uh = udp_hdr(skb);
    uint16_t payload_offset = sizeof(struct udphdr) + ETH_HLEN;
    int udp_len;
    __wsum csum;
    int rc;

    /* Propagate the UDP reference packet from skb->data */
    rc = rdpa_udpspdtest_get(&bdmf_udpspdtest_obj_h);
    if (rc)
    {
        tc_err("Could not retrieve udpspdtest object, rc = %d\n", rc);
        return -1;
    }
    
    /* Recalculate UDP checksum */
    skb->ip_summed = CHECKSUM_NONE;
    if (is_v6)
    {
        struct ipv6hdr *ipv6h = ipv6_hdr(skb);
        int cs_base_buf_len;

        payload_offset += sizeof(struct ipv6hdr);
        udp_len = skb->len - ETH_HLEN - sizeof(struct ipv6hdr);
        uh->check = 0;
        cs_base_buf_len = udp_len - ETH_HLEN - sizeof(struct ipv6hdr);
        if (cs_base_buf_len < 0)
            cs_base_buf_len = udp_len;
        csum = csum_partial(skb_transport_header(skb), cs_base_buf_len, 0);

        uh->check = csum_ipv6_magic(&ipv6h->saddr, &ipv6h->daddr, udp_len, IPPROTO_UDP, csum);
        
        tc_debug("Calculated checksum for len %d = 0x%x, src_addr = %pI6, dst_addr = %pI6, skb_len = %d\n",
            udp_len, htons(uh->check), &(ipv6h->saddr), &(ipv6h->daddr), skb->len);
    }
    else
    {
        struct iphdr *iph = ip_hdr(skb);

        payload_offset += sizeof(struct iphdr);
        uh->check = 0;
        udp_len = skb->len - ETH_HLEN - sizeof(struct iphdr);
        csum = csum_partial(skb_network_header(skb), skb->len - ETH_HLEN, 0);
        uh->check = csum_tcpudp_magic(iph->saddr, iph->daddr, udp_len, IPPROTO_UDP, csum);

        tc_debug("Calculated checksum for len %d = 0x%x, src_addr = %pI4, dst_addr = %pI4, skb->len = %d\n",
            udp_len, htons(uh->check), &(iph->saddr), &(iph->daddr), skb->len);
    }
    if (uh->check == 0)
        uh->check = CSUM_MANGLED_0;
    skb->ip_summed = CHECKSUM_UNNECESSARY;

    ref_pkt.data = skb->data;
    ref_pkt.size = skb->len;
    ref_pkt.udp.payload_offset = payload_offset;

    rc = rdpa_udpspdtest_ref_pkt_set(bdmf_udpspdtest_obj_h, stream_idx, &ref_pkt);
    bdmf_put(bdmf_udpspdtest_obj_h);
    if (rc)
    {
        print_hex_dump(KERN_INFO, "Could not set reference packet: ", DUMP_PREFIX_NONE, 16, 1, ref_pkt.data, ref_pkt.size, true);
        return -1;
    }
    return 0;
}
#endif

static int nf_hook_check_udp_server_stream(struct sk_buff *skb, uint32_t hooknum)
{
    int stream_idx;
    struct udphdr *uh = udp_hdr(skb);

    if (!skb->blog_p) /* if no blog cannot blog emit */
        return -1;

    for (stream_idx = 0; stream_idx < SPDT_NUM_OF_STREAMS && g_tcpspd[stream_idx].srv_socket; stream_idx++)
    {
        if (g_tcpspd[stream_idx].state == TCPSPD_STATE_LISTENING
            && uh->dest == tcpspd_sock_mgr_tcp_get_port(&g_tcpspd[stream_idx].stream_params.conn_params.local_addr))
        {
            g_tcpspd[stream_idx].state = TCPSPD_STATE_RUNNING;
            return stream_idx;
        }
    }
    return -1;
}

static int8_t nf_hook_udp_check_valid(struct sk_buff *skb, uint32_t hooknum, int is_v6)
{
    int8_t stream_idx= -1;

    if (!skb) 
        goto out;

#ifdef CONFIG_BCM_XRDP
    {
        int i;

        if (hooknum == NF_INET_LOCAL_IN && g_tcpspd[0].srv_socket && !skb->sk)
            return nf_hook_check_udp_server_stream(skb, hooknum);

        if (!skb->sk)
            goto out;

        /* Verify that this is actually a UDP packet.
         * Tunnels may inherit the sk, but have a different protocol (e.g. IPPROTO_IPIP)
         */
        if (is_v6)
        {
            if (ipv6_hdr(skb)->nexthdr != IPPROTO_UDP)
                goto out;
        }
        else
        {
            if (ip_hdr(skb)->protocol != IPPROTO_UDP)
                goto out;
        }

        for(i = 0; i < SPDT_NUM_OF_STREAMS; i++)
        {
            if ((g_tcpspd[i].state != TCPSPD_STATE_FREE) && g_tcpspd[i].sk == skb->sk)
            {
                stream_idx = i;
                break;
            }
        }

        /* Filter out tunnel outer packets by checking UDP ports.
         * The encapsulation flag is unreliable.
         * We need to do this AFTER finding the stream_idx so we can check
         * if the ports match the expected test ports for this stream.
         */
        if (stream_idx >= 0)
        {
            struct udphdr *uh = udp_hdr(skb);
            uint16_t sport = ntohs(uh->source);
            uint16_t dport = ntohs(uh->dest);
            uint16_t local_port = ntohs(tcpspd_sock_mgr_tcp_get_port(&g_tcpspd[stream_idx].stream_params.conn_params.local_addr));
            uint16_t server_port = ntohs(tcpspd_sock_mgr_tcp_get_port(&g_tcpspd[stream_idx].stream_params.conn_params.server_addr));

            if ((hooknum == NF_INET_LOCAL_OUT && (sport != local_port || dport != server_port))
                || (hooknum == NF_INET_LOCAL_IN && (sport != server_port || dport != local_port )))
            {
                stream_idx = -1;
                goto out;
            }
        }
    }
#endif

    tc_debug("match stream_idx=%d\n", stream_idx);

out:
    return stream_idx;
}

/* Netfilter IPv4/6 In/Out hooks for UDP */
static unsigned int _nf_hook_in_out_udp(uint32_t hooknum, struct sk_buff *skb, const struct nf_hook_state *state, int is_v6)
{
    int8_t stream_idx;

    /* Discard not valid packets */
    stream_idx = nf_hook_udp_check_valid(skb, hooknum, is_v6);
    if (stream_idx < 0)
        return NF_ACCEPT;

    if (hooknum == NF_INET_LOCAL_IN)
    {
#ifdef CONFIG_BCM_XRDP
        if (skb->blog_p)
        {
            if (!g_tcpspd[stream_idx].emitted)
            {
                BlogAction_t action;
                struct net_device *tmpdev;

                /* Call blog_emit. This will create an rx flow for speedtest. */
                skb->blog_p->spdtst = spdtst_blog(stream_idx, 0);
                skb->blog_p->iq_prio = BLOG_IQ_PRIO_HIGH;
                tmpdev = skb->dev;
                skb->dev = _spdtst_netdev;
                action = blog_emit(skb, skb->dev, TYPE_IP, 0, BLOG_SPDTST);
                skb->dev = tmpdev;
                g_tcpspd[stream_idx].emitted = 1;
            }
        }
#endif
        return NF_ACCEPT;
    }

    /* NF_INET_LOCAL_OUT */
    if (!g_tcpspd[stream_idx].sinitted)
    {
        /*
         * Flow creation: Create blog for flow establishment.
         *
         * Check if CT exists and is confirmed before creating blog.
         * If CT is unconfirmed, skip blog creation to avoid blog being destroyed
         * by blog_skip(). Next packet will retry when CT is confirmed.
         *
         * This handles both tunnel and non-tunnel cases.
         */
        enum ip_conntrack_info ctinfo;
        struct nf_conn *ct;

        ct = nf_ct_get(skb, &ctinfo);
        /* Skip blog creation if CT exists but is not confirmed */
        if (ct && !nf_ct_is_confirmed(ct))
        {
            /* CT not confirmed yet, blog would be destroyed. Wait for next packet. */
            return NF_ACCEPT;
        }

        skb_push(skb, ETH_HLEN);
        /* At this point L2 could be empty. Fill int the host MAC */
        if (tcpspd_engine_hijack_hook_conn_learn(stream_idx, skb->data, 0, 0))
        {
            skb_pull(skb, ETH_HLEN);
            return NF_ACCEPT;
        }

        /*
         * Initiaze the packet and call blog_sinit. This will trigger the creation
         * of an OUTER flow in tunnel case (and create the tunnel object, 4gen).
         * blog_emit is called later in the network driver.
         */
        _nf_hook_in_out_udp_create_blog(skb, stream_idx, is_v6);
        skb_pull(skb, ETH_HLEN);
        if (skb->blog_p)
        {
            skb->blog_p->spdtst = spdtst_blog(stream_idx, 0);
            skb->blog_p->iq_prio = BLOG_IQ_PRIO_HIGH;
            /* Flow will be created by blog_emit in network driver */
            g_tcpspd[stream_idx].sinitted = 1;
        }
        return NF_ACCEPT;
    }

    /* dir is set only after start was called */
    if (g_tcpspd[stream_idx].stream_params.dir == SPDT_DIR_NONE)
    {
        return NF_ACCEPT;
    }

    if (!g_tcpspd[stream_idx].refpkt)
    {
        skb_push(skb, ETH_HLEN);
        /* At this point L2 could be empty. Fill int the host MAC */
        if (tcpspd_engine_hijack_hook_conn_learn(stream_idx, skb->data, 0, 0))
        {
            skb_pull(skb, ETH_HLEN);
            return NF_ACCEPT;
        }

        g_tcpspd[stream_idx].refpkt = 1;
#ifdef CONFIG_BCM_XRDP
        if (_nf_hook_in_out_udp_set_ref_pkt(skb, stream_idx, is_v6))
        {
            skb_pull(skb, ETH_HLEN);
            return NF_ACCEPT;
        }
#endif
        skb_pull(skb, ETH_HLEN);
#ifdef CONFIG_BCM_XRDP
        if (skb->sk)
        {
            uint32_t so_mark;
            int rc;
            bdmf_object_handle udpspdt_obj;
            rdpa_udpspdtest_cfg_t udpspdtest_cfg = {};

            rc = rdpa_udpspdtest_get(&udpspdt_obj);
            if (rc)
                return NF_ACCEPT;
        
            rc = rdpa_udpspdtest_cfg_get(udpspdt_obj, stream_idx, &udpspdtest_cfg);
            bdmf_put(udpspdt_obj);
            if (rc)
                return NF_ACCEPT;

            switch (udpspdtest_cfg.proto)
            {
            case rdpa_udpspdtest_proto_iperf3:
                skb->recycle_and_rnr_flags |= SKB_RNR_UDPSPDT_IPERF3;
                so_mark = RDPA_UDPSPDTEST_SO_MARK_IPERF3;
                break;
            case rdpa_udpspdtest_proto_basic:
                skb->recycle_and_rnr_flags |= SKB_RNR_UDPSPDT_BASIC;
                so_mark = RDPA_UDPSPDTEST_SO_MARK_BASIC;
                break;
            default:
                return NF_ACCEPT;
            }

            so_mark += stream_idx;
            skbuff_bcm_ext_spdt_set(skb, so_mark, so_mark);
        }
#endif
    }

    return NF_ACCEPT;
}

/* Netfilter IPv4 In/Out hooks for UDP */
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
static unsigned int nf_hook_in_out_udp(const struct nf_hook_ops *ops, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_udp(ops->hooknum, skb, state, 0);
}
/* Netfilter IPv6 In/Out hooks for UDP */
static unsigned int nf_hook_in_out6_udp(const struct nf_hook_ops *ops, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_udp(ops->hooknum, skb, state, 1);
}
#else
static unsigned int nf_hook_in_out_udp(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_udp(*(uint32_t *)priv, skb, state, 0);
}
/* Netfilter IPv6 In/Out hooks for UDP */
static unsigned int nf_hook_in_out6_udp(void *priv, struct sk_buff *skb, const struct nf_hook_state *state)
{
    return _nf_hook_in_out_udp(*(uint32_t *)priv, skb, state, 1);
}
#endif

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,19,0))
static uint32_t nf_hks_udp_priv[] =  {
    NF_INET_LOCAL_OUT,
    NF_INET_LOCAL_IN,
    NF_INET_LOCAL_OUT,
    NF_INET_LOCAL_IN
};
#endif

/* Netfilter declare hooks for UDP */
static struct nf_hook_ops nf_hks_udp[] = {
    {
        .hook = nf_hook_in_out_udp,
        .hooknum = NF_INET_LOCAL_OUT,
        .pf = NFPROTO_IPV4,
        .priority = NF_IP_PRI_LAST,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_udp_priv[0]
#endif
    }, /* net filter OUT hook options */
    {
        .hook = nf_hook_in_out_udp,
        .hooknum = NF_INET_LOCAL_IN,
        .pf = NFPROTO_IPV4,
        .priority = NF_IP_PRI_LAST,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_udp_priv[1]
#endif
    }, /* net filter IN hook options */
    {
        .hook = nf_hook_in_out6_udp,
        .hooknum = NF_INET_LOCAL_OUT,
        .pf = NFPROTO_IPV6,
        .priority = NF_IP6_PRI_LAST,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_udp_priv[2]
#endif
    }, /* net filter OUT hook options */
    {
        .hook = nf_hook_in_out6_udp,
        .hooknum = NF_INET_LOCAL_IN,
        .pf = NFPROTO_IPV6,
        .priority = NF_IP6_PRI_LAST,
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        .owner = THIS_MODULE
#else
        .priv = (void *)&nf_hks_udp_priv[3]
#endif
    }, /* net filter IN hook options */
};

int udpspd_sock_mgr_init(void)
{
    int i;

    /* Register nf hooks */
    for (i = 0; i < sizeof(nf_hks_udp) / sizeof(struct nf_hook_ops); i++)
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        nf_register_hook(&nf_hks_udp[i]);
#else
        /* Inherit the network namespace from the userspace app. */
        nf_register_net_hook(current->nsproxy->net_ns, &nf_hks_udp[i]);
#endif
    return 0;
}

int udpspd_sock_mgr_uninit(void)
{
    int i;

    /* Register nf hooks */
    for (i = 0; i < sizeof(nf_hks_udp) / sizeof(struct nf_hook_ops); i++)
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        nf_unregister_hook(&nf_hks_udp[i]);
#else
        /* Inherit the network namespace from the userspace app. */
        nf_unregister_net_hook(current->nsproxy->net_ns, &nf_hks_udp[i]);
#endif
    return 0;
}

static int tcpspd_sock_mgr_hook_init(void)
{
    int i;

    /* Register nf hooks */
    for (i = 0; i < sizeof(nf_hks_tcp) / sizeof(struct nf_hook_ops); i++)
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        nf_register_hook(&nf_hks_tcp[i]);
#else
        /* Inherit the network namespace from the userspace app. */
        nf_register_net_hook(current->nsproxy->net_ns, &nf_hks_tcp[i]);
#endif
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
    nf_register_hook(&nf_hk_icmp);
    nf_register_hook(&nf_hk_icmp6);
#else
    nf_register_net_hook(current->nsproxy->net_ns, &nf_hk_icmp);
    nf_register_net_hook(current->nsproxy->net_ns, &nf_hk_icmp6);
#endif
    return 0;
}

/* tcpspd_sock_mgr_set_tcp_info_to_tcp_engine is reading tcp_get_info socket
 * and set the relevant parameters like mss, rtt, rwnd, txscale, and peer into tcpspd_engine */
int tcpspd_sock_mgr_set_tcp_info_to_tcp_engine(uint8_t stream_idx, struct socket *sock)
{
    int rc;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,20,0))
    int option;
#endif
    struct tcp_info sock_tcpinfo;
    struct sock *sk;

    rc = tcpspd_engine_is_sock_learned(stream_idx);
    if (!rc)
    {
        tc_err("[%hhu] Failed to learn connection.\n", stream_idx);
        return -1;
    }

    if (!sock)
        return -1;

    sk = sock->sk;

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,20,0))
    option = sizeof(struct tcp_info);  
    rc = kernel_getsockopt(sock, SOL_TCP, TCP_INFO, (char *)&sock_tcpinfo, &option);
    if (rc < 0)
    {
        return rc;
    }
#else
    bcm_tcp_get_info(sk, &sock_tcpinfo);
#endif

    if (sock_tcpinfo.tcpi_options & TCPI_OPT_SACK)
    	tcpspd_engine_set_sack(stream_idx);

    tcpspd_engine_set_mss(stream_idx, sock_tcpinfo.tcpi_snd_mss, sock_tcpinfo.tcpi_advmss);
    tcpspd_engine_set_rtt(stream_idx, sock_tcpinfo.tcpi_rtt);

    rc = tcpspd_engine_set_rwnd(stream_idx, conn_config_tcpspd.rwnd_bytes, sock_tcpinfo.tcpi_rtt, sock_tcpinfo.tcpi_rcv_wscale, conn_config_tcpspd.bandwidth_Mbps);
        if (rc)
            return -1;

    if (g_tcpspd[stream_idx].action == SPDT_DIR_TX)
    {
        rc = tcpspd_engine_set_cwnd(stream_idx, conn_config_tcpspd.cwnd_initial_mss, conn_config_tcpspd.cwnd_max_mss, conn_config_tcpspd.bandwidth_Mbps);
        if (rc)
            return -1;
    }
    tcpspd_engine_set_txwscale(stream_idx, sock_tcpinfo.tcpi_snd_wscale);
    tcpspd_engine_set_peer(stream_idx, sock_tcpinfo.tcpi_snd_wnd);

    return 0;
}

static bool tcpspd_sock_mgr_sk_state_wait(struct sock *sk)
{
    if ((sk->sk_state == TCP_FIN_WAIT1) ||
        (sk->sk_state == TCP_FIN_WAIT2) ||
        (sk->sk_state == TCP_TIME_WAIT) ||
        (sk->sk_state == TCP_CLOSE_WAIT) ||
        (sk->sk_state == TCP_LAST_ACK) ||
        (sk->sk_state == TCP_CLOSING))
        return true;
    return false;
}

static void tcpspd_sock_mgr_free_socket(uint8_t stream_idx, struct socket *sock)
{
    int streams, i;

    /* in case tcp socket didn't finish correctly send mount of tcp reset */
    if (sock && sock->sk && (tcpspd_sock_mgr_sk_state_wait(sock->sk)))
    {
        for (i = 0; i < NUM_RST_PKTS; i++)
        {
            bcm_tcp_send_active_reset(sock->sk, gfp_any());
        }
        tc_debug("[%hhu] sk_state %d, sending tcp rst\n", stream_idx, sock->sk->sk_state);
    }

    /* sk_state enum start with 1, using '0' for bad sk_state */
    if (sock->sk && (sock->sk->sk_state > 0) && (sock->sk->sk_state < TCP_MAX_STATES))
        g_tcpspd[stream_idx].tcp_disconnect_stats[sock->sk->sk_state]++;
    else
    {
        tc_err("[%hhu] sk_state status is invalid %d\n", stream_idx, sock->sk->sk_state);
        g_tcpspd[stream_idx].tcp_disconnect_stats[0]++;
    }

    /* Kernel Socket release */
    sock_release(sock);
    g_tcpspd[stream_idx].srv_socket = NULL;
    atomic_set(&g_tcpspd[stream_idx].wait_listen_stream_status, TCPSPD_LISTEN_STATE_OFF);

    streams = atomic_dec_return(&hook_ref);
    if (streams == 0)
    {
        /* Unregister netfilter hooks */
        tc_debug("Unregister netfilter hooks\n");

        for (i = 0; i < sizeof(nf_hks_tcp) / sizeof(struct nf_hook_ops); i++)
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
            nf_unregister_hook(&nf_hks_tcp[i]);
#else
            /* Inherit the network namespace from the userspace app. */
            nf_unregister_net_hook(current->nsproxy->net_ns, &nf_hks_tcp[i]);
#endif
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,19,0))
        nf_unregister_hook(&nf_hk_icmp);
        nf_unregister_hook(&nf_hk_icmp6);
#else
        nf_unregister_net_hook(current->nsproxy->net_ns, &nf_hk_icmp);
        nf_unregister_net_hook(current->nsproxy->net_ns, &nf_hk_icmp6);
#endif
    }
}

static void tcpspd_sock_work_handler(struct work_struct *work)
{
    struct sock *sk;
    struct socket *sock;
    struct sock_mgr_work_data *stream_work_data =
        container_of(work, struct sock_mgr_work_data, work.work);

    sock = stream_work_data->sock;
    if (sock)
    {
        sk = sock->sk;
        if (sk && (tcpspd_sock_mgr_sk_state_wait(sk)) && (stream_work_data->iteration++ < WQ_RETRIES))
        {
            schedule_delayed_work(&stream_work_data->work, msecs_to_jiffies(WQ_DELAY_MSEC));
            return;
        }
        tcpspd_sock_mgr_free_socket(stream_work_data->stream_idx, sock);
    }
    stream_work_data->sock = NULL;
    atomic_set(&stream_work_data->running, 0);
}

int tcpspd_sock_mgr_is_stream_avail(uint8_t stream_idx)
{
    int i;
    int num_loops = SOCKET_START_DELAY_MSEC/WAIT_MSEC;

    /* wait for ending of the previous usage of this stream id */
    for (i = 0; atomic_read(&stream_delay_work[stream_idx]->running) && (i < num_loops); i++)
    {
        mdelay(WAIT_MSEC);
    }
    if (i >= num_loops)
    {
        tc_err("[%hhu] stream free stuck in connection free\n", stream_idx);
        return -1;
    }

    return 0;
}

/* Socket Connect to Server */
int tcpspd_sock_mgr_connect(uint8_t stream_idx, struct socket **sock, spdt_conn_params_t *params)
{
    int option, rc;
    int streams;
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
    struct sock *sk;
#endif

    rc = tcpspd_engine_stream_init(stream_idx);
    if (rc < 0)
    {
        tc_err("[%hhu] tcpspd_engine_stream_init() Failure rc %d\n", stream_idx, rc);
        return -1;
    }

    streams = atomic_inc_return(&hook_ref);
    if (streams == 1)
        tcpspd_sock_mgr_hook_init();

    streams = atomic_inc_return(&connected_streams);
    if (streams == 1)
        tcpspeedtest_on_set(1, stream_idx);

    /* Create Kernel Socket */
    rc = sock_create(params->server_addr.ss_family, SOCK_STREAM, IPPROTO_TCP, sock);
    if (rc)
    {
        tc_err("[%hhu] Failed to create kernel socket\n", stream_idx);
        goto rel_sock;
    }

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,20,0))
    /* Configure Socket options */
    option = 1;
    rc = kernel_setsockopt(*sock, SOL_SOCKET, SO_REUSEADDR, (char *)&option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() SO_REUSEADDR Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = params->priority;
    rc = kernel_setsockopt(*sock, SOL_SOCKET, SO_MARK, (char *)&option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() SO_MARK Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = 1;
    rc = kernel_setsockopt(*sock, SOL_TCP, TCP_NODELAY, (char *) &option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() TCP_NODELAY Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = 0;
    rc = kernel_setsockopt(*sock, SOL_SOCKET, SO_TIMESTAMP, (char *) &option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() SO_TIMESTAMP Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = (params->server_addr.ss_family == AF_INET ? TCP_MAX_MSS : TCP_MAX_MSS - 20);
    rc = kernel_setsockopt(*sock, IPPROTO_TCP, TCP_MAXSEG, (char *)&option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() TCP_MAXSEG Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }
#else
    sk = (*sock)->sk;
    sock_set_reuseaddr(sk);

    tcp_sock_set_nodelay(sk);

    sock_reset_flag(sk, SOCK_RCVTSTAMP);
    sock_reset_flag(sk, SOCK_RCVTSTAMPNS);

    tcp_sk(sk)->rx_opt.user_mss = 
		(params->server_addr.ss_family == AF_INET ? TCP_MAX_MSS : TCP_MAX_MSS - 20);
 
#endif
    if (params->tos)
    {
        option = params->tos;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,20,0))
        if (params->server_addr.ss_family == AF_INET)
        {
            rc = kernel_setsockopt(*sock, IPPROTO_IP, IP_TOS, (char *)&option, sizeof(option));
            if (rc < 0)
            {
                tc_err("[%hhu] kernel_setsockopt() IP_TOS Failure tos:%u, rc:%d\n", stream_idx, params->tos, rc);
                goto rel_sock;
            }
        }
        else
        {
            rc = kernel_setsockopt(*sock, IPPROTO_IPV6, IPV6_TCLASS, (char *)&option, sizeof(option));
            if (rc < 0)
            {
                tc_err("[%hhu] kernel_setsockopt() IPV6_TCLASS Failure tos:%u, rc:%d\n", stream_idx, params->tos, rc);
                goto rel_sock;
            }
        }
#else
        if (params->server_addr.ss_family == AF_INET)
        {
            struct inet_sock *inet = inet_sk(sk);
            if (sk->sk_type == SOCK_STREAM) {
                option &= ~INET_ECN_MASK;
                option |= inet->tos & INET_ECN_MASK;
            }
            if (inet->tos != option) {
                inet->tos = option;
                sk->sk_priority = rt_tos2priority(option);
                sk_dst_reset(sk);
            }
        }
        else
        {
            struct ipv6_pinfo *np = inet6_sk(sk);
            np->tclass = (option != -1) ? option : 0;
        }
#endif
    }
 
    tc_debug("[%hhu] tcpspdtest: local socket created\n", stream_idx);

    /* Bind to local address */
    if (params->local_addr.ss_family)
    {
#if (LINUX_VERSION_CODE < KERNEL_VERSION(6,19,0))
        rc = kernel_bind(*sock, (struct sockaddr *)&params->local_addr, sizeof(params->local_addr));
#else
        rc = kernel_bind(*sock, (struct sockaddr_unsized *)&params->local_addr, sizeof(params->local_addr));
#endif
        if (rc < 0)
        {
            tc_err("[%hhu] kernel_bind() Failure, rc:%d\n", stream_idx, rc);
            goto rel_sock;
        }
        tc_debug("[%hhu] tcpspdtest: bound local socket to %pIScp\n", stream_idx, (struct sockaddr *)&params->local_addr);
    }

    rc = kernel_connect(*sock, (struct sockaddr *)&params->server_addr, sizeof(params->server_addr), 0);
    if (rc < 0)
    {
        tc_err("[%hhu] Connect to server:%pISpc Failed ,rc:%d\n", stream_idx, &params->server_addr, rc);
        goto rel_sock;
    }

    if ((*sock)->sk)
    {
        struct dst_entry *dst = __sk_dst_get((*sock)->sk);
        g_tcpspd[stream_idx].host_dev = dst ? dst->dev : NULL;
        bcm_dev_hold(g_tcpspd[stream_idx].host_dev);
    }

    rc = tcpspd_engine_is_sock_learned(stream_idx);
    if (!rc)
    {
        tc_err("[%hhu] Failed to learn connection.\n", stream_idx);
        return -1;
    }

    return 0;

rel_sock:
    tcpspd_sock_mgr_release(stream_idx, *sock);
    *sock = NULL;
    return -1;
}

/* stream initialization and sniffing
 * if sock is exist configure user space listening socket with missing configurations
 * otherwise create new listening socket which managed by the driver
 *  */
int tcpspd_sock_mgr_listen(uint8_t stream_idx, struct socket **sock, spdt_conn_params_t *params)
{
    int rc, listen_idx;
    int streams;
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,20,0))
    int option;
#endif
#if (LINUX_VERSION_CODE >= KERNEL_VERSION(4,20,0))
    struct sock *sk;
#endif

    rc = tcpspd_engine_stream_init(stream_idx);
    if (rc < 0)
    {
        tc_err("[%hhu] tcpspd_engine_stream_init() Failure rc %d\n", stream_idx, rc);
        return -1;
    }

    streams = atomic_inc_return(&hook_ref);
    if (streams == 1)
        tcpspd_sock_mgr_hook_init();

    streams = atomic_inc_return(&connected_streams);
    if (streams == 1)
        tcpspeedtest_on_set(1, stream_idx);

    if (*sock)
    {
#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,20,0))
        option = (params->local_addr.ss_family == AF_INET ? TCP_MAX_MSS : TCP_MAX_MSS - 20);
        rc = kernel_setsockopt(*sock, IPPROTO_TCP, TCP_MAXSEG, (char *)&option, sizeof(option));
        if (rc < 0)
        {
            tc_err("[%hhu] kernel_setsockopt() TCP_MAXSEG Failure, rc:%d\n", stream_idx, rc);
            return -1;
        }
#else
        sk = (*sock)->sk;
        if (!sk)
        {
            tc_err("[%hhu] sock %px sk is NULL\n", stream_idx, *sock);
            return -1;
        }

        tcp_sk(sk)->rx_opt.user_mss = 
            (params->local_addr.ss_family == AF_INET ? TCP_MAX_MSS : TCP_MAX_MSS - 20);
#endif
        return 0;
    }

    for (listen_idx = 0; listen_idx < SPDT_NUM_OF_LISTENERS; listen_idx++)
    {
        if (tcp_listener[listen_idx].ref && 
           (tcpspd_sock_mgr_tcp_get_port(&g_tcpspd[stream_idx].stream_params.conn_params.local_addr) == tcp_listener[listen_idx].port))
        {
            tcp_listener[listen_idx].ref++;
            tc_debug("[%u]found listener with port %u\n", stream_idx, ntohs(tcp_listener[listen_idx].port));
            return 0;
        }
    }


    for (listen_idx = 0; listen_idx < SPDT_NUM_OF_LISTENERS; listen_idx++)
    {
        if (tcp_listener[listen_idx].ref == 0)
        {
            sock = &tcp_listener[listen_idx].listen_sock;
            break;
        }
    }

    if (!sock)
    {
        tc_err("[%u]out of listeners memory\n", stream_idx);
        return -1;
    }

    /* Create Kernel Socket */
    rc = sock_create(params->local_addr.ss_family, SOCK_STREAM, IPPROTO_TCP, sock);
    if (rc)
    {
        tc_err("[%hhu] Failed to create kernel socket\n", stream_idx);
        goto rel_sock;
    }

#if (LINUX_VERSION_CODE < KERNEL_VERSION(4,20,0))
    /* Configure Socket options */
    option = 1;
    rc = kernel_setsockopt(*sock, SOL_SOCKET, SO_REUSEADDR, (char *)&option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() SO_REUSEADDR Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = params->priority;
    rc = kernel_setsockopt(*sock, SOL_SOCKET, SO_MARK, (char *)&option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() SO_MARK Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = 1;
    rc = kernel_setsockopt(*sock, SOL_TCP, TCP_NODELAY, (char *) &option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() TCP_NODELAY Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = 0;
    rc = kernel_setsockopt(*sock, SOL_SOCKET, SO_TIMESTAMP, (char *) &option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() SO_TIMESTAMP Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    option = (params->server_addr.ss_family == AF_INET ? TCP_MAX_MSS : TCP_MAX_MSS - 20);
    rc = kernel_setsockopt(*sock, IPPROTO_TCP, TCP_MAXSEG, (char *)&option, sizeof(option));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_setsockopt() TCP_MAXSEG Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }
#else
    sk = (*sock)->sk;
    sock_set_reuseaddr(sk);

    tcp_sock_set_nodelay(sk);

    sock_reset_flag(sk, SOCK_RCVTSTAMP);
    sock_reset_flag(sk, SOCK_RCVTSTAMPNS);

    tcp_sk(sk)->rx_opt.user_mss = 
		(params->server_addr.ss_family == AF_INET ? TCP_MAX_MSS : TCP_MAX_MSS - 20);
    sk->sk_ipv6only = 0; /* set option for ipv4 and ipv6 */
#endif

    /* Bind to local address */
    rc = kernel_bind(*sock, (struct sockaddr *)&params->local_addr, sizeof(params->local_addr));
    if (rc < 0)
    {
        tc_err("[%hhu] kernel_bind() Failure, rc:%d\n", stream_idx, rc);
        goto rel_sock;
    }

    tc_info("[%hhu] tcpspdtest: bound local socket to %pIScp\n", stream_idx, (struct sockaddr *)&params->local_addr);

    rc = kernel_listen(*sock, SPDT_NUM_OF_STREAMS*2);
    if (rc < 0)
    {
        tc_err("[%hhu] Listen to server:%pISpc Failed ,rc:%d\n", stream_idx, &params->local_addr, rc);
        goto rel_sock;
    }

    tcp_listener[listen_idx].port = tcpspd_sock_mgr_tcp_get_port(&g_tcpspd[stream_idx].stream_params.conn_params.local_addr);
    tcp_listener[listen_idx].ref++;

    return 0;

rel_sock:
    if (*sock)
    {
        sock_release(*sock);
        *sock = NULL;
    }

    return -1;
}

/* tcpspd_sock_mgr_accept
 * accept new connection + find the stream which match to the created socket
 * if listen_sock exist use it as listening socketwhicle calling accept
 * otherwise search for the listening socket at driver managment listening array using params->local_addr
 */
int tcpspd_sock_mgr_accept(uint8_t *stream_idx, struct socket *listen_sock, struct socket **sock, spdt_conn_params_t *params)
{
    int rc, i, listen_idx = -1;
    struct sockaddr_storage server_addr;

    if (!listen_sock)
    {
        if (tcpspd_sock_mgr_tcp_get_port(&params->local_addr) == 0)
        {
            tc_err("params local port is 0, can't accept on this port\n");
            return -1;
        }
        
        for (listen_idx = 0; listen_idx < SPDT_NUM_OF_LISTENERS; listen_idx++)
        {
            if (tcp_listener[listen_idx].ref && (tcpspd_sock_mgr_tcp_get_port(&params->local_addr) == tcp_listener[listen_idx].port))
            {
                listen_sock = tcp_listener[listen_idx].listen_sock;
                break;
            }
        }

        if (listen_idx == SPDT_NUM_OF_LISTENERS)
        {
            tc_err("listener not found for accept\n");
            return -1;
        }
    }

    rc = kernel_accept(listen_sock, sock, 0);
    if (rc)
    {
        tc_err("kernel_accept Failed\n");
        if (listen_idx >= 0 && !--tcp_listener[listen_idx].ref)
        {
            sock_release(tcp_listener[listen_idx].listen_sock);
            tcp_listener[listen_idx].listen_sock = NULL;
            tcp_listener[listen_idx].port = 0;
        }

        return -1;
    }

    if (listen_idx >= 0 && !--tcp_listener[listen_idx].ref)
    {
        sock_release(tcp_listener[listen_idx].listen_sock);
        tcp_listener[listen_idx].listen_sock = NULL;
        tcp_listener[listen_idx].port = 0;
    }

    /* get server connection detail to find the stream id for this socket */
    rc = kernel_getpeername(*sock, (struct sockaddr *)&server_addr);
    if (rc < 0)
    {
        tc_err("kernel_getpeername Failed %d\n", rc);
        goto rel_sock;
    }

    for (i = 0; i < SPDT_NUM_OF_STREAMS; i++)
    {
        if (g_tcpspd[i].state == TCPSPD_STATE_LISTENING &&
            (tcpspd_sock_mgr_tcp_get_port(&server_addr) == tcpspd_sock_mgr_tcp_get_port(&g_tcpspd[i].stream_params.conn_params.server_addr)))
        {
            *stream_idx = i;
            g_tcpspd[*stream_idx].srv_socket = *sock; 
            break;
        }
    }

    if (i == SPDT_NUM_OF_STREAMS)
    {
        tc_err("not found stream id, should never happen\n");
        goto rel_sock;
    }

    if ((*sock)->sk)
    {
        struct dst_entry *dst = __sk_dst_get((*sock)->sk);
        struct net_device *dev = dst ? dst->dev : NULL;
        struct net_device *phys_dev = dev ? netdev_path_get_root(dev) : NULL;

        g_tcpspd[*stream_idx].host_dev = dev;
        bcm_dev_hold(dev);

        /* Server mode: if_name was unknown at listen() time (peer wasn't
         * connected yet), so the queue-depth/copy-to-ddr modification was
         * deferred. Now that the real egress route is known, resolve it down
         * to the physical port (dev may be a bridge master such as "br0",
         * which isn't itself an RDPA-managed port) and retry that
         * modification. */
        if (phys_dev && g_tcpspd[*stream_idx].queue_depth_pending &&
            !g_tcpspd[*stream_idx].stream_params.conn_params.if_name[0])
        {
            strscpy(g_tcpspd[*stream_idx].stream_params.conn_params.if_name, phys_dev->name,
                    sizeof(g_tcpspd[*stream_idx].stream_params.conn_params.if_name));

            tc_debug("%s: stream_idx=%u retrying deferred queue depth modification on if_name=%s\n",
                    __func__, *stream_idx, g_tcpspd[*stream_idx].stream_params.conn_params.if_name);

            tcpspd_engine_modify_queue_depth(*stream_idx, 1);
        }
    }

    return 0;
rel_sock:
    tcpspd_sock_mgr_release(*stream_idx, *sock);
    *sock = NULL;
    return -1;
}

/* Start/Stop hijack nf_hook out/in packets for prtcl processing */
int tcpspd_sock_mgr_get_nf_hook_prtcl(uint8_t stream_idx)
{
    return atomic_read(&nf_hook_prtcl[stream_idx]);
}

/* Start/Stop hijack nf_hook out/in packets for prtcl processing */
void tcpspd_sock_mgr_set_nf_hook_prtcl(uint8_t stream_idx, int accept)
{
    atomic_set(&nf_hook_prtcl[stream_idx], accept);
}

int tcpspd_sock_mgr_send_ping(struct net_device *dev, uint8_t *buf, uint8_t is_ipv6, uint32_t seq)
{
    struct sk_buff *skb;
    uint16_t header_len = (is_ipv6 ? ICMP_PING_IPV6_LEN : ICMP_PING_IPV4_LEN);

    skb = alloc_skb((is_ipv6 ? ICMP_PING_IPV6_LEN : ETH_ZLEN) + LL_RESERVED_SPACE(dev), GFP_ATOMIC);
    if (!skb)
        return -1;

    skb->dev = dev;
    skb->pkt_type = PACKET_OUTGOING;

    skb_reserve(skb, LL_RESERVED_SPACE(dev));
    skb_put(skb, header_len);
    memcpy(skb->data, buf, header_len);

    if (is_ipv6)
    {
        struct ipv6hdr *ipv6h = (struct ipv6hdr *)(skb->data + ETH_HLEN);
        struct icmp6hdr *icmp6h = (struct icmp6hdr *)(skb->data + ETH_HLEN + sizeof(*ipv6h));

        skb->protocol = htons(ETH_P_IPV6);
        icmp6h->icmp6_sequence = htons(++seq);
        icmp6h->icmp6_cksum = csum_ipv6_magic(&ipv6h->saddr, &ipv6h->daddr, sizeof(*icmp6h), IPPROTO_ICMPV6, csum_partial(icmp6h, sizeof(*icmp6h), 0));
    }
    else
    {
        struct icmphdr *icmph = (struct icmphdr *)(skb->data + ETH_HLEN + sizeof(struct iphdr));

        skb->protocol = htons(ETH_P_IP);
        if (ETH_ZLEN > ICMP_PING_IPV4_LEN)
            memset(skb_put(skb, ETH_ZLEN - ICMP_PING_IPV4_LEN), 0, ETH_ZLEN - ICMP_PING_IPV4_LEN);

        icmph->un.echo.sequence = htons(++seq);
        icmph->checksum = ip_compute_csum((void *)icmph, sizeof(*icmph));
    }

    return dev_queue_xmit(skb);
}

/* Socket manager disconnect, shutdown the connection, delete runner flows */
int tcpspd_sock_mgr_disconnect(uint8_t stream_idx, struct socket *sock)
{
    tc_debug("[%hhu] TCPSPDTEST: Disconnecting from server\n", stream_idx);

    if (NULL == sock)
    {
        tc_debug("[%hhu] Socket already released!\n", stream_idx);
        return 0;
    }

    if (SS_CONNECTED != g_tcpspd[stream_idx].srv_socket->state)
    {
        tc_err("[%hhu] Try to disconnect socket (state=%d) not in CONNECTED state\n", stream_idx,
            g_tcpspd[stream_idx].srv_socket->state);
        return -1;
    }

    /* Don't create RX flow */
    tcpspd_engine_cpu_flow_learn_set(stream_idx, 0);

    /* Shutdown the connection */
    return kernel_sock_shutdown(sock, SHUT_RDWR); /* no data rx/tx is expected */
}

/* Release Socket, unregister netfilter hooks */
int tcpspd_sock_mgr_release(uint8_t stream_idx, struct socket *sock)
{
    struct sock *sk;
    int streams;

    tc_debug("[%hhu] TCPSPDTEST: Release socket\n", stream_idx);

    if (!sock)
    {
        tc_debug("[%hhu] Socket already released!\n", stream_idx);
        return 0;
    }
    sk = sock->sk;
    if (!sk)
    {
        tc_debug("[%hhu] sk is NULL!\n", stream_idx);
        return 0;
    }

    streams = atomic_dec_return(&connected_streams);
    if (streams == 0)
        tcpspeedtest_on_set(0, stream_idx);

    if (!atomic_cmpxchg(&stream_delay_work[stream_idx]->running, 0, 1))
    {
        stream_delay_work[stream_idx]->iteration = 0;
        stream_delay_work[stream_idx]->sock = sock;
        schedule_delayed_work(&stream_delay_work[stream_idx]->work, 0);
    }

    return 0;
}

static int spdt_rnr_transmit_check(void *arg_p)
{
    spdsvcHook_transmit_t *transmit_p = arg_p;
    pNBuff_t *pNBuff = (pNBuff_t)transmit_p->pNBuff;
    void *pBuf = PNBUFF_2_PBUF(pNBuff);

    if (!pBuf)
        return 0;

#ifdef CONFIG_BCM_XRDP
    if (IS_SKBUFF_PTR(pNBuff))
    {
        struct sk_buff *skb = PNBUFF_2_SKBUFF(pNBuff);

        if ((skb->recycle_and_rnr_flags & SKB_RNR_UDPSPDT_FLAGS) != 0)
        {
            transmit_p->so_mark = skbuff_bcm_ext_spdt_get(skb, so_mark);
            return 1;
        }
    }
    else if (IS_FKBUFF_PTR(pNBuff))
    {
        FkBuff_t* fkb = PNBUFF_2_FKBUFF(pNBuff);

        if (fkb->spdtst)
        {
            transmit_p->so_mark = RDPA_TCPSPDTEST_SO_MARK;
            return 1;
        }
    }
#endif
    return 0;
}

/* Socket manager init */
int tcpspd_sock_mgr_init(void)
{
    int ret = 0, stream_idx;

    _spdtst_netdev = alloc_netdev(0, "spdt%d", NET_NAME_UNKNOWN, __sock_mgr_netdev_setup);

    if (!_spdtst_netdev)
    {
        return -ENOMEM;
    }
    ret = register_netdev(_spdtst_netdev);
    if (ret)
    {
        goto err1;
    }

    bcmFun_reg(BCM_FUN_ID_SPDT_RNR_TRANSMIT, spdt_rnr_transmit_check);

    bcm_netdev_ext_field_set(_spdtst_netdev, bcm_netdev_cb_fn, bcm_netdev_def_cpu_port_obj_get);

    for (stream_idx = 0; stream_idx < SPDT_NUM_OF_STREAMS; stream_idx++)
    {
        stream_delay_work[stream_idx] =
            kmalloc(sizeof(struct sock_mgr_work_data), GFP_KERNEL);

        if (!stream_delay_work[stream_idx])
        {
            pr_err("Failed to allocate memory for work data structure\n");
            ret = -ENOMEM;
            goto err2;
        }
        stream_delay_work[stream_idx]->stream_idx = stream_idx;
        stream_delay_work[stream_idx]->iteration = 0;
        stream_delay_work[stream_idx]->sock = NULL;
        atomic_set(&stream_delay_work[stream_idx]->running, 0);
        INIT_DELAYED_WORK(&stream_delay_work[stream_idx]->work, tcpspd_sock_work_handler);
    }

    return 0;
err2:
    bcmFun_dereg(BCM_FUN_ID_SPDT_RNR_TRANSMIT);

    for (stream_idx = 0 ; stream_idx < SPDT_NUM_OF_STREAMS; stream_idx++)
    {
        if (!stream_delay_work[stream_idx])
            continue;

        cancel_delayed_work_sync(&stream_delay_work[stream_idx]->work);
        kfree(stream_delay_work[stream_idx]);
    }

    unregister_netdev(_spdtst_netdev);
err1:
    free_netdev(_spdtst_netdev);
    _spdtst_netdev = 0;

    return ret;
}

/* Shutdown the socket manager */
int tcpspd_sock_mgr_shutdown(void)
{
    int stream_idx;

    for (stream_idx = 0; stream_idx < SPDT_NUM_OF_STREAMS; stream_idx++)
    {
        if (g_tcpspd[stream_idx].srv_socket)
        {
            /* Release Socket, unregister net filter hooks */
            tcpspd_sock_mgr_release(stream_idx, g_tcpspd[stream_idx].srv_socket);
            g_tcpspd[stream_idx].srv_socket = NULL;
        }

        if (!stream_delay_work[stream_idx])
            continue;

        cancel_delayed_work_sync(&stream_delay_work[stream_idx]->work);
        kfree(stream_delay_work[stream_idx]);
    }

    bcmFun_dereg(BCM_FUN_ID_SPDT_RNR_TRANSMIT);

    if (_spdtst_netdev)
    {
        unregister_netdev(_spdtst_netdev);
        free_netdev(_spdtst_netdev);
        _spdtst_netdev = 0;
    }

    return 0;
}
