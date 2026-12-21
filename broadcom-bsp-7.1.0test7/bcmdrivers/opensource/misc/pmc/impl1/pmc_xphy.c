/*
<:copyright-BRCM:2025:DUAL/GPL:standard

   Copyright (c) 2025 Broadcom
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
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include "pmc_drv.h"
#include "pmc_xphy.h"
#include "BPCM.h"
#include <board.h>

int pmc_xphy_power_up(xphy_port_e xphy_num)
{
    int ret = 0;
#if defined(PMB_ADDR_XPHY10G_0)
    ret = PowerOnDevice(PMB_ADDR_XPHY10G_0);
#endif
#if defined(PMB_ADDR_XPHY10G_1)
    ret |= PowerOnDevice(PMB_ADDR_XPHY10G_1);
#endif
#if defined(PMB_ADDR_XPHY10G_2)
    ret |= PowerOnDevice(PMB_ADDR_XPHY10G_2);
#endif
#if defined(CONFIG_BCM96776) || defined(CONFIG_BCM96775)
	{
		u32 xtal_control0;
		CLKRST_XTAL_CML xtal_cml;

		ReadBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_cml), &xtal_cml.Reg32);
		/* Set CLKRST_XTAL_CML.RL and BIAS on channel 0 to 2 to all 3 */
		xtal_cml.xtal_cml0_bias = 3;
		xtal_cml.xtal_cml1_bias = 3;
		xtal_cml.xtal_cml2_bias = 3;
		xtal_cml.xtal_cml0_rl= 3;
		xtal_cml.xtal_cml1_rl= 3;
		xtal_cml.xtal_cml2_rl= 3;
		ret |= WriteBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_cml), xtal_cml.Reg32);

		ret |= ReadBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_control0), &xtal_control0);
		xtal_control0 |= 0x7 <<  12;	// XTAL_CML_EN_CH[19:12]
		ret |= WriteBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_control0), xtal_control0);
	}
#endif
    return ret;
}
EXPORT_SYMBOL(pmc_xphy_power_up);

int pmc_xphy_power_down(xphy_port_e xphy_num)
{
    int ret = 0;

#if defined(PMB_ADDR_XPHY10G_0)
    ret = PowerOffDevice(PMB_ADDR_XPHY10G_0, 0);
#endif
#if defined(PMB_ADDR_XPHY10G_1)
    ret |= PowerOffDevice(PMB_ADDR_XPHY10G_1, 0);
#endif
#if defined(PMB_ADDR_XPHY10G_2)
    ret |= PowerOffDevice(PMB_ADDR_XPHY10G_2, 0);
#endif
    return ret;
}
EXPORT_SYMBOL(pmc_xphy_power_down);
