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


#include "XRDP_FPM_BB_AG.h"

/******************************************************************************
 * Register: NAME: FPM_BB_FORCE, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_FORCE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FORCE *****/
const ru_field_rec FPM_BB_FORCE_FORCE_FIELD =
{
    "FORCE",
#if RU_INCLUDE_DESC
    "",
    "Write 1 to force BB transaction\n",
#endif
    { FPM_BB_FORCE_FORCE_FIELD_MASK },
    { FPM_BB_FORCE_FORCE_FIELD_WIDTH },
    { FPM_BB_FORCE_FORCE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_FORCE_FIELDS[] =
{
    &FPM_BB_FORCE_FORCE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_FORCE *****/
const ru_reg_rec FPM_BB_FORCE_REG =
{
    "FORCE",
#if RU_INCLUDE_DESC
    "FPM_BB_FORCE Register",
    "Write this register to force FPM_BB transaction\n",
#endif
    32,
    { FPM_BB_FORCE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1780,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_FORCE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_FORCED_CTRL, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_FORCED_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CTRL *****/
const ru_field_rec FPM_BB_FORCED_CTRL_CTRL_FIELD =
{
    "CTRL",
#if RU_INCLUDE_DESC
    "",
    "Forced control\n",
#endif
    { FPM_BB_FORCED_CTRL_CTRL_FIELD_MASK },
    { FPM_BB_FORCED_CTRL_CTRL_FIELD_WIDTH },
    { FPM_BB_FORCED_CTRL_CTRL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_FORCED_CTRL_FIELDS[] =
{
    &FPM_BB_FORCED_CTRL_CTRL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_FORCED_CTRL *****/
const ru_reg_rec FPM_BB_FORCED_CTRL_REG =
{
    "FORCED_CTRL",
#if RU_INCLUDE_DESC
    "FPM_BB_FORCED_CTRL Register",
    "Control to be sent on forced transaction\n",
#endif
    32,
    { FPM_BB_FORCED_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1781,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_FORCED_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_FORCED_ADDR, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_FORCED_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: TA_ADDR *****/
const ru_field_rec FPM_BB_FORCED_ADDR_TA_ADDR_FIELD =
{
    "TA_ADDR",
#if RU_INCLUDE_DESC
    "",
    "Forced TA address\n",
#endif
    { FPM_BB_FORCED_ADDR_TA_ADDR_FIELD_MASK },
    { FPM_BB_FORCED_ADDR_TA_ADDR_FIELD_WIDTH },
    { FPM_BB_FORCED_ADDR_TA_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DEST_ADDR *****/
const ru_field_rec FPM_BB_FORCED_ADDR_DEST_ADDR_FIELD =
{
    "DEST_ADDR",
#if RU_INCLUDE_DESC
    "",
    "Forced destination address\n",
#endif
    { FPM_BB_FORCED_ADDR_DEST_ADDR_FIELD_MASK },
    { FPM_BB_FORCED_ADDR_DEST_ADDR_FIELD_WIDTH },
    { FPM_BB_FORCED_ADDR_DEST_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_FORCED_ADDR_FIELDS[] =
{
    &FPM_BB_FORCED_ADDR_TA_ADDR_FIELD,
    &FPM_BB_FORCED_ADDR_DEST_ADDR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_FORCED_ADDR *****/
const ru_reg_rec FPM_BB_FORCED_ADDR_REG =
{
    "FORCED_ADDR",
#if RU_INCLUDE_DESC
    "FPM_BB_FORCED_ADDR Register",
    "Address to be sent on forced transaction\n",
#endif
    32,
    { FPM_BB_FORCED_ADDR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1782,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    FPM_BB_FORCED_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_FORCED_DATA, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_FORCED_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec FPM_BB_FORCED_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Forced data\n",
#endif
    { FPM_BB_FORCED_DATA_DATA_FIELD_MASK },
    { FPM_BB_FORCED_DATA_DATA_FIELD_WIDTH },
    { FPM_BB_FORCED_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_FORCED_DATA_FIELDS[] =
{
    &FPM_BB_FORCED_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_FORCED_DATA *****/
const ru_reg_rec FPM_BB_FORCED_DATA_REG =
{
    "FORCED_DATA",
#if RU_INCLUDE_DESC
    "FPM_BB_FORCED_DATA Register",
    "Data to be sent on forced transaction\n",
#endif
    32,
    { FPM_BB_FORCED_DATA_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1783,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_FORCED_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_CFG, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RXFIFO_SW_ADDR *****/
const ru_field_rec FPM_BB_DBG_CFG_RXFIFO_SW_ADDR_FIELD =
{
    "RXFIFO_SW_ADDR",
#if RU_INCLUDE_DESC
    "",
    "SW address for reading FPM BB RXFIFO\n",
#endif
    { FPM_BB_DBG_CFG_RXFIFO_SW_ADDR_FIELD_MASK },
    { FPM_BB_DBG_CFG_RXFIFO_SW_ADDR_FIELD_WIDTH },
    { FPM_BB_DBG_CFG_RXFIFO_SW_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TXFIFO_SW_ADDR *****/
const ru_field_rec FPM_BB_DBG_CFG_TXFIFO_SW_ADDR_FIELD =
{
    "TXFIFO_SW_ADDR",
#if RU_INCLUDE_DESC
    "",
    "SW address for reading FPM BB TXFIFO\n",
#endif
    { FPM_BB_DBG_CFG_TXFIFO_SW_ADDR_FIELD_MASK },
    { FPM_BB_DBG_CFG_TXFIFO_SW_ADDR_FIELD_WIDTH },
    { FPM_BB_DBG_CFG_TXFIFO_SW_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RXFIFO_SW_RST *****/
const ru_field_rec FPM_BB_DBG_CFG_RXFIFO_SW_RST_FIELD =
{
    "RXFIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "SW reset for FPM BB RXFIFO\n",
#endif
    { FPM_BB_DBG_CFG_RXFIFO_SW_RST_FIELD_MASK },
    { FPM_BB_DBG_CFG_RXFIFO_SW_RST_FIELD_WIDTH },
    { FPM_BB_DBG_CFG_RXFIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TXFIFO_SW_RST *****/
const ru_field_rec FPM_BB_DBG_CFG_TXFIFO_SW_RST_FIELD =
{
    "TXFIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "SW reset for FPM BB TXFIFO\n",
#endif
    { FPM_BB_DBG_CFG_TXFIFO_SW_RST_FIELD_MASK },
    { FPM_BB_DBG_CFG_TXFIFO_SW_RST_FIELD_WIDTH },
    { FPM_BB_DBG_CFG_TXFIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_CFG_FIELDS[] =
{
    &FPM_BB_DBG_CFG_RXFIFO_SW_ADDR_FIELD,
    &FPM_BB_DBG_CFG_TXFIFO_SW_ADDR_FIELD,
    &FPM_BB_DBG_CFG_RXFIFO_SW_RST_FIELD,
    &FPM_BB_DBG_CFG_TXFIFO_SW_RST_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_CFG *****/
const ru_reg_rec FPM_BB_DBG_CFG_REG =
{
    "DBG_CFG",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_CFG Register",
    "Set SW addr to read FPM_BB FIFOs\n",
#endif
    32,
    { FPM_BB_DBG_CFG_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1784,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    FPM_BB_DBG_CFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_RXFIFO_STS, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_RXFIFO_STS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_EMPTY *****/
const ru_field_rec FPM_BB_DBG_RXFIFO_STS_FIFO_EMPTY_FIELD =
{
    "FIFO_EMPTY",
#if RU_INCLUDE_DESC
    "",
    "FIFO is empty\n",
#endif
    { FPM_BB_DBG_RXFIFO_STS_FIFO_EMPTY_FIELD_MASK },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_EMPTY_FIELD_WIDTH },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_EMPTY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FULL *****/
const ru_field_rec FPM_BB_DBG_RXFIFO_STS_FIFO_FULL_FIELD =
{
    "FIFO_FULL",
#if RU_INCLUDE_DESC
    "",
    "FIFO is full\n",
#endif
    { FPM_BB_DBG_RXFIFO_STS_FIFO_FULL_FIELD_MASK },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_FULL_FIELD_WIDTH },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_USED_WORDS *****/
const ru_field_rec FPM_BB_DBG_RXFIFO_STS_FIFO_USED_WORDS_FIELD =
{
    "FIFO_USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { FPM_BB_DBG_RXFIFO_STS_FIFO_USED_WORDS_FIELD_MASK },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_USED_WORDS_FIELD_WIDTH },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_RD_CNTR *****/
const ru_field_rec FPM_BB_DBG_RXFIFO_STS_FIFO_RD_CNTR_FIELD =
{
    "FIFO_RD_CNTR",
#if RU_INCLUDE_DESC
    "",
    "Write counter\n",
#endif
    { FPM_BB_DBG_RXFIFO_STS_FIFO_RD_CNTR_FIELD_MASK },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_RD_CNTR_FIELD_WIDTH },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_RD_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_WR_CNTR *****/
const ru_field_rec FPM_BB_DBG_RXFIFO_STS_FIFO_WR_CNTR_FIELD =
{
    "FIFO_WR_CNTR",
#if RU_INCLUDE_DESC
    "",
    "Write counter\n",
#endif
    { FPM_BB_DBG_RXFIFO_STS_FIFO_WR_CNTR_FIELD_MASK },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_WR_CNTR_FIELD_WIDTH },
    { FPM_BB_DBG_RXFIFO_STS_FIFO_WR_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_RXFIFO_STS_FIELDS[] =
{
    &FPM_BB_DBG_RXFIFO_STS_FIFO_EMPTY_FIELD,
    &FPM_BB_DBG_RXFIFO_STS_FIFO_FULL_FIELD,
    &FPM_BB_DBG_RXFIFO_STS_FIFO_USED_WORDS_FIELD,
    &FPM_BB_DBG_RXFIFO_STS_FIFO_RD_CNTR_FIELD,
    &FPM_BB_DBG_RXFIFO_STS_FIFO_WR_CNTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_RXFIFO_STS *****/
const ru_reg_rec FPM_BB_DBG_RXFIFO_STS_REG =
{
    "DBG_RXFIFO_STS",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_RXFIFO_STS Register",
    "Status of FPM BB RXFIFO\n",
#endif
    32,
    { FPM_BB_DBG_RXFIFO_STS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1785,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    FPM_BB_DBG_RXFIFO_STS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_TXFIFO_STS, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_TXFIFO_STS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_EMPTY *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_STS_FIFO_EMPTY_FIELD =
{
    "FIFO_EMPTY",
#if RU_INCLUDE_DESC
    "",
    "FIFO is empty\n",
#endif
    { FPM_BB_DBG_TXFIFO_STS_FIFO_EMPTY_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_EMPTY_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_EMPTY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FULL *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_STS_FIFO_FULL_FIELD =
{
    "FIFO_FULL",
#if RU_INCLUDE_DESC
    "",
    "FIFO is full\n",
#endif
    { FPM_BB_DBG_TXFIFO_STS_FIFO_FULL_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_FULL_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_USED_WORDS *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_STS_FIFO_USED_WORDS_FIELD =
{
    "FIFO_USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { FPM_BB_DBG_TXFIFO_STS_FIFO_USED_WORDS_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_USED_WORDS_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_RD_CNTR *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_STS_FIFO_RD_CNTR_FIELD =
{
    "FIFO_RD_CNTR",
#if RU_INCLUDE_DESC
    "",
    "Write counter\n",
#endif
    { FPM_BB_DBG_TXFIFO_STS_FIFO_RD_CNTR_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_RD_CNTR_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_RD_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_WR_CNTR *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_STS_FIFO_WR_CNTR_FIELD =
{
    "FIFO_WR_CNTR",
#if RU_INCLUDE_DESC
    "",
    "Write counter\n",
#endif
    { FPM_BB_DBG_TXFIFO_STS_FIFO_WR_CNTR_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_WR_CNTR_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_STS_FIFO_WR_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_TXFIFO_STS_FIELDS[] =
{
    &FPM_BB_DBG_TXFIFO_STS_FIFO_EMPTY_FIELD,
    &FPM_BB_DBG_TXFIFO_STS_FIFO_FULL_FIELD,
    &FPM_BB_DBG_TXFIFO_STS_FIFO_USED_WORDS_FIELD,
    &FPM_BB_DBG_TXFIFO_STS_FIFO_RD_CNTR_FIELD,
    &FPM_BB_DBG_TXFIFO_STS_FIFO_WR_CNTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_TXFIFO_STS *****/
const ru_reg_rec FPM_BB_DBG_TXFIFO_STS_REG =
{
    "DBG_TXFIFO_STS",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_TXFIFO_STS Register",
    "Status of FPM BB TXFIFO\n",
#endif
    32,
    { FPM_BB_DBG_TXFIFO_STS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1786,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    FPM_BB_DBG_TXFIFO_STS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_RXFIFO_DATA1, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_RXFIFO_DATA1
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec FPM_BB_DBG_RXFIFO_DATA1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "data\n",
#endif
    { FPM_BB_DBG_RXFIFO_DATA1_DATA_FIELD_MASK },
    { FPM_BB_DBG_RXFIFO_DATA1_DATA_FIELD_WIDTH },
    { FPM_BB_DBG_RXFIFO_DATA1_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_RXFIFO_DATA1_FIELDS[] =
{
    &FPM_BB_DBG_RXFIFO_DATA1_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_RXFIFO_DATA1 *****/
const ru_reg_rec FPM_BB_DBG_RXFIFO_DATA1_REG =
{
    "DBG_RXFIFO_DATA1",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_RXFIFO_DATA1 Register",
    "Data from FPM BB RXFIFO bits [31:0]\n",
#endif
    32,
    { FPM_BB_DBG_RXFIFO_DATA1_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1787,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_DBG_RXFIFO_DATA1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_RXFIFO_DATA2, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_RXFIFO_DATA2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec FPM_BB_DBG_RXFIFO_DATA2_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "data\n",
#endif
    { FPM_BB_DBG_RXFIFO_DATA2_DATA_FIELD_MASK },
    { FPM_BB_DBG_RXFIFO_DATA2_DATA_FIELD_WIDTH },
    { FPM_BB_DBG_RXFIFO_DATA2_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_RXFIFO_DATA2_FIELDS[] =
{
    &FPM_BB_DBG_RXFIFO_DATA2_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_RXFIFO_DATA2 *****/
const ru_reg_rec FPM_BB_DBG_RXFIFO_DATA2_REG =
{
    "DBG_RXFIFO_DATA2",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_RXFIFO_DATA2 Register",
    "Data from FPM BB RXFIFO bits [39:32]\n",
#endif
    32,
    { FPM_BB_DBG_RXFIFO_DATA2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1788,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_DBG_RXFIFO_DATA2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_TXFIFO_DATA1, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_TXFIFO_DATA1
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_DATA1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "data\n",
#endif
    { FPM_BB_DBG_TXFIFO_DATA1_DATA_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_DATA1_DATA_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_DATA1_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_TXFIFO_DATA1_FIELDS[] =
{
    &FPM_BB_DBG_TXFIFO_DATA1_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_TXFIFO_DATA1 *****/
const ru_reg_rec FPM_BB_DBG_TXFIFO_DATA1_REG =
{
    "DBG_TXFIFO_DATA1",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_TXFIFO_DATA1 Register",
    "Data from FPM BB TXFIFO bits [31:0]\n",
#endif
    32,
    { FPM_BB_DBG_TXFIFO_DATA1_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1789,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_DBG_TXFIFO_DATA1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_TXFIFO_DATA2, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_TXFIFO_DATA2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_DATA2_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "data\n",
#endif
    { FPM_BB_DBG_TXFIFO_DATA2_DATA_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_DATA2_DATA_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_DATA2_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_TXFIFO_DATA2_FIELDS[] =
{
    &FPM_BB_DBG_TXFIFO_DATA2_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_TXFIFO_DATA2 *****/
const ru_reg_rec FPM_BB_DBG_TXFIFO_DATA2_REG =
{
    "DBG_TXFIFO_DATA2",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_TXFIFO_DATA2 Register",
    "Data from FPM BB TXFIFO bits [63:32]\n",
#endif
    32,
    { FPM_BB_DBG_TXFIFO_DATA2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1790,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_DBG_TXFIFO_DATA2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_DBG_TXFIFO_DATA3, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_DBG_TXFIFO_DATA3
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec FPM_BB_DBG_TXFIFO_DATA3_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "data\n",
#endif
    { FPM_BB_DBG_TXFIFO_DATA3_DATA_FIELD_MASK },
    { FPM_BB_DBG_TXFIFO_DATA3_DATA_FIELD_WIDTH },
    { FPM_BB_DBG_TXFIFO_DATA3_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_DBG_TXFIFO_DATA3_FIELDS[] =
{
    &FPM_BB_DBG_TXFIFO_DATA3_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_DBG_TXFIFO_DATA3 *****/
const ru_reg_rec FPM_BB_DBG_TXFIFO_DATA3_REG =
{
    "DBG_TXFIFO_DATA3",
#if RU_INCLUDE_DESC
    "FPM_BB_DBG_TXFIFO_DATA3 Register",
    "Data from FPM BB TXFIFO bits [79:64]\n",
#endif
    32,
    { FPM_BB_DBG_TXFIFO_DATA3_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1791,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_DBG_TXFIFO_DATA3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_MISC, TYPE: Type_FPM_BB_BLOCK_FPM_BB_FPM_BB_MISC
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OLD_TASK_NUM *****/
const ru_field_rec FPM_BB_MISC_OLD_TASK_NUM_FIELD =
{
    "OLD_TASK_NUM",
#if RU_INCLUDE_DESC
    "",
    "old_task_num_format.\n1: task_num in legacy bits (according to bb_message excel)\n0: default. task_num in bits 59:56 of bb_fpm_data_in\n",
#endif
    { FPM_BB_MISC_OLD_TASK_NUM_FIELD_MASK },
    { FPM_BB_MISC_OLD_TASK_NUM_FIELD_WIDTH },
    { FPM_BB_MISC_OLD_TASK_NUM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ALC_FRE_ARB_RR *****/
const ru_field_rec FPM_BB_MISC_ALC_FRE_ARB_RR_FIELD =
{
    "ALC_FRE_ARB_RR",
#if RU_INCLUDE_DESC
    "",
    "alloc_free_arb_rr\n0: default(legacy) - no rr, free has priority over alloc.\n1: new option. rr between free and alloc\n",
#endif
    { FPM_BB_MISC_ALC_FRE_ARB_RR_FIELD_MASK },
    { FPM_BB_MISC_ALC_FRE_ARB_RR_FIELD_WIDTH },
    { FPM_BB_MISC_ALC_FRE_ARB_RR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ALC_FST_ACK *****/
const ru_field_rec FPM_BB_MISC_ALC_FST_ACK_FIELD =
{
    "ALC_FST_ACK",
#if RU_INCLUDE_DESC
    "",
    "alloc_free_rr\n0: default(legacy) - no fast ack. wait until all free commands were popped, and array was searched.\n1: new option. ack for alloc is returned immediately according to emptiness of alloc prefetch fifo only.\n",
#endif
    { FPM_BB_MISC_ALC_FST_ACK_FIELD_MASK },
    { FPM_BB_MISC_ALC_FST_ACK_FIELD_WIDTH },
    { FPM_BB_MISC_ALC_FST_ACK_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_0_SIZE *****/
const ru_field_rec FPM_BB_MISC_POOL_0_SIZE_FIELD =
{
    "POOL_0_SIZE",
#if RU_INCLUDE_DESC
    "",
    "Select how many token are related to pool0:\n\n0: 6 tkns,\n1: 7 tkns,\n2: 8 tkns(default),\n3: 20 tkns,\n\n",
#endif
    { FPM_BB_MISC_POOL_0_SIZE_FIELD_MASK },
    { FPM_BB_MISC_POOL_0_SIZE_FIELD_WIDTH },
    { FPM_BB_MISC_POOL_0_SIZE_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_1_SIZE *****/
const ru_field_rec FPM_BB_MISC_POOL_1_SIZE_FIELD =
{
    "POOL_1_SIZE",
#if RU_INCLUDE_DESC
    "",
    "Select how many token are related to pool1:\n0: 4 tkns(default),\n1: 5 tkns,\n2: 6 tkns,\n3: 8 tkns\n\nNote: No corresponding configuration for pools_2/3_size, since they always get default: 2 tkns for pool2, 1 tkn for pool3\n\nNote: No corresponding configuration for pools_2/3_size, since they always get default: 2 tkns for pool2, 1 tkn for pool3\n\n",
#endif
    { FPM_BB_MISC_POOL_1_SIZE_FIELD_MASK },
    { FPM_BB_MISC_POOL_1_SIZE_FIELD_WIDTH },
    { FPM_BB_MISC_POOL_1_SIZE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOLX_EN *****/
const ru_field_rec FPM_BB_MISC_POOLX_EN_FIELD =
{
    "POOLX_EN",
#if RU_INCLUDE_DESC
    "",
    "en bit per pool.\nIf the bit is 1, the corresponding pool is enabled, if the bit is not 1, the corresponding pool is not enabled.\n12: pool0 en,\n13: pool1 en,\n14: pool2 en,\n15: pool3 en,\n\n\n",
#endif
    { FPM_BB_MISC_POOLX_EN_FIELD_MASK },
    { FPM_BB_MISC_POOLX_EN_FIELD_WIDTH },
    { FPM_BB_MISC_POOLX_EN_FIELD_SHIFT },
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_MISC_FIELDS[] =
{
    &FPM_BB_MISC_OLD_TASK_NUM_FIELD,
    &FPM_BB_MISC_ALC_FRE_ARB_RR_FIELD,
    &FPM_BB_MISC_ALC_FST_ACK_FIELD,
    &FPM_BB_MISC_POOL_0_SIZE_FIELD,
    &FPM_BB_MISC_POOL_1_SIZE_FIELD,
    &FPM_BB_MISC_POOLX_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_MISC *****/
const ru_reg_rec FPM_BB_MISC_REG =
{
    "MISC",
#if RU_INCLUDE_DESC
    "FPM_BB_MISC Register",
    "misc register\n",
#endif
    32,
    { FPM_BB_MISC_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1792,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    FPM_BB_MISC_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL, TYPE: Type_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BYPASS_CLK_GATE *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD =
{
    "BYPASS_CLK_GATE",
#if RU_INCLUDE_DESC
    "",
    "If set to 1b1 will disable the clock gate logic such to always enable the clock\nTRIGGERS_HW\n\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMER_VAL *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_TIMER_VAL_FIELD =
{
    "TIMER_VAL",
#if RU_INCLUDE_DESC
    "",
    "For how long should the clock stay active once all conditions for clock disable are met.\nTRIGGERS_HW\n\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_TIMER_VAL_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_TIMER_VAL_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_TIMER_VAL_FIELD_SHIFT },
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: KEEP_ALIVE_EN *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD =
{
    "KEEP_ALIVE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables the keep alive logic which will periodically enable the clock to assure that no deadlock of clock being removed completely will occur\nTRIGGERS_HW\n\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: KEEP_ALIVE_INTRVL *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD =
{
    "KEEP_ALIVE_INTRVL",
#if RU_INCLUDE_DESC
    "",
    "If the KEEP alive option is enabled the field will determine for how many cycles should the clock be active\nTRIGGERS_HW\n\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: KEEP_ALIVE_CYC *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD =
{
    "KEEP_ALIVE_CYC",
#if RU_INCLUDE_DESC
    "",
    "If the KEEP alive option is enabled this field will determine for how many cycles should the clock be disabled (minus the KEEP_ALIVE_INTERVAL)\n\nSo KEEP_ALIVE_CYCLE must be larger than KEEP_ALIVE_INTERVAL.\nTRIGGERS_HW\n\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD_SHIFT },
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_FIELDS[] =
{
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_TIMER_VAL_FIELD,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL *****/
const ru_reg_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_REG =
{
    "FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL",
#if RU_INCLUDE_DESC
    "CLOCK_GATE_CONTROL Register",
    "Clock Gate control register including timer config and bypass control\n",
#endif
    32,
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1793,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE, TYPE: Type_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ROUTE *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_ROUTE_FIELD =
{
    "ROUTE",
#if RU_INCLUDE_DESC
    "",
    "route address\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_ROUTE_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_ROUTE_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_ROUTE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_FIELDS[] =
{
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_ROUTE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE *****/
const ru_reg_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_REG =
{
    "FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE",
#if RU_INCLUDE_DESC
    "BB_OVERRIDE_ROUTE Register",
    "override configuration for the route of one of the peripherals\n",
#endif
    32,
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1794,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL, TYPE: Type_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DEST *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_DEST_FIELD =
{
    "DEST",
#if RU_INCLUDE_DESC
    "",
    "destination source id\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_DEST_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_DEST_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_DEST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EN *****/
const ru_field_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "",
    "enable\n",
#endif
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_EN_FIELD_MASK },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_EN_FIELD_WIDTH },
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_FIELDS[] =
{
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_DEST_FIELD,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL *****/
const ru_reg_rec FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_REG =
{
    "FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL",
#if RU_INCLUDE_DESC
    "BB_OVERRIDE_CTRL Register",
    "override configuration for the route of one of the peripherals\n",
#endif
    32,
    { FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1795,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_FIELDS,
#endif
};

unsigned long FPM_BB_ADDRS[] =
{
    0xB1F20000,
};

static const ru_reg_rec *FPM_BB_REGS[] =
{
    &FPM_BB_FORCE_REG,
    &FPM_BB_FORCED_CTRL_REG,
    &FPM_BB_FORCED_ADDR_REG,
    &FPM_BB_FORCED_DATA_REG,
    &FPM_BB_DBG_CFG_REG,
    &FPM_BB_DBG_RXFIFO_STS_REG,
    &FPM_BB_DBG_TXFIFO_STS_REG,
    &FPM_BB_DBG_RXFIFO_DATA1_REG,
    &FPM_BB_DBG_RXFIFO_DATA2_REG,
    &FPM_BB_DBG_TXFIFO_DATA1_REG,
    &FPM_BB_DBG_TXFIFO_DATA2_REG,
    &FPM_BB_DBG_TXFIFO_DATA3_REG,
    &FPM_BB_MISC_REG,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_CLK_GATE_CNTRL_REG,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDROUTE_REG,
    &FPM_BB_FPM_BB_BLOCK_FPM_BB_BBOVRDCTRL_REG,
};

const ru_block_rec FPM_BB_BLOCK =
{
    "FPM_BB",
#if RU_INCLUDE_SIZE
    { 0x00000048 },
#endif
    { FPM_BB_ADDRS },
    { 1 },
    16,
    FPM_BB_REGS,
};
