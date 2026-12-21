/* SPDX-License-Identifier: GPL-2.0+ */
/*
 * Copyright (c) 2025 Broadcom
 */

#include "mac_drv.h"
#include "phy_drv.h"

int dt_probe(void);
uint32_t dt_get_ports_num(void);
mac_dev_t *dt_get_mac_dev(uint32_t port);
phy_dev_t *dt_get_phy_dev(uint32_t port);

static void mac_set_cfg_by_phy(phy_dev_t *phy_dev, mac_dev_t *mac_dev)
{
	mac_cfg_t mac_cfg = {};

	if (!mac_dev || !phy_dev)
		return;

	mac_dev_disable(mac_dev);
	mac_dev_cfg_get(mac_dev, &mac_cfg);

	if (phy_dev->speed == PHY_SPEED_10)
		mac_cfg.speed = MAC_SPEED_10;
	else if (phy_dev->speed == PHY_SPEED_100)
		mac_cfg.speed = MAC_SPEED_100;
	else if (phy_dev->speed == PHY_SPEED_1000)
		mac_cfg.speed = MAC_SPEED_1000;
	else if (phy_dev->speed == PHY_SPEED_2500)
		mac_cfg.speed = MAC_SPEED_2500;
	else if (phy_dev->speed == PHY_SPEED_5000)
		mac_cfg.speed = MAC_SPEED_5000;
	else if (phy_dev->speed == PHY_SPEED_10000)
		mac_cfg.speed = MAC_SPEED_10000;
	else
		mac_cfg.speed = MAC_SPEED_UNKNOWN;

	mac_cfg.duplex = phy_dev->duplex == PHY_DUPLEX_FULL ? MAC_DUPLEX_FULL :
		MAC_DUPLEX_HALF;
	mac_cfg.flag &= ~MAC_FLAG_XGMII;
	mac_cfg.flag |= phy_dev_is_xgmii_mode(phy_dev) ? MAC_FLAG_XGMII : 0;
	mac_dev_cfg_set(mac_dev, &mac_cfg);

	if (phy_dev->link) {
		char eth_addr[6];

		eth_env_get_enetaddr("ethaddr", (uchar *)eth_addr);
		/* XXX: TODO */
		/* struct eth_pdata *pdata = dev_get_platdata(dev); */
		/* memcpy(port->dev_addr, pdata->enetaddr, ETH_ALEN); */
		mac_dev_pause_set(mac_dev, phy_dev->pause_rx, phy_dev->pause_tx,
				  eth_addr);
		mac_dev_enable(mac_dev);
#if defined(CONFIG_BCMBCA_IKOS)
		mac_dev_loopback_set(mac_dev, MAC_LOOPBACK_LOCAL);  //dbg: mac lpbk since no actual phy
#endif
	}
}

static void phy_update_active_port(mac_dev_t *mac_dev, int start_idx)
{
	int i;

	if (mac_dev && mac_dev->mac_drv->mac_type == MAC_TYPE_XPORT) {
		crossbow_active_port = mac_dev->mac_id;
		return;
	}

	for (i = start_idx + 1; i < dt_get_ports_num(); i++) {
		mac_dev_t *xport_mac = dt_get_mac_dev(i);

		if (xport_mac && xport_mac->mac_drv->mac_type == MAC_TYPE_XPORT) {
			crossbow_active_port = xport_mac->mac_id;
			return;
		}
	}
}

static void phy_poll(void)
{
	int i, link;
	phy_speed_t speed;

	for (i = 0; i < dt_get_ports_num(); i++) {
		mac_dev_t *mac_dev = dt_get_mac_dev(i);
		phy_dev_t *phy_dev = dt_get_phy_dev(i);

		if (!phy_dev)
			continue;

		link = phy_dev->link;
#if defined(CONFIG_BCMBCA_IKOS)
		phy_dev->speed = PHY_SPEED_2500;
#endif
		speed = phy_dev->speed;
		phy_dev_read_status(phy_dev);

		if (link != phy_dev->link || speed != phy_dev->speed) {
			phy_dev_status_propagate(phy_dev);
#if defined(CONFIG_BCM6765)
			/* 6765 XPHY XGMII mode workaround interop issue */
			if (i == 0) {
#define LFH_P0_CTRL (volatile uint32_t *)0x80474B00
#define LFH_XGMII_SEL                       0x20
#define LFH_XGMII_SEL_OVRD                  0x40

				if (phy_dev->link && !phy_dev_is_xgmii_mode(phy_dev))
					*LFH_P0_CTRL &= ~LFH_XGMII_SEL;
				else
					*LFH_P0_CTRL |= LFH_XGMII_SEL;
				*LFH_P0_CTRL |= LFH_XGMII_SEL_OVRD;
			}
#endif
			mac_set_cfg_by_phy(phy_dev, mac_dev);
			phy_dev_print_status(phy_dev);
			if (phy_dev->link && crossbow_env_active_port < 0) {
				phy_update_active_port(mac_dev, i);
				pr_crit("set active_port to %ld (xport)\n", crossbow_active_port);
			}
		}
	}
}

inline void ETHSW_OPEN(struct udevice *ethsw_devp[], bcm_ethsw_ops_t *ethsw_ops[])
{
	int i;

	for (i = 0; i < MAX_ETHSW; i++) {
		if (ethsw_devp[i])
			ethsw_ops[i]->open(ethsw_devp[i]);
	}

	udelay(100);

	i = dt_probe();
	if (i)
		pr_err("device tree probe failed!!\n");
	register_cli_job_cb(1000, phy_poll);
#if defined(CONFIG_BCMBCA_IKOS)
	phy_poll();  //dbg: kick phy
#endif
}

inline void ETHSW_CLOSE(struct udevice *ethsw_devp[], bcm_ethsw_ops_t *ethsw_ops[])
{
	int i;

	for (i = 0; i < MAX_ETHSW; i++) {
		if (ethsw_devp[i])
			ethsw_ops[i]->close(ethsw_devp[i]);
	}
}

extern void __iomem *mdio_reg_base;

inline void ETHSW_PROBE(struct udevice *dev, struct udevice *ethsw_devp[], bcm_ethsw_ops_t *ethsw_ops[])
{
	int i, size;
	uint phandle_id;
	const fdt32_t *list;
	struct udevice *mdio_dev;
	// probe and init mdio before external switch probe
	uclass_get_device_by_driver(UCLASS_MISC, DM_DRIVER_GET(brcm_mdio), &mdio_dev);
	phy_set_mdio_base(mdio_reg_base);

	/* look for the switch driver */
	for (i = 0; i < MAX_ETHSW; i++) {
		ethsw_devp[i] = NULL;
		list = dev_read_prop(dev, (i) ? "ethsw_ext" : "ethsw", &size);
		if (size > 0) {
			phandle_id = fdt32_to_cpu(*list);
			if (!uclass_get_device_by_phandle_id(UCLASS_NOP, phandle_id,
							     &ethsw_devp[i])) {
				pr_cont("%s eth switch found, name %s driver name %s\n",
					i ? "ext" : "", ethsw_devp[i]->name,
					ethsw_devp[i]->driver->name);
				ethsw_ops[i] = dev_get_priv(ethsw_devp[i]);
				ethsw_ops[i]->init(ethsw_devp[i]);
			}
		}
	}
}

int bcmbca_eth_phy_status(void)
{
	int i;
	u32 phyid;

	pr_cont("|======================================================================================|\n");
	pr_cont("|  Id |  State  |   Phy   | Addr |   Speed   | Duplex | Flowctl  |   Bus   |   PHYID   |\n");
	pr_cont("|======================================================================================|\n");

	for (i = 0; i < dt_get_ports_num(); i++) {
		phy_dev_t *phy_dev = dt_get_phy_dev(i);

		if (phy_dev && phy_dev->cascade_prev)
			phy_dev = phy_dev->cascade_prev;
		while (phy_dev) {
			pr_cont("| %2d  ", i);

			phy_dev_phyid_get(phy_dev, &phyid);

			pr_cont("| %s%s ", " ", phy_dev->link ?
				" Up   " : " Down ");
			pr_cont("| %7s ", phy_dev->phy_drv->name);
			pr_cont("| 0x%02x ", phy_dev->addr);
			pr_cont("| %9s ", phy_dev->speed == PHY_SPEED_UNKNOWN ? "" :
				phy_dev_speed_to_str(phy_dev->speed));
			pr_cont("| %5s  ", phy_dev->duplex == PHY_DUPLEX_UNKNOWN ? "" :
				phy_dev_duplex_to_str(phy_dev->duplex));
			pr_cont("|  %4s    ",
				phy_dev_flowctrl_to_str(phy_dev->pause_rx,
							phy_dev->pause_tx));
			pr_cont("| %7s ", phy_dev->mii_type == PHY_MII_TYPE_UNKNOWN ? ""
				: phy_dev_mii_type_to_str(phy_dev->mii_type));
			pr_cont("| %04x:%04x ", phyid >> 16, phyid & 0xffff);
			pr_cont("|\n");
			phy_dev = phy_dev->cascade_next;
		}
	}

	pr_cont("|======================================================================================|\n");

	return 0;
}

int bcmbca_eth_mac_status(void)
{
	int i;

	pr_cont("|======================================================================================|\n");
	pr_cont("|  Id |  State  |   Mac   | Addr |   Speed   | Duplex | Flowctl |  RX Pkt  |   TX Pkt  |\n");
	pr_cont("|======================================================================================|\n");

	for (i = 0; i < dt_get_ports_num(); i++) {
		mac_dev_t *mac_dev = dt_get_mac_dev(i);
		mac_cfg_t mac_cfg = {};
		mac_stats_t mac_stats = {};
		int pause_rx = 0, pause_tx = 0;

		if (!mac_dev)
			continue;

		if (mac_dev_cfg_get(mac_dev, &mac_cfg)) {
			pr_err("Failed to get MAC configuration\n");
			continue;
		}

		if (mac_dev_stats_get(mac_dev, &mac_stats)) {
			pr_err("Failed to get MAC statistics\n");
			continue;
		}

		mac_dev_pause_get(mac_dev, &pause_rx, &pause_tx);

		pr_crit("| %2d  ", i);
		pr_cont("| %s%s ", " ",
			mac_dev->enabled ? " Up   " : " Down ");
		pr_cont("| %7s ", mac_dev->mac_drv->name);
		pr_cont("|%c0x%02x ",
			(mac_dev->mac_drv->mac_type == MAC_TYPE_XPORT &&
			 mac_dev->mac_id == (int)crossbow_active_port) ? '*' : ' ',
			mac_dev->mac_id);
		pr_cont("| %9s ", !mac_dev->enabled ||
			mac_cfg.speed == MAC_SPEED_UNKNOWN ? "" :
			phy_dev_speed_to_str(mac_cfg.speed));
		pr_cont("| %5s  ", !mac_dev->enabled ||
			mac_cfg.duplex == MAC_DUPLEX_UNKNOWN ? "" :
			phy_dev_duplex_to_str(mac_cfg.duplex));
		pr_cont("|  %4s   ", mac_dev->enabled ?
			phy_dev_flowctrl_to_str(pause_rx, pause_tx) : "");
		pr_cont("| %08lld ", mac_stats.rx_packet);
		pr_cont("| %08lld ", mac_stats.tx_packet);
		pr_cont(" |\n");
	}

	pr_cont("|======================================================================================|\n");

	return 0;
}

int do_eth_print_status(struct cmd_tbl *cmdtp, int flag, int argc,
			char *const argv[])
{
	char *cmd = NULL;

	if (argc == 2)
		cmd = argv[1];

	if (argc > 2)
		return cmd_usage(cmdtp);

	if (!cmd || !strcmp(cmd, "mac"))
		bcmbca_eth_mac_status();

	if (!cmd || !strcmp(cmd, "phy"))
		bcmbca_eth_phy_status();

	return 0;
}

U_BOOT_CMD(eth_status, 7, 0, do_eth_print_status,
	   "Broadcom BCA eth controller management",
	   "eth_status [type]\n"
	   " - Print the Ethernet network driver status tables\n"
	   " - Argument can be phy or mac. If no argument provided, both tables will be printed\n");
