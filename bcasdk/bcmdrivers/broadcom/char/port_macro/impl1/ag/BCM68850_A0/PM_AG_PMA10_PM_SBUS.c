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

#include "PM_AG_PMA10_PM_SBUS.h"

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_SBUS_ID, TYPE: type_SBUS_ID
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PORT_ID *****/
const ru_field_rec PMA10_PM_SBUS_SBUS_ID_PORT_ID_FIELD =
{
	"PORT_ID",
#if RU_INCLUDE_DESC
	"",
	"TBD\n",
#endif
	{ PMA10_PM_SBUS_SBUS_ID_PORT_ID_FIELD_MASK },
	{ PMA10_PM_SBUS_SBUS_ID_PORT_ID_FIELD_WIDTH },
	{ PMA10_PM_SBUS_SBUS_ID_PORT_ID_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CMIC_ID *****/
const ru_field_rec PMA10_PM_SBUS_SBUS_ID_CMIC_ID_FIELD =
{
	"CMIC_ID",
#if RU_INCLUDE_DESC
	"",
	"TBD\n",
#endif
	{ PMA10_PM_SBUS_SBUS_ID_CMIC_ID_FIELD_MASK },
	{ PMA10_PM_SBUS_SBUS_ID_CMIC_ID_FIELD_WIDTH },
	{ PMA10_PM_SBUS_SBUS_ID_CMIC_ID_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_SBUS_ID_FIELDS[] =
{
	&PMA10_PM_SBUS_SBUS_ID_PORT_ID_FIELD,
	&PMA10_PM_SBUS_SBUS_ID_CMIC_ID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_SBUS_ID *****/
const ru_reg_rec PMA10_PM_SBUS_SBUS_ID_REG =
{
	"SBUS_ID",
#if RU_INCLUDE_DESC
	"SBUS_ID Register",
	"SBUS ID register\n",
#endif
	32,
	{ PMA10_PM_SBUS_SBUS_ID_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	103,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	2,
	PMA10_PM_SBUS_SBUS_ID_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_TIMEOUT, TYPE: type_TIMEOUT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMEOUT_CNT *****/
const ru_field_rec PMA10_PM_SBUS_TIMEOUT_TIMEOUT_CNT_FIELD =
{
	"TIMEOUT_CNT",
#if RU_INCLUDE_DESC
	"",
	"Number of sbus clock cycles transaction should complete.\nIf the transaction does not complete within the programmed value, an interrupt is set. The interrupt is reset by the transaction completing.\n",
#endif
	{ PMA10_PM_SBUS_TIMEOUT_TIMEOUT_CNT_FIELD_MASK },
	{ PMA10_PM_SBUS_TIMEOUT_TIMEOUT_CNT_FIELD_WIDTH },
	{ PMA10_PM_SBUS_TIMEOUT_TIMEOUT_CNT_FIELD_SHIFT },
	65535,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_TIMEOUT_FIELDS[] =
{
	&PMA10_PM_SBUS_TIMEOUT_TIMEOUT_CNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_TIMEOUT *****/
const ru_reg_rec PMA10_PM_SBUS_TIMEOUT_REG =
{
	"TIMEOUT",
#if RU_INCLUDE_DESC
	"TIMEOUT Register",
	"Timeout register\n",
#endif
	32,
	{ PMA10_PM_SBUS_TIMEOUT_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	104,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA10_PM_SBUS_TIMEOUT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_TIMEOUT_STATUS, TYPE: type_TIMEOUT_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STATUS *****/
const ru_field_rec PMA10_PM_SBUS_TIMEOUT_STATUS_STATUS_FIELD =
{
	"STATUS",
#if RU_INCLUDE_DESC
	"",
	"bit 0 : direct access timeout status.\nbit 1 : indirect0 access timeout status.\nvalue 0 : transaction complete in TIMEOUT sbus clock cycles.\nvalue 1 : transaction not complete in TIMEOUT sbus clock cycles.\n",
#endif
	{ PMA10_PM_SBUS_TIMEOUT_STATUS_STATUS_FIELD_MASK },
	{ PMA10_PM_SBUS_TIMEOUT_STATUS_STATUS_FIELD_WIDTH },
	{ PMA10_PM_SBUS_TIMEOUT_STATUS_STATUS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_TIMEOUT_STATUS_FIELDS[] =
{
	&PMA10_PM_SBUS_TIMEOUT_STATUS_STATUS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_TIMEOUT_STATUS *****/
const ru_reg_rec PMA10_PM_SBUS_TIMEOUT_STATUS_REG =
{
	"TIMEOUT_STATUS",
#if RU_INCLUDE_DESC
	"TIMEOUT_STATUS Register",
	"Timeout status register\n",
#endif
	32,
	{ PMA10_PM_SBUS_TIMEOUT_STATUS_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	105,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA10_PM_SBUS_TIMEOUT_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH, TYPE: type_DIRECT_WRITE_DATA_HIGH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_DATA_FIELD =
{
	"DATA",
#if RU_INCLUDE_DESC
	"",
	"64-bit register bits [63:32].\n",
#endif
	{ PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_DATA_FIELD_MASK },
	{ PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_DATA_FIELD_WIDTH },
	{ PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_DATA_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_FIELDS[] =
{
	&PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH *****/
const ru_reg_rec PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_REG =
{
	"DIRECT_WRITE_DATA_HIGH",
#if RU_INCLUDE_DESC
	"DIRECT_WRITE_DATA_HIGH Register",
	"Direct write access MSB register\n",
#endif
	32,
	{ PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	106,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH, TYPE: type_DIRECT_READ_DATA_HIGH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_DATA_FIELD =
{
	"DATA",
#if RU_INCLUDE_DESC
	"",
	"64-bit register bits [63:32].\n",
#endif
	{ PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_DATA_FIELD_MASK },
	{ PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_DATA_FIELD_WIDTH },
	{ PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_DATA_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_FIELDS[] =
{
	&PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH *****/
const ru_reg_rec PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_REG =
{
	"DIRECT_READ_DATA_HIGH",
#if RU_INCLUDE_DESC
	"DIRECT_READ_DATA_HIGH Register",
	"Direct read access MSB register\n",
#endif
	32,
	{ PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	107,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_INDIRECT_COMMAND, TYPE: type_INDIRECT_COMMAND
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ADDR *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_COMMAND_ADDR_FIELD =
{
	"ADDR",
#if RU_INCLUDE_DESC
	"",
	"Indirect access address register. Encoded as:\nADDR[25:22] - STAGE_ID[3:0] CDPORT is 1, CDMAC is 0\nADDR[21]    - Access Type\n1'b1: Memory   access. The memory   access address used will come from the INDIRECT_ADDR_PHASE register.\n1'b0: Register access. The register access address used will come from the INDIRECT_COMMAND[addr]\nADDR[20]    - Request register type.\n1'b1: Generic access\n1'b0: Per Port access\nADDR[19:17] - PORT_ID[2:0] for per port register access. If generic register access, or memory access set to 3'b000.\nADDR[16:00] - Register index. For register access\nNote: ADDR[2:0]=3'b000 and for memory access ADDR[3:0]=4'b0000.\n\nValid memory index range is 0x0-0x7FF. Serdes program memory is\naccessed when CLPORT_WC_UCMEM_CTRL.ACCESS_MODE=1. Serdes program\nmemory is write-only. Serdes register access is indirect and\nperformed using memory index 0. Serdes registers are accessed when\nCLPORT_WC_UCMEM_CTRL.ACCESS_MODE=0.\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_ADDR_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_ADDR_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_ADDR_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DLEN *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_COMMAND_DLEN_FIELD =
{
	"DLEN",
#if RU_INCLUDE_DESC
	"",
	"Number of 32-bit words.\n3'b000 -  1 word  ( 4 bytes)\n3'b001 -  2 words ( 8 bytes)\n3'b010 -  3 words (12 bytes)\n3'b011 -  4 words (16 bytes)\n3'b100 -  5 words (20 bytes)\n3'b101 -  8 words (32 bytes)\n3'b110 - 12 words (48 bytes)\n3'b111 - 16 words (64 bytes)\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_DLEN_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_DLEN_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_DLEN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: READ *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_COMMAND_READ_FIELD =
{
	"READ",
#if RU_INCLUDE_DESC
	"",
	"0: write access.  1: read access.\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_READ_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_READ_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_READ_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ERR *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_COMMAND_ERR_FIELD =
{
	"ERR",
#if RU_INCLUDE_DESC
	"",
	"Transaction Status. When the transaction has completed (START_BUSY = 0 after it was set to 1) and this bit is set, it indicates that register/memory transaction completed with error.\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_ERR_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_ERR_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_ERR_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: START_BUSY *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_COMMAND_START_BUSY_FIELD =
{
	"START_BUSY",
#if RU_INCLUDE_DESC
	"",
	"START_BUSY, Self-clearing. CPU writes this bit to 1 in order to\ninitiate indirect register read/write transaction. When transaction\ncompletes hardware clears this bit.\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_START_BUSY_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_START_BUSY_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_START_BUSY_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_INDIRECT_COMMAND_FIELDS[] =
{
	&PMA10_PM_SBUS_INDIRECT_COMMAND_ADDR_FIELD,
	&PMA10_PM_SBUS_INDIRECT_COMMAND_DLEN_FIELD,
	&PMA10_PM_SBUS_INDIRECT_COMMAND_READ_FIELD,
	&PMA10_PM_SBUS_INDIRECT_COMMAND_ERR_FIELD,
	&PMA10_PM_SBUS_INDIRECT_COMMAND_START_BUSY_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_INDIRECT_COMMAND *****/
const ru_reg_rec PMA10_PM_SBUS_INDIRECT_COMMAND_REG =
{
	"INDIRECT_COMMAND",
#if RU_INCLUDE_DESC
	"INDIRECT_COMMAND Register",
	"Indirect command register\n",
#endif
	32,
	{ PMA10_PM_SBUS_INDIRECT_COMMAND_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	108,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	5,
	PMA10_PM_SBUS_INDIRECT_COMMAND_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_INDIRECT_WRITE_DATA, TYPE: type_INDIRECT_WRITE_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_WRITE_DATA_DATA_FIELD =
{
	"DATA",
#if RU_INCLUDE_DESC
	"",
	"Data.\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_WRITE_DATA_DATA_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_WRITE_DATA_DATA_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_WRITE_DATA_DATA_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_INDIRECT_WRITE_DATA_FIELDS[] =
{
	&PMA10_PM_SBUS_INDIRECT_WRITE_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_INDIRECT_WRITE_DATA *****/
const ru_reg_rec PMA10_PM_SBUS_INDIRECT_WRITE_DATA_REG =
{
	"INDIRECT_WRITE_DATA",
#if RU_INCLUDE_DESC
	"INDIRECT_WRITE_DATA Register",
	"Indirect write data register\nRegister 0 corresponds to bit [31:0] of the transaction, Register 1 corresponds to bits [63:32] and so on. Register 0 is written in S-BUS data bit 0, Register 1 in S-BUS data bit 1 and so on.\n",
#endif
	32,
	{ PMA10_PM_SBUS_INDIRECT_WRITE_DATA_REG_OFFSET },
	{ PMA10_PM_SBUS_INDIRECT_WRITE_DATA_REG_RAM_CNT, 4 },
	{ 0, 0 },
	109,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA10_PM_SBUS_INDIRECT_WRITE_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_INDIRECT_ADDR_PHASE, TYPE: type_INDIRECT_ADDR_PHASE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_DATA_FIELD =
{
	"DATA",
#if RU_INCLUDE_DESC
	"",
	"Address.\nIndirect read address register for memory access. See INDIRECT_COMMAND[addr].\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_DATA_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_DATA_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_DATA_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_FIELDS[] =
{
	&PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_INDIRECT_ADDR_PHASE *****/
const ru_reg_rec PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_REG =
{
	"INDIRECT_ADDR_PHASE",
#if RU_INCLUDE_DESC
	"INDIRECT_ADDR_PHASE Register",
	"Indirect read address register for memory access. See INDIRECT_COMMAND[addr].\nThis register is used for certain SBUS transaction to access the TSC memory. The address should be written here as well as INDIRECT_ACCESS_COMMAND. This is used when bit [21] of INDIRECT_ACCESS_COMMAND is 1'b1.\n",
#endif
	32,
	{ PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	110,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_SBUS_INDIRECT_READ_DATA, TYPE: type_INDIRECT_READ_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec PMA10_PM_SBUS_INDIRECT_READ_DATA_DATA_FIELD =
{
	"DATA",
#if RU_INCLUDE_DESC
	"",
	"Data.\n",
#endif
	{ PMA10_PM_SBUS_INDIRECT_READ_DATA_DATA_FIELD_MASK },
	{ PMA10_PM_SBUS_INDIRECT_READ_DATA_DATA_FIELD_WIDTH },
	{ PMA10_PM_SBUS_INDIRECT_READ_DATA_DATA_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_SBUS_INDIRECT_READ_DATA_FIELDS[] =
{
	&PMA10_PM_SBUS_INDIRECT_READ_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_SBUS_INDIRECT_READ_DATA *****/
const ru_reg_rec PMA10_PM_SBUS_INDIRECT_READ_DATA_REG =
{
	"INDIRECT_READ_DATA",
#if RU_INCLUDE_DESC
	"INDIRECT_READ_DATA Register",
	"Indirect read data register. Register 0 corresponds to bit [31:0] of the transaction, Register 1 corresponds to bits [63:32] and so on.\n",
#endif
	32,
	{ PMA10_PM_SBUS_INDIRECT_READ_DATA_REG_OFFSET },
	{ PMA10_PM_SBUS_INDIRECT_READ_DATA_REG_RAM_CNT, 4 },
	{ 0, 0 },
	111,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA10_PM_SBUS_INDIRECT_READ_DATA_FIELDS,
#endif
};

unsigned long PMA10_PM_SBUS_ADDRS[] =
{
	0x80880200,
};

static const ru_reg_rec *PMA10_PM_SBUS_REGS[] =
{
	&PMA10_PM_SBUS_SBUS_ID_REG,
	&PMA10_PM_SBUS_TIMEOUT_REG,
	&PMA10_PM_SBUS_TIMEOUT_STATUS_REG,
	&PMA10_PM_SBUS_DIRECT_WRITE_DATA_HIGH_REG,
	&PMA10_PM_SBUS_DIRECT_READ_DATA_HIGH_REG,
	&PMA10_PM_SBUS_INDIRECT_COMMAND_REG,
	&PMA10_PM_SBUS_INDIRECT_WRITE_DATA_REG,
	&PMA10_PM_SBUS_INDIRECT_ADDR_PHASE_REG,
	&PMA10_PM_SBUS_INDIRECT_READ_DATA_REG,
};

const ru_block_rec PMA10_PM_SBUS_BLOCK =
{
	"PMA10_PM_SBUS",
	{ 0x0000009C },
	PMA10_PM_SBUS_ADDRS,
	1,
	9,
	PMA10_PM_SBUS_REGS,
};
