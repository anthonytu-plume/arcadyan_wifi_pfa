/*
   <:copyright-BRCM:2025:DUAL/GPL:standard
   
      Copyright (c) 2025 Broadcom 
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
 *  Created on: Aug/2025
 *      Author: steven.hsieh@broadcom.com
 */

#ifndef _SW_NONBRCM_H_
#define _SW_NONBRCM_H_

static int port_nonbrcm_sw_init(enetx_port_t *self)
{
    return 0;
}

static int port_nonbrcm_sw_uninit(enetx_port_t *self)
{
    return 0;
}

static int port_nonbrcm_sw_port_id_on_sw(port_info_t *port_info, int *port_id, port_type_t *port_type)
{
    *port_type = PORT_TYPE_NONBRCM_PORT;
    *port_id = port_info->port;

    return 0;
}

int sw_config_trunk_chnl_rx(enetx_port_t *sw, enetx_port_t *port, int grp_no, int add);

sw_ops_t port_nonbrcm_sw =
{
    .init = port_nonbrcm_sw_init,
    .uninit = port_nonbrcm_sw_uninit,
    .mux_port_rx = mux_get_rx_index,    // external switch does not have demux
    .stats_get = port_generic_stats_get,
    .port_id_on_sw = port_nonbrcm_sw_port_id_on_sw,
    .config_trunk = sw_config_trunk_chnl_rx,
};


static int port_nonbrcm_port_init(enetx_port_t *self)
{
    if (self->has_interface) {
        int blog_chnlX = root_sw->n.blog_chnl++;
        blog_chnl_set(BLOG_ENETPHY, blog_chnlX, blog_chnlX, self);

        if (mux_set_rx_index(self->p.parent_sw, self->n.blog_chnl, self))
            return -1;

        /* also register demux at root for receive processing if port not on root sw */
        if (!PORT_ON_ROOT_SW(self))
            if (mux_set_rx_index(root_sw, self->n.blog_chnl, self))
                return -1;
    }

    enet_dbg("Initialized %s role %s\n", self->obj_name, (self->n.port_netdev_role==PORT_NETDEV_ROLE_WAN)?"wan":"lan" );

    return 0;
}

static void port_nonbrcm_port_open(enetx_port_t *self)
{
    self->port_info.swtag_use_pvid = 1;
#if !defined(CB2VSW_DEVICE)
    self->p.ops->rx_pkt_swtag_mod = _rx_pkt_swtag_mod;
    self->p.ops->tx_pkt_swtag_mod = _tx_pkt_swtag_mod;
#endif
    port_sf2_generic_open(self);
}

static int port_nonbrcm_mib_dump(enetx_port_t *self, int all)
{
    /* based on impl5\bcmsw_runner.c bcmeapi_ethsw_dump_mib() */
    mac_stats_t         *mac_stats = &(self->p.mac->stats);
    int                 port = self->port_info.port;

    if (mac_dev_stats_get(self->p.mac, mac_stats))
        return -1;

    printk("\nnonBrcm port Stats : Port# %d  TBD...\n",port);

    return 0;
}

static int port_nonbrcm_port_role_set(enetx_port_t *self, port_netdev_role_t role)
{
    bcmFun_t *enet_port_role_notify = bcmFun_get(BCM_FUN_ID_ENET_PORT_ROLE_NOTIFY);

    /* registered modules need to be aware of port role changes */
    if (enet_port_role_notify)
    {
        BCM_EnetPortRole_t port_role;

        port_role.sysport = 0;
        port_role.switch_id = 1;
        port_role.port = self->port_info.port;
        port_role.is_wan = 0;       // for non-brcm switch tag always treat as lan

        enet_port_role_notify(&port_role);
    }

    return 0;
}

port_ops_t port_nonbrcm_port =
{
    .init = port_nonbrcm_port_init,
    .open = port_nonbrcm_port_open,
    .dispatch_pkt = dispatch_pkt_sf2_lan,
    .tx_q_remap = port_sf2_tx_q_remap,
    .stats_get = port_generic_stats_get,
    .stats_clear = port_generic_stats_clear,
    .pause_get = port_generic_pause_get,
    .pause_set = port_generic_pause_set,
    .mtu_set = port_generic_mtu_set,
    .mib_dump = port_nonbrcm_mib_dump,
    .print_status = port_print_status_verbose,
    .role_set = port_nonbrcm_port_role_set,
};

#endif

