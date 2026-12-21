// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2026 Broadcom Limited
 * All Rights Reserved
 */

#include "phy_drv.h"

#define SFP_I2C_A0_ADDR	(0xa0 >> 1)

static phy_speed_t last_speed[16];

static int _phy_init(phy_dev_t *phy_dev)
{
	phy_dev_t *phy_dev_prev = cascade_phy_get_prev(phy_dev);

	if (!phy_dev_prev)
		return -1;

	return phy_dev_speed_set(phy_dev_prev, PHY_SPEED_UNKNOWN, PHY_DUPLEX_UNKNOWN);
}

static phy_speed_t _trx_speed_detect(phy_dev_t *phy_dev)
{
	u8 val12 = 0, val66 = 0;
	phy_speed_t speed = PHY_SPEED_UNKNOWN;

	if (dt_i2c_read(phy_dev->dt_handle, SFP_I2C_A0_ADDR, 12, &val12, 1) ||
	    dt_i2c_read(phy_dev->dt_handle, SFP_I2C_A0_ADDR, 66, &val66, 1))
		return PHY_SPEED_UNKNOWN;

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

	return speed;
}

static int _phy_read_status(phy_dev_t *phy_dev)
{
	phy_dev_t *phy_dev_prev = cascade_phy_get_prev(phy_dev);
	phy_speed_t speed;
	u32 supported_caps = 0;
	int sfp_present = 1;

	if (!phy_dev_prev)
		return -1;

	phy_dev_read_status(phy_dev_prev);
	phy_dev->link = phy_dev_prev->link;
	phy_dev->speed = phy_dev_prev->speed;
	phy_dev->duplex = phy_dev_prev->duplex;

	if (phy_dev->link)
		return 0;

	if (dt_gpio_exists(phy_dev->gpiod_sfp_present))
		sfp_present = dt_gpio_get_value(phy_dev->gpiod_sfp_present);

	if (!sfp_present) {
		last_speed[phy_dev->addr] = PHY_SPEED_UNKNOWN;
		phy_dev_speed_set(phy_dev_prev, PHY_SPEED_UNKNOWN, PHY_DUPLEX_UNKNOWN);
		return 0;
	}

	speed = _trx_speed_detect(phy_dev);
	if (speed == PHY_SPEED_UNKNOWN) {
		last_speed[phy_dev->addr] = PHY_SPEED_UNKNOWN;
		return 0;
	}

	if (speed != last_speed[phy_dev->addr])
		printf("TRX speed detected: %d\n", speed);

	phy_dev_caps_get(phy_dev_prev, CAPS_TYPE_SUPPORTED, &supported_caps);
	if (!(supported_caps & phy_speed_to_cap(speed, PHY_DUPLEX_FULL))) {
		if (speed != last_speed[phy_dev->addr])
			printf("TRX speed %d is not supported on this port\n", speed);
		last_speed[phy_dev->addr] = speed;
		return 0;
	}

	last_speed[phy_dev->addr] = speed;
	phy_dev_speed_set(phy_dev_prev, speed, PHY_DUPLEX_FULL);

	return 0;
}

static int _phy_power_get(phy_dev_t *phy_dev, int *enable)
{
	*enable = PhyIsPowerSetEnabled(phy_dev);

	return 0;
}

static int _phy_power_set(phy_dev_t *phy_dev, int enable)
{
	if (dt_gpio_exists(phy_dev->gpiod_tx_power))
		dt_gpio_set_value(phy_dev->gpiod_tx_power, enable ? 1 : 0);

	if (dt_gpio_exists(phy_dev->gpiod_rx_power))
		dt_gpio_set_value(phy_dev->gpiod_rx_power, enable ? 1 : 0);

	if (dt_gpio_exists(phy_dev->gpiod_tx_disable))
		dt_gpio_set_value(phy_dev->gpiod_tx_disable, enable ? 0 : 1);

	return 0;
}

int ephy_leds_init(void *_leds_info);
static int _phy_leds_init(phy_dev_t *phy_dev, void *leds_info)
{
	return ephy_leds_init(leds_info);
}

phy_drv_t phy_drv_sfp = {
	.phy_type = PHY_TYPE_SFP,
	.name = "SFP",
	.init = _phy_init,
	.read_status = _phy_read_status,
	.power_get = _phy_power_get,
	.power_set = _phy_power_set,
	.leds_init = _phy_leds_init,
};
