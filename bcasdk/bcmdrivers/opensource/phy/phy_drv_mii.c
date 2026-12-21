/*
   Copyright (c) 2015 Broadcom Corporation
   All Rights Reserved

    <:label-BRCM:2015:DUAL/GPL:standard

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
 *  Created on: Dec 2015
 *      Author: yuval.raviv@broadcom.com
 */

#include "bus_drv.h"
#include "phy_drv.h"
#include "phy_drv_mii.h"
#include <linux/delay.h>

int mii_phyid_get(phy_dev_t *phy_dev, uint32_t *phyid)
{
    int ret;
    uint16_t phyid1, phyid2;

    if ((ret = phy_bus_read(phy_dev, MII_PHYSID1, &phyid1)))
        goto Exit;

    if ((ret = phy_bus_read(phy_dev, MII_PHYSID2, &phyid2)))
        goto Exit;

    *phyid = phyid1 << 16 | phyid2;

Exit:
    return ret;
}

int mii_autoneg_restart(phy_dev_t *phy_dev)
{
    uint16_t val;
    int ret;

    phy_dev->an_restart_cnt++;

    if ((ret = phy_bus_read(phy_dev, MII_BMCR, &val)))
        goto Exit;

    if ((ret = phy_bus_write(phy_dev, MII_BMCR, val | BMCR_ANRESTART)))
        goto Exit;

Exit:
    return ret;
}

int mii_power_get(phy_dev_t *phy_dev, int *enable)
{
    uint16_t val;
    int ret;

    if ((ret = phy_bus_read(phy_dev, MII_BMCR, &val)))
        goto Exit;

    *enable = (val & BMCR_PDOWN) ? 0 : 1;

Exit:
    return ret;
}

int mii_power_set(phy_dev_t *phy_dev, int enable)
{
    uint16_t val;
    int ret;

    if ((ret = phy_bus_read(phy_dev, MII_BMCR, &val)))
        goto Exit;

    if (!enable || (val & BMCR_PDOWN))
        val |= BMCR_ANRESTART;

    if (enable)
        val &= ~BMCR_PDOWN;
    else
    {
        phy_dev->power_down_cnt++;
        val |= BMCR_PDOWN;
    }

    if ((ret = phy_bus_write(phy_dev, MII_BMCR, val))) 
        goto Exit;

Exit:
    return ret;
}

int mii_caps_get(phy_dev_t *phy_dev, int caps_type,  uint32_t *pcaps)
{
    int ret=0;
    uint32_t caps = 0;

    if (caps_type == CAPS_TYPE_ADVERTISE)
    {
        uint16_t bmcr, ctrl1000, adv;

        if ((ret = phy_bus_read(phy_dev, MII_BMCR, &bmcr)))
            goto Exit;

        if ((ret = phy_bus_read(phy_dev, MII_CTRL1000, &ctrl1000)))
            goto Exit;

        if ((ret = phy_bus_read(phy_dev, MII_ADVERTISE, &adv)))
            goto Exit;

        /*  Set PHY Caps no matter AN is eanbled or disabled so AN On and AN Off parameters are independent */
        if (adv & ADVERTISE_PAUSE_CAP)      caps |= PHY_CAP_PAUSE;
        if (adv & ADVERTISE_PAUSE_ASYM)     caps |= PHY_CAP_PAUSE_ASYM;
        if (adv & ADVERTISE_10HALF)         caps |= PHY_CAP_10_HALF;
        if (adv & ADVERTISE_10FULL)         caps |= PHY_CAP_10_FULL;
        if (adv & ADVERTISE_100HALF)        caps |= PHY_CAP_100_HALF;
        if (adv & ADVERTISE_100FULL)        caps |= PHY_CAP_100_FULL;
        if (ctrl1000 & ADVERTISE_1000HALF)  caps |= PHY_CAP_1000_HALF;
        if (ctrl1000 & ADVERTISE_1000FULL)  caps |= PHY_CAP_1000_FULL;
        if (ctrl1000 & ADVERTISE_REPEATER)  caps |= PHY_CAP_REPEATER;

        if (bmcr & BMCR_ANENABLE)
            caps |= PHY_CAP_AUTONEG;
    }
    else if (caps_type == CAPS_TYPE_SUPPORTED)
    {
        uint16_t estatus = 0;
        uint16_t bmsr    = 0;

        caps |= PHY_CAP_PAUSE | PHY_CAP_PAUSE_ASYM | PHY_CAP_REPEATER;

        if ((ret = phy_bus_read(phy_dev, MII_BMSR, &bmsr)))
            goto Exit;

        if ((phy_dev->mii_type != PHY_MII_TYPE_MII)
            && (phy_dev->mii_type != PHY_MII_TYPE_TMII))
        {
            if ((ret = phy_bus_read(phy_dev, MII_ESTATUS, &estatus)))
                goto Exit;
        }
        
        if (bmsr & BMSR_ANEGCAPABLE)        caps |= PHY_CAP_AUTONEG;
        if (bmsr & BMSR_10HALF)             caps |= PHY_CAP_10_HALF;
        if (bmsr & BMSR_10FULL)             caps |= PHY_CAP_10_FULL;
        if (bmsr & BMSR_100HALF)            caps |= PHY_CAP_100_HALF;
        if (bmsr & BMSR_100FULL)            caps |= PHY_CAP_100_FULL;
        if (estatus & ESTATUS_1000_THALF)   caps |= PHY_CAP_1000_HALF;
        if (estatus & ESTATUS_1000_TFULL)   caps |= PHY_CAP_1000_FULL;
    }
    else if (caps_type == CAPS_TYPE_LP_ADVERTISED)
    {
        uint16_t stat1000, lpa;

        if ((ret = phy_bus_read(phy_dev, MII_STAT1000, &stat1000)))
            goto Exit;

        if ((ret = phy_bus_read(phy_dev, MII_LPA, &lpa)))
            goto Exit;

        if (lpa & LPA_LPACK)
        {
            caps |= PHY_CAP_AUTONEG;
            if (lpa & LPA_PAUSE_CAP)        caps |= PHY_CAP_PAUSE;
            if (lpa & LPA_PAUSE_ASYM)       caps |= PHY_CAP_PAUSE_ASYM;
            if (lpa & LPA_10HALF)           caps |= PHY_CAP_10_HALF;
            if (lpa & LPA_10FULL)           caps |= PHY_CAP_10_FULL;
            if (lpa & LPA_100HALF)          caps |= PHY_CAP_100_HALF;
            if (lpa & LPA_100FULL)          caps |= PHY_CAP_100_FULL;
            if (stat1000 & LPA_1000HALF)    caps |= PHY_CAP_1000_HALF;
            if (stat1000 & LPA_1000FULL)    caps |= PHY_CAP_1000_FULL;
        }
    }

    *pcaps = caps;

Exit:
    return ret;
}

int mii_caps_set(phy_dev_t *phy_dev, uint32_t caps)
{
    int ret = 0;
    uint16_t bmcr, ctrl1000, adv;

    ret |= phy_bus_read(phy_dev, MII_BMCR, &bmcr);
    ret |= phy_bus_read(phy_dev, MII_CTRL1000, &ctrl1000);
    ret |= phy_bus_read(phy_dev, MII_ADVERTISE, &adv);

    if (caps & (PHY_CAP_1000_HALF | PHY_CAP_1000_FULL))
        caps |= PHY_CAP_AUTONEG;

    if (caps & PHY_CAP_AUTONEG) /* AN Enabled */
    {
        bmcr |= BMCR_ANENABLE | BMCR_ANRESTART; /*Keep fixed An Off speed untouched */
        ctrl1000 &= ~(ADVERTISE_1000HALF | ADVERTISE_1000FULL | ADVERTISE_REPEATER);
        adv &= ~(ADVERTISE_PAUSE_CAP | ADVERTISE_PAUSE_ASYM | ADVERTISE_10HALF | ADVERTISE_10FULL |
                ADVERTISE_100HALF | ADVERTISE_100FULL);

        if (caps & PHY_CAP_PAUSE)
            adv |= ADVERTISE_PAUSE_CAP;

        if (caps & PHY_CAP_PAUSE_ASYM)
            adv |= ADVERTISE_PAUSE_ASYM;

        if (caps & PHY_CAP_10_HALF)
            adv |= ADVERTISE_10HALF;

        if (caps & PHY_CAP_10_FULL)
            adv |= ADVERTISE_10FULL;

        if (caps & PHY_CAP_100_HALF)
            adv |= ADVERTISE_100HALF;

        if (caps & PHY_CAP_100_FULL)
            adv |= ADVERTISE_100FULL;

        if (caps & PHY_CAP_1000_HALF)
            ctrl1000 |= ADVERTISE_1000HALF;

        if (caps & PHY_CAP_1000_FULL)
            ctrl1000 |= ADVERTISE_1000FULL;

        if (caps & PHY_CAP_REPEATER)
            ctrl1000 |= ADVERTISE_REPEATER;

        phy_dev->an_enabled = 1;
 
        ret |= phy_bus_write(phy_dev, MII_ADVERTISE, adv);
        ret |= phy_bus_write(phy_dev, MII_CTRL1000, ctrl1000);
    }
    else    /* AN Disabled */
    {
        bmcr &= ~(BMCR_ANENABLE | BMCR_SPEED100 | BMCR_SPEED1000 | BMCR_FULLDPLX);

        if (caps & (PHY_CAP_100_HALF | PHY_CAP_100_FULL))
        {
            bmcr |= BMCR_SPEED100;
            phy_dev->speed = PHY_SPEED_100;
        }
        else
            phy_dev->speed = PHY_SPEED_10;

        if (caps & (PHY_CAP_10_FULL | PHY_CAP_100_FULL))
        {
            bmcr |= BMCR_FULLDPLX;
            phy_dev->duplex = PHY_DUPLEX_FULL;
        }
        else
            phy_dev->duplex = PHY_DUPLEX_HALF;

        phy_dev->an_enabled = 0;
    }

    ret |= phy_bus_write(phy_dev, MII_BMCR, bmcr);

    return ret;
}

/* Set AN Speeds on all speeds below the speeds, for PON platform only */
static int mii_speed_set_with_an_enabled(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex)
{
    int ret = 0;
    uint32_t caps;

    ret |= mii_caps_get(phy_dev, CAPS_TYPE_ADVERTISE, &caps);

    caps &= ~(PHY_CAP_10_HALF | PHY_CAP_10_FULL |
        PHY_CAP_100_HALF | PHY_CAP_100_FULL |
        PHY_CAP_1000_HALF | PHY_CAP_1000_FULL);

    switch (speed)
    {
        case PHY_SPEED_AUTO:
            caps |=  PHY_CAP_10_HALF | PHY_CAP_10_FULL | PHY_CAP_100_HALF | PHY_CAP_100_FULL |
                PHY_CAP_1000_HALF | PHY_CAP_1000_FULL;
            break;
        case PHY_SPEED_1000:
            caps |= PHY_CAP_1000_HALF | (duplex == PHY_DUPLEX_FULL ? PHY_CAP_1000_FULL : 0);
            __attribute__ ((__fallthrough__));
        case PHY_SPEED_100:
            caps |= PHY_CAP_100_HALF | (duplex == PHY_DUPLEX_FULL ? PHY_CAP_100_FULL : 0);
            __attribute__ ((__fallthrough__));
        case PHY_SPEED_10:
            caps |= PHY_CAP_10_HALF | (duplex == PHY_DUPLEX_FULL ? PHY_CAP_10_FULL : 0);
            __attribute__ ((__fallthrough__));
        default:
            break;
    }

    caps |= PHY_CAP_AUTONEG;
    ret |= phy_dev_caps_set(phy_dev, caps);

    return ret;
}

int mii_speed_set(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex)
{
    return mii_speed_set_with_an_enabled(phy_dev, speed, duplex);
}

int mii_speed_set_with_an_ctrl(phy_dev_t *phy_dev, phy_speed_t speed, phy_duplex_t duplex, int an_enable)
{
	uint32_t speed_caps = phy_speed_to_cap(speed, duplex);

        if (an_enable)
            speed_caps |= PHY_CAP_AUTONEG;

#if !defined(DSL_DEVICES)
	if (an_enable)
            return mii_speed_set_with_an_enabled(phy_dev, speed, duplex);
        else
#endif
            return mii_caps_set(phy_dev, speed_caps);
}

#define BMCR_RESET_RETRIES 10000

int mii_init(phy_dev_t *phy_dev)
{
    int ret;
    phy_speed_t speed = PHY_SPEED_100;
    phy_duplex_t duplex = PHY_DUPLEX_FULL;
    uint16_t bmcr = 0;
    int i;

    phy_dev->phy_reset_cnt++;

    /* Reset phy */
    if ((ret = phy_bus_write(phy_dev, MII_BMCR, BMCR_RESET)))
        goto Exit;

    /* Verify that the reset completed */
    i = BMCR_RESET_RETRIES;
    do
    {
        udelay(10);
        ret = phy_bus_read(phy_dev, MII_BMCR, &bmcr);
    } while (!ret && i-- && bmcr & BMCR_RESET);

    if (bmcr & BMCR_RESET)
    {
        printk("Failed to reset PHY address 0x%x\n", phy_dev->addr);
        ret = -1;
        goto Exit;
    }

    if ((ret = mii_caps_set(phy_dev, PHY_CAP_AUTONEG | PHY_CAP_PAUSE | PHY_CAP_REPEATER)))
        goto Exit;

    /* Set supported speed */
    if ((phy_dev->mii_type != PHY_MII_TYPE_MII) &&  (phy_dev->mii_type != PHY_MII_TYPE_TMII))
        speed = PHY_SPEED_1000;

    ret = mii_speed_set(phy_dev, speed, duplex);

Exit:
    return ret;
}

int mii_isolate_phy(phy_dev_t *phy, int isolate)
{
    uint16_t val;
    int ret;
    int enabled;

    ret = phy_dev_power_get(phy, &enabled);
    if (!enabled)
        return -1;

    ret += phy_bus_read(phy, MII_BMCR, &val);
    if (isolate) {
        val |= BMCR_ISOLATE;
    } else {
        val &= ~BMCR_ISOLATE;
    }
    ret += phy_bus_write(phy, MII_BMCR, val);
    return ret;
}

