/* SPDX-License-Identifier: GPL-2.0+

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
#ifndef _4918_PMC_ADDR_H
#define _4918_PMC_ADDR_H

#define PMB_BUS_MAX		2
#define PMB_BUS_ID_SHIFT	12

#define PMB_BUS_PERIPH		0
#define PMB_ADDR_PERIPH		(0 | PMB_BUS_PERIPH << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_PERIPH	4

#define PMB_BUS_CHIP_CLKRST	1
#define PMB_ADDR_CHIP_CLKRST	(1 | PMB_BUS_CHIP_CLKRST << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_CHIP_CLKRST	0

#define PMB_BUS_SYSPLL		1
#define PMB_ADDR_SYSPLL		(2 | PMB_BUS_SYSPLL << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_SYSPLL	0
/* rdp channel on sys pll so have to redefine SYSPLL as RDPPLL */
#define PMB_BUS_RDPPLL		PMB_BUS_SYSPLL
#define PMB_ADDR_RDPPLL		PMB_ADDR_SYSPLL
#define PMB_ZONES_RDPPLL	PMB_ZONES_SYSPLL

#define PMB_BUS_PVTMON		1
#define PMB_ADDR_PVTMON		(3 | PMB_BUS_PVTMON << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_PVTMON	0

#define PMB_BUS_MEMC		1
#define PMB_ADDR_MEMC		(4 | PMB_BUS_MEMC << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_MEMC		3

#define PMB_BUS_USB			0
#define PMB_ADDR_USB		(5 | PMB_BUS_USB << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_USB		4

#define PMB_BUS_PCIE0		0
#define PMB_ADDR_PCIE0		(6 | PMB_BUS_PCIE0 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_PCIE0		1

#define PMB_BUS_PCIE1		0
#define PMB_ADDR_PCIE1		(7 | PMB_BUS_PCIE1 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_PCIE1		1

#define PMB_BUS_PCIE2		0
#define PMB_ADDR_PCIE2		(8 | PMB_BUS_PCIE2 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_PCIE2		1

#define PMB_BUS_PCIE3		0
#define PMB_ADDR_PCIE3		(9 | PMB_BUS_PCIE3 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_PCIE3		1

#define PMB_BUS_XRDP		1
#define PMB_ADDR_XRDP		(10 | PMB_BUS_XRDP << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_XRDP		3

#define PMB_BUS_ETH		0
#define PMB_ADDR_ETH		(11 | PMB_BUS_ETH << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ETH		4

#define PMB_BUS_RCCGROUP	1
#define PMB_ADDR_RCCGROUP	(12 | PMB_BUS_RCCGROUP << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_RCGROUP	8

#define PMB_BUS_SYSPLL2		1
#define PMB_ADDR_SYSPLL2	(13 | PMB_BUS_SYSPLL2 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_SYSPLL2	0

#define PMB_BUS_CRYPTO		0
#define PMB_ADDR_CRYPTO		(14 | PMB_BUS_CRYPTO << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_CRYPTO	1

#define PMB_BUS_BSTM		0
#define PMB_ADDR_BSTM		(15 | PMB_BUS_BSTM << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_BSTM		4

#define PMB_BUS_SYSMOD 		1
#define PMB_ADDR_SYSMOD 	(16 | PMB_BUS_SYSMOD << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_SYSMOD 	1

#define PMB_BUS_CPU_PVTMON		0
#define PMB_ADDR_CPU_PVTMON		(29 | PMB_BUS_CPU_PVTMON << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_CPU_PVTMON	0

#define PMB_BUS_ORION_PLL	0
#define PMB_ADDR_ORION_PLL	(32 | PMB_BUS_ORION_PLL << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ORION_PLL	0
#define PMB_BUS_BIU_PLL		PMB_BUS_ORION_PLL
#define PMB_ADDR_BIU_PLL	PMB_ADDR_ORION_PLL
#define PMB_ZONES_BIU_PLL	PMB_ZONES_ORION_PLL

#define PMB_BUS_ORION_BPCM	0
#define PMB_ADDR_ORION_BPCM	(33 | PMB_BUS_ORION_BPCM << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ORION_BPCM	4
#define PMB_BUS_BIU_BPCM	PMB_BUS_ORION_BPCM
#define PMB_ADDR_BIU_BPCM	PMB_ADDR_ORION_BPCM
#define PMB_ZONES_BIU_BPCM	PMB_ZONES_ORION_BPCM

#define PMB_BUS_ORION_CPU0	0
#define PMB_ADDR_ORION_CPU0	(34 | PMB_BUS_ORION_CPU0 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ORION_CPU0	1

#define PMB_BUS_ORION_CPU1	0
#define PMB_ADDR_ORION_CPU1	(35 | PMB_BUS_ORION_CPU1 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ORION_CPU1	1

#define PMB_BUS_ORION_CPU2	0
#define PMB_ADDR_ORION_CPU2	(36 | PMB_BUS_ORION_CPU2 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ORION_CPU2	1

#define PMB_BUS_ORION_CPU3	0
#define PMB_ADDR_ORION_CPU3	(37 | PMB_BUS_ORION_CPU3 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ORION_CPU3	1

#define PMB_BUS_ORION_NONCPU	0
#define PMB_ADDR_ORION_NONCPU	(38 | PMB_BUS_ORION_NONCPU << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_ORION_NONCPU	1

#define PMB_BUS_XPHY10G_0		0
#define PMB_ADDR_XPHY10G_0	(41 | PMB_BUS_XPHY10G_0 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_XPHY10G_0	2

#define PMB_BUS_XPHY10G_1		0
#define PMB_ADDR_XPHY10G_1	(42 | PMB_BUS_XPHY10G_1 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_XPHY10G_1	2

#define PMB_BUS_XPHY10G_2		0
#define PMB_ADDR_XPHY10G_2	(43 | PMB_BUS_XPHY10G_2 << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_XPHY10G_2	4

#define PMB_BUS_XPHY_SMB		1
#define PMB_ADDR_XPHY_SMB		(50 | PMB_BUS_XPHY_SMB << PMB_BUS_ID_SHIFT)
#define PMB_ZONES_XPHY_SMB		0

#include "pmc_sysfs.h"
static const struct bpcm_device bpcm_devs[] = {
	/* name			dev			zones */
	{"periph",		PMB_ADDR_PERIPH,	PMB_ZONES_PERIPH},
	{"chip_clkrst",		PMB_ADDR_CHIP_CLKRST,	PMB_ZONES_CHIP_CLKRST},
	{"syspll",		PMB_ADDR_SYSPLL,	PMB_ZONES_SYSPLL},
	{"syspll2",		PMB_ADDR_SYSPLL2,	PMB_ZONES_SYSPLL2},
	{"crypto",		PMB_ADDR_CRYPTO,	PMB_ZONES_CRYPTO},
	{"usb",			PMB_ADDR_USB,		PMB_ZONES_USB},
	{"xrdp",		PMB_ADDR_XRDP,		PMB_ZONES_XRDP},
	{"rccore",		PMB_ADDR_RCCGROUP,	PMB_ZONES_RCGROUP},
	{"eth",			PMB_ADDR_ETH,		PMB_ZONES_ETH},
	{"pcie0",		PMB_ADDR_PCIE0,		PMB_ZONES_PCIE0},
	{"pcie1",		PMB_ADDR_PCIE1,		PMB_ZONES_PCIE1},
	{"pcie2",		PMB_ADDR_PCIE2,		PMB_ZONES_PCIE2},
	{"pcie3",		PMB_ADDR_PCIE3,		PMB_ZONES_PCIE3},
	{"memc",		PMB_ADDR_MEMC,		PMB_ZONES_MEMC},
	{"biu_pll",		PMB_ADDR_BIU_PLL,	PMB_ZONES_BIU_PLL},
	{"biu",			PMB_ADDR_BIU_BPCM,	PMB_ZONES_BIU_BPCM},
	{"orion_cpu0",		PMB_ADDR_ORION_CPU0,	PMB_ZONES_ORION_CPU0},
	{"orion_cpu1",		PMB_ADDR_ORION_CPU1,	PMB_ZONES_ORION_CPU1},
	{"orion_cpu2",		PMB_ADDR_ORION_CPU2,	PMB_ZONES_ORION_CPU2},
	{"orion_cpu3",		PMB_ADDR_ORION_CPU3,	PMB_ZONES_ORION_CPU3},
	{"orion_noncpu",	PMB_ADDR_ORION_NONCPU,	PMB_ZONES_ORION_NONCPU},
	{"bstm", 			PMB_ADDR_BSTM, 			PMB_ZONES_BSTM},
	{"sysmod", 			PMB_ADDR_SYSMOD, 		PMB_ZONES_SYSMOD},
};

static const pmb_init_t xrdp_pmb[] = {
	/* name, dev, reset value */
	{"xrdp", PMB_ADDR_XRDP, 0xfffffff8},
	{"rccore", PMB_ADDR_RCCGROUP, 0xffffff00},
};

#endif
