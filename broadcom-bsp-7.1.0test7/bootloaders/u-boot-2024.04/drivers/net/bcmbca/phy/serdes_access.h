// SPDX-License-Identifier: GPL-2.0+
/*
   Copyright (c) 2024 Broadcom Corporation
   All Rights Reserved
*/

/*
 *	Created on: Apr 2021
 *		Author: yuval.raviv@broadcom.com
 */

/*
 * Merlin SerDes registers access for 6858, 6888, 63146, 6813, 68880, 6837
 */

#ifndef __SERDES_ACCESS_H__
#define __SERDES_ACCESS_H__

#if defined(CONFIG_BCM96858)
#include "serdes_access_6858.h"
#endif

#if defined(CONFIG_BCM96765)
#include "serdes_access_6765.h"
#endif

#if defined(CONFIG_BCM96766)
#include "serdes_access_6766.h"
#endif

#if defined(CONFIG_BCM96764)
#include "serdes_access_6764.h"
#endif

#if defined(CONFIG_BCM963146)
#include "serdes_access_63146.h"
#endif

#if defined(CONFIG_BCM96813)
#include "serdes_access_6813.h"
#endif

#if defined(CONFIG_BCM94918)
#include "serdes_access_4918.h"
#endif

#if defined(CONFIG_BCM96775)
#include "serdes_access_6775.h"
#endif

#if defined(CONFIG_BCM96776)
#include "serdes_access_6776.h"
#endif

#if defined(CONFIG_BCM968880)
#include "serdes_access_68880.h"
#endif

#if defined(CONFIG_BCM96837)
#include "serdes_access_6837.h"
#endif

#if defined(CONFIG_BCM968375)
#include "serdes_access_68375.h"
#endif

#if defined(CONFIG_BCM968565)
#include "serdes_access_68565.h"
#endif

#if defined(CONFIG_BCM968565B0)
#include "serdes_access_68565b0.h"
#endif

#define MASK_BIT(a)				(1 << (a))
#define MASK_BITS_TO(x)			((1 << (x)) - 1)
#define MASK_BITS_BETWEEN(l, h)	(MASK_BITS_TO(((h) + 1)) & ~(MASK_BITS_TO(l)))
#define MASK_ALL_BITS_16		(0xFFFF)

int serdes_access_read_mask(phy_dev_t *phy_dev, uint16_t dev, uint16_t reg, uint16_t mask, uint16_t shift, uint16_t *value);
int serdes_access_write_mask(phy_dev_t *phy_dev, uint16_t dev, uint16_t reg, uint16_t mask, uint16_t shift, uint16_t value);
int serdes_access_read(phy_dev_t *phy_dev, uint16_t dev, uint16_t reg, uint16_t *val);
int serdes_access_write(phy_dev_t *phy_dev, uint16_t dev, uint16_t reg, uint16_t val);
int serdes_access_wait_pll_lock(phy_dev_t *phy_dev);
int serdes_access_wait_link_status(phy_dev_t *phy_dev);
int serdes_access_config(phy_dev_t *phy_dev, int enable);
int serdes_access_get_status(phy_dev_t *phy_dev, uint8_t *link_status, uint8_t *module_detect);
int serdes_access_get_los(phy_dev_t *phy_dev, uint8_t *los);
int serdes_access_get_an_status(phy_dev_t *phy_dev, uint8_t *an_link_status);
int serdes_access_get_an_pause_resolution(phy_dev_t *phy_dev, int *pause_rx, int *pause_tx);
int serdes_access_get_speed(phy_dev_t *phy_dev, phy_speed_t *speed);
int serdes_access_lane_enable(phy_dev_t *phy_dev, int enable);

typedef enum {
	SERDES_MODE_UNKNOWN,
	SERDES_MODE_FORCE_10G_USXGMII_MP,
	SERDES_MODE_FORCE_5G_USXGMII_MP,
	SERDES_MODE_FORCE_2P5G_USXGMII_MP,
	SERDES_MODE_FORCE_1G_USXGMII_MP,
	SERDES_MODE_FORCE_100M_USXGMII_MP,
	SERDES_MODE_FORCE_10M_USXGMII_MP,
	SERDES_MODE_FORCE_10G_USXGMII,
	SERDES_MODE_FORCE_5G_USXGMII,
	SERDES_MODE_FORCE_2P5G_USXGMII,
	SERDES_MODE_FORCE_1G_USXGMII,
	SERDES_MODE_FORCE_100M_USXGMII,
	SERDES_MODE_FORCE_10M_USXGMII,
	SERDES_MODE_FORCE_10G_R,
	SERDES_MODE_FORCE_5G_R,
	SERDES_MODE_FORCE_2P5G_R,
	SERDES_MODE_FORCE_1G_R,
	SERDES_MODE_FORCE_10G,
	SERDES_MODE_FORCE_5G,
	SERDES_MODE_FORCE_2P5G,
	SERDES_MODE_FORCE_1G,
	SERDES_MODE_FORCE_100M,
	SERDES_MODE_FORCE_10M,
	SERDES_MODE_AN_1G_SGMII,
	SERDES_MODE_AN_SGMII_SLAVE,
	SERDES_MODE_AN_1G_IEEE_CL37,
	SERDES_MODE_AN_1G_USER_CL37,
	SERDES_MODE_AN_10G_KR_IEEE_CL73,
	SERDES_MODE_AN_USXGMII_SLAVE,
	SERDES_MODE_AN_USXGMII_MASTER,
	SERDES_MODE_AN_USXGMII_MP_SLAVE,
	SERDES_MODE_AN_USXGMII_MP_MASTER,
	SERDES_MODE_SFI,
	SERDES_MODE_AN_1G_SGMII_MASTER,
	SERDES_MODE_AN_100M_SGMII_MASTER,
	SERDES_MODE_AN_10M_SGMII_MASTER,
	SERDES_MODE_AN_10G_USXGMII_MASTER,
	SERDES_MODE_AN_5G_USXGMII_MASTER,
	SERDES_MODE_AN_2P5G_USXGMII_MASTER,
	SERDES_MODE_AN_1G_USXGMII_MASTER,
	SERDES_MODE_AN_100M_USXGMII_MASTER,
	SERDES_MODE_AN_USR_IEEE
} serdes_mode_t;

#endif
