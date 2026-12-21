/*
   Copyright (c) 2026 Broadcom Limited
   All Rights Reserved

    <:label-BRCM:2026:DUAL/GPL:standard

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

#include <linux/bcm_log.h>
#include <linux/spinlock.h>
#include <linux/delay.h>
#include "pm_drv_defs.h"
#include "phymod/phymod.h"
#include "phymod/phymod_util.h"
#include "phymod/phymod_diagnostics.h"
#include "pm_drv_pm10_cfg.h"
#include "pm_drv_pm10_reg_access.h"
#include "pm_ag_drv_pma10_pma_top.h"
#include "pm_ag_drv_pma10_pm_regs.h"
#include "pm_ag_drv_pma10_pfb.h"
#include "pm_ag_drv_pm10_xlport.h"
#include "pm_ag_drv_pm10_xlmac.h"
#include "pm_ag_drv_pm10_xlmib.h"
#include "phymod/chip/merlin7.h"
#include "phymod/chip/merlin7/tier1/public/merlin7_tsc_fields_public.h"
#include "phymod/chip/merlin7/tier1/merlin7_cfg_seq.h"
#include "phymod/chip/merlin7/tier1/merlin7_tsc_diag.h"

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
void pm10_diag_serdes_register(phymod_access_t *access, int instance);
#endif

static phymod_bus_t pm10_bus;
static phymod_core_access_t pm10_core_access[PM10_CORES];
static phymod_phy_access_t pm10_phy_access[PM10_CORES][PM10_LANES];
static int core_initialized[PM10_CORES];
static pm10_lane_mode_t lane_mode[PM10_CORES][PM10_LANES];

static spinlock_t pm10_cfg_lock[PM10_CORES];

static phymod_interface_t lane_mode_to_interface_type(pm10_lane_mode_t mode)
{
	switch (mode) {
	case PM_LANE_MODE_10:
	case PM_LANE_MODE_100:
	case PM_LANE_MODE_1000:
	case PM_LANE_MODE_2500:
	case PM_LANE_MODE_5000:
	case PM_LANE_MODE_10000:
		return phymodInterfaceXFI;
	default:
		break;
	}

	return 0;
}

static uint32_t lane_mode_to_rate(pm10_lane_mode_t mode)
{
	switch (mode) {
	case PM_LANE_MODE_10:
		return 10;
	case PM_LANE_MODE_100:
		return 100;
	case PM_LANE_MODE_1000:
		return 1000;
	case PM_LANE_MODE_2500:
		return 2500;
	case PM_LANE_MODE_5000:
		return 5000;
	case PM_LANE_MODE_10000:
		return 10000;
	default:
		break;
	}

	return 0;
}

phymod_tsce_pll_multiplier_t lane_mode_to_pll_divider(pm10_lane_mode_t mode)
{
	switch (mode) {
	case PM_LANE_MODE_10:
	case PM_LANE_MODE_100:
	case PM_LANE_MODE_1000:
	case PM_LANE_MODE_2500:
		return phymod_TSCE_PLL_DIV80;
	case PM_LANE_MODE_5000:
	case PM_LANE_MODE_10000:
		return phymod_TSCE_PLL_DIV66;
	default:
		break;
	}

	return phymod_TSCE_PLL_Count;
}

static phymod_interface_t lane_mode_to_speed_mode(pm10_lane_mode_t mode)
{
	switch (mode) {
	case PM_LANE_MODE_10:
		return XLMAC_MODE__SPEED_MODE_LINK_10M;
	case PM_LANE_MODE_100:
		return XLMAC_MODE__SPEED_MODE_LINK_100M;
	case PM_LANE_MODE_1000:
		return XLMAC_MODE__SPEED_MODE_LINK_1G;
	case PM_LANE_MODE_2500:
		return XLMAC_MODE__SPEED_MODE_LINK_2G5;
	case PM_LANE_MODE_5000:
		return XLMAC_MODE__SPEED_MODE_LINK_5G;
	case PM_LANE_MODE_10000:
		return XLMAC_MODE__SPEED_MODE_LINK_10G_PLUS;
	default:
		break;
	}

	return 0;
}

int pm_drv_pm10_link_status_get(uint8_t instance, uint8_t lane, uint8_t *link, uint32_t *speed)
{
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];
	uint32_t link_status = 0;

	*link = 0;
	*speed = 0;

	spin_lock_bh(&pm10_cfg_lock[instance]);

	phymod_phy_link_status_get(pa, &link_status);
	phymod_phy_link_status_get(pa, &link_status);

	*link = link_status ? 1 : 0;
	*speed = lane_mode_to_rate(lane_mode[instance][lane]);

	pm_ag_drv_pm10_xlport_lag_failover_config_set(instance, lane, *link);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return 0;
}

static int _pm_drv_pm10_phy_reg_read32(void *user_acc, uint32_t instance, uint32_t addr, uint32_t *data)
{
	return pm_drv_pm10_phy_reg_read32(instance, addr, data);
}

static int _pm_drv_pm10_phy_reg_write32(void *user_acc, uint32_t instance, uint32_t addr, uint32_t data)
{
	return pm_drv_pm10_phy_reg_write32(instance, addr, data);
}

static int _pm10_bus_access_init(void)
{
	phymod_bus_t_init(&pm10_bus);
	pm10_bus.bus_name = "pm10_bus";
	pm10_bus.read = _pm_drv_pm10_phy_reg_read32;
	pm10_bus.write = _pm_drv_pm10_phy_reg_write32;
	PHYMOD_BUS_CAP_WR_MODIFY_SET(&pm10_bus);
	PHYMOD_BUS_CAP_LANE_CTRL_SET(&pm10_bus);

	return 0;
}

static int _pm10_core_access_init(uint8_t instance)
{
	phymod_core_access_t *ca = &pm10_core_access[instance];

	phymod_core_access_t_init(ca);
	ca->type = phymodDispatchTypeTsce7;
	PHYMOD_ACC_BUS(&ca->access) = &pm10_bus;
	PHYMOD_ACC_ADDR(&ca->access) = instance;
	PHYMOD_ACC_LANE_MASK(&ca->access) = 0xf;
	ca->access.user_acc = &(ca->access);

	return 0;
}

static int _pm10_lane_access_init(uint8_t instance, uint8_t lane)
{
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];

	phymod_phy_access_t_init(pa);
	pa->type = phymodDispatchTypeTsce7;
	PHYMOD_ACC_BUS(&pa->access) = &pm10_bus;
	PHYMOD_ACC_ADDR(&pa->access) = instance;
	PHYMOD_ACC_LANE_MASK(&pa->access) = BIT(lane);
	pa->access.user_acc = &(pa->access);

	return 0;
}

typedef enum {
	PM10_INTERNAL_REFCLK,
	PM10_XTAL_REFCLK,
	PM10_EXTERNAL_REFCLK,
	PM10_EXTERNAL_REFCLK_WITH_ON_CHIP_TERM,
	PM10_RESERVED,
	PM10_INTERNAL_LC_REF,
} pm10_refclk_sel;

static int _pm10_config_pm_clocks(uint8_t instance)
{
	pma10_pm_regs_pm_config1 pm_config1 = {};

	pm_ag_drv_pma10_pm_regs_pm_config1_get(instance, &pm_config1);
	pm_config1.refsel = PM10_INTERNAL_REFCLK;
	pm_ag_drv_pma10_pm_regs_pm_config1_set(instance, &pm_config1);

	return 0;
}

static int _pm10_xlport_init(uint8_t instance)
{
	xlport_xgxs0_ctrl_reg ctrl_reg = {};
	xlport_mac_control mac_control = {};
	xlport_mode_reg mode_reg = {};
	int lane = 0;
	int err = 0;

	err |= pm_ag_drv_pm10_xlport_enable_reg_set(instance, 1, 1, 1, 1);

	err |= pm_ag_drv_pm10_xlport_xgxs0_ctrl_reg_get(instance, &ctrl_reg);
	ctrl_reg.iddq = 0;
	ctrl_reg.pwrdwn = 1;
	ctrl_reg.rstb_hw = 0;
	ctrl_reg.refin_en = 0;
	ctrl_reg.refout_en = 1;
	err |= pm_ag_drv_pm10_xlport_xgxs0_ctrl_reg_set(instance, &ctrl_reg);

	for (lane = 0; lane < PM10_LANES; lane++)
	{
		pm_ag_drv_pm10_xlport_config_set(instance, lane, 0, 0, 0);
	}

	err |= pm_ag_drv_pm10_xlport_mode_reg_get(instance, &mode_reg);
	mode_reg.egr_1588_timestamping_mode = 1;
	err |= pm_ag_drv_pm10_xlport_mode_reg_set(instance, &mode_reg);

	err |= pm_ag_drv_pm10_xlport_mac_control_get(instance, &mac_control);
	mac_control.xmac0_reset = 0;
	err |= pm_ag_drv_pm10_xlport_mac_control_set(instance, &mac_control);

	ctrl_reg.iddq = 1;
	ctrl_reg.pwrdwn = 1;
	ctrl_reg.rstb_hw = 0;
	err |= pm_ag_drv_pm10_xlport_xgxs0_ctrl_reg_set(instance, &ctrl_reg);

	ctrl_reg.iddq = 0;
	ctrl_reg.pwrdwn = 1;
	ctrl_reg.rstb_hw = 0;
	err |= pm_ag_drv_pm10_xlport_xgxs0_ctrl_reg_set(instance, &ctrl_reg);

	ctrl_reg.iddq = 0;
	ctrl_reg.pwrdwn = 0;
	ctrl_reg.rstb_hw = 1;
	err |= pm_ag_drv_pm10_xlport_xgxs0_ctrl_reg_set(instance, &ctrl_reg);

	return err;
}

static int _pm10_lane_power_set(phymod_phy_access_t *pa, uint8_t power_up)
{
	int err = 0;
	phymod_phy_power_t phy_power;

	phy_power.rx = power_up ? phymodPowerOn : phymodPowerOff;
	phy_power.tx = power_up ? phymodPowerOn : phymodPowerOff;

	err |= phymod_phy_power_set(pa, &phy_power);
	err |= wr_merlin7_tsc_afe_rx_pwrdn_frc_val(&pa->access, power_up ? 0 : 1);
	err |= wr_merlin7_tsc_afe_tx_pwrdn_frc_val(&pa->access, power_up ? 0 : 1);
	err |= wr_merlin7_tsc_ln_rx_s_pwrdn(&pa->access, power_up ? 0 : 1);
	err |= wr_merlin7_tsc_ln_tx_s_pwrdn(&pa->access, power_up ? 0 : 1);

	return err;
}

static int _pm10_core_init(uint8_t instance)
{
	phymod_core_access_t *ca = &pm10_core_access[instance];
	phymod_phy_access_t *pa = (void *)&pm10_core_access[instance];
	phymod_core_init_config_t core_init_config = {};
	phymod_core_status_t core_status = {};
	phymod_phy_inf_config_t phy_interface_config = {};
	uint32_t from_lane_map[] = { 0, 1, 2, 3 };
	uint32_t to_lane_map[] = { 0, 1, 2, 3 };
	int i;

	phymod_core_init_config_t_init(&core_init_config);
	core_init_config.lane_map.num_of_lanes = PM10_LANES;

	for (i = 0; i < PM10_LANES; i++)
	{
		core_init_config.lane_map.lane_map_rx[from_lane_map[i]] = to_lane_map[i];
		core_init_config.lane_map.lane_map_tx[from_lane_map[i]] = to_lane_map[i];
	}

	PHYMOD_CORE_INIT_F_FIRMWARE_LOAD_VERIFY_SET(&core_init_config);
	core_init_config.interface = phy_interface_config;
	phymod_core_init(ca, &core_init_config, &core_status);
	_pm10_lane_power_set(pa, 0);

	return 0;
}

static int _pm10_lane_init(uint8_t instance, uint8_t lane, pm10_lane_mode_t mode)
{
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];
	phymod_phy_init_config_t phy_init_config = {};
	phymod_phy_inf_config_t phy_interface_config = {};

	_pm10_lane_power_set(pa, 1);
	merlin7_lane_hard_soft_reset_release(&pa->access, 0);
	merlin7_lane_hard_soft_reset_release(&pa->access, 1);
	mdelay(10);

	phymod_phy_init_config_t_init(&phy_init_config);
	phymod_phy_media_type_tx_get(pa, phymodMediaTypeMid, phy_init_config.tx);
	phymod_phy_init(pa, &phy_init_config);
	mdelay(10);

	phymod_phy_inf_config_t_init(&phy_interface_config);
	phy_interface_config.interface_type = lane_mode_to_interface_type(mode);
	phy_interface_config.data_rate = lane_mode_to_rate(mode);
	phy_interface_config.pll_divider_req = lane_mode_to_pll_divider(mode);
	phy_interface_config.ref_clock = phymodRefClk156Mhz;
	PHYMOD_INTF_MODES_FIBER_SET(&phy_interface_config);
	phymod_phy_interface_config_set(pa, 0, &phy_interface_config);
	mdelay(10);

	return 0;
}

typedef enum {
	FLOW_CONTROL_MODE_FLOW_CONTROL_NONE = 0, /* No flow control of any kind. */
	FLOW_CONTROL_MODE_PAUSE = 1, /* Pause type flow control */
	FLOW_CONTROL_MODE_PFC = 2, /* PFC type flow control */
} flow_control_mode_t;

static int _pm10_xlmac_init(uint8_t instance, uint8_t lane, pm10_lane_mode_t mode)
{
	int err = 0;
	int speed_mode = lane_mode_to_speed_mode(mode);
	flow_control_mode_t flow_control_mode = FLOW_CONTROL_MODE_FLOW_CONTROL_NONE;

	xlmac_ctrl ctrl = {
		.tx_en = 0,
		.rx_en = 0,
		.local_lpbk = 0,
		.remove_failover_lpbk = 0,
		.lag_failover_en = 0,
		.soft_reset = 1,
		.local_lpbk_leak_enb = 0,
		.rs_soft_reset = 0,
		.xgmii_ipg_check_disable = 0,
		.sw_link_status = 1,
		.link_status_select = 0,
		.extended_hig2_en = 1,
	};

	xlmac_rx_ctrl rx_ctrl = {
		.strip_crc = 0,
		.strict_preamble = 1,
		.runt_threshold = 0x40,
		.rx_pass_ctrl = 1,
		.rx_pass_pause = 0,
		.rx_pass_pfc = 0,
	};

	xlmac_tx_ctrl tx_ctrl = {
		.crc_mode = XLMAC_TX_CTRL__CRC_MODE_PER_PKT_MODE,
		.discard = 0,
		.tx_any_start = 0,
		.pad_en = 0,
		.pad_threshold = 0x40,
		.average_ipg = 0xC,
		.throt_num = 0,
		.throt_denom = 0,
		.tx_preamble_length = 8,
		.ep_discard = 0,
		.tx_threshold = 0x1,
	};

	xlmac_rx_lss_ctrl rx_lss_ctrl = {
		.local_fault_disable = 0,
		.remote_fault_disable = 0,
		.link_interruption_disable = 0,
		.drop_tx_data_on_local_fault = 1,
		.drop_tx_data_on_remote_fault = 0,
		.drop_tx_data_on_link_interrupt = 0,
		.reset_flow_control_timers_on_link_down = 0,
	};

	xlmac_pause_ctrl pause_ctrl = {
		.pause_refresh_timer = 0xff00,
		.pause_refresh_en = 1,
		.tx_pause_en = (flow_control_mode == FLOW_CONTROL_MODE_PAUSE),
		.rx_pause_en = (flow_control_mode == FLOW_CONTROL_MODE_PAUSE),
		.pause_xoff_timer = 0xffff,
	};

	xlmac_pfc_ctrl pfc_ctrl = {
		.pfc_refresh_timer = 0xc000,
		.pfc_xoff_timer = 0xffff,
		.pfc_refresh_en = 0,
		.force_pfc_xon = 0,
		.pfc_stats_en = 1,
		.rx_pfc_en = (flow_control_mode == FLOW_CONTROL_MODE_PFC),
		.tx_pfc_en = (flow_control_mode == FLOW_CONTROL_MODE_PFC)
	};

	err |= pm_ag_drv_pm10_xlmac_ctrl_set(instance, lane, &ctrl);
	err |= pm_ag_drv_pm10_xlmac_mode_set(instance, lane, XLMAC_MODE__HDR_MODE_IEEE, 0, speed_mode);
	ctrl.soft_reset = 0;
	err |= pm_ag_drv_pm10_xlmac_ctrl_set(instance, lane, &ctrl);
	err |= pm_ag_drv_pm10_xlmac_rx_ctrl_set(instance, lane, &rx_ctrl);
	err |= pm_ag_drv_pm10_xlmac_rx_max_size_set(instance, lane, 0x2710);
	err |= pm_ag_drv_pm10_xlmac_tx_ctrl_set(instance, lane, &tx_ctrl);
	err |= pm_ag_drv_pm10_xlmac_rx_lss_ctrl_set(instance, lane, &rx_lss_ctrl);
	err |= pm_ag_drv_pm10_xlmac_tx_mac_sa_set(instance, lane, 0x0);
	err |= pm_ag_drv_pm10_xlmac_rx_mac_sa_set(instance, lane, 0x0);
	err |= pm_ag_drv_pm10_xlmac_rx_vlan_tag_set(instance, lane, 0x8100, 0x8100, 1, 1);
	err |= pm_ag_drv_pm10_xlmac_pause_ctrl_set(instance, lane, &pause_ctrl);
	err |= pm_ag_drv_pm10_xlmac_pfc_ctrl_set(instance, lane, &pfc_ctrl);
	err |= pm_ag_drv_pm10_xlmac_pfc_type_set(instance, lane, 0x8808);
	err |= pm_ag_drv_pm10_xlmac_pfc_opcode_set(instance, lane, 0x101);
	err |= pm_ag_drv_pm10_xlmac_pfc_da_set(instance, lane, 0x180c2000001);

	return err;
}

static int _pm10_xlmac_mib_ctrl_init(uint8_t instance, uint8_t lane)
{
	int err = 0;

	err |= pm_ag_drv_pm10_xlport_xgxs_counter_mode_set(instance, XLPORT_XGXS_COUNTER_MODE__CNT_MODE_COR_N_SATURATE);

	return err;
}

static int _pm10_xlmib_stats_clear(uint8_t instance, uint8_t lane)
{
	int err = 0;
	uint64_t count = 0;

	err |= pm_ag_drv_pm10_xlmib_grx64_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx127_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx255_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx511_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx1023_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx1518_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx1522_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx2047_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx4095_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx9216_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grx16383_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxpkt_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxuca_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxmca_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxbca_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxfcs_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxcf_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxpp_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxpf_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxuo_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxwsa_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxaln_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxflr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxfrerr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxfcr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxovr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxjbr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxmtue_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxmcrc_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxprm_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxvln_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxdvln_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxtrfu_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxpok_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxschcrc_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxbyt_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxrpkt_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxund_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxfrg_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxrbyt_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_grxuo_set(instance, lane, count);

	err |= pm_ag_drv_pm10_xlmib_gtx64_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx127_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx255_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx511_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx1023_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx1518_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx1522_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx2047_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx4095_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx9216_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtx16383_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxpok_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxpkt_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxuca_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxmca_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxbca_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxpf_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxjbr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxfcs_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxcf_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxovr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxdfr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxedf_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxscl_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxmcl_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxlcl_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxxcl_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxfrg_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxerr_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxvln_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxdvln_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxrpkt_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxufl_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxncl_set(instance, lane, count);
	err |= pm_ag_drv_pm10_xlmib_gtxbyt_set(instance, lane, count);

	return err;
}

int pm_drv_pm10_stats_get(uint8_t instance, uint8_t lane, pm10_stats_t *stats)
{
	int err = 0;

	if (!lane_mode[instance][lane])
		return 0;

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= pm_ag_drv_pm10_xlmib_grx64_get(instance, lane, &stats->GRX64);
	err |= pm_ag_drv_pm10_xlmib_grx127_get(instance, lane, &stats->GRX127);
	err |= pm_ag_drv_pm10_xlmib_grx255_get(instance, lane, &stats->GRX255);
	err |= pm_ag_drv_pm10_xlmib_grx511_get(instance, lane, &stats->GRX511);
	err |= pm_ag_drv_pm10_xlmib_grx1023_get(instance, lane, &stats->GRX1023);
	err |= pm_ag_drv_pm10_xlmib_grx1518_get(instance, lane, &stats->GRX1518);
	err |= pm_ag_drv_pm10_xlmib_grx1522_get(instance, lane, &stats->GRX1522);
	err |= pm_ag_drv_pm10_xlmib_grx2047_get(instance, lane, &stats->GRX2047);
	err |= pm_ag_drv_pm10_xlmib_grx4095_get(instance, lane, &stats->GRX4095);
	err |= pm_ag_drv_pm10_xlmib_grx9216_get(instance, lane, &stats->GRX9216);
	err |= pm_ag_drv_pm10_xlmib_grx16383_get(instance, lane, &stats->GRX16383);
	err |= pm_ag_drv_pm10_xlmib_grxpkt_get(instance, lane, &stats->GRXPKT);
	err |= pm_ag_drv_pm10_xlmib_grxuca_get(instance, lane, &stats->GRXUCA);
	err |= pm_ag_drv_pm10_xlmib_grxmca_get(instance, lane, &stats->GRXMCA);
	err |= pm_ag_drv_pm10_xlmib_grxbca_get(instance, lane, &stats->GRXBCA);
	err |= pm_ag_drv_pm10_xlmib_grxfcs_get(instance, lane, &stats->GRXFCS);
	err |= pm_ag_drv_pm10_xlmib_grxcf_get(instance, lane, &stats->GRXCF);
	err |= pm_ag_drv_pm10_xlmib_grxpp_get(instance, lane, &stats->GRXPP);
	err |= pm_ag_drv_pm10_xlmib_grxpf_get(instance, lane, &stats->GRXPF);
	err |= pm_ag_drv_pm10_xlmib_grxuo_get(instance, lane, &stats->GRXUDA);
	err |= pm_ag_drv_pm10_xlmib_grxwsa_get(instance, lane, &stats->GRXWSA);
	err |= pm_ag_drv_pm10_xlmib_grxaln_get(instance, lane, &stats->GRXALN);
	err |= pm_ag_drv_pm10_xlmib_grxflr_get(instance, lane, &stats->GRXFLR);
	err |= pm_ag_drv_pm10_xlmib_grxfrerr_get(instance, lane, &stats->GRXFRERR);
	err |= pm_ag_drv_pm10_xlmib_grxfcr_get(instance, lane, &stats->GRXFCR);
	err |= pm_ag_drv_pm10_xlmib_grxovr_get(instance, lane, &stats->GRXOVR);
	err |= pm_ag_drv_pm10_xlmib_grxjbr_get(instance, lane, &stats->GRXJBR);
	err |= pm_ag_drv_pm10_xlmib_grxmtue_get(instance, lane, &stats->GRXMTUE);
	err |= pm_ag_drv_pm10_xlmib_grxmcrc_get(instance, lane, &stats->GRXMCRC);
	err |= pm_ag_drv_pm10_xlmib_grxprm_get(instance, lane, &stats->GRXPRM);
	err |= pm_ag_drv_pm10_xlmib_grxvln_get(instance, lane, &stats->GRXVLN);
	err |= pm_ag_drv_pm10_xlmib_grxdvln_get(instance, lane, &stats->GRXDVLN);
	err |= pm_ag_drv_pm10_xlmib_grxtrfu_get(instance, lane, &stats->GRXTRFU);
	err |= pm_ag_drv_pm10_xlmib_grxpok_get(instance, lane, &stats->GRXPOK);
	err |= pm_ag_drv_pm10_xlmib_grxschcrc_get(instance, lane, &stats->GRXSCHCRC);
	err |= pm_ag_drv_pm10_xlmib_grxbyt_get(instance, lane, &stats->GRXBYT);
	err |= pm_ag_drv_pm10_xlmib_grxrpkt_get(instance, lane, &stats->GRXRPKT);
	err |= pm_ag_drv_pm10_xlmib_grxund_get(instance, lane, &stats->GRXUND);
	err |= pm_ag_drv_pm10_xlmib_grxfrg_get(instance, lane, &stats->GRXFRG);
	err |= pm_ag_drv_pm10_xlmib_grxrbyt_get(instance, lane, &stats->GRXRBYT);
	err |= pm_ag_drv_pm10_xlmib_grxuo_get(instance, lane, &stats->GRXUO);

	err |= pm_ag_drv_pm10_xlmib_gtx64_get(instance, lane, &stats->GTX64);
	err |= pm_ag_drv_pm10_xlmib_gtx127_get(instance, lane, &stats->GTX127);
	err |= pm_ag_drv_pm10_xlmib_gtx255_get(instance, lane, &stats->GTX255);
	err |= pm_ag_drv_pm10_xlmib_gtx511_get(instance, lane, &stats->GTX511);
	err |= pm_ag_drv_pm10_xlmib_gtx1023_get(instance, lane, &stats->GTX1023);
	err |= pm_ag_drv_pm10_xlmib_gtx1518_get(instance, lane, &stats->GTX1518);
	err |= pm_ag_drv_pm10_xlmib_gtx1522_get(instance, lane, &stats->GTX1522);
	err |= pm_ag_drv_pm10_xlmib_gtx2047_get(instance, lane, &stats->GTX2047);
	err |= pm_ag_drv_pm10_xlmib_gtx4095_get(instance, lane, &stats->GTX4095);
	err |= pm_ag_drv_pm10_xlmib_gtx9216_get(instance, lane, &stats->GTX9216);
	err |= pm_ag_drv_pm10_xlmib_gtx16383_get(instance, lane, &stats->GTX16383);
	err |= pm_ag_drv_pm10_xlmib_gtxpok_get(instance, lane, &stats->GTXPOK);
	err |= pm_ag_drv_pm10_xlmib_gtxpkt_get(instance, lane, &stats->GTXPKT);
	err |= pm_ag_drv_pm10_xlmib_gtxuca_get(instance, lane, &stats->GTXUCA);
	err |= pm_ag_drv_pm10_xlmib_gtxmca_get(instance, lane, &stats->GTXMCA);
	err |= pm_ag_drv_pm10_xlmib_gtxbca_get(instance, lane, &stats->GTXBCA);
	err |= pm_ag_drv_pm10_xlmib_gtxpf_get(instance, lane, &stats->GTXPF);
	err |= pm_ag_drv_pm10_xlmib_gtxjbr_get(instance, lane, &stats->GTXJBR);
	err |= pm_ag_drv_pm10_xlmib_gtxfcs_get(instance, lane, &stats->GTXFCS);
	err |= pm_ag_drv_pm10_xlmib_gtxcf_get(instance, lane, &stats->GTXCF);
	err |= pm_ag_drv_pm10_xlmib_gtxovr_get(instance, lane, &stats->GTXOVR);
	err |= pm_ag_drv_pm10_xlmib_gtxdfr_get(instance, lane, &stats->GTXDFR);
	err |= pm_ag_drv_pm10_xlmib_gtxedf_get(instance, lane, &stats->GTXEDF);
	err |= pm_ag_drv_pm10_xlmib_gtxscl_get(instance, lane, &stats->GTXSCL);
	err |= pm_ag_drv_pm10_xlmib_gtxmcl_get(instance, lane, &stats->GTXMCL);
	err |= pm_ag_drv_pm10_xlmib_gtxlcl_get(instance, lane, &stats->GTXLCL);
	err |= pm_ag_drv_pm10_xlmib_gtxxcl_get(instance, lane, &stats->GTXXCL);
	err |= pm_ag_drv_pm10_xlmib_gtxfrg_get(instance, lane, &stats->GTXFRG);
	err |= pm_ag_drv_pm10_xlmib_gtxerr_get(instance, lane, &stats->GTXERR);
	err |= pm_ag_drv_pm10_xlmib_gtxvln_get(instance, lane, &stats->GTXVLN);
	err |= pm_ag_drv_pm10_xlmib_gtxdvln_get(instance, lane, &stats->GTXDVLN);
	err |= pm_ag_drv_pm10_xlmib_gtxrpkt_get(instance, lane, &stats->GTXRPKT);
	err |= pm_ag_drv_pm10_xlmib_gtxufl_get(instance, lane, &stats->GTXUFL);
	err |= pm_ag_drv_pm10_xlmib_gtxncl_get(instance, lane, &stats->GTXNCL);
	err |= pm_ag_drv_pm10_xlmib_gtxbyt_get(instance, lane, &stats->GTXBYT);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

static int _pma10_pfb_egress_channel_configure(uint8_t pfb_idx, uint8_t fifo_idx, uint8_t ing_bb_id, uint8_t ing_ch_addr, uint8_t if_width, uint8_t reset)
{
	int err = 0;
	pma10_pfb_cfg_egr pfb_cfg_egr;

	err = pm_ag_drv_pma10_pfb_cfg_egr_get(pfb_idx, fifo_idx, &pfb_cfg_egr);    

	pfb_cfg_egr.fifo_en = 0;
	pfb_cfg_egr.init_addr_en = 0;
	err |= pm_ag_drv_pma10_pfb_cfg_egr_set(pfb_idx, fifo_idx, &pfb_cfg_egr);

	if (reset)
		return err;

	pfb_cfg_egr.my_ch_addr = fifo_idx;
	pfb_cfg_egr.ing_ch_addr = ing_ch_addr;
	pfb_cfg_egr.ing_bb_id = ing_bb_id;
	pfb_cfg_egr.init_addr_en = 1;
	pfb_cfg_egr.if_width = if_width;
	err |= pm_ag_drv_pma10_pfb_cfg_egr_set(pfb_idx, fifo_idx, &pfb_cfg_egr);

	pfb_cfg_egr.fifo_en = 1;
	err |= pm_ag_drv_pma10_pfb_cfg_egr_set(pfb_idx, fifo_idx, &pfb_cfg_egr);

	return err;
}

static uint8_t lane_to_pfb[PM10_LANES] = { 0, 0, 0, 0 };
static uint8_t lane_to_fifo[PM10_LANES] = { 0, 1, 2, 3 };
static uint8_t lane_to_bb[PM10_LANES] = { 0, 0, 0, 0 };
static uint8_t lane_to_ch[PM10_LANES] = { 1, 2, 3, 4 };

static int _pm10_pfb_init(uint8_t instance, uint8_t lane)
{
	static int init[PM10_LANES] = { 0 };

	int err = 0;
	uint8_t pfb_idx = lane_to_pfb[lane];
	uint8_t fifo_idx = lane_to_fifo[lane];
	uint8_t ing_bb_id = lane_to_bb[lane];
	uint8_t ing_ch_addr = lane_to_ch[lane];
	uint8_t if_width = 2;
	uint8_t reset = 0;

	if (init[lane])
		return 0;

	err |= _pma10_pfb_egress_channel_configure(pfb_idx, fifo_idx, ing_bb_id, ing_ch_addr, if_width, reset);
	init[lane] = 1;

	return err;
}

static int _pm10_set_credits(uint8_t instance, uint8_t lane, uint16_t set_credits)
{
	int err = 0;

	switch (lane) {
	case 0:
		err |= pm_ag_drv_pma10_pma_top_tx_if_ctrl0_set(instance, set_credits);
		break;
	case 1:
		err |= pm_ag_drv_pma10_pma_top_tx_if_ctrl1_set(instance, set_credits);
		break;
	case 2:
		err |= pm_ag_drv_pma10_pma_top_tx_if_ctrl2_set(instance, set_credits);
		break;
	case 3:
		err |= pm_ag_drv_pma10_pma_top_tx_if_ctrl3_set(instance, set_credits);
		break;
	default:
		break;
	}

	return err;
}

static int _pm10_port_init(uint8_t instance, uint8_t lane, pm10_lane_mode_t mode)
{
	
	_pm10_set_credits(instance, lane, 0);
	_pm10_xlmac_mib_ctrl_init(instance, lane);
	_pm10_xlmac_init(instance, lane, mode);
	_pm10_xlmib_stats_clear(instance, lane);
	_pm10_lane_init(instance, lane, mode);
	_pm10_pfb_init(instance, lane);

	return 0;
}

int pm_drv_pm10_init(uint8_t instance, uint8_t lane, pm10_lane_mode_t mode)
{
	if (!mode)
		return 0;

	spin_lock_bh(&pm10_cfg_lock[instance]);

	if (!core_initialized[instance])
	{
		_pm10_core_init(instance);
		core_initialized[instance] = 1;
	}

	if (lane_mode[instance][lane] != mode)
	{
		_pm10_port_init(instance, lane, mode);
		lane_mode[instance][lane] = mode;
	}

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return 0;
}

int pm_drv_pm10_diag(uint8_t instance, uint8_t lane, int level)
{
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];

	merlin7_tsc_display_config(&pa->access);
	merlin7_tsc_display_state(&pa->access);
	merlin7_tsc_display_diag_data(&pa->access, level);

	return 0;
}

int pm_drv_pm10_mac_enable_get(uint8_t instance, uint8_t lane, uint8_t *rx_en, uint8_t *tx_en)
{
	int err = 0;
	xlmac_ctrl ctrl;

	if (!lane_mode[instance][lane])
		return 0;

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= pm_ag_drv_pm10_xlmac_ctrl_get(instance, lane, &ctrl);

	*rx_en = ctrl.rx_en;
	*tx_en = ctrl.tx_en;

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_mac_enable_set(uint8_t instance, uint8_t lane, uint8_t rx_en, uint8_t tx_en)
{
	int err = 0;
	xlmac_ctrl ctrl;

	if (!lane_mode[instance][lane])
		return 0;

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= pm_ag_drv_pm10_xlmac_ctrl_get(instance, lane, &ctrl);

	ctrl.rx_en = rx_en;
	ctrl.tx_en = tx_en;

	err |= pm_ag_drv_pm10_xlmac_ctrl_set(instance, lane, &ctrl);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_mac_loopback_get(uint8_t instance, uint8_t lane, pm10_loopback_t *loopback)
{
	int err = 0;
	xlmac_ctrl ctrl; 

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= pm_ag_drv_pm10_xlmac_ctrl_get(instance, lane, &ctrl);

	if (ctrl.local_lpbk)
		*loopback = PM_LOOPBACK_LOCAL;
	else
		*loopback = PM_LOOPBACK_UNKNOWN;

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_mac_loopback_set(uint8_t instance, uint8_t lane, pm10_loopback_t loopback)
{
	int err = 0;
	xlmac_ctrl ctrl; 

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= pm_ag_drv_pm10_xlmac_ctrl_get(instance, lane, &ctrl);

	if (loopback == PM_LOOPBACK_LOCAL)
		ctrl.local_lpbk = 1;
	else
		ctrl.local_lpbk = 0;

	err |= pm_ag_drv_pm10_xlmac_ctrl_set(instance, lane, &ctrl);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_phy_loopback_get(uint8_t instance, uint8_t lane, pm10_loopback_t *loopback)
{
	int err = 0;
	uint32_t enable = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];

	spin_lock_bh(&pm10_cfg_lock[instance]);

	*loopback = PM_LOOPBACK_UNKNOWN;

	err |= phymod_phy_loopback_get(pa, phymodLoopbackGlobalPMD, &enable);
	if (enable)
		*loopback = PM_LOOPBACK_LOCAL;

	err |= phymod_phy_loopback_get(pa, phymodLoopbackRemotePMD, &enable);
	if (enable)
		*loopback = PM_LOOPBACK_REMOTE;

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_phy_loopback_set(uint8_t instance, uint8_t lane, pm10_loopback_t loopback)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= phymod_phy_loopback_set(pa, phymodLoopbackGlobalPMD, loopback == PM_LOOPBACK_LOCAL);
	err |= phymod_phy_loopback_set(pa, phymodLoopbackRemotePMD, loopback == PM_LOOPBACK_REMOTE);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_phy_power_set(uint8_t instance, uint8_t lane, uint8_t enable)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];

	spin_lock_bh(&pm10_cfg_lock[instance]);

	if (enable)
		err |= _pm10_port_init(instance, lane, lane_mode[instance][lane]);
	else
		err |= _pm10_lane_power_set(pa, 0);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_txfir_cfg_get(uint8_t instance, uint8_t lane, int8_t *pre, int8_t *main, int8_t *post1, int8_t *post2, int8_t *hpf)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];
	phymod_tx_t tx = {};

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= phymod_phy_tx_get(pa, &tx);

	*pre = tx.pre;
	*main = tx.main;
	*post1 = tx.post;
	*post2 = tx.post2;
	*hpf = 0;

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_txfir_cfg_set(uint8_t instance, uint8_t lane, int8_t pre, int8_t main, int8_t post1, int8_t post2, int8_t hpf)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];
	phymod_tx_t tx = {};

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= phymod_phy_tx_get(pa, &tx);

	tx.pre = pre;
	tx.main = main;
	tx.post = post1;
	tx.post2 = post2;

	err |= phymod_phy_tx_set(pa, &tx);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

static phymod_prbs_poly_t param_to_poly(uint8_t param)
{
	switch (param) {
	case 7:
		return phymodPrbsPoly7;
	case 9:
		return phymodPrbsPoly9;
	case 11:
		return phymodPrbsPoly11;
	case 15:
		return phymodPrbsPoly15;
	case 23:
		return phymodPrbsPoly23;
	case 31:
		return phymodPrbsPoly31;
	case 58:
		return phymodPrbsPoly58;
	default:
		break;
	}

	return phymodPrbsPolyCount;
}

int pm_drv_pm10_prbs(uint8_t instance, uint8_t lane, uint8_t param)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];
	phymod_prbs_t prbs_cfg = {};
	phymod_prbs_status_t status = {};

	spin_lock_bh(&pm10_cfg_lock[instance]);

	if (!param)
	{
		err |= phymod_phy_prbs_enable_set(pa, PHYMOD_PRBS_DIRECTION_TX, 0);
		err |= phymod_phy_prbs_enable_set(pa, PHYMOD_PRBS_DIRECTION_RX, 0);
		printk("PRBS disabled\n");

		goto Exit;
	}

	prbs_cfg.poly = param_to_poly(param);
	if (prbs_cfg.poly == phymodPrbsPolyCount)
		goto Status;

	err |= phymod_phy_prbs_config_set(pa, PHYMOD_PRBS_DIRECTION_TX, &prbs_cfg);
	err |= phymod_phy_prbs_config_set(pa, PHYMOD_PRBS_DIRECTION_RX, &prbs_cfg);
	err |= phymod_phy_prbs_enable_set(pa, PHYMOD_PRBS_DIRECTION_TX, 1);
	err |= phymod_phy_prbs_enable_set(pa, PHYMOD_PRBS_DIRECTION_RX, 1);
	printk("PRBS enabled\n");

Status:
	mdelay(10);
	err |= phymod_phy_prbs_status_get(pa, 0, &status);
	printk("PRBS %slocked\n", status.prbs_lock ? "" : "not ");

	if (!status.prbs_lock)
		goto Exit;

	mdelay(10);
	err |= phymod_phy_prbs_status_get(pa, 0, &status);
	printk("PRBS loss=%u errors=%u\n", status.prbs_lock_loss, status.error_count);

	mdelay(10);
	err |= phymod_phy_prbs_status_get(pa, 0, &status);
	printk("PRBS loss=%u errors=%u\n", status.prbs_lock_loss, status.error_count);

	mdelay(10);
	err |= phymod_phy_prbs_status_get(pa, 0, &status);
	printk("PRBS loss=%u errors=%u\n", status.prbs_lock_loss, status.error_count);

Exit:
	spin_unlock_bh(&pm10_cfg_lock[instance]);
	return err;
}

int pm_drv_pm10_mac_pause_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en)
{
	int err = 0;
	xlmac_pause_ctrl pause_ctrl;

	err |= pm_ag_drv_pm10_xlmac_pause_ctrl_get(instance, lane, &pause_ctrl);
	*rx_en = pause_ctrl.rx_pause_en;
	*tx_en = pause_ctrl.tx_pause_en;

	return err;
}

int pm_drv_pm10_mac_pause_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en)
{
	int err = 0;
	xlmac_pause_ctrl pause_ctrl;

	pause_ctrl.rx_pause_en = rx_en;
	pause_ctrl.tx_pause_en = tx_en;
	err |= pm_ag_drv_pm10_xlmac_pause_ctrl_set(instance, lane, &pause_ctrl);

	return err;
}

int pm_drv_pm10_mac_pfc_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en)
{
	int err = 0;
	xlmac_rx_ctrl rx_ctrl;

	err |= pm_ag_drv_pm10_xlmac_rx_ctrl_get(instance, lane, &rx_ctrl);
	*rx_en = 0;
	*tx_en = rx_ctrl.rx_pass_ctrl;

	return err;
}

int pm_drv_pm10_mac_pfc_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en)
{
	int err = 0;
	xlmac_rx_ctrl rx_ctrl;

	rx_ctrl.rx_pass_ctrl = tx_en;
	err |= pm_ag_drv_pm10_xlmac_rx_ctrl_set(instance, lane, &rx_ctrl);

	return err;
}

int pm_drv_pm10_mac_mtu_set(uint8_t instance, uint8_t lane, int mtu)
{
	int err = 0;

	err |= pm_ag_drv_pm10_xlport_cntmaxsize_set(instance, lane, mtu);

	return err;
}

int pm_drv_pm10_timesync_interrupt_enable_get(uint8_t instance, uint8_t lane, uint8_t *enable)
{
	int err = 0;
	uint32_t _enable = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= phymod_phy_interrupt_enable_get(pa, phymodIntrTsEntryValid, &_enable);
	*enable = _enable ? 1 : 0;

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_timesync_interrupt_enable_set(uint8_t instance, uint8_t lane, uint8_t enable)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= phymod_phy_interrupt_enable_set(pa, phymodIntrTsEntryValid, enable);

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_timesync_tx_info_get(uint8_t instance, uint8_t lane, pm10_timesync_fifo_status_t *timesync_fifo_status)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm10_phy_access[instance][lane];
	phymod_ts_fifo_status_t ts_tx_info = {};

	spin_lock_bh(&pm10_cfg_lock[instance]);

	err |= phymod_ts_fifo_status_t_init(&ts_tx_info);
	err |= phymod_timesync_tx_info_get(pa, &ts_tx_info);
	timesync_fifo_status->timestamp = ts_tx_info.ts_in_fifo_lo | ((uint64_t)ts_tx_info.ts_in_fifo_hi << 32);
	timesync_fifo_status->seq_id = ts_tx_info.ts_seq_id;
	timesync_fifo_status->sub_nanosec = ts_tx_info.ts_sub_nanosec;

	spin_unlock_bh(&pm10_cfg_lock[instance]);

	return err;
}

int pm_drv_pm10_cfg_init(void)
{
	uint8_t instance = 0;
	uint8_t lane;

	_pm10_bus_access_init();
	_pm10_core_access_init(instance);

	for (lane = 0; lane < PM10_LANES; lane++)
		_pm10_lane_access_init(instance, lane);
#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
	pm10_diag_serdes_register(&pm10_core_access[instance].access, instance);
#endif
	spin_lock_init(&pm10_cfg_lock[instance]);
	pm_drv_pm10_reg_access_init();

	pm_ag_drv_pma10_pm_regs_pm_reset_set(instance, 1, 0);
	_pm10_config_pm_clocks(instance);
	_pm10_xlport_init(instance);
	pm_ag_drv_pma10_pma_top_rx_enable_set(instance, 1);
	pm_ag_drv_pma10_pma_top_tx_enable_set(instance, 1);

	return 0;
}

#if defined(CONFIG_BCM_PHYDIAG_SERDES_ETH)
void pm_drv_pm10_diag_lock(int instance)
{
	spin_lock_bh(&pm10_cfg_lock[instance]);
}

void pm_drv_pm10_diag_unlock(int instance)
{
	spin_unlock_bh(&pm10_cfg_lock[instance]);
}

int pm_drv_pm10_diag_trylock(int instance)
{
	return spin_trylock_bh(&pm10_cfg_lock[instance]);
}

int pm_drv_pm10_core_restart(uint8_t instance)
{
	int lane, err;

	merlin7_uc_active_set(&pm10_core_access[instance].access, 0);
	err = _pm10_core_init(instance);

	for (lane = 0; lane < PM10_LANES; lane++) {
		if (lane_mode[instance][lane])
			_pm10_port_init(instance, lane, lane_mode[instance][lane]);
	}

	return err;
}
#endif
