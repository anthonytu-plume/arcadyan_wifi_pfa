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

#ifndef _PM_AG_DRV_PMA50_PM_SBUS_H_
#define _PM_AG_DRV_PMA50_PM_SBUS_H_

#include <ru.h>

typedef struct
{
	uint32_t addr;
	uint8_t dlen;
	uint8_t read;
	uint8_t err;
	uint8_t start_busy;
} pma50_pm_sbus_indirect_command;


/**********************************************************************************************************************
 * port_id:
 * 		TBD
 * cmic_id:
 * 		TBD
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_sbus_id_set(uint8_t instance, uint8_t port_id, uint8_t cmic_id);
int pm_ag_drv_pma50_pm_sbus_sbus_id_get(uint8_t instance, uint8_t *port_id, uint8_t *cmic_id);

/**********************************************************************************************************************
 * timeout_cnt:
 * 		Number of sbus clock cycles transaction should complete.
 * 		If the transaction does not complete within the programmed value, an interrupt is set. The interrupt is reset by
 * 		the transaction completing.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_timeout_set(uint8_t instance, uint16_t timeout_cnt);
int pm_ag_drv_pma50_pm_sbus_timeout_get(uint8_t instance, uint16_t *timeout_cnt);

/**********************************************************************************************************************
 * status:
 * 		bit 0 : direct access timeout status.
 * 		bit 1 : indirect0 access timeout status.
 * 		value 0 : transaction complete in TIMEOUT sbus clock cycles.
 * 		value 1 : transaction not complete in TIMEOUT sbus clock cycles.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_timeout_status_get(uint8_t instance, uint8_t *status);

/**********************************************************************************************************************
 * data:
 * 		64-bit register bits [63:32].
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_direct_write_data_high_set(uint8_t instance, uint32_t data);
int pm_ag_drv_pma50_pm_sbus_direct_write_data_high_get(uint8_t instance, uint32_t *data);

/**********************************************************************************************************************
 * data:
 * 		64-bit register bits [63:32].
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_direct_read_data_high_set(uint8_t instance, uint32_t data);
int pm_ag_drv_pma50_pm_sbus_direct_read_data_high_get(uint8_t instance, uint32_t *data);

/**********************************************************************************************************************
 * addr:
 * 		Indirect access address register. Encoded as:
 * 		ADDR[25:22] - STAGE_ID[3:0] CDPORT is 1, CDMAC is 0
 * 		ADDR[21]    - Access Type
 * 		1'b1: Memory   access. The memory   access address used will come from the INDIRECT_ADDR_PHASE register.
 * 		1'b0: Register access. The register access address used will come from the INDIRECT_COMMAND[addr]
 * 		ADDR[20]    - Request register type.
 * 		1'b1: Generic access
 * 		1'b0: Per Port access
 * 		ADDR[19:17] - PORT_ID[2:0] for per port register access. If generic register access, or memory access set to
 * 		3'b000.
 * 		ADDR[16:00] - Register index. For register access
 * 		Note: ADDR[2:0]=3'b000 and for memory access ADDR[3:0]=4'b0000.
 * 		
 * 		Valid memory index range is 0x0-0x7FF. Serdes program memory is
 * 		accessed when CLPORT_WC_UCMEM_CTRL.ACCESS_MODE=1. Serdes program
 * 		memory is write-only. Serdes register access is indirect and
 * 		performed using memory index 0. Serdes registers are accessed when
 * 		CLPORT_WC_UCMEM_CTRL.ACCESS_MODE=0.
 * dlen:
 * 		Number of 32-bit words.
 * 		3'b000 -  1 word  ( 4 bytes)
 * 		3'b001 -  2 words ( 8 bytes)
 * 		3'b010 -  3 words (12 bytes)
 * 		3'b011 -  4 words (16 bytes)
 * 		3'b100 -  5 words (20 bytes)
 * 		3'b101 -  8 words (32 bytes)
 * 		3'b110 - 12 words (48 bytes)
 * 		3'b111 - 16 words (64 bytes)
 * read:
 * 		0: write access.  1: read access.
 * err:
 * 		Transaction Status. When the transaction has completed (START_BUSY = 0 after it was set to 1) and this bit is
 * 		set, it indicates that register/memory transaction completed with error.
 * start_busy:
 * 		START_BUSY, Self-clearing. CPU writes this bit to 1 in order to
 * 		initiate indirect register read/write transaction. When transaction
 * 		completes hardware clears this bit.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_indirect_command_set(uint8_t instance, const pma50_pm_sbus_indirect_command *indirect_command);
int pm_ag_drv_pma50_pm_sbus_indirect_command_get(uint8_t instance, pma50_pm_sbus_indirect_command *indirect_command);

/**********************************************************************************************************************
 * data:
 * 		Data.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_indirect_write_data_set(uint8_t instance, uint8_t address, uint32_t data);
int pm_ag_drv_pma50_pm_sbus_indirect_write_data_get(uint8_t instance, uint8_t address, uint32_t *data);

/**********************************************************************************************************************
 * data:
 * 		Address.
 * 		Indirect read address register for memory access. See INDIRECT_COMMAND[addr].
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_set(uint8_t instance, uint32_t data);
int pm_ag_drv_pma50_pm_sbus_indirect_addr_phase_get(uint8_t instance, uint32_t *data);

/**********************************************************************************************************************
 * data:
 * 		Data.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_sbus_indirect_read_data_set(uint8_t instance, uint8_t address, uint32_t data);
int pm_ag_drv_pma50_pm_sbus_indirect_read_data_get(uint8_t instance, uint8_t address, uint32_t *data);

#endif
