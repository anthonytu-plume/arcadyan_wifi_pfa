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


#include "XRDP_BBH_RX_COMMON_AG.h"

/******************************************************************************
 * Register: NAME: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG, TYPE: Type_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: LOCATION *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_LOCATION_FIELD =
{
    "LOCATION",
#if RU_INCLUDE_DESC
    "",
    "The pattern is compared against the 32 first bytes of each packet. This field defines the start offset for matching (1-byte resolution) within these 32 bytes.\nLocation max value is: 32 - (pattern size in bytes)\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_LOCATION_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_LOCATION_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_LOCATION_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: NO_DROP_EN *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_NO_DROP_EN_FIELD =
{
    "NO_DROP_EN",
#if RU_INCLUDE_DESC
    "",
    "1 means this pattern match is used for not dropping high priority (if drop is enabled).\n0 means this pattern is not used for not dropping high priority (if drop is enabled).\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_NO_DROP_EN_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_NO_DROP_EN_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_NO_DROP_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: VIQCLASSEN *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQCLASSEN_FIELD =
{
    "VIQCLASSEN",
#if RU_INCLUDE_DESC
    "",
    "1 means this pattern match is used for VIQ classification.\n0 means this pattern is not used for VIQ classification.\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQCLASSEN_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQCLASSEN_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQCLASSEN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: VIQ *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQ_FIELD =
{
    "VIQ",
#if RU_INCLUDE_DESC
    "",
    "VIQ (out of 32) \" relevant only if NO_DROP = 0\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQ_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQ_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQ_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_FIELDS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_LOCATION_FIELD,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_NO_DROP_EN_FIELD,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQCLASSEN_FIELD,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_VIQ_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG *****/
const ru_reg_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_REG =
{
    "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG",
#if RU_INCLUDE_DESC
    "PATTERN_MATCH_CFG 0..47 Register",
    "This set of 8 registers refers to 48 pattern match:\n0-31 refers to 32 patterns of 4 bytes\n32-47 refers to 16 patterns of 8 bytes\n\n32 global patterns of 4 bytes:\nPattern                                 4 bytes\nMask                                    4 bytes\nLocation within the first 32B            5 bits (1-bytes resolution)\nPriority no Drop enable              1 bit - used for not dropping high priority\nVIQ classification enable           1 bit - used VIQ classification\nVIQ                                     9 bits (one hot - out of 9 VIQs)\n\n16 global patterns of 8 bytes:\nPattern                                 8 bytes\nMask                                    8 bytes\nLocation within the first 32B            5 bits (1-bytes resolution)\nPriority no Drop enable              1 bit - used for not dropping high priority\nVIQ classification enable           1 bit - used VIQ classification\nVIQ                                     9 bits (one hot - out of 9 VIQs)\n\n",
#endif
    32,
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_REG_OFFSET },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_REG_RAM_CNT, 4 },
    { 0, 0 },
    293,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B, TYPE: Type_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERNDATA *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_PATTERNDATA_FIELD =
{
    "PATTERNDATA",
#if RU_INCLUDE_DESC
    "",
    "Pattern Data (reg index 0 refers to 32 LSBits)\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_PATTERNDATA_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_PATTERNDATA_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_PATTERNDATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_FIELDS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_PATTERNDATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B *****/
const ru_reg_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_REG =
{
    "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B",
#if RU_INCLUDE_DESC
    "PATTERN_MATCH_DATA_4B 0..31 Register",
    "The BBH may direct or drop a packet into the Dispatchers exclusive VIQ (Virtual Ingress Queue) according to a match in the pattern match.\n",
#endif
    32,
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_REG_OFFSET },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_REG_RAM_CNT, 4 },
    { 0, 0 },
    294,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B, TYPE: Type_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERNMASK *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_PATTERNMASK_FIELD =
{
    "PATTERNMASK",
#if RU_INCLUDE_DESC
    "",
    "Pattern mask. Reg index 0 refers to 32 LSBits\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_PATTERNMASK_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_PATTERNMASK_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_PATTERNMASK_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_FIELDS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_PATTERNMASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B *****/
const ru_reg_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_REG =
{
    "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B",
#if RU_INCLUDE_DESC
    "PATTERN_MATCH_MASK_4B 0..31 Register",
    "The BBH may drop or direct a packet into the Dispatchers exclusive VIQ (Virtual Ingress Queue) according to a match in the pattern match.\n",
#endif
    32,
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_REG_OFFSET },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_REG_RAM_CNT, 4 },
    { 0, 0 },
    295,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B, TYPE: Type_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERNDATA *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_PATTERNDATA_FIELD =
{
    "PATTERNDATA",
#if RU_INCLUDE_DESC
    "",
    "Pattern Data (reg index 0 refers to 32 LSBits)\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_PATTERNDATA_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_PATTERNDATA_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_PATTERNDATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_FIELDS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_PATTERNDATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B *****/
const ru_reg_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_REG =
{
    "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B",
#if RU_INCLUDE_DESC
    "PATTERN_MATCH_DATA_8B 0..31 Register",
    "The BBH may direct or drop a packet into the Dispatchers exclusive VIQ (Virtual Ingress Queue) according to a match in the pattern match.\nAn array of 32 registers is used for 16 patterns:\nPattern 0: {reg1, reg0}\nPattern 1: {reg3, reg2}\n...\nPattern 15: {reg31, reg30}\n\n",
#endif
    32,
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_REG_OFFSET },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_REG_RAM_CNT, 4 },
    { 0, 0 },
    296,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B, TYPE: Type_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERNMASK *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_PATTERNMASK_FIELD =
{
    "PATTERNMASK",
#if RU_INCLUDE_DESC
    "",
    "Pattern mask. Reg index 0 refers to 32 LSBits\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_PATTERNMASK_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_PATTERNMASK_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_PATTERNMASK_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_FIELDS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_PATTERNMASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B *****/
const ru_reg_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_REG =
{
    "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B",
#if RU_INCLUDE_DESC
    "PATTERN_MATCH_MASK_8B 0..31 Register",
    "The BBH may drop or direct a packet into the Dispatchers exclusive VIQ (Virtual Ingress Queue) according to a match in the pattern match.\nAn array of 32 registers is used for 16 patterns:\nPattern 0: {reg1, reg0}\nPattern 1: {reg3, reg2}\n...\nPattern 15: {reg31, reg30}\n\n",
#endif
    32,
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_REG_OFFSET },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_REG_RAM_CNT, 4 },
    { 0, 0 },
    297,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B, TYPE: Type_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERNEN4B *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_PATTERNEN4B_FIELD =
{
    "PATTERNEN4B",
#if RU_INCLUDE_DESC
    "",
    "Each of the global 4B patterns can be enables per port according to this vector (bit per pattern match).\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_PATTERNEN4B_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_PATTERNEN4B_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_PATTERNEN4B_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_FIELDS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_PATTERNEN4B_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B *****/
const ru_reg_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_REG =
{
    "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B",
#if RU_INCLUDE_DESC
    "PER_PORT_PATTERN_MATCH_EN_4B 0..39 Register",
    "Each of the 5 BBHs is connected to 8 ports. This register configures the pattern match enable vector per port.\nEach of the 32 global patterns of 4Bytes can be enables per port according to this vector.\n40 (5 x 8 ports) x 32 bit per 4B pattern match.\n",
#endif
    32,
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_REG_OFFSET },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_REG_RAM_CNT, 4 },
    { 0, 0 },
    298,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B, TYPE: Type_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERNEN8B *****/
const ru_field_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_PATTERNEN8B_FIELD =
{
    "PATTERNEN8B",
#if RU_INCLUDE_DESC
    "",
    "Each of the global 8B patterns can be enables per port according to this vector (bit per pattern match).\n",
#endif
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_PATTERNEN8B_FIELD_MASK },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_PATTERNEN8B_FIELD_WIDTH },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_PATTERNEN8B_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_FIELDS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_PATTERNEN8B_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B *****/
const ru_reg_rec BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_REG =
{
    "BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B",
#if RU_INCLUDE_DESC
    "PER_PORT_PATTERN_MATCH_EN_8B 0..39 Register",
    "Each of the 5 BBHs is connected to 8 ports. This register configures the pattern match enable vector per port.\nEach of the 16 global patterns of 8Bytes can be enables per port according to this vector.\n40 (5 x 8 ports) x 16 bit per 8B pattern match.\n",
#endif
    32,
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_REG_OFFSET },
    { BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_REG_RAM_CNT, 4 },
    { 0, 0 },
    299,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_FIELDS,
#endif
};

unsigned long BBH_RX_COMMON_ADDRS[] =
{
    0xDBB50000,
};

static const ru_reg_rec *BBH_RX_COMMON_REGS[] =
{
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNCFG_REG,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA4B_REG,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK4B_REG,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNDATA8B_REG,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNMASK8B_REG,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN4B_REG,
    &BBH_RX_COMMON_BBH_RX_COMMON_BBHRX_FILTERS_PATTERNEN8B_REG,
};

const ru_block_rec BBH_RX_COMMON_BLOCK =
{
    "BBH_RX_COMMON",
#if RU_INCLUDE_SIZE
    { 0x000004A0 },
#endif
    { BBH_RX_COMMON_ADDRS },
    { 1 },
    7,
    BBH_RX_COMMON_REGS,
};
