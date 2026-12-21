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

#include "phy_drv.h"
#include "pm_drv_defs.h"
#include "pm_drv_pm10_reg_access.h"
#include "pm_drv_pm10_cfg.h"
#include "pmc_pma.h"

static u32 configured_caps[PM10_CORES][PM10_LANES];

static int _phy_init(phy_dev_t *phy_dev)
{
	return phy_dev_speed_set(phy_dev, phy_max_speed_get(phy_dev), PHY_DUPLEX_FULL);
}

static int _phy_read_status(phy_dev_t *phy_dev)
{
	int err;
	u8 link;
	u32 speed;

	phy_dev->link = 0;
	phy_dev->speed = PHY_SPEED_UNKNOWN;
	phy_dev->duplex = PHY_DUPLEX_UNKNOWN;

	err = pm_drv_pm10_link_status_get(phy_dev->core_index, phy_dev->lane_index, &link, &speed);

	if (link) {
		phy_dev->link = link;
		phy_dev->speed = speed;
		phy_dev->duplex = PHY_DUPLEX_FULL;
	}

	return err;
}

static int _phy_speed_set(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex)
{
	return phy_dev_caps_set(phy_dev, phy_speed_to_cap(speed, duplex) | PHY_CAP_AUTONEG);
}

static int _phy_caps_get(phy_dev_t *phy_dev, int caps_type,  u32 *pcaps)
{
	*pcaps = 0;

	if (caps_type == CAPS_TYPE_SUPPORTED) {
		*pcaps |= PHY_CAP_AUTONEG;
		*pcaps |= PHY_CAP_10_FULL | PHY_CAP_100_FULL | PHY_CAP_1000_FULL;
		*pcaps |= PHY_CAP_2500 | PHY_CAP_5000 | PHY_CAP_10000;
	}

	if (caps_type == CAPS_TYPE_ADVERTISE)
		*pcaps = configured_caps[phy_dev->core_index][phy_dev->lane_index];

	return 0;
}

static pm10_lane_mode_t phy_speed_to_lane_mode(phy_speed_t speed)
{
	switch (speed) {
	case PHY_SPEED_10:
		return PM_LANE_MODE_10;
	case PHY_SPEED_100:
		return PM_LANE_MODE_100;
	case PHY_SPEED_1000:
		return PM_LANE_MODE_1000;
	case PHY_SPEED_2500:
		return PM_LANE_MODE_2500;
	case PHY_SPEED_5000:
		return PM_LANE_MODE_5000;
	case PHY_SPEED_10000:
		return PM_LANE_MODE_10000;
	default:
		break;
	}

	return PM_LANE_MODE_UNKNOWN;
}

static int _phy_caps_set(phy_dev_t *phy_dev, u32 caps)
{
	phy_speed_t speed = phy_caps_to_max_speed(caps);
	pm10_lane_mode_t mode = phy_speed_to_lane_mode(speed);

	phy_dev->link = 0;
	phy_dev->speed = PHY_SPEED_UNKNOWN;
	phy_dev->duplex = PHY_DUPLEX_UNKNOWN;

	configured_caps[phy_dev->core_index][phy_dev->lane_index] = caps;
	pm_drv_pm10_init(phy_dev->core_index, phy_dev->lane_index, mode);

	return 0;
}

static int _phy_read45(phy_dev_t *phy_dev, u16 dev, u16 reg, u16 *val)
{
	if (dev == PMD_DEV)
		return pm_drv_pm10_pmd_reg_read(phy_dev->core_index, phy_dev->lane_index, reg, val);

	if (dev == PCS_DEV)
		return pm_drv_pm10_pcs_reg_read(phy_dev->core_index, phy_dev->lane_index, reg, val);

	return -1;
}

static int _phy_write45(phy_dev_t *phy_dev, u16 dev, u16 reg, u16 val)
{
	if (dev == PMD_DEV)
		return pm_drv_pm10_pmd_reg_write(phy_dev->core_index, phy_dev->lane_index, reg, val);

	if (dev == PCS_DEV)
		return pm_drv_pm10_pcs_reg_write(phy_dev->core_index, phy_dev->lane_index, reg, val);

	return -1;
}

static int _phy_diag(phy_dev_t *phy_dev, int level)
{
	int err = 0;

	err |= phy_dev_enable_read_status(phy_dev, 0);
	err |= pm_drv_pm10_diag(phy_dev->core_index, phy_dev->lane_index, level);
	err |= phy_dev_enable_read_status(phy_dev, 1);

	return err;
}

static int _phy_power_get(phy_dev_t *phy_dev, int *enable)
{
	*enable = PhyIsPowerSetEnabled(phy_dev);

	return 0;
}

static int _phy_power_set(phy_dev_t *phy_dev, int enable)
{
	int err = 0;

	err |= pm_drv_pm10_phy_power_set(phy_dev->core_index, phy_dev->lane_index, enable);

	return err;
}

static int _phy_loopback_get(phy_dev_t *phy_dev, phy_loopback_t *phy_loopback)
{
	int err = 0;
	pm10_loopback_t pm10_loopback;

	err |= pm_drv_pm10_phy_loopback_get(phy_dev->core_index, phy_dev->lane_index, &pm10_loopback);

	if (pm10_loopback == PM_LOOPBACK_LOCAL)
		*phy_loopback = PHY_LOOPBACK_LOCAL;
	else if (pm10_loopback == PM_LOOPBACK_REMOTE)
		*phy_loopback = PHY_LOOPBACK_REMOTE;
	else
		*phy_loopback = PHY_LOOPBACK_NONE;

	return err;
}

static int _phy_loopback_set(phy_dev_t *phy_dev, phy_loopback_t phy_loopback)
{
	int err = 0;
	pm10_loopback_t pm10_loopback;

	if (phy_loopback == PHY_LOOPBACK_LOCAL)
		pm10_loopback = PM_LOOPBACK_LOCAL;
	else if (phy_loopback == PHY_LOOPBACK_REMOTE)
		pm10_loopback = PM_LOOPBACK_REMOTE;
	else
		pm10_loopback = PM_LOOPBACK_UNKNOWN;

	err |= pm_drv_pm10_phy_loopback_set(phy_dev->core_index, phy_dev->lane_index, pm10_loopback);

	return err;
}

static int _phy_txfir_cfg_get(phy_dev_t *phy_dev, s8 *pre, s8 *main, s8 *post1, s8 *post2, s8 *hpf)
{
	int err = 0;

	err |= pm_drv_pm10_txfir_cfg_get(phy_dev->core_index, phy_dev->lane_index, pre, main, post1, post1, hpf);

	return err;
}

static int _phy_txfir_cfg_set(phy_dev_t *phy_dev, s8 pre, s8 main, s8 post1, s8 post2, s8 hpf)
{
	int err = 0;

	err |= pm_drv_pm10_txfir_cfg_set(phy_dev->core_index, phy_dev->lane_index, pre, main, post1, post1, hpf);

	return err;
}

static int _phy_prbs(phy_dev_t *phy_dev, int param)
{
	int err = 0;

	err |= pm_drv_pm10_prbs(phy_dev->core_index, phy_dev->lane_index, param);

	return err;
}

static u32 enabled_ports;

static int _phy_dev_add(phy_dev_t *phy_dev)
{
	enabled_ports |= (1 << (phy_dev->lane_index));

	return 0;
}

static int _phy_dev_del(phy_dev_t *phy_dev)
{
	enabled_ports &= ~(1 << (phy_dev->lane_index));

	return 0;
}

static int _phy_drv_init(phy_drv_t *phy_drv)
{
	int i, ret = 0;

	if (!enabled_ports)
		pmc_pm_power_down(PMA_ID_10, PMA_COMMON);

	for (i = 0; i < PM10_LANES; i++) {
		if (enabled_ports & (1 << i))
			ret |= pmc_pm_power_up(PMA_ID_10, i);
	}

	phy_drv->initialized = 1;

	return ret;
}

phy_drv_t phy_drv_pm10 = {
	.phy_type = PHY_TYPE_PM10,
	.name = "PM10",
	.init = _phy_init,
	.read_status = _phy_read_status,
	.speed_set = _phy_speed_set,
	.caps_get = _phy_caps_get,
	.caps_set = _phy_caps_set,
	.c45_read = _phy_read45,
	.c45_write = _phy_write45,
	.diag = _phy_diag,
	.power_get = _phy_power_get,
	.power_set = _phy_power_set,
	.loopback_get = _phy_loopback_get,
	.loopback_set = _phy_loopback_set,
	.txfir_cfg_get = _phy_txfir_cfg_get,
	.txfir_cfg_set = _phy_txfir_cfg_set,
	.prbs = _phy_prbs,
	.dev_add = _phy_dev_add,
	.dev_del = _phy_dev_del,
	.drv_init = _phy_drv_init
};
