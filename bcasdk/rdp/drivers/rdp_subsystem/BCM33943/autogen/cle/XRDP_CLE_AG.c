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


#include "XRDP_CLE_AG.h"

/******************************************************************************
 * Register: NAME: CLE_CL_BLOCK, TYPE: CONFIG_CL_BLOCK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE *****/
const ru_field_rec CLE_CL_BLOCK_ENABLE_FIELD =
{
    "ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Enable for this block\n",
#endif
    { CLE_CL_BLOCK_ENABLE_FIELD_MASK },
    { CLE_CL_BLOCK_ENABLE_FIELD_WIDTH },
    { CLE_CL_BLOCK_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_CL_BLOCK_FIELDS[] =
{
    &CLE_CL_BLOCK_ENABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_CL_BLOCK *****/
const ru_reg_rec CLE_CL_BLOCK_REG =
{
    "CL_BLOCK",
#if RU_INCLUDE_DESC
    "Classifier Block Config",
    "Classifier Block Config\n",
#endif
    32,
    { CLE_CL_BLOCK_REG_OFFSET },
    { CLE_CL_BLOCK_REG_RAM_CNT, 4 },
    { 0, 0 },
    317,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    CLE_CL_BLOCK_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_CTRL, TYPE: CONFIG_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT *****/
const ru_field_rec CLE_CTRL_INIT_FIELD =
{
    "INIT",
#if RU_INCLUDE_DESC
    "",
    "HW Initialize CLE Block Memories to 0\n",
#endif
    { CLE_CTRL_INIT_FIELD_MASK },
    { CLE_CTRL_INIT_FIELD_WIDTH },
    { CLE_CTRL_INIT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MAX_CYCLES *****/
const ru_field_rec CLE_CTRL_MAX_CYCLES_FIELD =
{
    "MAX_CYCLES",
#if RU_INCLUDE_DESC
    "",
    "Maximum Cycles allowed for compare before erroring.  Disabled with 0\n",
#endif
    { CLE_CTRL_MAX_CYCLES_FIELD_MASK },
    { CLE_CTRL_MAX_CYCLES_FIELD_WIDTH },
    { CLE_CTRL_MAX_CYCLES_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPARE *****/
const ru_field_rec CLE_CTRL_SPARE_FIELD =
{
    "SPARE",
#if RU_INCLUDE_DESC
    "",
    "Spare\n",
#endif
    { CLE_CTRL_SPARE_FIELD_MASK },
    { CLE_CTRL_SPARE_FIELD_WIDTH },
    { CLE_CTRL_SPARE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_CTRL_FIELDS[] =
{
    &CLE_CTRL_INIT_FIELD,
    &CLE_CTRL_MAX_CYCLES_FIELD,
    &CLE_CTRL_SPARE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_CTRL *****/
const ru_reg_rec CLE_CTRL_REG =
{
    "CTRL",
#if RU_INCLUDE_DESC
    "Control Register",
    "Control\n",
#endif
    32,
    { CLE_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    318,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    CLE_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_UPDATE, TYPE: CONFIG_ENTRY_UPDATE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: UPDATE *****/
const ru_field_rec CLE_UPDATE_UPDATE_FIELD =
{
    "UPDATE",
#if RU_INCLUDE_DESC
    "",
    "Update Index and Enable Values\n",
#endif
    { CLE_UPDATE_UPDATE_FIELD_MASK },
    { CLE_UPDATE_UPDATE_FIELD_WIDTH },
    { CLE_UPDATE_UPDATE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_UPDATE_FIELDS[] =
{
    &CLE_UPDATE_UPDATE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_UPDATE *****/
const ru_reg_rec CLE_UPDATE_REG =
{
    "UPDATE",
#if RU_INCLUDE_DESC
    "Update Register",
    "This register controls when the enable and index values take effect in the Classifer BLOCK CFG registers.  Writing the load bit will trigger the load operation and it will be complete when the read back value is the written value.  This loading is delayed while a pending compare is going on, hence the delay of up to number of fields cycles.  This allows for a single cycle enable/disable of multiple blocks.",
#endif
    32,
    { CLE_UPDATE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    319,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    CLE_UPDATE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_STATUS, TYPE: CONFIG_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT_DONE *****/
const ru_field_rec CLE_STATUS_INIT_DONE_FIELD =
{
    "INIT_DONE",
#if RU_INCLUDE_DESC
    "",
    "HW Initialiation Done\n",
#endif
    { CLE_STATUS_INIT_DONE_FIELD_MASK },
    { CLE_STATUS_INIT_DONE_FIELD_WIDTH },
    { CLE_STATUS_INIT_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BUSY_CHECK *****/
const ru_field_rec CLE_STATUS_BUSY_CHECK_FIELD =
{
    "BUSY_CHECK",
#if RU_INCLUDE_DESC
    "",
    "This bit is written by SW when an entry needs to be updated.  HW will clear this bit each time the CLE is idle indicating that all written values have taken affect and it's safe to make further changes to entries.  Note that SW is required to clear this bit by writing a 0 to it after each use (ie. before using again).  This is due to an artifact of the way rdb registers are generated.\"",
#endif
    { CLE_STATUS_BUSY_CHECK_FIELD_MASK },
    { CLE_STATUS_BUSY_CHECK_FIELD_WIDTH },
    { CLE_STATUS_BUSY_CHECK_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_STATUS_FIELDS[] =
{
    &CLE_STATUS_INIT_DONE_FIELD,
    &CLE_STATUS_BUSY_CHECK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_STATUS *****/
const ru_reg_rec CLE_STATUS_REG =
{
    "STATUS",
#if RU_INCLUDE_DESC
    "Status Register",
    "Status Register\n",
#endif
    32,
    { CLE_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    320,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    CLE_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_GRP_CONFIG, TYPE: CONFIG_GRP_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENTRY_HI *****/
const ru_field_rec CLE_GRP_CONFIG_ENTRY_HI_FIELD =
{
    "ENTRY_HI",
#if RU_INCLUDE_DESC
    "",
    "The highest index classifier in this group.  NOTE: If the CLE is configured with fixed groups then this register is unused.",
#endif
    { CLE_GRP_CONFIG_ENTRY_HI_FIELD_MASK },
    { CLE_GRP_CONFIG_ENTRY_HI_FIELD_WIDTH },
    { CLE_GRP_CONFIG_ENTRY_HI_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ENTRY_LO *****/
const ru_field_rec CLE_GRP_CONFIG_ENTRY_LO_FIELD =
{
    "ENTRY_LO",
#if RU_INCLUDE_DESC
    "",
    "\"The lowest index classifier in this group.\n",
#endif
    { CLE_GRP_CONFIG_ENTRY_LO_FIELD_MASK },
    { CLE_GRP_CONFIG_ENTRY_LO_FIELD_WIDTH },
    { CLE_GRP_CONFIG_ENTRY_LO_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_GRP_CONFIG_FIELDS[] =
{
    &CLE_GRP_CONFIG_ENTRY_HI_FIELD,
    &CLE_GRP_CONFIG_ENTRY_LO_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_GRP_CONFIG *****/
const ru_reg_rec CLE_GRP_CONFIG_REG =
{
    "GRP_CONFIG",
#if RU_INCLUDE_DESC
    "Classifier Group Config",
    "Classifier Group Config\n",
#endif
    32,
    { CLE_GRP_CONFIG_REG_OFFSET },
    { CLE_GRP_CONFIG_REG_RAM_CNT, 4 },
    { 0, 0 },
    321,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    CLE_GRP_CONFIG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_INT_STATUS, TYPE: INT_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CMD_ERR *****/
const ru_field_rec CLE_INT_STATUS_CMD_ERR_FIELD =
{
    "CMD_ERR",
#if RU_INCLUDE_DESC
    "",
    "Indicates an illegal command has been detected\n",
#endif
    { CLE_INT_STATUS_CMD_ERR_FIELD_MASK },
    { CLE_INT_STATUS_CMD_ERR_FIELD_WIDTH },
    { CLE_INT_STATUS_CMD_ERR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMEOUT_ERR *****/
const ru_field_rec CLE_INT_STATUS_TIMEOUT_ERR_FIELD =
{
    "TIMEOUT_ERR",
#if RU_INCLUDE_DESC
    "",
    "Indicates compare took longer than expected maximum\n",
#endif
    { CLE_INT_STATUS_TIMEOUT_ERR_FIELD_MASK },
    { CLE_INT_STATUS_TIMEOUT_ERR_FIELD_WIDTH },
    { CLE_INT_STATUS_TIMEOUT_ERR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_INT_STATUS_FIELDS[] =
{
    &CLE_INT_STATUS_CMD_ERR_FIELD,
    &CLE_INT_STATUS_TIMEOUT_ERR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_INT_STATUS *****/
const ru_reg_rec CLE_INT_STATUS_REG =
{
    "INT_STATUS",
#if RU_INCLUDE_DESC
    "Interrupt Status",
    "Status\n",
#endif
    32,
    { CLE_INT_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    322,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    CLE_INT_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_INT_MASK, TYPE: INT_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CMD_ERR *****/
const ru_field_rec CLE_INT_MASK_CMD_ERR_FIELD =
{
    "CMD_ERR",
#if RU_INCLUDE_DESC
    "",
    "Indicates an illegal command has been detected\n",
#endif
    { CLE_INT_MASK_CMD_ERR_FIELD_MASK },
    { CLE_INT_MASK_CMD_ERR_FIELD_WIDTH },
    { CLE_INT_MASK_CMD_ERR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMEOUT_ERR *****/
const ru_field_rec CLE_INT_MASK_TIMEOUT_ERR_FIELD =
{
    "TIMEOUT_ERR",
#if RU_INCLUDE_DESC
    "",
    "Indicates compare took longer than expected maximum\n",
#endif
    { CLE_INT_MASK_TIMEOUT_ERR_FIELD_MASK },
    { CLE_INT_MASK_TIMEOUT_ERR_FIELD_WIDTH },
    { CLE_INT_MASK_TIMEOUT_ERR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_INT_MASK_FIELDS[] =
{
    &CLE_INT_MASK_CMD_ERR_FIELD,
    &CLE_INT_MASK_TIMEOUT_ERR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_INT_MASK *****/
const ru_reg_rec CLE_INT_MASK_REG =
{
    "INT_MASK",
#if RU_INCLUDE_DESC
    "Interrupt Mask",
    "Set to 1 to allow status to propogate to interrupt output\n",
#endif
    32,
    { CLE_INT_MASK_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    323,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    CLE_INT_MASK_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_CTRL_1, TYPE: DEBUG_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CMD_STOP *****/
const ru_field_rec CLE_CTRL_1_CMD_STOP_FIELD =
{
    "CMD_STOP",
#if RU_INCLUDE_DESC
    "",
    "Force immediate stop of all classifer compares\n",
#endif
    { CLE_CTRL_1_CMD_STOP_FIELD_MASK },
    { CLE_CTRL_1_CMD_STOP_FIELD_WIDTH },
    { CLE_CTRL_1_CMD_STOP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CMD_DISABLE *****/
const ru_field_rec CLE_CTRL_1_CMD_DISABLE_FIELD =
{
    "CMD_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disable Command Processing.  Can be used if there are issues with\nmemory programming while compares are on-going.  In order to use\nprogram this bit then use normal busy_check to ensure the\nengine is disabled.\n",
#endif
    { CLE_CTRL_1_CMD_DISABLE_FIELD_MASK },
    { CLE_CTRL_1_CMD_DISABLE_FIELD_WIDTH },
    { CLE_CTRL_1_CMD_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_CTRL_1_FIELDS[] =
{
    &CLE_CTRL_1_CMD_STOP_FIELD,
    &CLE_CTRL_1_CMD_DISABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_CTRL_1 *****/
const ru_reg_rec CLE_CTRL_1_REG =
{
    "CTRL_1",
#if RU_INCLUDE_DESC
    "Control Register",
    "Debug Control\n",
#endif
    32,
    { CLE_CTRL_1_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    324,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    CLE_CTRL_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_STS, TYPE: DEBUG_STS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DEBUG *****/
const ru_field_rec CLE_STS_DEBUG_FIELD =
{
    "DEBUG",
#if RU_INCLUDE_DESC
    "",
    "DEBUG\n",
#endif
    { CLE_STS_DEBUG_FIELD_MASK },
    { CLE_STS_DEBUG_FIELD_WIDTH },
    { CLE_STS_DEBUG_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_STS_FIELDS[] =
{
    &CLE_STS_DEBUG_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_STS *****/
const ru_reg_rec CLE_STS_REG =
{
    "STS",
#if RU_INCLUDE_DESC
    "Status Register",
    "Status\n",
#endif
    32,
    { CLE_STS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    325,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    CLE_STS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_KEY, TYPE: DEBUG_KEY
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: KEY *****/
const ru_field_rec CLE_KEY_KEY_FIELD =
{
    "KEY",
#if RU_INCLUDE_DESC
    "",
    "KEY Bytes\n",
#endif
    { CLE_KEY_KEY_FIELD_MASK },
    { CLE_KEY_KEY_FIELD_WIDTH },
    { CLE_KEY_KEY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_KEY_FIELDS[] =
{
    &CLE_KEY_KEY_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_KEY *****/
const ru_reg_rec CLE_KEY_REG =
{
    "KEY",
#if RU_INCLUDE_DESC
    "KEY Readback Register",
    "Key Readback Register\n",
#endif
    32,
    { CLE_KEY_REG_OFFSET },
    { CLE_KEY_REG_RAM_CNT, 4 },
    { 0, 0 },
    326,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    CLE_KEY_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_STS_BLOCK, TYPE: DEBUG_BLK_STS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DEBUG *****/
const ru_field_rec CLE_STS_BLOCK_DEBUG_FIELD =
{
    "DEBUG",
#if RU_INCLUDE_DESC
    "",
    "DEBUG\n",
#endif
    { CLE_STS_BLOCK_DEBUG_FIELD_MASK },
    { CLE_STS_BLOCK_DEBUG_FIELD_WIDTH },
    { CLE_STS_BLOCK_DEBUG_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_STS_BLOCK_FIELDS[] =
{
    &CLE_STS_BLOCK_DEBUG_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_STS_BLOCK *****/
const ru_reg_rec CLE_STS_BLOCK_REG =
{
    "STS_BLOCK",
#if RU_INCLUDE_DESC
    "Block Status Register",
    "Block Status\n",
#endif
    32,
    { CLE_STS_BLOCK_REG_OFFSET },
    { CLE_STS_BLOCK_REG_RAM_CNT, 4 },
    { 0, 0 },
    327,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    CLE_STS_BLOCK_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: CLE_DATA, TYPE: CL_MEM_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec CLE_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Classifier header or field data structure\n",
#endif
    { CLE_DATA_DATA_FIELD_MASK },
    { CLE_DATA_DATA_FIELD_WIDTH },
    { CLE_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *CLE_DATA_FIELDS[] =
{
    &CLE_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: CLE_DATA *****/
const ru_reg_rec CLE_DATA_REG =
{
    "DATA",
#if RU_INCLUDE_DESC
    "Classifier Memory Data",
    "Classifier Memory Data\n",
#endif
    32,
    { CLE_DATA_REG_OFFSET },
    { CLE_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    328,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    CLE_DATA_FIELDS,
#endif
};

unsigned long CLE_ADDRS[] =
{
    0xD6600000,
};

static const ru_reg_rec *CLE_REGS[] =
{
    &CLE_CL_BLOCK_REG,
    &CLE_CTRL_REG,
    &CLE_UPDATE_REG,
    &CLE_STATUS_REG,
    &CLE_GRP_CONFIG_REG,
    &CLE_INT_STATUS_REG,
    &CLE_INT_MASK_REG,
    &CLE_CTRL_1_REG,
    &CLE_STS_REG,
    &CLE_KEY_REG,
    &CLE_STS_BLOCK_REG,
    &CLE_DATA_REG,
};

const ru_block_rec CLE_BLOCK =
{
    "CLE",
#if RU_INCLUDE_SIZE
    { 0x00090000 },
#endif
    { CLE_ADDRS },
    { 1 },
    12,
    CLE_REGS,
};
