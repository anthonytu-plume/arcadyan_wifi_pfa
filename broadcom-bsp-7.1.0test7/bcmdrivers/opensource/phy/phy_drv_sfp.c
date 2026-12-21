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
#include "trxbus.h"

typedef struct {
	phy_dev_t *phy_dev;
	u32 max_speed;
	int pause_rx;
	int pause_tx;
} phy_info_t;

static phy_info_t phy_info[16];

static int trx_remove(int trxbus)
{
	phy_dev_t *phy_dev = phy_info[trxbus].phy_dev;

	if (!phy_dev)
		return 0;

	phy_dev_speed_set(phy_dev, PHY_SPEED_UNKNOWN, PHY_DUPLEX_FULL);

	return 0;
}

static int trx_detect(int trxbus, void *opticaldet_desc)
{
	uint8_t val12 = 0, val66 = 0;
	uint32_t supported_caps = 0;
	phy_speed_t speed = PHY_SPEED_UNKNOWN;
	phy_dev_t *phy_dev = phy_info[trxbus].phy_dev;

	if (!phy_dev)
		return 0;

	trxbus_mon_write(trxbus, bcmsfp_mon_tx_enable, 0, 1);
	trxbus_mon_write(trxbus, bcmsfp_mon_rx_enable, 0, 1);
	trxbus_mon_write(trxbus, bcmsfp_mon_tx_disable, 0, 0);

	mdelay(50);

	if (trxbus_module_read_raw(trxbus, SFP_I2C_A0_ADDR, 12, &val12, 1) < 0) {
		printk("TRX bus %d: byte 12 read failed\n", trxbus);
		return 0;
	}

	if (trxbus_module_read_raw(trxbus, SFP_I2C_A0_ADDR, 66, &val66, 1) < 0) {
		printk("TRX bus %d: byte 66 read failed\n", trxbus);
		return 0;
	}

	if (val12 < 0xff) {
		switch (val12) {
		case 0x0a:
		case 0x0d:
			speed = PHY_SPEED_1000;
			break;
		case 0x19:
		case 0x1f:
			speed = PHY_SPEED_2500;
			break;
		case 0x64:
		case 0x67:
			speed = PHY_SPEED_10000;
			break;
		default:
			break;
		}
	} else {
		switch (val66) {
		case 0x29:
			speed = PHY_SPEED_10000;
			break;
		case 0x67:
		case 0x68:
			speed = PHY_SPEED_25000;
			break;
		case 0x6a:
		case 0xc8:
			speed = PHY_SPEED_50000;
			break;
		default:
			break;
		}
	}

	if (speed == PHY_SPEED_UNKNOWN) {
		speed = phy_max_speed_get(phy_dev);
		printk("Unknown TRX speed values: val12=0x%02x val66=0x%02x, using maximum capable speed: %d\n",
			val12, val66, speed);
	} else {
		printk("TRX speed detected: %d\n", speed);
	}

	phy_dev_caps_get(phy_dev, CAPS_TYPE_SUPPORTED, &supported_caps);

	if (!(supported_caps & phy_speed_to_cap(speed, PHY_DUPLEX_FULL))) {
		printk("TRX speed %d is not supported on this port\n", speed);
		return 0;
	}

	phy_dev_speed_set(phy_dev, speed, PHY_DUPLEX_FULL);

	return 0;
}

static int _phy_read_status(phy_dev_t *phy_dev)
{
	phy_dev_t *phy_dev_prev = cascade_phy_get_prev(phy_dev);
	u32 caps = 0;
	long sfp_present = 0;

	if (phy_dev->trxbus < 0 || !phy_dev_prev)
		return -1;

	phy_dev->link = 0;
	phy_dev->speed = PHY_SPEED_UNKNOWN;
	phy_dev->duplex = PHY_DUPLEX_UNKNOWN;
	phy_dev->pause_rx = 0;
	phy_dev->pause_tx = 0;

	trxbus_mon_read(phy_dev->trxbus, bcmsfp_mon_present, 0, &sfp_present);
	if (!sfp_present)
		return 0;

	phy_dev_caps_get(phy_dev_prev, CAPS_TYPE_ADVERTISE, &caps);

	if (caps & PHY_CAP_PURE_SPEED_CAPS) {
		phy_dev_read_status(phy_dev_prev);
	} else {
		phy_dev_caps_get(phy_dev, CAPS_TYPE_ADVERTISE, &caps);
		phy_dev_caps_set(phy_dev, caps);
		return 0;
	}

	phy_dev->link = phy_dev_prev->link;

	if (phy_dev->link) {
		phy_dev->speed = phy_dev_prev->speed;
		phy_dev->duplex = phy_dev_prev->duplex;
		phy_dev->pause_rx = phy_info[phy_dev->trxbus].pause_rx;
		phy_dev->pause_tx = phy_info[phy_dev->trxbus].pause_tx;
	}

	return 0;
}

static int _phy_init(phy_dev_t *phy_dev)
{
	if (phy_dev->trxbus < 0)
		return -1;

	phy_info[phy_dev->trxbus].max_speed = phy_max_speed_get(phy_dev);

	return 0;
}

static int _phy_speed_set(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex)
{
	int ret = 0;
	u32 caps = 0;

	ret |= phy_dev_caps_get(phy_dev, CAPS_TYPE_ADVERTISE, &caps);
	caps &= ~PHY_CAP_PURE_SPEED_CAPS;
	caps |= phy_speed_to_cap(speed, duplex);
	ret |= phy_dev_caps_set(phy_dev, caps);

	return ret;
}

static int _phy_caps_get(phy_dev_t *phy_dev, int caps_type,  u32 *pcaps)
{
	phy_dev_t *phy_dev_prev = cascade_phy_get_prev(phy_dev);

	if (phy_dev->trxbus < 0 || !phy_dev_prev)
		return -1;

	phy_dev_caps_get(phy_dev_prev, caps_type, pcaps);
	*pcaps &= phy_dev->caps_mask;

	if (caps_type == CAPS_TYPE_ADVERTISE) {
		*pcaps &= ~PHY_CAP_PURE_SPEED_CAPS;
		*pcaps |= phy_speed_to_cap(phy_info[phy_dev->trxbus].max_speed, PHY_DUPLEX_FULL);
	}

	if (phy_info[phy_dev->trxbus].pause_rx && phy_info[phy_dev->trxbus].pause_tx)
		*pcaps |= PHY_CAP_PAUSE;
	else if (phy_info[phy_dev->trxbus].pause_rx)
		*pcaps |= PHY_CAP_PAUSE | PHY_CAP_PAUSE_ASYM;
	else if (phy_info[phy_dev->trxbus].pause_tx)
		*pcaps |= PHY_CAP_PAUSE_ASYM;

	return 0;
}

static int _phy_caps_set(phy_dev_t *phy_dev, u32 caps)
{
	phy_dev_t *phy_dev_prev = cascade_phy_get_prev(phy_dev);

	if (phy_dev->trxbus < 0 || !phy_dev_prev)
		return -1;

	phy_info[phy_dev->trxbus].pause_rx = 0;
	phy_info[phy_dev->trxbus].pause_tx = 0;

	if (caps & PHY_CAP_PAUSE) {
		phy_info[phy_dev->trxbus].pause_rx = 1;
		phy_info[phy_dev->trxbus].pause_tx = (caps & PHY_CAP_PAUSE_ASYM) ? 0 : 1;
	} else if (caps & PHY_CAP_PAUSE_ASYM) {
		phy_info[phy_dev->trxbus].pause_tx = 1;
	}

	phy_dev_caps_set(phy_dev_prev, caps);

	if (caps & PHY_CAP_PURE_SPEED_CAPS) {
		phy_info[phy_dev->trxbus].max_speed = phy_caps_to_max_speed(caps);
		phy_dev->link = 0;
		phy_dev->speed = PHY_SPEED_UNKNOWN;
		phy_dev->duplex = PHY_DUPLEX_UNKNOWN;
	}

	return 0;
}

static int _phy_loopback_get(phy_dev_t *phy_dev, phy_loopback_t *phy_loopback)
{
	phy_dev_t *phy_dev_prev = cascade_phy_get_prev(phy_dev);

	if (!phy_dev_prev)
		return -1;

	return phy_dev_loopback_get(phy_dev_prev, phy_loopback);
}

static int _phy_loopback_set(phy_dev_t *phy_dev, phy_loopback_t phy_loopback)
{
	phy_dev_t *phy_dev_prev = cascade_phy_get_prev(phy_dev);

	if (!phy_dev_prev)
		return -1;

	return phy_dev_loopback_set(phy_dev_prev, phy_loopback);
}

static int _phy_power_get(phy_dev_t *phy_dev, int *enable)
{
	*enable = PhyIsPowerSetEnabled(phy_dev);

	return 0;
}

static int _phy_power_set(phy_dev_t *phy_dev, int enable)
{
	if (phy_dev->trxbus < 0)
		return -1;

	if (enable) {
		phy_info[phy_dev->trxbus].phy_dev = phy_dev;
		trxbus_register_mac(phy_dev->trxbus, 1, 1, trx_detect, trx_remove);
	} else {
		trxbus_unregister_mac(phy_dev->trxbus);
		phy_info[phy_dev->trxbus].phy_dev = NULL; 
	}

	return 0;
}

int ephy_leds_init(void * _leds_info);
static int _phy_leds_init(phy_dev_t *phy_dev, void *leds_info)
{
	return ephy_leds_init(leds_info);
}

phy_drv_t phy_drv_sfp = {
	.phy_type = PHY_TYPE_SFP,
	.name = "SFP",
	.init = _phy_init,
	.read_status = _phy_read_status,
	.speed_set = _phy_speed_set,
	.caps_get = _phy_caps_get,
	.caps_set = _phy_caps_set,
	.loopback_get = _phy_loopback_get,
	.loopback_set = _phy_loopback_set,
	.power_get = _phy_power_get,
	.power_set = _phy_power_set,
	.leds_init = _phy_leds_init,
};
