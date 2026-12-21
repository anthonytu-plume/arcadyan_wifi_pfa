/*
   <:copyright-BRCM:2026:DUAL/GPL:standard
   
      Copyright (c) 2026 Broadcom 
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

#include <linux/module.h>
#include <linux/etherdevice.h>
#include <linux/device.h>
#include <linux/sysfs.h>
#include <linux/skbuff.h>
#include <linux/nbuff.h>
#include <linux/bcm_skb_defines.h>
#if defined(PKTC)
#include <osl.h>
#endif
#include "enet.h"
#include "enet_loopback.h"

#ifndef ETH_CRC_LEN
#define ETH_CRC_LEN 4
#endif

static ssize_t loopback_enable_show(struct device *d, struct device_attribute *attr, char *buf)
{
    struct net_device *dev = to_net_dev(d);
    enetx_netdev *priv = NETDEV_PRIV(dev);
    int val = READ_ONCE(priv->loopback_enable);

    return sprintf(buf, "%d\n", val);
}

static ssize_t loopback_enable_store(struct device *d, struct device_attribute *attr,
                                   const char *buf, size_t count)
{
    struct net_device *dev = to_net_dev(d);
    enetx_netdev *priv = NETDEV_PRIV(dev);
    int val;
    int ret;

    ret = kstrtoint(buf, 0, &val);
    if (ret)
        return -EINVAL;

#if !defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT)
    if (val == 1)
        return -EOPNOTSUPP;
#endif

    if (val != -1 && val != 0 && val != 1)
        return -EINVAL;

    WRITE_ONCE(priv->loopback_enable, val);

    return count;
}

static DEVICE_ATTR(loopback_enable, 0644, loopback_enable_show, loopback_enable_store);

static inline bool enet_is_loopback_pkt(pNBuff_t pNBuff, int loopback_enable)
{
    uint8_t *data;
    uint32_t len, priority;

#if defined(PKTC)
    /* Bypass loopback for packet-chained (PKTC) bundles */
    if (PKTISCHAINED(pNBuff))
        return false;
#endif

#if defined(CONFIG_BCM_SKB_BCMMARK_SUPPORT)
    if (unlikely(loopback_enable == -1 || nbuff_bcmmark_get_loopback(pNBuff)))
#else
    if (unlikely(loopback_enable == -1))
#endif
    {
        if (unlikely(!nbuff_get_params(pNBuff, &data, &len, &priority) || len < ETH_HLEN))
            return false;

        /* Bypass multicast and broadcast packets */
        if (unlikely(is_multicast_ether_addr(data) || is_broadcast_ether_addr(data)))
            return false;

        return true;
    }

    return false;
}

int enet_loopback_sysfs_init(struct net_device *dev)
{
    return device_create_file(&dev->dev, &dev_attr_loopback_enable);
}

void enet_loopback_sysfs_remove(struct net_device *dev)
{
    device_remove_file(&dev->dev, &dev_attr_loopback_enable);
}

#if defined(CONFIG_BLOG)
/* 1. Called BEFORE MAC swap to finalize the forward flow */
static inline BlogAction_t _enet_loopback_blog_emit(struct sk_buff *skb,
                                                    struct net_device *dev, enetx_netdev *priv)
{
    enetx_port_t *port = priv->port;

    if (!skb->blog_p)
        return PKT_NORM;

    return blog_emit(skb, dev, TYPE_ETH, port->n.blog_chnl, port->n.blog_phy);
}

/* 2. Called AFTER MAC swap to initiate the reverse flow */
static inline BlogAction_t _enet_loopback_blog_sinit(struct sk_buff *skb, struct net_device *dev,
                                                     enetx_netdev *priv)
{
    enetx_port_t *port = priv->port;
    BlogFcArgs_t fc_args = {};
    BlogAction_t blog_action;

    blog_action = blog_sinit(skb, dev, TYPE_ETH, port->n.blog_chnl_rx, port->n.blog_phy, &fc_args);
    if (likely(blog_action == PKT_DONE))
        INC_STAT_DBG(port, rx_packets_loopback_blog_done);

    return blog_action;
}
#endif

bool enet_egress_mac_loopback(pNBuff_t pNBuff, struct net_device *dev)
{
    enetx_netdev *priv = NETDEV_PRIV(dev);
    enetx_port_t *port = priv->port;
    int loopback_enable = READ_ONCE(priv->loopback_enable);

    if (unlikely(enet_is_loopback_pkt(pNBuff, loopback_enable)))
    {
        struct sk_buff *skb;
        struct ethhdr *eth;
        u8 tmp_mac[ETH_ALEN];
        uint32_t len;
        uint32_t q_prio;
#if defined(CONFIG_BLOG)
        BlogAction_t blog_action;
#endif

        pNBuff = nbuff_unshare(pNBuff);
        if (unlikely(!pNBuff)) {
            INC_STAT_TX_DROP(port, tx_dropped_no_skb);
            return true;
        }

        skb = nbuff_xlate(pNBuff);
        if (unlikely(!skb)) {
            nbuff_free(pNBuff);
            INC_STAT_TX_DROP(port, tx_dropped_no_skb);
            return true;
        }

        len = skb->len;
        q_prio = nbuff_bcmmark_get_q_prio(pNBuff);

#if defined(CONFIG_BLOG)
        /* Stage 1: Finalize original forward flow BEFORE altering headers */
        blog_action = _enet_loopback_blog_emit(skb, dev, priv);
        if (unlikely(blog_action == PKT_DROP)) {
            kfree_skb(skb);
            INC_STAT_TX_DROP(port, tx_dropped_blog_drop);
            return true;
        }
#endif

        /* Stage 2: Swap MAC addresses */
        eth = (struct ethhdr *)skb->data;
        ether_addr_copy(tmp_mac, eth->h_dest);
        ether_addr_copy(eth->h_dest, eth->h_source);
        ether_addr_copy(eth->h_source, tmp_mac);

#if defined(CONFIG_BLOG)
        /* Stage 3: Initiate reverse flow AFTER altering headers */
        blog_action = _enet_loopback_blog_sinit(skb, dev, priv);
        if (unlikely(blog_action == PKT_DROP)) {
            kfree_skb(skb);
            INC_STAT_TX_DROP(port, tx_dropped_blog_drop);
            return true;
        }
#endif

        /* Successful transmission: update TX stats for both fast-path and slow-path */
        INC_STAT_TX_PKT_BYTES(port, len + ETH_CRC_LEN);
        INC_STAT_TX_Q_OUT(port, q_prio);

#if defined(CONFIG_BLOG)
        if (likely(blog_action == PKT_DONE))
            return true;
#endif

        skb->dev = dev;
        dev_forward_skb(dev, skb);
        return true;
    }

    return false;
}
