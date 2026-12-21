// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2025 Broadcom Ltd.
 */

#include "pmc_drv.h"
#include "pmc_xphy.h"
#include "asm/arch/BPCM.h"

int pmc_xphy_power_up(void)
{
	int rc = -1;

#if IS_BCMCHIP(6776) || IS_BCMCHIP(6775)
	u32 xtal_control0;
	CLKRST_XTAL_CML xtal_cml;

	rc = ReadBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_cml), &xtal_cml.Reg32);
	if (rc) {
		printf("failed to read XTAL_CML\n");
		return rc;
	}
	/* Set CLKRST_XTAL_CML.RL and BIAS on channel 0 to 2 to all 3 */
	xtal_cml.xtal_cml0_bias = 3;
	xtal_cml.xtal_cml1_bias = 3;
	xtal_cml.xtal_cml2_bias = 3;
	xtal_cml.xtal_cml0_rl = 3;
	xtal_cml.xtal_cml1_rl = 3;
	xtal_cml.xtal_cml2_rl = 3;
	rc = WriteBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_cml), xtal_cml.Reg32);
	if (rc) {
		printf("failed to write XTAL_CML\n");
		return rc;
	}

	rc = ReadBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_control0), &xtal_control0);
	if (rc) {
		printf("failed to read CLKRST\n");
		return rc;
	}
	//update the bits as required.
	xtal_control0 |= 0x7 <<  12;
	rc = WriteBPCMRegister(PMB_ADDR_CHIP_CLKRST, CLKRSTBPCMRegOffset(xtal_control0), xtal_control0);
	if (rc) {
		printf("failed to write CLKRST\n");
		return rc;
	}
#endif

#if defined(PMB_ADDR_XPHY10G_0)
	rc = PowerOnDevice(PMB_ADDR_XPHY10G_0);
	if (rc) {
		printf("failed to power up XPHY#0\n");
		return rc;
	}
#endif
#if defined(PMB_ADDR_XPHY10G_1)
	rc = PowerOnDevice(PMB_ADDR_XPHY10G_1);
	if (rc) {
		printf("failed to power up XPHY#1\n");
		return rc;
	}
#endif

#if defined(PMB_ADDR_XPHY10G_2)
	rc = PowerOnDevice(PMB_ADDR_XPHY10G_2);
	if (rc) {
		printf("failed to power up XPHY#2\n");
		return rc;
	}
#endif

	return rc;
}

int pmc_xphy_power_down(void)
{
	int rc = -1;

#if defined(PMB_ADDR_XPHY10G_0)
	rc = PowerOffDevice(PMB_ADDR_XPHY10G_0, 0);
#endif
#if defined(PMB_ADDR_XPHY10G_1)
	rc = PowerOffDevice(PMB_ADDR_XPHY10G_1, 0);
#endif
#if defined(PMB_ADDR_XPHY10G_2)
	rc = PowerOffDevice(PMB_ADDR_XPHY10G_2, 0);
#endif

	return rc;
}

