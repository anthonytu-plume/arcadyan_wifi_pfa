/* SPDX-License-Identifier: GPL-2.0+
 *
 *  Copyright 2023 Broadcom Ltd.
 */

/**********************************************************************
 *
 * FAILSAFE boot implementation
 *
 **********************************************************************
 */

#include <linux/ctype.h>
#include <linux/io.h>
#include "linux/printk.h"
#include <asm/arch/misc.h>
#include "bcm_bootstate.h"
#include <bcm_failsafe_boot.h>

#if defined(CONFIG_SPL_BUILD)
/* Used to track search offset for binary blobs other than SPL */
static uint32_t fbr_current __attribute__((section(".data"))) ;

int bcm_failsafe_boot_check(void)
{
	int ret = 0;

	if ((bcmbca_get_reset_status() & WARM_RESET_STATUS_FLAG)) {
		/* We are here due to warm reset - Check reason and phase */
		u32 reset_reason =  bcmbca_get_boot_reason();
		u32 boot_phase = reset_reason & BCM_BOOT_PHASE_MASK;

		/* If SPL/TPL did not complete before last reset ==> activate failsafe path */
		if (boot_phase == BCM_BOOT_PHASE_TPL || boot_phase == BCM_BOOT_PHASE_SPL) {

			/* get current fbr value */
			fbr_current = bcmbca_get_fbr();

			/* If current SPL loaded from non-failsafe region, set fbr to point to failsafe region */
			if ((fbr_current * CONFIG_BCM_FAILSAFE_FLASH_WINDOW_SIZE) < CONFIG_BCM_FAILSAFE_SEARCH_OFFSET) {
				bcmbca_set_fbr(CONFIG_BCM_FAILSAFE_SEARCH_OFFSET
					       / CONFIG_BCM_FAILSAFE_FLASH_WINDOW_SIZE);
				/* Reset fbr_current as we are still running SPL loaded from non-failsafe region
				 * we therefore also want to load other blobs from non-failsafe region
				 */
				fbr_current = 0;
			} else {
				/* If current SPL already loaded from failsafe region, set fbr to next offset */
				bcmbca_set_fbr(fbr_current + 1);

				/* Set fbr_current to start of failsafe region, as we are running SPL from failsafe
				 * region we therefore want to load other blobs from failsafe region
				 */
				fbr_current = (CONFIG_BCM_FAILSAFE_SEARCH_OFFSET
					       / CONFIG_BCM_FAILSAFE_FLASH_WINDOW_SIZE);

				/* Indicate failsafe boot */
				ret = 1;
			}
#if defined(CONFIG_BCM4918) || defined(CONFIG_BCM6776)
			/* WDT no longer flags software reset so we need force SW_RESET_STATUS for bootrom to search
			 * for failsafe image correctly. We only do this on WDTX_RESET_STATUS and NOT when there
			 * already is a SW_RESET_STATUS
			 */
			if (!(bcmbca_get_reset_status() & (POR_RESET_STATUS | SW_RESET_STATUS)) &&
			    (bcmbca_get_reset_status() & (WDT0_RESET_STATUS | WDT1_RESET_STATUS))) {
				writel(SOFT_RST, WD1TIMER_CONTROL);
			}
#endif
		}
	}
	return (ret);
}

uint32_t bcm_failsafe_boot_offset(void)
{
	if ((bcmbca_get_reset_status() & WARM_RESET_STATUS_FLAG))
		return (fbr_current * CONFIG_BCM_FAILSAFE_FLASH_WINDOW_SIZE);

	return 0;
}

void bcm_failsafe_boot_init(void)
{
	fbr_current = 0;
}
#endif

void bcm_failsafe_boot_clear(void)
{
	bcmbca_clr_fbr();
}
