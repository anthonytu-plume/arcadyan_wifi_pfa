// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright (c) 2013 Broadcom
 */

#include "pmc_drv.h"
#include "pmc_crossbow.h"
#include "asm/arch/BPCM.h"

int pmc_crossbow_power_up(void)
{
	return PowerOnDevice(PMB_ADDR_CNP);
}

int pmc_crossbow_power_down(void)
{
	return PowerOffDevice(PMB_ADDR_CNP, 0);
}

void pmc_crossbow_reset(void)
{
	int status;
	u32 reg;

	printf("pmc switch: crossbow reset\n");
	// Read ZONE_/0 register with PMB_ADDR_CNP, ZONE_/0, 0 offset
	status =
		ReadBPCMRegister(PMB_ADDR_CNP, BPCMZoneCtrlRegOffset(0), &reg);
	if (status == kPMC_NO_ERROR) {
		printf("status:%08x reg:%08x\n", status, reg);

		u32 orig_reg = reg; // Save original value for restoration

		// Step 2: Set bits 5, 4, 0
		reg |= 0x31;

		// Step 3: Clear bit 1
		reg &= ~0x2;

		// Step 4: Write ZONE_/0 register
		status = WriteBPCMRegister(PMB_ADDR_CNP,
					   BPCMZoneCtrlRegOffset(0), reg);

		if (status == kPMC_NO_ERROR) {
			// Step 5: Set bit 7
			reg |= 0x80;

			// Step 6: Write ZONE_/0 register
			status = WriteBPCMRegister(PMB_ADDR_CNP,
						   BPCMZoneCtrlRegOffset(0), reg);

			if (status == kPMC_NO_ERROR) {
				// Step 7: Clear bit 7
				reg &= ~0x80;

				// Step 8: Write ZONE_/0 register
				status = WriteBPCMRegister(PMB_ADDR_CNP,
							   BPCMZoneCtrlRegOffset(0), reg);

				if (status == kPMC_NO_ERROR) {
					// Step 9: Restore original value
					status = WriteBPCMRegister(PMB_ADDR_CNP,
								   BPCMZoneCtrlRegOffset(0),
								   orig_reg);
				}
			}
		}
	}
}

