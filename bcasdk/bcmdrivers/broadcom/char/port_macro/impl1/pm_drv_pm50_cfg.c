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
#include "pm_drv_pm50_cfg.h"
#include "pm_drv_pm50_reg_access.h"
#include "pm_ag_drv_pma50_pma_top.h"
#include "pm_ag_drv_pma50_pm_regs.h"
#include "pm_ag_drv_pma50_pfb.h"
#include "pm_ag_drv_pm50_cdport.h"
#include "pm_ag_drv_pm50_cdmac.h"
#include "phymod/chip/tscbh_gen2.h"
#include "phymod/chip/blackhawk7_l8p2/tier1/public/blackhawk7_l8p2_fields_public.h"
#include "phymod/chip/blackhawk7_l8p2/tier1/blackhawk7_l8p2_diag.h"
#include "phymod/chip/blackhawk7_l8p2/tier1/blackhawk7_l8p2_cfg_seq.h"
#include "phymod/include/phymod/chip/blackhawk7_l8p2_diagnostics.h"

static phymod_bus_t pm50_bus;
static phymod_core_access_t pm50_core_access[PM50_CORES];
static phymod_phy_access_t pm50_phy_access[PM50_CORES][PM50_LANES];
static int core_initialized[PM50_CORES];
static pm50_lane_mode_t lane_mode[PM50_CORES][PM50_LANES];

static spinlock_t pm50_cfg_lock[PM50_CORES];

static uint32_t lane_mode_to_rate(pm50_lane_mode_t mode)
{
	switch (mode) {
	case PM_LANE_MODE_10000:
	case PM_LANE_MODE_10000_FEC_CL74:
		return 10000;
	case PM_LANE_MODE_25000:
	case PM_LANE_MODE_25000_FEC_CL74:
	case PM_LANE_MODE_25000_FEC_CL91:
		return 25000;
	case PM_LANE_MODE_50000:
	case PM_LANE_MODE_50000_FEC_CL91:
	case PM_LANE_MODE_50000_FEC_RS272:
	case PM_LANE_MODE_50000_FEC_RS544:
		return 50000;
	default:
		break;
	}

	return 0;
}

static phymod_phy_signalling_method_t lane_mode_to_signalling_method(pm50_lane_mode_t mode)
{
	return mode >= PM_LANE_MODE_50000 ? phymodSignallingMethodPAM4 : phymodSignallingMethodNRZ;
}

static phymod_fec_type_t lane_mode_to_fec_type(pm50_lane_mode_t mode)
{
	switch (mode) {
	case PM_LANE_MODE_10000_FEC_CL74:
		return phymod_fec_CL74;
	case PM_LANE_MODE_25000_FEC_CL74:
		return phymod_fec_CL74;
	case PM_LANE_MODE_25000_FEC_CL91:
		return phymod_fec_CL91;
	case PM_LANE_MODE_50000_FEC_CL91:
		return phymod_fec_CL91;
	case PM_LANE_MODE_50000_FEC_RS272:
		return phymod_fec_RS272;
	case PM_LANE_MODE_50000_FEC_RS544:
		return phymod_fec_RS544;
	default:
		break;
	}

	return phymod_fec_None;
}

int pm_drv_pm50_link_status_get(uint8_t instance, uint8_t lane, uint8_t *link, uint32_t *speed)
{
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];
	uint32_t link_status = 0;

	*link = 0;
	*speed = 0;

	spin_lock_bh(&pm50_cfg_lock[instance]);

	phymod_phy_link_status_get(pa, &link_status);
	phymod_phy_link_status_get(pa, &link_status);

	*link = link_status ? 1 : 0;
	*speed = lane_mode_to_rate(lane_mode[instance][lane]);

	pm_ag_drv_pm50_cdport_lag_failover_config_set(instance, lane, *link);

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return 0;
}

static int _pm_drv_pm50_phy_reg_read32(void *user_acc, uint32_t instance, uint32_t addr, uint32_t *data)
{
	return pm_drv_pm50_phy_reg_read32(instance, addr, data);
}

static int _pm_drv_pm50_phy_reg_write32(void *user_acc, uint32_t instance, uint32_t addr, uint32_t data)
{
	return pm_drv_pm50_phy_reg_write32(instance, addr, data);
}

static int _pm_drv_pm50_phy_mem_read32(void *user_acc, uint32_t type, uint32_t index, uint32_t *data)
{
	phymod_access_t *phymod_access = (phymod_access_t *)user_acc;
	uint32_t instance = PHYMOD_ACC_ADDR(phymod_access);

	return pm_drv_pm50_phy_mem_read32(instance, type, index, data);
}

static int _pm_drv_pm50_phy_mem_write32(void *user_acc, uint32_t type, uint32_t index, const uint32_t *data)
{
	phymod_access_t *phymod_access = (phymod_access_t *)user_acc;
	uint32_t instance = PHYMOD_ACC_ADDR(phymod_access);

	return pm_drv_pm50_phy_mem_write32(instance, type, index, data);
}

static int _pm50_bus_access_init(void)
{
	phymod_bus_t_init(&pm50_bus);
	pm50_bus.bus_name = "pm50_bus";
	pm50_bus.read = _pm_drv_pm50_phy_reg_read32;
	pm50_bus.write = _pm_drv_pm50_phy_reg_write32;
	pm50_bus.mem_read = _pm_drv_pm50_phy_mem_read32;
	pm50_bus.mem_write = _pm_drv_pm50_phy_mem_write32;
	PHYMOD_BUS_CAP_WR_MODIFY_SET(&pm50_bus);
	PHYMOD_BUS_CAP_LANE_CTRL_SET(&pm50_bus);

	return 0;
}

static int _pm50_core_access_init(uint8_t instance)
{
	phymod_core_access_t *ca = &pm50_core_access[instance];

	phymod_core_access_t_init(ca);
	ca->type = phymodDispatchTypeTscbh_gen2;
	PHYMOD_ACC_BUS(&ca->access) = &pm50_bus;
	PHYMOD_ACC_ADDR(&ca->access) = instance;
	PHYMOD_ACC_LANE_MASK(&ca->access) = 0x7;
	ca->access.user_acc = &(ca->access);

	return 0;
}

static int _pm50_lane_access_init(uint8_t instance, uint8_t lane)
{
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];

	phymod_phy_access_t_init(pa);
	pa->type = phymodDispatchTypeTscbh_gen2;
	PHYMOD_ACC_BUS(&pa->access) = &pm50_bus;
	PHYMOD_ACC_ADDR(&pa->access) = instance;
	PHYMOD_ACC_LANE_MASK(&pa->access) = BIT(lane);
	pa->access.user_acc = &(pa->access);

	return 0;
}

static int _pm50_config_pm_clocks(uint8_t instance)
{
	pma50_pm_regs_pm_config2 pm_config2 = {};

	pm_ag_drv_pma50_pm_regs_pm_config2_get(instance, &pm_config2);
	pm_config2.pll0_refin_en = 0;
	pm_config2.pll1_refin_en = 1;
	pm_ag_drv_pma50_pm_regs_pm_config2_set(instance, &pm_config2);

	return 0;
}

static int _pm50_cdport_init(uint8_t instance)
{
	int err = 0;
	uint8_t mac0_port_mode = 0, mac1_port_mode = 0;

	mac0_port_mode = CDPORT_MODE_REG__MAC0_PORT_MODE_QUAD;
	mac1_port_mode = CDPORT_MODE_REG__MAC1_PORT_MODE_QUAD;

	err |= pm_ag_drv_pm50_cdport_xgxs0_ctrl_reg_set(instance, 0, 1, 1);
	err |= pm_ag_drv_pm50_cdport_xgxs0_ctrl_reg_set(instance, 1, 0, 1);
	err |= pm_ag_drv_pm50_cdport_mode_reg_set(instance, mac0_port_mode, mac1_port_mode, 0);
	err |= pm_ag_drv_pm50_cdport_mac_control_set(instance, 0);

	return err;
}

static int _pm50_lane_power_set(phymod_phy_access_t *pa, uint8_t power_up)
{
	int err = 0;

	err |= phymod_phy_serdes_power_set(pa, phymodSerdesOptionLane, power_up ? phymodSerdesPWR_ON : phymodSerdesPWRDN_DEEP);
	err |= wr_blackhawk7_l8p2_afe_rx_pwrdn_frc_val(&pa->access, power_up ? 0 : 1);
	err |= wr_blackhawk7_l8p2_afe_tx_pwrdn_frc_val(&pa->access, power_up ? 0 : 1);

	return err;
}

static int _pm50_core_init(uint8_t instance)
{
	phymod_core_access_t *ca = &pm50_core_access[instance];
	phymod_phy_access_t *pa = (void *)&pm50_core_access[instance];
	phymod_core_init_config_t core_init_config = {};
	phymod_core_status_t core_status = {};
	phymod_phy_inf_config_t phy_interface_config = {};
	uint32_t from_lane_map[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
	uint32_t to_lane_map[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
	uint8_t i;

	phymod_core_init_config_t_init(&core_init_config);
	phymod_phy_inf_config_t_init(&phy_interface_config);
	phymod_core_status_t_init(&core_status);

	core_init_config.lane_map.num_of_lanes = PM50_LANES;
	core_init_config.pll0_div_init_value = phymod_TSCBH_PLL_DIV165;
	core_init_config.pll1_div_init_value = phymod_TSCBH_PLL_DIV170;
	core_init_config.interface = phy_interface_config;
	PHYMOD_CORE_INIT_F_FIRMWARE_LOAD_VERIFY_SET(&core_init_config);

	for (i = 0; i < PM50_LANES; i++)
	{
		core_init_config.lane_map.lane_map_rx[from_lane_map[i]] = to_lane_map[i];
		core_init_config.lane_map.lane_map_tx[from_lane_map[i]] = to_lane_map[i];
	}

	phymod_core_init(ca, &core_init_config, &core_status);
	_pm50_lane_power_set(pa, 0);

	return 0;
}

static int _pm50_lane_init(uint8_t instance, uint8_t lane, pm50_lane_mode_t mode)
{
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];
	phymod_phy_init_config_t phy_init_config = {};
	phymod_phy_speed_config_t speed_config = {};
	phymod_phy_pll_state_t old_pll_state = {};
	phymod_phy_pll_state_t new_pll_state = {};
	phymod_phy_signalling_method_t signalling_method = lane_mode_to_signalling_method(mode);

	_pm50_lane_power_set(pa, 1);
	blackhawk7_l8p2_lane_hard_soft_reset_release(&pa->access, 0);
	blackhawk7_l8p2_lane_hard_soft_reset_release(&pa->access, 1);
	mdelay(10);

	phymod_port_enable_set(pa, 0);
	mdelay(10);

	phymod_phy_init_config_t_init(&phy_init_config);
	phymod_phy_tx_taps_default_get(pa, signalling_method, phy_init_config.tx);
	PHYMOD_PHY_INIT_F_SW_WAR_100G_2LANE_MPP0_IS_DONE_SET(&phy_init_config);
	PHYMOD_PHY_INIT_F_SW_WAR_100G_2LANE_MPP1_IS_DONE_SET(&phy_init_config);
	phymod_phy_init(pa, &phy_init_config);
	mdelay(10);

	phymod_phy_speed_config_t_init(&speed_config);
	speed_config.data_rate = lane_mode_to_rate(mode);
	speed_config.fec_type = lane_mode_to_fec_type(mode);
	speed_config.linkTraining = 0;
	phymod_phy_lane_config_default_get(pa, signalling_method, &speed_config.pmd_lane_config);

	old_pll_state.pll0_lanes_bitmap = BIT(lane);
	old_pll_state.pll1_lanes_bitmap = BIT(lane);
	new_pll_state.pll0_lanes_bitmap = 0;
	new_pll_state.pll1_lanes_bitmap = 0;

	phymod_phy_speed_config_set(pa, &speed_config, &old_pll_state, &new_pll_state);
	mdelay(10);

	phymod_port_enable_set(pa, 1);
	mdelay(10);

	return 0;
}

static int _pm50_cdmac_mib_ctrl_init(uint8_t instance, uint8_t lane)
{
	int err = 0;
	uint8_t clear, enable;
	uint16_t cntmaxsize;

	err |= pm_ag_drv_pm50_cdmac_mib_counter_ctrl_get(instance, lane, &enable, &clear, &cntmaxsize);

	enable = 1;
	clear = 1;

	err |= pm_ag_drv_pm50_cdmac_mib_counter_ctrl_set(instance, lane, enable, clear, cntmaxsize);
	err |= pm_ag_drv_pm50_cdmac_mib_counter_mode_set(instance, 1, 1);

	return err;
}

typedef enum {
	FLOW_CONTROL_MODE_FLOW_CONTROL_NONE = 0, /* No flow control of any kind. */
	FLOW_CONTROL_MODE_PAUSE = 1, /* Pause type flow control */
	FLOW_CONTROL_MODE_PFC = 2, /* PFC type flow control */
} flow_control_mode_t;

static int _pm50_cdmac_init(uint8_t instance, uint8_t lane)
{
	int err = 0;
	flow_control_mode_t flow_control_mode = FLOW_CONTROL_MODE_FLOW_CONTROL_NONE;

	cdmac_ctrl ctrl = {
		.tx_en = 0,
		.rx_en = 0,
		.local_lpbk = 0,
		.remove_failover_lpbk = 0,
		.lag_failover_en = 0,
		.soft_reset = 1,
		.local_lpbk_leak_enb = 0,
		.rs_soft_reset = 0,
		.sw_link_status = 1,
		.link_status_select = 0,
		.mac_link_down_seq_en = 1,
	};

	cdmac_rx_ctrl rx_ctrl = {
		.strip_crc = 0,
		.strict_sfd = 1, /* Change from CLMAC; was strict_preamble */
		.runt_threshold = 0x40,
		.rx_pass_ctrl = 1,
		.rx_pass_pause = 0,
		.rx_pass_pfc = 0,
		.da_timestamp_en = 1, /* New for CDMAC; timestamp as SFD or DA? */
	};

	cdmac_tx_ctrl tx_ctrl = {
		.crc_mode = CDMAC_TX_CTRL__CRC_MODE_PER_PKT_MODE,
		.discard = 0,
		.tx_crc_corrupt_en = 0, /* Does not make any sense, but following CSG */
		.pad_en = 0,
		.pad_threshold = 0x40,
		.average_ipg = 0xC,
		.cap_dic_to_0 = 0x0,
		.recover_am_idles = 0x1,
		.tx_threshold = 0x1,
		.stall_tx = 0x0,
	};

	cdmac_rx_lss_ctrl rx_lss_ctrl = {
		.local_fault_disable = 0,
		.remote_fault_disable = 0,
		.link_interruption_disable = 0,
		.drop_tx_data_on_local_fault = 1,
		.drop_tx_data_on_remote_fault = 0,
		.drop_tx_data_on_link_interrupt = 0,
		.reset_flow_control_timers_on_link_down = 0,
	};

	cdmac_pause_ctrl pause_ctrl = {
		.pause_refresh_timer = 0xff00,
		.pause_refresh_en = 1,
		.tx_pause_en = (flow_control_mode == FLOW_CONTROL_MODE_PAUSE),
		.rx_pause_en = (flow_control_mode == FLOW_CONTROL_MODE_PAUSE),
		.pause_xoff_timer = 0xffff,
	};

	err |= pm_ag_drv_pm50_cdmac_ctrl_set(instance, lane, &ctrl);
	err |= pm_ag_drv_pm50_cdmac_mode_set(instance, lane, CDMAC_MODE__HDR_MODE_IEEE);
	ctrl.soft_reset = 0;
	err |= pm_ag_drv_pm50_cdmac_ctrl_set(instance, lane, &ctrl);
	err |= pm_ag_drv_pm50_cdmac_rx_ctrl_set(instance, lane, &rx_ctrl);
	err |= pm_ag_drv_pm50_cdmac_rx_max_size_set(instance, lane, 0x2710);
	err |= pm_ag_drv_pm50_cdmac_tx_ctrl_set(instance, lane, &tx_ctrl);
	err |= pm_ag_drv_pm50_cdmac_rx_lss_ctrl_set(instance, lane, &rx_lss_ctrl);
	err |= pm_ag_drv_pm50_cdmac_tx_mac_sa_set(instance, lane, 0x0);
	err |= pm_ag_drv_pm50_cdmac_rx_mac_sa_set(instance, lane, 0x0);
	err |= pm_ag_drv_pm50_cdmac_rx_vlan_tag_set(instance, lane, 0x8100, 0x8100, 1, 1);
	err |= pm_ag_drv_pm50_cdmac_pause_ctrl_set(instance, lane, &pause_ctrl);
	err |= pm_ag_drv_pm50_cdmac_pfc_ctrl_set(instance, lane, 0, 1,
		(flow_control_mode == FLOW_CONTROL_MODE_PFC),
		(flow_control_mode == FLOW_CONTROL_MODE_PFC));
	err |= pm_ag_drv_pm50_cdmac_pfc_type_set(instance, lane, 0x8808);
	err |= pm_ag_drv_pm50_cdmac_pfc_opcode_set(instance, lane, 0x101);
	err |= pm_ag_drv_pm50_cdmac_pfc_da_set(instance, lane, 0x180c2000001);

	return err;
}

static int _pma50_pfb_egress_channel_configure(uint8_t pfb_idx, uint8_t fifo_idx, uint8_t ing_bb_id, uint8_t ing_ch_addr, uint8_t if_width, uint8_t reset)
{
	int err = 0;
	pma50_pfb_cfg_egr pfb_cfg_egr;

	err = pm_ag_drv_pma50_pfb_cfg_egr_get(pfb_idx, fifo_idx, &pfb_cfg_egr);    

	pfb_cfg_egr.fifo_en = 0;
	pfb_cfg_egr.init_addr_en = 0;
	err |= pm_ag_drv_pma50_pfb_cfg_egr_set(pfb_idx, fifo_idx, &pfb_cfg_egr);

	if (reset)
		return err;

	pfb_cfg_egr.my_ch_addr = fifo_idx;
	pfb_cfg_egr.ing_ch_addr = ing_ch_addr;
	pfb_cfg_egr.ing_bb_id = ing_bb_id;
	pfb_cfg_egr.init_addr_en = 1;
	pfb_cfg_egr.if_width = if_width;
	err |= pm_ag_drv_pma50_pfb_cfg_egr_set(pfb_idx, fifo_idx, &pfb_cfg_egr);

	pfb_cfg_egr.fifo_en = 1;
	err |= pm_ag_drv_pma50_pfb_cfg_egr_set(pfb_idx, fifo_idx, &pfb_cfg_egr);

	return err;
}

static uint8_t lane_to_pfb[PM50_LANES] = { 0, 0, 1 };
static uint8_t lane_to_fifo[PM50_LANES] = { 0, 1, 0 };
static uint8_t lane_to_bb[PM50_LANES] = { 0, 0, 1 };
static uint8_t lane_to_ch[PM50_LANES] = { 0, 1, 0 };

static int _pm50_pfb_init(uint8_t instance, uint8_t lane)
{
	static int init[PM50_LANES] = { 0 };

	int err = 0;
	uint8_t pfb_idx = lane_to_pfb[lane];
	uint8_t fifo_idx = lane_to_fifo[lane];
	uint8_t ing_bb_id = lane_to_bb[lane];
	uint8_t ing_ch_addr = lane_to_ch[lane];
	uint8_t if_width = 2;
	uint8_t reset = 0;

	if (init[lane])
		return 0;

	err |= _pma50_pfb_egress_channel_configure(pfb_idx, fifo_idx, ing_bb_id, ing_ch_addr, if_width, reset);
	init[lane] = 1;

	return err;
}

static int _pm50_set_credits(uint8_t instance, uint8_t lane, uint16_t set_credits)
{
	int err = 0;

	switch (lane) {
	case 0:
		err |= pm_ag_drv_pma50_pma_top_tx_if_ctrl0_set(instance, set_credits);
		break;
	case 1:
		err |= pm_ag_drv_pma50_pma_top_tx_if_ctrl1_set(instance, set_credits);
		break;
	case 2:
		err |= pm_ag_drv_pma50_pma_top_tx_if_ctrl2_set(instance, set_credits);
		break;
	case 3:
		err |= pm_ag_drv_pma50_pma_top_tx_if_ctrl3_set(instance, set_credits);
		break;
	default:
		break;
	}

	return err;
}

static int _pm50_port_init(uint8_t instance, uint8_t lane, pm50_lane_mode_t mode)
{
	_pm50_set_credits(instance, lane, 0);
	_pm50_cdmac_mib_ctrl_init(instance, lane);
	_pm50_cdmac_init(instance, lane);
	_pm50_lane_init(instance, lane, mode);
	_pm50_pfb_init(instance, lane);

	return 0;
}

int pm_drv_pm50_init(uint8_t instance, uint8_t lane, pm50_lane_mode_t mode)
{
	if (!mode)
		return 0;

	spin_lock_bh(&pm50_cfg_lock[instance]);

	if (!core_initialized[instance])
	{
		_pm50_core_init(instance);
		core_initialized[instance] = 1;
	}

	if (lane_mode[instance][lane] != mode)
	{
		_pm50_port_init(instance, lane, mode);
		lane_mode[instance][lane] = mode;
	}

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return 0;
}

int pm_drv_pm50_stats_get(uint8_t instance, uint8_t lane, pm50_stats_t *stats)
{
	int row;
	uint64_t data[16][8] = {}; /* 8 64 bit counters per row */

	if (!lane_mode[instance][lane])
		return 0;

	spin_lock_bh(&pm50_cfg_lock[instance]);

	for (row = 0; row < 16; row++)
	{
		pm_drv_pm50_cdmib_mem_read_row(instance, lane, row, data[row]);
	}

	stats->RX_FRAMES_64 =			data[0][0];
	stats->RX_FRAMES_65_127 =		data[0][1];
	stats->RX_FRAMES_128_255 =		data[0][2];
	stats->RX_FRAMES_256_511 =		data[0][3];
	stats->RX_FRAMES_512_1023 =		data[0][4];
	stats->RX_FRAMES_1024_1518 =	data[0][5];
	stats->RX_FRAMES_1519_1522 =	data[0][6];
	stats->RX_FRAMES_1519_2047 =	data[0][7];

	stats->RX_FRAMES_2048_4095 =	data[1][0];
	stats->RX_FRAMES_4096_9216 =	data[1][1];
	stats->RX_FRAMES_9217_16383 =	data[1][2];
	stats->RX_BROADCAST_FRAMES =	data[1][3];

	stats->RX_FRAMES =				data[2][0];
	stats->RX_GOOD_FRAMES =			data[2][1];
	stats->RX_UNICAST_FRAMES =		data[2][2];
	stats->RX_MULTICAST_FRAME =		data[2][4];
	stats->RX_PAUSE_FRAMES =		data[2][5];
	stats->RX_PFC_FRAMES =			data[2][6];
	stats->RX_CONTROL_FRAMES =		data[2][7];

	stats->RX_FCS_ERROR =			data[3][0];
	stats->RX_CODE_ERRORS =			data[3][1];
	stats->RX_LENGTH_OUT_OF_RANGE =	data[3][2];
	stats->RX_JABBER_FRAMES =		data[3][3];
	stats->RX_MTU_CHECK_ERRORS =	data[3][4];
	stats->RX_OVERSIZE_ERROR =		data[3][5];
	stats->RX_VLAN_FRAMES = 		data[3][6];
	stats->RX_DOUBLE_VLAN_FRAMES =	data[3][7];

	stats->RX_UNSUPPORTED_OPCODE =	data[4][0];
	stats->RX_UNSUPPORTED_DA =		data[4][1];
	stats->RX_PROMISCUOUS_FRAMES =	data[4][3];

	stats->RX_UNDERSIZE_FRAMES =	data[6][4];
	stats->RX_FRAGMENTED_FRAMES =	data[6][5];
	stats->RX_RUNT_ERROR =			data[6][6];

	stats->TX_FRAMES_64 =			data[7][0];
	stats->TX_FRAMES_65_127 =		data[7][1];
	stats->TX_FRAMES_128_255 =		data[7][2];
	stats->TX_FRAMES_256_511 =		data[7][3];
	stats->TX_FRAMES_512_1023 =		data[7][4];
	stats->TX_FRAMES_1024_1518 =	data[7][5];
	stats->TX_FRAMES_1519_1522 =	data[7][6];
	stats->TX_FRAMES_1519_2047 =	data[7][7];

	stats->TX_FRAMES_2048_4095 =	data[8][0];
	stats->TX_FRAMES_4096_9216 =	data[8][1];
	stats->TX_FRAMES_9217_16383 =	data[8][2];
	stats->TX_BROADCAST_FRAMES =	data[8][3];

	stats->TX_FRAMES =				data[10][4];
	stats->TX_GOOD_FRAMES =			data[10][5];
	stats->TX_UNICAST_FRAMES =		data[10][6];
	stats->TX_UNDERRUN_FRAMES =		data[10][7];

	stats->TX_MULTICAST_FRAMES =	data[11][0];
	stats->TX_PAUSE_FRAMES =		data[11][1];
	stats->TX_PFC_FRAMES =			data[11][2];
	stats->TX_CONTROL_FRAMES =		data[11][3];
	stats->TX_FCS_ERROR =			data[11][4];
	stats->TX_ERROR_FRAMES =		data[11][5];
	stats->TX_OVERSIZE_FRAMES =		data[11][6];
	stats->TX_JABBER_FRAMES=		data[11][7];

	stats->TX_RUNT_FRAMES =			data[12][0];
	stats->TX_FRAGMENTED_FRAMES =	data[12][1];
	stats->TX_VLAN_FRAMES =			data[12][2];
	stats->TX_DOUBLE_VLAN_FRAMES =	data[12][3];
	stats->RX_BYTES =				data[12][4];
	stats->TX_BYTES =				data[12][6];

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return 0;
}


int pm_drv_pm50_diag(uint8_t instance, uint8_t lane, int level)
{
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];

	blackhawk7_l8p2_display_config(&pa->access);
	blackhawk7_l8p2_display_state(&pa->access);
	blackhawk7_l8p2_display_diag_data(&pa->access, level);

	return 0;
}

int pm_drv_pm50_mac_enable_get(uint8_t instance, uint8_t lane, uint8_t *rx_en, uint8_t *tx_en)
{
	int err = 0;
	cdmac_ctrl ctrl;

	if (!lane_mode[instance][lane])
		return 0;

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= pm_ag_drv_pm50_cdmac_ctrl_get(instance, lane, &ctrl);

	*rx_en = ctrl.rx_en;
	*tx_en = ctrl.tx_en;

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_mac_enable_set(uint8_t instance, uint8_t lane, uint8_t rx_en, uint8_t tx_en)
{
	int err = 0;
	cdmac_ctrl ctrl;

	if (!lane_mode[instance][lane])
		return 0;

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= pm_ag_drv_pm50_cdmac_ctrl_get(instance, lane, &ctrl);

	ctrl.rx_en = rx_en;
	ctrl.tx_en = tx_en;

	err |= pm_ag_drv_pm50_cdmac_ctrl_set(instance, lane, &ctrl);

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_mac_loopback_get(uint8_t instance, uint8_t lane, pm50_loopback_t *loopback)
{
	int err = 0;
	cdmac_ctrl ctrl; 

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= pm_ag_drv_pm50_cdmac_ctrl_get(instance, lane, &ctrl);

	if (ctrl.local_lpbk)
		*loopback = PM_LOOPBACK_LOCAL;
	else
		*loopback = PM_LOOPBACK_UNKNOWN;

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_mac_loopback_set(uint8_t instance, uint8_t lane, pm50_loopback_t loopback)
{
	int err = 0;
	cdmac_ctrl ctrl; 

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= pm_ag_drv_pm50_cdmac_ctrl_get(instance, lane, &ctrl);

	if (loopback == PM_LOOPBACK_LOCAL)
		ctrl.local_lpbk = 1;
	else
		ctrl.local_lpbk = 0;

	err |= pm_ag_drv_pm50_cdmac_ctrl_set(instance, lane, &ctrl);

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_phy_loopback_get(uint8_t instance, uint8_t lane, pm50_loopback_t *loopback)
{
	int err = 0;
	uint32_t enable = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];

	spin_lock_bh(&pm50_cfg_lock[instance]);

	*loopback = PM_LOOPBACK_UNKNOWN;

	err |= phymod_phy_loopback_get(pa, phymodLoopbackGlobalPMD, &enable);
	if (enable)
		*loopback = PM_LOOPBACK_LOCAL;

	err |= phymod_phy_loopback_get(pa, phymodLoopbackRemotePMD, &enable);
	if (enable)
		*loopback = PM_LOOPBACK_REMOTE;

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_phy_loopback_set(uint8_t instance, uint8_t lane, pm50_loopback_t loopback)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= phymod_phy_loopback_set(pa, phymodLoopbackGlobalPMD, loopback == PM_LOOPBACK_LOCAL);
	err |= phymod_phy_loopback_set(pa, phymodLoopbackRemotePMD, loopback == PM_LOOPBACK_REMOTE);

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_phy_power_set(uint8_t instance, uint8_t lane, uint8_t enable)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];

	spin_lock_bh(&pm50_cfg_lock[instance]);

	if (enable)
		err |= _pm50_port_init(instance, lane, lane_mode[instance][lane]);
	else
		err |= _pm50_lane_power_set(pa, 0);

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_txfir_cfg_get(uint8_t instance, uint8_t lane, int8_t *pre, int8_t *main, int8_t *post1, int8_t *post2, int8_t *hpf)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];
	phymod_tx_t tx = {};

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= phymod_phy_tx_get(pa, &tx);

	*pre = tx.pre;
	*main = tx.main;
	*post1 = tx.post;
	*post2 = tx.post2;
	*hpf = 0;

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_txfir_cfg_set(uint8_t instance, uint8_t lane, int8_t pre, int8_t main, int8_t post1, int8_t post2, int8_t hpf)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];
	phymod_tx_t tx = {};

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= phymod_phy_tx_get(pa, &tx);

	tx.pre = pre;
	tx.main = main;
	tx.post = post1;
	tx.post2 = post2;

	err |= phymod_phy_tx_set(pa, &tx);

	spin_unlock_bh(&pm50_cfg_lock[instance]);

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

int pm_drv_pm50_prbs(uint8_t instance, uint8_t lane, uint8_t param)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];
	phymod_prbs_t prbs_cfg = {};
	phymod_prbs_status_t status = {};

	spin_lock_bh(&pm50_cfg_lock[instance]);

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
	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_mac_pause_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en)
{
	int err = 0;
	cdmac_pause_ctrl pause_ctrl;

	err |= pm_ag_drv_pm50_cdmac_pause_ctrl_get(instance, lane, &pause_ctrl);
	*rx_en = pause_ctrl.rx_pause_en;
	*tx_en = pause_ctrl.tx_pause_en;

	return err;
}

int pm_drv_pm50_mac_pause_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en)
{
	int err = 0;
	cdmac_pause_ctrl pause_ctrl;

	pause_ctrl.rx_pause_en = rx_en;
	pause_ctrl.tx_pause_en = tx_en;
	err |= pm_ag_drv_pm50_cdmac_pause_ctrl_set(instance, lane, &pause_ctrl);

	return err;
}

int pm_drv_pm50_mac_pfc_get(uint8_t instance, uint8_t lane, int *rx_en, int *tx_en)
{
	int err = 0;
	cdmac_rx_ctrl rx_ctrl;

	err |= pm_ag_drv_pm50_cdmac_rx_ctrl_get(instance, lane, &rx_ctrl);
	*rx_en = 0;
	*tx_en = rx_ctrl.rx_pass_ctrl;

	return err;
}

int pm_drv_pm50_mac_pfc_set(uint8_t instance, uint8_t lane, int rx_en, int tx_en)
{
	int err = 0;
	cdmac_rx_ctrl rx_ctrl;

	rx_ctrl.rx_pass_ctrl = tx_en;
	err |= pm_ag_drv_pm50_cdmac_rx_ctrl_set(instance, lane, &rx_ctrl);

	return err;
}

int pm_drv_pm50_mac_mtu_set(uint8_t instance, uint8_t lane, int mtu)
{
	int err = 0;
	uint8_t clear, enable;
	uint16_t cntmaxsize;

	err |= pm_ag_drv_pm50_cdmac_mib_counter_ctrl_get(instance, lane, &enable, &clear, &cntmaxsize);
	cntmaxsize = mtu;
	err |= pm_ag_drv_pm50_cdmac_mib_counter_ctrl_set(instance, lane, enable, clear, cntmaxsize);

	return err;
}

int pm_drv_pm50_timesync_interrupt_enable_get(uint8_t instance, uint8_t lane, uint8_t *enable)
{
	int err = 0;
	uint32_t _enable = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= phymod_phy_interrupt_enable_get(pa, phymodIntrTsEntryValid, &_enable);
	*enable = _enable ? 1 : 0;

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_timesync_interrupt_enable_set(uint8_t instance, uint8_t lane, uint8_t enable)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= phymod_phy_interrupt_enable_set(pa, phymodIntrTsEntryValid, enable);

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_timesync_tx_info_get(uint8_t instance, uint8_t lane, pm50_timesync_fifo_status_t *timesync_fifo_status)
{
	int err = 0;
	phymod_phy_access_t *pa = &pm50_phy_access[instance][lane];
	phymod_ts_fifo_status_t ts_tx_info = {};

	spin_lock_bh(&pm50_cfg_lock[instance]);

	err |= phymod_ts_fifo_status_t_init(&ts_tx_info);
	err |= phymod_timesync_tx_info_get(pa, &ts_tx_info);
	timesync_fifo_status->timestamp = ts_tx_info.ts_in_fifo_lo | ((uint64_t)ts_tx_info.ts_in_fifo_hi << 32);
	timesync_fifo_status->seq_id = ts_tx_info.ts_seq_id;
	timesync_fifo_status->sub_nanosec = ts_tx_info.ts_sub_nanosec;

	spin_unlock_bh(&pm50_cfg_lock[instance]);

	return err;
}

int pm_drv_pm50_cfg_init(void)
{
	uint8_t instance = 0;
	uint8_t lane;

	_pm50_bus_access_init();
	_pm50_core_access_init(instance);

	for (lane = 0; lane < PM50_LANES; lane++)
		_pm50_lane_access_init(instance, lane);

		spin_lock_init(&pm50_cfg_lock[instance]);
	pm_drv_pm50_reg_access_init();

	pm_ag_drv_pma50_pm_regs_pm_reset_set(instance, 1, 0);
	_pm50_config_pm_clocks(instance);
	_pm50_cdport_init(instance);
	pm_ag_drv_pma50_pma_top_rx_enable_set(instance, 1);
	pm_ag_drv_pma50_pma_top_tx_enable_set(instance, 1);

	return 0;
}
