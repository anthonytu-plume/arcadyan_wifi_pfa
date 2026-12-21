/*
   <:copyright-BRCM:2024:DUAL/GPL:standard
   
      Copyright (c) 2024 Broadcom 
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
*
* File Name  : bcmnet_wol.c
*
* Description: This file implements WOL / ACPI feature.
*
*******************************************************************************
*/

#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include "port.h"
#include "enet.h"
#include "bcmethsw.h"
#include "wol.h"
#include "bcmenet_wol.h"
#include "port.h"
#include "phy_drv.h"
#include "phy_drv_brcm.h"
#include "bus_drv.h"

#if !defined(WOL_HW_SWITCH) || defined(CONFIG_BCM96776)
void wol_enable(char *dev_name, wol_params_t *wol_params) { }
#else
#if defined(CONFIG_BCM96813)
extern void __iomem *xport_virt_base;
#endif
static uint32_t port_to_wol_offset [] = {
    WOL_PORT_0_OFFSET,
    WOL_PORT_1_OFFSET,
    WOL_PORT_2_OFFSET,
    WOL_PORT_3_OFFSET,
    WOL_PORT_4_OFFSET,
    WOL_PORT_5_OFFSET,
    WOL_PORT_6_OFFSET };



struct wol_info {
    int wol_port;
    struct net_device *dev;
};

static int find_wol_port(enetx_port_t *p, void *_ctx)
{
    struct wol_info *wol_info = (struct wol_info *)_ctx;

    if (wol_info->dev != p->dev)
    	return 0;

    if (p->p.parent_sw && p->p.parent_sw->s.parent_port)
        wol_info->wol_port = p->p.parent_sw->s.parent_port->port_info.port;
    else
        wol_info->wol_port = p->port_info.port;

    return 1;
}

static int get_wol_port_number(char* dev_name)
{
    struct wol_info wol_info;

    wol_info.dev = dev_get_by_name(&init_net, dev_name);

    if (wol_info.dev) {
	port_traverse_ports(root_sw, find_wol_port, PORT_CLASS_PORT, (void*)&wol_info);
	dev_put(wol_info.dev);
	return wol_info.wol_port;
    }

    return -1;
}

static void disable_mpd_detection(int port)
{
    ET_WOL_DET *wol_intf;
    uint32_t wol_offset;
#if defined(CONFIG_BCM96813)
    long wol_base = (long)xport_virt_base;
#else
    long wol_base = (long)sw_mmap_base.wol_base;
#endif

    if ((wol_offset = port_to_wol_offset[port]) == WOL_PORT_MISSING) {
        printk("Port %d does not support WoL\n", port);
	return;
    }

    wol_intf = (ET_WOL_DET *)(wol_base + wol_offset);

    wol_intf->wol_mpd.control &= ~ET_WOL_DET_MPD_CTRL_EN_M;

#if !defined(CONFIG_BCM96813)
    wol_intf->wol_ctl.control &= ~(ET_XPHY_WOL_CONTROL_WOL_EN_M |
				   ET_XPHY_WOL_CONTROL_WOL_RX_EN_M |
				   ET_XPHY_WOL_CONTROL_WOL_TX_EN_M);
#endif
}

int wol_status_show(struct seq_file *m, void *v)
{
    int port;
    char* status;
    ET_WOL_DET *wol_intf;
    uint32_t wol_offset;
#if defined(CONFIG_BCM96813)
    long wol_base = (long)xport_virt_base;
#else
    long wol_base = (long)sw_mmap_base.wol_base;
#endif

    for (port = 0; port < WOL_PORT_COUNT; port++) {

        if ((wol_offset = port_to_wol_offset[port]) == WOL_PORT_MISSING)
	    continue;

	wol_intf = (ET_WOL_DET *)(wol_base + wol_offset);

	if ((wol_intf->wol_mpd.control & ET_WOL_DET_MPD_CTRL_EN_M) &&
	    !(wol_intf->wol_mpd.status & ET_WOL_DET_MPD_STAT_DETECTED))
	    status = "WOL";
	else
	    status = "Active";
        seq_printf(m, "Port %d in %s mode\n", port, status);

	/* If detected, activate the interface by disabling detection */
	if (wol_intf->wol_mpd.status & ET_WOL_DET_MPD_STAT_DETECTED)
	    disable_mpd_detection(port);
    }

    return 0;
}

void wol_enable(char *dev_name, wol_params_t *wol_params)
{
    ET_WOL_DET *wol_intf;
    uint32_t mac_h, mac_l;
    unsigned char *mac_addr;
    int port = -1;
    uint32_t wol_offset;
#if defined(CONFIG_BCM96813)
    long wol_base = (long)xport_virt_base;
#else
    long wol_base = (long)sw_mmap_base.wol_base;
#endif

    if (wol_params->en_rst) {
    	printk("WOL with power on reset not supported\n");
	return;
    }

    port = get_wol_port_number(dev_name);

    if (port < 0 || port >= WOL_PORT_COUNT) {
        printk("%s does not exist or has invalid WoL port\n", dev_name);
	return;
    }

    if ((wol_offset = port_to_wol_offset[port]) == WOL_PORT_MISSING) {
        printk("%s does not support WoL\n", dev_name);
	return;
    }

    mac_addr = wol_params->mac_addr;

    /* configure the mac address for MPD */
    mac_h = (uint32_t)mac_addr[0] << 8  | (uint32_t)mac_addr[1];
    mac_l = (uint32_t)mac_addr[2] << 24 | (uint32_t)mac_addr[3] << 16 |
            (uint32_t)mac_addr[4] << 8  | mac_addr[5];

    wol_intf = (ET_WOL_DET *)(wol_base + wol_offset);
    wol_intf->wol_mpd.mac_hi = mac_h;
    wmb();
    wol_intf->wol_mpd.mac_low = mac_l;
    wmb();

    wol_intf->wol_ctl.control = ET_XPHY_WOL_CONTROL_WOL_EN_M |
      				ET_XPHY_WOL_CONTROL_WOL_RX_EN_M |
      				ET_XPHY_WOL_CONTROL_WOL_TX_EN_M;

    /* Clear the detection status bit before enabling it */
    wol_intf->wol_mpd.control &= ~ET_WOL_DET_MPD_CTRL_EN_M;
    wol_intf->wol_mpd.control |= ET_WOL_DET_MPD_CTRL_EN_M;
}
#endif /* WOL_HW_SWITCH */

#if defined(CONFIG_BCM96776)
static int trace_wol_status(enetx_port_t *p, void *_ctx)
{
    struct seq_file *m = (struct seq_file *)_ctx;
    uint16 v16_status;
    uint16 v16_control;
    phy_dev_t *phy_dev = p->p.phy;
    uint32_t mpd_control = 0;
    uint32_t wol_control = 0;
    uint32_t mpd_status = 0;
    char* status;
    uint32_t rc = 0;
    bus_cfg_t bus_cfg;

    if (!phy_dev)
    	return 0;

    if (!phy_dev->bus_drv)
    	return 0;

    if (phy_dev->addr > 5) {
        wol_control = 0x3c902;
	mpd_control = 0x3c942;
        mpd_status  = 0x3c944;
    } else {
        wol_control = 0x1d802;
	mpd_control = 0x1d842;
	mpd_status  = 0x1d844;
    }

    phy_dev->bus_drv->cfg_get(&bus_cfg);
    bus_cfg.probe_mode = 1;
    phy_dev->bus_drv->cfg_set(&bus_cfg);

    rc  = phy_bus_c45_read32(phy_dev, mpd_control, &v16_control);
    rc += phy_bus_c45_read32(phy_dev, mpd_status , &v16_status);

    bus_cfg.probe_mode = 0;
    phy_dev->bus_drv->cfg_set(&bus_cfg);

    if (rc) {
    	seq_printf(m, "PHY 0x%x in Down mode\n", phy_dev->addr);
	return 0;
    }

    if ((v16_control & ET_WOL_DET_MPD_CTRL_EN_M) &&
	!(v16_status & ET_WOL_DET_MPD_STAT_DETECTED))
    	status = "WOL";
    else
    	status = "Active";

    if (v16_status & ET_WOL_DET_MPD_STAT_DETECTED) {
    	phy_bus_c45_write32(phy_dev, mpd_control, 0x0); // Disable MPD
	phy_bus_c45_write32(phy_dev, wol_control, 0x6); // Disable WOL
    }
    seq_printf(m, "PHY 0x%d in %s mode\n", phy_dev->addr, status);

    return 0;
}

int wol_status_show(struct seq_file *m, void *v)
{
    port_traverse_ports(root_sw, trace_wol_status, PORT_CLASS_PORT, m);

    return 0;
}
#endif
