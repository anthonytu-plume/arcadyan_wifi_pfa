/*
<:copyright-BRCM:2018:DUAL/GPL:standard 

   Copyright (c) 2018 Broadcom 
   All Rights Reserved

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
#include <linux/kernel.h>

#include "pmc_drv.h"
#include "pmc_wlan.h"
#include "BPCM.h"
#include "bcm_ubus4.h"
#include "shared_utils.h"

#define MAX_WLAN_PMB_ADDR   8
#if defined(CONFIG_BCM96765) || defined(CONFIG_BCM96766) || defined(CONFIG_BCM96764) || defined(CONFIG_BCM96776)
#define MAX_WLAN_UNIT       2
#elif defined(CONFIG_BCM96775)
#define MAX_WLAN_UNIT       3
#else
#error "pmc_wlan is not supported"
#endif

#if !defined(PMB_ADDR_WLAN0) && defined(PMB_ADDR_WIFI0)
#define PMB_ADDR_WLAN0        PMB_ADDR_WIFI0
#endif
#if !defined(PMB_ADDR_WLAN1) && defined(PMB_ADDR_WIFI1)
#define PMB_ADDR_WLAN1        PMB_ADDR_WIFI1
#endif
#if !defined(PMB_ADDR_WLAN2) && defined(PMB_ADDR_WIFI2)
#define PMB_ADDR_WLAN2        PMB_ADDR_WIFI2
#endif

#ifndef PMB_ADDR_WLAN0_PHY1
#define PMB_ADDR_WLAN0_PHY1 -1
#define PMB_ADDR_WLAN0_PHY2 -1
#endif

#ifndef PMB_ADDR_WLAN1_PHY1
#define PMB_ADDR_WLAN1_PHY1 -1
#define PMB_ADDR_WLAN1_PHY2 -1
#endif

#ifndef PMB_ADDR_WLAN2_PHY1
#define PMB_ADDR_WLAN2_PHY1 -1
#define PMB_ADDR_WLAN2_PHY2 -1
#endif

static int pmc_wlan_pmb_addr[][MAX_WLAN_PMB_ADDR]= {
	{ PMB_ADDR_WLAN0, PMB_ADDR_WLAN0_PHY1, PMB_ADDR_WLAN0_PHY2, -1},
#if (MAX_WLAN_UNIT >= 2)
	{ PMB_ADDR_WLAN1, PMB_ADDR_WLAN1_PHY1, PMB_ADDR_WLAN1_PHY2, -1},
#endif
#if (MAX_WLAN_UNIT == 3)
	{ PMB_ADDR_WLAN2, PMB_ADDR_WLAN2_PHY1, PMB_ADDR_WLAN2_PHY2, -1},
#endif
};

#if defined(CONFIG_BCM_UBUS_DECODE_REMAP)
int pmc_wlan_ubus_mport[MAX_WLAN_UNIT] = {
	UBUS_PORT_ID_WIFI,
#if (MAX_WLAN_UNIT >= 2)
	UBUS_PORT_ID_WIFI1,
#endif /* MAX_WLAN_UNIT >= 2 */
#if (MAX_WLAN_UNIT == 3)
	UBUS_PORT_ID_WIFI2,
#endif /* MAX_WLAN_UNIT == 3 */
};
#endif /* CONFIG_BCM_UBUS_DECODE_REMAP */

#if defined(CONFIG_BCM_UBUS4_DCM) && defined(UBUS_PORT_ID_MLO)
int pmc_mlo_ubus_mport[MAX_WLAN_UNIT] = {
	UBUS_PORT_ID_MLO,
#if (MAX_WLAN_UNIT >= 2)
	UBUS_PORT_ID_MLO1,
#endif /* MAX_WLAN_UNIT >= 2 */
#if (MAX_WLAN_UNIT == 3)
	UBUS_PORT_ID_MLO2,
#endif /* MAX_WLAN_UNIT == 3 */
};
#endif /* CONFIG_BCM_UBUS4_DCM && UBUS_PORT_ID_MLO */


void pcm_wlan_power_init(void);

int pmc_wlan_power_up(int unit)
{
	int *wlan_pmb_addr, addr, i, rc = 0;

	if (unit >= MAX_WLAN_UNIT) {
		printk("%s invalid unit %d!\n", __FUNCTION__, unit);
		return -1;
	}

	wlan_pmb_addr = pmc_wlan_pmb_addr[unit];
	for (i = 0; i < MAX_WLAN_PMB_ADDR; i++) {
		addr = wlan_pmb_addr[i];
		if (addr == -1)
			break;
		rc = PowerOnDevice(addr);
		if (rc)
			printk("pmc_wlan_power_up %d power on device 0x%x failed return %d\n", unit, addr, rc);

		rc = WriteBPCMRegister(addr, BPCMRegOffset(sr_control), 0);
		if (rc)
			printk("pmc_wlan_power_up %d reset control on device 0x%x failed return %d\n", unit, addr, rc);
	}

#if defined(CONFIG_BCM_UBUS4_DCM)
	ubus_cong_threshold_wr(pmc_wlan_ubus_mport[unit], 0);
#if defined(UBUS_PORT_ID_MLO)
	ubus_cong_threshold_wr(pmc_mlo_ubus_mport[unit], 0);
#endif
#endif

#if defined(CONFIG_BCM_UBUS_DECODE_REMAP)
	ubus_master_remap_port(pmc_wlan_ubus_mport[unit]);
#if defined(CONFIG_BCM_UBUS4_DCM) && defined(UBUS_PORT_ID_MLO)
	ubus_master_remap_port(pmc_mlo_ubus_mport[unit]);
#endif
#endif

	return rc; 
}

int pmc_wlan_power_down(int unit)
{
	int *wlan_pmb_addr, addr, i, rc = 0;

	if (unit >= MAX_WLAN_UNIT) {
		printk("pmc_wlan_power_down invalid unit %d!\n", unit);
		return -1;
	}

	wlan_pmb_addr = pmc_wlan_pmb_addr[unit];
	for (i = 0; i < MAX_WLAN_PMB_ADDR; i++) {
		addr = wlan_pmb_addr[i];
		if (addr == -1)
			break;

		rc = WriteBPCMRegister(addr, BPCMRegOffset(sr_control), 1);
		if (rc)
			printk("pmc_wlan_power_down %d reset control on device 0x%x failed return %d\n", unit, addr, rc);

		rc = PowerOffDevice(addr, 0);
		if (rc)
			printk("pmc_wlan_power_down %d power on device 0x%x failed return %d\n", unit, addr, rc);
	}

	return rc; 
}



void pcm_wlan_power_init(void)
{
	int max_unit = MAX_WLAN_UNIT;
	int i;

	for (i = 0; i < max_unit; i++ )
		pmc_wlan_power_up(i);

	return;
}

EXPORT_SYMBOL(pmc_wlan_power_up);
EXPORT_SYMBOL(pmc_wlan_power_down);

