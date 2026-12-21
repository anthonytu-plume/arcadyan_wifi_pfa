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


#include "XRDP_TCAM_AG.h"

/******************************************************************************
 * Register: NAME: TCAM_CFG_DINM, TYPE: Type_TCAM_TCAM_CFG_DINM
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_CFG_DINM_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    ".\n",
#endif
    { TCAM_CFG_DINM_RAM_LINE_FIELD_MASK },
    { TCAM_CFG_DINM_RAM_LINE_FIELD_WIDTH },
    { TCAM_CFG_DINM_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_CFG_DINM_FIELDS[] =
{
    &TCAM_CFG_DINM_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_CFG_DINM *****/
const ru_reg_rec TCAM_CFG_DINM_REG =
{
    "CFG_DINM",
#if RU_INCLUDE_DESC
    "DINM 0..63 Register",
    "This is a 128bit vector that is used to enable/disable specific bit locations through all of the TCAM entries.\n\n",
#endif
    32,
    { TCAM_CFG_DINM_REG_OFFSET },
    { TCAM_CFG_DINM_REG_RAM_CNT, 4 },
    { 0, 0 },
    2120,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_CFG_DINM_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_CFG_BLKSEL, TYPE: Type_TCAM_TCAM_CFG_BLKSEL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_CFG_BLKSEL_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    ".\n",
#endif
    { TCAM_CFG_BLKSEL_RAM_LINE_FIELD_MASK },
    { TCAM_CFG_BLKSEL_RAM_LINE_FIELD_WIDTH },
    { TCAM_CFG_BLKSEL_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_CFG_BLKSEL_FIELDS[] =
{
    &TCAM_CFG_BLKSEL_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_CFG_BLKSEL *****/
const ru_reg_rec TCAM_CFG_BLKSEL_REG =
{
    "CFG_BLKSEL",
#if RU_INCLUDE_DESC
    "BLKSEL 0..1 Register",
    "Control the blksel inputs of tcam 0 (bank enable).\n",
#endif
    32,
    { TCAM_CFG_BLKSEL_REG_OFFSET },
    { TCAM_CFG_BLKSEL_REG_RAM_CNT, 4 },
    { 0, 0 },
    2121,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_CFG_BLKSEL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_CFG_TM, TYPE: Type_TCAM_TCAM_CFG_TM
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_CFG_TM_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    ".\n",
#endif
    { TCAM_CFG_TM_RAM_LINE_FIELD_MASK },
    { TCAM_CFG_TM_RAM_LINE_FIELD_WIDTH },
    { TCAM_CFG_TM_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_CFG_TM_FIELDS[] =
{
    &TCAM_CFG_TM_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_CFG_TM *****/
const ru_reg_rec TCAM_CFG_TM_REG =
{
    "CFG_TM",
#if RU_INCLUDE_DESC
    "TM 0..7 Register",
    "TM_Control\n",
#endif
    32,
    { TCAM_CFG_TM_REG_OFFSET },
    { TCAM_CFG_TM_REG_RAM_CNT, 4 },
    { 0, 0 },
    2122,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_CFG_TM_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_COUNTERS_SEARCHES, TYPE: Type_TCAM_TCAM_COUNTERS_SEARCHES
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNT *****/
const ru_field_rec TCAM_COUNTERS_SEARCHES_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "",
    ".\n",
#endif
    { TCAM_COUNTERS_SEARCHES_CNT_FIELD_MASK },
    { TCAM_COUNTERS_SEARCHES_CNT_FIELD_WIDTH },
    { TCAM_COUNTERS_SEARCHES_CNT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_COUNTERS_SEARCHES_FIELDS[] =
{
    &TCAM_COUNTERS_SEARCHES_CNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_COUNTERS_SEARCHES *****/
const ru_reg_rec TCAM_COUNTERS_SEARCHES_REG =
{
    "COUNTERS_SEARCHES",
#if RU_INCLUDE_DESC
    "SEARCHES Register",
    "Number of searches\n",
#endif
    32,
    { TCAM_COUNTERS_SEARCHES_REG_OFFSET },
    { TCAM_COUNTERS_SEARCHES_REG_RAM_CNT, 8 },
    { 0, 0 },
    2123,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_COUNTERS_SEARCHES_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_COUNTERS_HITS, TYPE: Type_TCAM_TCAM_COUNTERS_HITS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNT *****/
const ru_field_rec TCAM_COUNTERS_HITS_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "",
    ".\n",
#endif
    { TCAM_COUNTERS_HITS_CNT_FIELD_MASK },
    { TCAM_COUNTERS_HITS_CNT_FIELD_WIDTH },
    { TCAM_COUNTERS_HITS_CNT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_COUNTERS_HITS_FIELDS[] =
{
    &TCAM_COUNTERS_HITS_CNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_COUNTERS_HITS *****/
const ru_reg_rec TCAM_COUNTERS_HITS_REG =
{
    "COUNTERS_HITS",
#if RU_INCLUDE_DESC
    "HITS Register",
    "Searches which resulted in at least one hit\n",
#endif
    32,
    { TCAM_COUNTERS_HITS_REG_OFFSET },
    { TCAM_COUNTERS_HITS_REG_RAM_CNT, 8 },
    { 0, 0 },
    2124,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_COUNTERS_HITS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_MEM_INDIRECT_OP, TYPE: Type_TCAM_MEM_INDIRECT_OP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CMD *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_OP_CMD_FIELD =
{
    "CMD",
#if RU_INCLUDE_DESC
    "",
    ".\nTRIGGERS_HW\n\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_OP_CMD_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_OP_CMD_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_OP_CMD_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_MEM_INDIRECT_OP_FIELDS[] =
{
    &TCAM_TCAM_MEM_INDIRECT_OP_CMD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_MEM_INDIRECT_OP *****/
const ru_reg_rec TCAM_TCAM_MEM_INDIRECT_OP_REG =
{
    "TCAM_MEM_INDIRECT_OP",
#if RU_INCLUDE_DESC
    "OPERATION Register",
    "0 - TCAM READ\n1 - TCAM Write\n2 - CNTX READ\n3 - CNTX Write\n4 - Search\n5 - vreset\n",
#endif
    32,
    { TCAM_TCAM_MEM_INDIRECT_OP_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2125,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_TCAM_MEM_INDIRECT_OP_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_MEM_INDIRECT_OP_DONE, TYPE: Type_TCAM_MEM_INDIRECT_OP_DONE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DONE *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_OP_DONE_DONE_FIELD =
{
    "DONE",
#if RU_INCLUDE_DESC
    "",
    ".\nCHANGED_BY_HW\n\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_OP_DONE_DONE_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_OP_DONE_DONE_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_OP_DONE_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_MEM_INDIRECT_OP_DONE_FIELDS[] =
{
    &TCAM_TCAM_MEM_INDIRECT_OP_DONE_DONE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_MEM_INDIRECT_OP_DONE *****/
const ru_reg_rec TCAM_TCAM_MEM_INDIRECT_OP_DONE_REG =
{
    "TCAM_MEM_INDIRECT_OP_DONE",
#if RU_INCLUDE_DESC
    "OPERATION_DONE Register",
    "Raised when the TCAM operation is completed (cleared by HW on write to the OPERATION regiser)\n",
#endif
    32,
    { TCAM_TCAM_MEM_INDIRECT_OP_DONE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2126,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_TCAM_MEM_INDIRECT_OP_DONE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_MEM_INDIRECT_ADDR, TYPE: Type_TCAM_MEM_INDIRECT_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENTRY_ADDR *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_ADDR_ENTRY_ADDR_FIELD =
{
    "ENTRY_ADDR",
#if RU_INCLUDE_DESC
    "",
    "Address of the entry\nTRIGGERS_HW\n\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_ADDR_ENTRY_ADDR_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_ADDR_ENTRY_ADDR_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_ADDR_ENTRY_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MEM_ID *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_ADDR_MEM_ID_FIELD =
{
    "MEM_ID",
#if RU_INCLUDE_DESC
    "",
    "MEM_ID\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_ADDR_MEM_ID_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_ADDR_MEM_ID_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_ADDR_MEM_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_MEM_INDIRECT_ADDR_FIELDS[] =
{
    &TCAM_TCAM_MEM_INDIRECT_ADDR_ENTRY_ADDR_FIELD,
    &TCAM_TCAM_MEM_INDIRECT_ADDR_MEM_ID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_MEM_INDIRECT_ADDR *****/
const ru_reg_rec TCAM_TCAM_MEM_INDIRECT_ADDR_REG =
{
    "TCAM_MEM_INDIRECT_ADDR",
#if RU_INCLUDE_DESC
    "ADDRESS Register",
    "MEM ID and line address (TCAM or CNTX)\n",
#endif
    32,
    { TCAM_TCAM_MEM_INDIRECT_ADDR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2127,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    TCAM_TCAM_MEM_INDIRECT_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_MEM_INDIRECT_VALID_IN, TYPE: Type_TCAM_MEM_INDIRECT_VALID_IN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALID *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_VALID_IN_VALID_FIELD =
{
    "VALID",
#if RU_INCLUDE_DESC
    "",
    ".\n\n\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_VALID_IN_VALID_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_VALID_IN_VALID_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_VALID_IN_VALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_MEM_INDIRECT_VALID_IN_FIELDS[] =
{
    &TCAM_TCAM_MEM_INDIRECT_VALID_IN_VALID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_MEM_INDIRECT_VALID_IN *****/
const ru_reg_rec TCAM_TCAM_MEM_INDIRECT_VALID_IN_REG =
{
    "TCAM_MEM_INDIRECT_VALID_IN",
#if RU_INCLUDE_DESC
    "VALID_IN Register",
    "Valid value to be written - this value is relevant during write operation on key0.\n",
#endif
    32,
    { TCAM_TCAM_MEM_INDIRECT_VALID_IN_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2128,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_TCAM_MEM_INDIRECT_VALID_IN_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_MEM_INDIRECT_VALID_OUT, TYPE: Type_TCAM_MEM_INDIRECT_VALID_OUT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALID *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_VALID_OUT_VALID_FIELD =
{
    "VALID",
#if RU_INCLUDE_DESC
    "",
    ".\nTRIGGERS_HW\n\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_VALID_OUT_VALID_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_VALID_OUT_VALID_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_VALID_OUT_VALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_MEM_INDIRECT_VALID_OUT_FIELDS[] =
{
    &TCAM_TCAM_MEM_INDIRECT_VALID_OUT_VALID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_MEM_INDIRECT_VALID_OUT *****/
const ru_reg_rec TCAM_TCAM_MEM_INDIRECT_VALID_OUT_REG =
{
    "TCAM_MEM_INDIRECT_VALID_OUT",
#if RU_INCLUDE_DESC
    "VALID_OUT Register",
    "Valid value read from the TCAM - this value is relevant during read operation on key0.\n",
#endif
    32,
    { TCAM_TCAM_MEM_INDIRECT_VALID_OUT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2129,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_TCAM_MEM_INDIRECT_VALID_OUT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_MEM_INDIRECT_DATA_OUT, TYPE: Type_TCAM_MEM_INDIRECT_DATA_OUT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_DATA_OUT_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    ".\nTRIGGERS_HW\n\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_DATA_OUT_VALUE_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_DATA_OUT_VALUE_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_DATA_OUT_VALUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_MEM_INDIRECT_DATA_OUT_FIELDS[] =
{
    &TCAM_TCAM_MEM_INDIRECT_DATA_OUT_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_MEM_INDIRECT_DATA_OUT *****/
const ru_reg_rec TCAM_TCAM_MEM_INDIRECT_DATA_OUT_REG =
{
    "TCAM_MEM_INDIRECT_DATA_OUT",
#if RU_INCLUDE_DESC
    "DATA_OUT 0..7 Register",
    "DATA_OUT\nTCAM Read- 128b\nCNTX Read- 64b\nSearch - 256b\nalways aligned to right\n",
#endif
    32,
    { TCAM_TCAM_MEM_INDIRECT_DATA_OUT_REG_OFFSET },
    { TCAM_TCAM_MEM_INDIRECT_DATA_OUT_REG_RAM_CNT, 4 },
    { 0, 0 },
    2130,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_TCAM_MEM_INDIRECT_DATA_OUT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_MEM_INDIRECT_DATA_IN, TYPE: Type_TCAM_MEM_INDIRECT_DATA_IN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec TCAM_TCAM_MEM_INDIRECT_DATA_IN_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    ".\nCHANGED_BY_HW\n\n",
#endif
    { TCAM_TCAM_MEM_INDIRECT_DATA_IN_VALUE_FIELD_MASK },
    { TCAM_TCAM_MEM_INDIRECT_DATA_IN_VALUE_FIELD_WIDTH },
    { TCAM_TCAM_MEM_INDIRECT_DATA_IN_VALUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_MEM_INDIRECT_DATA_IN_FIELDS[] =
{
    &TCAM_TCAM_MEM_INDIRECT_DATA_IN_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_MEM_INDIRECT_DATA_IN *****/
const ru_reg_rec TCAM_TCAM_MEM_INDIRECT_DATA_IN_REG =
{
    "TCAM_MEM_INDIRECT_DATA_IN",
#if RU_INCLUDE_DESC
    "DATA_IN 0..15 Register",
    "DATA_IN\nTCAM Write - 128bit\nCNTX Write - 64bit\nSearch (Key) - 512bit\nAligned to the left\n",
#endif
    32,
    { TCAM_TCAM_MEM_INDIRECT_DATA_IN_REG_OFFSET },
    { TCAM_TCAM_MEM_INDIRECT_DATA_IN_REG_RAM_CNT, 4 },
    { 0, 0 },
    2131,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_TCAM_MEM_INDIRECT_DATA_IN_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_TCAM_DEBUG_BUS_SELECT, TYPE: Type_TCAM_DEBUG_BUS_SELECT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SELECT_MODULE *****/
const ru_field_rec TCAM_TCAM_DEBUG_BUS_SELECT_SELECT_MODULE_FIELD =
{
    "SELECT_MODULE",
#if RU_INCLUDE_DESC
    "",
    "selection\n\n",
#endif
    { TCAM_TCAM_DEBUG_BUS_SELECT_SELECT_MODULE_FIELD_MASK },
    { TCAM_TCAM_DEBUG_BUS_SELECT_SELECT_MODULE_FIELD_WIDTH },
    { TCAM_TCAM_DEBUG_BUS_SELECT_SELECT_MODULE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_TCAM_DEBUG_BUS_SELECT_FIELDS[] =
{
    &TCAM_TCAM_DEBUG_BUS_SELECT_SELECT_MODULE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_TCAM_DEBUG_BUS_SELECT *****/
const ru_reg_rec TCAM_TCAM_DEBUG_BUS_SELECT_REG =
{
    "TCAM_DEBUG_BUS_SELECT",
#if RU_INCLUDE_DESC
    "SELECT Register",
    "Select\n",
#endif
    32,
    { TCAM_TCAM_DEBUG_BUS_SELECT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2132,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_TCAM_DEBUG_BUS_SELECT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_KEY_BUILDER_OFFSETS, TYPE: Type_TCAM_TCAM_PROFILES_KEY_BUILDER_OFFSETS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_KEY_BUILDER_OFFSETS_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_KEY_BUILDER_OFFSETS_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_KEY_BUILDER_OFFSETS_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_KEY_BUILDER_OFFSETS_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_KEY_BUILDER_OFFSETS_FIELDS[] =
{
    &TCAM_PROFILES_KEY_BUILDER_OFFSETS_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_KEY_BUILDER_OFFSETS *****/
const ru_reg_rec TCAM_PROFILES_KEY_BUILDER_OFFSETS_REG =
{
    "PROFILES_KEY_BUILDER_OFFSETS",
#if RU_INCLUDE_DESC
    "KEY_BUILDER_OFFSETS 0..39 Register",
    "Maps between the 64B master key and the 16B tcam Keys.\nThe four low bytes of a tcam key can each be assigned with any aligned byte from the master key according to its configured index.\nThe 6 higher 16bit words of a tcam key can each be assigned with any aligned 16         bit words from the master key according to its configured index.\nEach configured index is 8 bits.\nMax value for byte offset is 63.\nMax value for 16bit word offset is 31.\nTotal bits in this RAM is:NUM_OF_TCAMS*(4+6)*8. LSB bits on lowest address corresponds to TCAM 0&LSB Byte of its key.\n",
#endif
    32,
    { TCAM_PROFILES_KEY_BUILDER_OFFSETS_REG_OFFSET },
    { TCAM_PROFILES_KEY_BUILDER_OFFSETS_REG_RAM_CNT, 768 },
    { TCAM_PROFILES_KEY_BUILDER_OFFSETS_REG_RAM_CNT2, 4 },
    2133,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_KEY_BUILDER_OFFSETS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_INNER_SHIFT, TYPE: Type_TCAM_TCAM_PROFILES_INNER_SHIFT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_INNER_SHIFT_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_INNER_SHIFT_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_INNER_SHIFT_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_INNER_SHIFT_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_INNER_SHIFT_FIELDS[] =
{
    &TCAM_PROFILES_INNER_SHIFT_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_INNER_SHIFT *****/
const ru_reg_rec TCAM_PROFILES_INNER_SHIFT_REG =
{
    "PROFILES_INNER_SHIFT",
#if RU_INCLUDE_DESC
    "INNER_SHIFT 0..31 Register",
    "The context output can be shifted right based on the TCAM match vector and amount of nibbles to be shifted per match vector bit.\nEach configured shift is 4 bits.\nMax value for byte offset is 15.\nTotal bits in this RAM is:NUM_OF_CNTX*NUM_OF_TCAMS*4.\nLSB bits on lowest address corresponds to CNTX0,TCAM0.\n",
#endif
    32,
    { TCAM_PROFILES_INNER_SHIFT_REG_OFFSET },
    { TCAM_PROFILES_INNER_SHIFT_REG_RAM_CNT, 768 },
    { TCAM_PROFILES_INNER_SHIFT_REG_RAM_CNT2, 4 },
    2134,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_INNER_SHIFT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_CNTXIN_SP_ID_0, TYPE: Type_TCAM_TCAM_PROFILES_CNTXIN_SP_ID
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_CNTXIN_SP_ID_0_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_CNTXIN_SP_ID_0_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_CNTXIN_SP_ID_0_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_CNTXIN_SP_ID_0_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_CNTXIN_SP_ID_0_FIELDS[] =
{
    &TCAM_PROFILES_CNTXIN_SP_ID_0_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_CNTXIN_SP_ID_0 *****/
const ru_reg_rec TCAM_PROFILES_CNTXIN_SP_ID_0_REG =
{
    "PROFILES_CNTXIN_SP_ID_0",
#if RU_INCLUDE_DESC
    "CNTXIN_SP_ID 0..1 Register",
    "maps between SP and context RAMs.\n4 bits per Context RAM\n\nEach configured ID is 4 bits.\nMax value for ID is 7.\nTotal bits in this RAM is:NUM_OF_CNTX*4.\nLSB bits on lowest address corresponds to CNTX0\n",
#endif
    32,
    { TCAM_PROFILES_CNTXIN_SP_ID_0_REG_OFFSET },
    { TCAM_PROFILES_CNTXIN_SP_ID_0_REG_RAM_CNT, 768 },
    { 0, 0 },
    2135,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_CNTXIN_SP_ID_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_CNTXIN_SP_ID_1, TYPE: Type_TCAM_TCAM_PROFILES_CNTXIN_SP_ID
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_CNTXIN_SP_ID_1_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_CNTXIN_SP_ID_1_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_CNTXIN_SP_ID_1_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_CNTXIN_SP_ID_1_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_CNTXIN_SP_ID_1_FIELDS[] =
{
    &TCAM_PROFILES_CNTXIN_SP_ID_1_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_CNTXIN_SP_ID_1 *****/
const ru_reg_rec TCAM_PROFILES_CNTXIN_SP_ID_1_REG =
{
    "PROFILES_CNTXIN_SP_ID_1",
#if RU_INCLUDE_DESC
    "CNTXIN_SP_ID 0..1 Register",
    "maps between SP and context RAMs.\n4 bits per Context RAM\n\nEach configured ID is 4 bits.\nMax value for ID is 7.\nTotal bits in this RAM is:NUM_OF_CNTX*4.\nLSB bits on lowest address corresponds to CNTX0\n",
#endif
    32,
    { TCAM_PROFILES_CNTXIN_SP_ID_1_REG_OFFSET },
    { TCAM_PROFILES_CNTXIN_SP_ID_1_REG_RAM_CNT, 768 },
    { 0, 0 },
    2136,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_CNTXIN_SP_ID_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_CNTXIN_MASK, TYPE: Type_TCAM_TCAM_PROFILES_CNTXIN_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_CNTXIN_MASK_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_CNTXIN_MASK_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_CNTXIN_MASK_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_CNTXIN_MASK_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_CNTXIN_MASK_FIELDS[] =
{
    &TCAM_PROFILES_CNTXIN_MASK_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_CNTXIN_MASK *****/
const ru_reg_rec TCAM_PROFILES_CNTXIN_MASK_REG =
{
    "PROFILES_CNTXIN_MASK",
#if RU_INCLUDE_DESC
    "CNTXIN_MASK 0..7 Register",
    "Activating mask per Context\n16bits per context.\nTotal bits in this RAM is:NUM_OF_CNTX*NUM_OF_TCAM.\nLSB bits on lowest address corresponds to CNTX0.\n",
#endif
    32,
    { TCAM_PROFILES_CNTXIN_MASK_REG_OFFSET },
    { TCAM_PROFILES_CNTXIN_MASK_REG_RAM_CNT, 768 },
    { TCAM_PROFILES_CNTXIN_MASK_REG_RAM_CNT2, 4 },
    2137,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_CNTXIN_MASK_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_SP_MASK_0, TYPE: Type_TCAM_TCAM_PROFILES_SP_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_SP_MASK_0_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_SP_MASK_0_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_SP_MASK_0_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_SP_MASK_0_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_SP_MASK_0_FIELDS[] =
{
    &TCAM_PROFILES_SP_MASK_0_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_SP_MASK_0 *****/
const ru_reg_rec TCAM_PROFILES_SP_MASK_0_REG =
{
    "PROFILES_SP_MASK_0",
#if RU_INCLUDE_DESC
    "SP_MASK 0..3 Register",
    "Mask per SP to config which TCAM results participate in the priority selection.\nTotal bits in this RAM is:NUM_OF_SEARCHES(8)*NUM_OF_TCAMS.\nLSB bits on lowest address corresponds to SP0.\n",
#endif
    32,
    { TCAM_PROFILES_SP_MASK_0_REG_OFFSET },
    { TCAM_PROFILES_SP_MASK_0_REG_RAM_CNT, 768 },
    { 0, 0 },
    2138,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_SP_MASK_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_SP_MASK_1, TYPE: Type_TCAM_TCAM_PROFILES_SP_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_SP_MASK_1_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_SP_MASK_1_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_SP_MASK_1_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_SP_MASK_1_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_SP_MASK_1_FIELDS[] =
{
    &TCAM_PROFILES_SP_MASK_1_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_SP_MASK_1 *****/
const ru_reg_rec TCAM_PROFILES_SP_MASK_1_REG =
{
    "PROFILES_SP_MASK_1",
#if RU_INCLUDE_DESC
    "SP_MASK 0..3 Register",
    "Mask per SP to config which TCAM results participate in the priority selection.\nTotal bits in this RAM is:NUM_OF_SEARCHES(8)*NUM_OF_TCAMS.\nLSB bits on lowest address corresponds to SP0.\n",
#endif
    32,
    { TCAM_PROFILES_SP_MASK_1_REG_OFFSET },
    { TCAM_PROFILES_SP_MASK_1_REG_RAM_CNT, 768 },
    { 0, 0 },
    2139,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_SP_MASK_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_SP_MASK_2, TYPE: Type_TCAM_TCAM_PROFILES_SP_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_SP_MASK_2_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_SP_MASK_2_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_SP_MASK_2_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_SP_MASK_2_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_SP_MASK_2_FIELDS[] =
{
    &TCAM_PROFILES_SP_MASK_2_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_SP_MASK_2 *****/
const ru_reg_rec TCAM_PROFILES_SP_MASK_2_REG =
{
    "PROFILES_SP_MASK_2",
#if RU_INCLUDE_DESC
    "SP_MASK 0..3 Register",
    "Mask per SP to config which TCAM results participate in the priority selection.\nTotal bits in this RAM is:NUM_OF_SEARCHES(8)*NUM_OF_TCAMS.\nLSB bits on lowest address corresponds to SP0.\n",
#endif
    32,
    { TCAM_PROFILES_SP_MASK_2_REG_OFFSET },
    { TCAM_PROFILES_SP_MASK_2_REG_RAM_CNT, 768 },
    { 0, 0 },
    2140,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_SP_MASK_2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_SP_MASK_3, TYPE: Type_TCAM_TCAM_PROFILES_SP_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_SP_MASK_3_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_SP_MASK_3_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_SP_MASK_3_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_SP_MASK_3_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_SP_MASK_3_FIELDS[] =
{
    &TCAM_PROFILES_SP_MASK_3_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_SP_MASK_3 *****/
const ru_reg_rec TCAM_PROFILES_SP_MASK_3_REG =
{
    "PROFILES_SP_MASK_3",
#if RU_INCLUDE_DESC
    "SP_MASK 0..3 Register",
    "Mask per SP to config which TCAM results participate in the priority selection.\nTotal bits in this RAM is:NUM_OF_SEARCHES(8)*NUM_OF_TCAMS.\nLSB bits on lowest address corresponds to SP0.\n",
#endif
    32,
    { TCAM_PROFILES_SP_MASK_3_REG_OFFSET },
    { TCAM_PROFILES_SP_MASK_3_REG_RAM_CNT, 768 },
    { 0, 0 },
    2141,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_SP_MASK_3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_RSLT_MUX_0, TYPE: Type_TCAM_TCAM_PROFILES_RSLT_MUX
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_RSLT_MUX_0_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_RSLT_MUX_0_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_RSLT_MUX_0_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_RSLT_MUX_0_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_RSLT_MUX_0_FIELDS[] =
{
    &TCAM_PROFILES_RSLT_MUX_0_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_RSLT_MUX_0 *****/
const ru_reg_rec TCAM_PROFILES_RSLT_MUX_0_REG =
{
    "PROFILES_RSLT_MUX_0",
#if RU_INCLUDE_DESC
    "RSLT_MUX 0..3 Register",
    "There are 8 result Muxes. Each configured with a mask vector specifying which context memories are valid for arbitration.\n16bits per result mux.\nTotal bits in this RAM is:NUM_OF_RSLT_MUX(8)*NUM_OF_CNTX.\nLSB bits of lowest address corresponds to NUM_OF_RSLT_MUX0\n",
#endif
    32,
    { TCAM_PROFILES_RSLT_MUX_0_REG_OFFSET },
    { TCAM_PROFILES_RSLT_MUX_0_REG_RAM_CNT, 768 },
    { 0, 0 },
    2142,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_RSLT_MUX_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_RSLT_MUX_1, TYPE: Type_TCAM_TCAM_PROFILES_RSLT_MUX
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_RSLT_MUX_1_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_RSLT_MUX_1_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_RSLT_MUX_1_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_RSLT_MUX_1_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_RSLT_MUX_1_FIELDS[] =
{
    &TCAM_PROFILES_RSLT_MUX_1_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_RSLT_MUX_1 *****/
const ru_reg_rec TCAM_PROFILES_RSLT_MUX_1_REG =
{
    "PROFILES_RSLT_MUX_1",
#if RU_INCLUDE_DESC
    "RSLT_MUX 0..3 Register",
    "There are 8 result Muxes. Each configured with a mask vector specifying which context memories are valid for arbitration.\n16bits per result mux.\nTotal bits in this RAM is:NUM_OF_RSLT_MUX(8)*NUM_OF_CNTX.\nLSB bits of lowest address corresponds to NUM_OF_RSLT_MUX0\n",
#endif
    32,
    { TCAM_PROFILES_RSLT_MUX_1_REG_OFFSET },
    { TCAM_PROFILES_RSLT_MUX_1_REG_RAM_CNT, 768 },
    { 0, 0 },
    2143,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_RSLT_MUX_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_RSLT_MUX_2, TYPE: Type_TCAM_TCAM_PROFILES_RSLT_MUX
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_RSLT_MUX_2_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_RSLT_MUX_2_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_RSLT_MUX_2_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_RSLT_MUX_2_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_RSLT_MUX_2_FIELDS[] =
{
    &TCAM_PROFILES_RSLT_MUX_2_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_RSLT_MUX_2 *****/
const ru_reg_rec TCAM_PROFILES_RSLT_MUX_2_REG =
{
    "PROFILES_RSLT_MUX_2",
#if RU_INCLUDE_DESC
    "RSLT_MUX 0..3 Register",
    "There are 8 result Muxes. Each configured with a mask vector specifying which context memories are valid for arbitration.\n16bits per result mux.\nTotal bits in this RAM is:NUM_OF_RSLT_MUX(8)*NUM_OF_CNTX.\nLSB bits of lowest address corresponds to NUM_OF_RSLT_MUX0\n",
#endif
    32,
    { TCAM_PROFILES_RSLT_MUX_2_REG_OFFSET },
    { TCAM_PROFILES_RSLT_MUX_2_REG_RAM_CNT, 768 },
    { 0, 0 },
    2144,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_RSLT_MUX_2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_RSLT_MUX_3, TYPE: Type_TCAM_TCAM_PROFILES_RSLT_MUX
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_RSLT_MUX_3_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_RSLT_MUX_3_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_RSLT_MUX_3_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_RSLT_MUX_3_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_RSLT_MUX_3_FIELDS[] =
{
    &TCAM_PROFILES_RSLT_MUX_3_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_RSLT_MUX_3 *****/
const ru_reg_rec TCAM_PROFILES_RSLT_MUX_3_REG =
{
    "PROFILES_RSLT_MUX_3",
#if RU_INCLUDE_DESC
    "RSLT_MUX 0..3 Register",
    "There are 8 result Muxes. Each configured with a mask vector specifying which context memories are valid for arbitration.\n16bits per result mux.\nTotal bits in this RAM is:NUM_OF_RSLT_MUX(8)*NUM_OF_CNTX.\nLSB bits of lowest address corresponds to NUM_OF_RSLT_MUX0\n",
#endif
    32,
    { TCAM_PROFILES_RSLT_MUX_3_REG_OFFSET },
    { TCAM_PROFILES_RSLT_MUX_3_REG_RAM_CNT, 768 },
    { 0, 0 },
    2145,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_RSLT_MUX_3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_RSLT_BUILDER, TYPE: Type_TCAM_TCAM_PROFILES_RSLT_BUILDER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RAM_LINE *****/
const ru_field_rec TCAM_PROFILES_RSLT_BUILDER_RAM_LINE_FIELD =
{
    "RAM_LINE",
#if RU_INCLUDE_DESC
    "",
    "RAM_LINE\n",
#endif
    { TCAM_PROFILES_RSLT_BUILDER_RAM_LINE_FIELD_MASK },
    { TCAM_PROFILES_RSLT_BUILDER_RAM_LINE_FIELD_WIDTH },
    { TCAM_PROFILES_RSLT_BUILDER_RAM_LINE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_RSLT_BUILDER_FIELDS[] =
{
    &TCAM_PROFILES_RSLT_BUILDER_RAM_LINE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_RSLT_BUILDER *****/
const ru_reg_rec TCAM_PROFILES_RSLT_BUILDER_REG =
{
    "PROFILES_RSLT_BUILDER",
#if RU_INCLUDE_DESC
    "RSLT_BUILDER 0..7 Register",
    "Mapping between the 64B RSLT_MUX outputs and the final 31B result (Byte 31 of the result carries the match vector).\nEach result Byte (except for the MSB result byte which is reserved for the match vector) can be assigned with any Byte from the RSLT_MUX outputs according to its configured index.\nIndex field width is 8bit\nMax value for index is 63.\nTotal bits in this RAM is:RSLT_BYTES*8.\nLSB bits on lowest address corresponds to CNTX0.\n",
#endif
    32,
    { TCAM_PROFILES_RSLT_BUILDER_REG_OFFSET },
    { TCAM_PROFILES_RSLT_BUILDER_REG_RAM_CNT, 768 },
    { TCAM_PROFILES_RSLT_BUILDER_REG_RAM_CNT2, 4 },
    2146,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_RSLT_BUILDER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: TCAM_PROFILES_TCAM_CONCAT, TYPE: Type_TCAM_TCAM_PROFILES_TCAM_CONCAT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EN *****/
const ru_field_rec TCAM_PROFILES_TCAM_CONCAT_EN_FIELD =
{
    "EN",
#if RU_INCLUDE_DESC
    "",
    "EN\n",
#endif
    { TCAM_PROFILES_TCAM_CONCAT_EN_FIELD_MASK },
    { TCAM_PROFILES_TCAM_CONCAT_EN_FIELD_WIDTH },
    { TCAM_PROFILES_TCAM_CONCAT_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *TCAM_PROFILES_TCAM_CONCAT_FIELDS[] =
{
    &TCAM_PROFILES_TCAM_CONCAT_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: TCAM_PROFILES_TCAM_CONCAT *****/
const ru_reg_rec TCAM_PROFILES_TCAM_CONCAT_REG =
{
    "PROFILES_TCAM_CONCAT",
#if RU_INCLUDE_DESC
    "TCAM_CONCAT Register",
    "TCAM concatenation CFG\nEach bit indicate enables match-in from a consecutive (higher id) TCAM.\nBits 15,11,7,3 should be set low (forced by HW)\n",
#endif
    32,
    { TCAM_PROFILES_TCAM_CONCAT_REG_OFFSET },
    { TCAM_PROFILES_TCAM_CONCAT_REG_RAM_CNT, 768 },
    { 0, 0 },
    2147,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    TCAM_PROFILES_TCAM_CONCAT_FIELDS,
#endif
};

unsigned long TCAM_ADDRS[] =
{
    0xD6E00000,
};

static const ru_reg_rec *TCAM_REGS[] =
{
    &TCAM_CFG_DINM_REG,
    &TCAM_CFG_BLKSEL_REG,
    &TCAM_CFG_TM_REG,
    &TCAM_COUNTERS_SEARCHES_REG,
    &TCAM_COUNTERS_HITS_REG,
    &TCAM_TCAM_MEM_INDIRECT_OP_REG,
    &TCAM_TCAM_MEM_INDIRECT_OP_DONE_REG,
    &TCAM_TCAM_MEM_INDIRECT_ADDR_REG,
    &TCAM_TCAM_MEM_INDIRECT_VALID_IN_REG,
    &TCAM_TCAM_MEM_INDIRECT_VALID_OUT_REG,
    &TCAM_TCAM_MEM_INDIRECT_DATA_OUT_REG,
    &TCAM_TCAM_MEM_INDIRECT_DATA_IN_REG,
    &TCAM_TCAM_DEBUG_BUS_SELECT_REG,
    &TCAM_PROFILES_KEY_BUILDER_OFFSETS_REG,
    &TCAM_PROFILES_INNER_SHIFT_REG,
    &TCAM_PROFILES_CNTXIN_SP_ID_0_REG,
    &TCAM_PROFILES_CNTXIN_SP_ID_1_REG,
    &TCAM_PROFILES_CNTXIN_MASK_REG,
    &TCAM_PROFILES_SP_MASK_0_REG,
    &TCAM_PROFILES_SP_MASK_1_REG,
    &TCAM_PROFILES_SP_MASK_2_REG,
    &TCAM_PROFILES_SP_MASK_3_REG,
    &TCAM_PROFILES_RSLT_MUX_0_REG,
    &TCAM_PROFILES_RSLT_MUX_1_REG,
    &TCAM_PROFILES_RSLT_MUX_2_REG,
    &TCAM_PROFILES_RSLT_MUX_3_REG,
    &TCAM_PROFILES_RSLT_BUILDER_REG,
    &TCAM_PROFILES_TCAM_CONCAT_REG,
};

const ru_block_rec TCAM_BLOCK =
{
    "TCAM",
#if RU_INCLUDE_SIZE
    { 0x00019EFC },
#endif
    { TCAM_ADDRS },
    { 1 },
    28,
    TCAM_REGS,
};
