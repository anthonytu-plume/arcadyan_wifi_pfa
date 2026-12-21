/*
   Copyright (c) 2015 Broadcom
   All Rights Reserved

    <:label-BRCM:2015:DUAL/GPL:standard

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

#include "ru.h"

/******************************************************************************
 * Register: CNPL_MEMORY_DATA
 ******************************************************************************/
const ru_reg_rec CNPL_MEMORY_DATA_REG = 
{
    "MEMORY_DATA",
#if RU_INCLUDE_DESC
    "MEM_ENTRY %i Register",
    "mem_entry",
#endif
    CNPL_MEMORY_DATA_REG_OFFSET,
    CNPL_MEMORY_DATA_REG_RAM_CNT,
    4,
    1201,
};

/******************************************************************************
 * Register: CNPL_COUNTERS_CONFIGURATIONS_CN_LOC_PROF
 ******************************************************************************/
const ru_reg_rec CNPL_COUNTERS_CONFIGURATIONS_CN_LOC_PROF_REG = 
{
    "COUNTERS_CONFIGURATIONS_CN_LOC_PROF",
#if RU_INCLUDE_DESC
    "CNT_LOC_PROFILE %i Register",
    "location profiles",
#endif
    CNPL_COUNTERS_CONFIGURATIONS_CN_LOC_PROF_REG_OFFSET,
    CNPL_COUNTERS_CONFIGURATIONS_CN_LOC_PROF_REG_RAM_CNT,
    4,
    1202,
};

/******************************************************************************
 * Register: CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF0
 ******************************************************************************/
const ru_reg_rec CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF0_REG = 
{
    "POLICERS_CONFIGURATIONS_PL_LOC_PROF0",
#if RU_INCLUDE_DESC
    "PL_LOC_PROFILE0 %i Register",
    "1st reg for location profiles",
#endif
    CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF0_REG_OFFSET,
    CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF0_REG_RAM_CNT,
    4,
    1203,
};

/******************************************************************************
 * Register: CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF1
 ******************************************************************************/
const ru_reg_rec CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF1_REG = 
{
    "POLICERS_CONFIGURATIONS_PL_LOC_PROF1",
#if RU_INCLUDE_DESC
    "PL_LOC_PROFILE1 %i Register",
    "2nd reg for location profiles",
#endif
    CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF1_REG_OFFSET,
    CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF1_REG_RAM_CNT,
    4,
    1204,
};

/******************************************************************************
 * Register: CNPL_POLICERS_CONFIGURATIONS_PL_CALC_TYPE
 ******************************************************************************/
const ru_reg_rec CNPL_POLICERS_CONFIGURATIONS_PL_CALC_TYPE_REG = 
{
    "POLICERS_CONFIGURATIONS_PL_CALC_TYPE",
#if RU_INCLUDE_DESC
    "PL_CALC_TYPE %i Register",
    "calculation type register."
    "0:green, yellow, red"
    "1:red, yellow, green"
    ""
    "3 registers support up to 96 policers. Currently we have only 80 policers.",
#endif
    CNPL_POLICERS_CONFIGURATIONS_PL_CALC_TYPE_REG_OFFSET,
    CNPL_POLICERS_CONFIGURATIONS_PL_CALC_TYPE_REG_RAM_CNT,
    4,
    1205,
};

/******************************************************************************
 * Register: CNPL_POLICERS_CONFIGURATIONS_PER_UP
 ******************************************************************************/
const ru_reg_rec CNPL_POLICERS_CONFIGURATIONS_PER_UP_REG = 
{
    "POLICERS_CONFIGURATIONS_PER_UP",
#if RU_INCLUDE_DESC
    "PL_PERIODIC_UPDATE Register",
    "periodic update parameters",
#endif
    CNPL_POLICERS_CONFIGURATIONS_PER_UP_REG_OFFSET,
    0,
    0,
    1206,
};

/******************************************************************************
 * Register: CNPL_POLICERS_CONFIGURATIONS_PL_SIZE_PROF
 ******************************************************************************/
const ru_reg_rec CNPL_POLICERS_CONFIGURATIONS_PL_SIZE_PROF_REG = 
{
    "POLICERS_CONFIGURATIONS_PL_SIZE_PROF",
#if RU_INCLUDE_DESC
    "PL_SIZE_PROFILE %i Register",
    "8 profiles, 16b each, for calculation of bucket size",
#endif
    CNPL_POLICERS_CONFIGURATIONS_PL_SIZE_PROF_REG_OFFSET,
    CNPL_POLICERS_CONFIGURATIONS_PL_SIZE_PROF_REG_RAM_CNT,
    4,
    1207,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_ORDR
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_ORDR_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_ORDR",
#if RU_INCLUDE_DESC
    "CNTRS_ORDER %i Register",
    "order of counters for buffer management engine",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_ORDR_REG_OFFSET,
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_ORDR_REG_RAM_CNT,
    4,
    1208,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_RSRV_THR
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_RSRV_THR_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_RSRV_THR",
#if RU_INCLUDE_DESC
    "RSRV_THR %i Register",
    "reserved threshold",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_RSRV_THR_REG_OFFSET,
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_RSRV_THR_REG_RAM_CNT,
    4,
    1209,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_HIPRI_THR
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_HIPRI_THR_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_HIPRI_THR",
#if RU_INCLUDE_DESC
    "HIPRI_THR %i Register",
    "high priority threshold",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_HIPRI_THR_REG_OFFSET,
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_HIPRI_THR_REG_RAM_CNT,
    4,
    1210,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_MAX_THR
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_MAX_THR_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_MAX_THR",
#if RU_INCLUDE_DESC
    "MNG_MAX_THR %i Register",
    "max threshold",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_MAX_THR_REG_OFFSET,
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_MAX_THR_REG_RAM_CNT,
    4,
    1211,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_CFG
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_CFG_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_CFG",
#if RU_INCLUDE_DESC
    "HI_WATERMARK_CFG Register",
    "3 counter numbers to get the high watermark of.",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_CFG_REG_OFFSET,
    0,
    0,
    1212,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_VAL
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_VAL_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_VAL",
#if RU_INCLUDE_DESC
    "HI_WATERMARK_VAL %i Register",
    "hi-watermark counters  values",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_VAL_REG_OFFSET,
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_VAL_REG_RAM_CNT,
    4,
    1213,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_INIT
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_INIT_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_CNTR_INIT",
#if RU_INCLUDE_DESC
    "CNTR_INIT Register",
    "initialize counter with a value",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_INIT_REG_OFFSET,
    0,
    0,
    1214,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST",
#if RU_INCLUDE_DESC
    "CNTR_NEG_STAT Register",
    "16b vector."
    "If bit=1, the counter got a wrong decrement command that was supposed to turn it negative",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_REG_OFFSET,
    0,
    0,
    1215,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_CLR
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_CLR_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_CLR",
#if RU_INCLUDE_DESC
    "CNTR_NEG_STAT_CLR Register",
    "16b vector."
    "If bit=1, it clears corresponding bit in cntr_neg_stat register",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_CLR_REG_OFFSET,
    0,
    0,
    1216,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_CAPT_CFG
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_CAPT_CFG_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_CAPT_CFG",
#if RU_INCLUDE_DESC
    "CAPTURE_CONFIG Register",
    "capture configuration"
    "0: capture last negative cmd/cntrs"
    "1: capture last cmd/cntrs",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CAPT_CFG_REG_OFFSET,
    0,
    0,
    1217,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CNT
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CNT_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CNT",
#if RU_INCLUDE_DESC
    "CNTR_NEG_CAPT_CNTR %i Register",
    "3 counters capturing values of  counters before last corrupt command (supposed to turn one of these counters negative)."
    "order:"
    "0:lvl0"
    "4:lvl1"
    "8:lvl2",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CNT_REG_OFFSET,
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CNT_REG_RAM_CNT,
    4,
    1218,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CMD
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CMD_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CMD",
#if RU_INCLUDE_DESC
    "CNTR_NEG_CAPT_CMD Register",
    "last corrupt command (supposed to turn one of the counters negative).",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CMD_REG_OFFSET,
    0,
    0,
    1219,
};

/******************************************************************************
 * Register: CNPL_BUF_MNG_COUNTERS_CFG_STAT_CTRS_VAL
 ******************************************************************************/
const ru_reg_rec CNPL_BUF_MNG_COUNTERS_CFG_STAT_CTRS_VAL_REG = 
{
    "BUF_MNG_COUNTERS_CFG_STAT_CTRS_VAL",
#if RU_INCLUDE_DESC
    "CNTRS_VAL %i Register",
    "counters current values",
#endif
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CTRS_VAL_REG_OFFSET,
    CNPL_BUF_MNG_COUNTERS_CFG_STAT_CTRS_VAL_REG_RAM_CNT,
    4,
    1220,
};

/******************************************************************************
 * Register: CNPL_SW_IF_SW_CMD
 ******************************************************************************/
const ru_reg_rec CNPL_SW_IF_SW_CMD_REG = 
{
    "SW_IF_SW_CMD",
#if RU_INCLUDE_DESC
    "COMMAND Register",
    "command register",
#endif
    CNPL_SW_IF_SW_CMD_REG_OFFSET,
    0,
    0,
    1221,
};

/******************************************************************************
 * Register: CNPL_SW_IF_SW_STAT
 ******************************************************************************/
const ru_reg_rec CNPL_SW_IF_SW_STAT_REG = 
{
    "SW_IF_SW_STAT",
#if RU_INCLUDE_DESC
    "STATUS Register",
    "status register",
#endif
    CNPL_SW_IF_SW_STAT_REG_OFFSET,
    0,
    0,
    1222,
};

/******************************************************************************
 * Register: CNPL_SW_IF_SW_PL_RSLT
 ******************************************************************************/
const ru_reg_rec CNPL_SW_IF_SW_PL_RSLT_REG = 
{
    "SW_IF_SW_PL_RSLT",
#if RU_INCLUDE_DESC
    "PL_RSLT Register",
    "rdata register - policer command result",
#endif
    CNPL_SW_IF_SW_PL_RSLT_REG_OFFSET,
    0,
    0,
    1223,
};

/******************************************************************************
 * Register: CNPL_SW_IF_SW_PL_RD
 ******************************************************************************/
const ru_reg_rec CNPL_SW_IF_SW_PL_RD_REG = 
{
    "SW_IF_SW_PL_RD",
#if RU_INCLUDE_DESC
    "PL_RDX %i Register",
    "rdata register - policer read command result. 2 register for 2 buckets. If the group has only one bucket per policer - the policers are returned in the registers as a full line: the even policers are in reg0 (0,2,4,..), and the odd are in reg1.",
#endif
    CNPL_SW_IF_SW_PL_RD_REG_OFFSET,
    CNPL_SW_IF_SW_PL_RD_REG_RAM_CNT,
    4,
    1224,
};

/******************************************************************************
 * Register: CNPL_SW_IF_SW_CNT_RD
 ******************************************************************************/
const ru_reg_rec CNPL_SW_IF_SW_CNT_RD_REG = 
{
    "SW_IF_SW_CNT_RD",
#if RU_INCLUDE_DESC
    "CNT_RDX %i Register",
    "rdata register - counters read command result. 8 register for 32B batch. In read of single counter (burst size=1) the output will be in reg0 (the 32b where the counter is). In read of burst of counters, the counters are returned in the registers as a full line: addr[2:0]=0 section of line in reg0,2,4,6  and the addr[2:0]=4 are in reg1,3,5,7 (this means that if the start of burst is at addr[2:0]=4 section of line, the wanted output should be from reg1).",
#endif
    CNPL_SW_IF_SW_CNT_RD_REG_OFFSET,
    CNPL_SW_IF_SW_CNT_RD_REG_RAM_CNT,
    4,
    1225,
};

/******************************************************************************
 * Register: CNPL_MISC_ARB_PRM
 ******************************************************************************/
const ru_reg_rec CNPL_MISC_ARB_PRM_REG = 
{
    "MISC_ARB_PRM",
#if RU_INCLUDE_DESC
    "ARBITER_PARAM Register",
    "arbiter sw priorities",
#endif
    CNPL_MISC_ARB_PRM_REG_OFFSET,
    0,
    0,
    1226,
};

/******************************************************************************
 * Register: CNPL_MISC_COL_AWR_EN
 ******************************************************************************/
const ru_reg_rec CNPL_MISC_COL_AWR_EN_REG = 
{
    "MISC_COL_AWR_EN",
#if RU_INCLUDE_DESC
    "COLOR_AWARE_ENABLE Register",
    "color aware enable",
#endif
    CNPL_MISC_COL_AWR_EN_REG_OFFSET,
    0,
    0,
    1227,
};

/******************************************************************************
 * Register: CNPL_PM_COUNTERS_ENG_CMDS
 ******************************************************************************/
const ru_reg_rec CNPL_PM_COUNTERS_ENG_CMDS_REG = 
{
    "PM_COUNTERS_ENG_CMDS",
#if RU_INCLUDE_DESC
    "ENG_CMDS_CNTR %i Register",
    "Number of commands that were processed by the engine."
    "order:"
    "0-5: counters"
    "6-8: policers"
    "9-14: reserved"
    "15: buf-mng cntr"
    "16-19: reserved"
    "20: sw counter read"
    "21: sw policer"
    "22:sw policer rd"
    "",
#endif
    CNPL_PM_COUNTERS_ENG_CMDS_REG_OFFSET,
    CNPL_PM_COUNTERS_ENG_CMDS_REG_RAM_CNT,
    4,
    1228,
};

/******************************************************************************
 * Register: CNPL_PM_COUNTERS_CMD_WAIT
 ******************************************************************************/
const ru_reg_rec CNPL_PM_COUNTERS_CMD_WAIT_REG = 
{
    "PM_COUNTERS_CMD_WAIT",
#if RU_INCLUDE_DESC
    "CMD_WAITS_CNTR %i Register",
    "Number of wait cycles that the command waited until there was an idle engine.",
#endif
    CNPL_PM_COUNTERS_CMD_WAIT_REG_OFFSET,
    CNPL_PM_COUNTERS_CMD_WAIT_REG_RAM_CNT,
    4,
    1229,
};

/******************************************************************************
 * Register: CNPL_PM_COUNTERS_TOT_CYC
 ******************************************************************************/
const ru_reg_rec CNPL_PM_COUNTERS_TOT_CYC_REG = 
{
    "PM_COUNTERS_TOT_CYC",
#if RU_INCLUDE_DESC
    "TOT_CYC_CNTR Register",
    "Number of cycles from last read clear",
#endif
    CNPL_PM_COUNTERS_TOT_CYC_REG_OFFSET,
    0,
    0,
    1230,
};

/******************************************************************************
 * Register: CNPL_PM_COUNTERS_GNT_CYC
 ******************************************************************************/
const ru_reg_rec CNPL_PM_COUNTERS_GNT_CYC_REG = 
{
    "PM_COUNTERS_GNT_CYC",
#if RU_INCLUDE_DESC
    "GNT_CYC_CNTR Register",
    "Number of cycles that there was gnt from mem arbiter",
#endif
    CNPL_PM_COUNTERS_GNT_CYC_REG_OFFSET,
    0,
    0,
    1231,
};

/******************************************************************************
 * Register: CNPL_PM_COUNTERS_ARB_CYC
 ******************************************************************************/
const ru_reg_rec CNPL_PM_COUNTERS_ARB_CYC_REG = 
{
    "PM_COUNTERS_ARB_CYC",
#if RU_INCLUDE_DESC
    "ARB_CYC_CNTR Register",
    "Number of cycles that there was gnt with request of more than one agent",
#endif
    CNPL_PM_COUNTERS_ARB_CYC_REG_OFFSET,
    0,
    0,
    1232,
};

/******************************************************************************
 * Register: CNPL_PM_COUNTERS_PL_UP_ERR
 ******************************************************************************/
const ru_reg_rec CNPL_PM_COUNTERS_PL_UP_ERR_REG = 
{
    "PM_COUNTERS_PL_UP_ERR",
#if RU_INCLUDE_DESC
    "POL_UP_ERR_CNTR %i Register",
    "errors in policer update: the update period finished, and not all policers have been updated yet.",
#endif
    CNPL_PM_COUNTERS_PL_UP_ERR_REG_OFFSET,
    CNPL_PM_COUNTERS_PL_UP_ERR_REG_RAM_CNT,
    4,
    1233,
};

/******************************************************************************
 * Register: CNPL_PM_COUNTERS_GEN_CFG
 ******************************************************************************/
const ru_reg_rec CNPL_PM_COUNTERS_GEN_CFG_REG = 
{
    "PM_COUNTERS_GEN_CFG",
#if RU_INCLUDE_DESC
    "GENERAL_CONFIG Register",
    "bits rd_clr and wrap for the pm counters(above)",
#endif
    CNPL_PM_COUNTERS_GEN_CFG_REG_OFFSET,
    0,
    0,
    1234,
};

/******************************************************************************
 * Register: CNPL_DEBUG_DBGSEL
 ******************************************************************************/
const ru_reg_rec CNPL_DEBUG_DBGSEL_REG = 
{
    "DEBUG_DBGSEL",
#if RU_INCLUDE_DESC
    "DBG_MUX_SEL Register",
    "selects the debug vecore",
#endif
    CNPL_DEBUG_DBGSEL_REG_OFFSET,
    0,
    0,
    1235,
};

/******************************************************************************
 * Register: CNPL_DEBUG_DBGBUS
 ******************************************************************************/
const ru_reg_rec CNPL_DEBUG_DBGBUS_REG = 
{
    "DEBUG_DBGBUS",
#if RU_INCLUDE_DESC
    "DBG_BUS Register",
    "the debug bus",
#endif
    CNPL_DEBUG_DBGBUS_REG_OFFSET,
    0,
    0,
    1236,
};

/******************************************************************************
 * Register: CNPL_DEBUG_REQ_VEC
 ******************************************************************************/
const ru_reg_rec CNPL_DEBUG_REQ_VEC_REG = 
{
    "DEBUG_REQ_VEC",
#if RU_INCLUDE_DESC
    "REQUEST_VECTOR Register",
    "vector of all the requests of the clients (tx fifo not empty)",
#endif
    CNPL_DEBUG_REQ_VEC_REG_OFFSET,
    0,
    0,
    1237,
};

/******************************************************************************
 * Register: CNPL_DEBUG_POL_UP_ST
 ******************************************************************************/
const ru_reg_rec CNPL_DEBUG_POL_UP_ST_REG = 
{
    "DEBUG_POL_UP_ST",
#if RU_INCLUDE_DESC
    "POLICER_UPDATE_STATUS %i Register",
    "which counter is updated, and where are we in the period cycle",
#endif
    CNPL_DEBUG_POL_UP_ST_REG_OFFSET,
    CNPL_DEBUG_POL_UP_ST_REG_RAM_CNT,
    4,
    1238,
};

/******************************************************************************
 * Block: CNPL
 ******************************************************************************/
static const ru_reg_rec *CNPL_REGS[] =
{
    &CNPL_MEMORY_DATA_REG,
    &CNPL_COUNTERS_CONFIGURATIONS_CN_LOC_PROF_REG,
    &CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF0_REG,
    &CNPL_POLICERS_CONFIGURATIONS_PL_LOC_PROF1_REG,
    &CNPL_POLICERS_CONFIGURATIONS_PL_CALC_TYPE_REG,
    &CNPL_POLICERS_CONFIGURATIONS_PER_UP_REG,
    &CNPL_POLICERS_CONFIGURATIONS_PL_SIZE_PROF_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_ORDR_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_RSRV_THR_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_HIPRI_THR_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_MAX_THR_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_CFG_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_HI_WMRK_VAL_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_INIT_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNTR_NEG_ST_CLR_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_CAPT_CFG_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CNT_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_CNT_NEG_CAP_CMD_REG,
    &CNPL_BUF_MNG_COUNTERS_CFG_STAT_CTRS_VAL_REG,
    &CNPL_SW_IF_SW_CMD_REG,
    &CNPL_SW_IF_SW_STAT_REG,
    &CNPL_SW_IF_SW_PL_RSLT_REG,
    &CNPL_SW_IF_SW_PL_RD_REG,
    &CNPL_SW_IF_SW_CNT_RD_REG,
    &CNPL_MISC_ARB_PRM_REG,
    &CNPL_MISC_COL_AWR_EN_REG,
    &CNPL_PM_COUNTERS_ENG_CMDS_REG,
    &CNPL_PM_COUNTERS_CMD_WAIT_REG,
    &CNPL_PM_COUNTERS_TOT_CYC_REG,
    &CNPL_PM_COUNTERS_GNT_CYC_REG,
    &CNPL_PM_COUNTERS_ARB_CYC_REG,
    &CNPL_PM_COUNTERS_PL_UP_ERR_REG,
    &CNPL_PM_COUNTERS_GEN_CFG_REG,
    &CNPL_DEBUG_DBGSEL_REG,
    &CNPL_DEBUG_DBGBUS_REG,
    &CNPL_DEBUG_REQ_VEC_REG,
    &CNPL_DEBUG_POL_UP_ST_REG,
};

unsigned long CNPL_ADDRS[] =
{
    0x82948000,
};

const ru_block_rec CNPL_BLOCK = 
{
    "CNPL",
    CNPL_ADDRS,
    1,
    38,
    CNPL_REGS
};

/* End of file XRDP_CNPL.c */
