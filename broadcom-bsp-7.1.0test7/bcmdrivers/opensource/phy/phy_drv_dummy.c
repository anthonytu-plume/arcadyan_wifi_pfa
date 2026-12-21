/*
   Copyright (c) 2026 Broadcom Corporation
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

/*
 * Software-only dummy PHY driver for QEMU simulation builds.
 * Provides a phy_dev_t object so the enet driver link change notification
 * path works normally.  Link/speed/duplex state is controlled entirely
 * from software (procfs) -- no hardware registers are touched.
 */

#include "phy_drv.h"

void dummy_phy_set_pending(phy_dev_t *phy_dev, int link,
			   phy_speed_t speed, phy_duplex_t duplex);

#define DUMMY_PHY_SUPPORTED_CAPS \
	(PHY_CAP_AUTONEG | PHY_CAP_PAUSE | PHY_CAP_PAUSE_ASYM | \
	 PHY_CAP_10_HALF | PHY_CAP_10_FULL | \
	 PHY_CAP_100_HALF | PHY_CAP_100_FULL | \
	 PHY_CAP_1000_FULL | PHY_CAP_2500 | PHY_CAP_5000 | PHY_CAP_10000)

#define MAX_DUMMY_PHYS 8

struct dummy_phy_state {
	int           link;
	phy_speed_t   speed;
	phy_duplex_t  duplex;
};

static struct dummy_phy_state pending_state[MAX_DUMMY_PHYS];
static phy_dev_t *dummy_phy_map[MAX_DUMMY_PHYS];
static int dummy_phy_count;

/*
 * phy_dev_link_change_notify() saves old link/speed/duplex, then calls
 * read_status() to get current values, then compares.  So the proc handler
 * must NOT write directly to phy_dev fields -- instead it writes to
 * pending_state[] and read_status() copies them over.
 */
static int dummy_phy_slot(phy_dev_t *phy_dev)
{
	int i;

	for (i = 0; i < dummy_phy_count; i++)
		if (dummy_phy_map[i] == phy_dev)
			return i;
	return -1;
}

void dummy_phy_set_pending(phy_dev_t *phy_dev, int link,
			   phy_speed_t speed, phy_duplex_t duplex)
{
	int slot = dummy_phy_slot(phy_dev);

	if (slot < 0)
		return;
	pending_state[slot].link = link;
	pending_state[slot].speed = speed;
	pending_state[slot].duplex = duplex;
}
EXPORT_SYMBOL(dummy_phy_set_pending);

/*
 * pending_state[] indirection is required because phy_dev_link_change_notify()
 * snapshots the current phy_dev fields, then calls read_status() expecting it
 * to fill in the *new* values before comparing.  Writing directly to phy_dev
 * from the proc handler would make old == new and suppress the notification.
 * init() seeds both phy_dev and pending_state to the same initial values.
 */
static int dummy_phy_init(phy_dev_t *phy_dev)
{
	int slot;

	phy_dev->link = 1;
	phy_dev->speed = PHY_SPEED_1000;
	phy_dev->duplex = PHY_DUPLEX_FULL;

	if (dummy_phy_count < MAX_DUMMY_PHYS) {
		slot = dummy_phy_count++;
		dummy_phy_map[slot] = phy_dev;
		pending_state[slot].link = phy_dev->link;
		pending_state[slot].speed = phy_dev->speed;
		pending_state[slot].duplex = phy_dev->duplex;
	}
	return 0;
}

static int dummy_phy_read_status(phy_dev_t *phy_dev)
{
	int slot = dummy_phy_slot(phy_dev);
	if (slot >= 0) {
		phy_dev->link = pending_state[slot].link;
		phy_dev->speed = pending_state[slot].speed;
		phy_dev->duplex = pending_state[slot].duplex;
	}
	return 0;
}

static int dummy_phy_caps_get(phy_dev_t *phy_dev, int caps_type, u32 *caps)
{
	switch (caps_type) {
	case CAPS_TYPE_SUPPORTED:
		*caps = DUMMY_PHY_SUPPORTED_CAPS;
		break;
	case CAPS_TYPE_ADVERTISE:
		*caps = DUMMY_PHY_SUPPORTED_CAPS;
		break;
	case CAPS_TYPE_LP_ADVERTISED:
		*caps = phy_dev->link ? DUMMY_PHY_SUPPORTED_CAPS : 0;
		break;
	default:
		*caps = 0;
		break;
	}
	return 0;
}

static int dummy_phy_caps_set(phy_dev_t *phy_dev, u32 caps)
{
	return 0;
}

static int dummy_phy_power_get(phy_dev_t *phy_dev, int *enable)
{
	*enable = PhyIsPowerSetEnabled(phy_dev);
	return 0;
}

phy_drv_t phy_drv_dummy = {
	.phy_type = PHY_TYPE_DUMMY,
	.name = "DUMMY",
	.init = dummy_phy_init,
	.read_status = dummy_phy_read_status,
	.caps_get = dummy_phy_caps_get,
	.caps_set = dummy_phy_caps_set,
	.power_get = dummy_phy_power_get,
};
