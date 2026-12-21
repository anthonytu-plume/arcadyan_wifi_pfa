/*
	<:copyright-BRCM:2024:DUAL/GPL:standard

	Copyright (c) 2024 Broadcom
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

/* Portion of this code may have been modified by generative ai */

#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/types.h>
#include <linux/errno.h>
#include <linux/pvmap.h>

/**
 * pvmap_g: Global PVMAP instance for bufmem region
 *
 * This global variable provides a read-only physical-to-virtual address
 * mapping for the bufmem memory region used by MPM.
 *
 * - Initialized once by pvmap_init() during system boot
 * - Read-only after initialization (safe for concurrent access)
 * - Exported for use by kernel modules
 */
pvmap_t pvmap_g = {
	.v64_base.u64 = 0,
	.v64_ceil.u64 = 0,
	.p64_base.u64 = 0,
	.p64_ceil.u64 = 0,
	.win_size = 0,
};
pvmap_t *const pvmap_gp = &pvmap_g;
EXPORT_SYMBOL(pvmap_gp);

/**
 * pvmap_init - Initialize the global bufmem PVMAP
 * @virt_addr: Virtual base address of the bufmem region
 * @phys_addr: Physical base address of the bufmem region
 * @size: Size of the bufmem region in bytes
 *
 * Initializes the global pvmap_g with the provided address mapping.
 * This function enforces write-once semantics - it can only be called once
 * successfully. Subsequent calls will return an error.
 *
 * Note: The size is stored internally as 4-byte words in pvmap_g.win_size
 *
 * Return: 0 on success, -EINVAL if already initialized or invalid parameters
 */
int pvmap_init(void *virt_addr, phys_addr_t phys_addr, uint32_t size)
{

	/* Validate parameters */
	if (!virt_addr || !phys_addr || !size) {
		pr_err("pvmap_init: invalid parameters (virt=%px, phys=%pa, size=0x%x)\n",
		       virt_addr, &phys_addr, size);
		return -EINVAL;
	}

	/* Enforce write-once semantics */
	if (pvmap_g.win_size != 0) {
		pr_err("pvmap_init: already initialized (size_words=0x%x)\n",
		       pvmap_g.win_size);
		return -EINVAL;
	}

	/* Initialize virtual address window */
	pvmap_g.v64_base.vptr = virt_addr;
	pvmap_g.v64_ceil.uptr = (uintptr_t)virt_addr + size;

	/* Initialize physical address window */
	pvmap_g.p64_base.u64 = (uint64_t)phys_addr;
	pvmap_g.p64_ceil.u64 = (uint64_t)phys_addr + size;

	/* Set window size */
	pvmap_g.win_size = size;

	pr_info("pvmap_init: initialized (virt=%px, phys=%pa, size=0x%x bytes)\n",
		virt_addr, &phys_addr, size);

	return 0;
}
EXPORT_SYMBOL(pvmap_init);

