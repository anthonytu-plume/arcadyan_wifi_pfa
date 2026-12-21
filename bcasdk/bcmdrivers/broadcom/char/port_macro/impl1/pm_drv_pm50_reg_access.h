/*
   Copyright (c) 2026 Broadcom Limited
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

#ifndef _PM_DRV_PM50_REG_ACCESS_H_
#define _PM_DRV_PM50_REG_ACCESS_H_

#define ULONG_MAX	(~0UL)
#define ULLONG_MAX	(~0ULL)

#define PM_DRV_MASK32(offset, width) pm_drv_mask32(offset, width)
#define PM_DRV_MASK64(offset, width) pm_drv_mask64(offset, width)

#define PM_REG_ADDR_REL2ABS(stage, addr, port, base, offset) ((stage << 26) | (base) | ((addr) << (offset)) | (port))

static inline unsigned long pm_drv_mask32(uint64_t offset, uint64_t width)
{
	return width == 32 ? ULONG_MAX : (((1 << width) - 1) << offset);
}

static inline unsigned long long pm_drv_mask64(uint64_t offset, uint64_t width)
{
	return width == 64 ? ULLONG_MAX : (((1ULL << width) - 1) << offset);
}

int pm_drv_pm50_reg_read32(uint8_t instance, uint32_t addr, uint32_t *data);
int pm_drv_pm50_reg_write32(uint8_t instance, uint32_t addr, uint32_t data);
int pm_drv_pm50_reg_read64(uint8_t instance, uint32_t addr, uint64_t *data);
int pm_drv_pm50_reg_write64(uint8_t instance, uint32_t addr, uint64_t data);
int pm_drv_pm50_phy_reg_read32(uint8_t instance, uint32_t addr, uint32_t *data);
int pm_drv_pm50_phy_reg_write32(uint8_t instance, uint32_t addr, uint32_t data);
int pm_drv_pm50_phy_mem_read32(uint8_t instance, uint32_t type, uint32_t index, const uint32_t *data);
int pm_drv_pm50_phy_mem_write32(uint8_t instance, uint32_t type, uint32_t index, const uint32_t *data);
int pm_drv_pm50_cdmib_mem_read_row(uint8_t instance, uint8_t lane, uint32_t row, const uint64_t *data);
int pm_drv_pm50_pmd_reg_read(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t *data);
int pm_drv_pm50_pmd_reg_write(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t data);
int pm_drv_pm50_pcs_reg_read(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t *data);
int pm_drv_pm50_pcs_reg_write(uint8_t instance, uint8_t lane, uint16_t addr, uint16_t data);

#endif
