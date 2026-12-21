/***********************************************************************
 *
 * Copyright (c) 2026 Broadcom
 * All Rights Reserved
 *
 * <:copyright-BRCM:2026:DUAL/GPL:standard
 * 
 *    Copyright (c) 2026 Broadcom
 *    All Rights Reserved
 * 
 * Unless you and Broadcom execute a separate written software license
 * agreement governing use of this software, this software is licensed
 * to you under the terms of the GNU General Public License version 2
 * (the "GPL"), available at http://www.broadcom.com/licenses/GPLv2.php,
 * with the following added to such license:
 * 
 *    As a special exception, the copyright holders of this software give
 *    you permission to link this software with independent modules, and
 *    to copy and distribute the resulting executable under terms of your
 *    choice, provided that you also meet, for each linked independent
 *    module, the terms and conditions of the license of that module.
 *    An independent module is a module which is not derived from this
 *    software.  The special exception does not apply to any modifications
 *    of the software.
 * 
 * Not withstanding the above, under no circumstances may you combine
 * this software in any way with any other Broadcom software provided
 * under a license other than the GPL, without Broadcom's express prior
 * written consent.
 * 
 * :>
 *
 ************************************************************************/

/**
 * @file astro_redwood_a0_dependencies.h
 * @author Ben Bradshaw
 * @brief Functions that the user must implement when using this API
 */

#pragma once

/**
 * @brief User implemented delay function, delay must be at least this long.
 * @param msecs Delay in milliseconds
 */
void     astro_redwood_a0_delay_ms(uint32_t msecs);

/**
 * @brief User implemented register write function.
 * @param address Address to write to
 * @param value Value to write at address
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_reg_write32(uint32_t address, uint32_t value);

/**
 * @brief User implemented register read function.
 * @param address Address to read from
 * @param[out] value Register value
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_reg_read32(uint32_t address, uint32_t *value);

/**
 * @brief User implemented memory write function that writes len bytes
 * from buff to address.
 * @param address Starting address to write to
 * @param buff Buffer storing bytes to write
 * @param len Number of bytes to write
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_mem_write8(uint32_t address, uint8_t *buff, uint32_t len);

/**
 * @brief User implemented memory read function that reads len bytes
 * from address, writing them to buff. The buff pointer points to
 * previously allocated memory.
 * @param address Starting address to read from
 * @param buff Buffer that will be written to
 * @param len Number of bytes to read
 * @return Returns zero for success, non-zero otherwise
 */
int astro_redwood_a0_mem_read8(uint32_t address, uint8_t *buff, uint32_t len);
