/*
   <:copyright-BRCM:2022:DUAL/GPL:standard

      Copyright (c) 2022 Broadcom 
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
 *  Created on: Nov/2022
 *      Author: ido@broadcom.com
 */

#include "port.h"
#include "mux_index.h"
#include "runner.h"
#include "runner_common.h"
#include <rdpa_api.h>
#include "enet_dbg.h"
#include <net_port.h>
#include "enet_defs.h"
#include <net/genetlink.h>

#if defined(CONFIG_BCM_ENET_EGRESS_TC)
#include "runner_egress_tc.h"
#endif

extern rdpa_system_init_cfg_t init_cfg;
static uint32_t gpc_pid = 0; /* gponpwrctl pid */

static const struct genl_multicast_group genl_gpc_mcgrps[] = {
	[0] = { .name = GENL_GPC_MCGRP0_NAME, }
};

static int netlink_subscribe(struct sk_buff *skb, struct genl_info* info)
{
    int rc = -1;

    if (info && info->nlhdr->nlmsg_pid != NETLINK_UNSUBSCTIBE_GPC_PID)
    {
        gpc_pid = info->nlhdr->nlmsg_pid;
        rc  = 0;
    }
    else
       gpc_pid = 0;

    return rc;
}

static const struct genl_ops genl_gpc_ops[] = {
    {
        .cmd = GENL_GPC_C_MSG,
        .policy = genl_gpc_policy,
        .doit = netlink_subscribe,
        .dumpit = NULL,
        .flags = GENL_ADMIN_PERM,
    },
};

static struct genl_family genl_gpc_family = {
    .name = GENL_GPC_FAMILY_NAME,
    .version = 1,
    .maxattr = GENL_GPC_ATTR_MAX,
    .netnsok = false,
    .module = THIS_MODULE,
    .ops = genl_gpc_ops,
    .n_ops = ARRAY_SIZE(genl_gpc_ops),
    .mcgrps = genl_gpc_mcgrps,
    .n_mcgrps = ARRAY_SIZE(genl_gpc_mcgrps),
};

int genl_gpc_init(void) {
    return genl_register_family(&genl_gpc_family);
}

int genl_gpc_release(void) {
    return genl_unregister_family(&genl_gpc_family);
}

#if !defined(CONFIG_BCM963158) && !defined(CONFIG_BCM96813)

static void port_runner_gpon_stats_clear_hgu(enetx_port_t *self)
{
   rdpa_gem_stat_t gem_stat = {};
   bdmf_object_handle gem = NULL;
#if !defined(RDP_UFC)
   rdpa_iptv_stat_t iptv_stat = {};
   bdmf_object_handle iptv = NULL;
#endif
   int rc;

    while ((gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL)))
    {
        rc = rdpa_gem_stat_set(gem, &gem_stat);
        if (rc)
            goto gem_exit;
    }

gem_exit:
    if (gem)
        bdmf_put(gem);

#if !defined(RDP_UFC)
    rc = rdpa_iptv_get(&iptv);
    if (rc)
        goto iptv_exit;

    rc = rdpa_iptv_iptv_stat_set(iptv, &iptv_stat);
    if (rc)
        goto iptv_exit;

iptv_exit:
    if (iptv)
        bdmf_put(iptv);
#endif
}

static void port_runner_gpon_stats_hgu(enetx_port_t *self, struct rtnl_link_stats64 *net_stats)
{
   rdpa_gem_stat_t gem_stat;
   bdmf_object_handle gem = NULL;
#if !defined(RDP_UFC)
   rdpa_iptv_stat_t iptv_stat;
   bdmf_object_handle iptv = NULL;
#endif
   int rc;

    while ((gem = bdmf_get_next(rdpa_gem_drv(), gem, NULL)))
    {
        rc = rdpa_gem_stat_get(gem, &gem_stat);
        if (rc)
            goto gem_exit;

        net_stats->rx_bytes += gem_stat.rx_bytes;
        net_stats->rx_packets += gem_stat.rx_packets;
        net_stats->rx_dropped += gem_stat.rx_packets_discard;
        net_stats->tx_bytes += gem_stat.tx_bytes;
        net_stats->tx_packets += gem_stat.tx_packets;
        net_stats->tx_dropped += gem_stat.tx_packets_discard;
    }

gem_exit:
    if (gem)
        bdmf_put(gem);

#if !defined(RDP_UFC)
    rc = rdpa_iptv_get(&iptv);
    if (rc)
        goto iptv_exit;

    rc = rdpa_iptv_iptv_stat_get(iptv, &iptv_stat);
    if (rc)
        goto iptv_exit;

    net_stats->multicast = iptv_stat.rx_valid_pkt;
#ifdef CONFIG_BCM_KF_EXTSTATS
    net_stats->rx_multicast_bytes = iptv_stat.rx_valid_bytes;
#endif

iptv_exit:
    if (iptv)
        bdmf_put(iptv);
#endif
}

static void port_runner_gpon_stats(enetx_port_t *self, struct rtnl_link_stats64 *_net_stats)
{
    port_runner_gpon_stats_hgu(self, _net_stats);
}

static void port_runner_gpon_stats_clear(enetx_port_t *self)
{
    port_runner_gpon_stats_clear_hgu(self);
}

#endif /* !63158 */

static int _net_port_subtype_to_rdpa_port_type(int net_port_subtype)
{
    if (net_port_subtype == NET_PORT_SUBTYPE_GPON)
        return rdpa_port_gpon;
    else if (net_port_subtype == NET_PORT_SUBTYPE_HSP)
        return rdpa_port_hsp;

    return rdpa_port_xgpon;
}

static int port_runner_gpon_init(enetx_port_t *self)
{
    BDMF_MATTR_ALLOC(rdpa_port_attrs, rdpa_port_drv());
    rdpa_port_interface_t rdpa_port_interface;
    int rc;

    rdpa_port_interface.index = 0;
    rdpa_port_interface.is_wan = 1;
    rdpa_port_interface.handle = self->p.port_id;

    self->p.port_cap = PORT_CAP_WAN_ONLY;
    self->n.port_netdev_role = PORT_NETDEV_ROLE_WAN;

#if defined(CONFIG_BCM_ENET_EGRESS_TC)
    hash_init(self->nodes_hash_table);
    self->tc_setup_egress_tm = runner_pon_tc_config_egress_tm;
    self->tc_remove_egress_tm = runner_tc_remove_egress_tm;
    self->tc_ets_update_stat = port_runner_pon_update_queues_stat;
    self->tc_get_egress_tm_caps = runner_tc_get_caps;
#endif

    blog_chnl_with_mark_set(BLOG_GPONPHY, self); /* blog_chnl will be set to/from gem */

    if (!self->p.mac || self->p.mac->mac_drv->mac_type != MAC_TYPE_xGPON)
    {
        rc = -1;
        goto exit;
    }
    rdpa_port_interface.type = _net_port_subtype_to_rdpa_port_type(self->p.mac->mac_id);

    if ((rc = rdpa_port_type_set(rdpa_port_attrs, rdpa_port_interface.type)))
    {
        enet_err("Failed to set RDPA port type %d. rc=%d\n", rdpa_port_interface.type, rc);
        goto exit;
    }

    if ((rc = rdpa_port_index_set(rdpa_port_attrs, rdpa_port_interface.index)))
    {
        enet_err("Failed to set RDPA port index %d. rc=%d\n", rdpa_port_interface.index, rc);
        goto exit;
    }

    if ((rc = rdpa_port_handle_set(rdpa_port_attrs, rdpa_port_interface.handle)))
    {
        enet_err("Failed to set RDPA port index %d. rc=%d\n", rdpa_port_interface.handle, rc);
        goto exit;
    }

    if ((rc = rdpa_port_is_wan_set(rdpa_port_attrs, rdpa_port_interface.is_wan)))
     {
        enet_err("Failed to set RDPA port is_wan %d. rc=%d\n", rdpa_port_interface.is_wan, rc);
        goto exit;
    }

    if ((rc = rdpa_port_name_set(rdpa_port_attrs, self->dev->name)))
    {
        enet_err("Failed to set RDPA port name %s. rc=%d\n", self->dev->name, rc);
        goto exit;
    }

    if (rdpa_port_interface.type == rdpa_port_gpon)
        rdpa_port_speed_set(rdpa_port_attrs,rdpa_speed_2_5g);
    else if (rdpa_port_interface.type == rdpa_port_hsp)
        rdpa_port_speed_set(rdpa_port_attrs,rdpa_speed_50g);
    else
        rdpa_port_speed_set(rdpa_port_attrs,rdpa_speed_10g);

    rc = bdmf_new_and_set(rdpa_port_drv(), NULL, rdpa_port_attrs, (bdmf_object_handle *)&self->priv);
    if (rc < 0)
    {
        enet_err("Problem creating gpon wan port object\n");
        goto exit;
    }
    if (mux_set_rx_index(self->p.parent_sw, self->p.port_id, self))
    {
        rc = -1;
        goto exit;
    }

    if ((rc = runner_default_filter_init(*(bdmf_object_handle *)&self->priv, RDPA_FILTERS_GROUP_WAN)))
    {
        enet_err("Failed to set up default filter for gpon RDPA port. rc=%d\n", rc);
        rc = -1;
        goto exit;
    }

    self->dev->bcm_nd_ext.path.hw_subport_mcast_idx = NETDEV_PATH_HW_SUBPORTS_MAX;

    rc = 0;
exit:
    BDMF_MATTR_FREE(rdpa_port_attrs);
    return rc;
}

static int port_runner_gpon_uninit(enetx_port_t *self)
{
    bdmf_object_handle port_obj = self->priv;

    mux_set_rx_index(self->p.parent_sw, self->p.port_id, NULL);

    gpc_pid = 0;

    bdmf_destroy(port_obj);
    self->priv = 0;

    return 0;
}

static int netlink_notify_subscriber(void)
{
    void *hdr;
    int res, flags = GFP_ATOMIC;
    char msg[GENL_GPC_ATTR_MSG_MAX] = {0};
    struct sk_buff *skb = genlmsg_new(NLMSG_DEFAULT_SIZE, flags);

    if (!skb)
    {
        enet_err("Failed to alloc. SKB.\n");
        return -1;
    }
    hdr = genlmsg_put(skb, 0, 0, &genl_gpc_family, flags, GENL_GPC_C_MSG);
    if (!hdr)
    {
        enet_err("Unknown error!\n");
        goto nlmsg_fail;
    }

    res = nla_put_string(skb, GENL_GPC_ATTR_MSG, msg);
    if (res)
    {
        enet_err("err %d\n", res);
        goto nlmsg_fail;
    }
    genlmsg_end(skb, hdr);
    if (genlmsg_multicast(&genl_gpc_family, skb, 0, 0, flags) < 0)
    {
        enet_err("Failed to genlmsg_multicast\n");
    }
    return 0;

nlmsg_fail:
    genlmsg_cancel(skb, hdr);
    nlmsg_free(skb);
    return -1;
}

static int dispatch_pkt_gpon(dispatch_info_t *dispatch_info)
{
    int rc;
    rdpa_cpu_tx_info_t info = {};

    info.method = rdpa_cpu_tx_port;
    info.port_obj = dispatch_info->port->priv;
    info.cpu_port = rdpa_cpu_host;
    info.x.wan.queue_id = dispatch_info->egress_queue;
    info.x.wan.flow = dispatch_info->channel;
    info.drop_precedence = dispatch_info->drop_eligible;
    info.flags = 0;

    if (dispatch_info->channel == 0)
    {
        /* Do not send Ethernet frames to the OMCI GEM port. */
        nbuff_flushfree(dispatch_info->pNBuff);
        return 0;
    }

    /* Validate channel is within GEM port bounds to prevent out-of-bounds access */
    if (dispatch_info->channel >= CONFIG_BCM_MAX_GEM_PORTS)
    {
        enet_err("Invalid GEM port channel %d (max %d)\n",
                 dispatch_info->channel, CONFIG_BCM_MAX_GEM_PORTS - 1);
        nbuff_flushfree(dispatch_info->pNBuff);
        return -EINVAL;
    }

    if (unlikely(gpc_pid))
    {
        netlink_notify_subscriber();
    }
    rc = _rdpa_cpu_send_sysb((bdmf_sysb)dispatch_info->pNBuff, &info);
    if (unlikely(rc != 0))
    {
        rdpa_gem_flow_us_cfg_t us_cfg = {};
        bdmf_object_handle gem = NULL;

        if (!rdpa_gem_get(dispatch_info->channel, &gem) && gem)
        {
            rdpa_gem_us_cfg_get(gem, &us_cfg);
            bdmf_put(gem);

            if (!us_cfg.tcont)
            {
                enet_err("can't send sysb - no tcont for gem (%d) \n", dispatch_info->channel);
                return rc;
            }
        }

        enet_err("_rdpa_cpu_send_sysb() rc %d (wan_flow: %d queue_id: %u)\n",
          rc, dispatch_info->channel, dispatch_info->egress_queue);
    }

    return rc;
}

port_ops_t port_runner_gpon =
{
    .init = port_runner_gpon_init,
    .uninit = port_runner_gpon_uninit,
    .dispatch_pkt = dispatch_pkt_gpon,
#if defined(CONFIG_BCM_DSL_XRDP)
    .stats_get = port_generic_sw_stats_get,
#else
    .stats_get = port_runner_gpon_stats,
    .stats_clear = port_runner_gpon_stats_clear,
#endif
    .mtu_set = port_runner_mtu_set,
    /* TODO: stats_clear */
    .mib_dump = port_runner_mib_dump,
    .print_status = port_runner_print_status,
    .print_priv = port_runner_print_priv,
};

static int tr_port_by_gpon(enetx_port_t *port, void *_ctx)
{
    if (!port->port_info.is_gpon)
        return 0;

    *(enetx_port_t **)_ctx = port;
    return 1;
}

int gpon_mcast_gem_set(int mcast_idx)
{
    int net_port = NET_PORT_GPON;
    void *in_out = (void *)(unsigned long)net_port;
    enetx_port_t *port;

    if (mcast_idx >= CONFIG_BCM_MAX_GEM_PORTS)
        return -1;

    if (port_traverse_ports(root_sw, tr_port_by_gpon, PORT_CLASS_PORT, &in_out) <= 0)
        return -1;

    port = (enetx_port_t *)in_out;
    return netdev_path_set_hw_subport_mcast_idx(port->dev, mcast_idx);
}

