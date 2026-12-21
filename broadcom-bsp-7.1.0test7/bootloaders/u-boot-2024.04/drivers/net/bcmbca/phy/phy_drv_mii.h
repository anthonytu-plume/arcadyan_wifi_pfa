// SPDX-License-Identifier: GPL-2.0+
/*
   Copyright (c) 2024 Broadcom Corporation
   All Rights Reserved
*/

/*
 *  Created on: Dec 2015
 *      Author: yuval.raviv@broadcom.com
 */

#ifndef __PHY_DRV_MII_H__
#define __PHY_DRV_MII_H__

#include "phy_drv.h"

#include <linux/mii.h>

/* Missing from linux/mii.h */
#define MII_XCTL                0x10    /* PHY_Extended_ctl_Register            */
#define MII_PTEST1_RDBRW        0x1f    /* Test register                        */
/* 1000BASE-T Control register */
#define ADVERTISE_REPEATER      0x0400  /* Advertise Repeater mode              */

int mii_phyid_get(phy_dev_t *phy_dev, uint32_t *phyid);
int mii_autoneg_restart(phy_dev_t *phy_dev);
int mii_power_get(phy_dev_t *phy_dev, int *enable);
int mii_power_set(phy_dev_t *phy_dev, int enable);
int mii_speed_set(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex);
int mii_caps_get(phy_dev_t *phy_dev, int caps_type, uint32_t *caps);
int mii_caps_set(phy_dev_t *phy_dev, uint32_t caps);
int phy_drv_mii_init(phy_dev_t *phy_dev);
int mii_stat_get(phy_dev_t *phy_dev, uint32_t *stat);
int mii_isolate_phy(phy_dev_t *phy, int isolate);

#endif

