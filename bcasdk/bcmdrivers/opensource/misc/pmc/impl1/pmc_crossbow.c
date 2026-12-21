/*
<:copyright-BRCM:2026:DUAL/GPL:standard

   Copyright (c) 2026 Broadcom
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
#include <linux/delay.h>

#include "pmc_drv.h"
#include "pmc_crossbow.h"
#include "BPCM.h"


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

	printk("pmc crossbow: crossbow reset\n");

	// Read ZONE_3/0 register with PMB_ADDR_CNP, ZONE_0, 0 offset
	status =
		ReadBPCMRegister(PMB_ADDR_CNP, BPCMZoneCtrlRegOffset(0), &reg);
	if (status == kPMC_NO_ERROR) {
		printk("status:%08x reg:%08x\n", status, reg);

		u32 orig_reg = reg; // Save original value for restoration

		// Step 2: Set bits 5, 4, 0
		reg |= 0x31;

		// Step 3: Clear bit 1
		reg &= ~0x2;

		// Step 4: Write ZONE_0 register
		status = WriteBPCMRegister(PMB_ADDR_CNP,
					   BPCMZoneCtrlRegOffset(0), reg);

		if (status == kPMC_NO_ERROR) {
			// Step 5: Set bit 7
			reg |= 0x80;

			// Step 6: Write ZONE_0 register
			status = WriteBPCMRegister(PMB_ADDR_CNP,
						   BPCMZoneCtrlRegOffset(0), reg);

			if (status == kPMC_NO_ERROR) {
				// Step 7: Clear bit 7
				reg &= ~0x80;

				// Step 8: Write ZONE_0 register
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

EXPORT_SYMBOL(pmc_crossbow_power_up);
EXPORT_SYMBOL(pmc_crossbow_power_down);
EXPORT_SYMBOL(pmc_crossbow_reset);

