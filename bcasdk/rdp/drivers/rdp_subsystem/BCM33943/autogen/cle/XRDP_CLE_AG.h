/*
   Copyright (c) 2026 Broadcom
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


#ifndef _XRDP_CLE_AG_H_
#define _XRDP_CLE_AG_H_

#include "ru_types.h"

#define CLE_CL_BLOCK_ENABLE_FIELD_MASK 0x00000001
#define CLE_CL_BLOCK_ENABLE_FIELD_WIDTH 1
#define CLE_CL_BLOCK_ENABLE_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_CL_BLOCK_ENABLE_FIELD;
#endif
extern const ru_reg_rec CLE_CL_BLOCK_REG;
#define CLE_CL_BLOCK_REG_OFFSET 0x00000000
#define CLE_CL_BLOCK_REG_RAM_CNT 272

#define CLE_CTRL_INIT_FIELD_MASK 0x00000001
#define CLE_CTRL_INIT_FIELD_WIDTH 1
#define CLE_CTRL_INIT_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_CTRL_INIT_FIELD;
#endif
#define CLE_CTRL_MAX_CYCLES_FIELD_MASK 0x0000FFF0
#define CLE_CTRL_MAX_CYCLES_FIELD_WIDTH 12
#define CLE_CTRL_MAX_CYCLES_FIELD_SHIFT 4
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_CTRL_MAX_CYCLES_FIELD;
#endif
#define CLE_CTRL_SPARE_FIELD_MASK 0xFFFF0000
#define CLE_CTRL_SPARE_FIELD_WIDTH 16
#define CLE_CTRL_SPARE_FIELD_SHIFT 16
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_CTRL_SPARE_FIELD;
#endif
extern const ru_reg_rec CLE_CTRL_REG;
#define CLE_CTRL_REG_OFFSET 0x00001000

#define CLE_UPDATE_UPDATE_FIELD_MASK 0x00000001
#define CLE_UPDATE_UPDATE_FIELD_WIDTH 1
#define CLE_UPDATE_UPDATE_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_UPDATE_UPDATE_FIELD;
#endif
extern const ru_reg_rec CLE_UPDATE_REG;
#define CLE_UPDATE_REG_OFFSET 0x00001004

#define CLE_STATUS_INIT_DONE_FIELD_MASK 0x00000001
#define CLE_STATUS_INIT_DONE_FIELD_WIDTH 1
#define CLE_STATUS_INIT_DONE_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_STATUS_INIT_DONE_FIELD;
#endif
#define CLE_STATUS_BUSY_CHECK_FIELD_MASK 0x00000002
#define CLE_STATUS_BUSY_CHECK_FIELD_WIDTH 1
#define CLE_STATUS_BUSY_CHECK_FIELD_SHIFT 1
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_STATUS_BUSY_CHECK_FIELD;
#endif
extern const ru_reg_rec CLE_STATUS_REG;
#define CLE_STATUS_REG_OFFSET 0x00001008

#define CLE_GRP_CONFIG_ENTRY_HI_FIELD_MASK 0x000001FF
#define CLE_GRP_CONFIG_ENTRY_HI_FIELD_WIDTH 9
#define CLE_GRP_CONFIG_ENTRY_HI_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_GRP_CONFIG_ENTRY_HI_FIELD;
#endif
#define CLE_GRP_CONFIG_ENTRY_LO_FIELD_MASK 0x01FF0000
#define CLE_GRP_CONFIG_ENTRY_LO_FIELD_WIDTH 9
#define CLE_GRP_CONFIG_ENTRY_LO_FIELD_SHIFT 16
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_GRP_CONFIG_ENTRY_LO_FIELD;
#endif
extern const ru_reg_rec CLE_GRP_CONFIG_REG;
#define CLE_GRP_CONFIG_REG_OFFSET 0x00002010
#define CLE_GRP_CONFIG_REG_RAM_CNT 6

#define CLE_INT_STATUS_CMD_ERR_FIELD_MASK 0x00000001
#define CLE_INT_STATUS_CMD_ERR_FIELD_WIDTH 1
#define CLE_INT_STATUS_CMD_ERR_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_INT_STATUS_CMD_ERR_FIELD;
#endif
#define CLE_INT_STATUS_TIMEOUT_ERR_FIELD_MASK 0x00000002
#define CLE_INT_STATUS_TIMEOUT_ERR_FIELD_WIDTH 1
#define CLE_INT_STATUS_TIMEOUT_ERR_FIELD_SHIFT 1
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_INT_STATUS_TIMEOUT_ERR_FIELD;
#endif
extern const ru_reg_rec CLE_INT_STATUS_REG;
#define CLE_INT_STATUS_REG_OFFSET 0x00002080

#define CLE_INT_MASK_CMD_ERR_FIELD_MASK 0x00000001
#define CLE_INT_MASK_CMD_ERR_FIELD_WIDTH 1
#define CLE_INT_MASK_CMD_ERR_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_INT_MASK_CMD_ERR_FIELD;
#endif
#define CLE_INT_MASK_TIMEOUT_ERR_FIELD_MASK 0x00000002
#define CLE_INT_MASK_TIMEOUT_ERR_FIELD_WIDTH 1
#define CLE_INT_MASK_TIMEOUT_ERR_FIELD_SHIFT 1
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_INT_MASK_TIMEOUT_ERR_FIELD;
#endif
extern const ru_reg_rec CLE_INT_MASK_REG;
#define CLE_INT_MASK_REG_OFFSET 0x00002084

#define CLE_CTRL_1_CMD_STOP_FIELD_MASK 0x00000001
#define CLE_CTRL_1_CMD_STOP_FIELD_WIDTH 1
#define CLE_CTRL_1_CMD_STOP_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_CTRL_1_CMD_STOP_FIELD;
#endif
#define CLE_CTRL_1_CMD_DISABLE_FIELD_MASK 0x00000002
#define CLE_CTRL_1_CMD_DISABLE_FIELD_WIDTH 1
#define CLE_CTRL_1_CMD_DISABLE_FIELD_SHIFT 1
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_CTRL_1_CMD_DISABLE_FIELD;
#endif
extern const ru_reg_rec CLE_CTRL_1_REG;
#define CLE_CTRL_1_REG_OFFSET 0x00003000

#define CLE_STS_DEBUG_FIELD_MASK 0xFFFFFFFF
#define CLE_STS_DEBUG_FIELD_WIDTH 32
#define CLE_STS_DEBUG_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_STS_DEBUG_FIELD;
#endif
extern const ru_reg_rec CLE_STS_REG;
#define CLE_STS_REG_OFFSET 0x00003004

#define CLE_KEY_KEY_FIELD_MASK 0xFFFFFFFF
#define CLE_KEY_KEY_FIELD_WIDTH 32
#define CLE_KEY_KEY_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_KEY_KEY_FIELD;
#endif
extern const ru_reg_rec CLE_KEY_REG;
#define CLE_KEY_REG_OFFSET 0x00003010
#define CLE_KEY_REG_RAM_CNT 24

#define CLE_STS_BLOCK_DEBUG_FIELD_MASK 0xFFFFFFFF
#define CLE_STS_BLOCK_DEBUG_FIELD_WIDTH 32
#define CLE_STS_BLOCK_DEBUG_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_STS_BLOCK_DEBUG_FIELD;
#endif
extern const ru_reg_rec CLE_STS_BLOCK_REG;
#define CLE_STS_BLOCK_REG_OFFSET 0x00003080
#define CLE_STS_BLOCK_REG_RAM_CNT 272

#define CLE_DATA_DATA_FIELD_MASK 0xFFFFFFFF
#define CLE_DATA_DATA_FIELD_WIDTH 32
#define CLE_DATA_DATA_FIELD_SHIFT 0
#if RU_INCLUDE_FIELD_DB
extern const ru_field_rec CLE_DATA_DATA_FIELD;
#endif
extern const ru_reg_rec CLE_DATA_REG;
#define CLE_DATA_REG_OFFSET 0x00008000
#define CLE_DATA_REG_RAM_CNT 139264

extern const ru_block_rec CLE_BLOCK;

#endif
