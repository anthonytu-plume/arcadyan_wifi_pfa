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


#include "XRDP_QM_AG.h"

/******************************************************************************
 * Register: NAME: QM_DATA, TYPE: Type_QM_TOP_QM_CM_RESIDUE_MEM_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_DATA_DATA_FIELD_MASK },
    { QM_DATA_DATA_FIELD_WIDTH },
    { QM_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DATA_FIELDS[] =
{
    &QM_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DATA *****/
const ru_reg_rec QM_DATA_REG =
{
    "DATA",
#if RU_INCLUDE_DESC
    "DATA 0..1023 Register",
    "CM Residue - debug access\n",
#endif
    32,
    { QM_DATA_REG_OFFSET },
    { QM_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    1867,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CONTEXT_DATA, TYPE: Type_QM_TOP_QM_AGGREGATION_CONTEXT_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CONTEXT_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_CONTEXT_DATA_DATA_FIELD_MASK },
    { QM_CONTEXT_DATA_DATA_FIELD_WIDTH },
    { QM_CONTEXT_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CONTEXT_DATA_FIELDS[] =
{
    &QM_CONTEXT_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CONTEXT_DATA *****/
const ru_reg_rec QM_CONTEXT_DATA_REG =
{
    "CONTEXT_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..479 Register",
    "Aggregation context - debug access\n3 words per queue for 66b width --> 32Kx3\nnot designed to be accessed on the fly,\nshould not be read during traffic/timers_en\n",
#endif
    32,
    { QM_CONTEXT_DATA_REG_OFFSET },
    { QM_CONTEXT_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    1868,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CONTEXT_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_BUFFER_RESERVATION_DATA, TYPE: Type_QM_TOP_QM_FPM_BUFFER_RESERVATION_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_FPM_BUFFER_RESERVATION_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_FPM_BUFFER_RESERVATION_DATA_DATA_FIELD_MASK },
    { QM_FPM_BUFFER_RESERVATION_DATA_DATA_FIELD_WIDTH },
    { QM_FPM_BUFFER_RESERVATION_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EPSRAM_OR_DDR *****/
const ru_field_rec QM_FPM_BUFFER_RESERVATION_DATA_EPSRAM_OR_DDR_FIELD =
{
    "EPSRAM_OR_DDR",
#if RU_INCLUDE_DESC
    "",
    "Indicate if DDR =0 or EPSRAM =1 reservation\n",
#endif
    { QM_FPM_BUFFER_RESERVATION_DATA_EPSRAM_OR_DDR_FIELD_MASK },
    { QM_FPM_BUFFER_RESERVATION_DATA_EPSRAM_OR_DDR_FIELD_WIDTH },
    { QM_FPM_BUFFER_RESERVATION_DATA_EPSRAM_OR_DDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_BUFFER_RESERVATION_DATA_FIELDS[] =
{
    &QM_FPM_BUFFER_RESERVATION_DATA_DATA_FIELD,
    &QM_FPM_BUFFER_RESERVATION_DATA_EPSRAM_OR_DDR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_BUFFER_RESERVATION_DATA *****/
const ru_reg_rec QM_FPM_BUFFER_RESERVATION_DATA_REG =
{
    "FPM_BUFFER_RESERVATION_DATA",
#if RU_INCLUDE_DESC
    "PROFILE 0..15 Register",
    "Reserved FPM buffers in units of min. FPM buffer.\nentry0 -> profile0\n...\nentry7 -> profile7\n",
#endif
    32,
    { QM_FPM_BUFFER_RESERVATION_DATA_REG_OFFSET },
    { QM_FPM_BUFFER_RESERVATION_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    1869,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_FPM_BUFFER_RESERVATION_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_PORT_CFG, TYPE: Type_QM_TOP_QM_FLOW_CTRL_PORT_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EN_BYTE *****/
const ru_field_rec QM_PORT_CFG_EN_BYTE_FIELD =
{
    "EN_BYTE",
#if RU_INCLUDE_DESC
    "",
    "Enable flow control on byte occupancy\n",
#endif
    { QM_PORT_CFG_EN_BYTE_FIELD_MASK },
    { QM_PORT_CFG_EN_BYTE_FIELD_WIDTH },
    { QM_PORT_CFG_EN_BYTE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EN_UG *****/
const ru_field_rec QM_PORT_CFG_EN_UG_FIELD =
{
    "EN_UG",
#if RU_INCLUDE_DESC
    "",
    "Enable flow control according to byte occupancy\n",
#endif
    { QM_PORT_CFG_EN_UG_FIELD_MASK },
    { QM_PORT_CFG_EN_UG_FIELD_WIDTH },
    { QM_PORT_CFG_EN_UG_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BBH_RX_BB_ID *****/
const ru_field_rec QM_PORT_CFG_BBH_RX_BB_ID_FIELD =
{
    "BBH_RX_BB_ID",
#if RU_INCLUDE_DESC
    "",
    "BB ID to which Xoff/Xon is sent.\nDesign assumption:\n",
#endif
    { QM_PORT_CFG_BBH_RX_BB_ID_FIELD_MASK },
    { QM_PORT_CFG_BBH_RX_BB_ID_FIELD_WIDTH },
    { QM_PORT_CFG_BBH_RX_BB_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FW_PORT_ID *****/
const ru_field_rec QM_PORT_CFG_FW_PORT_ID_FIELD =
{
    "FW_PORT_ID",
#if RU_INCLUDE_DESC
    "",
    "FW_ID compared to PD to decide whether to send Xoff/Xon.\n",
#endif
    { QM_PORT_CFG_FW_PORT_ID_FIELD_MASK },
    { QM_PORT_CFG_FW_PORT_ID_FIELD_WIDTH },
    { QM_PORT_CFG_FW_PORT_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_PORT_CFG_FIELDS[] =
{
    &QM_PORT_CFG_EN_BYTE_FIELD,
    &QM_PORT_CFG_EN_UG_FIELD,
    &QM_PORT_CFG_BBH_RX_BB_ID_FIELD,
    &QM_PORT_CFG_FW_PORT_ID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_PORT_CFG *****/
const ru_reg_rec QM_PORT_CFG_REG =
{
    "PORT_CFG",
#if RU_INCLUDE_DESC
    "PORT_CFG 0..10 Register",
    "En -enable\nWAN or LAN\nBB_ID\n",
#endif
    32,
    { QM_PORT_CFG_REG_OFFSET },
    { QM_PORT_CFG_REG_RAM_CNT, 4 },
    { 0, 0 },
    1870,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_PORT_CFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FC_UG_MASK_UG_EN, TYPE: Type_QM_TOP_QM_FLOW_CTRL_FC_UG_MASK_UG_EN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: UG_EN *****/
const ru_field_rec QM_FC_UG_MASK_UG_EN_UG_EN_FIELD =
{
    "UG_EN",
#if RU_INCLUDE_DESC
    "",
    "UG/BUFMNG participates in FC (0-31)\n",
#endif
    { QM_FC_UG_MASK_UG_EN_UG_EN_FIELD_MASK },
    { QM_FC_UG_MASK_UG_EN_UG_EN_FIELD_WIDTH },
    { QM_FC_UG_MASK_UG_EN_UG_EN_FIELD_SHIFT },
    4294967295,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FC_UG_MASK_UG_EN_FIELDS[] =
{
    &QM_FC_UG_MASK_UG_EN_UG_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FC_UG_MASK_UG_EN *****/
const ru_reg_rec QM_FC_UG_MASK_UG_EN_REG =
{
    "FC_UG_MASK_UG_EN",
#if RU_INCLUDE_DESC
    "FC_UG_MASK_UG_EN Register",
    "Bit per UG/BUFMNG:\n0 - UG is ignored during FC eval. drop enabled.\n1 - FC is sent according to UG thresholds\n",
#endif
    32,
    { QM_FC_UG_MASK_UG_EN_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1871,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FC_UG_MASK_UG_EN_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FC_QUEUE_RANGE1_START, TYPE: Type_QM_TOP_QM_FLOW_CTRL_FC_QUEUE_RANGE1_START
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: START_QUEUE *****/
const ru_field_rec QM_FC_QUEUE_RANGE1_START_START_QUEUE_FIELD =
{
    "START_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "First queue of range1 for which FC will be applied.\n",
#endif
    { QM_FC_QUEUE_RANGE1_START_START_QUEUE_FIELD_MASK },
    { QM_FC_QUEUE_RANGE1_START_START_QUEUE_FIELD_WIDTH },
    { QM_FC_QUEUE_RANGE1_START_START_QUEUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FC_QUEUE_RANGE1_START_FIELDS[] =
{
    &QM_FC_QUEUE_RANGE1_START_START_QUEUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FC_QUEUE_RANGE1_START *****/
const ru_reg_rec QM_FC_QUEUE_RANGE1_START_REG =
{
    "FC_QUEUE_RANGE1_START",
#if RU_INCLUDE_DESC
    "FC_QUEUE_RANGE1_START Register",
    "FC will be applied for 128 queues, starting at this queue.\nFor example, if set to 0, FC range1 will be between 0-127.\nAny queue in this range that needs to be excluded, will be masked using the FC_QUEUE mask register.\n",
#endif
    32,
    { QM_FC_QUEUE_RANGE1_START_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1872,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FC_QUEUE_RANGE1_START_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FC_QUEUE_RANGE2_START, TYPE: Type_QM_TOP_QM_FLOW_CTRL_FC_QUEUE_RANGE2_START
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: START_QUEUE *****/
const ru_field_rec QM_FC_QUEUE_RANGE2_START_START_QUEUE_FIELD =
{
    "START_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "First queue of range1 for which FC will be applied.\n",
#endif
    { QM_FC_QUEUE_RANGE2_START_START_QUEUE_FIELD_MASK },
    { QM_FC_QUEUE_RANGE2_START_START_QUEUE_FIELD_WIDTH },
    { QM_FC_QUEUE_RANGE2_START_START_QUEUE_FIELD_SHIFT },
    128,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FC_QUEUE_RANGE2_START_FIELDS[] =
{
    &QM_FC_QUEUE_RANGE2_START_START_QUEUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FC_QUEUE_RANGE2_START *****/
const ru_reg_rec QM_FC_QUEUE_RANGE2_START_REG =
{
    "FC_QUEUE_RANGE2_START",
#if RU_INCLUDE_DESC
    "FC_QUEUE_RANGE2_START Register",
    "FC will be applied for 128 queues, starting at this queue.\nFor example, if set to 128, FC range2 will be between 128-255.\nAny queue in this range that needs to be excluded, will be masked using the FC_QUEUE mask register.\n",
#endif
    32,
    { QM_FC_QUEUE_RANGE2_START_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1873,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FC_QUEUE_RANGE2_START_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DBG, TYPE: Type_QM_TOP_QM_FLOW_CTRL_DBG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STATUS *****/
const ru_field_rec QM_DBG_STATUS_FIELD =
{
    "STATUS",
#if RU_INCLUDE_DESC
    "",
    "1 - exceeds thr\n0 - below thr\nTRIGGERS_HW\n\n",
#endif
    { QM_DBG_STATUS_FIELD_MASK },
    { QM_DBG_STATUS_FIELD_WIDTH },
    { QM_DBG_STATUS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DBG_FIELDS[] =
{
    &QM_DBG_STATUS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DBG *****/
const ru_reg_rec QM_DBG_REG =
{
    "DBG",
#if RU_INCLUDE_DESC
    "DBG Register",
    "Includes several debug signals from Flow control logic:\n[10:0]  - fc port state\n[21:11] - curr port state - virtual wire\n[22]    - qm_bb_fc_valid_out\n[23]    - arbiter fc_rr_resource_valid\n",
#endif
    32,
    { QM_DBG_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1874,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DBG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_UG_OCCUPANCY_STATUS, TYPE: Type_QM_TOP_QM_FLOW_CTRL_UG_OCCUPANCY_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STATUS *****/
const ru_field_rec QM_UG_OCCUPANCY_STATUS_STATUS_FIELD =
{
    "STATUS",
#if RU_INCLUDE_DESC
    "",
    "queue\nTRIGGERS_HW\n\n",
#endif
    { QM_UG_OCCUPANCY_STATUS_STATUS_FIELD_MASK },
    { QM_UG_OCCUPANCY_STATUS_STATUS_FIELD_WIDTH },
    { QM_UG_OCCUPANCY_STATUS_STATUS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_UG_OCCUPANCY_STATUS_FIELDS[] =
{
    &QM_UG_OCCUPANCY_STATUS_STATUS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_UG_OCCUPANCY_STATUS *****/
const ru_reg_rec QM_UG_OCCUPANCY_STATUS_REG =
{
    "UG_OCCUPANCY_STATUS",
#if RU_INCLUDE_DESC
    "UG_OCCUPANCY_STATUS 0..10 Register",
    "Working with UG:\n4b per port (bit per UG)\nOr working with BUFMNG:\n32b per port (bit per BUFMNG)\n\n",
#endif
    32,
    { QM_UG_OCCUPANCY_STATUS_REG_OFFSET },
    { QM_UG_OCCUPANCY_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1875,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_UG_OCCUPANCY_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QUEUE_RANGE1_OCCUPANCY_STATUS, TYPE: Type_QM_TOP_QM_FLOW_CTRL_QUEUE_RANGE1_OCCUPANCY_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STATUS *****/
const ru_field_rec QM_QUEUE_RANGE1_OCCUPANCY_STATUS_STATUS_FIELD =
{
    "STATUS",
#if RU_INCLUDE_DESC
    "",
    "1 - exceeds thr\n0 - below thr\n",
#endif
    { QM_QUEUE_RANGE1_OCCUPANCY_STATUS_STATUS_FIELD_MASK },
    { QM_QUEUE_RANGE1_OCCUPANCY_STATUS_STATUS_FIELD_WIDTH },
    { QM_QUEUE_RANGE1_OCCUPANCY_STATUS_STATUS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QUEUE_RANGE1_OCCUPANCY_STATUS_FIELDS[] =
{
    &QM_QUEUE_RANGE1_OCCUPANCY_STATUS_STATUS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QUEUE_RANGE1_OCCUPANCY_STATUS *****/
const ru_reg_rec QM_QUEUE_RANGE1_OCCUPANCY_STATUS_REG =
{
    "QUEUE_RANGE1_OCCUPANCY_STATUS",
#if RU_INCLUDE_DESC
    "QUEUE_RANGE1_OCCUPANCY_STATUS 0..43 Register",
    "Holds the flow control status for queues in range1. Each port holds a bit per queue.\n",
#endif
    32,
    { QM_QUEUE_RANGE1_OCCUPANCY_STATUS_REG_OFFSET },
    { QM_QUEUE_RANGE1_OCCUPANCY_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1876,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QUEUE_RANGE1_OCCUPANCY_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QUEUE_RANGE2_OCCUPANCY_STATUS, TYPE: Type_QM_TOP_QM_FLOW_CTRL_QUEUE_RANGE2_OCCUPANCY_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STATUS *****/
const ru_field_rec QM_QUEUE_RANGE2_OCCUPANCY_STATUS_STATUS_FIELD =
{
    "STATUS",
#if RU_INCLUDE_DESC
    "",
    "1 - exceeds thr\n0 - below thr\n",
#endif
    { QM_QUEUE_RANGE2_OCCUPANCY_STATUS_STATUS_FIELD_MASK },
    { QM_QUEUE_RANGE2_OCCUPANCY_STATUS_STATUS_FIELD_WIDTH },
    { QM_QUEUE_RANGE2_OCCUPANCY_STATUS_STATUS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QUEUE_RANGE2_OCCUPANCY_STATUS_FIELDS[] =
{
    &QM_QUEUE_RANGE2_OCCUPANCY_STATUS_STATUS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QUEUE_RANGE2_OCCUPANCY_STATUS *****/
const ru_reg_rec QM_QUEUE_RANGE2_OCCUPANCY_STATUS_REG =
{
    "QUEUE_RANGE2_OCCUPANCY_STATUS",
#if RU_INCLUDE_DESC
    "QUEUE_RANGE2_OCCUPANCY_STATUS 0..43 Register",
    "Holds the flow control status for queues in range2. Each port holds a bit per queue.\n",
#endif
    32,
    { QM_QUEUE_RANGE2_OCCUPANCY_STATUS_REG_OFFSET },
    { QM_QUEUE_RANGE2_OCCUPANCY_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1877,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QUEUE_RANGE2_OCCUPANCY_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FC_QUEUE_MASK, TYPE: Type_QM_TOP_QM_FLOW_CTRL_FC_QUEUE_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_VEC *****/
const ru_field_rec QM_FC_QUEUE_MASK_QUEUE_VEC_FIELD =
{
    "QUEUE_VEC",
#if RU_INCLUDE_DESC
    "",
    "each bit represents queue.\n1 - fc is enabled for this queue (unmasked)\n0 - fc is disabled for this queue (masked)\n",
#endif
    { QM_FC_QUEUE_MASK_QUEUE_VEC_FIELD_MASK },
    { QM_FC_QUEUE_MASK_QUEUE_VEC_FIELD_WIDTH },
    { QM_FC_QUEUE_MASK_QUEUE_VEC_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FC_QUEUE_MASK_FIELDS[] =
{
    &QM_FC_QUEUE_MASK_QUEUE_VEC_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FC_QUEUE_MASK *****/
const ru_reg_rec QM_FC_QUEUE_MASK_REG =
{
    "FC_QUEUE_MASK",
#if RU_INCLUDE_DESC
    "FC_QUEUE_MASK 0..1023 Register",
    "FC queue mask. 1 bit per queue.\nif 1 - FC is enable (unmasked)\nif 0 - FC is disable (masked)\n",
#endif
    32,
    { QM_FC_QUEUE_MASK_REG_OFFSET },
    { QM_FC_QUEUE_MASK_REG_RAM_CNT, 4 },
    { 0, 0 },
    1878,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FC_QUEUE_MASK_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RD_DATA, TYPE: Type_QM_TOP_QM_CM_WR_PD_FIFO_RD_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_RD_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\nCHANGED_BY_HW\n\n",
#endif
    { QM_RD_DATA_DATA_FIELD_MASK },
    { QM_RD_DATA_DATA_FIELD_WIDTH },
    { QM_RD_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RD_DATA_FIELDS[] =
{
    &QM_RD_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RD_DATA *****/
const ru_reg_rec QM_RD_DATA_REG =
{
    "RD_DATA",
#if RU_INCLUDE_DESC
    "RD_DATA 0..4 Register",
    "Debug - Read the head of the FIFO\n",
#endif
    32,
    { QM_RD_DATA_REG_OFFSET },
    { QM_RD_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    1879,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_RD_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_POP, TYPE: Type_QM_TOP_QM_CM_WR_PD_FIFO_POP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: POP *****/
const ru_field_rec QM_POP_POP_FIELD =
{
    "POP",
#if RU_INCLUDE_DESC
    "",
    "Pop FIFO entry\nTRIGGERS_HW\n\n",
#endif
    { QM_POP_POP_FIELD_MASK },
    { QM_POP_POP_FIELD_WIDTH },
    { QM_POP_POP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_POP_FIELDS[] =
{
    &QM_POP_POP_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_POP *****/
const ru_reg_rec QM_POP_REG =
{
    "POP",
#if RU_INCLUDE_DESC
    "POP Register",
    "Pop an entry in the FIFO\n",
#endif
    32,
    { QM_POP_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1880,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_POP_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RD_DATA_1, TYPE: Type_QM_TOP_QM_CM_RD_PD_FIFO_RD_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_RD_DATA_1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\nCHANGED_BY_HW\n\n",
#endif
    { QM_RD_DATA_1_DATA_FIELD_MASK },
    { QM_RD_DATA_1_DATA_FIELD_WIDTH },
    { QM_RD_DATA_1_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RD_DATA_1_FIELDS[] =
{
    &QM_RD_DATA_1_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RD_DATA_1 *****/
const ru_reg_rec QM_RD_DATA_1_REG =
{
    "RD_DATA_1",
#if RU_INCLUDE_DESC
    "RD_DATA 0..4 Register",
    "Debug - Read the head of the FIFO\n",
#endif
    32,
    { QM_RD_DATA_1_REG_OFFSET },
    { QM_RD_DATA_1_REG_RAM_CNT, 4 },
    { 0, 0 },
    1881,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_RD_DATA_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_POP_1, TYPE: Type_QM_TOP_QM_CM_RD_PD_FIFO_POP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: POP *****/
const ru_field_rec QM_POP_1_POP_FIELD =
{
    "POP",
#if RU_INCLUDE_DESC
    "",
    "Pop FIFO entry\nTRIGGERS_HW\n\n",
#endif
    { QM_POP_1_POP_FIELD_MASK },
    { QM_POP_1_POP_FIELD_WIDTH },
    { QM_POP_1_POP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_POP_1_FIELDS[] =
{
    &QM_POP_1_POP_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_POP_1 *****/
const ru_reg_rec QM_POP_1_REG =
{
    "POP_1",
#if RU_INCLUDE_DESC
    "POP Register",
    "Pop an entry in the FIFO\n",
#endif
    32,
    { QM_POP_1_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1882,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_POP_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RD_DATA_2, TYPE: Type_QM_TOP_QM_CM_INPUT_FIFO_RD_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_RD_DATA_2_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_RD_DATA_2_DATA_FIELD_MASK },
    { QM_RD_DATA_2_DATA_FIELD_WIDTH },
    { QM_RD_DATA_2_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RD_DATA_2_FIELDS[] =
{
    &QM_RD_DATA_2_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RD_DATA_2 *****/
const ru_reg_rec QM_RD_DATA_2_REG =
{
    "RD_DATA_2",
#if RU_INCLUDE_DESC
    "RD_DATA 0..4 Register",
    "Debug - Read the head of the FIFO\n",
#endif
    32,
    { QM_RD_DATA_2_REG_OFFSET },
    { QM_RD_DATA_2_REG_RAM_CNT, 4 },
    { 0, 0 },
    1883,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_RD_DATA_2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_POP_2, TYPE: Type_QM_TOP_QM_CM_INPUT_FIFO_POP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: POP *****/
const ru_field_rec QM_POP_2_POP_FIELD =
{
    "POP",
#if RU_INCLUDE_DESC
    "",
    "Pop FIFO entry\nTRIGGERS_HW\n\n",
#endif
    { QM_POP_2_POP_FIELD_MASK },
    { QM_POP_2_POP_FIELD_WIDTH },
    { QM_POP_2_POP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_POP_2_FIELDS[] =
{
    &QM_POP_2_POP_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_POP_2 *****/
const ru_reg_rec QM_POP_2_REG =
{
    "POP_2",
#if RU_INCLUDE_DESC
    "POP Register",
    "Pop an entry in the FIFO\n",
#endif
    32,
    { QM_POP_2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1884,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_POP_2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_PDFIFO_PTR, TYPE: Type_QM_TOP_QM_TM_FIFO_PTR_PDFIFO_PTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: WR_PTR *****/
const ru_field_rec QM_PDFIFO_PTR_WR_PTR_FIELD =
{
    "WR_PTR",
#if RU_INCLUDE_DESC
    "",
    "PDFIFO WR pointers\n",
#endif
    { QM_PDFIFO_PTR_WR_PTR_FIELD_MASK },
    { QM_PDFIFO_PTR_WR_PTR_FIELD_WIDTH },
    { QM_PDFIFO_PTR_WR_PTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RD_PTR *****/
const ru_field_rec QM_PDFIFO_PTR_RD_PTR_FIELD =
{
    "RD_PTR",
#if RU_INCLUDE_DESC
    "",
    "PDFIFO RD pointers\n",
#endif
    { QM_PDFIFO_PTR_RD_PTR_FIELD_MASK },
    { QM_PDFIFO_PTR_RD_PTR_FIELD_WIDTH },
    { QM_PDFIFO_PTR_RD_PTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_PDFIFO_PTR_FIELDS[] =
{
    &QM_PDFIFO_PTR_WR_PTR_FIELD,
    &QM_PDFIFO_PTR_RD_PTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_PDFIFO_PTR *****/
const ru_reg_rec QM_PDFIFO_PTR_REG =
{
    "PDFIFO_PTR",
#if RU_INCLUDE_DESC
    "PDFIFO_PTR 0..159 Register",
    "PDFIFO per queue rd/wr pointers\n",
#endif
    32,
    { QM_PDFIFO_PTR_REG_OFFSET },
    { QM_PDFIFO_PTR_REG_RAM_CNT, 4 },
    { 0, 0 },
    1885,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_PDFIFO_PTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_UPDATE_FIFO_PTR, TYPE: Type_QM_TOP_QM_TM_FIFO_PTR_UPDATE_FIFO_PTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: WR_PTR *****/
const ru_field_rec QM_UPDATE_FIFO_PTR_WR_PTR_FIELD =
{
    "WR_PTR",
#if RU_INCLUDE_DESC
    "",
    "UF WR pointers\n",
#endif
    { QM_UPDATE_FIFO_PTR_WR_PTR_FIELD_MASK },
    { QM_UPDATE_FIFO_PTR_WR_PTR_FIELD_WIDTH },
    { QM_UPDATE_FIFO_PTR_WR_PTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RD_PTR *****/
const ru_field_rec QM_UPDATE_FIFO_PTR_RD_PTR_FIELD =
{
    "RD_PTR",
#if RU_INCLUDE_DESC
    "",
    "UF RD pointers\n",
#endif
    { QM_UPDATE_FIFO_PTR_RD_PTR_FIELD_MASK },
    { QM_UPDATE_FIFO_PTR_RD_PTR_FIELD_WIDTH },
    { QM_UPDATE_FIFO_PTR_RD_PTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_UPDATE_FIFO_PTR_FIELDS[] =
{
    &QM_UPDATE_FIFO_PTR_WR_PTR_FIELD,
    &QM_UPDATE_FIFO_PTR_RD_PTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_UPDATE_FIFO_PTR *****/
const ru_reg_rec QM_UPDATE_FIFO_PTR_REG =
{
    "UPDATE_FIFO_PTR",
#if RU_INCLUDE_DESC
    "UPDATE_FIFO_PTR 0..23 Register",
    "Update FIFO rd/wr pointers\n",
#endif
    32,
    { QM_UPDATE_FIFO_PTR_REG_OFFSET },
    { QM_UPDATE_FIFO_PTR_REG_RAM_CNT, 4 },
    { 0, 0 },
    1886,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_UPDATE_FIFO_PTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RD_DATA_POOL0, TYPE: Type_QM_TOP_QM_FPM_PREFETCH_FIFO_RD_DATA_POOL0
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_RD_DATA_POOL0_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_RD_DATA_POOL0_DATA_FIELD_MASK },
    { QM_RD_DATA_POOL0_DATA_FIELD_WIDTH },
    { QM_RD_DATA_POOL0_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RD_DATA_POOL0_FIELDS[] =
{
    &QM_RD_DATA_POOL0_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RD_DATA_POOL0 *****/
const ru_reg_rec QM_RD_DATA_POOL0_REG =
{
    "RD_DATA_POOL0",
#if RU_INCLUDE_DESC
    "RD_DATA_POOL0 Register",
    "Read the head of the FIFO\n",
#endif
    32,
    { QM_RD_DATA_POOL0_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1887,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_RD_DATA_POOL0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RD_DATA_POOL1, TYPE: Type_QM_TOP_QM_FPM_PREFETCH_FIFO_RD_DATA_POOL1
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_RD_DATA_POOL1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_RD_DATA_POOL1_DATA_FIELD_MASK },
    { QM_RD_DATA_POOL1_DATA_FIELD_WIDTH },
    { QM_RD_DATA_POOL1_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RD_DATA_POOL1_FIELDS[] =
{
    &QM_RD_DATA_POOL1_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RD_DATA_POOL1 *****/
const ru_reg_rec QM_RD_DATA_POOL1_REG =
{
    "RD_DATA_POOL1",
#if RU_INCLUDE_DESC
    "RD_DATA_POOL1 Register",
    "Read the head of the FIFO\n",
#endif
    32,
    { QM_RD_DATA_POOL1_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1888,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_RD_DATA_POOL1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RD_DATA_POOL2, TYPE: Type_QM_TOP_QM_FPM_PREFETCH_FIFO_RD_DATA_POOL2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_RD_DATA_POOL2_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_RD_DATA_POOL2_DATA_FIELD_MASK },
    { QM_RD_DATA_POOL2_DATA_FIELD_WIDTH },
    { QM_RD_DATA_POOL2_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RD_DATA_POOL2_FIELDS[] =
{
    &QM_RD_DATA_POOL2_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RD_DATA_POOL2 *****/
const ru_reg_rec QM_RD_DATA_POOL2_REG =
{
    "RD_DATA_POOL2",
#if RU_INCLUDE_DESC
    "RD_DATA_POOL2 Register",
    "Read the head of the FIFO\n",
#endif
    32,
    { QM_RD_DATA_POOL2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1889,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_RD_DATA_POOL2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RD_DATA_POOL3, TYPE: Type_QM_TOP_QM_FPM_PREFETCH_FIFO_RD_DATA_POOL3
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_RD_DATA_POOL3_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_RD_DATA_POOL3_DATA_FIELD_MASK },
    { QM_RD_DATA_POOL3_DATA_FIELD_WIDTH },
    { QM_RD_DATA_POOL3_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RD_DATA_POOL3_FIELDS[] =
{
    &QM_RD_DATA_POOL3_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RD_DATA_POOL3 *****/
const ru_reg_rec QM_RD_DATA_POOL3_REG =
{
    "RD_DATA_POOL3",
#if RU_INCLUDE_DESC
    "RD_DATA_POOL3 Register",
    "Read the head of the FIFO\n",
#endif
    32,
    { QM_RD_DATA_POOL3_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1890,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_RD_DATA_POOL3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_POP_3, TYPE: Type_QM_TOP_QM_FPM_PREFETCH_FIFO_POP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: POP_POOL0 *****/
const ru_field_rec QM_POP_3_POP_POOL0_FIELD =
{
    "POP_POOL0",
#if RU_INCLUDE_DESC
    "",
    "Pop FIFO entry\nTRIGGERS_HW\n\n",
#endif
    { QM_POP_3_POP_POOL0_FIELD_MASK },
    { QM_POP_3_POP_POOL0_FIELD_WIDTH },
    { QM_POP_3_POP_POOL0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POP_POOL1 *****/
const ru_field_rec QM_POP_3_POP_POOL1_FIELD =
{
    "POP_POOL1",
#if RU_INCLUDE_DESC
    "",
    "Pop FIFO entry\nTRIGGERS_HW\n\n",
#endif
    { QM_POP_3_POP_POOL1_FIELD_MASK },
    { QM_POP_3_POP_POOL1_FIELD_WIDTH },
    { QM_POP_3_POP_POOL1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POP_POOL2 *****/
const ru_field_rec QM_POP_3_POP_POOL2_FIELD =
{
    "POP_POOL2",
#if RU_INCLUDE_DESC
    "",
    "Pop FIFO entry\nTRIGGERS_HW\n\n",
#endif
    { QM_POP_3_POP_POOL2_FIELD_MASK },
    { QM_POP_3_POP_POOL2_FIELD_WIDTH },
    { QM_POP_3_POP_POOL2_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POP_POOL3 *****/
const ru_field_rec QM_POP_3_POP_POOL3_FIELD =
{
    "POP_POOL3",
#if RU_INCLUDE_DESC
    "",
    "Pop FIFO entry\nTRIGGERS_HW\n\n",
#endif
    { QM_POP_3_POP_POOL3_FIELD_MASK },
    { QM_POP_3_POP_POOL3_FIELD_WIDTH },
    { QM_POP_3_POP_POOL3_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_POP_3_FIELDS[] =
{
    &QM_POP_3_POP_POOL0_FIELD,
    &QM_POP_3_POP_POOL1_FIELD,
    &QM_POP_3_POP_POOL2_FIELD,
    &QM_POP_3_POP_POOL3_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_POP_3 *****/
const ru_reg_rec QM_POP_3_REG =
{
    "POP_3",
#if RU_INCLUDE_DESC
    "POP Register",
    "Pop an entry in the FIFO\n",
#endif
    32,
    { QM_POP_3_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1891,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_POP_3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EPON_RPT_CNT_COUNTER, TYPE: Type_QM_TOP_QM_EPON_RPT_CNT_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_EPON_RPT_CNT_COUNTER_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_EPON_RPT_CNT_COUNTER_DATA_FIELD_MASK },
    { QM_EPON_RPT_CNT_COUNTER_DATA_FIELD_WIDTH },
    { QM_EPON_RPT_CNT_COUNTER_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EPON_RPT_CNT_COUNTER_FIELDS[] =
{
    &QM_EPON_RPT_CNT_COUNTER_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EPON_RPT_CNT_COUNTER *****/
const ru_reg_rec QM_EPON_RPT_CNT_COUNTER_REG =
{
    "EPON_RPT_CNT_COUNTER",
#if RU_INCLUDE_DESC
    "COUNTER 0..255 Register",
    "Counter - For each of the 32-queues in a batch, this counter stores a 32-bit accumulated and overhead byte counter per queue.\nword0: {accumulated_bytes[31:0]}\nword1: {accumulated_overhead[31:0}\n\nThere are two words per queue starting at queue 0 up to queue 128.\n",
#endif
    32,
    { QM_EPON_RPT_CNT_COUNTER_REG_OFFSET },
    { QM_EPON_RPT_CNT_COUNTER_REG_RAM_CNT, 4 },
    { 0, 0 },
    1892,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_EPON_RPT_CNT_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EPON_RPT_CNT_QUEUE_STATUS, TYPE: Type_QM_TOP_QM_EPON_RPT_CNT_QUEUE_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STATUS_BIT_VECTOR *****/
const ru_field_rec QM_EPON_RPT_CNT_QUEUE_STATUS_STATUS_BIT_VECTOR_FIELD =
{
    "STATUS_BIT_VECTOR",
#if RU_INCLUDE_DESC
    "",
    "Status bit vector - a bit per queue indicates if the queue has been updated.\n",
#endif
    { QM_EPON_RPT_CNT_QUEUE_STATUS_STATUS_BIT_VECTOR_FIELD_MASK },
    { QM_EPON_RPT_CNT_QUEUE_STATUS_STATUS_BIT_VECTOR_FIELD_WIDTH },
    { QM_EPON_RPT_CNT_QUEUE_STATUS_STATUS_BIT_VECTOR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EPON_RPT_CNT_QUEUE_STATUS_FIELDS[] =
{
    &QM_EPON_RPT_CNT_QUEUE_STATUS_STATUS_BIT_VECTOR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EPON_RPT_CNT_QUEUE_STATUS *****/
const ru_reg_rec QM_EPON_RPT_CNT_QUEUE_STATUS_REG =
{
    "EPON_RPT_CNT_QUEUE_STATUS",
#if RU_INCLUDE_DESC
    "QUEUE_STATUS 0..3 Register",
    "Status bit vector - For each of the 32-queues in a batch, this status indicates which queue counter has been updated.\n4*32=128\n",
#endif
    32,
    { QM_EPON_RPT_CNT_QUEUE_STATUS_REG_OFFSET },
    { QM_EPON_RPT_CNT_QUEUE_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1893,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_EPON_RPT_CNT_QUEUE_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_VALID_COUNTER_COUNTER, TYPE: Type_QM_TOP_QM_DQM_VALID_COUNTER_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_DQM_VALID_COUNTER_COUNTER_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_DQM_VALID_COUNTER_COUNTER_DATA_FIELD_MASK },
    { QM_DQM_VALID_COUNTER_COUNTER_DATA_FIELD_WIDTH },
    { QM_DQM_VALID_COUNTER_COUNTER_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_VALID_COUNTER_COUNTER_FIELDS[] =
{
    &QM_DQM_VALID_COUNTER_COUNTER_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_VALID_COUNTER_COUNTER *****/
const ru_reg_rec QM_DQM_VALID_COUNTER_COUNTER_REG =
{
    "DQM_VALID_COUNTER_COUNTER",
#if RU_INCLUDE_DESC
    "COUNTER 0..159 Register",
    "Counter.\nword0:{15`b0,pkt_cnt[16:0]}\n\nIncludes valid PDs pushed and located in the DQM.\ncounts only PDs not bytes.\nFor HW functional use - to be aware of empty/non-empty queues\n\nstarting at queue0 up to last queue.\n",
#endif
    32,
    { QM_DQM_VALID_COUNTER_COUNTER_REG_OFFSET },
    { QM_DQM_VALID_COUNTER_COUNTER_REG_RAM_CNT, 4 },
    { 0, 0 },
    1894,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_VALID_COUNTER_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_TOTAL_VALID_COUNTER_COUNTER, TYPE: Type_QM_TOP_QM_TOTAL_VALID_COUNTER_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_TOTAL_VALID_COUNTER_COUNTER_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_TOTAL_VALID_COUNTER_COUNTER_DATA_FIELD_MASK },
    { QM_TOTAL_VALID_COUNTER_COUNTER_DATA_FIELD_WIDTH },
    { QM_TOTAL_VALID_COUNTER_COUNTER_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_TOTAL_VALID_COUNTER_COUNTER_FIELDS[] =
{
    &QM_TOTAL_VALID_COUNTER_COUNTER_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_TOTAL_VALID_COUNTER_COUNTER *****/
const ru_reg_rec QM_TOTAL_VALID_COUNTER_COUNTER_REG =
{
    "TOTAL_VALID_COUNTER_COUNTER",
#if RU_INCLUDE_DESC
    "COUNTER 0..639 Register",
    "Counter.\nword0:{15b0,pkt_cnt[16:0]}\nword1:{2b0,byte_cnt[29:0]}\nword2:{14b0,res_cnt[17:0]}\nword3: reserved\n\nThere are three words per queue starting at queue0.\n",
#endif
    32,
    { QM_TOTAL_VALID_COUNTER_COUNTER_REG_OFFSET },
    { QM_TOTAL_VALID_COUNTER_COUNTER_REG_RAM_CNT, 4 },
    { 0, 0 },
    1895,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_TOTAL_VALID_COUNTER_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_WRED_PROFILE_COLOR_MIN_THR_0, TYPE: Type_QM_TOP_QM_WRED_PROFILE_COLOR_MIN_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MIN_THR *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MIN_THR_0_MIN_THR_FIELD =
{
    "MIN_THR",
#if RU_INCLUDE_DESC
    "",
    "WRED Color Min Threshold.\nThis field represents the higher 24-bits of the queue occupancy byte threshold.\nbyte_threshold = THR*64.\n",
#endif
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_MIN_THR_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_MIN_THR_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_MIN_THR_FIELD_SHIFT },
    131072,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLW_CTRL_EN *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MIN_THR_0_FLW_CTRL_EN_FIELD =
{
    "FLW_CTRL_EN",
#if RU_INCLUDE_DESC
    "",
    "0 - flow control disable. regular WRED profile\n1 - flow control enable. no WRED drop.\n\nWRED Flow control is enabled/disabled per queue using this bit FLW_CTRL_EN.\nAnd also according to the WRED profile and the color value in the PD.\nWhen the FLW_CTRL_EN register is set (==1), the QM does flow control, only when the byte occupancy counter is above the configured wred_min_thr of color=1.\nAnd doesnt drop packets due to WRED.\n\nWhen the byte occupancy counter is above the configured wred_max_thr, then the QM will drop the packets, even if the WRED profile FLW_CTRL_EN register is set (==1).\n",
#endif
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_FLW_CTRL_EN_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_FLW_CTRL_EN_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_FLW_CTRL_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_WRED_PROFILE_COLOR_MIN_THR_0_FIELDS[] =
{
    &QM_WRED_PROFILE_COLOR_MIN_THR_0_MIN_THR_FIELD,
    &QM_WRED_PROFILE_COLOR_MIN_THR_0_FLW_CTRL_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_WRED_PROFILE_COLOR_MIN_THR_0 *****/
const ru_reg_rec QM_WRED_PROFILE_COLOR_MIN_THR_0_REG =
{
    "WRED_PROFILE_COLOR_MIN_THR_0",
#if RU_INCLUDE_DESC
    "COLOR_MIN_THR 0..1 Register",
    "WRED Color min thresholds\n",
#endif
    32,
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_REG_OFFSET },
    { QM_WRED_PROFILE_COLOR_MIN_THR_0_REG_RAM_CNT, 48 },
    { 0, 0 },
    1896,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_WRED_PROFILE_COLOR_MIN_THR_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_WRED_PROFILE_COLOR_MIN_THR_1, TYPE: Type_QM_TOP_QM_WRED_PROFILE_COLOR_MIN_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MIN_THR *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MIN_THR_1_MIN_THR_FIELD =
{
    "MIN_THR",
#if RU_INCLUDE_DESC
    "",
    "WRED Color Min Threshold.\nThis field represents the higher 24-bits of the queue occupancy byte threshold.\nbyte_threshold = THR*64.\n",
#endif
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_MIN_THR_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_MIN_THR_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_MIN_THR_FIELD_SHIFT },
    131072,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLW_CTRL_EN *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MIN_THR_1_FLW_CTRL_EN_FIELD =
{
    "FLW_CTRL_EN",
#if RU_INCLUDE_DESC
    "",
    "0 - flow control disable. regular WRED profile\n1 - flow control enable. no WRED drop.\n\nWRED Flow control is enabled/disabled per queue using this bit FLW_CTRL_EN.\nAnd also according to the WRED profile and the color value in the PD.\nWhen the FLW_CTRL_EN register is set (==1), the QM does flow control, only when the byte occupancy counter is above the configured wred_min_thr of color=1.\nAnd doesnt drop packets due to WRED.\n\nWhen the byte occupancy counter is above the configured wred_max_thr, then the QM will drop the packets, even if the WRED profile FLW_CTRL_EN register is set (==1).\n",
#endif
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_FLW_CTRL_EN_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_FLW_CTRL_EN_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_FLW_CTRL_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_WRED_PROFILE_COLOR_MIN_THR_1_FIELDS[] =
{
    &QM_WRED_PROFILE_COLOR_MIN_THR_1_MIN_THR_FIELD,
    &QM_WRED_PROFILE_COLOR_MIN_THR_1_FLW_CTRL_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_WRED_PROFILE_COLOR_MIN_THR_1 *****/
const ru_reg_rec QM_WRED_PROFILE_COLOR_MIN_THR_1_REG =
{
    "WRED_PROFILE_COLOR_MIN_THR_1",
#if RU_INCLUDE_DESC
    "COLOR_MIN_THR 0..1 Register",
    "WRED Color min thresholds\n",
#endif
    32,
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_REG_OFFSET },
    { QM_WRED_PROFILE_COLOR_MIN_THR_1_REG_RAM_CNT, 48 },
    { 0, 0 },
    1897,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_WRED_PROFILE_COLOR_MIN_THR_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_WRED_PROFILE_COLOR_MAX_THR_0, TYPE: Type_QM_TOP_QM_WRED_PROFILE_COLOR_MAX_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MAX_THR *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MAX_THR_0_MAX_THR_FIELD =
{
    "MAX_THR",
#if RU_INCLUDE_DESC
    "",
    "WRED Color Max Threshold.\nThis field represents the higher 24-bits of the queue occupancy byte threshold.\nbyte_threshold = THR*64.\n",
#endif
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_MAX_THR_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_MAX_THR_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_MAX_THR_FIELD_SHIFT },
    131072,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FADT_EN *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MAX_THR_0_FADT_EN_FIELD =
{
    "FADT_EN",
#if RU_INCLUDE_DESC
    "",
    "FADT Enable:\ncompact the max_threshold using floating point like representation.\nSo the max threshold config (24 bits) will end up as:\n\nMax_threshold_exponent[2:0] (3b)\nMax_threshold_significand[15:0] (16b)\nadjust_factor[4:0] (5b)\n\n",
#endif
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_FADT_EN_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_FADT_EN_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_FADT_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_WRED_PROFILE_COLOR_MAX_THR_0_FIELDS[] =
{
    &QM_WRED_PROFILE_COLOR_MAX_THR_0_MAX_THR_FIELD,
    &QM_WRED_PROFILE_COLOR_MAX_THR_0_FADT_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_WRED_PROFILE_COLOR_MAX_THR_0 *****/
const ru_reg_rec QM_WRED_PROFILE_COLOR_MAX_THR_0_REG =
{
    "WRED_PROFILE_COLOR_MAX_THR_0",
#if RU_INCLUDE_DESC
    "COLOR_MAX_THR 0..1 Register",
    "WRED Color max thresholds\n",
#endif
    32,
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_REG_OFFSET },
    { QM_WRED_PROFILE_COLOR_MAX_THR_0_REG_RAM_CNT, 48 },
    { 0, 0 },
    1898,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_WRED_PROFILE_COLOR_MAX_THR_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_WRED_PROFILE_COLOR_MAX_THR_1, TYPE: Type_QM_TOP_QM_WRED_PROFILE_COLOR_MAX_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MAX_THR *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MAX_THR_1_MAX_THR_FIELD =
{
    "MAX_THR",
#if RU_INCLUDE_DESC
    "",
    "WRED Color Max Threshold.\nThis field represents the higher 24-bits of the queue occupancy byte threshold.\nbyte_threshold = THR*64.\n",
#endif
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_MAX_THR_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_MAX_THR_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_MAX_THR_FIELD_SHIFT },
    131072,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FADT_EN *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_MAX_THR_1_FADT_EN_FIELD =
{
    "FADT_EN",
#if RU_INCLUDE_DESC
    "",
    "FADT Enable:\ncompact the max_threshold using floating point like representation.\nSo the max threshold config (24 bits) will end up as:\n\nMax_threshold_exponent[2:0] (3b)\nMax_threshold_significand[15:0] (16b)\nadjust_factor[4:0] (5b)\n\n",
#endif
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_FADT_EN_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_FADT_EN_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_FADT_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_WRED_PROFILE_COLOR_MAX_THR_1_FIELDS[] =
{
    &QM_WRED_PROFILE_COLOR_MAX_THR_1_MAX_THR_FIELD,
    &QM_WRED_PROFILE_COLOR_MAX_THR_1_FADT_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_WRED_PROFILE_COLOR_MAX_THR_1 *****/
const ru_reg_rec QM_WRED_PROFILE_COLOR_MAX_THR_1_REG =
{
    "WRED_PROFILE_COLOR_MAX_THR_1",
#if RU_INCLUDE_DESC
    "COLOR_MAX_THR 0..1 Register",
    "WRED Color max thresholds\n",
#endif
    32,
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_REG_OFFSET },
    { QM_WRED_PROFILE_COLOR_MAX_THR_1_REG_RAM_CNT, 48 },
    { 0, 0 },
    1899,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_WRED_PROFILE_COLOR_MAX_THR_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_WRED_PROFILE_COLOR_SLOPE_0, TYPE: Type_QM_TOP_QM_WRED_PROFILE_COLOR_SLOPE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SLOPE_MANTISSA *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_MANTISSA_FIELD =
{
    "SLOPE_MANTISSA",
#if RU_INCLUDE_DESC
    "",
    "WRED Color slope mantissa.\n",
#endif
    { QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_MANTISSA_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_MANTISSA_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_MANTISSA_FIELD_SHIFT },
    255,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SLOPE_EXP *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_EXP_FIELD =
{
    "SLOPE_EXP",
#if RU_INCLUDE_DESC
    "",
    "WRED Color slope exponent.\n",
#endif
    { QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_EXP_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_EXP_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_EXP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_WRED_PROFILE_COLOR_SLOPE_0_FIELDS[] =
{
    &QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_MANTISSA_FIELD,
    &QM_WRED_PROFILE_COLOR_SLOPE_0_SLOPE_EXP_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_WRED_PROFILE_COLOR_SLOPE_0 *****/
const ru_reg_rec QM_WRED_PROFILE_COLOR_SLOPE_0_REG =
{
    "WRED_PROFILE_COLOR_SLOPE_0",
#if RU_INCLUDE_DESC
    "COLOR_SLOPE 0..1 Register",
    "WRED Color slopes\n",
#endif
    32,
    { QM_WRED_PROFILE_COLOR_SLOPE_0_REG_OFFSET },
    { QM_WRED_PROFILE_COLOR_SLOPE_0_REG_RAM_CNT, 48 },
    { 0, 0 },
    1900,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_WRED_PROFILE_COLOR_SLOPE_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_WRED_PROFILE_COLOR_SLOPE_1, TYPE: Type_QM_TOP_QM_WRED_PROFILE_COLOR_SLOPE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SLOPE_MANTISSA *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_MANTISSA_FIELD =
{
    "SLOPE_MANTISSA",
#if RU_INCLUDE_DESC
    "",
    "WRED Color slope mantissa.\n",
#endif
    { QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_MANTISSA_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_MANTISSA_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_MANTISSA_FIELD_SHIFT },
    255,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SLOPE_EXP *****/
const ru_field_rec QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_EXP_FIELD =
{
    "SLOPE_EXP",
#if RU_INCLUDE_DESC
    "",
    "WRED Color slope exponent.\n",
#endif
    { QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_EXP_FIELD_MASK },
    { QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_EXP_FIELD_WIDTH },
    { QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_EXP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_WRED_PROFILE_COLOR_SLOPE_1_FIELDS[] =
{
    &QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_MANTISSA_FIELD,
    &QM_WRED_PROFILE_COLOR_SLOPE_1_SLOPE_EXP_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_WRED_PROFILE_COLOR_SLOPE_1 *****/
const ru_reg_rec QM_WRED_PROFILE_COLOR_SLOPE_1_REG =
{
    "WRED_PROFILE_COLOR_SLOPE_1",
#if RU_INCLUDE_DESC
    "COLOR_SLOPE 0..1 Register",
    "WRED Color slopes\n",
#endif
    32,
    { QM_WRED_PROFILE_COLOR_SLOPE_1_REG_OFFSET },
    { QM_WRED_PROFILE_COLOR_SLOPE_1_REG_RAM_CNT, 48 },
    { 0, 0 },
    1901,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_WRED_PROFILE_COLOR_SLOPE_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QUEUE_CONTEXT_CONTEXT, TYPE: Type_QM_TOP_QM_QUEUE_CONTEXT_CONTEXT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: WRED_PROFILE *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_WRED_PROFILE_FIELD =
{
    "WRED_PROFILE",
#if RU_INCLUDE_DESC
    "",
    "Defines to which WRED Profile this queue belongs to.\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_WRED_PROFILE_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_WRED_PROFILE_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_WRED_PROFILE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: COPY_DEC_PROFILE *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_COPY_DEC_PROFILE_FIELD =
{
    "COPY_DEC_PROFILE",
#if RU_INCLUDE_DESC
    "",
    "Defines to which Copy Decision Profile this queue belongs.\nprofile 3d7 is copy_to_ddr: always copy to DDR\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_COPY_DEC_PROFILE_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_COPY_DEC_PROFILE_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_COPY_DEC_PROFILE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_UG_OR_BUFMNG *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_FPM_UG_OR_BUFMNG_FIELD =
{
    "FPM_UG_OR_BUFMNG",
#if RU_INCLUDE_DESC
    "",
    "Defines to which FPM UG or BUFMNG this queue belongs.\nUse BUFMNG or UG according to the config bit: BUFMNG_EN_OR_UG_CNTR in QM_GLOBAL_CFG.QM_GENERAL_CTRL2\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_FPM_UG_OR_BUFMNG_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_FPM_UG_OR_BUFMNG_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_FPM_UG_OR_BUFMNG_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EXCLUSIVE_PRIORITY *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_EXCLUSIVE_PRIORITY_FIELD =
{
    "EXCLUSIVE_PRIORITY",
#if RU_INCLUDE_DESC
    "",
    "Defines this queue with exclusive priority.\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_EXCLUSIVE_PRIORITY_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_EXCLUSIVE_PRIORITY_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_EXCLUSIVE_PRIORITY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RES_PROFILE *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_RES_PROFILE_FIELD =
{
    "RES_PROFILE",
#if RU_INCLUDE_DESC
    "",
    "FPM reservation profile.\nOnce the QM goes over global FPM reservation threshold.\nQueue with more bytes the defined in the profile will be dropped.\nProfile 0 means no drop due to FPM reservation for the queues with this profile.\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_RES_PROFILE_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_RES_PROFILE_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_RES_PROFILE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMESTAMP_RES_PROFILE *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_TIMESTAMP_RES_PROFILE_FIELD =
{
    "TIMESTAMP_RES_PROFILE",
#if RU_INCLUDE_DESC
    "",
    "Select which profile this queue belongs to. 1 out of 8 resolutions profiles, for 10b out of 32b timestamp resolution in the PD:\n0d = profile0\n1d = profile1\n2d = profile2\n3d = profile3\n4d = ... etc.\n\nIn BCM68660 LotusB0 only MSB [20] is reused as:\nForce tail drop per queue configuration.\nWRED profile to be handled as a tail drop profile, i.e. force the slope to zero.\nUse only 4 AQM TS resolution profiles (not 8).\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_TIMESTAMP_RES_PROFILE_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_TIMESTAMP_RES_PROFILE_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_TIMESTAMP_RES_PROFILE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AGGREGATION_PROFILE *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_PROFILE_FIELD =
{
    "AGGREGATION_PROFILE",
#if RU_INCLUDE_DESC
    "",
    "Select 1 out of 8 aggregation profiles\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_PROFILE_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_PROFILE_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_PROFILE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_COPY_DISABLE *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_DDR_COPY_DISABLE_FIELD =
{
    "DDR_COPY_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Defines this queue never to copy to DDR.\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_DDR_COPY_DISABLE_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_DDR_COPY_DISABLE_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_DDR_COPY_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AGGREGATION_DISABLE *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_DISABLE_FIELD =
{
    "AGGREGATION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Defines this queue never to aggregated PDs.\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_DISABLE_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_DISABLE_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPARE_ROOM_0 *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_0_FIELD =
{
    "SPARE_ROOM_0",
#if RU_INCLUDE_DESC
    "",
    "Select 1 out of 8 headroom and tailroom pairs. if PDs SOP select is set to 1. This profile is chosen.\nValid for BCM68850 Redwood only\n\nIn BCM68660 Lotus only [26] is used as:\nwred_profile_MSB to support 32 wred profiles\n[28:27] are N/A for BCM68660\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_0_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_0_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPARE_ROOM_1 *****/
const ru_field_rec QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_1_FIELD =
{
    "SPARE_ROOM_1",
#if RU_INCLUDE_DESC
    "",
    "Select 1 out of 8 headroom and tailroom pairs. if PDs SOP select is set to 1. This profile is chosen.\n\nIn case of an EPON queue these 3 bits are used as the following parameters for EPON packet overhead calculations:\n802.1AE - bit 29\nSCI - bit 30\nFEC Enable - bit 31\n\nValid for BCM68850 Redwood only\nN/A for BCM68660\n",
#endif
    { QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_1_FIELD_MASK },
    { QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_1_FIELD_WIDTH },
    { QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QUEUE_CONTEXT_CONTEXT_FIELDS[] =
{
    &QM_QUEUE_CONTEXT_CONTEXT_WRED_PROFILE_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_COPY_DEC_PROFILE_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_FPM_UG_OR_BUFMNG_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_EXCLUSIVE_PRIORITY_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_RES_PROFILE_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_TIMESTAMP_RES_PROFILE_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_PROFILE_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_DDR_COPY_DISABLE_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_AGGREGATION_DISABLE_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_0_FIELD,
    &QM_QUEUE_CONTEXT_CONTEXT_SPARE_ROOM_1_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QUEUE_CONTEXT_CONTEXT *****/
const ru_reg_rec QM_QUEUE_CONTEXT_CONTEXT_REG =
{
    "QUEUE_CONTEXT_CONTEXT",
#if RU_INCLUDE_DESC
    "QUEUE_CONTEXT 0..159 Register",
    "This RAM holds all queue attributes.\nwred_profile          3:0\ncopy_profile          6:4\nfpm_ug_or_bufmng      12:7\nexclusive             13\nres_profile           17:14\ntimestamp_res_profile 20:18\naggregation_profile   23:21\nddr_copy_disable      24\naggregation_disable   25\n\nOnly in bcm68660 Lotus:\nwred_profile_MSB      26\n\nOnly in BCM68660 LotusB0 MSB [20] is reused as:\nForce tail drop per queue configuration.\nWRED profile to be handled as a tail drop profile, i.e. force the slope to zero.\nUse only 4 AQM TS resolution profiles (not 8).\n\nOnly in bcm68850 Redwood:\nspare_room_0          28:26\nspare_room_1          31:29\n\nIn case of an EPON queue these 3 bits [31:29] are used as the following parameters for EPON packet overhead calculations:\n802.1AE - bit 29\nSCI - bit 30\nFEC Enable - bit 31\n",
#endif
    32,
    { QM_QUEUE_CONTEXT_CONTEXT_REG_OFFSET },
    { QM_QUEUE_CONTEXT_CONTEXT_REG_RAM_CNT, 4 },
    { 0, 0 },
    1902,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    QM_QUEUE_CONTEXT_CONTEXT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_NUM *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_QUEUE_NUM_FIELD =
{
    "QUEUE_NUM",
#if RU_INCLUDE_DESC
    "",
    "Queue Number\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_QUEUE_NUM_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_QUEUE_NUM_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_QUEUE_NUM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CMD *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_CMD_FIELD =
{
    "CMD",
#if RU_INCLUDE_DESC
    "",
    "Command:\n00 - Nothing\n01 - Write\n10 - Read\n11 - Read No commit (entry not popped)\n\nWill trigger a read/write from the selected RAM\n\nIMPORTANT: Read is for debug purpose only. shouldnt be used during regular QM work on the requested queue (HW pop).\nPopping the same queue both from CPU and HW could cause to race condition which will cause to incorrect data output. It could occur when there is only one entry in the queue which is accessed both from the CPU and the HW.\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_CMD_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_CMD_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_CMD_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DONE *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_DONE_FIELD =
{
    "DONE",
#if RU_INCLUDE_DESC
    "",
    "Indicates that read/write to DQM is done\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_DONE_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_DONE_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ERROR *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_ERROR_FIELD =
{
    "ERROR",
#if RU_INCLUDE_DESC
    "",
    "Indicates that that an error occured (write on full or read on empty)\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_ERROR_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_ERROR_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_ERROR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_QUEUE_NUM_FIELD,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_CMD_FIELD,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_DONE_FIELD,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_ERROR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_CTRL Register",
    "CPU PD Indirect Access Control\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_REG_RAM_CNT, 64 },
    { 0, 0 },
    1903,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_WR_DATA 0..3 Register",
    "CPU PD Indirect Write data to DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_REG_RAM_CNT, 64 },
    { 0, 0 },
    1904,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_WR_DATA 0..3 Register",
    "CPU PD Indirect Write data to DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_REG_RAM_CNT, 64 },
    { 0, 0 },
    1905,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_WR_DATA 0..3 Register",
    "CPU PD Indirect Write data to DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_REG_RAM_CNT, 64 },
    { 0, 0 },
    1906,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_WR_DATA 0..3 Register",
    "CPU PD Indirect Write data to DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_REG_RAM_CNT, 64 },
    { 0, 0 },
    1907,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_RD_DATA 0..3 Register",
    "CPU PD Indirect Read data from DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_REG_RAM_CNT, 64 },
    { 0, 0 },
    1908,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_RD_DATA 0..3 Register",
    "CPU PD Indirect Read data from DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_REG_RAM_CNT, 64 },
    { 0, 0 },
    1909,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_RD_DATA 0..3 Register",
    "CPU PD Indirect Read data from DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_REG_RAM_CNT, 64 },
    { 0, 0 },
    1910,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3, TYPE: Type_QM_TOP_QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nTRIGGERS_HW\n\n",
#endif
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_DATA_FIELD_MASK },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_DATA_FIELD_WIDTH },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_FIELDS[] =
{
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3 *****/
const ru_reg_rec QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_REG =
{
    "CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3",
#if RU_INCLUDE_DESC
    "CPU_PD_INDIRECT_RD_DATA 0..3 Register",
    "CPU PD Indirect Read data from DQM.\nFirst entry represents PD[127:96] and so on until the last entry representing PD[31:0].\n",
#endif
    32,
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_REG_OFFSET },
    { QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_REG_RAM_CNT, 64 },
    { 0, 0 },
    1911,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RUNNER_GRP_RNR_CONFIG, TYPE: Type_QM_TOP_QM_RUNNER_GRP_RNR_CONFIG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RNR_BB_ID *****/
const ru_field_rec QM_RUNNER_GRP_RNR_CONFIG_RNR_BB_ID_FIELD =
{
    "RNR_BB_ID",
#if RU_INCLUDE_DESC
    "",
    "Runner BB ID associated with this configuration.\n",
#endif
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_BB_ID_FIELD_MASK },
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_BB_ID_FIELD_WIDTH },
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_BB_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RNR_TASK *****/
const ru_field_rec QM_RUNNER_GRP_RNR_CONFIG_RNR_TASK_FIELD =
{
    "RNR_TASK",
#if RU_INCLUDE_DESC
    "",
    "Runner Task number to be woken up when the update FIFO is written to.\n",
#endif
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_TASK_FIELD_MASK },
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_TASK_FIELD_WIDTH },
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_TASK_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RNR_ENABLE *****/
const ru_field_rec QM_RUNNER_GRP_RNR_CONFIG_RNR_ENABLE_FIELD =
{
    "RNR_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Enable this runner interface\n",
#endif
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_ENABLE_FIELD_MASK },
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_ENABLE_FIELD_WIDTH },
    { QM_RUNNER_GRP_RNR_CONFIG_RNR_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GSU_BB_ID *****/
const ru_field_rec QM_RUNNER_GRP_RNR_CONFIG_GSU_BB_ID_FIELD =
{
    "GSU_BB_ID",
#if RU_INCLUDE_DESC
    "",
    "GSU BB ID to runner group associated with this configuration.\n",
#endif
    { QM_RUNNER_GRP_RNR_CONFIG_GSU_BB_ID_FIELD_MASK },
    { QM_RUNNER_GRP_RNR_CONFIG_GSU_BB_ID_FIELD_WIDTH },
    { QM_RUNNER_GRP_RNR_CONFIG_GSU_BB_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RUNNER_GRP_RNR_CONFIG_FIELDS[] =
{
    &QM_RUNNER_GRP_RNR_CONFIG_RNR_BB_ID_FIELD,
    &QM_RUNNER_GRP_RNR_CONFIG_RNR_TASK_FIELD,
    &QM_RUNNER_GRP_RNR_CONFIG_RNR_ENABLE_FIELD,
    &QM_RUNNER_GRP_RNR_CONFIG_GSU_BB_ID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RUNNER_GRP_RNR_CONFIG *****/
const ru_reg_rec QM_RUNNER_GRP_RNR_CONFIG_REG =
{
    "RUNNER_GRP_RNR_CONFIG",
#if RU_INCLUDE_DESC
    "RNR_CONFIG Register",
    "Runners Configurations\n",
#endif
    32,
    { QM_RUNNER_GRP_RNR_CONFIG_REG_OFFSET },
    { QM_RUNNER_GRP_RNR_CONFIG_REG_RAM_CNT, 16 },
    { 0, 0 },
    1912,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_RUNNER_GRP_RNR_CONFIG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RUNNER_GRP_QUEUE_CONFIG, TYPE: Type_QM_TOP_QM_RUNNER_GRP_QUEUE_CONFIG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: START_QUEUE *****/
const ru_field_rec QM_RUNNER_GRP_QUEUE_CONFIG_START_QUEUE_FIELD =
{
    "START_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "Indicates the Queue that starts this runner group. Queues belonging to the runner group are defined by the following equation:\nSTART_QUEUE <= runner_queues <= END_QUEUE\n",
#endif
    { QM_RUNNER_GRP_QUEUE_CONFIG_START_QUEUE_FIELD_MASK },
    { QM_RUNNER_GRP_QUEUE_CONFIG_START_QUEUE_FIELD_WIDTH },
    { QM_RUNNER_GRP_QUEUE_CONFIG_START_QUEUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: END_QUEUE *****/
const ru_field_rec QM_RUNNER_GRP_QUEUE_CONFIG_END_QUEUE_FIELD =
{
    "END_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "Indicates the Queue that ends this runner group.\nQueues belonging to the runner group are defined by the following equation:\nSTART_QUEUE <= runner_queues <= END_QUEUE\n",
#endif
    { QM_RUNNER_GRP_QUEUE_CONFIG_END_QUEUE_FIELD_MASK },
    { QM_RUNNER_GRP_QUEUE_CONFIG_END_QUEUE_FIELD_WIDTH },
    { QM_RUNNER_GRP_QUEUE_CONFIG_END_QUEUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RUNNER_GRP_QUEUE_CONFIG_FIELDS[] =
{
    &QM_RUNNER_GRP_QUEUE_CONFIG_START_QUEUE_FIELD,
    &QM_RUNNER_GRP_QUEUE_CONFIG_END_QUEUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RUNNER_GRP_QUEUE_CONFIG *****/
const ru_reg_rec QM_RUNNER_GRP_QUEUE_CONFIG_REG =
{
    "RUNNER_GRP_QUEUE_CONFIG",
#if RU_INCLUDE_DESC
    "QUEUE_CONFIG Register",
    "Consecutive queues which are associated with this runner\n",
#endif
    32,
    { QM_RUNNER_GRP_QUEUE_CONFIG_REG_OFFSET },
    { QM_RUNNER_GRP_QUEUE_CONFIG_REG_RAM_CNT, 16 },
    { 0, 0 },
    1913,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_RUNNER_GRP_QUEUE_CONFIG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RUNNER_GRP_PDFIFO_CONFIG, TYPE: Type_QM_TOP_QM_RUNNER_GRP_PDFIFO_CONFIG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BASE_ADDR *****/
const ru_field_rec QM_RUNNER_GRP_PDFIFO_CONFIG_BASE_ADDR_FIELD =
{
    "BASE_ADDR",
#if RU_INCLUDE_DESC
    "",
    "PD FIFO Base Address. This is an 8-byte address (Byte_addr = BASE_ADDR*8).\n",
#endif
    { QM_RUNNER_GRP_PDFIFO_CONFIG_BASE_ADDR_FIELD_MASK },
    { QM_RUNNER_GRP_PDFIFO_CONFIG_BASE_ADDR_FIELD_WIDTH },
    { QM_RUNNER_GRP_PDFIFO_CONFIG_BASE_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SIZE *****/
const ru_field_rec QM_RUNNER_GRP_PDFIFO_CONFIG_SIZE_FIELD =
{
    "SIZE",
#if RU_INCLUDE_DESC
    "",
    "PD FIFO Size\n0 - 4  entries\n1 - 8  entries\n2 - 16 entries\n3 - 32 entries\n4 - 64 entries\n",
#endif
    { QM_RUNNER_GRP_PDFIFO_CONFIG_SIZE_FIELD_MASK },
    { QM_RUNNER_GRP_PDFIFO_CONFIG_SIZE_FIELD_WIDTH },
    { QM_RUNNER_GRP_PDFIFO_CONFIG_SIZE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RUNNER_GRP_PDFIFO_CONFIG_FIELDS[] =
{
    &QM_RUNNER_GRP_PDFIFO_CONFIG_BASE_ADDR_FIELD,
    &QM_RUNNER_GRP_PDFIFO_CONFIG_SIZE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RUNNER_GRP_PDFIFO_CONFIG *****/
const ru_reg_rec QM_RUNNER_GRP_PDFIFO_CONFIG_REG =
{
    "RUNNER_GRP_PDFIFO_CONFIG",
#if RU_INCLUDE_DESC
    "PDFIFO_CONFIG Register",
    "head of the queue PD FIFO attributes\n",
#endif
    32,
    { QM_RUNNER_GRP_PDFIFO_CONFIG_REG_OFFSET },
    { QM_RUNNER_GRP_PDFIFO_CONFIG_REG_RAM_CNT, 16 },
    { 0, 0 },
    1914,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_RUNNER_GRP_PDFIFO_CONFIG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_RUNNER_GRP_UPDATE_FIFO_CONFIG, TYPE: Type_QM_TOP_QM_RUNNER_GRP_UPDATE_FIFO_CONFIG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BASE_ADDR *****/
const ru_field_rec QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_BASE_ADDR_FIELD =
{
    "BASE_ADDR",
#if RU_INCLUDE_DESC
    "",
    "Update FIFO Base Address. This is an 8-byte address (Byte_addr = BASE_ADDR*8).\n",
#endif
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_BASE_ADDR_FIELD_MASK },
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_BASE_ADDR_FIELD_WIDTH },
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_BASE_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SIZE *****/
const ru_field_rec QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_SIZE_FIELD =
{
    "SIZE",
#if RU_INCLUDE_DESC
    "",
    "Update FIFO Size\n0 - 8 entries\n1 - 16 entries\n2 - 32 entries\n3 - 64 entries\n4 - 128 entries\n5 - 4 entries\n6 - 2 entries\n7 - 1   entry\n",
#endif
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_SIZE_FIELD_MASK },
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_SIZE_FIELD_WIDTH },
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_SIZE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_FIELDS[] =
{
    &QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_BASE_ADDR_FIELD,
    &QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_SIZE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_RUNNER_GRP_UPDATE_FIFO_CONFIG *****/
const ru_reg_rec QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_REG =
{
    "RUNNER_GRP_UPDATE_FIFO_CONFIG",
#if RU_INCLUDE_DESC
    "UPDATE_FIFO_CONFIG Register",
    "Update FIFO attributes\n",
#endif
    32,
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_REG_OFFSET },
    { QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_REG_RAM_CNT, 16 },
    { 0, 0 },
    1915,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QUEUE_QUEUE2GSU, TYPE: Type_QM_TOP_QM_QUEUE_QUEUE2GSU
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU0 *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU0_FIELD =
{
    "Q2GSU0",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of first 128 queues to GSU (0..63)\nRedwood 68850:\nMapping of first 2 queues to GSU (0..23)\nCRDP2 68000:\nMapping of first queue to GSU (0..23)\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU0_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU0_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU0_VLD *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU0_VLD_FIELD =
{
    "Q2GSU0_VLD",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of first 128 queues to GSU(0..63)\nValid bit\nRedwood 68850:\nMapping of first 2 queues to GSU(0..23)\nValid bit\nCRDP2 68000:\nMapping of first queue to GSU (0..23)\nValid bit\n\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU0_VLD_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU0_VLD_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU0_VLD_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU1 *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU1_FIELD =
{
    "Q2GSU1",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of second 128 queues to GSU (0..63)\nRedwood 68850:\nMapping of second 2 queues to GSU (0..23)\nCRDP2 68000:\nMapping of second queue to GSU (0..23)\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU1_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU1_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU1_VLD *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU1_VLD_FIELD =
{
    "Q2GSU1_VLD",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of second 128 queues to GSU(0..63)\nValid bit\nRedwood 68850:\nMapping of second 2 queues to GSU(0..23)\nValid bit\nCRDP2 68000:\nMapping of Second queue to GSU (0..23)\nValid bit\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU1_VLD_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU1_VLD_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU1_VLD_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU2 *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU2_FIELD =
{
    "Q2GSU2",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of third 128 queues to GSU (0..63)\nRedwood 68850:\nMapping of third 2 queues to GSU (0..23)\nCRDP2 68000:\nMapping of third queue to GSU (0..23)\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU2_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU2_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU2_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU2_VLD *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU2_VLD_FIELD =
{
    "Q2GSU2_VLD",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of third 128 queues to GSU(0..63)\nValid bit\nRedwood 68850:\nMapping of third 2 queues to GSU(0..23)\nValid bit\nCRDP2 68000:\nMapping of third queue to GSU (0..23)\nValid bit\n\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU2_VLD_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU2_VLD_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU2_VLD_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU3 *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU3_FIELD =
{
    "Q2GSU3",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of fourth 128 queues to GSU (0..63)\nRedwood 68850:\nMapping of forth 2 queues to GSU (0..23)\nCRDP2 68000:\nMapping of fifirth rst queue to GSU (0..23)\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU3_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU3_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU3_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: Q2GSU3_VLD *****/
const ru_field_rec QM_QUEUE_QUEUE2GSU_Q2GSU3_VLD_FIELD =
{
    "Q2GSU3_VLD",
#if RU_INCLUDE_DESC
    "",
    "Lotus 68660:\nMapping of fourth 128 queues to GSU(0..63)\nValid bit\nRedwood 68850:\nMapping of fourth 2 queues to GSU(0..23)\nValid bit\nCRDP2 68000:\nMapping of forth queue to GSU (0..23)\nValid bit\n",
#endif
    { QM_QUEUE_QUEUE2GSU_Q2GSU3_VLD_FIELD_MASK },
    { QM_QUEUE_QUEUE2GSU_Q2GSU3_VLD_FIELD_WIDTH },
    { QM_QUEUE_QUEUE2GSU_Q2GSU3_VLD_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QUEUE_QUEUE2GSU_FIELDS[] =
{
    &QM_QUEUE_QUEUE2GSU_Q2GSU0_FIELD,
    &QM_QUEUE_QUEUE2GSU_Q2GSU0_VLD_FIELD,
    &QM_QUEUE_QUEUE2GSU_Q2GSU1_FIELD,
    &QM_QUEUE_QUEUE2GSU_Q2GSU1_VLD_FIELD,
    &QM_QUEUE_QUEUE2GSU_Q2GSU2_FIELD,
    &QM_QUEUE_QUEUE2GSU_Q2GSU2_VLD_FIELD,
    &QM_QUEUE_QUEUE2GSU_Q2GSU3_FIELD,
    &QM_QUEUE_QUEUE2GSU_Q2GSU3_VLD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QUEUE_QUEUE2GSU *****/
const ru_reg_rec QM_QUEUE_QUEUE2GSU_REG =
{
    "QUEUE_QUEUE2GSU",
#if RU_INCLUDE_DESC
    "QM_QUEUE_TO_GSU 0..63 Register",
    "QM Queue mapping to GSU\n",
#endif
    32,
    { QM_QUEUE_QUEUE2GSU_REG_OFFSET },
    { QM_QUEUE_QUEUE2GSU_REG_RAM_CNT, 4 },
    { 0, 0 },
    1916,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    QM_QUEUE_QUEUE2GSU_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_POOLS_THR, TYPE: Type_QM_TOP_QM_FPM_POOLS_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_LOWER_THR *****/
const ru_field_rec QM_FPM_POOLS_THR_FPM_LOWER_THR_FIELD =
{
    "FPM_LOWER_THR",
#if RU_INCLUDE_DESC
    "",
    "FPM Lower Threshold.\nWhen working in packet drop mode (FPM_BP_ENABLE=0), Then:\n* If (FPM pool occupancy) <= (FPM_LOWER_THR), then packets in low/high priority are dropped (only exclusive packets are not dropped).\n* If (FPM_LOWER_THR) < (FPM pool occupancy) <= (FPM_HIGHER_THR), then packets in low priority are dropped.\n* If (FPM pool occupancy) > (FPM_HIGHER_THR), then no packets are dropped.\nWhen working in backpressure mode (FPM_BP_ENABLE=1), Then if (FPM pool occupancy) < (FPM_LOWER_THR), then backpressure is applied to re-order (in this case FPM_HIGHER_THR is dont care).\n",
#endif
    { QM_FPM_POOLS_THR_FPM_LOWER_THR_FIELD_MASK },
    { QM_FPM_POOLS_THR_FPM_LOWER_THR_FIELD_WIDTH },
    { QM_FPM_POOLS_THR_FPM_LOWER_THR_FIELD_SHIFT },
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_HIGHER_THR *****/
const ru_field_rec QM_FPM_POOLS_THR_FPM_HIGHER_THR_FIELD =
{
    "FPM_HIGHER_THR",
#if RU_INCLUDE_DESC
    "",
    "FPM Higher Threshold.\nWhen working in packet drop mode (FPM_BP_ENABLE=0), Then:\n* If (FPM pool occupancy) <= (FPM_LOWER_THR), then packets in low/high priority are dropped (only exclusive packets are not dropped).\n* If (FPM_LOWER_THR) < (FPM pool occupancy) <= (FPM_HIGHER_THR), then packets in low priority are dropped.\n* If (FPM pool occupancy) > (FPM_HIGHER_THR), then no packets are dropped.\nWhen working in backpressure mode (FPM_BP_ENABLE=1), Then if (FPM pool occupancy) < (FPM_LOWER_THR), then backpressure is applied to re-order (in this case FPM_HIGHER_THR is dont care).\n",
#endif
    { QM_FPM_POOLS_THR_FPM_HIGHER_THR_FIELD_MASK },
    { QM_FPM_POOLS_THR_FPM_HIGHER_THR_FIELD_WIDTH },
    { QM_FPM_POOLS_THR_FPM_HIGHER_THR_FIELD_SHIFT },
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_POOLS_THR_FIELDS[] =
{
    &QM_FPM_POOLS_THR_FPM_LOWER_THR_FIELD,
    &QM_FPM_POOLS_THR_FPM_HIGHER_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_POOLS_THR *****/
const ru_reg_rec QM_FPM_POOLS_THR_REG =
{
    "FPM_POOLS_THR",
#if RU_INCLUDE_DESC
    "THR Register",
    "Hold 2 thresholds per FPM pool for priority management\n",
#endif
    32,
    { QM_FPM_POOLS_THR_REG_OFFSET },
    { QM_FPM_POOLS_THR_REG_RAM_CNT, 32 },
    { 0, 0 },
    1917,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_FPM_POOLS_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_USR_GRP_LOWER_THR, TYPE: Type_QM_TOP_QM_FPM_USR_GRP_LOWER_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_GRP_LOWER_THR *****/
const ru_field_rec QM_FPM_USR_GRP_LOWER_THR_FPM_GRP_LOWER_THR_FIELD =
{
    "FPM_GRP_LOWER_THR",
#if RU_INCLUDE_DESC
    "",
    "FPM group Lower Threshold.\n* If (FPM User Group Counter) > (FPM_GRP_HIGHER_THR), all packets in this user group are dropped.\n* If (FPM_GRP_MID_THR) < (FPM User Group Counter) <= (FPM_GRP_HIGHER_THR), then packets in low/high priority are dropped (only exclusive packets are not dropped).\n* If (FPM_GRP_LOWER_THR) < (FPM User Group Counter) <= (FPM_GRP_MID_THR), then packets in low priority are dropped.\n* If (FPM User Group Counter) <= (FPM_GRP_LOWER_THR), then no packets are dropped.\n",
#endif
    { QM_FPM_USR_GRP_LOWER_THR_FPM_GRP_LOWER_THR_FIELD_MASK },
    { QM_FPM_USR_GRP_LOWER_THR_FPM_GRP_LOWER_THR_FIELD_WIDTH },
    { QM_FPM_USR_GRP_LOWER_THR_FPM_GRP_LOWER_THR_FIELD_SHIFT },
    65401,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_USR_GRP_LOWER_THR_FIELDS[] =
{
    &QM_FPM_USR_GRP_LOWER_THR_FPM_GRP_LOWER_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_USR_GRP_LOWER_THR *****/
const ru_reg_rec QM_FPM_USR_GRP_LOWER_THR_REG =
{
    "FPM_USR_GRP_LOWER_THR",
#if RU_INCLUDE_DESC
    "LOWER_THR Register",
    "Holds FPM user group lower threshold.\n",
#endif
    32,
    { QM_FPM_USR_GRP_LOWER_THR_REG_OFFSET },
    { QM_FPM_USR_GRP_LOWER_THR_REG_RAM_CNT, 32 },
    { 0, 0 },
    1918,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_USR_GRP_LOWER_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_USR_GRP_MID_THR, TYPE: Type_QM_TOP_QM_FPM_USR_GRP_MID_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_GRP_MID_THR *****/
const ru_field_rec QM_FPM_USR_GRP_MID_THR_FPM_GRP_MID_THR_FIELD =
{
    "FPM_GRP_MID_THR",
#if RU_INCLUDE_DESC
    "",
    "FPM group Lower Threshold.\n* If (FPM User Group Counter) > (FPM_GRP_HIGHER_THR), all packets in this user group are dropped.\n* If (FPM_GRP_MID_THR) < (FPM User Group Counter) <= (FPM_GRP_HIGHER_THR), then packets in low/high priority are dropped (only exclusive packets are not dropped).\n* If (FPM_GRP_LOWER_THR) < (FPM User Group Counter) <= (FPM_GRP_MID_THR), then packets in low priority are dropped.\n* If (FPM User Group Counter) <= (FPM_GRP_LOWER_THR), then no packets are dropped.\n",
#endif
    { QM_FPM_USR_GRP_MID_THR_FPM_GRP_MID_THR_FIELD_MASK },
    { QM_FPM_USR_GRP_MID_THR_FPM_GRP_MID_THR_FIELD_WIDTH },
    { QM_FPM_USR_GRP_MID_THR_FPM_GRP_MID_THR_FIELD_SHIFT },
    65401,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_USR_GRP_MID_THR_FIELDS[] =
{
    &QM_FPM_USR_GRP_MID_THR_FPM_GRP_MID_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_USR_GRP_MID_THR *****/
const ru_reg_rec QM_FPM_USR_GRP_MID_THR_REG =
{
    "FPM_USR_GRP_MID_THR",
#if RU_INCLUDE_DESC
    "MID_THR Register",
    "Holds FPM user group middle threshold.\n*IMPORTANT* if buffer reservations is enabled, the following should be honored:\nHIGHER_THR-MID_THR > 16\n",
#endif
    32,
    { QM_FPM_USR_GRP_MID_THR_REG_OFFSET },
    { QM_FPM_USR_GRP_MID_THR_REG_RAM_CNT, 32 },
    { 0, 0 },
    1919,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_USR_GRP_MID_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_USR_GRP_HIGHER_THR, TYPE: Type_QM_TOP_QM_FPM_USR_GRP_HIGHER_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_GRP_HIGHER_THR *****/
const ru_field_rec QM_FPM_USR_GRP_HIGHER_THR_FPM_GRP_HIGHER_THR_FIELD =
{
    "FPM_GRP_HIGHER_THR",
#if RU_INCLUDE_DESC
    "",
    "FPM group Lower Threshold.\n* If (FPM User Group Counter) > (FPM_GRP_HIGHER_THR), all packets in this user group are dropped.\n* If (FPM_GRP_MID_THR) < (FPM User Group Counter) <= (FPM_GRP_HIGHER_THR), then packets in low/high priority are dropped (only exclusive packets are not dropped).\n* If (FPM_GRP_LOWER_THR) < (FPM User Group Counter) <= (FPM_GRP_MID_THR), then packets in low priority are dropped.\n* If (FPM User Group Counter) <= (FPM_GRP_LOWER_THR), then no packets are dropped.\n",
#endif
    { QM_FPM_USR_GRP_HIGHER_THR_FPM_GRP_HIGHER_THR_FIELD_MASK },
    { QM_FPM_USR_GRP_HIGHER_THR_FPM_GRP_HIGHER_THR_FIELD_WIDTH },
    { QM_FPM_USR_GRP_HIGHER_THR_FPM_GRP_HIGHER_THR_FIELD_SHIFT },
    65535,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_USR_GRP_HIGHER_THR_FIELDS[] =
{
    &QM_FPM_USR_GRP_HIGHER_THR_FPM_GRP_HIGHER_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_USR_GRP_HIGHER_THR *****/
const ru_reg_rec QM_FPM_USR_GRP_HIGHER_THR_REG =
{
    "FPM_USR_GRP_HIGHER_THR",
#if RU_INCLUDE_DESC
    "HIGHER_THR Register",
    "Holds FPM user group higher threshold.\n*IMPORTANT* if buffer reservations is enabled, the following should be honored:\nHIGHER_THR-MID_THR > 16\n",
#endif
    32,
    { QM_FPM_USR_GRP_HIGHER_THR_REG_OFFSET },
    { QM_FPM_USR_GRP_HIGHER_THR_REG_RAM_CNT, 32 },
    { 0, 0 },
    1920,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_USR_GRP_HIGHER_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_USR_GRP_CNT, TYPE: Type_QM_TOP_QM_FPM_USR_GRP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_UG_CNT *****/
const ru_field_rec QM_FPM_USR_GRP_CNT_FPM_UG_CNT_FIELD =
{
    "FPM_UG_CNT",
#if RU_INCLUDE_DESC
    "",
    "FPM user group counter\n",
#endif
    { QM_FPM_USR_GRP_CNT_FPM_UG_CNT_FIELD_MASK },
    { QM_FPM_USR_GRP_CNT_FPM_UG_CNT_FIELD_WIDTH },
    { QM_FPM_USR_GRP_CNT_FPM_UG_CNT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_USR_GRP_CNT_FIELDS[] =
{
    &QM_FPM_USR_GRP_CNT_FPM_UG_CNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_USR_GRP_CNT *****/
const ru_reg_rec QM_FPM_USR_GRP_CNT_REG =
{
    "FPM_USR_GRP_CNT",
#if RU_INCLUDE_DESC
    "CNT Register",
    "FPM user group buffer counter\n",
#endif
    32,
    { QM_FPM_USR_GRP_CNT_REG_OFFSET },
    { QM_FPM_USR_GRP_CNT_REG_RAM_CNT, 32 },
    { 0, 0 },
    1921,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_USR_GRP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DEBUG_SEL, TYPE: Type_QM_TOP_QM_DEBUG_DEBUG_SEL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SELECT *****/
const ru_field_rec QM_DEBUG_SEL_SELECT_FIELD =
{
    "SELECT",
#if RU_INCLUDE_DESC
    "",
    "Controls Debug bus select:\n\n5h1:  qm_dbg_bus = qm_bb_input_dbg_bus;\n5h2:  qm_dbg_bus = qm_bb_output_dbg_bus;\n5h3:  qm_dbg_bus = qm_cm_dbg_bus;\n5h4:  qm_dbg_bus = qm_ddr_write_dbg_bus; - NA for Lotus\n5h5:  qm_dbg_bus = qm_counters_dbg_bus;\n5h6:  qm_dbg_bus = qm_cpu_if_dbg_bus; - NA for Lotus\n5h7:  qm_dbg_bus = qm_dqm_push_dbg_bus; - NA for Lotus\n5h8:  qm_dbg_bus = qm_egress_dbg_bus;\n5h9:  qm_dbg_bus = qm_fpm_prefetch_dbg_bus;\n5ha:  qm_dbg_bus = qm_ingress_dbg_bus;\n5hb:  qm_dbg_bus = qm_rmt_fifos_dbg_bus;\n5hc:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_0};\n5hd:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_1};\n5he:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_2};\n5hf:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_3};\n5h10: qm_dbg_bus = {8b0,qm_esbpm_if_debug_4};\n5h11: qm_dbg_bus = dqm_debug;\n5h17: qm_dbg_bus = {8b0,dqm_diag_r}; - NA for Lotus\n",
#endif
    { QM_DEBUG_SEL_SELECT_FIELD_MASK },
    { QM_DEBUG_SEL_SELECT_FIELD_WIDTH },
    { QM_DEBUG_SEL_SELECT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE *****/
const ru_field_rec QM_DEBUG_SEL_ENABLE_FIELD =
{
    "ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Enable register controlled debug select\n",
#endif
    { QM_DEBUG_SEL_ENABLE_FIELD_MASK },
    { QM_DEBUG_SEL_ENABLE_FIELD_WIDTH },
    { QM_DEBUG_SEL_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DEBUG_SEL_FIELDS[] =
{
    &QM_DEBUG_SEL_SELECT_FIELD,
    &QM_DEBUG_SEL_ENABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DEBUG_SEL *****/
const ru_reg_rec QM_DEBUG_SEL_REG =
{
    "DEBUG_SEL",
#if RU_INCLUDE_DESC
    "DEBUG_SEL Register",
    "Controls Debug bus select:\n\n5h1:  qm_dbg_bus = qm_bb_input_dbg_bus;\n5h2:  qm_dbg_bus = qm_bb_output_dbg_bus;\n5h3:  qm_dbg_bus = qm_cm_dbg_bus;\n5h4:  qm_dbg_bus = qm_ddr_write_dbg_bus; - NA for Lotus\n5h5:  qm_dbg_bus = qm_counters_dbg_bus;\n5h6:  qm_dbg_bus = qm_cpu_if_dbg_bus; - NA for Lotus\n5h7:  qm_dbg_bus = qm_dqm_push_dbg_bus; - NA for Lotus\n5h8:  qm_dbg_bus = qm_egress_dbg_bus;\n5h9:  qm_dbg_bus = qm_fpm_prefetch_dbg_bus;\n5ha:  qm_dbg_bus = qm_ingress_dbg_bus;\n5hb:  qm_dbg_bus = qm_rmt_fifos_dbg_bus;\n5hc:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_0};\n5hd:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_1};\n5he:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_2};\n5hf:  qm_dbg_bus = {8b0,qm_esbpm_if_debug_3};\n5h10: qm_dbg_bus = {8b0,qm_esbpm_if_debug_4};\n5h11: qm_dbg_bus = dqm_debug;\n5h17: qm_dbg_bus = {8b0,dqm_diag_r}; - NA for Lotus\n",
#endif
    32,
    { QM_DEBUG_SEL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1922,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_DEBUG_SEL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DEBUG_BUS_LSB, TYPE: Type_QM_TOP_QM_DEBUG_DEBUG_BUS_LSB
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_DEBUG_BUS_LSB_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nCHANGED_BY_HW\n\n",
#endif
    { QM_DEBUG_BUS_LSB_DATA_FIELD_MASK },
    { QM_DEBUG_BUS_LSB_DATA_FIELD_WIDTH },
    { QM_DEBUG_BUS_LSB_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DEBUG_BUS_LSB_FIELDS[] =
{
    &QM_DEBUG_BUS_LSB_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DEBUG_BUS_LSB *****/
const ru_reg_rec QM_DEBUG_BUS_LSB_REG =
{
    "DEBUG_BUS_LSB",
#if RU_INCLUDE_DESC
    "DEBUG_BUS_LSB Register",
    "Debug Bus sampling\n",
#endif
    32,
    { QM_DEBUG_BUS_LSB_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1923,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DEBUG_BUS_LSB_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DEBUG_BUS_MSB, TYPE: Type_QM_TOP_QM_DEBUG_DEBUG_BUS_MSB
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_DEBUG_BUS_MSB_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\nCHANGED_BY_HW\n\n",
#endif
    { QM_DEBUG_BUS_MSB_DATA_FIELD_MASK },
    { QM_DEBUG_BUS_MSB_DATA_FIELD_WIDTH },
    { QM_DEBUG_BUS_MSB_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DEBUG_BUS_MSB_FIELDS[] =
{
    &QM_DEBUG_BUS_MSB_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DEBUG_BUS_MSB *****/
const ru_reg_rec QM_DEBUG_BUS_MSB_REG =
{
    "DEBUG_BUS_MSB",
#if RU_INCLUDE_DESC
    "DEBUG_BUS_MSB Register",
    "Debug Bus sampling\n",
#endif
    32,
    { QM_DEBUG_BUS_MSB_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1924,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DEBUG_BUS_MSB_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_SPARE_CONFIG, TYPE: Type_QM_TOP_QM_DEBUG_QM_SPARE_CONFIG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_QM_SPARE_CONFIG_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\n",
#endif
    { QM_QM_SPARE_CONFIG_DATA_FIELD_MASK },
    { QM_QM_SPARE_CONFIG_DATA_FIELD_WIDTH },
    { QM_QM_SPARE_CONFIG_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_SPARE_CONFIG_FIELDS[] =
{
    &QM_QM_SPARE_CONFIG_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_SPARE_CONFIG *****/
const ru_reg_rec QM_QM_SPARE_CONFIG_REG =
{
    "QM_SPARE_CONFIG",
#if RU_INCLUDE_DESC
    "QM_SPARE_CONFIG Register",
    "Spare configuration for ECO purposes\n",
#endif
    32,
    { QM_QM_SPARE_CONFIG_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1925,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_SPARE_CONFIG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GOOD_LVL1_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GOOD_LVL1_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GOOD_LVL1_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GOOD_LVL1_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_GOOD_LVL1_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_GOOD_LVL1_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GOOD_LVL1_PKTS_CNT_FIELDS[] =
{
    &QM_GOOD_LVL1_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GOOD_LVL1_PKTS_CNT *****/
const ru_reg_rec QM_GOOD_LVL1_PKTS_CNT_REG =
{
    "GOOD_LVL1_PKTS_CNT",
#if RU_INCLUDE_DESC
    "GOOD_LVL1_PKTS_CNT Register",
    "Counts the total number of non-dropped and non-reprocessing packets from all queues\n",
#endif
    32,
    { QM_GOOD_LVL1_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1926,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GOOD_LVL1_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GOOD_LVL1_BYTES_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GOOD_LVL1_BYTES_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GOOD_LVL1_BYTES_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GOOD_LVL1_BYTES_CNT_COUNTER_FIELD_MASK },
    { QM_GOOD_LVL1_BYTES_CNT_COUNTER_FIELD_WIDTH },
    { QM_GOOD_LVL1_BYTES_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GOOD_LVL1_BYTES_CNT_FIELDS[] =
{
    &QM_GOOD_LVL1_BYTES_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GOOD_LVL1_BYTES_CNT *****/
const ru_reg_rec QM_GOOD_LVL1_BYTES_CNT_REG =
{
    "GOOD_LVL1_BYTES_CNT",
#if RU_INCLUDE_DESC
    "GOOD_LVL1_BYTES_CNT Register",
    "Counts the total number of non-dropped and non-reprocessing bytes from all queues\n",
#endif
    32,
    { QM_GOOD_LVL1_BYTES_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1927,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GOOD_LVL1_BYTES_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GOOD_LVL2_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GOOD_LVL2_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GOOD_LVL2_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GOOD_LVL2_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_GOOD_LVL2_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_GOOD_LVL2_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GOOD_LVL2_PKTS_CNT_FIELDS[] =
{
    &QM_GOOD_LVL2_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GOOD_LVL2_PKTS_CNT *****/
const ru_reg_rec QM_GOOD_LVL2_PKTS_CNT_REG =
{
    "GOOD_LVL2_PKTS_CNT",
#if RU_INCLUDE_DESC
    "GOOD_LVL2_PKTS_CNT Register",
    "N/A for CRDP in 68660A0\nCounts the total number of non-dropped and reprocessing packets from all queues\n",
#endif
    32,
    { QM_GOOD_LVL2_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1928,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GOOD_LVL2_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GOOD_LVL2_BYTES_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GOOD_LVL2_BYTES_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GOOD_LVL2_BYTES_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GOOD_LVL2_BYTES_CNT_COUNTER_FIELD_MASK },
    { QM_GOOD_LVL2_BYTES_CNT_COUNTER_FIELD_WIDTH },
    { QM_GOOD_LVL2_BYTES_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GOOD_LVL2_BYTES_CNT_FIELDS[] =
{
    &QM_GOOD_LVL2_BYTES_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GOOD_LVL2_BYTES_CNT *****/
const ru_reg_rec QM_GOOD_LVL2_BYTES_CNT_REG =
{
    "GOOD_LVL2_BYTES_CNT",
#if RU_INCLUDE_DESC
    "GOOD_LVL2_BYTES_CNT Register",
    "N/A for CRDP in 68660A0\nCounts the total number of non-dropped and reprocessing bytes from all queues\n",
#endif
    32,
    { QM_GOOD_LVL2_BYTES_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1929,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GOOD_LVL2_BYTES_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_COPIED_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_COPIED_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_COPIED_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_COPIED_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_COPIED_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_COPIED_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_COPIED_PKTS_CNT_FIELDS[] =
{
    &QM_COPIED_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_COPIED_PKTS_CNT *****/
const ru_reg_rec QM_COPIED_PKTS_CNT_REG =
{
    "COPIED_PKTS_CNT",
#if RU_INCLUDE_DESC
    "COPIED_PKTS_CNT Register",
    "Counts the total number of copied packets to the DDR from all queues\n",
#endif
    32,
    { QM_COPIED_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1930,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_COPIED_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_COPIED_BYTES_CNT, TYPE: Type_QM_TOP_QM_DEBUG_COPIED_BYTES_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_COPIED_BYTES_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_COPIED_BYTES_CNT_COUNTER_FIELD_MASK },
    { QM_COPIED_BYTES_CNT_COUNTER_FIELD_WIDTH },
    { QM_COPIED_BYTES_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_COPIED_BYTES_CNT_FIELDS[] =
{
    &QM_COPIED_BYTES_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_COPIED_BYTES_CNT *****/
const ru_reg_rec QM_COPIED_BYTES_CNT_REG =
{
    "COPIED_BYTES_CNT",
#if RU_INCLUDE_DESC
    "COPIED_BYTES_CNT Register",
    "Counts the total number of copied bytes to the DDR from all queues\n",
#endif
    32,
    { QM_COPIED_BYTES_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1931,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_COPIED_BYTES_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGG_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_AGG_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_AGG_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_AGG_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_AGG_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_AGG_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGG_PKTS_CNT_FIELDS[] =
{
    &QM_AGG_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGG_PKTS_CNT *****/
const ru_reg_rec QM_AGG_PKTS_CNT_REG =
{
    "AGG_PKTS_CNT",
#if RU_INCLUDE_DESC
    "AGG_PKTS_CNT Register",
    "Counts the total number of aggregated packets from all queues\n",
#endif
    32,
    { QM_AGG_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1932,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGG_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGG_BYTES_CNT, TYPE: Type_QM_TOP_QM_DEBUG_AGG_BYTES_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_AGG_BYTES_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_AGG_BYTES_CNT_COUNTER_FIELD_MASK },
    { QM_AGG_BYTES_CNT_COUNTER_FIELD_WIDTH },
    { QM_AGG_BYTES_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGG_BYTES_CNT_FIELDS[] =
{
    &QM_AGG_BYTES_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGG_BYTES_CNT *****/
const ru_reg_rec QM_AGG_BYTES_CNT_REG =
{
    "AGG_BYTES_CNT",
#if RU_INCLUDE_DESC
    "AGG_BYTES_CNT Register",
    "Counts the total number of aggregated bytes from all queues\n",
#endif
    32,
    { QM_AGG_BYTES_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1933,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGG_BYTES_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGG_1_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_AGG_1_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_AGG_1_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_AGG_1_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_AGG_1_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_AGG_1_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGG_1_PKTS_CNT_FIELDS[] =
{
    &QM_AGG_1_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGG_1_PKTS_CNT *****/
const ru_reg_rec QM_AGG_1_PKTS_CNT_REG =
{
    "AGG_1_PKTS_CNT",
#if RU_INCLUDE_DESC
    "AGG_1_PKTS_CNT Register",
    "Counts the total number of packets aggregated in a 1-packet PD from all queues\n",
#endif
    32,
    { QM_AGG_1_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1934,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGG_1_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGG_2_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_AGG_2_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_AGG_2_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_AGG_2_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_AGG_2_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_AGG_2_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGG_2_PKTS_CNT_FIELDS[] =
{
    &QM_AGG_2_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGG_2_PKTS_CNT *****/
const ru_reg_rec QM_AGG_2_PKTS_CNT_REG =
{
    "AGG_2_PKTS_CNT",
#if RU_INCLUDE_DESC
    "AGG_2_PKTS_CNT Register",
    "Counts the total number of packets aggregated in a 2-packet PD from all queues\n",
#endif
    32,
    { QM_AGG_2_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1935,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGG_2_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGG_3_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_AGG_3_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_AGG_3_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_AGG_3_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_AGG_3_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_AGG_3_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGG_3_PKTS_CNT_FIELDS[] =
{
    &QM_AGG_3_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGG_3_PKTS_CNT *****/
const ru_reg_rec QM_AGG_3_PKTS_CNT_REG =
{
    "AGG_3_PKTS_CNT",
#if RU_INCLUDE_DESC
    "AGG_3_PKTS_CNT Register",
    "Counts the total number of packets aggregated in a 3-packet PD from all queues\n",
#endif
    32,
    { QM_AGG_3_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1936,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGG_3_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGG_4_PKTS_CNT, TYPE: Type_QM_TOP_QM_DEBUG_AGG_4_PKTS_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_AGG_4_PKTS_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_AGG_4_PKTS_CNT_COUNTER_FIELD_MASK },
    { QM_AGG_4_PKTS_CNT_COUNTER_FIELD_WIDTH },
    { QM_AGG_4_PKTS_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGG_4_PKTS_CNT_FIELDS[] =
{
    &QM_AGG_4_PKTS_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGG_4_PKTS_CNT *****/
const ru_reg_rec QM_AGG_4_PKTS_CNT_REG =
{
    "AGG_4_PKTS_CNT",
#if RU_INCLUDE_DESC
    "AGG_4_PKTS_CNT Register",
    "Counts the total number of packets aggregated in a 4 or more packet PD from all queues\n",
#endif
    32,
    { QM_AGG_4_PKTS_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1937,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGG_4_PKTS_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_WRED_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_WRED_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_WRED_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_WRED_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_WRED_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_WRED_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_WRED_DROP_CNT_FIELDS[] =
{
    &QM_WRED_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_WRED_DROP_CNT *****/
const ru_reg_rec QM_WRED_DROP_CNT_REG =
{
    "WRED_DROP_CNT",
#if RU_INCLUDE_DESC
    "WRED_DROP_CNT Register",
    "Counts the total number of packets dropped from all queues due to WRED\n",
#endif
    32,
    { QM_WRED_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1938,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_WRED_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_CONGESTION_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_FPM_CONGESTION_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_FPM_CONGESTION_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_FPM_CONGESTION_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_FPM_CONGESTION_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_FPM_CONGESTION_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_CONGESTION_DROP_CNT_FIELDS[] =
{
    &QM_FPM_CONGESTION_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_CONGESTION_DROP_CNT *****/
const ru_reg_rec QM_FPM_CONGESTION_DROP_CNT_REG =
{
    "FPM_CONGESTION_DROP_CNT",
#if RU_INCLUDE_DESC
    "FPM_CONGESTION_DROP_CNT Register",
    "Counts the total number of packets dropped from all queues due to FPM congestion indication\n",
#endif
    32,
    { QM_FPM_CONGESTION_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1939,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_CONGESTION_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_DDR_WRPD_FIFO_CONGESTION_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_FIELDS[] =
{
    &QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT *****/
const ru_reg_rec QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_REG =
{
    "DDR_WRPD_FIFO_CONGESTION_DROP_CNT",
#if RU_INCLUDE_DESC
    "DDR_WRPD_FIFO_CONGESTION_DROP_CNT Register",
    "Counts the total number of packets dropped from all queues due to DDR (aka Mixed Queue) WRPD fifo congestion indication\n",
#endif
    32,
    { QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1940,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DDR_PD_CONGESTION_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_DDR_PD_CONGESTION_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_DDR_PD_CONGESTION_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_DDR_PD_CONGESTION_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_DDR_PD_CONGESTION_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_DDR_PD_CONGESTION_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DDR_PD_CONGESTION_DROP_CNT_FIELDS[] =
{
    &QM_DDR_PD_CONGESTION_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DDR_PD_CONGESTION_DROP_CNT *****/
const ru_reg_rec QM_DDR_PD_CONGESTION_DROP_CNT_REG =
{
    "DDR_PD_CONGESTION_DROP_CNT",
#if RU_INCLUDE_DESC
    "DDR_PD_CONGESTION_DROP_CNT Register",
    "N/A for CRDP\nCounts the total number of packets dropped from all queues due to DDR PD congestion\n",
#endif
    32,
    { QM_DDR_PD_CONGESTION_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1941,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DDR_PD_CONGESTION_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DDR_BYTE_CONGESTION_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_DDR_BYTE_CONGESTION_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_DDR_BYTE_CONGESTION_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_DDR_BYTE_CONGESTION_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_DDR_BYTE_CONGESTION_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_DDR_BYTE_CONGESTION_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DDR_BYTE_CONGESTION_DROP_CNT_FIELDS[] =
{
    &QM_DDR_BYTE_CONGESTION_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DDR_BYTE_CONGESTION_DROP_CNT *****/
const ru_reg_rec QM_DDR_BYTE_CONGESTION_DROP_CNT_REG =
{
    "DDR_BYTE_CONGESTION_DROP_CNT",
#if RU_INCLUDE_DESC
    "DDR_BYTE_CONGESTION_DROP_CNT Register",
    "N/A for CRDP\nCounts the total number of packets dropped from all queues due to DDR byte congestion (number of bytes waiting to be copied exceeded the thresholds)\n",
#endif
    32,
    { QM_DDR_BYTE_CONGESTION_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1942,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DDR_BYTE_CONGESTION_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_PD_CONGESTION_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_QM_PD_CONGESTION_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_QM_PD_CONGESTION_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_QM_PD_CONGESTION_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_QM_PD_CONGESTION_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_QM_PD_CONGESTION_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_PD_CONGESTION_DROP_CNT_FIELDS[] =
{
    &QM_QM_PD_CONGESTION_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_PD_CONGESTION_DROP_CNT *****/
const ru_reg_rec QM_QM_PD_CONGESTION_DROP_CNT_REG =
{
    "QM_PD_CONGESTION_DROP_CNT",
#if RU_INCLUDE_DESC
    "QM_PD_CONGESTION_DROP_CNT Register",
    "Counts the total number of packets dropped from all queues due to QM PD congestion (this value is limited by the DQM)\n",
#endif
    32,
    { QM_QM_PD_CONGESTION_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1943,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_PD_CONGESTION_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_PREFETCH_FIFO0_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_FPM_PREFETCH_FIFO0_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO0_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_FPM_PREFETCH_FIFO0_STATUS_USED_WORDS_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO0_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO0_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO0_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_FPM_PREFETCH_FIFO0_STATUS_EMPTY_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO0_STATUS_EMPTY_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO0_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO0_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_FPM_PREFETCH_FIFO0_STATUS_FULL_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO0_STATUS_FULL_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO0_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_PREFETCH_FIFO0_STATUS_FIELDS[] =
{
    &QM_FPM_PREFETCH_FIFO0_STATUS_USED_WORDS_FIELD,
    &QM_FPM_PREFETCH_FIFO0_STATUS_EMPTY_FIELD,
    &QM_FPM_PREFETCH_FIFO0_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_PREFETCH_FIFO0_STATUS *****/
const ru_reg_rec QM_FPM_PREFETCH_FIFO0_STATUS_REG =
{
    "FPM_PREFETCH_FIFO0_STATUS",
#if RU_INCLUDE_DESC
    "FPM_PREFETCH_FIFO0_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_FPM_PREFETCH_FIFO0_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1944,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_FPM_PREFETCH_FIFO0_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_PREFETCH_FIFO1_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_FPM_PREFETCH_FIFO1_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO1_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_FPM_PREFETCH_FIFO1_STATUS_USED_WORDS_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO1_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO1_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO1_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_FPM_PREFETCH_FIFO1_STATUS_EMPTY_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO1_STATUS_EMPTY_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO1_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO1_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_FPM_PREFETCH_FIFO1_STATUS_FULL_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO1_STATUS_FULL_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO1_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_PREFETCH_FIFO1_STATUS_FIELDS[] =
{
    &QM_FPM_PREFETCH_FIFO1_STATUS_USED_WORDS_FIELD,
    &QM_FPM_PREFETCH_FIFO1_STATUS_EMPTY_FIELD,
    &QM_FPM_PREFETCH_FIFO1_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_PREFETCH_FIFO1_STATUS *****/
const ru_reg_rec QM_FPM_PREFETCH_FIFO1_STATUS_REG =
{
    "FPM_PREFETCH_FIFO1_STATUS",
#if RU_INCLUDE_DESC
    "FPM_PREFETCH_FIFO1_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_FPM_PREFETCH_FIFO1_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1945,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_FPM_PREFETCH_FIFO1_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_PREFETCH_FIFO2_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_FPM_PREFETCH_FIFO2_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO2_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_FPM_PREFETCH_FIFO2_STATUS_USED_WORDS_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO2_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO2_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO2_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_FPM_PREFETCH_FIFO2_STATUS_EMPTY_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO2_STATUS_EMPTY_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO2_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO2_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_FPM_PREFETCH_FIFO2_STATUS_FULL_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO2_STATUS_FULL_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO2_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_PREFETCH_FIFO2_STATUS_FIELDS[] =
{
    &QM_FPM_PREFETCH_FIFO2_STATUS_USED_WORDS_FIELD,
    &QM_FPM_PREFETCH_FIFO2_STATUS_EMPTY_FIELD,
    &QM_FPM_PREFETCH_FIFO2_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_PREFETCH_FIFO2_STATUS *****/
const ru_reg_rec QM_FPM_PREFETCH_FIFO2_STATUS_REG =
{
    "FPM_PREFETCH_FIFO2_STATUS",
#if RU_INCLUDE_DESC
    "FPM_PREFETCH_FIFO2_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_FPM_PREFETCH_FIFO2_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1946,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_FPM_PREFETCH_FIFO2_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_PREFETCH_FIFO3_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_FPM_PREFETCH_FIFO3_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO3_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_FPM_PREFETCH_FIFO3_STATUS_USED_WORDS_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO3_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO3_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO3_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_FPM_PREFETCH_FIFO3_STATUS_EMPTY_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO3_STATUS_EMPTY_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO3_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_FPM_PREFETCH_FIFO3_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_FPM_PREFETCH_FIFO3_STATUS_FULL_FIELD_MASK },
    { QM_FPM_PREFETCH_FIFO3_STATUS_FULL_FIELD_WIDTH },
    { QM_FPM_PREFETCH_FIFO3_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_PREFETCH_FIFO3_STATUS_FIELDS[] =
{
    &QM_FPM_PREFETCH_FIFO3_STATUS_USED_WORDS_FIELD,
    &QM_FPM_PREFETCH_FIFO3_STATUS_EMPTY_FIELD,
    &QM_FPM_PREFETCH_FIFO3_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_PREFETCH_FIFO3_STATUS *****/
const ru_reg_rec QM_FPM_PREFETCH_FIFO3_STATUS_REG =
{
    "FPM_PREFETCH_FIFO3_STATUS",
#if RU_INCLUDE_DESC
    "FPM_PREFETCH_FIFO3_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_FPM_PREFETCH_FIFO3_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1947,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_FPM_PREFETCH_FIFO3_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_NORMAL_RMT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_NORMAL_RMT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_NORMAL_RMT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_NORMAL_RMT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_NORMAL_RMT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_NORMAL_RMT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_NORMAL_RMT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_NORMAL_RMT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_NORMAL_RMT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_NORMAL_RMT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_NORMAL_RMT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_NORMAL_RMT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_NORMAL_RMT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_NORMAL_RMT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_NORMAL_RMT_FIFO_STATUS_FIELDS[] =
{
    &QM_NORMAL_RMT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_NORMAL_RMT_FIFO_STATUS_EMPTY_FIELD,
    &QM_NORMAL_RMT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_NORMAL_RMT_FIFO_STATUS *****/
const ru_reg_rec QM_NORMAL_RMT_FIFO_STATUS_REG =
{
    "NORMAL_RMT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "NORMAL_RMT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_NORMAL_RMT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1948,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_NORMAL_RMT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_NON_DELAYED_RMT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_NON_DELAYED_RMT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_NON_DELAYED_RMT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_NON_DELAYED_RMT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_NON_DELAYED_RMT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_NON_DELAYED_RMT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_NON_DELAYED_RMT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_NON_DELAYED_RMT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_NON_DELAYED_RMT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_NON_DELAYED_RMT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_NON_DELAYED_RMT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_NON_DELAYED_RMT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_NON_DELAYED_RMT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_NON_DELAYED_RMT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_NON_DELAYED_RMT_FIFO_STATUS_FIELDS[] =
{
    &QM_NON_DELAYED_RMT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_NON_DELAYED_RMT_FIFO_STATUS_EMPTY_FIELD,
    &QM_NON_DELAYED_RMT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_NON_DELAYED_RMT_FIFO_STATUS *****/
const ru_reg_rec QM_NON_DELAYED_RMT_FIFO_STATUS_REG =
{
    "NON_DELAYED_RMT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "NON_DELAYED_RMT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_NON_DELAYED_RMT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1949,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_NON_DELAYED_RMT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_NON_DELAYED_OUT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_NON_DELAYED_OUT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_NON_DELAYED_OUT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_NON_DELAYED_OUT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_NON_DELAYED_OUT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_NON_DELAYED_OUT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_NON_DELAYED_OUT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_NON_DELAYED_OUT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_NON_DELAYED_OUT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_NON_DELAYED_OUT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_NON_DELAYED_OUT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_NON_DELAYED_OUT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_NON_DELAYED_OUT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_NON_DELAYED_OUT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_NON_DELAYED_OUT_FIFO_STATUS_FIELDS[] =
{
    &QM_NON_DELAYED_OUT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_NON_DELAYED_OUT_FIFO_STATUS_EMPTY_FIELD,
    &QM_NON_DELAYED_OUT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_NON_DELAYED_OUT_FIFO_STATUS *****/
const ru_reg_rec QM_NON_DELAYED_OUT_FIFO_STATUS_REG =
{
    "NON_DELAYED_OUT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "NON_DELAYED_OUT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_NON_DELAYED_OUT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1950,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_NON_DELAYED_OUT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_PRE_CM_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_PRE_CM_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_PRE_CM_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_PRE_CM_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_PRE_CM_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_PRE_CM_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_PRE_CM_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_PRE_CM_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_PRE_CM_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_PRE_CM_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_PRE_CM_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_PRE_CM_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_PRE_CM_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_PRE_CM_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_PRE_CM_FIFO_STATUS_FIELDS[] =
{
    &QM_PRE_CM_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_PRE_CM_FIFO_STATUS_EMPTY_FIELD,
    &QM_PRE_CM_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_PRE_CM_FIFO_STATUS *****/
const ru_reg_rec QM_PRE_CM_FIFO_STATUS_REG =
{
    "PRE_CM_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "PRE_CM_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_PRE_CM_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1951,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_PRE_CM_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_RD_PD_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_RD_PD_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_RD_PD_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_RD_PD_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_RD_PD_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_RD_PD_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_RD_PD_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_RD_PD_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_RD_PD_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_RD_PD_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_RD_PD_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_RD_PD_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_RD_PD_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_RD_PD_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_RD_PD_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_RD_PD_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_RD_PD_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_RD_PD_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_RD_PD_FIFO_STATUS *****/
const ru_reg_rec QM_CM_RD_PD_FIFO_STATUS_REG =
{
    "CM_RD_PD_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_RD_PD_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_RD_PD_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1952,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_RD_PD_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_WR_PD_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_WR_PD_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_WR_PD_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_WR_PD_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_WR_PD_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_WR_PD_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_WR_PD_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_WR_PD_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_WR_PD_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_WR_PD_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_WR_PD_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_WR_PD_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_WR_PD_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_WR_PD_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_WR_PD_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_WR_PD_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_WR_PD_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_WR_PD_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_WR_PD_FIFO_STATUS *****/
const ru_reg_rec QM_CM_WR_PD_FIFO_STATUS_REG =
{
    "CM_WR_PD_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_WR_PD_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_WR_PD_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1953,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_WR_PD_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_COMMON_INPUT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_COMMON_INPUT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_COMMON_INPUT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_COMMON_INPUT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_COMMON_INPUT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_COMMON_INPUT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_COMMON_INPUT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_COMMON_INPUT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_COMMON_INPUT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_COMMON_INPUT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_COMMON_INPUT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_COMMON_INPUT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_COMMON_INPUT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_COMMON_INPUT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_COMMON_INPUT_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_COMMON_INPUT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_COMMON_INPUT_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_COMMON_INPUT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_COMMON_INPUT_FIFO_STATUS *****/
const ru_reg_rec QM_CM_COMMON_INPUT_FIFO_STATUS_REG =
{
    "CM_COMMON_INPUT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_COMMON_INPUT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_COMMON_INPUT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1954,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_COMMON_INPUT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB0_OUTPUT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_BB0_OUTPUT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_BB0_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_BB0_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_BB0_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_BB0_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_BB0_OUTPUT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_BB0_OUTPUT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_BB0_OUTPUT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_BB0_OUTPUT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_BB0_OUTPUT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_BB0_OUTPUT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_BB0_OUTPUT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_BB0_OUTPUT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB0_OUTPUT_FIFO_STATUS_FIELDS[] =
{
    &QM_BB0_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_BB0_OUTPUT_FIFO_STATUS_EMPTY_FIELD,
    &QM_BB0_OUTPUT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB0_OUTPUT_FIFO_STATUS *****/
const ru_reg_rec QM_BB0_OUTPUT_FIFO_STATUS_REG =
{
    "BB0_OUTPUT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "BB0_OUTPUT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_BB0_OUTPUT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1955,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_BB0_OUTPUT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB1_OUTPUT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_BB1_OUTPUT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_BB1_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_BB1_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_BB1_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_BB1_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_BB1_OUTPUT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_BB1_OUTPUT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_BB1_OUTPUT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_BB1_OUTPUT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_BB1_OUTPUT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_BB1_OUTPUT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_BB1_OUTPUT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_BB1_OUTPUT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB1_OUTPUT_FIFO_STATUS_FIELDS[] =
{
    &QM_BB1_OUTPUT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_BB1_OUTPUT_FIFO_STATUS_EMPTY_FIELD,
    &QM_BB1_OUTPUT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB1_OUTPUT_FIFO_STATUS *****/
const ru_reg_rec QM_BB1_OUTPUT_FIFO_STATUS_REG =
{
    "BB1_OUTPUT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "BB1_OUTPUT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_BB1_OUTPUT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1956,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_BB1_OUTPUT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB1_INPUT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_BB1_INPUT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_BB1_INPUT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_BB1_INPUT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_BB1_INPUT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_BB1_INPUT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_BB1_INPUT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_BB1_INPUT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_BB1_INPUT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_BB1_INPUT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_BB1_INPUT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_BB1_INPUT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_BB1_INPUT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_BB1_INPUT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB1_INPUT_FIFO_STATUS_FIELDS[] =
{
    &QM_BB1_INPUT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_BB1_INPUT_FIFO_STATUS_EMPTY_FIELD,
    &QM_BB1_INPUT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB1_INPUT_FIFO_STATUS *****/
const ru_reg_rec QM_BB1_INPUT_FIFO_STATUS_REG =
{
    "BB1_INPUT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "BB1_INPUT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_BB1_INPUT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1957,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_BB1_INPUT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EGRESS_DQM_OFIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_EGRESS_DQM_OFIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_EGRESS_DQM_OFIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_EGRESS_DQM_OFIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_EGRESS_DQM_OFIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_EGRESS_DQM_OFIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_EGRESS_DQM_OFIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_EGRESS_DQM_OFIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_EGRESS_DQM_OFIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_EGRESS_DQM_OFIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_EGRESS_DQM_OFIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_EGRESS_DQM_OFIFO_STATUS_FULL_FIELD_MASK },
    { QM_EGRESS_DQM_OFIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_EGRESS_DQM_OFIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EGRESS_DQM_OFIFO_STATUS_FIELDS[] =
{
    &QM_EGRESS_DQM_OFIFO_STATUS_USED_WORDS_FIELD,
    &QM_EGRESS_DQM_OFIFO_STATUS_EMPTY_FIELD,
    &QM_EGRESS_DQM_OFIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EGRESS_DQM_OFIFO_STATUS *****/
const ru_reg_rec QM_EGRESS_DQM_OFIFO_STATUS_REG =
{
    "EGRESS_DQM_OFIFO_STATUS",
#if RU_INCLUDE_DESC
    "EGRESS_DQM_OFIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_EGRESS_DQM_OFIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1958,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_EGRESS_DQM_OFIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EGRESS_DQM_IFIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_EGRESS_DQM_IFIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_EGRESS_DQM_IFIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_EGRESS_DQM_IFIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_EGRESS_DQM_IFIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_EGRESS_DQM_IFIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_EGRESS_DQM_IFIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_EGRESS_DQM_IFIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_EGRESS_DQM_IFIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_EGRESS_DQM_IFIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_EGRESS_DQM_IFIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_EGRESS_DQM_IFIFO_STATUS_FULL_FIELD_MASK },
    { QM_EGRESS_DQM_IFIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_EGRESS_DQM_IFIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EGRESS_DQM_IFIFO_STATUS_FIELDS[] =
{
    &QM_EGRESS_DQM_IFIFO_STATUS_USED_WORDS_FIELD,
    &QM_EGRESS_DQM_IFIFO_STATUS_EMPTY_FIELD,
    &QM_EGRESS_DQM_IFIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EGRESS_DQM_IFIFO_STATUS *****/
const ru_reg_rec QM_EGRESS_DQM_IFIFO_STATUS_REG =
{
    "EGRESS_DQM_IFIFO_STATUS",
#if RU_INCLUDE_DESC
    "EGRESS_DQM_IFIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_EGRESS_DQM_IFIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1959,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_EGRESS_DQM_IFIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB_ROUTE_OVR, TYPE: Type_QM_TOP_QM_DEBUG_BB_ROUTE_OVR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OVR_EN *****/
const ru_field_rec QM_BB_ROUTE_OVR_OVR_EN_FIELD =
{
    "OVR_EN",
#if RU_INCLUDE_DESC
    "",
    "BB rout address decode Override enable\n",
#endif
    { QM_BB_ROUTE_OVR_OVR_EN_FIELD_MASK },
    { QM_BB_ROUTE_OVR_OVR_EN_FIELD_WIDTH },
    { QM_BB_ROUTE_OVR_OVR_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DEST_ID *****/
const ru_field_rec QM_BB_ROUTE_OVR_DEST_ID_FIELD =
{
    "DEST_ID",
#if RU_INCLUDE_DESC
    "",
    "Destination ID\n",
#endif
    { QM_BB_ROUTE_OVR_DEST_ID_FIELD_MASK },
    { QM_BB_ROUTE_OVR_DEST_ID_FIELD_WIDTH },
    { QM_BB_ROUTE_OVR_DEST_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB_ROUTE_OVR_FIELDS[] =
{
    &QM_BB_ROUTE_OVR_OVR_EN_FIELD,
    &QM_BB_ROUTE_OVR_DEST_ID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB_ROUTE_OVR *****/
const ru_reg_rec QM_BB_ROUTE_OVR_REG =
{
    "BB_ROUTE_OVR",
#if RU_INCLUDE_DESC
    "BB_ROUTE_OVR 0..3 Register",
    "BB ROUTE Override:\n0 - for Ingress, ESBPM/FPM - Alloc, Alloc reply\n1 - for Egress, GSU/Runners - PD Write, PD credit free, UF write+Wakeup, UF credit free\n2 - for Ingress, REORDER / Dispatcher - PD write, PD credit. rmt fifos\n3 - for Ingress, ESBPM/FPM - Connect, Connect reply\n",
#endif
    32,
    { QM_BB_ROUTE_OVR_REG_OFFSET },
    { QM_BB_ROUTE_OVR_REG_RAM_CNT, 4 },
    { 0, 0 },
    1960,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_BB_ROUTE_OVR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_INGRESS_STAT, TYPE: Type_QM_TOP_QM_DEBUG_QM_INGRESS_STAT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STAT *****/
const ru_field_rec QM_QM_INGRESS_STAT_STAT_FIELD =
{
    "STAT",
#if RU_INCLUDE_DESC
    "",
    "Stat\nCHANGED_BY_HW\n\n",
#endif
    { QM_QM_INGRESS_STAT_STAT_FIELD_MASK },
    { QM_QM_INGRESS_STAT_STAT_FIELD_WIDTH },
    { QM_QM_INGRESS_STAT_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_INGRESS_STAT_FIELDS[] =
{
    &QM_QM_INGRESS_STAT_STAT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_INGRESS_STAT *****/
const ru_reg_rec QM_QM_INGRESS_STAT_REG =
{
    "QM_INGRESS_STAT",
#if RU_INCLUDE_DESC
    "QM_INGRESS_STAT Register",
    "Holds the Ingress Status\n",
#endif
    32,
    { QM_QM_INGRESS_STAT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1961,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_INGRESS_STAT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_EGRESS_STAT, TYPE: Type_QM_TOP_QM_DEBUG_QM_EGRESS_STAT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STAT *****/
const ru_field_rec QM_QM_EGRESS_STAT_STAT_FIELD =
{
    "STAT",
#if RU_INCLUDE_DESC
    "",
    "Stat\nCHANGED_BY_HW\n\n",
#endif
    { QM_QM_EGRESS_STAT_STAT_FIELD_MASK },
    { QM_QM_EGRESS_STAT_STAT_FIELD_WIDTH },
    { QM_QM_EGRESS_STAT_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_EGRESS_STAT_FIELDS[] =
{
    &QM_QM_EGRESS_STAT_STAT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_EGRESS_STAT *****/
const ru_reg_rec QM_QM_EGRESS_STAT_REG =
{
    "QM_EGRESS_STAT",
#if RU_INCLUDE_DESC
    "QM_EGRESS_STAT Register",
    "Holds the Egress Status\n",
#endif
    32,
    { QM_QM_EGRESS_STAT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1962,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_EGRESS_STAT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_CM_STAT, TYPE: Type_QM_TOP_QM_DEBUG_QM_CM_STAT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STAT *****/
const ru_field_rec QM_QM_CM_STAT_STAT_FIELD =
{
    "STAT",
#if RU_INCLUDE_DESC
    "",
    "Stat\nCHANGED_BY_HW\n\n",
#endif
    { QM_QM_CM_STAT_STAT_FIELD_MASK },
    { QM_QM_CM_STAT_STAT_FIELD_WIDTH },
    { QM_QM_CM_STAT_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_CM_STAT_FIELDS[] =
{
    &QM_QM_CM_STAT_STAT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_CM_STAT *****/
const ru_reg_rec QM_QM_CM_STAT_REG =
{
    "QM_CM_STAT",
#if RU_INCLUDE_DESC
    "QM_CM_STAT Register",
    "Holds the CM Status\n",
#endif
    32,
    { QM_QM_CM_STAT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1963,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_CM_STAT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_FPM_PREFETCH_STAT, TYPE: Type_QM_TOP_QM_DEBUG_QM_FPM_PREFETCH_STAT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STAT *****/
const ru_field_rec QM_QM_FPM_PREFETCH_STAT_STAT_FIELD =
{
    "STAT",
#if RU_INCLUDE_DESC
    "",
    "Stat\nCHANGED_BY_HW\n\n",
#endif
    { QM_QM_FPM_PREFETCH_STAT_STAT_FIELD_MASK },
    { QM_QM_FPM_PREFETCH_STAT_STAT_FIELD_WIDTH },
    { QM_QM_FPM_PREFETCH_STAT_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_FPM_PREFETCH_STAT_FIELDS[] =
{
    &QM_QM_FPM_PREFETCH_STAT_STAT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_FPM_PREFETCH_STAT *****/
const ru_reg_rec QM_QM_FPM_PREFETCH_STAT_REG =
{
    "QM_FPM_PREFETCH_STAT",
#if RU_INCLUDE_DESC
    "QM_FPM_PREFETCH_STAT Register",
    "Holds the FPM Prefetch Status\n",
#endif
    32,
    { QM_QM_FPM_PREFETCH_STAT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1964,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_FPM_PREFETCH_STAT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_CONNECT_ACK_COUNTER, TYPE: Type_QM_TOP_QM_DEBUG_QM_CONNECT_ACK_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CONNECT_ACK_COUNTER *****/
const ru_field_rec QM_QM_CONNECT_ACK_COUNTER_CONNECT_ACK_COUNTER_FIELD =
{
    "CONNECT_ACK_COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Pending SBPM Connect ACKs counter\n",
#endif
    { QM_QM_CONNECT_ACK_COUNTER_CONNECT_ACK_COUNTER_FIELD_MASK },
    { QM_QM_CONNECT_ACK_COUNTER_CONNECT_ACK_COUNTER_FIELD_WIDTH },
    { QM_QM_CONNECT_ACK_COUNTER_CONNECT_ACK_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_CONNECT_ACK_COUNTER_FIELDS[] =
{
    &QM_QM_CONNECT_ACK_COUNTER_CONNECT_ACK_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_CONNECT_ACK_COUNTER *****/
const ru_reg_rec QM_QM_CONNECT_ACK_COUNTER_REG =
{
    "QM_CONNECT_ACK_COUNTER",
#if RU_INCLUDE_DESC
    "QM_CONNECT_ACK_COUNTER Register",
    "N/A for CRDP\nQM connect ack counter\n",
#endif
    32,
    { QM_QM_CONNECT_ACK_COUNTER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1965,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_CONNECT_ACK_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_DDR_WR_REPLY_COUNTER, TYPE: Type_QM_TOP_QM_DEBUG_QM_DDR_WR_REPLY_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_WR_REPLY_COUNTER *****/
const ru_field_rec QM_QM_DDR_WR_REPLY_COUNTER_DDR_WR_REPLY_COUNTER_FIELD =
{
    "DDR_WR_REPLY_COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Pending DDR WR Replies counter\n",
#endif
    { QM_QM_DDR_WR_REPLY_COUNTER_DDR_WR_REPLY_COUNTER_FIELD_MASK },
    { QM_QM_DDR_WR_REPLY_COUNTER_DDR_WR_REPLY_COUNTER_FIELD_WIDTH },
    { QM_QM_DDR_WR_REPLY_COUNTER_DDR_WR_REPLY_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_DDR_WR_REPLY_COUNTER_FIELDS[] =
{
    &QM_QM_DDR_WR_REPLY_COUNTER_DDR_WR_REPLY_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_DDR_WR_REPLY_COUNTER *****/
const ru_reg_rec QM_QM_DDR_WR_REPLY_COUNTER_REG =
{
    "QM_DDR_WR_REPLY_COUNTER",
#if RU_INCLUDE_DESC
    "QM_DDR_WR_REPLY_COUNTER Register",
    "QM DDR WR reply Counter\n",
#endif
    32,
    { QM_QM_DDR_WR_REPLY_COUNTER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1966,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_DDR_WR_REPLY_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_DDR_PIPE_BYTE_COUNTER, TYPE: Type_QM_TOP_QM_DEBUG_QM_DDR_PIPE_BYTE_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_QM_DDR_PIPE_BYTE_COUNTER_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Pending bytes to be copied to the DDR\n",
#endif
    { QM_QM_DDR_PIPE_BYTE_COUNTER_COUNTER_FIELD_MASK },
    { QM_QM_DDR_PIPE_BYTE_COUNTER_COUNTER_FIELD_WIDTH },
    { QM_QM_DDR_PIPE_BYTE_COUNTER_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_DDR_PIPE_BYTE_COUNTER_FIELDS[] =
{
    &QM_QM_DDR_PIPE_BYTE_COUNTER_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_DDR_PIPE_BYTE_COUNTER *****/
const ru_reg_rec QM_QM_DDR_PIPE_BYTE_COUNTER_REG =
{
    "QM_DDR_PIPE_BYTE_COUNTER",
#if RU_INCLUDE_DESC
    "QM_DDR_PIPE_BYTE_COUNTER Register",
    "QM DDR pipe byte counter\n",
#endif
    32,
    { QM_QM_DDR_PIPE_BYTE_COUNTER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1967,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_DDR_PIPE_BYTE_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_ILLEGAL_PD_CAPTURE, TYPE: Type_QM_TOP_QM_DEBUG_QM_ILLEGAL_PD_CAPTURE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PD *****/
const ru_field_rec QM_QM_ILLEGAL_PD_CAPTURE_PD_FIELD =
{
    "PD",
#if RU_INCLUDE_DESC
    "",
    "PD\n",
#endif
    { QM_QM_ILLEGAL_PD_CAPTURE_PD_FIELD_MASK },
    { QM_QM_ILLEGAL_PD_CAPTURE_PD_FIELD_WIDTH },
    { QM_QM_ILLEGAL_PD_CAPTURE_PD_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_ILLEGAL_PD_CAPTURE_FIELDS[] =
{
    &QM_QM_ILLEGAL_PD_CAPTURE_PD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_ILLEGAL_PD_CAPTURE *****/
const ru_reg_rec QM_QM_ILLEGAL_PD_CAPTURE_REG =
{
    "QM_ILLEGAL_PD_CAPTURE",
#if RU_INCLUDE_DESC
    "QM_ILLEGAL_PD_CAPTURE 0..3 Register",
    "PD captured when an illegal PD was detected and the relevant interrupt was generated.\n",
#endif
    32,
    { QM_QM_ILLEGAL_PD_CAPTURE_REG_OFFSET },
    { QM_QM_ILLEGAL_PD_CAPTURE_REG_RAM_CNT, 4 },
    { 0, 0 },
    1968,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_ILLEGAL_PD_CAPTURE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_INGRESS_PROCESSED_PD_CAPTURE, TYPE: Type_QM_TOP_QM_DEBUG_QM_INGRESS_PROCESSED_PD_CAPTURE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PD *****/
const ru_field_rec QM_QM_INGRESS_PROCESSED_PD_CAPTURE_PD_FIELD =
{
    "PD",
#if RU_INCLUDE_DESC
    "",
    "PD\n",
#endif
    { QM_QM_INGRESS_PROCESSED_PD_CAPTURE_PD_FIELD_MASK },
    { QM_QM_INGRESS_PROCESSED_PD_CAPTURE_PD_FIELD_WIDTH },
    { QM_QM_INGRESS_PROCESSED_PD_CAPTURE_PD_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_INGRESS_PROCESSED_PD_CAPTURE_FIELDS[] =
{
    &QM_QM_INGRESS_PROCESSED_PD_CAPTURE_PD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_INGRESS_PROCESSED_PD_CAPTURE *****/
const ru_reg_rec QM_QM_INGRESS_PROCESSED_PD_CAPTURE_REG =
{
    "QM_INGRESS_PROCESSED_PD_CAPTURE",
#if RU_INCLUDE_DESC
    "QM_INGRESS_PROCESSED_PD_CAPTURE 0..3 Register",
    "Last ingress processed PD capture\n",
#endif
    32,
    { QM_QM_INGRESS_PROCESSED_PD_CAPTURE_REG_OFFSET },
    { QM_QM_INGRESS_PROCESSED_PD_CAPTURE_REG_RAM_CNT, 4 },
    { 0, 0 },
    1969,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_INGRESS_PROCESSED_PD_CAPTURE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_CM_PROCESSED_PD_CAPTURE, TYPE: Type_QM_TOP_QM_DEBUG_QM_CM_PROCESSED_PD_CAPTURE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PD *****/
const ru_field_rec QM_QM_CM_PROCESSED_PD_CAPTURE_PD_FIELD =
{
    "PD",
#if RU_INCLUDE_DESC
    "",
    "PD\n",
#endif
    { QM_QM_CM_PROCESSED_PD_CAPTURE_PD_FIELD_MASK },
    { QM_QM_CM_PROCESSED_PD_CAPTURE_PD_FIELD_WIDTH },
    { QM_QM_CM_PROCESSED_PD_CAPTURE_PD_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_CM_PROCESSED_PD_CAPTURE_FIELDS[] =
{
    &QM_QM_CM_PROCESSED_PD_CAPTURE_PD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_CM_PROCESSED_PD_CAPTURE *****/
const ru_reg_rec QM_QM_CM_PROCESSED_PD_CAPTURE_REG =
{
    "QM_CM_PROCESSED_PD_CAPTURE",
#if RU_INCLUDE_DESC
    "QM_CM_PROCESSED_PD_CAPTURE 0..3 Register",
    "Last copy machine processed PD capture\n",
#endif
    32,
    { QM_QM_CM_PROCESSED_PD_CAPTURE_REG_OFFSET },
    { QM_QM_CM_PROCESSED_PD_CAPTURE_REG_RAM_CNT, 4 },
    { 0, 0 },
    1970,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_CM_PROCESSED_PD_CAPTURE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_POOL_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_FPM_POOL_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_FPM_POOL_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_FPM_POOL_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_FPM_POOL_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_FPM_POOL_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_POOL_DROP_CNT_FIELDS[] =
{
    &QM_FPM_POOL_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_POOL_DROP_CNT *****/
const ru_reg_rec QM_FPM_POOL_DROP_CNT_REG =
{
    "FPM_POOL_DROP_CNT",
#if RU_INCLUDE_DESC
    "FPM_POOL_DROP_CNT 0..3 Register",
    "N/A for CRDP\nCounts the total number of packets dropped for all queues due to FPM pool priority thresholds. Counter per pool\n",
#endif
    32,
    { QM_FPM_POOL_DROP_CNT_REG_OFFSET },
    { QM_FPM_POOL_DROP_CNT_REG_RAM_CNT, 4 },
    { 0, 0 },
    1971,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_POOL_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_BUFFER_RES_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_FPM_BUFFER_RES_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_FPM_BUFFER_RES_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_FPM_BUFFER_RES_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_FPM_BUFFER_RES_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_FPM_BUFFER_RES_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_BUFFER_RES_DROP_CNT_FIELDS[] =
{
    &QM_FPM_BUFFER_RES_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_BUFFER_RES_DROP_CNT *****/
const ru_reg_rec QM_FPM_BUFFER_RES_DROP_CNT_REG =
{
    "FPM_BUFFER_RES_DROP_CNT",
#if RU_INCLUDE_DESC
    "FPM_BUFFER_RES_DROP_CNT Register",
    "N/A for CRDP\nCounts the total number of packets dropped from all queues due to buffer reservation mechanism.\n",
#endif
    32,
    { QM_FPM_BUFFER_RES_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1972,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_BUFFER_RES_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_PSRAM_EGRESS_CONG_DRP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_PSRAM_EGRESS_CONG_DRP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_PSRAM_EGRESS_CONG_DRP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_PSRAM_EGRESS_CONG_DRP_CNT_COUNTER_FIELD_MASK },
    { QM_PSRAM_EGRESS_CONG_DRP_CNT_COUNTER_FIELD_WIDTH },
    { QM_PSRAM_EGRESS_CONG_DRP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_PSRAM_EGRESS_CONG_DRP_CNT_FIELDS[] =
{
    &QM_PSRAM_EGRESS_CONG_DRP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_PSRAM_EGRESS_CONG_DRP_CNT *****/
const ru_reg_rec QM_PSRAM_EGRESS_CONG_DRP_CNT_REG =
{
    "PSRAM_EGRESS_CONG_DRP_CNT",
#if RU_INCLUDE_DESC
    "PSRAM_EGRESS_CONG_DRP_CNT Register",
    "Counts the total number of packets dropped from all queues due to psram egress congestion.\n",
#endif
    32,
    { QM_PSRAM_EGRESS_CONG_DRP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1973,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_PSRAM_EGRESS_CONG_DRP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BACKPRESSURE, TYPE: Type_QM_TOP_QM_DEBUG_BACKPRESSURE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CM_DDR_BURST_BUFFER_CONGESTION *****/
const ru_field_rec QM_BACKPRESSURE_CM_DDR_BURST_BUFFER_CONGESTION_FIELD =
{
    "CM_DDR_BURST_BUFFER_CONGESTION",
#if RU_INCLUDE_DESC
    "",
    "fpm exclusive threshold (qm_cm_ddr_burst_congestion_status[1:0] == EXCLUSIVE).\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_CM_DDR_BURST_BUFFER_CONGESTION_FIELD_MASK },
    { QM_BACKPRESSURE_CM_DDR_BURST_BUFFER_CONGESTION_FIELD_WIDTH },
    { QM_BACKPRESSURE_CM_DDR_BURST_BUFFER_CONGESTION_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFTECH *****/
const ru_field_rec QM_BACKPRESSURE_FPM_PREFTECH_FIELD =
{
    "FPM_PREFTECH",
#if RU_INCLUDE_DESC
    "",
    "fpm prefetch occupancy.\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_FPM_PREFTECH_FIELD_MASK },
    { QM_BACKPRESSURE_FPM_PREFTECH_FIELD_WIDTH },
    { QM_BACKPRESSURE_FPM_PREFTECH_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_PREFETCH *****/
const ru_field_rec QM_BACKPRESSURE_ESBPM_PREFETCH_FIELD =
{
    "ESBPM_PREFETCH",
#if RU_INCLUDE_DESC
    "",
    "ESBPM prefetch alloc fifo occupacny. esbpm_prefetch_bp when cr_qm_top_qm_global_cfg_qm_general_ctrl2_esbpm_empty_bp_en, and when esbpm prefetch fifos used words < esbpm_prefetch_bp_thr\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_ESBPM_PREFETCH_FIELD_MASK },
    { QM_BACKPRESSURE_ESBPM_PREFETCH_FIELD_WIDTH },
    { QM_BACKPRESSURE_ESBPM_PREFETCH_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CM_INPUT_PD_CONGESTION *****/
const ru_field_rec QM_BACKPRESSURE_CM_INPUT_PD_CONGESTION_FIELD =
{
    "CM_INPUT_PD_CONGESTION",
#if RU_INCLUDE_DESC
    "",
    "PD count in copy machine is exceeded.\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_CM_INPUT_PD_CONGESTION_FIELD_MASK },
    { QM_BACKPRESSURE_CM_INPUT_PD_CONGESTION_FIELD_WIDTH },
    { QM_BACKPRESSURE_CM_INPUT_PD_CONGESTION_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MSG_IFIFO_CREDIT_FREE_MESSAGE_CONGESTED *****/
const ru_field_rec QM_BACKPRESSURE_MSG_IFIFO_CREDIT_FREE_MESSAGE_CONGESTED_FIELD =
{
    "MSG_IFIFO_CREDIT_FREE_MESSAGE_CONGESTED",
#if RU_INCLUDE_DESC
    "",
    "Pd_fifo credit free message fifo crossed thr, msg_ififo_congested.\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_MSG_IFIFO_CREDIT_FREE_MESSAGE_CONGESTED_FIELD_MASK },
    { QM_BACKPRESSURE_MSG_IFIFO_CREDIT_FREE_MESSAGE_CONGESTED_FIELD_WIDTH },
    { QM_BACKPRESSURE_MSG_IFIFO_CREDIT_FREE_MESSAGE_CONGESTED_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CM_SEC_BN_FIFO_USEDW_CROSS_THR *****/
const ru_field_rec QM_BACKPRESSURE_CM_SEC_BN_FIFO_USEDW_CROSS_THR_FIELD =
{
    "CM_SEC_BN_FIFO_USEDW_CROSS_THR",
#if RU_INCLUDE_DESC
    "",
    "Ingress pipe sec_bn_cnt above thr, cm_sec_bn_fifo_usedw_cross_thr.\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_CM_SEC_BN_FIFO_USEDW_CROSS_THR_FIELD_MASK },
    { QM_BACKPRESSURE_CM_SEC_BN_FIFO_USEDW_CROSS_THR_FIELD_WIDTH },
    { QM_BACKPRESSURE_CM_SEC_BN_FIFO_USEDW_CROSS_THR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_DROP_CNPL_INGRS_FIFO *****/
const ru_field_rec QM_BACKPRESSURE_QM_DROP_CNPL_INGRS_FIFO_FIELD =
{
    "QM_DROP_CNPL_INGRS_FIFO",
#if RU_INCLUDE_DESC
    "",
    "CNPL drop counter bp before bb_ack is deasserted, qm_drop_cnpl_ingrs_fifo_bp.\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_QM_DROP_CNPL_INGRS_FIFO_FIELD_MASK },
    { QM_BACKPRESSURE_QM_DROP_CNPL_INGRS_FIFO_FIELD_WIDTH },
    { QM_BACKPRESSURE_QM_DROP_CNPL_INGRS_FIFO_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CM_DDR_WRPD_FIFO_CONGESTION *****/
const ru_field_rec QM_BACKPRESSURE_CM_DDR_WRPD_FIFO_CONGESTION_FIELD =
{
    "CM_DDR_WRPD_FIFO_CONGESTION",
#if RU_INCLUDE_DESC
    "",
    "CM DDR WRPD fifo exclusive threshold (qm_cm_ddr_wrpd_congestion_status[1:0] == EXCLUSIVE)\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_CM_DDR_WRPD_FIFO_CONGESTION_FIELD_MASK },
    { QM_BACKPRESSURE_CM_DDR_WRPD_FIFO_CONGESTION_FIELD_WIDTH },
    { QM_BACKPRESSURE_CM_DDR_WRPD_FIFO_CONGESTION_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ING_FREE_MSG_FIFO_USEDW_CROSS_THR *****/
const ru_field_rec QM_BACKPRESSURE_ING_FREE_MSG_FIFO_USEDW_CROSS_THR_FIELD =
{
    "ING_FREE_MSG_FIFO_USEDW_CROSS_THR",
#if RU_INCLUDE_DESC
    "",
    "Ingress free bb msg fifo usedw above thr\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_ING_FREE_MSG_FIFO_USEDW_CROSS_THR_FIELD_MASK },
    { QM_BACKPRESSURE_ING_FREE_MSG_FIFO_USEDW_CROSS_THR_FIELD_WIDTH },
    { QM_BACKPRESSURE_ING_FREE_MSG_FIFO_USEDW_CROSS_THR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_CONNECT_FIFO_CROSS_THR *****/
const ru_field_rec QM_BACKPRESSURE_ESBPM_CONNECT_FIFO_CROSS_THR_FIELD =
{
    "ESBPM_CONNECT_FIFO_CROSS_THR",
#if RU_INCLUDE_DESC
    "",
    "ESBPM connect FIFO available space (max - used words) below thr\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    { QM_BACKPRESSURE_ESBPM_CONNECT_FIFO_CROSS_THR_FIELD_MASK },
    { QM_BACKPRESSURE_ESBPM_CONNECT_FIFO_CROSS_THR_FIELD_WIDTH },
    { QM_BACKPRESSURE_ESBPM_CONNECT_FIFO_CROSS_THR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: R1 *****/
const ru_field_rec QM_BACKPRESSURE_R1_FIELD =
{
    "R1",
#if RU_INCLUDE_DESC
    "",
    "reserved\n",
#endif
    { QM_BACKPRESSURE_R1_FIELD_MASK },
    { QM_BACKPRESSURE_R1_FIELD_WIDTH },
    { QM_BACKPRESSURE_R1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BACKPRESSURE_FIELDS[] =
{
    &QM_BACKPRESSURE_CM_DDR_BURST_BUFFER_CONGESTION_FIELD,
    &QM_BACKPRESSURE_FPM_PREFTECH_FIELD,
    &QM_BACKPRESSURE_ESBPM_PREFETCH_FIELD,
    &QM_BACKPRESSURE_CM_INPUT_PD_CONGESTION_FIELD,
    &QM_BACKPRESSURE_MSG_IFIFO_CREDIT_FREE_MESSAGE_CONGESTED_FIELD,
    &QM_BACKPRESSURE_CM_SEC_BN_FIFO_USEDW_CROSS_THR_FIELD,
    &QM_BACKPRESSURE_QM_DROP_CNPL_INGRS_FIFO_FIELD,
    &QM_BACKPRESSURE_CM_DDR_WRPD_FIFO_CONGESTION_FIELD,
    &QM_BACKPRESSURE_ING_FREE_MSG_FIFO_USEDW_CROSS_THR_FIELD,
    &QM_BACKPRESSURE_ESBPM_CONNECT_FIFO_CROSS_THR_FIELD,
    &QM_BACKPRESSURE_R1_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BACKPRESSURE *****/
const ru_reg_rec QM_BACKPRESSURE_REG =
{
    "BACKPRESSURE",
#if RU_INCLUDE_DESC
    "BACKPRESSURE Register",
    "Back pressure sets the relevant register per bp reason. SW should write-clear in order to unset:\n\n0x1 - fpm exclusive threshold (qm_cm_ddr_burst_congestion_status[1:0] == EXCLUSIVE).\n0x2 - fpm prefetch occupancy.\n0x4 - ESBPM prefetch alloc fifo occupacny. esbpm_bp when cr_qm_top_qm_global_cfg_qm_general_ctrl2_esbpm_empty_bp_en\n0x8 - PD count in copy machine is exceeded.\n0x10 - Pd_fifo credit free message fifo crossed thr, msg_ififo_congested.\n0x20 - Ingress pipe sec_bn_cnt above thr, cm_sec_bn_fifo_usedw_cross_thr.\n0x40 - CNPL drop counter bp before bb_ack is deasserted, qm_drop_cnpl_ingrs_fifo_bp.\n0x80 - CM DDR WRPD fifo exclusive threshold (qm_cm_ddr_wrpd_congestion_status[1:0] == EXCLUSIVE)\n\nAny permutation of the above may occur. especially if the value isnt cleared every time.\n\n\nA write of 0xFFFF_FFFF in order at reset this indication.\nTRIGGERS_HW\n",
#endif
    32,
    { QM_BACKPRESSURE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1974,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    11,
    QM_BACKPRESSURE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AQM_TIMESTAMP_CURR_COUNTER, TYPE: Type_QM_TOP_QM_DEBUG_AQM_TIMESTAMP_CURR_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec QM_AQM_TIMESTAMP_CURR_COUNTER_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    "AQM timestamp current 32bit counter value for debug\n",
#endif
    { QM_AQM_TIMESTAMP_CURR_COUNTER_VALUE_FIELD_MASK },
    { QM_AQM_TIMESTAMP_CURR_COUNTER_VALUE_FIELD_WIDTH },
    { QM_AQM_TIMESTAMP_CURR_COUNTER_VALUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AQM_TIMESTAMP_CURR_COUNTER_FIELDS[] =
{
    &QM_AQM_TIMESTAMP_CURR_COUNTER_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AQM_TIMESTAMP_CURR_COUNTER *****/
const ru_reg_rec QM_AQM_TIMESTAMP_CURR_COUNTER_REG =
{
    "AQM_TIMESTAMP_CURR_COUNTER",
#if RU_INCLUDE_DESC
    "AQM_TIMESTAMP_CURR_COUNTER Register",
    "AQM timestamp current 32bit counter value for debug\n",
#endif
    32,
    { QM_AQM_TIMESTAMP_CURR_COUNTER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1975,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AQM_TIMESTAMP_CURR_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB0_EGR_MSG_OUT_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_BB0_EGR_MSG_OUT_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_BB0_EGR_MSG_OUT_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_BB0_EGR_MSG_OUT_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_BB0_EGR_MSG_OUT_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB0_EGR_MSG_OUT_FIFO_STATUS_FIELDS[] =
{
    &QM_BB0_EGR_MSG_OUT_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_BB0_EGR_MSG_OUT_FIFO_STATUS_EMPTY_FIELD,
    &QM_BB0_EGR_MSG_OUT_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB0_EGR_MSG_OUT_FIFO_STATUS *****/
const ru_reg_rec QM_BB0_EGR_MSG_OUT_FIFO_STATUS_REG =
{
    "BB0_EGR_MSG_OUT_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "BB0_EGR_MSG_OUT_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_BB0_EGR_MSG_OUT_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1976,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_BB0_EGR_MSG_OUT_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_COUNT_PKT_NOT_PD_MODE_BITS, TYPE: Type_QM_TOP_QM_DEBUG_COUNT_PKT_NOT_PD_MODE_BITS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: TOTAL_EGRESS_ACCUM_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_TOTAL_EGRESS_ACCUM_CNT_PKT_FIELD =
{
    "TOTAL_EGRESS_ACCUM_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "CRDP counts only Pkts, use only 1 (default)\n\nMode/Chicken bits for count pkts instead of PDs jira fix:\nTotal egress accumulated counters j1211\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_TOTAL_EGRESS_ACCUM_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_TOTAL_EGRESS_ACCUM_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_TOTAL_EGRESS_ACCUM_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GLOBAL_EGRESS_DROP_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_GLOBAL_EGRESS_DROP_CNT_PKT_FIELD =
{
    "GLOBAL_EGRESS_DROP_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "CRDP counts only Pkts, use only 1 (default)\n\nMode/Chicken bits for count pkts instead of PDs jira fix:\nQM Global egress drop counters j1224\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GLOBAL_EGRESS_DROP_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GLOBAL_EGRESS_DROP_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GLOBAL_EGRESS_DROP_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP_ING_EGR_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_DROP_ING_EGR_CNT_PKT_FIELD =
{
    "DROP_ING_EGR_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "CRDP counts only Pkts, use only 1 (default)\n\nMode/Chicken bits for count pkts instead of PDs jira fix:\nDrop counters (ingress and egress) j1226\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DROP_ING_EGR_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DROP_ING_EGR_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DROP_ING_EGR_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_GRP_DROP_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_FPM_GRP_DROP_CNT_PKT_FIELD =
{
    "FPM_GRP_DROP_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "Mode/Chicken bits for count pkts instead of PDs jira fix:\nFPM_GRP_DROP_CNT (UG or BMGR drop)\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_FPM_GRP_DROP_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_FPM_GRP_DROP_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_FPM_GRP_DROP_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_PD_CONGESTION_DROP_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_PD_CONGESTION_DROP_CNT_PKT_FIELD =
{
    "QM_PD_CONGESTION_DROP_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "Mode/Chicken bits for count pkts instead of PDs jira fix:\nQM_PD_CONGESTION_DROP_CNT (crossing max pds per queue - total_pd_thr)\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_PD_CONGESTION_DROP_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_PD_CONGESTION_DROP_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_PD_CONGESTION_DROP_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_PD_CONGESTION_DROP_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_DDR_PD_CONGESTION_DROP_CNT_PKT_FIELD =
{
    "DDR_PD_CONGESTION_DROP_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP - use only default value 0.\nwe use only BP for this case.\n\nMode/Chicken bits for count pkts instead of PDs jira fix:\nDDR_PD_CONGESTION_DROP_CNT (copy machine fifo used entries)\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DDR_PD_CONGESTION_DROP_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DDR_PD_CONGESTION_DROP_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DDR_PD_CONGESTION_DROP_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: WRED_DROP_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_WRED_DROP_CNT_PKT_FIELD =
{
    "WRED_DROP_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "Mode/Chicken bits for count pkts instead of PDs jira fix:\nWRED_DROP_CNT_PKT\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_WRED_DROP_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_WRED_DROP_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_WRED_DROP_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GOOD_LVL2_PKTS_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL2_PKTS_CNT_PKT_FIELD =
{
    "GOOD_LVL2_PKTS_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP - use only default value 0.\n\nMode/Chicken bits for count pkts instead of PDs jira fix:\nGOOD_LVL2_PKTS_CNT will count ingress agg pd as packets (if reprocessing bit set)\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL2_PKTS_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL2_PKTS_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL2_PKTS_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GOOD_LVL1_PKTS_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL1_PKTS_CNT_PKT_FIELD =
{
    "GOOD_LVL1_PKTS_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "Mode/Chicken bits for count pkts instead of PDs jira fix:\nGOOD_LVL1_PKTS_CNT will count ingress agg pd as packets (if reprocessing bit not set)\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL1_PKTS_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL1_PKTS_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL1_PKTS_CNT_PKT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_TOTAL_VALID_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_TOTAL_VALID_CNT_PKT_FIELD =
{
    "QM_TOTAL_VALID_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP - use only default value 0.\nTotal valid counts only PDs.\n\nMode/Chicken bits for count pkts instead of PDs jira fix:\nQM_TOTAL_VALID_CNT_PKT will count agg pd as packets\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_TOTAL_VALID_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_TOTAL_VALID_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_TOTAL_VALID_CNT_PKT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_VALID_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_DQM_VALID_CNT_PKT_FIELD =
{
    "DQM_VALID_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "Mode/Chicken bits for count pkts instead of PDs jira fix:\nDQM_VALID_CNT_PKT will count agg pd as packets\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DQM_VALID_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DQM_VALID_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_DQM_VALID_CNT_PKT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PSRAM_DROP_CNT_PKT *****/
const ru_field_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_PSRAM_DROP_CNT_PKT_FIELD =
{
    "PSRAM_DROP_CNT_PKT",
#if RU_INCLUDE_DESC
    "",
    "Mode/Chicken bits for count pkts instead of PDs jira fix:\nPSRAM_DROP_CNT (psram occupancy and esbpm congestion states)\n",
#endif
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_PSRAM_DROP_CNT_PKT_FIELD_MASK },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_PSRAM_DROP_CNT_PKT_FIELD_WIDTH },
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_PSRAM_DROP_CNT_PKT_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_COUNT_PKT_NOT_PD_MODE_BITS_FIELDS[] =
{
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_TOTAL_EGRESS_ACCUM_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_GLOBAL_EGRESS_DROP_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_DROP_ING_EGR_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_FPM_GRP_DROP_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_PD_CONGESTION_DROP_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_DDR_PD_CONGESTION_DROP_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_WRED_DROP_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL2_PKTS_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_GOOD_LVL1_PKTS_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_QM_TOTAL_VALID_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_DQM_VALID_CNT_PKT_FIELD,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_PSRAM_DROP_CNT_PKT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_COUNT_PKT_NOT_PD_MODE_BITS *****/
const ru_reg_rec QM_COUNT_PKT_NOT_PD_MODE_BITS_REG =
{
    "COUNT_PKT_NOT_PD_MODE_BITS",
#if RU_INCLUDE_DESC
    "COUNT_PKT_NOT_PD_MODE_BITS Register",
    "Mode/Chicken bits for count pkts instead of PDs jira fixes:\n[0] - Total egress accumulated counters j1211\n[1] - QM Global egress drop counters j1224\n[2] - Drop counters (ingress and egress) j1226\n[3] - FPM_GRP_DROP_CNT (UG or BMGR drop)\n[4] - QM_PD_CONGESTION_DROP_CNT (crossing max pds per queue - totatl_pd_thr)\n[5] - DDR_PD_CONGESTION_DROP_CNT (copy machine fifo used entries)\n[6] - WRED_DROP_CNT\n[7] - GOOD_LVL2_PKTS_CNT will count ingress agg pd as 1 packet (if reprocessing bit set)\n[8] - GOOD_LVL1_PKTS_CNT will count ingress agg pd as 1 packet (if reprocessing bit not set)\n",
#endif
    32,
    { QM_COUNT_PKT_NOT_PD_MODE_BITS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1977,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    12,
    QM_COUNT_PKT_NOT_PD_MODE_BITS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_INGRESS_STAT2, TYPE: Type_QM_TOP_QM_DEBUG_QM_INGRESS_STAT2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: STAT *****/
const ru_field_rec QM_QM_INGRESS_STAT2_STAT_FIELD =
{
    "STAT",
#if RU_INCLUDE_DESC
    "",
    "Stat\nCHANGED_BY_HW\n\n",
#endif
    { QM_QM_INGRESS_STAT2_STAT_FIELD_MASK },
    { QM_QM_INGRESS_STAT2_STAT_FIELD_WIDTH },
    { QM_QM_INGRESS_STAT2_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_INGRESS_STAT2_FIELDS[] =
{
    &QM_QM_INGRESS_STAT2_STAT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_INGRESS_STAT2 *****/
const ru_reg_rec QM_QM_INGRESS_STAT2_REG =
{
    "QM_INGRESS_STAT2",
#if RU_INCLUDE_DESC
    "QM_INGRESS_STAT2 Register",
    "Holds the Ingress Status, 2nd register\n",
#endif
    32,
    { QM_QM_INGRESS_STAT2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1978,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_INGRESS_STAT2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_BBHTX_BB_ROUTE_OVR, TYPE: Type_QM_TOP_QM_DEBUG_CM_BBHTX_BB_ROUTE_OVR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OVR_EN *****/
const ru_field_rec QM_CM_BBHTX_BB_ROUTE_OVR_OVR_EN_FIELD =
{
    "OVR_EN",
#if RU_INCLUDE_DESC
    "",
    "BB rout address decode Override enable\n",
#endif
    { QM_CM_BBHTX_BB_ROUTE_OVR_OVR_EN_FIELD_MASK },
    { QM_CM_BBHTX_BB_ROUTE_OVR_OVR_EN_FIELD_WIDTH },
    { QM_CM_BBHTX_BB_ROUTE_OVR_OVR_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DEST_ID *****/
const ru_field_rec QM_CM_BBHTX_BB_ROUTE_OVR_DEST_ID_FIELD =
{
    "DEST_ID",
#if RU_INCLUDE_DESC
    "",
    "Destination ID\n",
#endif
    { QM_CM_BBHTX_BB_ROUTE_OVR_DEST_ID_FIELD_MASK },
    { QM_CM_BBHTX_BB_ROUTE_OVR_DEST_ID_FIELD_WIDTH },
    { QM_CM_BBHTX_BB_ROUTE_OVR_DEST_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_BBHTX_BB_ROUTE_OVR_FIELDS[] =
{
    &QM_CM_BBHTX_BB_ROUTE_OVR_OVR_EN_FIELD,
    &QM_CM_BBHTX_BB_ROUTE_OVR_DEST_ID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_BBHTX_BB_ROUTE_OVR *****/
const ru_reg_rec QM_CM_BBHTX_BB_ROUTE_OVR_REG =
{
    "CM_BBHTX_BB_ROUTE_OVR",
#if RU_INCLUDE_DESC
    "CM_BBHTX_BB_ROUTE_OVR 0..8 Register",
    "BB ROUTE Override:\n0 - for QM_TOP\n1 - for RNR_GRID\n",
#endif
    32,
    { QM_CM_BBHTX_BB_ROUTE_OVR_REG_OFFSET },
    { QM_CM_BBHTX_BB_ROUTE_OVR_REG_RAM_CNT, 4 },
    { 0, 0 },
    1979,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_CM_BBHTX_BB_ROUTE_OVR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_SBNFIFO0, TYPE: Type_QM_TOP_QM_DEBUG_SBNFIFO0
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BNENTRY *****/
const ru_field_rec QM_SBNFIFO0_BNENTRY_FIELD =
{
    "BNENTRY",
#if RU_INCLUDE_DESC
    "",
    "BN\n",
#endif
    { QM_SBNFIFO0_BNENTRY_FIELD_MASK },
    { QM_SBNFIFO0_BNENTRY_FIELD_WIDTH },
    { QM_SBNFIFO0_BNENTRY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: VALID *****/
const ru_field_rec QM_SBNFIFO0_VALID_FIELD =
{
    "VALID",
#if RU_INCLUDE_DESC
    "",
    "SBN is Valid\n",
#endif
    { QM_SBNFIFO0_VALID_FIELD_MASK },
    { QM_SBNFIFO0_VALID_FIELD_WIDTH },
    { QM_SBNFIFO0_VALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_SBNFIFO0_FIELDS[] =
{
    &QM_SBNFIFO0_BNENTRY_FIELD,
    &QM_SBNFIFO0_VALID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_SBNFIFO0 *****/
const ru_reg_rec QM_SBNFIFO0_REG =
{
    "SBNFIFO0",
#if RU_INCLUDE_DESC
    "SBN_ALLOC_FIFO_0 0..31 Register",
    "32 entries FIFO.\n",
#endif
    32,
    { QM_SBNFIFO0_REG_OFFSET },
    { QM_SBNFIFO0_REG_RAM_CNT, 4 },
    { 0, 0 },
    1980,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_SBNFIFO0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_SBNFIFO1, TYPE: Type_QM_TOP_QM_DEBUG_SBNFIFO1
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BNENTRY *****/
const ru_field_rec QM_SBNFIFO1_BNENTRY_FIELD =
{
    "BNENTRY",
#if RU_INCLUDE_DESC
    "",
    "BN\n",
#endif
    { QM_SBNFIFO1_BNENTRY_FIELD_MASK },
    { QM_SBNFIFO1_BNENTRY_FIELD_WIDTH },
    { QM_SBNFIFO1_BNENTRY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: VALID *****/
const ru_field_rec QM_SBNFIFO1_VALID_FIELD =
{
    "VALID",
#if RU_INCLUDE_DESC
    "",
    "SBN is Valid\n",
#endif
    { QM_SBNFIFO1_VALID_FIELD_MASK },
    { QM_SBNFIFO1_VALID_FIELD_WIDTH },
    { QM_SBNFIFO1_VALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_SBNFIFO1_FIELDS[] =
{
    &QM_SBNFIFO1_BNENTRY_FIELD,
    &QM_SBNFIFO1_VALID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_SBNFIFO1 *****/
const ru_reg_rec QM_SBNFIFO1_REG =
{
    "SBNFIFO1",
#if RU_INCLUDE_DESC
    "SBN_ALLOC_FIFO_1 0..31 Register",
    "32 entries FIFO.\n",
#endif
    32,
    { QM_SBNFIFO1_REG_OFFSET },
    { QM_SBNFIFO1_REG_RAM_CNT, 4 },
    { 0, 0 },
    1981,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_SBNFIFO1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_SBNFIFOPREFETCH0, TYPE: Type_QM_TOP_QM_DEBUG_SBNFIFOPREFETCH0
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BNENTRY0 *****/
const ru_field_rec QM_SBNFIFOPREFETCH0_BNENTRY0_FIELD =
{
    "BNENTRY0",
#if RU_INCLUDE_DESC
    "",
    "BN\n",
#endif
    { QM_SBNFIFOPREFETCH0_BNENTRY0_FIELD_MASK },
    { QM_SBNFIFOPREFETCH0_BNENTRY0_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH0_BNENTRY0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BNENTRY1 *****/
const ru_field_rec QM_SBNFIFOPREFETCH0_BNENTRY1_FIELD =
{
    "BNENTRY1",
#if RU_INCLUDE_DESC
    "",
    "BN\n",
#endif
    { QM_SBNFIFOPREFETCH0_BNENTRY1_FIELD_MASK },
    { QM_SBNFIFOPREFETCH0_BNENTRY1_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH0_BNENTRY1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: VALID *****/
const ru_field_rec QM_SBNFIFOPREFETCH0_VALID_FIELD =
{
    "VALID",
#if RU_INCLUDE_DESC
    "",
    "SBN is Valid\n",
#endif
    { QM_SBNFIFOPREFETCH0_VALID_FIELD_MASK },
    { QM_SBNFIFOPREFETCH0_VALID_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH0_VALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MSBVALID *****/
const ru_field_rec QM_SBNFIFOPREFETCH0_MSBVALID_FIELD =
{
    "MSBVALID",
#if RU_INCLUDE_DESC
    "",
    "ONLY MSB SBN is Valid\n",
#endif
    { QM_SBNFIFOPREFETCH0_MSBVALID_FIELD_MASK },
    { QM_SBNFIFOPREFETCH0_MSBVALID_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH0_MSBVALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_SBNFIFOPREFETCH0_FIELDS[] =
{
    &QM_SBNFIFOPREFETCH0_BNENTRY0_FIELD,
    &QM_SBNFIFOPREFETCH0_BNENTRY1_FIELD,
    &QM_SBNFIFOPREFETCH0_VALID_FIELD,
    &QM_SBNFIFOPREFETCH0_MSBVALID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_SBNFIFOPREFETCH0 *****/
const ru_reg_rec QM_SBNFIFOPREFETCH0_REG =
{
    "SBNFIFOPREFETCH0",
#if RU_INCLUDE_DESC
    "SBN_ALLOC_FIFO_0_PREFETCH Register",
    "additional entry to the fifo\n",
#endif
    32,
    { QM_SBNFIFOPREFETCH0_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1982,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_SBNFIFOPREFETCH0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_SBNFIFOPREFETCH1, TYPE: Type_QM_TOP_QM_DEBUG_SBNFIFOPREFETCH1
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BNENTRY0 *****/
const ru_field_rec QM_SBNFIFOPREFETCH1_BNENTRY0_FIELD =
{
    "BNENTRY0",
#if RU_INCLUDE_DESC
    "",
    "BN\n",
#endif
    { QM_SBNFIFOPREFETCH1_BNENTRY0_FIELD_MASK },
    { QM_SBNFIFOPREFETCH1_BNENTRY0_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH1_BNENTRY0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BNENTRY1 *****/
const ru_field_rec QM_SBNFIFOPREFETCH1_BNENTRY1_FIELD =
{
    "BNENTRY1",
#if RU_INCLUDE_DESC
    "",
    "BN\n",
#endif
    { QM_SBNFIFOPREFETCH1_BNENTRY1_FIELD_MASK },
    { QM_SBNFIFOPREFETCH1_BNENTRY1_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH1_BNENTRY1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: VALID *****/
const ru_field_rec QM_SBNFIFOPREFETCH1_VALID_FIELD =
{
    "VALID",
#if RU_INCLUDE_DESC
    "",
    "SBN is Valid\n",
#endif
    { QM_SBNFIFOPREFETCH1_VALID_FIELD_MASK },
    { QM_SBNFIFOPREFETCH1_VALID_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH1_VALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MSBVALID *****/
const ru_field_rec QM_SBNFIFOPREFETCH1_MSBVALID_FIELD =
{
    "MSBVALID",
#if RU_INCLUDE_DESC
    "",
    "ONLY MSB SBN is Valid\n",
#endif
    { QM_SBNFIFOPREFETCH1_MSBVALID_FIELD_MASK },
    { QM_SBNFIFOPREFETCH1_MSBVALID_FIELD_WIDTH },
    { QM_SBNFIFOPREFETCH1_MSBVALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_SBNFIFOPREFETCH1_FIELDS[] =
{
    &QM_SBNFIFOPREFETCH1_BNENTRY0_FIELD,
    &QM_SBNFIFOPREFETCH1_BNENTRY1_FIELD,
    &QM_SBNFIFOPREFETCH1_VALID_FIELD,
    &QM_SBNFIFOPREFETCH1_MSBVALID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_SBNFIFOPREFETCH1 *****/
const ru_reg_rec QM_SBNFIFOPREFETCH1_REG =
{
    "SBNFIFOPREFETCH1",
#if RU_INCLUDE_DESC
    "SBN_ALLOC_FIFO_1_PREFETCH Register",
    "additional entry to the fifo\n",
#endif
    32,
    { QM_SBNFIFOPREFETCH1_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1983,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_SBNFIFOPREFETCH1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_ESBPMSTAT, TYPE: Type_QM_TOP_QM_DEBUG_ESBPMSTAT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ALLOC0USED *****/
const ru_field_rec QM_ESBPMSTAT_ALLOC0USED_FIELD =
{
    "ALLOC0USED",
#if RU_INCLUDE_DESC
    "",
    "alloc_fifo_0_used_words\n",
#endif
    { QM_ESBPMSTAT_ALLOC0USED_FIELD_MASK },
    { QM_ESBPMSTAT_ALLOC0USED_FIELD_WIDTH },
    { QM_ESBPMSTAT_ALLOC0USED_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ALLOC1USED *****/
const ru_field_rec QM_ESBPMSTAT_ALLOC1USED_FIELD =
{
    "ALLOC1USED",
#if RU_INCLUDE_DESC
    "",
    "alloc_fifo_1_used_words\n",
#endif
    { QM_ESBPMSTAT_ALLOC1USED_FIELD_MASK },
    { QM_ESBPMSTAT_ALLOC1USED_FIELD_WIDTH },
    { QM_ESBPMSTAT_ALLOC1USED_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_ESBPMSTAT_FIELDS[] =
{
    &QM_ESBPMSTAT_ALLOC0USED_FIELD,
    &QM_ESBPMSTAT_ALLOC1USED_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_ESBPMSTAT *****/
const ru_reg_rec QM_ESBPMSTAT_REG =
{
    "ESBPMSTAT",
#if RU_INCLUDE_DESC
    "ESBPM_STAT Register",
    "status regiters related to esbpm if\n",
#endif
    32,
    { QM_ESBPMSTAT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1984,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_ESBPMSTAT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_ESBPMSTAT2, TYPE: Type_QM_TOP_QM_DEBUG_ESBPMSTAT2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_BUF_CNT *****/
const ru_field_rec QM_ESBPMSTAT2_ESBPM_BUF_CNT_FIELD =
{
    "ESBPM_BUF_CNT",
#if RU_INCLUDE_DESC
    "",
    "esbpm buffers counter - inc on buffer request, dec on i_sbpm_bn_free_ind_out indication from esbpm.\n",
#endif
    { QM_ESBPMSTAT2_ESBPM_BUF_CNT_FIELD_MASK },
    { QM_ESBPMSTAT2_ESBPM_BUF_CNT_FIELD_WIDTH },
    { QM_ESBPMSTAT2_ESBPM_BUF_CNT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SBPM_THR_STAT *****/
const ru_field_rec QM_ESBPMSTAT2_SBPM_THR_STAT_FIELD =
{
    "SBPM_THR_STAT",
#if RU_INCLUDE_DESC
    "",
    "esbpm thr status 2b:\nsbpm_thr_stat[0] = Empty (qm)\nsbpm_thr_stat[1] = High (qm)\n",
#endif
    { QM_ESBPMSTAT2_SBPM_THR_STAT_FIELD_MASK },
    { QM_ESBPMSTAT2_SBPM_THR_STAT_FIELD_WIDTH },
    { QM_ESBPMSTAT2_SBPM_THR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_ESBPMSTAT2_FIELDS[] =
{
    &QM_ESBPMSTAT2_ESBPM_BUF_CNT_FIELD,
    &QM_ESBPMSTAT2_SBPM_THR_STAT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_ESBPMSTAT2 *****/
const ru_reg_rec QM_ESBPMSTAT2_REG =
{
    "ESBPMSTAT2",
#if RU_INCLUDE_DESC
    "ESBPM_STAT2 Register",
    "status regiters related to esbpm buffers and thr\n",
#endif
    32,
    { QM_ESBPMSTAT2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1985,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_ESBPMSTAT2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_DDR_BURST_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_DDR_BURST_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_DDR_BURST_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_DDR_BURST_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_DDR_BURST_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_DDR_BURST_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_DDR_BURST_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_DDR_BURST_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_DDR_BURST_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_DDR_BURST_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_DDR_BURST_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_DDR_BURST_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_DDR_BURST_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_DDR_BURST_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_DDR_BURST_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_DDR_BURST_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_DDR_BURST_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_DDR_BURST_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_DDR_BURST_FIFO_STATUS *****/
const ru_reg_rec QM_CM_DDR_BURST_FIFO_STATUS_REG =
{
    "CM_DDR_BURST_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_DDR_BURST_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_DDR_BURST_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1986,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_DDR_BURST_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_PSR_BURST_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_PSR_BURST_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_PSR_BURST_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_PSR_BURST_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_PSR_BURST_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_PSR_BURST_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_PSR_BURST_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_PSR_BURST_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_PSR_BURST_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_PSR_BURST_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_PSR_BURST_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_PSR_BURST_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_PSR_BURST_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_PSR_BURST_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_PSR_BURST_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_PSR_BURST_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_PSR_BURST_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_PSR_BURST_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_PSR_BURST_FIFO_STATUS *****/
const ru_reg_rec QM_CM_PSR_BURST_FIFO_STATUS_REG =
{
    "CM_PSR_BURST_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_PSR_BURST_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_PSR_BURST_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1987,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_PSR_BURST_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_PSR_WR_PD_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_PSR_WR_PD_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_PSR_WR_PD_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_PSR_WR_PD_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_PSR_WR_PD_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_PSR_WR_PD_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_PSR_WR_PD_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_PSR_WR_PD_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_PSR_WR_PD_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_PSR_WR_PD_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_PSR_WR_PD_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_PSR_WR_PD_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_PSR_WR_PD_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_PSR_WR_PD_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_PSR_WR_PD_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_PSR_WR_PD_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_PSR_WR_PD_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_PSR_WR_PD_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_PSR_WR_PD_FIFO_STATUS *****/
const ru_reg_rec QM_CM_PSR_WR_PD_FIFO_STATUS_REG =
{
    "CM_PSR_WR_PD_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_PSR_WR_PD_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_PSR_WR_PD_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1988,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_PSR_WR_PD_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_SEC_BN_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_SEC_BN_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_SEC_BN_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_SEC_BN_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_SEC_BN_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_SEC_BN_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_SEC_BN_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_SEC_BN_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_SEC_BN_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_SEC_BN_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_SEC_BN_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_SEC_BN_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_SEC_BN_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_SEC_BN_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_SEC_BN_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_SEC_BN_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_SEC_BN_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_SEC_BN_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_SEC_BN_FIFO_STATUS *****/
const ru_reg_rec QM_CM_SEC_BN_FIFO_STATUS_REG =
{
    "CM_SEC_BN_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_SEC_BN_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_SEC_BN_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1989,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_SEC_BN_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_ING_RD_BUF_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_ING_RD_BUF_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_ING_RD_BUF_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_ING_RD_BUF_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_ING_RD_BUF_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_ING_RD_BUF_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_ING_RD_BUF_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_ING_RD_BUF_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_ING_RD_BUF_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_ING_RD_BUF_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_ING_RD_BUF_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_ING_RD_BUF_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_ING_RD_BUF_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_ING_RD_BUF_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_ING_RD_BUF_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_ING_RD_BUF_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_ING_RD_BUF_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_ING_RD_BUF_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_ING_RD_BUF_FIFO_STATUS *****/
const ru_reg_rec QM_CM_ING_RD_BUF_FIFO_STATUS_REG =
{
    "CM_ING_RD_BUF_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_ING_RD_BUF_FIFO_STATUS 0..8 Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_ING_RD_BUF_FIFO_STATUS_REG_OFFSET },
    { QM_CM_ING_RD_BUF_FIFO_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1990,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_ING_RD_BUF_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CBPM_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_CBPM_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_CBPM_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_CBPM_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_CBPM_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_CBPM_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_CBPM_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_CBPM_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_CBPM_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_CBPM_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_CBPM_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_CBPM_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_CBPM_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_CBPM_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CBPM_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_CBPM_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_CBPM_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_CBPM_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CBPM_FIFO_STATUS *****/
const ru_reg_rec QM_CM_CBPM_FIFO_STATUS_REG =
{
    "CM_CBPM_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_CBPM_FIFO_STATUS Register",
    "Holds the Copy Machine Cache Status\n",
#endif
    32,
    { QM_CM_CBPM_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1991,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_CBPM_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_EGR_WRR_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_EGR_WRR_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR0_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR0_WRR_STAT_FIELD =
{
    "EGR0_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR0_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR0_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR0_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR1_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR1_WRR_STAT_FIELD =
{
    "EGR1_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR1_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR1_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR1_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR2_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR2_WRR_STAT_FIELD =
{
    "EGR2_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR2_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR2_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR2_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR3_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR3_WRR_STAT_FIELD =
{
    "EGR3_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR3_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR3_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR3_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR4_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR4_WRR_STAT_FIELD =
{
    "EGR4_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR4_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR4_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR4_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR5_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR5_WRR_STAT_FIELD =
{
    "EGR5_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR5_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR5_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR5_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR6_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR6_WRR_STAT_FIELD =
{
    "EGR6_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR6_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR6_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR6_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR7_WRR_STAT *****/
const ru_field_rec QM_CM_EGR_WRR_STATUS_EGR7_WRR_STAT_FIELD =
{
    "EGR7_WRR_STAT",
#if RU_INCLUDE_DESC
    "",
    "egress wrr stat\n",
#endif
    { QM_CM_EGR_WRR_STATUS_EGR7_WRR_STAT_FIELD_MASK },
    { QM_CM_EGR_WRR_STATUS_EGR7_WRR_STAT_FIELD_WIDTH },
    { QM_CM_EGR_WRR_STATUS_EGR7_WRR_STAT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_EGR_WRR_STATUS_FIELDS[] =
{
    &QM_CM_EGR_WRR_STATUS_EGR0_WRR_STAT_FIELD,
    &QM_CM_EGR_WRR_STATUS_EGR1_WRR_STAT_FIELD,
    &QM_CM_EGR_WRR_STATUS_EGR2_WRR_STAT_FIELD,
    &QM_CM_EGR_WRR_STATUS_EGR3_WRR_STAT_FIELD,
    &QM_CM_EGR_WRR_STATUS_EGR4_WRR_STAT_FIELD,
    &QM_CM_EGR_WRR_STATUS_EGR5_WRR_STAT_FIELD,
    &QM_CM_EGR_WRR_STATUS_EGR6_WRR_STAT_FIELD,
    &QM_CM_EGR_WRR_STATUS_EGR7_WRR_STAT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_EGR_WRR_STATUS *****/
const ru_reg_rec QM_CM_EGR_WRR_STATUS_REG =
{
    "CM_EGR_WRR_STATUS",
#if RU_INCLUDE_DESC
    "CM_EGR_WRR_STATUS Register",
    "status registers for CM egress WRR\n",
#endif
    32,
    { QM_CM_EGR_WRR_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1992,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    QM_CM_EGR_WRR_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_DDR_EGR_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_DDR_EGR_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_DDR_EGR_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_DDR_EGR_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_DDR_EGR_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_DDR_EGR_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_DDR_EGR_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_DDR_EGR_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_DDR_EGR_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_DDR_EGR_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_DDR_EGR_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_DDR_EGR_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_DDR_EGR_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_DDR_EGR_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_DDR_EGR_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_DDR_EGR_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_DDR_EGR_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_DDR_EGR_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_DDR_EGR_FIFO_STATUS *****/
const ru_reg_rec QM_CM_DDR_EGR_FIFO_STATUS_REG =
{
    "CM_DDR_EGR_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_DDR_EGR_FIFO_STATUS 0..7 Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_DDR_EGR_FIFO_STATUS_REG_OFFSET },
    { QM_CM_DDR_EGR_FIFO_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1993,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_DDR_EGR_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_PSR_EGR_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_PSR_EGR_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_PSR_EGR_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_PSR_EGR_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_PSR_EGR_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_PSR_EGR_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_PSR_EGR_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_CM_PSR_EGR_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_PSR_EGR_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_PSR_EGR_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_PSR_EGR_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_CM_PSR_EGR_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_PSR_EGR_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_PSR_EGR_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_PSR_EGR_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_PSR_EGR_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_PSR_EGR_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_PSR_EGR_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_PSR_EGR_FIFO_STATUS *****/
const ru_reg_rec QM_CM_PSR_EGR_FIFO_STATUS_REG =
{
    "CM_PSR_EGR_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_PSR_EGR_FIFO_STATUS 0..7 Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_CM_PSR_EGR_FIFO_STATUS_REG_OFFSET },
    { QM_CM_PSR_EGR_FIFO_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1994,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_PSR_EGR_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_TR_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_CM_TR_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_CM_TR_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_CM_TR_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_CM_TR_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_CM_TR_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_CM_TR_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "FIFO Empty\n",
#endif
    { QM_CM_TR_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_CM_TR_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_CM_TR_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_CM_TR_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "FIFO Full\n",
#endif
    { QM_CM_TR_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_CM_TR_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_CM_TR_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACTUAL_PHASE *****/
const ru_field_rec QM_CM_TR_FIFO_STATUS_ACTUAL_PHASE_FIELD =
{
    "ACTUAL_PHASE",
#if RU_INCLUDE_DESC
    "",
    "TRF Actual phase value\n",
#endif
    { QM_CM_TR_FIFO_STATUS_ACTUAL_PHASE_FIELD_MASK },
    { QM_CM_TR_FIFO_STATUS_ACTUAL_PHASE_FIELD_WIDTH },
    { QM_CM_TR_FIFO_STATUS_ACTUAL_PHASE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_ID *****/
const ru_field_rec QM_CM_TR_FIFO_STATUS_QUEUE_ID_FIELD =
{
    "QUEUE_ID",
#if RU_INCLUDE_DESC
    "",
    "QM queue id\n",
#endif
    { QM_CM_TR_FIFO_STATUS_QUEUE_ID_FIELD_MASK },
    { QM_CM_TR_FIFO_STATUS_QUEUE_ID_FIELD_WIDTH },
    { QM_CM_TR_FIFO_STATUS_QUEUE_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: START_PHASE *****/
const ru_field_rec QM_CM_TR_FIFO_STATUS_START_PHASE_FIELD =
{
    "START_PHASE",
#if RU_INCLUDE_DESC
    "",
    "TRF Start phase toggle value\n",
#endif
    { QM_CM_TR_FIFO_STATUS_START_PHASE_FIELD_MASK },
    { QM_CM_TR_FIFO_STATUS_START_PHASE_FIELD_WIDTH },
    { QM_CM_TR_FIFO_STATUS_START_PHASE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_TR_FIFO_STATUS_FIELDS[] =
{
    &QM_CM_TR_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_CM_TR_FIFO_STATUS_EMPTY_FIELD,
    &QM_CM_TR_FIFO_STATUS_FULL_FIELD,
    &QM_CM_TR_FIFO_STATUS_ACTUAL_PHASE_FIELD,
    &QM_CM_TR_FIFO_STATUS_QUEUE_ID_FIELD,
    &QM_CM_TR_FIFO_STATUS_START_PHASE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_TR_FIFO_STATUS *****/
const ru_reg_rec QM_CM_TR_FIFO_STATUS_REG =
{
    "CM_TR_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "CM_TR_FIFO_STATUS 0..3 Register",
    "Holds the Transition FIFO Status\n",
#endif
    32,
    { QM_CM_TR_FIFO_STATUS_REG_OFFSET },
    { QM_CM_TR_FIFO_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    1995,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    6,
    QM_CM_TR_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB_ROUTE_OVR_ADDR, TYPE: Type_QM_TOP_QM_DEBUG_BB_ROUTE_OVR_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ADDR *****/
const ru_field_rec QM_BB_ROUTE_OVR_ADDR_ADDR_FIELD =
{
    "ADDR",
#if RU_INCLUDE_DESC
    "",
    "Route Address\n",
#endif
    { QM_BB_ROUTE_OVR_ADDR_ADDR_FIELD_MASK },
    { QM_BB_ROUTE_OVR_ADDR_ADDR_FIELD_WIDTH },
    { QM_BB_ROUTE_OVR_ADDR_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB_ROUTE_OVR_ADDR_FIELDS[] =
{
    &QM_BB_ROUTE_OVR_ADDR_ADDR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB_ROUTE_OVR_ADDR *****/
const ru_reg_rec QM_BB_ROUTE_OVR_ADDR_REG =
{
    "BB_ROUTE_OVR_ADDR",
#if RU_INCLUDE_DESC
    "BB_ROUTE_OVR_ADDR 0..3 Register",
    "BB ROUTE Override address:\n0 - for Ingress, ESBPM/FPM - Alloc, Alloc reply\n1 - for Egress, GSU/Runners - PD Write, PD credit free, UF write+Wakeup, UF credit free\n2 - for Ingress, REORDER / Dispatcher - PD write, PD credit. rmt fifos\n3 - for Ingress, ESBPM/FPM - Connect, Connect reply\n",
#endif
    32,
    { QM_BB_ROUTE_OVR_ADDR_REG_OFFSET },
    { QM_BB_ROUTE_OVR_ADDR_REG_RAM_CNT, 4 },
    { 0, 0 },
    1996,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_BB_ROUTE_OVR_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_BBHTX_BB_ROUTE_OVR_ADDR, TYPE: Type_QM_TOP_QM_DEBUG_CM_BBHTX_BB_ROUTE_OVR_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ADDR *****/
const ru_field_rec QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_ADDR_FIELD =
{
    "ADDR",
#if RU_INCLUDE_DESC
    "",
    "Route Address\n",
#endif
    { QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_ADDR_FIELD_MASK },
    { QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_ADDR_FIELD_WIDTH },
    { QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_FIELDS[] =
{
    &QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_ADDR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_BBHTX_BB_ROUTE_OVR_ADDR *****/
const ru_reg_rec QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_REG =
{
    "CM_BBHTX_BB_ROUTE_OVR_ADDR",
#if RU_INCLUDE_DESC
    "CM_BBHTX_BB_ROUTE_OVR_ADDR 0..8 Register",
    "BB ROUTE Override address :\n0 - for QM_TOP\n1 - for RNR_GRID\n",
#endif
    32,
    { QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_REG_OFFSET },
    { QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_REG_RAM_CNT, 4 },
    { 0, 0 },
    1997,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_FLL_MEM_WR_PTR, TYPE: Type_QM_TOP_QM_DEBUG_DQM_FLL_MEM_WR_PTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PTR *****/
const ru_field_rec QM_DQM_FLL_MEM_WR_PTR_PTR_FIELD =
{
    "PTR",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Memory write pointer\n",
#endif
    { QM_DQM_FLL_MEM_WR_PTR_PTR_FIELD_MASK },
    { QM_DQM_FLL_MEM_WR_PTR_PTR_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_WR_PTR_PTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PTR_WRAP *****/
const ru_field_rec QM_DQM_FLL_MEM_WR_PTR_PTR_WRAP_FIELD =
{
    "PTR_WRAP",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Memory write pointer Wrap\n",
#endif
    { QM_DQM_FLL_MEM_WR_PTR_PTR_WRAP_FIELD_MASK },
    { QM_DQM_FLL_MEM_WR_PTR_PTR_WRAP_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_WR_PTR_PTR_WRAP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ALMST_FULL *****/
const ru_field_rec QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_FIELD =
{
    "ALMST_FULL",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Almost Full indication status\n",
#endif
    { QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_FIELD_MASK },
    { QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ALMST_FULL_STK *****/
const ru_field_rec QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_STK_FIELD =
{
    "ALMST_FULL_STK",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Almost Full indication sticky bit\n",
#endif
    { QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_STK_FIELD_MASK },
    { QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_STK_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_STK_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_FLL_MEM_WR_PTR_FIELDS[] =
{
    &QM_DQM_FLL_MEM_WR_PTR_PTR_FIELD,
    &QM_DQM_FLL_MEM_WR_PTR_PTR_WRAP_FIELD,
    &QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_FIELD,
    &QM_DQM_FLL_MEM_WR_PTR_ALMST_FULL_STK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_FLL_MEM_WR_PTR *****/
const ru_reg_rec QM_DQM_FLL_MEM_WR_PTR_REG =
{
    "DQM_FLL_MEM_WR_PTR",
#if RU_INCLUDE_DESC
    "DQM_FLL_MEM_WR_PTR Register",
    "DQM BD FLL Memory write pointer\n",
#endif
    32,
    { QM_DQM_FLL_MEM_WR_PTR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1998,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_DQM_FLL_MEM_WR_PTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_FLL_MEM_RD_PTR, TYPE: Type_QM_TOP_QM_DEBUG_DQM_FLL_MEM_RD_PTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PTR *****/
const ru_field_rec QM_DQM_FLL_MEM_RD_PTR_PTR_FIELD =
{
    "PTR",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Memory read pointer\n",
#endif
    { QM_DQM_FLL_MEM_RD_PTR_PTR_FIELD_MASK },
    { QM_DQM_FLL_MEM_RD_PTR_PTR_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_RD_PTR_PTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PTR_WRAP *****/
const ru_field_rec QM_DQM_FLL_MEM_RD_PTR_PTR_WRAP_FIELD =
{
    "PTR_WRAP",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Memory read pointer Wrap\n",
#endif
    { QM_DQM_FLL_MEM_RD_PTR_PTR_WRAP_FIELD_MASK },
    { QM_DQM_FLL_MEM_RD_PTR_PTR_WRAP_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_RD_PTR_PTR_WRAP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ALMST_FULL *****/
const ru_field_rec QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_FIELD =
{
    "ALMST_FULL",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Almost Full indication status\n",
#endif
    { QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_FIELD_MASK },
    { QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ALMST_FULL_STK *****/
const ru_field_rec QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_STK_FIELD =
{
    "ALMST_FULL_STK",
#if RU_INCLUDE_DESC
    "",
    "DQM BD FLL Almost Full indication sticky bit\n",
#endif
    { QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_STK_FIELD_MASK },
    { QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_STK_FIELD_WIDTH },
    { QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_STK_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_FLL_MEM_RD_PTR_FIELDS[] =
{
    &QM_DQM_FLL_MEM_RD_PTR_PTR_FIELD,
    &QM_DQM_FLL_MEM_RD_PTR_PTR_WRAP_FIELD,
    &QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_FIELD,
    &QM_DQM_FLL_MEM_RD_PTR_ALMST_FULL_STK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_FLL_MEM_RD_PTR *****/
const ru_reg_rec QM_DQM_FLL_MEM_RD_PTR_REG =
{
    "DQM_FLL_MEM_RD_PTR",
#if RU_INCLUDE_DESC
    "DQM_FLL_MEM_RD_PTR Register",
    "DQM BD FLL Memory read pointer\n",
#endif
    32,
    { QM_DQM_FLL_MEM_RD_PTR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    1999,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_DQM_FLL_MEM_RD_PTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_FLL_BUF_AVLBL, TYPE: Type_QM_TOP_QM_DEBUG_DQM_FLL_BUF_AVLBL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BUF *****/
const ru_field_rec QM_DQM_FLL_BUF_AVLBL_BUF_FIELD =
{
    "BUF",
#if RU_INCLUDE_DESC
    "",
    "DQM Number of BD FLL Memory available buffers\n",
#endif
    { QM_DQM_FLL_BUF_AVLBL_BUF_FIELD_MASK },
    { QM_DQM_FLL_BUF_AVLBL_BUF_FIELD_WIDTH },
    { QM_DQM_FLL_BUF_AVLBL_BUF_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_FLL_BUF_AVLBL_FIELDS[] =
{
    &QM_DQM_FLL_BUF_AVLBL_BUF_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_FLL_BUF_AVLBL *****/
const ru_reg_rec QM_DQM_FLL_BUF_AVLBL_REG =
{
    "DQM_FLL_BUF_AVLBL",
#if RU_INCLUDE_DESC
    "DQM_FLL_BUF_AVLBL Register",
    "DQM Number of BD FLL Memory available buffer (each buffer represents 4 PDs)\n",
#endif
    32,
    { QM_DQM_FLL_BUF_AVLBL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2000,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_FLL_BUF_AVLBL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_FLL_BUF_AVLBL_MIN, TYPE: Type_QM_TOP_QM_DEBUG_DQM_FLL_BUF_AVLBL_MIN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BUF *****/
const ru_field_rec QM_DQM_FLL_BUF_AVLBL_MIN_BUF_FIELD =
{
    "BUF",
#if RU_INCLUDE_DESC
    "",
    "DQM Minimum Number of BD FLL Memory available buffers\n",
#endif
    { QM_DQM_FLL_BUF_AVLBL_MIN_BUF_FIELD_MASK },
    { QM_DQM_FLL_BUF_AVLBL_MIN_BUF_FIELD_WIDTH },
    { QM_DQM_FLL_BUF_AVLBL_MIN_BUF_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_FLL_BUF_AVLBL_MIN_FIELDS[] =
{
    &QM_DQM_FLL_BUF_AVLBL_MIN_BUF_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_FLL_BUF_AVLBL_MIN *****/
const ru_reg_rec QM_DQM_FLL_BUF_AVLBL_MIN_REG =
{
    "DQM_FLL_BUF_AVLBL_MIN",
#if RU_INCLUDE_DESC
    "DQM_FLL_BUF_AVLBL_MIN Register",
    "DQM Minimum Number of BD FLL Memory available buffers reached (each buffer represents 4 PDs)\n",
#endif
    32,
    { QM_DQM_FLL_BUF_AVLBL_MIN_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2001,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_FLL_BUF_AVLBL_MIN_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_DBG_CNTR_CFG, TYPE: Type_QM_TOP_QM_DEBUG_DQM_DBG_CNTR_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE *****/
const ru_field_rec QM_DQM_DBG_CNTR_CFG_QUEUE_FIELD =
{
    "QUEUE",
#if RU_INCLUDE_DESC
    "",
    "Queue number to count\n",
#endif
    { QM_DQM_DBG_CNTR_CFG_QUEUE_FIELD_MASK },
    { QM_DQM_DBG_CNTR_CFG_QUEUE_FIELD_WIDTH },
    { QM_DQM_DBG_CNTR_CFG_QUEUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_ALL *****/
const ru_field_rec QM_DQM_DBG_CNTR_CFG_QUEUE_ALL_FIELD =
{
    "QUEUE_ALL",
#if RU_INCLUDE_DESC
    "",
    "Count all queues\n",
#endif
    { QM_DQM_DBG_CNTR_CFG_QUEUE_ALL_FIELD_MASK },
    { QM_DQM_DBG_CNTR_CFG_QUEUE_ALL_FIELD_WIDTH },
    { QM_DQM_DBG_CNTR_CFG_QUEUE_ALL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: STALL_TYPE *****/
const ru_field_rec QM_DQM_DBG_CNTR_CFG_STALL_TYPE_FIELD =
{
    "STALL_TYPE",
#if RU_INCLUDE_DESC
    "",
    "Stall type to count\n000 - BD_next mem stall\n001 - PD mem stall\n010 - Tail mem stall\n011 - FLL mem stall\n100 - Head mem stall\n101 - HT Pop stall\n110 - HT Push stall\n\n",
#endif
    { QM_DQM_DBG_CNTR_CFG_STALL_TYPE_FIELD_MASK },
    { QM_DQM_DBG_CNTR_CFG_STALL_TYPE_FIELD_WIDTH },
    { QM_DQM_DBG_CNTR_CFG_STALL_TYPE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: STALL_ALL *****/
const ru_field_rec QM_DQM_DBG_CNTR_CFG_STALL_ALL_FIELD =
{
    "STALL_ALL",
#if RU_INCLUDE_DESC
    "",
    "Count all stall types\n",
#endif
    { QM_DQM_DBG_CNTR_CFG_STALL_ALL_FIELD_MASK },
    { QM_DQM_DBG_CNTR_CFG_STALL_ALL_FIELD_WIDTH },
    { QM_DQM_DBG_CNTR_CFG_STALL_ALL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DBG_EN *****/
const ru_field_rec QM_DQM_DBG_CNTR_CFG_DBG_EN_FIELD =
{
    "DBG_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable Debug counters\n",
#endif
    { QM_DQM_DBG_CNTR_CFG_DBG_EN_FIELD_MASK },
    { QM_DQM_DBG_CNTR_CFG_DBG_EN_FIELD_WIDTH },
    { QM_DQM_DBG_CNTR_CFG_DBG_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_DBG_CNTR_CFG_FIELDS[] =
{
    &QM_DQM_DBG_CNTR_CFG_QUEUE_FIELD,
    &QM_DQM_DBG_CNTR_CFG_QUEUE_ALL_FIELD,
    &QM_DQM_DBG_CNTR_CFG_STALL_TYPE_FIELD,
    &QM_DQM_DBG_CNTR_CFG_STALL_ALL_FIELD,
    &QM_DQM_DBG_CNTR_CFG_DBG_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_DBG_CNTR_CFG *****/
const ru_reg_rec QM_DQM_DBG_CNTR_CFG_REG =
{
    "DQM_DBG_CNTR_CFG",
#if RU_INCLUDE_DESC
    "DQM_DBG_CNTR_CFG Register",
    "DQM Debug Counters configuration\n",
#endif
    32,
    { QM_DQM_DBG_CNTR_CFG_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2002,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    QM_DQM_DBG_CNTR_CFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_DBG_PUSH_ACK_CNTR, TYPE: Type_QM_TOP_QM_DEBUG_DQM_DBG_PUSH_ACK_CNTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNTR *****/
const ru_field_rec QM_DQM_DBG_PUSH_ACK_CNTR_CNTR_FIELD =
{
    "CNTR",
#if RU_INCLUDE_DESC
    "",
    "Counter value\n",
#endif
    { QM_DQM_DBG_PUSH_ACK_CNTR_CNTR_FIELD_MASK },
    { QM_DQM_DBG_PUSH_ACK_CNTR_CNTR_FIELD_WIDTH },
    { QM_DQM_DBG_PUSH_ACK_CNTR_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_DBG_PUSH_ACK_CNTR_FIELDS[] =
{
    &QM_DQM_DBG_PUSH_ACK_CNTR_CNTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_DBG_PUSH_ACK_CNTR *****/
const ru_reg_rec QM_DQM_DBG_PUSH_ACK_CNTR_REG =
{
    "DQM_DBG_PUSH_ACK_CNTR",
#if RU_INCLUDE_DESC
    "DQM_DBG_PUSH_ACK_CNTR Register",
    "DQM Debug Push ACK counter\n",
#endif
    32,
    { QM_DQM_DBG_PUSH_ACK_CNTR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2003,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_DBG_PUSH_ACK_CNTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_DBG_PUSH_DONE_CNTR, TYPE: Type_QM_TOP_QM_DEBUG_DQM_DBG_PUSH_DONE_CNTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNTR *****/
const ru_field_rec QM_DQM_DBG_PUSH_DONE_CNTR_CNTR_FIELD =
{
    "CNTR",
#if RU_INCLUDE_DESC
    "",
    "Counter value\n",
#endif
    { QM_DQM_DBG_PUSH_DONE_CNTR_CNTR_FIELD_MASK },
    { QM_DQM_DBG_PUSH_DONE_CNTR_CNTR_FIELD_WIDTH },
    { QM_DQM_DBG_PUSH_DONE_CNTR_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_DBG_PUSH_DONE_CNTR_FIELDS[] =
{
    &QM_DQM_DBG_PUSH_DONE_CNTR_CNTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_DBG_PUSH_DONE_CNTR *****/
const ru_reg_rec QM_DQM_DBG_PUSH_DONE_CNTR_REG =
{
    "DQM_DBG_PUSH_DONE_CNTR",
#if RU_INCLUDE_DESC
    "DQM_DBG_PUSH_DONE_CNTR Register",
    "DQM Debug Push Done counter\n",
#endif
    32,
    { QM_DQM_DBG_PUSH_DONE_CNTR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2004,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_DBG_PUSH_DONE_CNTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_DBG_POP_REQ_CNTR, TYPE: Type_QM_TOP_QM_DEBUG_DQM_DBG_POP_REQ_CNTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNTR *****/
const ru_field_rec QM_DQM_DBG_POP_REQ_CNTR_CNTR_FIELD =
{
    "CNTR",
#if RU_INCLUDE_DESC
    "",
    "Counter value\n",
#endif
    { QM_DQM_DBG_POP_REQ_CNTR_CNTR_FIELD_MASK },
    { QM_DQM_DBG_POP_REQ_CNTR_CNTR_FIELD_WIDTH },
    { QM_DQM_DBG_POP_REQ_CNTR_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_DBG_POP_REQ_CNTR_FIELDS[] =
{
    &QM_DQM_DBG_POP_REQ_CNTR_CNTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_DBG_POP_REQ_CNTR *****/
const ru_reg_rec QM_DQM_DBG_POP_REQ_CNTR_REG =
{
    "DQM_DBG_POP_REQ_CNTR",
#if RU_INCLUDE_DESC
    "DQM_DBG_POP_REQ_CNTR Register",
    "DQM Debug Pop req counter\n",
#endif
    32,
    { QM_DQM_DBG_POP_REQ_CNTR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2005,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_DBG_POP_REQ_CNTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_DBG_POP_VLD_CNTR, TYPE: Type_QM_TOP_QM_DEBUG_DQM_DBG_POP_VLD_CNTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNTR *****/
const ru_field_rec QM_DQM_DBG_POP_VLD_CNTR_CNTR_FIELD =
{
    "CNTR",
#if RU_INCLUDE_DESC
    "",
    "Counter value\n",
#endif
    { QM_DQM_DBG_POP_VLD_CNTR_CNTR_FIELD_MASK },
    { QM_DQM_DBG_POP_VLD_CNTR_CNTR_FIELD_WIDTH },
    { QM_DQM_DBG_POP_VLD_CNTR_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_DBG_POP_VLD_CNTR_FIELDS[] =
{
    &QM_DQM_DBG_POP_VLD_CNTR_CNTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_DBG_POP_VLD_CNTR *****/
const ru_reg_rec QM_DQM_DBG_POP_VLD_CNTR_REG =
{
    "DQM_DBG_POP_VLD_CNTR",
#if RU_INCLUDE_DESC
    "DQM_DBG_POP_VLD_CNTR Register",
    "DQM Debug Pop Valid counter\n",
#endif
    32,
    { QM_DQM_DBG_POP_VLD_CNTR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2006,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_DBG_POP_VLD_CNTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_DBG_STALL_CNTR, TYPE: Type_QM_TOP_QM_DEBUG_DQM_DBG_STALL_CNTR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNTR *****/
const ru_field_rec QM_DQM_DBG_STALL_CNTR_CNTR_FIELD =
{
    "CNTR",
#if RU_INCLUDE_DESC
    "",
    "Counter value\n",
#endif
    { QM_DQM_DBG_STALL_CNTR_CNTR_FIELD_MASK },
    { QM_DQM_DBG_STALL_CNTR_CNTR_FIELD_WIDTH },
    { QM_DQM_DBG_STALL_CNTR_CNTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_DBG_STALL_CNTR_FIELDS[] =
{
    &QM_DQM_DBG_STALL_CNTR_CNTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_DBG_STALL_CNTR *****/
const ru_reg_rec QM_DQM_DBG_STALL_CNTR_REG =
{
    "DQM_DBG_STALL_CNTR",
#if RU_INCLUDE_DESC
    "DQM_DBG_STALL_CNTR Register",
    "DQM Debug Stall counter\n",
#endif
    32,
    { QM_DQM_DBG_STALL_CNTR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2007,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DQM_DBG_STALL_CNTR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB0_ING_FREE_MSG_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_BB0_ING_FREE_MSG_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_BB0_ING_FREE_MSG_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_BB0_ING_FREE_MSG_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_BB0_ING_FREE_MSG_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB0_ING_FREE_MSG_FIFO_STATUS_FIELDS[] =
{
    &QM_BB0_ING_FREE_MSG_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_BB0_ING_FREE_MSG_FIFO_STATUS_EMPTY_FIELD,
    &QM_BB0_ING_FREE_MSG_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB0_ING_FREE_MSG_FIFO_STATUS *****/
const ru_reg_rec QM_BB0_ING_FREE_MSG_FIFO_STATUS_REG =
{
    "BB0_ING_FREE_MSG_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "BB0_ING_FREE_MSG_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_BB0_ING_FREE_MSG_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2008,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_BB0_ING_FREE_MSG_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DQM_POP_PD_DATA_FIFO_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_DQM_POP_PD_DATA_FIFO_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USED_WORDS *****/
const ru_field_rec QM_DQM_POP_PD_DATA_FIFO_STATUS_USED_WORDS_FIELD =
{
    "USED_WORDS",
#if RU_INCLUDE_DESC
    "",
    "Used words\n",
#endif
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_USED_WORDS_FIELD_MASK },
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_USED_WORDS_FIELD_WIDTH },
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_USED_WORDS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EMPTY *****/
const ru_field_rec QM_DQM_POP_PD_DATA_FIFO_STATUS_EMPTY_FIELD =
{
    "EMPTY",
#if RU_INCLUDE_DESC
    "",
    "Empty\n",
#endif
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_EMPTY_FIELD_MASK },
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_EMPTY_FIELD_WIDTH },
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_EMPTY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FULL *****/
const ru_field_rec QM_DQM_POP_PD_DATA_FIFO_STATUS_FULL_FIELD =
{
    "FULL",
#if RU_INCLUDE_DESC
    "",
    "Full\n",
#endif
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_FULL_FIELD_MASK },
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_FULL_FIELD_WIDTH },
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_FULL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DQM_POP_PD_DATA_FIFO_STATUS_FIELDS[] =
{
    &QM_DQM_POP_PD_DATA_FIFO_STATUS_USED_WORDS_FIELD,
    &QM_DQM_POP_PD_DATA_FIFO_STATUS_EMPTY_FIELD,
    &QM_DQM_POP_PD_DATA_FIFO_STATUS_FULL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DQM_POP_PD_DATA_FIFO_STATUS *****/
const ru_reg_rec QM_DQM_POP_PD_DATA_FIFO_STATUS_REG =
{
    "DQM_POP_PD_DATA_FIFO_STATUS",
#if RU_INCLUDE_DESC
    "DQM_POP_PD_DATA_FIFO_STATUS Register",
    "Holds the FIFO Status\n",
#endif
    32,
    { QM_DQM_POP_PD_DATA_FIFO_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2009,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_DQM_POP_PD_DATA_FIFO_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_MC_FIRST_CNT, TYPE: Type_QM_TOP_QM_DEBUG_MC_FIRST_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_MC_FIRST_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_MC_FIRST_CNT_COUNTER_FIELD_MASK },
    { QM_MC_FIRST_CNT_COUNTER_FIELD_WIDTH },
    { QM_MC_FIRST_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_MC_FIRST_CNT_FIELDS[] =
{
    &QM_MC_FIRST_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_MC_FIRST_CNT *****/
const ru_reg_rec QM_MC_FIRST_CNT_REG =
{
    "MC_FIRST_CNT",
#if RU_INCLUDE_DESC
    "MC_FIRST_CNT Register",
    "Counts the number of multicast first packets, only good pkts, not dropped.\n",
#endif
    32,
    { QM_MC_FIRST_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2010,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_MC_FIRST_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_MC_REP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_MC_REP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_MC_REP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_MC_REP_CNT_COUNTER_FIELD_MASK },
    { QM_MC_REP_CNT_COUNTER_FIELD_WIDTH },
    { QM_MC_REP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_MC_REP_CNT_FIELDS[] =
{
    &QM_MC_REP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_MC_REP_CNT *****/
const ru_reg_rec QM_MC_REP_CNT_REG =
{
    "MC_REP_CNT",
#if RU_INCLUDE_DESC
    "MC_REP_CNT Register",
    "Counts the number of multicast replications non-first packets, only good pkts, not dropped\n",
#endif
    32,
    { QM_MC_REP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2011,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_MC_REP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_MC_FIRST_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_MC_FIRST_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_MC_FIRST_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_MC_FIRST_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_MC_FIRST_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_MC_FIRST_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_MC_FIRST_DROP_CNT_FIELDS[] =
{
    &QM_MC_FIRST_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_MC_FIRST_DROP_CNT *****/
const ru_reg_rec QM_MC_FIRST_DROP_CNT_REG =
{
    "MC_FIRST_DROP_CNT",
#if RU_INCLUDE_DESC
    "MC_FIRST_DROP_CNT Register",
    "Counts the number of drops of multicast first packets\n",
#endif
    32,
    { QM_MC_FIRST_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2012,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_MC_FIRST_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_MC_BODY_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_MC_BODY_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_MC_BODY_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_MC_BODY_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_MC_BODY_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_MC_BODY_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_MC_BODY_DROP_CNT_FIELDS[] =
{
    &QM_MC_BODY_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_MC_BODY_DROP_CNT *****/
const ru_reg_rec QM_MC_BODY_DROP_CNT_REG =
{
    "MC_BODY_DROP_CNT",
#if RU_INCLUDE_DESC
    "MC_BODY_DROP_CNT Register",
    "Counts the number of drops of multicast body, due to null context when matching mc first was dropped (in lkup table)\n",
#endif
    32,
    { QM_MC_BODY_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2013,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_MC_BODY_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GLOBAL_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GLOBAL_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GLOBAL_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_GLOBAL_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_GLOBAL_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_DROP_CNT_FIELDS[] =
{
    &QM_GLOBAL_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_DROP_CNT *****/
const ru_reg_rec QM_GLOBAL_DROP_CNT_REG =
{
    "GLOBAL_DROP_CNT",
#if RU_INCLUDE_DESC
    "GLOBAL_DROP_CNT Register",
    "Counts the total number of ingress drops for any reason.\n",
#endif
    32,
    { QM_GLOBAL_DROP_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2014,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DROP_REQUEUE_PKT_CNT, TYPE: Type_QM_TOP_QM_DEBUG_DROP_REQUEUE_PKT_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_DROP_REQUEUE_PKT_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_DROP_REQUEUE_PKT_CNT_COUNTER_FIELD_MASK },
    { QM_DROP_REQUEUE_PKT_CNT_COUNTER_FIELD_WIDTH },
    { QM_DROP_REQUEUE_PKT_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DROP_REQUEUE_PKT_CNT_FIELDS[] =
{
    &QM_DROP_REQUEUE_PKT_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DROP_REQUEUE_PKT_CNT *****/
const ru_reg_rec QM_DROP_REQUEUE_PKT_CNT_REG =
{
    "DROP_REQUEUE_PKT_CNT",
#if RU_INCLUDE_DESC
    "DROP_REQUEUE_PKT_CNT Register",
    "Counts the total number of ingress drops of requeue pkts.\n",
#endif
    32,
    { QM_DROP_REQUEUE_PKT_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2015,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DROP_REQUEUE_PKT_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_DROP_REQUEUE_PD_CNT, TYPE: Type_QM_TOP_QM_DEBUG_DROP_REQUEUE_PD_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_DROP_REQUEUE_PD_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_DROP_REQUEUE_PD_CNT_COUNTER_FIELD_MASK },
    { QM_DROP_REQUEUE_PD_CNT_COUNTER_FIELD_WIDTH },
    { QM_DROP_REQUEUE_PD_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_DROP_REQUEUE_PD_CNT_FIELDS[] =
{
    &QM_DROP_REQUEUE_PD_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_DROP_REQUEUE_PD_CNT *****/
const ru_reg_rec QM_DROP_REQUEUE_PD_CNT_REG =
{
    "DROP_REQUEUE_PD_CNT",
#if RU_INCLUDE_DESC
    "DROP_REQUEUE_PD_CNT Register",
    "Counts the total number of ingress drops of requeue PDs.\n",
#endif
    32,
    { QM_DROP_REQUEUE_PD_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2016,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_DROP_REQUEUE_PD_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_TOTAL_VALID_PKT_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GLOBAL_TOTAL_VALID_PKT_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GLOBAL_TOTAL_VALID_PKT_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GLOBAL_TOTAL_VALID_PKT_CNT_COUNTER_FIELD_MASK },
    { QM_GLOBAL_TOTAL_VALID_PKT_CNT_COUNTER_FIELD_WIDTH },
    { QM_GLOBAL_TOTAL_VALID_PKT_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_TOTAL_VALID_PKT_CNT_FIELDS[] =
{
    &QM_GLOBAL_TOTAL_VALID_PKT_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_TOTAL_VALID_PKT_CNT *****/
const ru_reg_rec QM_GLOBAL_TOTAL_VALID_PKT_CNT_REG =
{
    "GLOBAL_TOTAL_VALID_PKT_CNT",
#if RU_INCLUDE_DESC
    "GLOBAL_TOTAL_VALID_PKT_CNT Register",
    "Counts the global total valid pkts in the QM for all queues\n",
#endif
    32,
    { QM_GLOBAL_TOTAL_VALID_PKT_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2017,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_TOTAL_VALID_PKT_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_TOTAL_VALID_PD_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GLOBAL_TOTAL_VALID_PD_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GLOBAL_TOTAL_VALID_PD_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GLOBAL_TOTAL_VALID_PD_CNT_COUNTER_FIELD_MASK },
    { QM_GLOBAL_TOTAL_VALID_PD_CNT_COUNTER_FIELD_WIDTH },
    { QM_GLOBAL_TOTAL_VALID_PD_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_TOTAL_VALID_PD_CNT_FIELDS[] =
{
    &QM_GLOBAL_TOTAL_VALID_PD_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_TOTAL_VALID_PD_CNT *****/
const ru_reg_rec QM_GLOBAL_TOTAL_VALID_PD_CNT_REG =
{
    "GLOBAL_TOTAL_VALID_PD_CNT",
#if RU_INCLUDE_DESC
    "GLOBAL_TOTAL_VALID_PD_CNT Register",
    "Counts the global total valid PDs in the QM for all queues\n",
#endif
    32,
    { QM_GLOBAL_TOTAL_VALID_PD_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2018,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_TOTAL_VALID_PD_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_DQM_VALID_PKT_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GLOBAL_DQM_VALID_PKT_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GLOBAL_DQM_VALID_PKT_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GLOBAL_DQM_VALID_PKT_CNT_COUNTER_FIELD_MASK },
    { QM_GLOBAL_DQM_VALID_PKT_CNT_COUNTER_FIELD_WIDTH },
    { QM_GLOBAL_DQM_VALID_PKT_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_DQM_VALID_PKT_CNT_FIELDS[] =
{
    &QM_GLOBAL_DQM_VALID_PKT_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_DQM_VALID_PKT_CNT *****/
const ru_reg_rec QM_GLOBAL_DQM_VALID_PKT_CNT_REG =
{
    "GLOBAL_DQM_VALID_PKT_CNT",
#if RU_INCLUDE_DESC
    "GLOBAL_DQM_VALID_PKT_CNT Register",
    "Counts the global DQM valid pkts in the DQM for all queues\n",
#endif
    32,
    { QM_GLOBAL_DQM_VALID_PKT_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2019,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_DQM_VALID_PKT_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_DQM_VALID_PD_CNT, TYPE: Type_QM_TOP_QM_DEBUG_GLOBAL_DQM_VALID_PD_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_GLOBAL_DQM_VALID_PD_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_GLOBAL_DQM_VALID_PD_CNT_COUNTER_FIELD_MASK },
    { QM_GLOBAL_DQM_VALID_PD_CNT_COUNTER_FIELD_WIDTH },
    { QM_GLOBAL_DQM_VALID_PD_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_DQM_VALID_PD_CNT_FIELDS[] =
{
    &QM_GLOBAL_DQM_VALID_PD_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_DQM_VALID_PD_CNT *****/
const ru_reg_rec QM_GLOBAL_DQM_VALID_PD_CNT_REG =
{
    "GLOBAL_DQM_VALID_PD_CNT",
#if RU_INCLUDE_DESC
    "GLOBAL_DQM_VALID_PD_CNT Register",
    "Counts the global DQM valid PDs in the DQM for all queues\n",
#endif
    32,
    { QM_GLOBAL_DQM_VALID_PD_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2020,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_DQM_VALID_PD_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_PD_CONG_BP_CYCLE_CNT, TYPE: Type_QM_TOP_QM_DEBUG_CM_PD_CONG_BP_CYCLE_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_CM_PD_CONG_BP_CYCLE_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_CM_PD_CONG_BP_CYCLE_CNT_COUNTER_FIELD_MASK },
    { QM_CM_PD_CONG_BP_CYCLE_CNT_COUNTER_FIELD_WIDTH },
    { QM_CM_PD_CONG_BP_CYCLE_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_PD_CONG_BP_CYCLE_CNT_FIELDS[] =
{
    &QM_CM_PD_CONG_BP_CYCLE_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_PD_CONG_BP_CYCLE_CNT *****/
const ru_reg_rec QM_CM_PD_CONG_BP_CYCLE_CNT_REG =
{
    "CM_PD_CONG_BP_CYCLE_CNT",
#if RU_INCLUDE_DESC
    "CM_PD_CONG_BP_CYCLE_CNT Register",
    "Counter of backpressure cycles during CM Input FIFO occupancy event.\ncm_input_pd_congestion_bp\n",
#endif
    32,
    { QM_CM_PD_CONG_BP_CYCLE_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2021,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_PD_CONG_BP_CYCLE_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_PREFETCH_BP_CYCLE_CNT, TYPE: Type_QM_TOP_QM_DEBUG_FPM_PREFETCH_BP_CYCLE_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_FPM_PREFETCH_BP_CYCLE_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_FPM_PREFETCH_BP_CYCLE_CNT_COUNTER_FIELD_MASK },
    { QM_FPM_PREFETCH_BP_CYCLE_CNT_COUNTER_FIELD_WIDTH },
    { QM_FPM_PREFETCH_BP_CYCLE_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_PREFETCH_BP_CYCLE_CNT_FIELDS[] =
{
    &QM_FPM_PREFETCH_BP_CYCLE_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_PREFETCH_BP_CYCLE_CNT *****/
const ru_reg_rec QM_FPM_PREFETCH_BP_CYCLE_CNT_REG =
{
    "FPM_PREFETCH_BP_CYCLE_CNT",
#if RU_INCLUDE_DESC
    "FPM_PREFETCH_BP_CYCLE_CNT Register",
    "Counter of backpressure cycles during FPM prefetch bp event.\nfpm_preftech_bp according to qm_fpm_pool_occupancy\n",
#endif
    32,
    { QM_FPM_PREFETCH_BP_CYCLE_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2022,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_PREFETCH_BP_CYCLE_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_ESBPM_BP_CYCLE_CNT, TYPE: Type_QM_TOP_QM_DEBUG_ESBPM_BP_CYCLE_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_ESBPM_BP_CYCLE_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_ESBPM_BP_CYCLE_CNT_COUNTER_FIELD_MASK },
    { QM_ESBPM_BP_CYCLE_CNT_COUNTER_FIELD_WIDTH },
    { QM_ESBPM_BP_CYCLE_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_ESBPM_BP_CYCLE_CNT_FIELDS[] =
{
    &QM_ESBPM_BP_CYCLE_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_ESBPM_BP_CYCLE_CNT *****/
const ru_reg_rec QM_ESBPM_BP_CYCLE_CNT_REG =
{
    "ESBPM_BP_CYCLE_CNT",
#if RU_INCLUDE_DESC
    "ESBPM_BP_CYCLE_CNT Register",
    "Counter of backpressure cycles during ESBPM prefetch bp event.\nesbpm_bp according to esbpm_if_qm_ing_alloc_fifo_occupancy\n",
#endif
    32,
    { QM_ESBPM_BP_CYCLE_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2023,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_ESBPM_BP_CYCLE_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE, TYPE: Type_QM_TOP_QM_DEBUG_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_COUNTER_FIELD_MASK },
    { QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_COUNTER_FIELD_WIDTH },
    { QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_FIELDS[] =
{
    &QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE *****/
const ru_reg_rec QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_REG =
{
    "QM_CTRL_BP_CYCLE_CNT_MAX_VALUE",
#if RU_INCLUDE_DESC
    "QM_CTRL_BP_CYCLE_CNT_MAX_VALUE Register",
    "Holds the max value of backpressure cycles counter during qm_ctrl_bp event, from assert to deassert (any bp cause).\nKeep the timer value (sticky) if its larger than the previous sticky value.\nOption to clear the register.\n",
#endif
    32,
    { QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2024,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_TRF_STATUS, TYPE: Type_QM_TOP_QM_DEBUG_TRF_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: USEDW_CNT *****/
const ru_field_rec QM_TRF_STATUS_USEDW_CNT_FIELD =
{
    "USEDW_CNT",
#if RU_INCLUDE_DESC
    "",
    "TRF used words counter\n",
#endif
    { QM_TRF_STATUS_USEDW_CNT_FIELD_MASK },
    { QM_TRF_STATUS_USEDW_CNT_FIELD_WIDTH },
    { QM_TRF_STATUS_USEDW_CNT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FSM_PS *****/
const ru_field_rec QM_TRF_STATUS_FSM_PS_FIELD =
{
    "FSM_PS",
#if RU_INCLUDE_DESC
    "",
    "TRF FSM current state:\nREADY            = 3d0\nTRF_ACTIVE       = 3d1\nWAIT_4_TRF_EMPTY = 3d2\nREVERT           = 3d3\nREVERT_WAIT_ST   = 3d4\n",
#endif
    { QM_TRF_STATUS_FSM_PS_FIELD_MASK },
    { QM_TRF_STATUS_FSM_PS_FIELD_WIDTH },
    { QM_TRF_STATUS_FSM_PS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: START_PHASE *****/
const ru_field_rec QM_TRF_STATUS_START_PHASE_FIELD =
{
    "START_PHASE",
#if RU_INCLUDE_DESC
    "",
    "TRF start phase toggle\n",
#endif
    { QM_TRF_STATUS_START_PHASE_FIELD_MASK },
    { QM_TRF_STATUS_START_PHASE_FIELD_WIDTH },
    { QM_TRF_STATUS_START_PHASE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_ID *****/
const ru_field_rec QM_TRF_STATUS_QUEUE_ID_FIELD =
{
    "QUEUE_ID",
#if RU_INCLUDE_DESC
    "",
    "TRF QM queue_id current value\n",
#endif
    { QM_TRF_STATUS_QUEUE_ID_FIELD_MASK },
    { QM_TRF_STATUS_QUEUE_ID_FIELD_WIDTH },
    { QM_TRF_STATUS_QUEUE_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_TRF_STATUS_FIELDS[] =
{
    &QM_TRF_STATUS_USEDW_CNT_FIELD,
    &QM_TRF_STATUS_FSM_PS_FIELD,
    &QM_TRF_STATUS_START_PHASE_FIELD,
    &QM_TRF_STATUS_QUEUE_ID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_TRF_STATUS *****/
const ru_reg_rec QM_TRF_STATUS_REG =
{
    "TRF_STATUS",
#if RU_INCLUDE_DESC
    "TRF_STATUS 0..3 Register",
    "Status of the TRFs (transition fifos) FSM, usedw cnt, start phase toggle, queue_id\n",
#endif
    32,
    { QM_TRF_STATUS_REG_OFFSET },
    { QM_TRF_STATUS_REG_RAM_CNT, 4 },
    { 0, 0 },
    2025,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_TRF_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_QM_ENG_SPARE_CONFIG, TYPE: Type_QM_TOP_QM_DEBUG_QM_ENG_SPARE_CONFIG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_QM_ENG_SPARE_CONFIG_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "Data\n",
#endif
    { QM_QM_ENG_SPARE_CONFIG_DATA_FIELD_MASK },
    { QM_QM_ENG_SPARE_CONFIG_DATA_FIELD_WIDTH },
    { QM_QM_ENG_SPARE_CONFIG_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_QM_ENG_SPARE_CONFIG_FIELDS[] =
{
    &QM_QM_ENG_SPARE_CONFIG_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_QM_ENG_SPARE_CONFIG *****/
const ru_reg_rec QM_QM_ENG_SPARE_CONFIG_REG =
{
    "QM_ENG_SPARE_CONFIG",
#if RU_INCLUDE_DESC
    "QM_ENG_SPARE_CONFIG 0..3 Register",
    "engineering extra spare configuration for ECO purposes.\n\nbit description:\nqm_eng_spare_config_0[0] - sets the aggregation buffer size according to the aggregation profile max aggregation bytes long queue.\n\nqm_eng_spare_config_0[31] -\nIn Redwood only: chicken bit 0= use spareroom1[31:29] for epon cfg per queue (and not global), 1= global mode. In Lotus use global only.\n",
#endif
    32,
    { QM_QM_ENG_SPARE_CONFIG_REG_OFFSET },
    { QM_QM_ENG_SPARE_CONFIG_REG_RAM_CNT, 4 },
    { 0, 0 },
    2026,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_QM_ENG_SPARE_CONFIG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_FPM_GRP_DROP_CNT, TYPE: Type_QM_TOP_QM_DEBUG_FPM_GRP_DROP_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: COUNTER *****/
const ru_field_rec QM_FPM_GRP_DROP_CNT_COUNTER_FIELD =
{
    "COUNTER",
#if RU_INCLUDE_DESC
    "",
    "Counter\n",
#endif
    { QM_FPM_GRP_DROP_CNT_COUNTER_FIELD_MASK },
    { QM_FPM_GRP_DROP_CNT_COUNTER_FIELD_WIDTH },
    { QM_FPM_GRP_DROP_CNT_COUNTER_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_FPM_GRP_DROP_CNT_FIELDS[] =
{
    &QM_FPM_GRP_DROP_CNT_COUNTER_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_FPM_GRP_DROP_CNT *****/
const ru_reg_rec QM_FPM_GRP_DROP_CNT_REG =
{
    "FPM_GRP_DROP_CNT",
#if RU_INCLUDE_DESC
    "FPM_GRP_DROP_CNT 0..63 Register",
    "Counts the total number of packets dropped from all queues due to FPM user group priority thresholds. Counter per UG/BUFMNG (0-63)\n",
#endif
    32,
    { QM_FPM_GRP_DROP_CNT_REG_OFFSET },
    { QM_FPM_GRP_DROP_CNT_REG_RAM_CNT, 4 },
    { 0, 0 },
    2027,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_FPM_GRP_DROP_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_FPM_BASE_ADDR, TYPE: Type_QM_TOP_QM_CM_CFG_FPM_BASE_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_BASE_ADDR *****/
const ru_field_rec QM_CM_CFG_FPM_BASE_ADDR_FPM_BASE_ADDR_FIELD =
{
    "FPM_BASE_ADDR",
#if RU_INCLUDE_DESC
    "",
    "FPM Base Address. This is the 32-bit MSBs out of the 40-bit address.\nMultiply this field by 256 to get the 40-bit address.\nExample:\nIf desired base address is 0x0080_0000\nThe FPM_BASE_ADDR field should be configured to: 0x0000_8000.\n",
#endif
    { QM_CM_CFG_FPM_BASE_ADDR_FPM_BASE_ADDR_FIELD_MASK },
    { QM_CM_CFG_FPM_BASE_ADDR_FPM_BASE_ADDR_FIELD_WIDTH },
    { QM_CM_CFG_FPM_BASE_ADDR_FPM_BASE_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_FPM_BASE_ADDR_FIELDS[] =
{
    &QM_CM_CFG_FPM_BASE_ADDR_FPM_BASE_ADDR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_FPM_BASE_ADDR *****/
const ru_reg_rec QM_CM_CFG_FPM_BASE_ADDR_REG =
{
    "CM_CFG_FPM_BASE_ADDR",
#if RU_INCLUDE_DESC
    "FPM_BASE_ADDR Register",
    "FPM Base Address\n",
#endif
    32,
    { QM_CM_CFG_FPM_BASE_ADDR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2028,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_FPM_BASE_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_EPSRAM_BASE_ADDR, TYPE: Type_QM_TOP_QM_CM_CFG_EPSRAM_BASE_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EPSRAM_BASE_ADDR *****/
const ru_field_rec QM_CM_CFG_EPSRAM_BASE_ADDR_EPSRAM_BASE_ADDR_FIELD =
{
    "EPSRAM_BASE_ADDR",
#if RU_INCLUDE_DESC
    "",
    "EPSRAM Base Address. This is the 32-bit MSBs out of the 40-bit address.\nMultiply this field by 256 to get the 40-bit address.\nExample:\nIf desired base address is 0x0080_0000\nThe EPSRAM_BASE_ADDR field should be configured to: 0x0000_8000.\n",
#endif
    { QM_CM_CFG_EPSRAM_BASE_ADDR_EPSRAM_BASE_ADDR_FIELD_MASK },
    { QM_CM_CFG_EPSRAM_BASE_ADDR_EPSRAM_BASE_ADDR_FIELD_WIDTH },
    { QM_CM_CFG_EPSRAM_BASE_ADDR_EPSRAM_BASE_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_EPSRAM_BASE_ADDR_FIELDS[] =
{
    &QM_CM_CFG_EPSRAM_BASE_ADDR_EPSRAM_BASE_ADDR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_EPSRAM_BASE_ADDR *****/
const ru_reg_rec QM_CM_CFG_EPSRAM_BASE_ADDR_REG =
{
    "CM_CFG_EPSRAM_BASE_ADDR",
#if RU_INCLUDE_DESC
    "EPSRAM_BASE_ADDR Register",
    "EPSRAM Base Address\n",
#endif
    32,
    { QM_CM_CFG_EPSRAM_BASE_ADDR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2029,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_EPSRAM_BASE_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_CM_BBHTX, TYPE: Type_QM_TOP_QM_CM_CFG_CM_BBHTX
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DEST_ID *****/
const ru_field_rec QM_CM_CFG_CM_BBHTX_DEST_ID_FIELD =
{
    "DEST_ID",
#if RU_INCLUDE_DESC
    "",
    "Destination Id value for copy machine bbhtx\n",
#endif
    { QM_CM_CFG_CM_BBHTX_DEST_ID_FIELD_MASK },
    { QM_CM_CFG_CM_BBHTX_DEST_ID_FIELD_WIDTH },
    { QM_CM_CFG_CM_BBHTX_DEST_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT_CREDIT_VAL *****/
const ru_field_rec QM_CM_CFG_CM_BBHTX_INIT_CREDIT_VAL_FIELD =
{
    "INIT_CREDIT_VAL",
#if RU_INCLUDE_DESC
    "",
    "credit value to init\n",
#endif
    { QM_CM_CFG_CM_BBHTX_INIT_CREDIT_VAL_FIELD_MASK },
    { QM_CM_CFG_CM_BBHTX_INIT_CREDIT_VAL_FIELD_WIDTH },
    { QM_CM_CFG_CM_BBHTX_INIT_CREDIT_VAL_FIELD_SHIFT },
    32,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT_CREDIT_CH *****/
const ru_field_rec QM_CM_CFG_CM_BBHTX_INIT_CREDIT_CH_FIELD =
{
    "INIT_CREDIT_CH",
#if RU_INCLUDE_DESC
    "",
    "channel id to init\n",
#endif
    { QM_CM_CFG_CM_BBHTX_INIT_CREDIT_CH_FIELD_MASK },
    { QM_CM_CFG_CM_BBHTX_INIT_CREDIT_CH_FIELD_WIDTH },
    { QM_CM_CFG_CM_BBHTX_INIT_CREDIT_CH_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_CM_BBHTX_FIELDS[] =
{
    &QM_CM_CFG_CM_BBHTX_DEST_ID_FIELD,
    &QM_CM_CFG_CM_BBHTX_INIT_CREDIT_VAL_FIELD,
    &QM_CM_CFG_CM_BBHTX_INIT_CREDIT_CH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_CM_BBHTX *****/
const ru_reg_rec QM_CM_CFG_CM_BBHTX_REG =
{
    "CM_CFG_CM_BBHTX",
#if RU_INCLUDE_DESC
    "CM_BBHTX Register",
    "Copy Machine bbhtx control registers for CRDP\n",
#endif
    32,
    { QM_CM_CFG_CM_BBHTX_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2030,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_CFG_CM_BBHTX_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP, TYPE: Type_QM_TOP_QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_THR_FIELD_MASK },
    { QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_THR_FIELD_WIDTH },
    { QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_THR_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_FIELDS[] =
{
    &QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP *****/
const ru_reg_rec QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_REG =
{
    "CM_CFG_RESERVE_LOCAL_THRESH_GROUP",
#if RU_INCLUDE_DESC
    "RESERVE_LOCAL_THRESH_GROUP 0..4 Register",
    "Local threshold group value of\n",
#endif
    32,
    { QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_REG_OFFSET },
    { QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_REG_RAM_CNT, 4 },
    { 0, 0 },
    2031,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP, TYPE: Type_QM_TOP_QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value\n",
#endif
    { QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_THR_FIELD_MASK },
    { QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_THR_FIELD_WIDTH },
    { QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_THR_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_FIELDS[] =
{
    &QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP *****/
const ru_reg_rec QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_REG =
{
    "CM_CFG_RESERVE_GLOBAL_THRESH_GROUP",
#if RU_INCLUDE_DESC
    "RESERVE_GLOBAL_THRESH_GROUP 0..4 Register",
    "Global threshold group value of\n",
#endif
    32,
    { QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_REG_OFFSET },
    { QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_REG_RAM_CNT, 4 },
    { 0, 0 },
    2032,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_CM_SOURCE_ID, TYPE: Type_QM_TOP_QM_CM_CFG_CM_SOURCE_ID
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VAL *****/
const ru_field_rec QM_CM_CFG_CM_SOURCE_ID_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "",
    "Copy machine BB source ID value\n",
#endif
    { QM_CM_CFG_CM_SOURCE_ID_VAL_FIELD_MASK },
    { QM_CM_CFG_CM_SOURCE_ID_VAL_FIELD_WIDTH },
    { QM_CM_CFG_CM_SOURCE_ID_VAL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_CM_SOURCE_ID_FIELDS[] =
{
    &QM_CM_CFG_CM_SOURCE_ID_VAL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_CM_SOURCE_ID *****/
const ru_reg_rec QM_CM_CFG_CM_SOURCE_ID_REG =
{
    "CM_CFG_CM_SOURCE_ID",
#if RU_INCLUDE_DESC
    "CM_SOURCE_ID Register",
    "Copy Machine BB source id for CRDP\n",
#endif
    32,
    { QM_CM_CFG_CM_SOURCE_ID_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2033,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_CM_SOURCE_ID_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_ADDR_SPREADER, TYPE: Type_QM_TOP_QM_CM_CFG_ADDR_SPREADER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: NUM_ACTIVE_DRAM *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_NUM_ACTIVE_DRAM_FIELD =
{
    "NUM_ACTIVE_DRAM",
#if RU_INCLUDE_DESC
    "",
    "num_of_active_drams\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_NUM_ACTIVE_DRAM_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_NUM_ACTIVE_DRAM_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_NUM_ACTIVE_DRAM_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EN_DDR *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_EN_DDR_FIELD =
{
    "EN_DDR",
#if RU_INCLUDE_DESC
    "",
    "enable_ddr\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_EN_DDR_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_EN_DDR_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_EN_DDR_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EN_EPSR *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_EN_EPSR_FIELD =
{
    "EN_EPSR",
#if RU_INCLUDE_DESC
    "",
    "enable_epsram\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_EN_EPSR_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_EN_EPSR_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_EN_EPSR_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SIMPLE_SPREAD *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_SIMPLE_SPREAD_FIELD =
{
    "SIMPLE_SPREAD",
#if RU_INCLUDE_DESC
    "",
    "simple_spread\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_SIMPLE_SPREAD_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_SIMPLE_SPREAD_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_SIMPLE_SPREAD_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACTIVE_DRAM_0 *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_0_FIELD =
{
    "ACTIVE_DRAM_0",
#if RU_INCLUDE_DESC
    "",
    "active_dram_0\nin case only 2 drams are active we get their selection\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_0_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_0_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACTIVE_DRAM_1 *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_1_FIELD =
{
    "ACTIVE_DRAM_1",
#if RU_INCLUDE_DESC
    "",
    "active_dram_1\nin case only 2 drams are active we get their selection\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_1_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_1_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BLOCK_SPREAD_ZONE_EN *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_EN_FIELD =
{
    "BLOCK_SPREAD_ZONE_EN",
#if RU_INCLUDE_DESC
    "",
    "block_spread_zone_en\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_EN_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_EN_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BLOCK_SPREAD_ZONE *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_FIELD =
{
    "BLOCK_SPREAD_ZONE",
#if RU_INCLUDE_DESC
    "",
    "block_spread_zone\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPARE *****/
const ru_field_rec QM_CM_CFG_ADDR_SPREADER_SPARE_FIELD =
{
    "SPARE",
#if RU_INCLUDE_DESC
    "",
    "bit[0] of this field is not in use (instead of that CM is using general config qm0_0_qm1_1)\n\nbit[1] is used for psram cntr accounting to enable RR arb\n\nbit[4:2] of this field are not in use (instead of that CM is using its produced cm_egr_spreader_psr_cntr_in[2:0] counter every time ONLY when CM is going to send UBUS burst to PSRAM (this can be happen also in flush of residue; this will not happen when data is saved in residue  - CM knows that in the beginning of pipe). )\n",
#endif
    { QM_CM_CFG_ADDR_SPREADER_SPARE_FIELD_MASK },
    { QM_CM_CFG_ADDR_SPREADER_SPARE_FIELD_WIDTH },
    { QM_CM_CFG_ADDR_SPREADER_SPARE_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_ADDR_SPREADER_FIELDS[] =
{
    &QM_CM_CFG_ADDR_SPREADER_NUM_ACTIVE_DRAM_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_EN_DDR_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_EN_EPSR_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_SIMPLE_SPREAD_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_0_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_ACTIVE_DRAM_1_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_EN_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_BLOCK_SPREAD_ZONE_FIELD,
    &QM_CM_CFG_ADDR_SPREADER_SPARE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_ADDR_SPREADER *****/
const ru_reg_rec QM_CM_CFG_ADDR_SPREADER_REG =
{
    "CM_CFG_ADDR_SPREADER",
#if RU_INCLUDE_DESC
    "ADDR_SPREADER Register",
    "Copy Machine UBUS Address spreading configuration\n",
#endif
    32,
    { QM_CM_CFG_ADDR_SPREADER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2034,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    9,
    QM_CM_CFG_ADDR_SPREADER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_REQ_WRR, TYPE: Type_QM_TOP_QM_CM_CFG_REQ_WRR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: WEIGHT_DDR_REQ *****/
const ru_field_rec QM_CM_CFG_REQ_WRR_WEIGHT_DDR_REQ_FIELD =
{
    "WEIGHT_DDR_REQ",
#if RU_INCLUDE_DESC
    "",
    "4-bit weight for DDR request used to choose ubus wr transaction between DDR or PSRAM channel applied on any requester\n",
#endif
    { QM_CM_CFG_REQ_WRR_WEIGHT_DDR_REQ_FIELD_MASK },
    { QM_CM_CFG_REQ_WRR_WEIGHT_DDR_REQ_FIELD_WIDTH },
    { QM_CM_CFG_REQ_WRR_WEIGHT_DDR_REQ_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: WEIGHT_PSR_REQ *****/
const ru_field_rec QM_CM_CFG_REQ_WRR_WEIGHT_PSR_REQ_FIELD =
{
    "WEIGHT_PSR_REQ",
#if RU_INCLUDE_DESC
    "",
    "4-bit weight for EPSRAM request used to choose ubus wr transaction between DDR or PSRAM channel applied on all requesters\n",
#endif
    { QM_CM_CFG_REQ_WRR_WEIGHT_PSR_REQ_FIELD_MASK },
    { QM_CM_CFG_REQ_WRR_WEIGHT_PSR_REQ_FIELD_WIDTH },
    { QM_CM_CFG_REQ_WRR_WEIGHT_PSR_REQ_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_REQ_WRR_FIELDS[] =
{
    &QM_CM_CFG_REQ_WRR_WEIGHT_DDR_REQ_FIELD,
    &QM_CM_CFG_REQ_WRR_WEIGHT_PSR_REQ_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_REQ_WRR *****/
const ru_reg_rec QM_CM_CFG_REQ_WRR_REG =
{
    "CM_CFG_REQ_WRR",
#if RU_INCLUDE_DESC
    "REQ_WRR Register",
    "Weights of WRR used by for arbitration by Copy Machine UBUS write transaction to PSRAM or DDR\n",
#endif
    32,
    { QM_CM_CFG_REQ_WRR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2035,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_CM_CFG_REQ_WRR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH, TYPE: Type_QM_TOP_QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_THR_FIELD_MASK },
    { QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_THR_FIELD_WIDTH },
    { QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_THR_FIELD_SHIFT },
    16384,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_FIELDS[] =
{
    &QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH *****/
const ru_reg_rec QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_REG =
{
    "CM_CFG_DDR_BURST_MAX_SIZE_THRSH",
#if RU_INCLUDE_DESC
    "DDR_BURST_MAX_SIZE_THRSH Register",
    "DDR burst max size threshold - used as internal copy machine back-pressure configurable of max burst size.\nNote: design has hard-wired parameters (LotusB0 = 16k, Redwood =8k), the configurable threshold is applicable only when it is less than hard-wired parameter value.\nFor example: in case of Redwood hard-wired parameter of max size is 8k, any configuration of greater than 8k will not apply.\n\n",
#endif
    32,
    { QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2036,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH, TYPE: Type_QM_TOP_QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD_MASK },
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD_WIDTH },
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD_SHIFT },
    10656,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_FIELDS[] =
{
    &QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH *****/
const ru_reg_rec QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_REG =
{
    "CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH",
#if RU_INCLUDE_DESC
    "DDR_BURST_CONGESTION_THRSH_HIGH Register",
    "DDR burst congestion threshold high\n",
#endif
    32,
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2037,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL, TYPE: Type_QM_TOP_QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD_MASK },
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD_WIDTH },
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD_SHIFT },
    15552,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_FIELDS[] =
{
    &QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL *****/
const ru_reg_rec QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_REG =
{
    "CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL",
#if RU_INCLUDE_DESC
    "DDR_BURST_CONGESTION_THRSH_EXCL Register",
    "DDR burst congestion threshold exclusive\n",
#endif
    32,
    { QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2038,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH, TYPE: Type_QM_TOP_QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_THR_FIELD_MASK },
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_THR_FIELD_WIDTH },
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_THR_FIELD_SHIFT },
    8000,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_FIELDS[] =
{
    &QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH *****/
const ru_reg_rec QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_REG =
{
    "CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH",
#if RU_INCLUDE_DESC
    "DDR_WRPD_CONGESTION_THRSH_HIGH Register",
    "DDR WRPD FIFO congestion threshold high\n",
#endif
    32,
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2039,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL, TYPE: Type_QM_TOP_QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_THR_FIELD_MASK },
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_THR_FIELD_WIDTH },
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_THR_FIELD_SHIFT },
    7800,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_FIELDS[] =
{
    &QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL *****/
const ru_reg_rec QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_REG =
{
    "CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL",
#if RU_INCLUDE_DESC
    "DDR_WRPD_CONGESTION_THRSH_EXCL Register",
    "DDR WRPD FIFO congestion threshold exclusive\n",
#endif
    32,
    { QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2040,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH, TYPE: Type_QM_TOP_QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD_MASK },
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD_WIDTH },
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD_SHIFT },
    511,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_FIELDS[] =
{
    &QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH *****/
const ru_reg_rec QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_REG =
{
    "CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH",
#if RU_INCLUDE_DESC
    "PSR_BURST_CONGESTION_THRSH_HIGH Register",
    "EPSRAM burst congestion threshold high\n",
#endif
    32,
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2041,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL, TYPE: Type_QM_TOP_QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD_MASK },
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD_WIDTH },
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD_SHIFT },
    511,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_FIELDS[] =
{
    &QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL *****/
const ru_reg_rec QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_REG =
{
    "CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL",
#if RU_INCLUDE_DESC
    "PSR_BURST_CONGESTION_THRSH_EXCL Register",
    "EPSRAM burst congestion threshold exclusive\n",
#endif
    32,
    { QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2042,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_BURST_CONGESTION_STATUS, TYPE: Type_QM_TOP_QM_CM_CFG_BURST_CONGESTION_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR *****/
const ru_field_rec QM_CM_CFG_BURST_CONGESTION_STATUS_DDR_FIELD =
{
    "DDR",
#if RU_INCLUDE_DESC
    "",
    "ddr congestion status\n",
#endif
    { QM_CM_CFG_BURST_CONGESTION_STATUS_DDR_FIELD_MASK },
    { QM_CM_CFG_BURST_CONGESTION_STATUS_DDR_FIELD_WIDTH },
    { QM_CM_CFG_BURST_CONGESTION_STATUS_DDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PSR *****/
const ru_field_rec QM_CM_CFG_BURST_CONGESTION_STATUS_PSR_FIELD =
{
    "PSR",
#if RU_INCLUDE_DESC
    "",
    "epsram congestion status\n",
#endif
    { QM_CM_CFG_BURST_CONGESTION_STATUS_PSR_FIELD_MASK },
    { QM_CM_CFG_BURST_CONGESTION_STATUS_PSR_FIELD_WIDTH },
    { QM_CM_CFG_BURST_CONGESTION_STATUS_PSR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_BURST_CONGESTION_STATUS_FIELDS[] =
{
    &QM_CM_CFG_BURST_CONGESTION_STATUS_DDR_FIELD,
    &QM_CM_CFG_BURST_CONGESTION_STATUS_PSR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_BURST_CONGESTION_STATUS *****/
const ru_reg_rec QM_CM_CFG_BURST_CONGESTION_STATUS_REG =
{
    "CM_CFG_BURST_CONGESTION_STATUS",
#if RU_INCLUDE_DESC
    "BURST_CONGESTION_STATUS Register",
    "burst congestion status, ddr, epsram\n",
#endif
    32,
    { QM_CM_CFG_BURST_CONGESTION_STATUS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2043,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_CM_CFG_BURST_CONGESTION_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_CACHE_LRU_THRSH, TYPE: Type_QM_TOP_QM_CM_CFG_CACHE_LRU_THRSH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_CM_CFG_CACHE_LRU_THRSH_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "local threshold value\n",
#endif
    { QM_CM_CFG_CACHE_LRU_THRSH_THR_FIELD_MASK },
    { QM_CM_CFG_CACHE_LRU_THRSH_THR_FIELD_WIDTH },
    { QM_CM_CFG_CACHE_LRU_THRSH_THR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_CACHE_LRU_THRSH_FIELDS[] =
{
    &QM_CM_CFG_CACHE_LRU_THRSH_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_CACHE_LRU_THRSH *****/
const ru_reg_rec QM_CM_CFG_CACHE_LRU_THRSH_REG =
{
    "CM_CFG_CACHE_LRU_THRSH",
#if RU_INCLUDE_DESC
    "CACHE_LRU_THRSH Register",
    "Apply LRU candidate for cache evict when counter per cache buffer remains unchanged for value per configurable threshold.\n0x0 : 16 cycle\n0x1 : 32 cycle\n0x2 : 64 cycle\n0x3 : 128 cycle\n0x4 : 256 cycle\n0x5 : 512 cycle\n0x6 : 1024 cycle\n0x7 : 2048 cycle\n",
#endif
    32,
    { QM_CM_CFG_CACHE_LRU_THRSH_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2044,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_CACHE_LRU_THRSH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_DDR_WRITE_REPLY_CNT, TYPE: Type_QM_TOP_QM_CM_CFG_DDR_WRITE_REPLY_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VAL *****/
const ru_field_rec QM_CM_CFG_DDR_WRITE_REPLY_CNT_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "",
    "DDR responder write counter\n",
#endif
    { QM_CM_CFG_DDR_WRITE_REPLY_CNT_VAL_FIELD_MASK },
    { QM_CM_CFG_DDR_WRITE_REPLY_CNT_VAL_FIELD_WIDTH },
    { QM_CM_CFG_DDR_WRITE_REPLY_CNT_VAL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_DDR_WRITE_REPLY_CNT_FIELDS[] =
{
    &QM_CM_CFG_DDR_WRITE_REPLY_CNT_VAL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_DDR_WRITE_REPLY_CNT *****/
const ru_reg_rec QM_CM_CFG_DDR_WRITE_REPLY_CNT_REG =
{
    "CM_CFG_DDR_WRITE_REPLY_CNT",
#if RU_INCLUDE_DESC
    "DDR_WRITE_REPLY_CNT 0..7 Register",
    "DDR write reply count per responder\n",
#endif
    32,
    { QM_CM_CFG_DDR_WRITE_REPLY_CNT_REG_OFFSET },
    { QM_CM_CFG_DDR_WRITE_REPLY_CNT_REG_RAM_CNT, 4 },
    { 0, 0 },
    2045,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_DDR_WRITE_REPLY_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_PSR_WRITE_REPLY_CNT, TYPE: Type_QM_TOP_QM_CM_CFG_PSR_WRITE_REPLY_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VAL *****/
const ru_field_rec QM_CM_CFG_PSR_WRITE_REPLY_CNT_VAL_FIELD =
{
    "VAL",
#if RU_INCLUDE_DESC
    "",
    "PSRAM responder write counter\n",
#endif
    { QM_CM_CFG_PSR_WRITE_REPLY_CNT_VAL_FIELD_MASK },
    { QM_CM_CFG_PSR_WRITE_REPLY_CNT_VAL_FIELD_WIDTH },
    { QM_CM_CFG_PSR_WRITE_REPLY_CNT_VAL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_PSR_WRITE_REPLY_CNT_FIELDS[] =
{
    &QM_CM_CFG_PSR_WRITE_REPLY_CNT_VAL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_PSR_WRITE_REPLY_CNT *****/
const ru_reg_rec QM_CM_CFG_PSR_WRITE_REPLY_CNT_REG =
{
    "CM_CFG_PSR_WRITE_REPLY_CNT",
#if RU_INCLUDE_DESC
    "PSR_WRITE_REPLY_CNT 0..7 Register",
    "PSRAM write reply count per responder\n",
#endif
    32,
    { QM_CM_CFG_PSR_WRITE_REPLY_CNT_REG_OFFSET },
    { QM_CM_CFG_PSR_WRITE_REPLY_CNT_REG_RAM_CNT, 4 },
    { 0, 0 },
    2046,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_PSR_WRITE_REPLY_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_UBUS_CREDIT_DDR, TYPE: Type_QM_TOP_QM_CM_CFG_UBUS_CREDIT_DDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT_CREDIT_VAL *****/
const ru_field_rec QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_VAL_FIELD =
{
    "INIT_CREDIT_VAL",
#if RU_INCLUDE_DESC
    "",
    "initial credit value\n",
#endif
    { QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_VAL_FIELD_MASK },
    { QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_VAL_FIELD_WIDTH },
    { QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_VAL_FIELD_SHIFT },
    10,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT_CREDIT *****/
const ru_field_rec QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_FIELD =
{
    "INIT_CREDIT",
#if RU_INCLUDE_DESC
    "",
    "initialize credit when bit is set\n",
#endif
    { QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_FIELD_MASK },
    { QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_FIELD_WIDTH },
    { QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EXT_MNG_EN *****/
const ru_field_rec QM_CM_CFG_UBUS_CREDIT_DDR_EXT_MNG_EN_FIELD =
{
    "EXT_MNG_EN",
#if RU_INCLUDE_DESC
    "",
    "enable for current responder credit mgmt\n",
#endif
    { QM_CM_CFG_UBUS_CREDIT_DDR_EXT_MNG_EN_FIELD_MASK },
    { QM_CM_CFG_UBUS_CREDIT_DDR_EXT_MNG_EN_FIELD_WIDTH },
    { QM_CM_CFG_UBUS_CREDIT_DDR_EXT_MNG_EN_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_UBUS_CREDIT_DDR_FIELDS[] =
{
    &QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_VAL_FIELD,
    &QM_CM_CFG_UBUS_CREDIT_DDR_INIT_CREDIT_FIELD,
    &QM_CM_CFG_UBUS_CREDIT_DDR_EXT_MNG_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_UBUS_CREDIT_DDR *****/
const ru_reg_rec QM_CM_CFG_UBUS_CREDIT_DDR_REG =
{
    "CM_CFG_UBUS_CREDIT_DDR",
#if RU_INCLUDE_DESC
    "UBUS_CREDIT_DDR 0..7 Register",
    "external ubus credit management for DDR\n",
#endif
    32,
    { QM_CM_CFG_UBUS_CREDIT_DDR_REG_OFFSET },
    { QM_CM_CFG_UBUS_CREDIT_DDR_REG_RAM_CNT, 4 },
    { 0, 0 },
    2047,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_CFG_UBUS_CREDIT_DDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_UBUS_CREDIT_PSR, TYPE: Type_QM_TOP_QM_CM_CFG_UBUS_CREDIT_PSR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT_CREDIT_VAL *****/
const ru_field_rec QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_VAL_FIELD =
{
    "INIT_CREDIT_VAL",
#if RU_INCLUDE_DESC
    "",
    "initial credit value\n",
#endif
    { QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_VAL_FIELD_MASK },
    { QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_VAL_FIELD_WIDTH },
    { QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_VAL_FIELD_SHIFT },
    10,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: INIT_CREDIT *****/
const ru_field_rec QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_FIELD =
{
    "INIT_CREDIT",
#if RU_INCLUDE_DESC
    "",
    "initialize credit when bit is set\n",
#endif
    { QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_FIELD_MASK },
    { QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_FIELD_WIDTH },
    { QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EXT_MNG_EN *****/
const ru_field_rec QM_CM_CFG_UBUS_CREDIT_PSR_EXT_MNG_EN_FIELD =
{
    "EXT_MNG_EN",
#if RU_INCLUDE_DESC
    "",
    "enable for current responder credit mgmt\n",
#endif
    { QM_CM_CFG_UBUS_CREDIT_PSR_EXT_MNG_EN_FIELD_MASK },
    { QM_CM_CFG_UBUS_CREDIT_PSR_EXT_MNG_EN_FIELD_WIDTH },
    { QM_CM_CFG_UBUS_CREDIT_PSR_EXT_MNG_EN_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_UBUS_CREDIT_PSR_FIELDS[] =
{
    &QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_VAL_FIELD,
    &QM_CM_CFG_UBUS_CREDIT_PSR_INIT_CREDIT_FIELD,
    &QM_CM_CFG_UBUS_CREDIT_PSR_EXT_MNG_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_UBUS_CREDIT_PSR *****/
const ru_reg_rec QM_CM_CFG_UBUS_CREDIT_PSR_REG =
{
    "CM_CFG_UBUS_CREDIT_PSR",
#if RU_INCLUDE_DESC
    "UBUS_CREDIT_PSR 0..7 Register",
    "external ubus credit management for EPSRAM\n",
#endif
    32,
    { QM_CM_CFG_UBUS_CREDIT_PSR_REG_OFFSET },
    { QM_CM_CFG_UBUS_CREDIT_PSR_REG_RAM_CNT, 4 },
    { 0, 0 },
    2048,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_CM_CFG_UBUS_CREDIT_PSR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_DDR_UBUS_CREDIT_CNT, TYPE: Type_QM_TOP_QM_CM_CFG_DDR_UBUS_CREDIT_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNT *****/
const ru_field_rec QM_CM_CFG_DDR_UBUS_CREDIT_CNT_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "",
    "DDR ubus credit counter\n",
#endif
    { QM_CM_CFG_DDR_UBUS_CREDIT_CNT_CNT_FIELD_MASK },
    { QM_CM_CFG_DDR_UBUS_CREDIT_CNT_CNT_FIELD_WIDTH },
    { QM_CM_CFG_DDR_UBUS_CREDIT_CNT_CNT_FIELD_SHIFT },
    10,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_DDR_UBUS_CREDIT_CNT_FIELDS[] =
{
    &QM_CM_CFG_DDR_UBUS_CREDIT_CNT_CNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_DDR_UBUS_CREDIT_CNT *****/
const ru_reg_rec QM_CM_CFG_DDR_UBUS_CREDIT_CNT_REG =
{
    "CM_CFG_DDR_UBUS_CREDIT_CNT",
#if RU_INCLUDE_DESC
    "DDR_UBUS_CREDIT_CNT 0..7 Register",
    "DDR ubus credit count per responder\n",
#endif
    32,
    { QM_CM_CFG_DDR_UBUS_CREDIT_CNT_REG_OFFSET },
    { QM_CM_CFG_DDR_UBUS_CREDIT_CNT_REG_RAM_CNT, 4 },
    { 0, 0 },
    2049,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_DDR_UBUS_CREDIT_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_CFG_PSR_UBUS_CREDIT_CNT, TYPE: Type_QM_TOP_QM_CM_CFG_PSR_UBUS_CREDIT_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CNT *****/
const ru_field_rec QM_CM_CFG_PSR_UBUS_CREDIT_CNT_CNT_FIELD =
{
    "CNT",
#if RU_INCLUDE_DESC
    "",
    "EPSRAM ubus credit counter\n",
#endif
    { QM_CM_CFG_PSR_UBUS_CREDIT_CNT_CNT_FIELD_MASK },
    { QM_CM_CFG_PSR_UBUS_CREDIT_CNT_CNT_FIELD_WIDTH },
    { QM_CM_CFG_PSR_UBUS_CREDIT_CNT_CNT_FIELD_SHIFT },
    10,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_CFG_PSR_UBUS_CREDIT_CNT_FIELDS[] =
{
    &QM_CM_CFG_PSR_UBUS_CREDIT_CNT_CNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_CFG_PSR_UBUS_CREDIT_CNT *****/
const ru_reg_rec QM_CM_CFG_PSR_UBUS_CREDIT_CNT_REG =
{
    "CM_CFG_PSR_UBUS_CREDIT_CNT",
#if RU_INCLUDE_DESC
    "PSR_UBUS_CREDIT_CNT 0..7 Register",
    "EPSRAM ubus credit count per responder\n",
#endif
    32,
    { QM_CM_CFG_PSR_UBUS_CREDIT_CNT_REG_OFFSET },
    { QM_CM_CFG_PSR_UBUS_CREDIT_CNT_REG_RAM_CNT, 4 },
    { 0, 0 },
    2050,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_CFG_PSR_UBUS_CREDIT_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_ENABLE_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_ENABLE_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFETCH_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_FPM_PREFETCH_ENABLE_FIELD =
{
    "FPM_PREFETCH_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "FPM Prefetch Enable. Setting this bit to 1 will start filling up the FPM pool prefetch FIFOs.\nSeeting this bit to 0, will stop FPM prefetches.\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_FPM_PREFETCH_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_FPM_PREFETCH_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_FPM_PREFETCH_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: REORDER_CREDIT_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_REORDER_CREDIT_ENABLE_FIELD =
{
    "REORDER_CREDIT_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set the QM will send credits to the REORDER block.\nDisabling this bit will stop sending credits to the reorder.\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_REORDER_CREDIT_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_REORDER_CREDIT_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_REORDER_CREDIT_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_POP_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_POP_ENABLE_FIELD =
{
    "DQM_POP_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set the QM will pop PDs from the DQM and place them in the runner SRAM\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_POP_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_POP_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_POP_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RMT_FIXED_ARB_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_RMT_FIXED_ARB_ENABLE_FIELD =
{
    "RMT_FIXED_ARB_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set Fixed arbitration will be done in pops from the remote FIFOs (Non delayed highest priority). If this bit is cleared RR arbitration is done\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_RMT_FIXED_ARB_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_RMT_FIXED_ARB_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_RMT_FIXED_ARB_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_PUSH_FIXED_ARB_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_PUSH_FIXED_ARB_ENABLE_FIELD =
{
    "DQM_PUSH_FIXED_ARB_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set Fixed arbitration will be done in DQM pushes (CPU highest priority, then non-delayed queues and then normal queues. If this bit is cleared RR arbitration is done.\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_PUSH_FIXED_ARB_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_PUSH_FIXED_ARB_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_PUSH_FIXED_ARB_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AQM_CLK_COUNTER_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_CLK_COUNTER_ENABLE_FIELD =
{
    "AQM_CLK_COUNTER_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set it enables the AQM internal global counter that counts clocks to uSec. If this bit is cleared the counter is disabled and zeroed.\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_CLK_COUNTER_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_CLK_COUNTER_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_CLK_COUNTER_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AQM_TIMESTAMP_COUNTER_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_COUNTER_ENABLE_FIELD =
{
    "AQM_TIMESTAMP_COUNTER_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set it enables the AQM timestamp global counter that counts timestamp in uSec resolution. If this bit is cleared the counter is disabled and zeroed.\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_COUNTER_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_COUNTER_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_COUNTER_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AQM_TIMESTAMP_WRITE_TO_PD_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_WRITE_TO_PD_ENABLE_FIELD =
{
    "AQM_TIMESTAMP_WRITE_TO_PD_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set it enables the AQM timestamp 10bit write to PD. If this bit is cleared the timestamp is not written to PD.\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_WRITE_TO_PD_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_WRITE_TO_PD_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_WRITE_TO_PD_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: INGRESS_PIPE_ARBITER_RR_MODE_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_INGRESS_PIPE_ARBITER_RR_MODE_ENABLE_FIELD =
{
    "INGRESS_PIPE_ARBITER_RR_MODE_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "The Ingress Pipe arbiter chooses between the AGG Timeout and the normal flow.\n0 - Strict mode\n1 - RR mode\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_INGRESS_PIPE_ARBITER_RR_MODE_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_INGRESS_PIPE_ARBITER_RR_MODE_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_INGRESS_PIPE_ARBITER_RR_MODE_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CM_DDR_SOP_OFFSET_INC_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_CM_DDR_SOP_OFFSET_INC_ENABLE_FIELD =
{
    "CM_DDR_SOP_OFFSET_INC_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Add 8B to the DDR SOP Offset field of PD type DDR_non_agg, from CM to DQM.\n0 - dont add\n1 - add 8B\nDefault = 1\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_CM_DDR_SOP_OFFSET_INC_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_CM_DDR_SOP_OFFSET_INC_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_CM_DDR_SOP_OFFSET_INC_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_BUF_CNT_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_ESBPM_BUF_CNT_DISABLE_FIELD =
{
    "ESBPM_BUF_CNT_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "esbpm buffer count disable.\nchicken bit to use the sbpm_thr_stat_in[1:0] instead of the counter.\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_ESBPM_BUF_CNT_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_ESBPM_BUF_CNT_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_ESBPM_BUF_CNT_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: UFIFO_MSG_WITH_NUM_OF_BYTES_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_UFIFO_MSG_WITH_NUM_OF_BYTES_ENABLE_FIELD =
{
    "UFIFO_MSG_WITH_NUM_OF_BYTES_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "config bit to enable add number of bytes in the update FIFO message (increase message to 128 bits)\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_UFIFO_MSG_WITH_NUM_OF_BYTES_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_UFIFO_MSG_WITH_NUM_OF_BYTES_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_UFIFO_MSG_WITH_NUM_OF_BYTES_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CHANNEL_CONGESTION_COUNTER_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_CHANNEL_CONGESTION_COUNTER_ENABLE_FIELD =
{
    "CHANNEL_CONGESTION_COUNTER_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "channel congestion counter per channel flow control enable bit\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_CHANNEL_CONGESTION_COUNTER_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_CHANNEL_CONGESTION_COUNTER_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_CHANNEL_CONGESTION_COUNTER_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP_REQUEUE_NOT_EXCLUSIVE_DDR_BW_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_DROP_REQUEUE_NOT_EXCLUSIVE_DDR_BW_ENABLE_FIELD =
{
    "DROP_REQUEUE_NOT_EXCLUSIVE_DDR_BW_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set the QM will enable Drop of Requeue PD when not exclusive on DDR BW congestion.\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DROP_REQUEUE_NOT_EXCLUSIVE_DDR_BW_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DROP_REQUEUE_NOT_EXCLUSIVE_DDR_BW_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_DROP_REQUEUE_NOT_EXCLUSIVE_DDR_BW_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TRF_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_TRF_ENABLE_FIELD =
{
    "TRF_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "TRF transition fifos feature enable.\nchicken bit to enable TRF usage.\n1 = enable\n0 = disable\n(default 0)\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_TRF_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_TRF_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_TRF_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: WRED_PROFILE_TAIL_DROP_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_WRED_PROFILE_TAIL_DROP_DISABLE_FIELD =
{
    "WRED_PROFILE_TAIL_DROP_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Enable/disable the WRED profile to be handled as a tail drop profile, i.e. force the slope to zero.\nReuse queue context bit [20]:\nUse only 4 AQM TS resolution profiles (not 8), and use this bit as a force tail drop per queue configuration.\nchicken bit to disable.\n1 = disable\n0 = enable\n(default 0)\n",
#endif
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_WRED_PROFILE_TAIL_DROP_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_WRED_PROFILE_TAIL_DROP_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_WRED_PROFILE_TAIL_DROP_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_ENABLE_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_FPM_PREFETCH_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_REORDER_CREDIT_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_POP_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_RMT_FIXED_ARB_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_DQM_PUSH_FIXED_ARB_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_CLK_COUNTER_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_COUNTER_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_AQM_TIMESTAMP_WRITE_TO_PD_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_INGRESS_PIPE_ARBITER_RR_MODE_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_CM_DDR_SOP_OFFSET_INC_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_ESBPM_BUF_CNT_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_UFIFO_MSG_WITH_NUM_OF_BYTES_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_CHANNEL_CONGESTION_COUNTER_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_DROP_REQUEUE_NOT_EXCLUSIVE_DDR_BW_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_TRF_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_WRED_PROFILE_TAIL_DROP_DISABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_ENABLE_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_ENABLE_CTRL_REG =
{
    "GLOBAL_CFG_QM_ENABLE_CTRL",
#if RU_INCLUDE_DESC
    "QM_ENABLE_CTRL Register",
    "QM Enable register\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_ENABLE_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2051,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    16,
    QM_GLOBAL_CFG_QM_ENABLE_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_SW_RST_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_SW_RST_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFETCH0_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH0_SW_RST_FIELD =
{
    "FPM_PREFETCH0_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "FPM Prefetch FIFO0 SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH0_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH0_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH0_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFETCH1_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH1_SW_RST_FIELD =
{
    "FPM_PREFETCH1_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "FPM Prefetch FIFO1 SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH1_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH1_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH1_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFETCH2_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH2_SW_RST_FIELD =
{
    "FPM_PREFETCH2_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "FPM Prefetch FIFO2 SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH2_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH2_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH2_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFETCH3_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH3_SW_RST_FIELD =
{
    "FPM_PREFETCH3_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "FPM Prefetch FIFO3 SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH3_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH3_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH3_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: NORMAL_RMT_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_NORMAL_RMT_SW_RST_FIELD =
{
    "NORMAL_RMT_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "Normal Remote FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NORMAL_RMT_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NORMAL_RMT_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NORMAL_RMT_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: NON_DELAYED_RMT_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_RMT_SW_RST_FIELD =
{
    "NON_DELAYED_RMT_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "Non-delayed Remote FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_RMT_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_RMT_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_RMT_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PRE_CM_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_PRE_CM_FIFO_SW_RST_FIELD =
{
    "PRE_CM_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "Pre Copy Machine FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_PRE_CM_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_PRE_CM_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_PRE_CM_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CM_RD_PD_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_RD_PD_FIFO_SW_RST_FIELD =
{
    "CM_RD_PD_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "Copy Machine RD PD FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_RD_PD_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_RD_PD_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_RD_PD_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CM_WR_PD_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_WR_PD_FIFO_SW_RST_FIELD =
{
    "CM_WR_PD_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "Pre Copy Machine FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_WR_PD_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_WR_PD_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_WR_PD_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BB0_OUTPUT_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_OUTPUT_FIFO_SW_RST_FIELD =
{
    "BB0_OUTPUT_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "BB0 OUTPUT FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_OUTPUT_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_OUTPUT_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_OUTPUT_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BB1_OUTPUT_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_OUTPUT_FIFO_SW_RST_FIELD =
{
    "BB1_OUTPUT_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "BB1 Output FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_OUTPUT_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_OUTPUT_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_OUTPUT_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BB1_INPUT_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_INPUT_FIFO_SW_RST_FIELD =
{
    "BB1_INPUT_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "BB1 Input FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_INPUT_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_INPUT_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_INPUT_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TM_FIFO_PTR_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_TM_FIFO_PTR_SW_RST_FIELD =
{
    "TM_FIFO_PTR_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "TM FIFOs Pointers SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_TM_FIFO_PTR_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_TM_FIFO_PTR_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_TM_FIFO_PTR_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: NON_DELAYED_OUT_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_OUT_FIFO_SW_RST_FIELD =
{
    "NON_DELAYED_OUT_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "Non delayed output FIFO Pointers SW reset.\nN/A for CRDP in 68660A0\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_OUT_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_OUT_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_OUT_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BB0_EGR_MSG_OUT_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_EGR_MSG_OUT_FIFO_SW_RST_FIELD =
{
    "BB0_EGR_MSG_OUT_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "BB0 free messages from egress OUTPUT FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_EGR_MSG_OUT_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_EGR_MSG_OUT_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_EGR_MSG_OUT_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BB0_ING_FREE_MSG_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_ING_FREE_MSG_FIFO_SW_RST_FIELD =
{
    "BB0_ING_FREE_MSG_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "BB0 free messages from ingress FIFO SW reset.\nfor ingress sbpm_free_woc OR multicast fpmini free messages after drop\n\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_ING_FREE_MSG_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_ING_FREE_MSG_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_ING_FREE_MSG_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_POP_PD_DATA_FIFO_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_POP_PD_DATA_FIFO_SW_RST_FIELD =
{
    "DQM_POP_PD_DATA_FIFO_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "Sync dqm_qm_pop_pd_data to dqm_valid_cnt_dec_ack egress_control FIFO SW reset.\n\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_POP_PD_DATA_FIFO_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_POP_PD_DATA_FIFO_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_POP_PD_DATA_FIFO_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_IFIFO_EGR_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_IFIFO_EGR_SW_RST_FIELD =
{
    "DQM_IFIFO_EGR_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "DQM egress control ififo FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_IFIFO_EGR_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_IFIFO_EGR_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_IFIFO_EGR_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_OFIFO_EGR_SW_RST *****/
const ru_field_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_OFIFO_EGR_SW_RST_FIELD =
{
    "DQM_OFIFO_EGR_SW_RST",
#if RU_INCLUDE_DESC
    "",
    "DQM egress control ofifo FIFO SW reset.\n",
#endif
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_OFIFO_EGR_SW_RST_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_OFIFO_EGR_SW_RST_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_OFIFO_EGR_SW_RST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_SW_RST_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH0_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH1_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH2_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_FPM_PREFETCH3_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_NORMAL_RMT_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_RMT_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_PRE_CM_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_RD_PD_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_CM_WR_PD_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_OUTPUT_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_OUTPUT_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB1_INPUT_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_TM_FIFO_PTR_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_NON_DELAYED_OUT_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_EGR_MSG_OUT_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_BB0_ING_FREE_MSG_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_POP_PD_DATA_FIFO_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_IFIFO_EGR_SW_RST_FIELD,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_DQM_OFIFO_EGR_SW_RST_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_SW_RST_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_SW_RST_CTRL_REG =
{
    "GLOBAL_CFG_QM_SW_RST_CTRL",
#if RU_INCLUDE_DESC
    "QM_SW_RST_CTRL Register",
    "QM soft reset register\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_SW_RST_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2052,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    19,
    QM_GLOBAL_CFG_QM_SW_RST_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_GENERAL_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_GENERAL_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP_CNT_PKTS_READ_CLEAR_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_PKTS_READ_CLEAR_ENABLE_FIELD =
{
    "DROP_CNT_PKTS_READ_CLEAR_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Indicates whether the Drop/max_occupancy packets counter is read clear.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_PKTS_READ_CLEAR_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_PKTS_READ_CLEAR_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_PKTS_READ_CLEAR_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP_CNT_BYTES_READ_CLEAR_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_BYTES_READ_CLEAR_ENABLE_FIELD =
{
    "DROP_CNT_BYTES_READ_CLEAR_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "In CRDP MUST be set to 0 (default).\n1 is not supported.\nIndicates whether the Drop/max_occupancy bytes counter is read clear.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_BYTES_READ_CLEAR_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_BYTES_READ_CLEAR_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_BYTES_READ_CLEAR_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT_FIELD =
{
    "DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT",
#if RU_INCLUDE_DESC
    "",
    "This bit defines the functionality of the drop packets counter.\n0 - Functions as the drop packets counter\n1 - Functions as the max packets occupancy holder\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP_CNT_MAX_OCCUPANCY_BYTES_SELECT *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_BYTES_SELECT_FIELD =
{
    "DROP_CNT_MAX_OCCUPANCY_BYTES_SELECT",
#if RU_INCLUDE_DESC
    "",
    "This bit defines the functionality of the drop bytes counter.\n0 - Functions as the drop bytes counter\n1 - Functions as the max bytes occupancy holder\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_BYTES_SELECT_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_BYTES_SELECT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_BYTES_SELECT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FREE_WITH_CONTEXT_LAST_SEARCH *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_FREE_WITH_CONTEXT_LAST_SEARCH_FIELD =
{
    "FREE_WITH_CONTEXT_LAST_SEARCH",
#if RU_INCLUDE_DESC
    "",
    "Indicates The value to put in the last_search field of the SBPM free with context message\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FREE_WITH_CONTEXT_LAST_SEARCH_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FREE_WITH_CONTEXT_LAST_SEARCH_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FREE_WITH_CONTEXT_LAST_SEARCH_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: WRED_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRED_DISABLE_FIELD =
{
    "WRED_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables WRED influence on drop condition\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRED_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRED_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRED_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_PD_CONGESTION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_DISABLE_FIELD =
{
    "DDR_PD_CONGESTION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables DDR_PD_CONGESTION influence on bp condition (no drop, only bp condition)\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_BYTE_CONGESTION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_BYTE_CONGESTION_DISABLE_FIELD =
{
    "DDR_BYTE_CONGESTION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables DDR_BYTE_CONGESTION influence on drop/bp condition\nN/A in CRDP, no byte congestion, only PD congestion\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_BYTE_CONGESTION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_BYTE_CONGESTION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_BYTE_CONGESTION_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_OCCUPANCY_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_OCCUPANCY_DISABLE_FIELD =
{
    "DDR_OCCUPANCY_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables DDR_OCCUPANCY influence on bp condition (no drop, only bp condition fpm_preftech_bp)\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_OCCUPANCY_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_OCCUPANCY_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_OCCUPANCY_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_FPM_CONGESTION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_FPM_CONGESTION_DISABLE_FIELD =
{
    "DDR_FPM_CONGESTION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Used for CM DDR Burst Buffer congestion drop ddr_burst_buffer_congestion\n(name change from ddr_fpm_congestion)\nDisables ddr_burst_buffer_congestion influence on drop/bp condition\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_FPM_CONGESTION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_FPM_CONGESTION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_FPM_CONGESTION_DISABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_UG_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_DISABLE_FIELD =
{
    "FPM_UG_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables FPM_UG influence on drop condition\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_OCCUPANCY_DDR_COPY_DECISION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_QUEUE_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD =
{
    "QUEUE_OCCUPANCY_DDR_COPY_DECISION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables QUEUE_OCCUPANCY_DDR_COPY_DECISION influence on copy condition\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QUEUE_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QUEUE_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QUEUE_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PSRAM_OCCUPANCY_DDR_COPY_DECISION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD =
{
    "PSRAM_OCCUPANCY_DDR_COPY_DECISION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables PSRAM_OCCUPANCY_DDR_COPY_DECISION influence on copy condition\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DONT_SEND_MC_BIT_TO_BBH *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DONT_SEND_MC_BIT_TO_BBH_FIELD =
{
    "DONT_SEND_MC_BIT_TO_BBH",
#if RU_INCLUDE_DESC
    "",
    "When set, the multicast bit of the PD will not be sent to BBH TX\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DONT_SEND_MC_BIT_TO_BBH_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DONT_SEND_MC_BIT_TO_BBH_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DONT_SEND_MC_BIT_TO_BBH_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CLOSE_AGGREGATION_ON_TIMEOUT_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_TIMEOUT_DISABLE_FIELD =
{
    "CLOSE_AGGREGATION_ON_TIMEOUT_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "When set, aggregations are not closed automatically when queue open aggregation time expired.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_TIMEOUT_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_TIMEOUT_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_TIMEOUT_DISABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_WRPD_FIFO_CONGESTION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRPD_FIFO_CONGESTION_DISABLE_FIELD =
{
    "DDR_WRPD_FIFO_CONGESTION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Used for CM DDR WRPD FIFO congestion drop ddr_wrpd_fifo_congestion\n\nDisables ddr_wrpd_fifo_congestion influence on drop/bp condition\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRPD_FIFO_CONGESTION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRPD_FIFO_CONGESTION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRPD_FIFO_CONGESTION_DISABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_BUFFER_GLOBAL_RES_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_BUFFER_GLOBAL_RES_ENABLE_FIELD =
{
    "FPM_BUFFER_GLOBAL_RES_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "FPM over subscription mechanism.\nEach queue will have one out of 8 reserved byte threshold profiles. Each profile defines 8 bit threshold with 512byte resolution.\nOnce the global FPM counter pass configurable threshold the system goes to buffer reservation congestion state. In this state any PD entering a queue which passes the reserved byte threshold will be dropped.\n\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_BUFFER_GLOBAL_RES_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_BUFFER_GLOBAL_RES_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_BUFFER_GLOBAL_RES_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_PRESERVE_PD_WITH_FPM *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_PRESERVE_PD_WITH_FPM_FIELD =
{
    "QM_PRESERVE_PD_WITH_FPM",
#if RU_INCLUDE_DESC
    "",
    "Dont drop pd with fpm allocation.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_PRESERVE_PD_WITH_FPM_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_PRESERVE_PD_WITH_FPM_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_PRESERVE_PD_WITH_FPM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_RESIDUE_PER_QUEUE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_RESIDUE_PER_QUEUE_FIELD =
{
    "QM_RESIDUE_PER_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "Updated For CRDP it is used for Lotus SM PSRAM CAM enable\n\nold xrdp definition:\n1 - Use full residue memory - reset value\n0 - Debug only - use half size or no residue in projects where the full residue is 32B/q\n\n\nOLD Definition (perior 63146A0)\n6878:\n1 for 32B/Queue\n0 debug - no residue\n\nOther projects:\n0 for 64B/Queue\n1 for 128B/Queue\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_RESIDUE_PER_QUEUE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_RESIDUE_PER_QUEUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_RESIDUE_PER_QUEUE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: WRPD_FIFO_CONGESTION_BP_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRPD_FIFO_CONGESTION_BP_ENABLE_FIELD =
{
    "WRPD_FIFO_CONGESTION_BP_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "This field indicates whether crossing the CM WRPD FIFO congestion threshold will result in dropping packets or in applying back pressure to the re-order.\n0 - drop packets\n1 - apply back pressure\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRPD_FIFO_CONGESTION_BP_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRPD_FIFO_CONGESTION_BP_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRPD_FIFO_CONGESTION_BP_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_UG_FLOW_CTRL_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_FLOW_CTRL_DISABLE_FIELD =
{
    "FPM_UG_FLOW_CTRL_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disables FPM_UG influence on flow control wake up messages to FW.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_FLOW_CTRL_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_FLOW_CTRL_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_FLOW_CTRL_DISABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_WRITE_MULTI_SLAVE_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRITE_MULTI_SLAVE_EN_FIELD =
{
    "DDR_WRITE_MULTI_SLAVE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables to write packet transaction to multiple slave (unlimited), if disable only one ubus slave allowed.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRITE_MULTI_SLAVE_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRITE_MULTI_SLAVE_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRITE_MULTI_SLAVE_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_PD_CONGESTION_AGG_PRIORITY *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_AGG_PRIORITY_FIELD =
{
    "DDR_PD_CONGESTION_AGG_PRIORITY",
#if RU_INCLUDE_DESC
    "",
    "global priority bit to aggregated PDs which go through reprocessing.\n\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_AGG_PRIORITY_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_AGG_PRIORITY_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_AGG_PRIORITY_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PSRAM_OCCUPANCY_DROP_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DROP_DISABLE_FIELD =
{
    "PSRAM_OCCUPANCY_DROP_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Disable only Exclusive packets drop when esbpm is empty.\nTo disable ALL epsram occupancy drops, use the: qm_general_ctrl2.esbpm_empty_bp_en reg\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DROP_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DROP_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DROP_DISABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_DDR_WRITE_ALIGNMENT *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_DDR_WRITE_ALIGNMENT_FIELD =
{
    "QM_DDR_WRITE_ALIGNMENT",
#if RU_INCLUDE_DESC
    "",
    "0 According to length\n1 8-byte aligned\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_DDR_WRITE_ALIGNMENT_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_DDR_WRITE_ALIGNMENT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_DDR_WRITE_ALIGNMENT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EXCLUSIVE_DONT_DROP *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_EXCLUSIVE_DONT_DROP_FIELD =
{
    "EXCLUSIVE_DONT_DROP",
#if RU_INCLUDE_DESC
    "",
    "CRDP RTL supports only 1 - global dont drop.\n0 is N/A.\n\nControls if the exclusive indication in PD marks the PD as dont drop or as dont drop if the fpm in exclusive state\n1 - global dont drop\n0 - FPM exclusive state dont drop\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_EXCLUSIVE_DONT_DROP_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_EXCLUSIVE_DONT_DROP_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_EXCLUSIVE_DONT_DROP_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CLOSE_AGGREGATION_ON_MIRROR_CHANGE_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_MIRROR_CHANGE_EN_FIELD =
{
    "CLOSE_AGGREGATION_ON_MIRROR_CHANGE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable bit for Close aggregation if mirror indication bit is changed.\nDefault = enable.\n\npreviously chicken bit for DQMOL bug, DQMOL_JIRA_973_FIX_ENABLE\n\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_MIRROR_CHANGE_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_MIRROR_CHANGE_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_MIRROR_CHANGE_EN_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GPON_DBR_CEIL *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_GPON_DBR_CEIL_FIELD =
{
    "GPON_DBR_CEIL",
#if RU_INCLUDE_DESC
    "",
    "If the bit enable, QM round up to 4 every packet length added ghost counters.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GPON_DBR_CEIL_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GPON_DBR_CEIL_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GPON_DBR_CEIL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP_CNT_WRED_DROPS *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_WRED_DROPS_FIELD =
{
    "DROP_CNT_WRED_DROPS",
#if RU_INCLUDE_DESC
    "",
    "Drop counter counts WRED drops by color per queue.\nIn order to enable this feature the drop counter should be configured to count drops. if the drop counter is configured count max occupancy per queue, it will override WRED drops count.\ncolor 0 - is written in dropped bytes field (word0)\ncolor 1 - is written in dropped pkts field (word1)\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_WRED_DROPS_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_WRED_DROPS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_WRED_DROPS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: REQUEUE_DROP_ON_EPSRAM_CONGESTION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_REQUEUE_DROP_ON_EPSRAM_CONGESTION_DISABLE_FIELD =
{
    "REQUEUE_DROP_ON_EPSRAM_CONGESTION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "When this bit is set re-queued EPSRAM PDs are not dropped on EPSRAM congestion. Example: PDs arriving to port queues in Service queue configuration.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_REQUEUE_DROP_ON_EPSRAM_CONGESTION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_REQUEUE_DROP_ON_EPSRAM_CONGESTION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_REQUEUE_DROP_ON_EPSRAM_CONGESTION_DISABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GLBL_EGR_DROP_CNT_READ_CLEAR_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_DROP_CNT_READ_CLEAR_ENABLE_FIELD =
{
    "GLBL_EGR_DROP_CNT_READ_CLEAR_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Indicates whether the QM_GLOBAL_EGRESS_DROP_COUNTER counter is read clear.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_DROP_CNT_READ_CLEAR_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_DROP_CNT_READ_CLEAR_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_DROP_CNT_READ_CLEAR_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GLBL_EGR_AQM_DROP_CNT_READ_CLEAR_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_AQM_DROP_CNT_READ_CLEAR_ENABLE_FIELD =
{
    "GLBL_EGR_AQM_DROP_CNT_READ_CLEAR_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Indicates whether the QM_GLOBAL_EGRESS_AQM_DROP_COUNTER counter is read clear.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_AQM_DROP_CNT_READ_CLEAR_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_AQM_DROP_CNT_READ_CLEAR_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_AQM_DROP_CNT_READ_CLEAR_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_GENERAL_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_PKTS_READ_CLEAR_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_BYTES_READ_CLEAR_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_PKTS_SELECT_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_MAX_OCCUPANCY_BYTES_SELECT_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_FREE_WITH_CONTEXT_LAST_SEARCH_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRED_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_BYTE_CONGESTION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_OCCUPANCY_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_FPM_CONGESTION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_QUEUE_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DDR_COPY_DECISION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DONT_SEND_MC_BIT_TO_BBH_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_TIMEOUT_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRPD_FIFO_CONGESTION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_BUFFER_GLOBAL_RES_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_PRESERVE_PD_WITH_FPM_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_RESIDUE_PER_QUEUE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_WRPD_FIFO_CONGESTION_BP_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_FPM_UG_FLOW_CTRL_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_WRITE_MULTI_SLAVE_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DDR_PD_CONGESTION_AGG_PRIORITY_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_PSRAM_OCCUPANCY_DROP_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_QM_DDR_WRITE_ALIGNMENT_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_EXCLUSIVE_DONT_DROP_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_CLOSE_AGGREGATION_ON_MIRROR_CHANGE_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_GPON_DBR_CEIL_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_DROP_CNT_WRED_DROPS_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_REQUEUE_DROP_ON_EPSRAM_CONGESTION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_DROP_CNT_READ_CLEAR_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_GLBL_EGR_AQM_DROP_CNT_READ_CLEAR_ENABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_GENERAL_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL_REG =
{
    "GLOBAL_CFG_QM_GENERAL_CTRL",
#if RU_INCLUDE_DESC
    "QM_GENERAL_CTRL Register",
    "QM General Control register\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2053,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    32,
    QM_GLOBAL_CFG_QM_GENERAL_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_FPM_CONTROL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_FPM_CONTROL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_POOL_BP_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_POOL_BP_ENABLE_FIELD =
{
    "FPM_POOL_BP_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "This field indicates whether crossing the per pool FPM buffer prefetch FIFO occupancy thresholds will result in dropping packets or in applying back pressure to the re-order.\n0 - drop packets\n1 - apply back pressure\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_POOL_BP_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_POOL_BP_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_POOL_BP_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_CONGESTION_BP_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_CONGESTION_BP_ENABLE_FIELD =
{
    "FPM_CONGESTION_BP_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "This field indicates whether crossing the FPM congestion threshold will result in dropping packets or in applying back pressure to the re-order.\n0 - drop packets\n1 - apply back pressure\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_CONGESTION_BP_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_CONGESTION_BP_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_CONGESTION_BP_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_FORCE_BP_LVL *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_FORCE_BP_LVL_FIELD =
{
    "FPM_FORCE_BP_LVL",
#if RU_INCLUDE_DESC
    "",
    "Min pool occupancy which forces BP even if QM is working in drop mode. The purpose of this reg is to solve cases when exclusive_dont_drop packets exist in QM + pools are shallow. BP_EN = MIN(POOL0,POOL1,POOL2,POOL3) < FPM_FORCE_BP_LVL.\nWhen set to 0, BP isnt applied. It isnt recommended since a packet of an exclusive dont drop queue can receive dirty/used FPM buffer.\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_FORCE_BP_LVL_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_FORCE_BP_LVL_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_FORCE_BP_LVL_FIELD_SHIFT },
    5,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFETCH_MIN_POOL_SIZE *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_MIN_POOL_SIZE_FIELD =
{
    "FPM_PREFETCH_MIN_POOL_SIZE",
#if RU_INCLUDE_DESC
    "",
    "FPM elementary token size:\nIf (FPM_ELEMENTARY_TOKEN_SEL[27]==0) then:\n0: 4KB\n1: 8KB\n2: 16KB\n\nIf (FPM_ELEMENTARY_TOKEN_SEL[27]==1) then:\n0: 512B\n1: 1KB\n2: 2KB\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_MIN_POOL_SIZE_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_MIN_POOL_SIZE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_MIN_POOL_SIZE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_PREFETCH_PENDING_REQ_LIMIT *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_PENDING_REQ_LIMIT_FIELD =
{
    "FPM_PREFETCH_PENDING_REQ_LIMIT",
#if RU_INCLUDE_DESC
    "",
    "The allowed on the fly FPM prefetch pending Alloc requests to the FPM.\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_PENDING_REQ_LIMIT_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_PENDING_REQ_LIMIT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_PENDING_REQ_LIMIT_FIELD_SHIFT },
    16,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_OVERRIDE_BB_ID_EN *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_EN_FIELD =
{
    "FPM_OVERRIDE_BB_ID_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable FPM BB ID override with non default value\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_OVERRIDE_BB_ID_VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_VALUE_FIELD =
{
    "FPM_OVERRIDE_BB_ID_VALUE",
#if RU_INCLUDE_DESC
    "",
    "Value to override the default FPM BB ID.\n\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_VALUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_ELEMENTARY_TOKEN_SEL *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_CONTROL_FPM_ELEMENTARY_TOKEN_SEL_FIELD =
{
    "FPM_ELEMENTARY_TOKEN_SEL",
#if RU_INCLUDE_DESC
    "",
    "This field indicates the elementary token that is used in FPM_PREFETCH_MIN_POOL_SIZE\n0 - for 68660B0 - Lotus\n1 - for 68850A0 - Redwood\n",
#endif
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_ELEMENTARY_TOKEN_SEL_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_ELEMENTARY_TOKEN_SEL_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_CONTROL_FPM_ELEMENTARY_TOKEN_SEL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_FPM_CONTROL_FIELDS[] =
{
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_POOL_BP_ENABLE_FIELD,
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_CONGESTION_BP_ENABLE_FIELD,
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_FORCE_BP_LVL_FIELD,
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_MIN_POOL_SIZE_FIELD,
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_PREFETCH_PENDING_REQ_LIMIT_FIELD,
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_EN_FIELD,
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_OVERRIDE_BB_ID_VALUE_FIELD,
    &QM_GLOBAL_CFG_FPM_CONTROL_FPM_ELEMENTARY_TOKEN_SEL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_FPM_CONTROL *****/
const ru_reg_rec QM_GLOBAL_CFG_FPM_CONTROL_REG =
{
    "GLOBAL_CFG_FPM_CONTROL",
#if RU_INCLUDE_DESC
    "FPM_CONTROL Register",
    "FPM Control Register\n\nAdditonal FPM registers can be found below - Enhancement registers\n",
#endif
    32,
    { QM_GLOBAL_CFG_FPM_CONTROL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2054,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    QM_GLOBAL_CFG_FPM_CONTROL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_PD_CONGESTION_DROP_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PD_CONGESTION_DROP_ENABLE_FIELD =
{
    "DDR_PD_CONGESTION_DROP_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP\n\nThis field indicates whether crossing the DDR Pipe thresholds will result in dropping packets or in applying back pressure to the re-order.\n0 - apply back pressure\n1 - drop packets\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PD_CONGESTION_DROP_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PD_CONGESTION_DROP_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PD_CONGESTION_DROP_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_PIPE_LOWER_THR *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_LOWER_THR_FIELD =
{
    "DDR_PIPE_LOWER_THR",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP\n\nDDR copy Pipe Lower Threshold.\nWhen working in packet drop mode (DDR_PD_CONGESTION_DROP_ENABLE=1), Then:\n* If (DDR copy pipe occupancy) > (DDR_PIPE_HIGHER_THR), then packets in low/high priority are dropped (only exclusive packets are not dropped).\n* If (DDR_PIPE_LOWER_THR) < (DDR copy pipe occupancy) <= (DDR_PIPE_HIGHER_THR), then packets in low priority are dropped.\n* If (DDR copy pipe occupancy) <=  (DDR_PIPE_LOWER_THR), then no packets are dropped.\nWhen working in backpressure mode (DDR_PD_CONGESTION_DROP_ENABLE=0), Then if (DDR copy pipe occupancy) > (DDR_PIPE_HIGHER_THR), then backpressure is applied to re-order (in this case DDR_PIPE_LOWER_THR is dont care).\n",
#endif
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_LOWER_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_LOWER_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_LOWER_THR_FIELD_SHIFT },
    96,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_PIPE_HIGHER_THR *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_HIGHER_THR_FIELD =
{
    "DDR_PIPE_HIGHER_THR",
#if RU_INCLUDE_DESC
    "",
    "DDR copy Pipe Lower Threshold.\nWhen working in packet drop mode (DDR_PD_CONGESTION_DROP_ENABLE=1), Then:\n* If (DDR copy pipe occupancy) > (DDR_PIPE_HIGHER_THR), then packets in low/high priority are dropped (only exclusive packets are not dropped).\n* If (DDR_PIPE_LOWER_THR) < (DDR copy pipe occupancy) <= (DDR_PIPE_HIGHER_THR), then packets in low priority are dropped.\n* If (DDR copy pipe occupancy) <= (DDR_PIPE_LOWER_THR), then no packets are dropped.\nWhen working in backpressure mode (DDR_PD_CONGESTION_DROP_ENABLE=0), Then if (DDR copy pipe occupancy) > (DDR_PIPE_HIGHER_THR), then backpressure is applied to re-order (in this case DDR_PIPE_LOWER_THR is dont care).\nIMPORTANT: recommended maximum value is 0x7B in order to avoid performance degradation when working with aggregation timeout enable\n",
#endif
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_HIGHER_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_HIGHER_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_HIGHER_THR_FIELD_SHIFT },
    244,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_FIELDS[] =
{
    &QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PD_CONGESTION_DROP_ENABLE_FIELD,
    &QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_LOWER_THR_FIELD,
    &QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_DDR_PIPE_HIGHER_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL *****/
const ru_reg_rec QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_REG =
{
    "GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL",
#if RU_INCLUDE_DESC
    "DDR_PD_CONGESTION_CONTROL Register",
    "DDR PD Congestion Control Register\n",
#endif
    32,
    { QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2055,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: TOTAL_PD_THR *****/
const ru_field_rec QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_TOTAL_PD_THR_FIELD =
{
    "TOTAL_PD_THR",
#if RU_INCLUDE_DESC
    "",
    "If the number of PDs for a certain queue exceeds this value, then PDs will be dropped.\n",
#endif
    { QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_TOTAL_PD_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_TOTAL_PD_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_TOTAL_PD_THR_FIELD_SHIFT },
    65536,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_TOTAL_PD_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_REG =
{
    "GLOBAL_CFG_QM_PD_CONGESTION_CONTROL",
#if RU_INCLUDE_DESC
    "QM_PD_CONGESTION_CONTROL Register",
    "QM PD Congestion Control Register\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2056,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_AGGREGATION_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_AGGREGATION_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MAX_AGG_BYTES *****/
const ru_field_rec QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_BYTES_FIELD =
{
    "MAX_AGG_BYTES",
#if RU_INCLUDE_DESC
    "",
    "This field indicates the maximum number of bytes in an aggregated PD.\n",
#endif
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_BYTES_FIELD_MASK },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_BYTES_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_BYTES_FIELD_SHIFT },
    512,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MAX_AGG_PKTS *****/
const ru_field_rec QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_PKTS_FIELD =
{
    "MAX_AGG_PKTS",
#if RU_INCLUDE_DESC
    "",
    "This field indicates the maximum number of packets in an aggregated PD\n",
#endif
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_PKTS_FIELD_MASK },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_PKTS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_PKTS_FIELD_SHIFT },
    63,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MIN_AGG_PKT_SIZE *****/
const ru_field_rec QM_GLOBAL_CFG_AGGREGATION_CTRL_MIN_AGG_PKT_SIZE_FIELD =
{
    "MIN_AGG_PKT_SIZE",
#if RU_INCLUDE_DESC
    "",
    "This indicates the minimum Packet size that can be aggregated.\nconfigured value should include 8B of EH.\nDefault for 24B pkts (24B+8B) = 32B\nPackets smaller then this value will not be aggregated, or close current agg.\n\nconfig value must be aligned to 8B\n",
#endif
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MIN_AGG_PKT_SIZE_FIELD_MASK },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MIN_AGG_PKT_SIZE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_MIN_AGG_PKT_SIZE_FIELD_SHIFT },
    32,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_AGGREGATION_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_BYTES_FIELD,
    &QM_GLOBAL_CFG_AGGREGATION_CTRL_MAX_AGG_PKTS_FIELD,
    &QM_GLOBAL_CFG_AGGREGATION_CTRL_MIN_AGG_PKT_SIZE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_AGGREGATION_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_AGGREGATION_CTRL_REG =
{
    "GLOBAL_CFG_AGGREGATION_CTRL",
#if RU_INCLUDE_DESC
    "AGGREGATION_CTRL Register",
    "Aggregation Control register\n",
#endif
    32,
    { QM_GLOBAL_CFG_AGGREGATION_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2057,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_GLOBAL_CFG_AGGREGATION_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_AGGREGATION_CTRL2, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_AGGREGATION_CTRL2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: AGG_POOL_SEL_EN *****/
const ru_field_rec QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_EN_FIELD =
{
    "AGG_POOL_SEL_EN",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP\nEnable pool selection for aggregarion according to AGG_POOL_SEL configuration and not according to min_buffer_size config\n",
#endif
    { QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AGG_POOL_SEL *****/
const ru_field_rec QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_FIELD =
{
    "AGG_POOL_SEL",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP\nThis register sets the the size of the pool to use for Agg Packets.\nSince the design can now support max AGG of any size up to 640 (and even till 1024) there should be an explicit configuration to which pool to use.\n\n-> POOL0 - Use 8 buffers\n-> POOL1 - Use 4 buffers\n-> POOL2 - Use 2 buffers\n-> POOL3 - Use 1 buffers\n\nThis configuration needs to take into account the min_buffer_size and max_agg_size in order to make sure that the correct pool is chosen for agg\n\ne.g. min buffer size is 256 and max_agg_byte is 1016. will require pool of 4 buffers\n",
#endif
    { QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_FIELD_MASK },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_FIELD_SHIFT },
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_AGGREGATION_CTRL2_FIELDS[] =
{
    &QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_EN_FIELD,
    &QM_GLOBAL_CFG_AGGREGATION_CTRL2_AGG_POOL_SEL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_AGGREGATION_CTRL2 *****/
const ru_reg_rec QM_GLOBAL_CFG_AGGREGATION_CTRL2_REG =
{
    "GLOBAL_CFG_AGGREGATION_CTRL2",
#if RU_INCLUDE_DESC
    "AGGREGATION_CTRL_2 Register",
    "Aggregation Control 2nd register\n",
#endif
    32,
    { QM_GLOBAL_CFG_AGGREGATION_CTRL2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2058,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_AGGREGATION_CTRL2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_BASE_ADDR *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_FPM_BASE_ADDR_FIELD =
{
    "FPM_BASE_ADDR",
#if RU_INCLUDE_DESC
    "",
    "FPM Base Address. This is the 32-bit MSBs out of the 40-bit address.\nMultiply this field by 256 to get the 40-bit address.\nExample:\nIf desired base address is 0x0080_0000\nThe FPM_BASE_ADDR field should be configured to: 0x0000_8000.\n",
#endif
    { QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_FPM_BASE_ADDR_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_FPM_BASE_ADDR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_FPM_BASE_ADDR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_FIELDS[] =
{
    &QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_FPM_BASE_ADDR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR *****/
const ru_reg_rec QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_REG =
{
    "GLOBAL_CFG_FPM_COHERENT_BASE_ADDR",
#if RU_INCLUDE_DESC
    "FPM_COHERENT_BASE_ADDR Register",
    "N/A for CRDP\n\nFPM Base Address for PDs that have the coherent bit set\n",
#endif
    32,
    { QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2059,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_DDR_SOP_OFFSET, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_DDR_SOP_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_SOP_OFFSET0 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET0_FIELD =
{
    "DDR_SOP_OFFSET0",
#if RU_INCLUDE_DESC
    "",
    "DDR SOP Offset option 0. Obsolete, not in use since 63146A0.\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET0_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET0_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET0_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_SOP_OFFSET1 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET1_FIELD =
{
    "DDR_SOP_OFFSET1",
#if RU_INCLUDE_DESC
    "",
    "DDR SOP Offset option 1. Obsolete, not in use since 63146A0.\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET1_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET1_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET1_FIELD_SHIFT },
    98,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_DDR_SOP_OFFSET_FIELDS[] =
{
    &QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET0_FIELD,
    &QM_GLOBAL_CFG_DDR_SOP_OFFSET_DDR_SOP_OFFSET1_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_DDR_SOP_OFFSET *****/
const ru_reg_rec QM_GLOBAL_CFG_DDR_SOP_OFFSET_REG =
{
    "GLOBAL_CFG_DDR_SOP_OFFSET",
#if RU_INCLUDE_DESC
    "DDR_SOP_OFFSET Register",
    "DDR SOP Offset options. Obsolete, not in use since 63146A0.\n",
#endif
    32,
    { QM_GLOBAL_CFG_DDR_SOP_OFFSET_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2060,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_DDR_SOP_OFFSET_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EPON_LINE_RATE *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_LINE_RATE_FIELD =
{
    "EPON_LINE_RATE",
#if RU_INCLUDE_DESC
    "",
    "EPON Line Rate\n0 - 1G\n1 - 10G\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_LINE_RATE_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_LINE_RATE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_LINE_RATE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EPON_CRC_ADD_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_CRC_ADD_DISABLE_FIELD =
{
    "EPON_CRC_ADD_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "If this bit is not set then 4-bytes will be added to the ghost reporting accumulated bytes and to the byte overhead calculation input\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_CRC_ADD_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_CRC_ADD_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_CRC_ADD_DISABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MAC_FLOW_OVERWRITE_CRC_EN *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_EN_FIELD =
{
    "MAC_FLOW_OVERWRITE_CRC_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables to overwrite CRC addition specified MAC FLOW in the field below.\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MAC_FLOW_OVERWRITE_CRC *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_FIELD =
{
    "MAC_FLOW_OVERWRITE_CRC",
#if RU_INCLUDE_DESC
    "",
    "MAC flow ID to force disable CRC addition\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EPON_8021AE *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_8021AE_FIELD =
{
    "EPON_8021AE",
#if RU_INCLUDE_DESC
    "",
    "If this bit is set then EPON_8021AE will be enabled in the ghost reporting\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_8021AE_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_8021AE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_8021AE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EPON_SCI *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_SCI_FIELD =
{
    "EPON_SCI",
#if RU_INCLUDE_DESC
    "",
    "If this bit is set then EPON_SCI will be enabled in the ghost reporting\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_SCI_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_SCI_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_SCI_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EPON_FEC_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_FEC_ENABLE_FIELD =
{
    "EPON_FEC_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "If this bit is set then EPON_FEC will be enabled in the ghost reporting\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_FEC_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_FEC_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_FEC_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FEC_IPG_LENGTH *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_FEC_IPG_LENGTH_FIELD =
{
    "FEC_IPG_LENGTH",
#if RU_INCLUDE_DESC
    "",
    "FEC IPG Length\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_FEC_IPG_LENGTH_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_FEC_IPG_LENGTH_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_FEC_IPG_LENGTH_FIELD_SHIFT },
    10,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_LINE_RATE_FIELD,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_CRC_ADD_DISABLE_FIELD,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_EN_FIELD,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_MAC_FLOW_OVERWRITE_CRC_FIELD,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_8021AE_FIELD,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_SCI_FIELD,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_EPON_FEC_ENABLE_FIELD,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_FEC_IPG_LENGTH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_REG =
{
    "GLOBAL_CFG_EPON_OVERHEAD_CTRL",
#if RU_INCLUDE_DESC
    "EPON_OVERHEAD_CTRL Register",
    "EPON Ghost reporting configuration\n",
#endif
    32,
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2061,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_BBHTX_FIFO_ADDR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_BBHTX_FIFO_ADDR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ADDR *****/
const ru_field_rec QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_ADDR_FIELD =
{
    "ADDR",
#if RU_INCLUDE_DESC
    "",
    "ADDR\n",
#endif
    { QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_ADDR_FIELD_MASK },
    { QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_ADDR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_ADDR_FIELD_SHIFT },
    5,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BBHTX_REQ_OTF *****/
const ru_field_rec QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_BBHTX_REQ_OTF_FIELD =
{
    "BBHTX_REQ_OTF",
#if RU_INCLUDE_DESC
    "",
    "BBHTX_REQ_OTF\n",
#endif
    { QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_BBHTX_REQ_OTF_FIELD_MASK },
    { QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_BBHTX_REQ_OTF_FIELD_WIDTH },
    { QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_BBHTX_REQ_OTF_FIELD_SHIFT },
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_FIELDS[] =
{
    &QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_ADDR_FIELD,
    &QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_BBHTX_REQ_OTF_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_BBHTX_FIFO_ADDR *****/
const ru_reg_rec QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_REG =
{
    "GLOBAL_CFG_BBHTX_FIFO_ADDR",
#if RU_INCLUDE_DESC
    "BBHTX_FIFO_ADDR Register",
    "bit 10:5 of BBs target address to QM. relevant only for project where the BBHTX_SDMA are external to QM\n",
#endif
    32,
    { QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2062,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: TO_VAL0 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL0_FIELD =
{
    "TO_VAL0",
#if RU_INCLUDE_DESC
    "",
    "Timeout value\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL0_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL0_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL0_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMER0 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER0_FIELD =
{
    "TIMER0",
#if RU_INCLUDE_DESC
    "",
    "Choose one of 4 timers (each has its own prescalar resolution)\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER0_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER0_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER0_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TO_VAL1 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL1_FIELD =
{
    "TO_VAL1",
#if RU_INCLUDE_DESC
    "",
    "Timeout value\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL1_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL1_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL1_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMER1 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER1_FIELD =
{
    "TIMER1",
#if RU_INCLUDE_DESC
    "",
    "Choose one of 4 timers (each has its own prescalar resolution)\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER1_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER1_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER1_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TO_VAL2 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL2_FIELD =
{
    "TO_VAL2",
#if RU_INCLUDE_DESC
    "",
    "Timeout value\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL2_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL2_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL2_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMER2 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER2_FIELD =
{
    "TIMER2",
#if RU_INCLUDE_DESC
    "",
    "Choose one of 4 timers (each has its own prescalar resolution)\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER2_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER2_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER2_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TO_VAL3 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL3_FIELD =
{
    "TO_VAL3",
#if RU_INCLUDE_DESC
    "",
    "Timeout value\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL3_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL3_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL3_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMER3 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER3_FIELD =
{
    "TIMER3",
#if RU_INCLUDE_DESC
    "",
    "Choose one of 4 timers (each has its own prescalar resolution)\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER3_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER3_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER3_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL0_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER0_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL1_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER1_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL2_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER2_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TO_VAL3_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_TIMER3_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_REG =
{
    "GLOBAL_CFG_QM_AGG_TO_GSU_CFG",
#if RU_INCLUDE_DESC
    "QM_AGG_TO_GSU_CFG 0..15 Register",
    "Aggregation Timeout per GSU configuration.\nChoose timer resolution, occupancy enable and timeout value for each GSU\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_REG_OFFSET },
    { QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_REG_RAM_CNT, 4 },
    { 0, 0 },
    2063,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    8,
    QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PRE_SC0 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC0_FIELD =
{
    "PRE_SC0",
#if RU_INCLUDE_DESC
    "",
    "defines the granularity of the prescaler counter:\n0 = 10bits\n1 = 11bits\n2 = 12bits\n3 = 13bits\n4 = 14bits\n5 = 15bits\n6 = 16bits\n7 = 17bits\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC0_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC0_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PRE_SC1 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC1_FIELD =
{
    "PRE_SC1",
#if RU_INCLUDE_DESC
    "",
    "defines the granularity of the prescaler counter:\n0 = 10bits\n1 = 11bits\n2 = 12bits\n3 = 13bits\n4 = 14bits\n5 = 15bits\n6 = 16bits\n7 = 17bits\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC1_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC1_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC1_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PRE_SC2 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC2_FIELD =
{
    "PRE_SC2",
#if RU_INCLUDE_DESC
    "",
    "defines the granularity of the prescaler counter:\n0 = 10bits\n1 = 11bits\n2 = 12bits\n3 = 13bits\n4 = 14bits\n5 = 15bits\n6 = 16bits\n7 = 17bits\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC2_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC2_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC2_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PRE_SC3 *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC3_FIELD =
{
    "PRE_SC3",
#if RU_INCLUDE_DESC
    "",
    "defines the granularity of the prescaler counter:\n0 = 10bits\n1 = 11bits\n2 = 12bits\n3 = 13bits\n4 = 14bits\n5 = 15bits\n6 = 16bits\n7 = 17bits\n",
#endif
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC3_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC3_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC3_FIELD_SHIFT },
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC0_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC1_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC2_FIELD,
    &QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_PRE_SC3_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_REG =
{
    "GLOBAL_CFG_QM_AGG_TO_TIMER_CFG",
#if RU_INCLUDE_DESC
    "QM_AGG_TO_TIMER_CFG Register",
    "Define 4 aggregation timeout timers pre scalars\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2064,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_DQM_Q_BUF_INIT, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_DQM_Q_BUF_INIT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: Q_BUF_INIT *****/
const ru_field_rec QM_GLOBAL_CFG_DQM_Q_BUF_INIT_Q_BUF_INIT_FIELD =
{
    "Q_BUF_INIT",
#if RU_INCLUDE_DESC
    "",
    "Number of queues to init their initial buffer address\n000 - 32K\n001 - 24K\n010 - 16K\n011 - 8K\n100 - 4K\n101 - 2K\n110 - 111 - Reserved\n\n",
#endif
    { QM_GLOBAL_CFG_DQM_Q_BUF_INIT_Q_BUF_INIT_FIELD_MASK },
    { QM_GLOBAL_CFG_DQM_Q_BUF_INIT_Q_BUF_INIT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DQM_Q_BUF_INIT_Q_BUF_INIT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_DQM_Q_BUF_INIT_FIELDS[] =
{
    &QM_GLOBAL_CFG_DQM_Q_BUF_INIT_Q_BUF_INIT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_DQM_Q_BUF_INIT *****/
const ru_reg_rec QM_GLOBAL_CFG_DQM_Q_BUF_INIT_REG =
{
    "GLOBAL_CFG_DQM_Q_BUF_INIT",
#if RU_INCLUDE_DESC
    "DQM_QUEUE_BUF_INIT Register",
    "Number of queues to init their initial buffer address\n",
#endif
    32,
    { QM_GLOBAL_CFG_DQM_Q_BUF_INIT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2065,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_DQM_Q_BUF_INIT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_NUM *****/
const ru_field_rec QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_QUEUE_NUM_FIELD =
{
    "QUEUE_NUM",
#if RU_INCLUDE_DESC
    "",
    "Queue num\n",
#endif
    { QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_QUEUE_NUM_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_QUEUE_NUM_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_QUEUE_NUM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_FLUSH_EN_FIELD =
{
    "FLUSH_EN",
#if RU_INCLUDE_DESC
    "",
    "flush queue enable\n",
#endif
    { QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_FLUSH_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_FLUSH_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_FLUSH_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_QUEUE_NUM_FIELD,
    &QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_FLUSH_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_REG =
{
    "GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE",
#if RU_INCLUDE_DESC
    "QM_EGRESS_FLUSH_QUEUE Register",
    "0-8b: queue to flush\n9b:   enable flush\n\n\n\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2066,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PRESCALER_GRANULARITY *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PRESCALER_GRANULARITY_FIELD =
{
    "PRESCALER_GRANULARITY",
#if RU_INCLUDE_DESC
    "",
    "defines the granularity of the prescaler counter:\n0 = 10bits\n1 = 11bits\n2 = 12bits\n3 = 13bits\n4 = 14bits\n5 = 15bits\n6 = 16bits\n7 = 17bits (to support 1GHz clk)\n\n\n",
#endif
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PRESCALER_GRANULARITY_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PRESCALER_GRANULARITY_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PRESCALER_GRANULARITY_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AGGREGATION_TIMEOUT_VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_AGGREGATION_TIMEOUT_VALUE_FIELD =
{
    "AGGREGATION_TIMEOUT_VALUE",
#if RU_INCLUDE_DESC
    "",
    "Aggregation timeout value, counted in prescaler counters cycles.\nvalid values = [1..15]\n0 - isnt supported\n\n\n",
#endif
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_AGGREGATION_TIMEOUT_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_AGGREGATION_TIMEOUT_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_AGGREGATION_TIMEOUT_VALUE_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PD_OCCUPANCY_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_EN_FIELD =
{
    "PD_OCCUPANCY_EN",
#if RU_INCLUDE_DESC
    "",
    "If set, aggregation of queues with PD occupancy more than encoded on PD_OCCUPANCY_VALUE arent closed even if the timer is expired.\nIf not set, then aggregation is closed after queues timer expires\n",
#endif
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_EN_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PD_OCCUPANCY_VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_VALUE_FIELD =
{
    "PD_OCCUPANCY_VALUE",
#if RU_INCLUDE_DESC
    "",
    "if PD_OCCUPANCY_EN == 1 then\nAggregations of queues with more than PD_OCCUPNACY pds value (total_valid counter) are not closed on timeout.\nvalue of 0 is illegal, since the aggregation is counted as 1.\n\n",
#endif
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_VALUE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PRESCALER_GRANULARITY_FIELD,
    &QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_AGGREGATION_TIMEOUT_VALUE_FIELD,
    &QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_EN_FIELD,
    &QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_PD_OCCUPANCY_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_REG =
{
    "GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL",
#if RU_INCLUDE_DESC
    "QM_AGGREGATION_TIMER_CTRL Register",
    "Open aggregation will be forced to close after internal timer expiration.\nThe first byte (0-7bits) controls the granularity of the internal counter (valid value 0x0-0x3)\nThe second byte (8-15bits) controls the timout value (valid values 0x0-0x7), which is counted according to granularity cycles.\nthe 16bit is enable for the mechanism\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2067,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FPM_GBL_CNT *****/
const ru_field_rec QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_FPM_GBL_CNT_FIELD =
{
    "FPM_GBL_CNT",
#if RU_INCLUDE_DESC
    "",
    "FPM global counter\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_FPM_GBL_CNT_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_FPM_GBL_CNT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_FPM_GBL_CNT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_FPM_GBL_CNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_REG =
{
    "GLOBAL_CFG_QM_FPM_UG_GBL_CNT",
#if RU_INCLUDE_DESC
    "QM_FPM_UG_GBL_CNT Register",
    "FPM global user group counter:\nUG0-3 + UG7\n\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2068,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DUMMY_PROFILE_0 *****/
const ru_field_rec QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_0_FIELD =
{
    "DUMMY_PROFILE_0",
#if RU_INCLUDE_DESC
    "",
    "DDR dummy spare room profile 0\n",
#endif
    { QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_0_FIELD_MASK },
    { QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_0_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DUMMY_PROFILE_1 *****/
const ru_field_rec QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_1_FIELD =
{
    "DUMMY_PROFILE_1",
#if RU_INCLUDE_DESC
    "",
    "DDR dummy spare room profile 1\n",
#endif
    { QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_1_FIELD_MASK },
    { QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_1_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_FIELDS[] =
{
    &QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_0_FIELD,
    &QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_DUMMY_PROFILE_1_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID *****/
const ru_reg_rec QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_REG =
{
    "GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID",
#if RU_INCLUDE_DESC
    "DUMMY_SPARE_ROOM_PROFILE_ID Register",
    "DUMMY_SPARE_ROOM_PROFILE_ID\n",
#endif
    32,
    { QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2069,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_MEM_AUTO_INIT, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_MEM_AUTO_INIT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MEM_INIT_EN *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_INIT_EN_FIELD =
{
    "MEM_INIT_EN",
#if RU_INCLUDE_DESC
    "",
    "Memory auto init enable\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_INIT_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_INIT_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_INIT_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MEM_SEL_INIT *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SEL_INIT_FIELD =
{
    "MEM_SEL_INIT",
#if RU_INCLUDE_DESC
    "",
    "Select which memory to AUTO INIT\n\n3b000: qm_total_valid_counter\n3b001: qm_drop_counter\n3b010: qm_dqm_valid_counter\n3b011: qm_epon_rpt_cnt_counter\n3b111: All memoires\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SEL_INIT_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SEL_INIT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SEL_INIT_FIELD_SHIFT },
    7,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MEM_SIZE_INIT *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SIZE_INIT_FIELD =
{
    "MEM_SIZE_INIT",
#if RU_INCLUDE_DESC
    "",
    "What is the size of the memory (according to the Number of Qs)\n\n3b000: 96\n3b001: 128\n3b010: 160\n3b011: 288\n3b100: 448\n3b101: 2K\n3b110: 8K\n3b111: 32K\nTRIGGERS_HW\n\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SIZE_INIT_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SIZE_INIT_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SIZE_INIT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR_RR_RD_ON_INIT_EN *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_EGR_RR_RD_ON_INIT_EN_FIELD =
{
    "EGR_RR_RD_ON_INIT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable read from egress pop RR memories during memory init\n\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_EGR_RR_RD_ON_INIT_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_EGR_RR_RD_ON_INIT_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_EGR_RR_RD_ON_INIT_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: R3 *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_R3_FIELD =
{
    "R3",
#if RU_INCLUDE_DESC
    "",
    "reserved\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_R3_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_R3_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_R3_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_MEM_AUTO_INIT_FIELDS[] =
{
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_INIT_EN_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SEL_INIT_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_MEM_SIZE_INIT_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_EGR_RR_RD_ON_INIT_EN_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_R3_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_MEM_AUTO_INIT *****/
const ru_reg_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_REG =
{
    "GLOBAL_CFG_MEM_AUTO_INIT",
#if RU_INCLUDE_DESC
    "MEMORY_AUTO_INIT Register",
    "Memory init mechanism:\n2b00: qm_total_valid_counter\n2b01: qm_drop_counter\n2b10: qm_dqm_valid_counter\n2b11: qm_epon_rpt_cnt_counter\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2070,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    QM_GLOBAL_CFG_MEM_AUTO_INIT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_MEM_AUTO_INIT_STS, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_MEM_AUTO_INIT_STS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MEM_INIT_DONE *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_MEM_INIT_DONE_FIELD =
{
    "MEM_INIT_DONE",
#if RU_INCLUDE_DESC
    "",
    "Memory auto init done\nBit is asserted when init is done.\nBit is de-asserted when init starts\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_MEM_INIT_DONE_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_MEM_INIT_DONE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_MEM_INIT_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_MEM_INIT_DONE *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_DQM_MEM_INIT_DONE_FIELD =
{
    "DQM_MEM_INIT_DONE",
#if RU_INCLUDE_DESC
    "",
    "DQM Memory auto init done\nBit is asserted when DQM init is done.\n\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_DQM_MEM_INIT_DONE_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_DQM_MEM_INIT_DONE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_DQM_MEM_INIT_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR_POP_MEM_INIT_DONE *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_EGR_POP_MEM_INIT_DONE_FIELD =
{
    "EGR_POP_MEM_INIT_DONE",
#if RU_INCLUDE_DESC
    "",
    "Egress Pop Memories auto init done\nBit is asserted when init is done.\nBit is de-asserted when init starts\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_EGR_POP_MEM_INIT_DONE_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_EGR_POP_MEM_INIT_DONE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_EGR_POP_MEM_INIT_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PDFIFO_MEM_INIT_DONE *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PDFIFO_MEM_INIT_DONE_FIELD =
{
    "PDFIFO_MEM_INIT_DONE",
#if RU_INCLUDE_DESC
    "",
    "PDFIFO Memories auto init done\nBit is asserted when init is done.\nBit is de-asserted when init starts\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PDFIFO_MEM_INIT_DONE_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PDFIFO_MEM_INIT_DONE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PDFIFO_MEM_INIT_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PUSH_BYP_MEM_INIT_DONE *****/
const ru_field_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PUSH_BYP_MEM_INIT_DONE_FIELD =
{
    "PUSH_BYP_MEM_INIT_DONE",
#if RU_INCLUDE_DESC
    "",
    "Memory auto init for free buffer bypass push done\nBit is asserted when init is done.\nBit is de-asserted when init starts\n",
#endif
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PUSH_BYP_MEM_INIT_DONE_FIELD_MASK },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PUSH_BYP_MEM_INIT_DONE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PUSH_BYP_MEM_INIT_DONE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_FIELDS[] =
{
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_MEM_INIT_DONE_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_DQM_MEM_INIT_DONE_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_EGR_POP_MEM_INIT_DONE_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PDFIFO_MEM_INIT_DONE_FIELD,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_PUSH_BYP_MEM_INIT_DONE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_MEM_AUTO_INIT_STS *****/
const ru_reg_rec QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_REG =
{
    "GLOBAL_CFG_MEM_AUTO_INIT_STS",
#if RU_INCLUDE_DESC
    "MEMORY_AUTO_INIT_STATUS Register",
    "Memory init status\n\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2071,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_0_NUM_OF_TKNS *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_0_NUM_OF_TKNS_FIELD =
{
    "POOL_0_NUM_OF_TKNS",
#if RU_INCLUDE_DESC
    "",
    "Number of tokens used for each buffer in pool0\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_0_NUM_OF_TKNS_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_0_NUM_OF_TKNS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_0_NUM_OF_TKNS_FIELD_SHIFT },
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_1_NUM_OF_TKNS *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_1_NUM_OF_TKNS_FIELD =
{
    "POOL_1_NUM_OF_TKNS",
#if RU_INCLUDE_DESC
    "",
    "Number of tokens used for each buffer in pool1\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_1_NUM_OF_TKNS_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_1_NUM_OF_TKNS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_1_NUM_OF_TKNS_FIELD_SHIFT },
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_2_NUM_OF_TKNS *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_2_NUM_OF_TKNS_FIELD =
{
    "POOL_2_NUM_OF_TKNS",
#if RU_INCLUDE_DESC
    "",
    "Number of tokens used for each buffer in pool2\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_2_NUM_OF_TKNS_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_2_NUM_OF_TKNS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_2_NUM_OF_TKNS_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_3_NUM_OF_TKNS *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_3_NUM_OF_TKNS_FIELD =
{
    "POOL_3_NUM_OF_TKNS",
#if RU_INCLUDE_DESC
    "",
    "Number of tokens used for each buffer in pool3\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_3_NUM_OF_TKNS_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_3_NUM_OF_TKNS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_3_NUM_OF_TKNS_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_FIELDS[] =
{
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_0_NUM_OF_TKNS_FIELD,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_1_NUM_OF_TKNS_FIELD,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_2_NUM_OF_TKNS_FIELD,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_POOL_3_NUM_OF_TKNS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS *****/
const ru_reg_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_REG =
{
    "GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS",
#if RU_INCLUDE_DESC
    "FPM_MPM_ENHANCEMENT_POOL_SIZES_TOKENS Register",
    "Enhancement support for FPM and MPM\nConfigures the amount of Tokens per\npool\nFPM:\npool 0: 8\npool 1: 4\npool 2: 2\npool 3: 1\n\nMPM:\nValues can be: 1,2,3,4,5,8,10,20,40\n",
#endif
    32,
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2072,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_0_NUM_OF_BYTES *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_0_NUM_OF_BYTES_FIELD =
{
    "POOL_0_NUM_OF_BYTES",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP in 68660A0\nNumber of bytes used for each buffer in pool0 - Up to 16K\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_0_NUM_OF_BYTES_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_0_NUM_OF_BYTES_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_0_NUM_OF_BYTES_FIELD_SHIFT },
    2048,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_1_NUM_OF_BYTES *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_1_NUM_OF_BYTES_FIELD =
{
    "POOL_1_NUM_OF_BYTES",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP in 68660A0\nNumber of Bytes used for each buffer in pool1\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_1_NUM_OF_BYTES_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_1_NUM_OF_BYTES_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_1_NUM_OF_BYTES_FIELD_SHIFT },
    1024,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_FIELDS[] =
{
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_0_NUM_OF_BYTES_FIELD,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_POOL_1_NUM_OF_BYTES_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE *****/
const ru_reg_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_REG =
{
    "GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE",
#if RU_INCLUDE_DESC
    "FPM_MPM_ENHANCEMENT_POOL_0_1_SIZES_BYTES Register",
    "N/A for CRDP in 68660A0\nEnhancement support for FPM and MPM\nConfigures the amount of Bytes per pool\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2073,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_2_NUM_OF_BYTES *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_2_NUM_OF_BYTES_FIELD =
{
    "POOL_2_NUM_OF_BYTES",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP in 68660A0\nNumber of bytes used for each buffer in pool0 - Up to 16K\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_2_NUM_OF_BYTES_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_2_NUM_OF_BYTES_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_2_NUM_OF_BYTES_FIELD_SHIFT },
    512,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: POOL_3_NUM_OF_BYTES *****/
const ru_field_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_3_NUM_OF_BYTES_FIELD =
{
    "POOL_3_NUM_OF_BYTES",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP in 68660A0\nNumber of Bytes used for each buffer in pool1\n",
#endif
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_3_NUM_OF_BYTES_FIELD_MASK },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_3_NUM_OF_BYTES_FIELD_WIDTH },
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_3_NUM_OF_BYTES_FIELD_SHIFT },
    256,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_FIELDS[] =
{
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_2_NUM_OF_BYTES_FIELD,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_POOL_3_NUM_OF_BYTES_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE *****/
const ru_reg_rec QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_REG =
{
    "GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE",
#if RU_INCLUDE_DESC
    "FPM_MPM_ENHANCEMENT_POOL_2_3_SIZES_BYTES Register",
    "N/A for CRDP in 68660A0\nEnhancement support for FPM and MPM\nConfigures the amount of Bytes per pool\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2074,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_MC_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_MC_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MC_HEADERS_POOL_SEL *****/
const ru_field_rec QM_GLOBAL_CFG_MC_CTRL_MC_HEADERS_POOL_SEL_FIELD =
{
    "MC_HEADERS_POOL_SEL",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP in 68660A0\nThis register sets the size of the pool to use for MC headers.\nSince the 256K FPM PD Format does not have a field indicating the pool size, there should be an explicit configuration for which pool to use.\n\n-> POOL0 - Use 8 buffers\n-> POOL1 - Use 4 buffers\n-> POOL2 - Use 2 buffers\n-> POOL3 - Use 1 buffers\n\nThis configuration needs to take into account the min_buffer_size in order to make sure that the correct pool is chosen for multicast headers.\n",
#endif
    { QM_GLOBAL_CFG_MC_CTRL_MC_HEADERS_POOL_SEL_FIELD_MASK },
    { QM_GLOBAL_CFG_MC_CTRL_MC_HEADERS_POOL_SEL_FIELD_WIDTH },
    { QM_GLOBAL_CFG_MC_CTRL_MC_HEADERS_POOL_SEL_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_MC_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_MC_CTRL_MC_HEADERS_POOL_SEL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_MC_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_MC_CTRL_REG =
{
    "GLOBAL_CFG_MC_CTRL",
#if RU_INCLUDE_DESC
    "MC_CTRL Register",
    "Multicast Control register\n",
#endif
    32,
    { QM_GLOBAL_CFG_MC_CTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2075,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_MC_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    "Clock counter cycle 16bit value. default is 1000d for 1uSec @1GHz clk.\nSet 880d for 1usec @880MHz clk.\n*Note that 1d is illegal value.\n",
#endif
    { QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_VALUE_FIELD_SHIFT },
    1000,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_FIELDS[] =
{
    &QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE *****/
const ru_reg_rec QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_REG =
{
    "GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE",
#if RU_INCLUDE_DESC
    "AQM_CLK_COUNTER_CYCLE Register",
    "Clock counter cycle value. Default is 1000d for 1uSec @1Ghz clk. Sets the cycles for the timestamp counter.\nSet 880d for 1usec @880MHz clk.\n*Note that 1d is illegal value.\n",
#endif
    32,
    { QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2076,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of queue fill level (ingress occupancy in bytes) to mark the PD Push to Empty bit\n",
#endif
    { QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_VALUE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_REG =
{
    "GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR",
#if RU_INCLUDE_DESC
    "AQM_PUSH_TO_EMPTY_THR Register",
    "Global threshold value of queue fill level (ingress occupancy in bytes) to mark the PD Push to Empty bit\n",
#endif
    32,
    { QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2077,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_GENERAL_CTRL2, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_GENERAL_CTRL2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EGRESS_ACCUMULATED_CNT_PKTS_READ_CLEAR_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_PKTS_READ_CLEAR_ENABLE_FIELD =
{
    "EGRESS_ACCUMULATED_CNT_PKTS_READ_CLEAR_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "N/A - using CNPL for this counter\n\nIndicates whether the egress accumulated total packets counter is read clear.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_PKTS_READ_CLEAR_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_PKTS_READ_CLEAR_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_PKTS_READ_CLEAR_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGRESS_ACCUMULATED_CNT_BYTES_READ_CLEAR_ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_BYTES_READ_CLEAR_ENABLE_FIELD =
{
    "EGRESS_ACCUMULATED_CNT_BYTES_READ_CLEAR_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "N/A - using CNPL for this counter\n\nIndicates whether the egress accumulated total bytes counter is read clear.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_BYTES_READ_CLEAR_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_BYTES_READ_CLEAR_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_BYTES_READ_CLEAR_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AGG_CLOSURE_SUSPEND_ON_BP *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_BP_FIELD =
{
    "AGG_CLOSURE_SUSPEND_ON_BP",
#if RU_INCLUDE_DESC
    "",
    "When set, closure due to aggregation timers will be suspended when BP is applied from CM pipe.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_BP_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_BP_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_BP_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BUFMNG_EN_OR_UG_CNTR *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_BUFMNG_EN_OR_UG_CNTR_FIELD =
{
    "BUFMNG_EN_OR_UG_CNTR",
#if RU_INCLUDE_DESC
    "",
    "When set, QM use BUFMNG instead of user-group counters - direct interface (no BB).\nOld mechanism remain for backup.\n1= enable bufmng\n0= use ug counters\ndefault is 1=bufmng\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_BUFMNG_EN_OR_UG_CNTR_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_BUFMNG_EN_OR_UG_CNTR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_BUFMNG_EN_OR_UG_CNTR_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_TO_FPM_UBUS_OR_FPMINI *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_DQM_TO_FPM_UBUS_OR_FPMINI_FIELD =
{
    "DQM_TO_FPM_UBUS_OR_FPMINI",
#if RU_INCLUDE_DESC
    "",
    "1b configuration, selecting between access of dqm to fpm through ubus (old mode), and access to fpmini (new).\nDefault is 1 (fpmini new mode).\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_DQM_TO_FPM_UBUS_OR_FPMINI_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_DQM_TO_FPM_UBUS_OR_FPMINI_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_DQM_TO_FPM_UBUS_OR_FPMINI_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AGG_CLOSURE_SUSPEND_ON_FPM_CONGESTION_DISABLE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_FPM_CONGESTION_DISABLE_FIELD =
{
    "AGG_CLOSURE_SUSPEND_ON_FPM_CONGESTION_DISABLE",
#if RU_INCLUDE_DESC
    "",
    "Relevant when AGG_CLOSURE_SUSPEND_ON_BP is set.\nWhen 1, ingress_ddr_fpm_congestion_bp does not suspend aggregation timers closure.\nWhen 0, ingress_ddr_fpm_congestion_bp suspend aggregation timers closure.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_FPM_CONGESTION_DISABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_FPM_CONGESTION_DISABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_FPM_CONGESTION_DISABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EPSRAM_BUFFER_SIZE *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EPSRAM_BUFFER_SIZE_FIELD =
{
    "EPSRAM_BUFFER_SIZE",
#if RU_INCLUDE_DESC
    "",
    "config EPSRAM buffer size 512B or 256B\n0= 512B (default)\n1= 256B\n\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EPSRAM_BUFFER_SIZE_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EPSRAM_BUFFER_SIZE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EPSRAM_BUFFER_SIZE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: AGG_CLOSURE_SUSPEND_ON_STALL *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_STALL_FIELD =
{
    "AGG_CLOSURE_SUSPEND_ON_STALL",
#if RU_INCLUDE_DESC
    "",
    "When set, closure due to aggregation timers will be suspended when the ingress pipeline is stalled.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_STALL_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_STALL_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_STALL_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_PREFETCH_BP_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_EN_FIELD =
{
    "ESBPM_PREFETCH_BP_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, bp due to esbpm prefetch will be enable when the thr is crossed.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_EN_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_EMPTY_BP_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_EMPTY_BP_EN_FIELD =
{
    "ESBPM_EMPTY_BP_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, bp due to esbpm empty status will be enable.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_EMPTY_BP_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_EMPTY_BP_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_EMPTY_BP_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_PREFETCH_BP_THR *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_THR_FIELD =
{
    "ESBPM_PREFETCH_BP_THR",
#if RU_INCLUDE_DESC
    "",
    "threshold value for bp due to esbpm prefetch\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_THR_FIELD_SHIFT },
    10,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGRESS_DROP_PER_QUEUE_CNT_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_DROP_PER_QUEUE_CNT_EN_FIELD =
{
    "EGRESS_DROP_PER_QUEUE_CNT_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, the per queue drop counter counts also egress drops (per queue).\nWhen 0, dont count egress drop per queue, only global.\ndefault is 1.\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_DROP_PER_QUEUE_CNT_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_DROP_PER_QUEUE_CNT_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_DROP_PER_QUEUE_CNT_EN_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SEC_BN_FIFO_USEDW_BP_THR *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SEC_BN_FIFO_USEDW_BP_THR_FIELD =
{
    "SEC_BN_FIFO_USEDW_BP_THR",
#if RU_INCLUDE_DESC
    "",
    "threshold value for bp due to cm_sec_bn_fifo_used_words value\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SEC_BN_FIFO_USEDW_BP_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SEC_BN_FIFO_USEDW_BP_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SEC_BN_FIFO_USEDW_BP_THR_FIELD_SHIFT },
    152,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FORCE_EPSRAM_BUFMNG_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_FORCE_EPSRAM_BUFMNG_EN_FIELD =
{
    "FORCE_EPSRAM_BUFMNG_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, use the bufmng for force_epsram pkts\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_FORCE_EPSRAM_BUFMNG_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_FORCE_EPSRAM_BUFMNG_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_FORCE_EPSRAM_BUFMNG_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SPLIT_DDR_EPSRAM_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SPLIT_DDR_EPSRAM_EN_FIELD =
{
    "SPLIT_DDR_EPSRAM_EN",
#if RU_INCLUDE_DESC
    "",
    "When set, max_agg_bytes < 14k and cr_qm_top_qm_global_cfg_qm_general_ctrl2_copy_to_ddr_on_qtc_dis = 1\n\nWhen set, split the queues odd/even to ddr and epsram\n\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SPLIT_DDR_EPSRAM_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SPLIT_DDR_EPSRAM_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SPLIT_DDR_EPSRAM_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: COPY_TO_DDR_ON_QTC_DIS *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_COPY_TO_DDR_ON_QTC_DIS_FIELD =
{
    "COPY_TO_DDR_ON_QTC_DIS",
#if RU_INCLUDE_DESC
    "",
    "When set, copy to ddr doesnt consider the qtc counter = 0 condition (current_qtc_value!=19b0)\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_COPY_TO_DDR_ON_QTC_DIS_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_COPY_TO_DDR_ON_QTC_DIS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_COPY_TO_DDR_ON_QTC_DIS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MIXED_COPY_QUEUE_EN *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_MIXED_COPY_QUEUE_EN_FIELD =
{
    "MIXED_COPY_QUEUE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables single copy queue for DDR and EPSRAM. Allows a single queue to have a random mix of DDR and EPSRAM. When disabled queue is used for DDR only and once packets are pending in this queue next packets to the same queue will also be copied to DDR.\nShould not be 1 when transition fifos feature is enabled (qm_global_cfg_qm_enable_ctrl.TRF_ENABLE == 1)\nN/A for Lotus 68660B0 (Redwood only)\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_MIXED_COPY_QUEUE_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_MIXED_COPY_QUEUE_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_MIXED_COPY_QUEUE_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_IS_UPSTREAM *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_QM_IS_UPSTREAM_FIELD =
{
    "QM_IS_UPSTREAM",
#if RU_INCLUDE_DESC
    "",
    "Indicate if the QM instance is Upstream or Downstream.\n0=Downstream\n1=Upstream\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_QM_IS_UPSTREAM_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_QM_IS_UPSTREAM_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_QM_IS_UPSTREAM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_GENERAL_CTRL2_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_PKTS_READ_CLEAR_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_ACCUMULATED_CNT_BYTES_READ_CLEAR_ENABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_BP_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_BUFMNG_EN_OR_UG_CNTR_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_DQM_TO_FPM_UBUS_OR_FPMINI_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_FPM_CONGESTION_DISABLE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EPSRAM_BUFFER_SIZE_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_AGG_CLOSURE_SUSPEND_ON_STALL_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_EMPTY_BP_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_ESBPM_PREFETCH_BP_THR_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_EGRESS_DROP_PER_QUEUE_CNT_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SEC_BN_FIFO_USEDW_BP_THR_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_FORCE_EPSRAM_BUFMNG_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_SPLIT_DDR_EPSRAM_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_COPY_TO_DDR_ON_QTC_DIS_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_MIXED_COPY_QUEUE_EN_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_QM_IS_UPSTREAM_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_GENERAL_CTRL2 *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL2_REG =
{
    "GLOBAL_CFG_QM_GENERAL_CTRL2",
#if RU_INCLUDE_DESC
    "QM_GENERAL_CTRL2 Register",
    "QM General Control2 register\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2078,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    18,
    QM_GLOBAL_CFG_QM_GENERAL_CTRL2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_ESBPMCTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_ESBPMCTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MAXREQ *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPMCTRL_MAXREQ_FIELD =
{
    "MAXREQ",
#if RU_INCLUDE_DESC
    "",
    "max number of on the fly requests\n",
#endif
    { QM_GLOBAL_CFG_ESBPMCTRL_MAXREQ_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPMCTRL_MAXREQ_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPMCTRL_MAXREQ_FIELD_SHIFT },
    8,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPMCTRL_ENABLE_FIELD =
{
    "ENABLE",
#if RU_INCLUDE_DESC
    "",
    "enable the sm\n",
#endif
    { QM_GLOBAL_CFG_ESBPMCTRL_ENABLE_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPMCTRL_ENABLE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPMCTRL_ENABLE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RESET *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPMCTRL_RESET_FIELD =
{
    "RESET",
#if RU_INCLUDE_DESC
    "",
    "reset the fifo\n",
#endif
    { QM_GLOBAL_CFG_ESBPMCTRL_RESET_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPMCTRL_RESET_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPMCTRL_RESET_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BBID *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPMCTRL_BBID_FIELD =
{
    "BBID",
#if RU_INCLUDE_DESC
    "",
    "bb dest id of the sbpm interface\n",
#endif
    { QM_GLOBAL_CFG_ESBPMCTRL_BBID_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPMCTRL_BBID_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPMCTRL_BBID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DESTOVRD *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPMCTRL_DESTOVRD_FIELD =
{
    "DESTOVRD",
#if RU_INCLUDE_DESC
    "",
    "override the fixed dest id coded in the design with the configuration in this register\n",
#endif
    { QM_GLOBAL_CFG_ESBPMCTRL_DESTOVRD_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPMCTRL_DESTOVRD_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPMCTRL_DESTOVRD_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_ESBPMCTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_ESBPMCTRL_MAXREQ_FIELD,
    &QM_GLOBAL_CFG_ESBPMCTRL_ENABLE_FIELD,
    &QM_GLOBAL_CFG_ESBPMCTRL_RESET_FIELD,
    &QM_GLOBAL_CFG_ESBPMCTRL_BBID_FIELD,
    &QM_GLOBAL_CFG_ESBPMCTRL_DESTOVRD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_ESBPMCTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_ESBPMCTRL_REG =
{
    "GLOBAL_CFG_ESBPMCTRL",
#if RU_INCLUDE_DESC
    "ESBPM_CONTROL 0..2 Register",
    "configurations related to the esbpm alloc and connect SMs.\n\nThe first entry in this array is related to alloc 0 SM, the second to alloc 1 SM and the the third to connect SM\n",
#endif
    32,
    { QM_GLOBAL_CFG_ESBPMCTRL_REG_OFFSET },
    { QM_GLOBAL_CFG_ESBPMCTRL_REG_RAM_CNT, 4 },
    { 0, 0 },
    2079,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    QM_GLOBAL_CFG_ESBPMCTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BB_ID *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_FIELD =
{
    "BB_ID",
#if RU_INCLUDE_DESC
    "",
    "bb id of the sbpm interface\n",
#endif
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: BB_ID_OVR *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_OVR_FIELD =
{
    "BB_ID_OVR",
#if RU_INCLUDE_DESC
    "",
    "override the fixed dest id coded in the design with the configuration in this register\n",
#endif
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_OVR_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_OVR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_OVR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_FIELDS[] =
{
    &QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_FIELD,
    &QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_BB_ID_OVR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL *****/
const ru_reg_rec QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_REG =
{
    "GLOBAL_CFG_ESBPM_BB_ID_CTRL",
#if RU_INCLUDE_DESC
    "ESBPM_BB_ID_CTRL 0..2 Register",
    "configurations related to the esbpm bb id of status msg.\n\nOnly 0 and 2 are connected in CRDP, 1 is N/A.\n",
#endif
    32,
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_REG_OFFSET },
    { QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_REG_RAM_CNT, 4 },
    { 0, 0 },
    2080,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_ESBPM_EMPTY_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_ESBPM_EMPTY_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPM_EMPTY_THR_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of Empty\n",
#endif
    { QM_GLOBAL_CFG_ESBPM_EMPTY_THR_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPM_EMPTY_THR_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPM_EMPTY_THR_VALUE_FIELD_SHIFT },
    16256,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_ESBPM_EMPTY_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_ESBPM_EMPTY_THR_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_ESBPM_EMPTY_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_ESBPM_EMPTY_THR_REG =
{
    "GLOBAL_CFG_ESBPM_EMPTY_THR",
#if RU_INCLUDE_DESC
    "ESBPM_EMPTY_THR Register",
    "Global threshold value of ESBPM buffer counter reach empty.\nTo indicate that there are no more available buffers.\n",
#endif
    32,
    { QM_GLOBAL_CFG_ESBPM_EMPTY_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2081,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_ESBPM_EMPTY_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_ESBPM_HIGH_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_ESBPM_HIGH_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPM_HIGH_THR_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of High\n",
#endif
    { QM_GLOBAL_CFG_ESBPM_HIGH_THR_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPM_HIGH_THR_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPM_HIGH_THR_VALUE_FIELD_SHIFT },
    7000,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_ESBPM_HIGH_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_ESBPM_HIGH_THR_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_ESBPM_HIGH_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_ESBPM_HIGH_THR_REG =
{
    "GLOBAL_CFG_ESBPM_HIGH_THR",
#if RU_INCLUDE_DESC
    "ESBPM_HIGH_THR Register",
    "Global threshold value of ESBPM buffer counter reach high\n",
#endif
    32,
    { QM_GLOBAL_CFG_ESBPM_HIGH_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2082,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_ESBPM_HIGH_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_VALUE_FIELD =
{
    "VALUE",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of High\n",
#endif
    { QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_VALUE_FIELD_SHIFT },
    7000,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_REG =
{
    "GLOBAL_CFG_ESBPM_DROP_HIGH_THR",
#if RU_INCLUDE_DESC
    "ESBPM_DROP_HIGH_THR Register",
    "Global threshold value of ESBPM buffer counter reach high, only for Drop decision\n",
#endif
    32,
    { QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2083,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: LEVEL_0 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_0_FIELD =
{
    "LEVEL_0",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of copy decision queue fill smooth_level_0[2:0], default 3b000\n\n\n\n\n\n\n\n\n\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_0_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_0_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LEVEL_1 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_1_FIELD =
{
    "LEVEL_1",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of copy decision queue fill smooth_level_1[2:0], default 3b010 25%\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_1_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_1_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_1_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LEVEL_2 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_2_FIELD =
{
    "LEVEL_2",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of copy decision queue fill smooth_level_2[2:0], default 3b100 50%\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_2_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_2_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_2_FIELD_SHIFT },
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: GLBL_ESBPM_EN *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_GLBL_ESBPM_EN_FIELD =
{
    "GLBL_ESBPM_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable smooth decision by global level of ESBPM and not per queue\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_GLBL_ESBPM_EN_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_GLBL_ESBPM_EN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_GLBL_ESBPM_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_LVL_0 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_0_FIELD =
{
    "ESBPM_LVL_0",
#if RU_INCLUDE_DESC
    "",
    "ESBPM threshold value of copy decision, 4 Most Significant bits\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_0_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_0_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_0_FIELD_SHIFT },
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_LVL_1 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_1_FIELD =
{
    "ESBPM_LVL_1",
#if RU_INCLUDE_DESC
    "",
    "ESBPM threshold value of copy decision, 4 Most Significant bits\n\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_1_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_1_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_1_FIELD_SHIFT },
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_LVL_2 *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_2_FIELD =
{
    "ESBPM_LVL_2",
#if RU_INCLUDE_DESC
    "",
    "ESBPM threshold value of copy decision, 4 Most Significant bits\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_2_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_2_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_2_FIELD_SHIFT },
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_0_FIELD,
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_1_FIELD,
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_LEVEL_2_FIELD,
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_GLBL_ESBPM_EN_FIELD,
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_0_FIELD,
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_1_FIELD,
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_ESBPM_LVL_2_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_REG =
{
    "GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR",
#if RU_INCLUDE_DESC
    "DDR_COPY_DECISION_SMOOTH_THR Register",
    "Global threshold values of copy decision queue fill levels:\nsmooth_level_1[2:0], default 3b010 25%\nsmoorh_level_2[2:0], default 3b100 50%\n",
#endif
    32,
    { QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2084,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    7,
    QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_TRF_DECISION_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_TRF_DECISION_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: WPC_VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_TRF_DECISION_THR_WPC_VALUE_FIELD =
{
    "WPC_VALUE",
#if RU_INCLUDE_DESC
    "",
    "threshold value of WPC write pd counter\n",
#endif
    { QM_GLOBAL_CFG_TRF_DECISION_THR_WPC_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_TRF_DECISION_THR_WPC_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_TRF_DECISION_THR_WPC_VALUE_FIELD_SHIFT },
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_BURST_VALUE *****/
const ru_field_rec QM_GLOBAL_CFG_TRF_DECISION_THR_DDR_BURST_VALUE_FIELD =
{
    "DDR_BURST_VALUE",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of DDR Burst buffer used words.\n",
#endif
    { QM_GLOBAL_CFG_TRF_DECISION_THR_DDR_BURST_VALUE_FIELD_MASK },
    { QM_GLOBAL_CFG_TRF_DECISION_THR_DDR_BURST_VALUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_TRF_DECISION_THR_DDR_BURST_VALUE_FIELD_SHIFT },
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_TRF_DECISION_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_TRF_DECISION_THR_WPC_VALUE_FIELD,
    &QM_GLOBAL_CFG_TRF_DECISION_THR_DDR_BURST_VALUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_TRF_DECISION_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_TRF_DECISION_THR_REG =
{
    "GLOBAL_CFG_TRF_DECISION_THR",
#if RU_INCLUDE_DESC
    "TRF_DECISION_THR Register",
    "TRF transition fifo decision thresholds:\nWPC (write pd counter) threshold.\nDDR Burst buffer used words threshold.\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_TRF_DECISION_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2085,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_TRF_DECISION_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: LOW *****/
const ru_field_rec QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_LOW_FIELD =
{
    "LOW",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of Low.\nThreshold value is in units of 64B.\nConfigured value > 0\n(xoff_thr >= 64B)\nxon low configured value  < xoff high configured value\n(xon_thr <= xoff_thr - 64B)\n",
#endif
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_LOW_FIELD_MASK },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_LOW_FIELD_WIDTH },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_LOW_FIELD_SHIFT },
    93,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: HIGH *****/
const ru_field_rec QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_HIGH_FIELD =
{
    "HIGH",
#if RU_INCLUDE_DESC
    "",
    "Global threshold value of High.\nThreshold value is in units of 64B.\nConfigured value > 0\n(xoff_thr >= 64B)\nxon low configured value  < xoff high configured value\n(xon_thr <= xoff_thr - 64B)\n",
#endif
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_HIGH_FIELD_MASK },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_HIGH_FIELD_WIDTH },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_HIGH_FIELD_SHIFT },
    109,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_LOW_FIELD,
    &QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_HIGH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_REG =
{
    "GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR",
#if RU_INCLUDE_DESC
    "CHANNEL_CONGESTION_COUNTER_THR Register",
    "CCT (Channel Congested Threshold) value of CCC counter.\nFlow control vector bit per channel is set when: CCC > CCT\nThreshold value is in units of 64B\n",
#endif
    32,
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2086,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MIN *****/
const ru_field_rec QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MIN_FIELD =
{
    "MIN",
#if RU_INCLUDE_DESC
    "",
    "Min number of pkt for CCC pkt counter.\nTo handle performance issues in case of jumbo pkts. default 2.\n",
#endif
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MIN_FIELD_MASK },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MIN_FIELD_WIDTH },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MIN_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MAX *****/
const ru_field_rec QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MAX_FIELD =
{
    "MAX",
#if RU_INCLUDE_DESC
    "",
    "Threshold for Max number of pkts per channel\n",
#endif
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MAX_FIELD_MASK },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MAX_FIELD_WIDTH },
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MAX_FIELD_SHIFT },
    1023,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MIN_FIELD,
    &QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_MAX_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_REG =
{
    "GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR",
#if RU_INCLUDE_DESC
    "CHANNEL_CONGESTION_PKT_COUNTER_THR Register",
    "Channel Congestion pkt counter min/max packet Threshold.\nMin number of pkts for CCC\nMax number of pkts per channel\n",
#endif
    32,
    { QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2087,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DROP *****/
const ru_field_rec QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_DROP_FIELD =
{
    "DROP",
#if RU_INCLUDE_DESC
    "",
    "used words threshold value of Drop / WRED / Max Occupancy Counter CNPL\n",
#endif
    { QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_DROP_FIELD_MASK },
    { QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_DROP_FIELD_WIDTH },
    { QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_DROP_FIELD_SHIFT },
    13,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ACCUM *****/
const ru_field_rec QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_ACCUM_FIELD =
{
    "ACCUM",
#if RU_INCLUDE_DESC
    "",
    "used words threshold value of egress accumulated Counter CNPL\n",
#endif
    { QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_ACCUM_FIELD_MASK },
    { QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_ACCUM_FIELD_WIDTH },
    { QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_ACCUM_FIELD_SHIFT },
    13,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_FIELDS[] =
{
    &QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_DROP_FIELD,
    &QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_ACCUM_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR *****/
const ru_reg_rec QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_REG =
{
    "GLOBAL_CFG_CNPL_INGRS_FIFO_THR",
#if RU_INCLUDE_DESC
    "CNPL_INGRS_FIFO_THR Register",
    "Threshold to raise QM BP before CNPL ingress fifo is full and bb_ack is deasserted\n",
#endif
    32,
    { QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2088,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_QM_GENERAL_CTRL3, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_QM_GENERAL_CTRL3
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ING_FREE_MSG_FIFO_USEDW_BP_THR *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ING_FREE_MSG_FIFO_USEDW_BP_THR_FIELD =
{
    "ING_FREE_MSG_FIFO_USEDW_BP_THR",
#if RU_INCLUDE_DESC
    "",
    "threshold value for bp due to bb_0_ing_free_msg_fifo_used_words above value\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ING_FREE_MSG_FIFO_USEDW_BP_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ING_FREE_MSG_FIFO_USEDW_BP_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ING_FREE_MSG_FIFO_USEDW_BP_THR_FIELD_SHIFT },
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ESBPM_CONNECT_FIFO_FREE_SPACE_BP_THR *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ESBPM_CONNECT_FIFO_FREE_SPACE_BP_THR_FIELD =
{
    "ESBPM_CONNECT_FIFO_FREE_SPACE_BP_THR",
#if RU_INCLUDE_DESC
    "",
    "threshold value for bp due to\nESBPM_if connect FIFO available space (max - used words) qm_sbpm_if_cmd_sm_fifo_free_space below value\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ESBPM_CONNECT_FIFO_FREE_SPACE_BP_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ESBPM_CONNECT_FIFO_FREE_SPACE_BP_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ESBPM_CONNECT_FIFO_FREE_SPACE_BP_THR_FIELD_SHIFT },
    3,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: EGR_FREE_OFIFO_USEDW_BP_THR *****/
const ru_field_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL3_EGR_FREE_OFIFO_USEDW_BP_THR_FIELD =
{
    "EGR_FREE_OFIFO_USEDW_BP_THR",
#if RU_INCLUDE_DESC
    "",
    "threshold value for bp due to bb_0_egr_free_ofifo_used_words above value\n",
#endif
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_EGR_FREE_OFIFO_USEDW_BP_THR_FIELD_MASK },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_EGR_FREE_OFIFO_USEDW_BP_THR_FIELD_WIDTH },
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_EGR_FREE_OFIFO_USEDW_BP_THR_FIELD_SHIFT },
    4,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_QM_GENERAL_CTRL3_FIELDS[] =
{
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ING_FREE_MSG_FIFO_USEDW_BP_THR_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL3_ESBPM_CONNECT_FIFO_FREE_SPACE_BP_THR_FIELD,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL3_EGR_FREE_OFIFO_USEDW_BP_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_QM_GENERAL_CTRL3 *****/
const ru_reg_rec QM_GLOBAL_CFG_QM_GENERAL_CTRL3_REG =
{
    "GLOBAL_CFG_QM_GENERAL_CTRL3",
#if RU_INCLUDE_DESC
    "QM_GENERAL_CTRL3 Register",
    "QM General Control3 register\n",
#endif
    32,
    { QM_GLOBAL_CFG_QM_GENERAL_CTRL3_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2089,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_GLOBAL_CFG_QM_GENERAL_CTRL3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EPON_CNT_START_QUEUE *****/
const ru_field_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_EPON_CNT_START_QUEUE_FIELD =
{
    "EPON_CNT_START_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "EPON counter start queue value.\n1st queue of 128 queues block\nSet in resolution of 128 queues.\ni.e. the valid values for this register should be: 0, 128, 256, 384 etc.\nUp to: max_number_of_queues-128\n",
#endif
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_EPON_CNT_START_QUEUE_FIELD_MASK },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_EPON_CNT_START_QUEUE_FIELD_WIDTH },
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_EPON_CNT_START_QUEUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_FIELDS[] =
{
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_EPON_CNT_START_QUEUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2 *****/
const ru_reg_rec QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_REG =
{
    "GLOBAL_CFG_EPON_OVERHEAD_CTRL2",
#if RU_INCLUDE_DESC
    "EPON_OVERHEAD_CTRL2 Register",
    "EPON Ghost reporting configuration no.2\n",
#endif
    32,
    { QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2090,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_DDR_SPARE_ROOM, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_DDR_SPARE_ROOM
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_HEADROOM *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_HEADROOM_FIELD =
{
    "DDR_HEADROOM",
#if RU_INCLUDE_DESC
    "",
    "DDR headroom space\n",
#endif
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_HEADROOM_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_HEADROOM_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_HEADROOM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PEHS *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_SPARE_ROOM_PEHS_FIELD =
{
    "PEHS",
#if RU_INCLUDE_DESC
    "",
    "PEHS (Proprietary Embedded Header Size) : size of proprietary tag, includes EH.\nA range 8B-64B and w/ quanta of 8B (3 bits)\n0=8B default\n1=16B\n2=24B\n..\n7=64B\n",
#endif
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_PEHS_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_PEHS_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_PEHS_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_TAILROOM *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_TAILROOM_FIELD =
{
    "DDR_TAILROOM",
#if RU_INCLUDE_DESC
    "",
    "DDR tailroom in bytes\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_TAILROOM_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_TAILROOM_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_TAILROOM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DDR_NON_AGG *****/
const ru_field_rec QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_NON_AGG_FIELD =
{
    "DDR_NON_AGG",
#if RU_INCLUDE_DESC
    "",
    "DDR non AGG:\nForce copy to DDR\nForce do not aggregate\nForce DDR non AGG egress PD\n\n\n",
#endif
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_NON_AGG_FIELD_MASK },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_NON_AGG_FIELD_WIDTH },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_NON_AGG_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_DDR_SPARE_ROOM_FIELDS[] =
{
    &QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_HEADROOM_FIELD,
    &QM_GLOBAL_CFG_DDR_SPARE_ROOM_PEHS_FIELD,
    &QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_TAILROOM_FIELD,
    &QM_GLOBAL_CFG_DDR_SPARE_ROOM_DDR_NON_AGG_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_DDR_SPARE_ROOM *****/
const ru_reg_rec QM_GLOBAL_CFG_DDR_SPARE_ROOM_REG =
{
    "GLOBAL_CFG_DDR_SPARE_ROOM",
#if RU_INCLUDE_DESC
    "DDR_SPARE_ROOM 0..7 Register",
    "DDR_SPARE_ROOM\nFor Lotus BCM68660 B0 only profiles 0 and 1 are valid, 2-7 are N/A.\nN/A for Lotus BCM68660 A0.\n\n",
#endif
    32,
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_REG_OFFSET },
    { QM_GLOBAL_CFG_DDR_SPARE_ROOM_REG_RAM_CNT, 4 },
    { 0, 0 },
    2091,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_GLOBAL_CFG_DDR_SPARE_ROOM_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID, TYPE: Type_QM_TOP_QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CONTEXT_VALID *****/
const ru_field_rec QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_CONTEXT_VALID_FIELD =
{
    "CONTEXT_VALID",
#if RU_INCLUDE_DESC
    "",
    "QM ingress aggregation context valid indication.\nThis is a 1-bit indication per queue.\nThis register consists of a batch of 32 queues.\n",
#endif
    { QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_CONTEXT_VALID_FIELD_MASK },
    { QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_CONTEXT_VALID_FIELD_WIDTH },
    { QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_CONTEXT_VALID_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_FIELDS[] =
{
    &QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_CONTEXT_VALID_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID *****/
const ru_reg_rec QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_REG =
{
    "GLOBAL_CFG_AGGREGATION_CONTEXT_VALID",
#if RU_INCLUDE_DESC
    "AGGREGATION_CONTEXT_VALID 0..1023 Register",
    "Aggregation context valid.\nThis indicates that the queue is in the process of packet aggregation.\nEach register includes a batch of 32 queues aggregation valid indication.\n14 Batches are need for 448 queues.\nFirst Batch is for queues 31-0 and so on until the last batch representing queues 447-416.\n",
#endif
    32,
    { QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_REG_OFFSET },
    { QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_REG_RAM_CNT, 4 },
    { 0, 0 },
    2092,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_COPY_DECISION_PROFILE_THR, TYPE: Type_QM_TOP_QM_COPY_DECISION_PROFILE_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: QUEUE_OCCUPANCY_THR *****/
const ru_field_rec QM_COPY_DECISION_PROFILE_THR_QUEUE_OCCUPANCY_THR_FIELD =
{
    "QUEUE_OCCUPANCY_THR",
#if RU_INCLUDE_DESC
    "",
    "Queue Occupancy Threshold.\nWhen passing this threhold, packets will be copied to the DDR\n",
#endif
    { QM_COPY_DECISION_PROFILE_THR_QUEUE_OCCUPANCY_THR_FIELD_MASK },
    { QM_COPY_DECISION_PROFILE_THR_QUEUE_OCCUPANCY_THR_FIELD_WIDTH },
    { QM_COPY_DECISION_PROFILE_THR_QUEUE_OCCUPANCY_THR_FIELD_SHIFT },
    10240,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FADT_EN *****/
const ru_field_rec QM_COPY_DECISION_PROFILE_THR_FADT_EN_FIELD =
{
    "FADT_EN",
#if RU_INCLUDE_DESC
    "",
    "FADT Enable. When FADT is enable, the queue threshold for copying is calculated as below\nqueue_occupancy_thr = MAX(min_queue_thr , MIN(max_queue_thr ,dynamic_threshold)\n\n",
#endif
    { QM_COPY_DECISION_PROFILE_THR_FADT_EN_FIELD_MASK },
    { QM_COPY_DECISION_PROFILE_THR_FADT_EN_FIELD_WIDTH },
    { QM_COPY_DECISION_PROFILE_THR_FADT_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SMOOTH *****/
const ru_field_rec QM_COPY_DECISION_PROFILE_THR_SMOOTH_FIELD =
{
    "SMOOTH",
#if RU_INCLUDE_DESC
    "",
    "Enable smooth ddr copy decision according to queue_fill_level\nShould not be 1 when transition fifos feature is enabled (qm_global_cfg_qm_enable_ctrl.TRF_ENABLE == 1)\nN/A for Lotus 68660B0 (Redwood only)\n",
#endif
    { QM_COPY_DECISION_PROFILE_THR_SMOOTH_FIELD_MASK },
    { QM_COPY_DECISION_PROFILE_THR_SMOOTH_FIELD_WIDTH },
    { QM_COPY_DECISION_PROFILE_THR_SMOOTH_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_COPY_DECISION_PROFILE_THR_FIELDS[] =
{
    &QM_COPY_DECISION_PROFILE_THR_QUEUE_OCCUPANCY_THR_FIELD,
    &QM_COPY_DECISION_PROFILE_THR_FADT_EN_FIELD,
    &QM_COPY_DECISION_PROFILE_THR_SMOOTH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_COPY_DECISION_PROFILE_THR *****/
const ru_reg_rec QM_COPY_DECISION_PROFILE_THR_REG =
{
    "COPY_DECISION_PROFILE_THR",
#if RU_INCLUDE_DESC
    "THR Register",
    "DDR Pipe and PSRAM threshold configurations for DDR copy decision logic\n",
#endif
    32,
    { QM_COPY_DECISION_PROFILE_THR_REG_OFFSET },
    { QM_COPY_DECISION_PROFILE_THR_REG_RAM_CNT, 32 },
    { 0, 0 },
    2093,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    3,
    QM_COPY_DECISION_PROFILE_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_INTR_CTRL_ISR, TYPE: Type_QM_TOP_QM_INTR_CTRL_ISR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_TIMER_WRAPAROUND0 *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND0_FIELD =
{
    "QM_TIMER_WRAPAROUND0",
#if RU_INCLUDE_DESC
    "",
    "QM aggregation timer 0 wraps around. In this case it isnt guaranteed that the aggregation will be closed on pre-defined timeout expiration. However the aggregation should be closed eventually.\n\n",
#endif
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND0_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND0_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND0_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_TIMER_WRAPAROUND1 *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND1_FIELD =
{
    "QM_TIMER_WRAPAROUND1",
#if RU_INCLUDE_DESC
    "",
    "QM aggregation timer 1 wraps around. In this case it isnt guaranteed that the aggregation will be closed on pre-defined timeout expiration. However the aggregation should be closed eventually.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND1_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND1_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND1_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_TIMER_WRAPAROUND2 *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND2_FIELD =
{
    "QM_TIMER_WRAPAROUND2",
#if RU_INCLUDE_DESC
    "",
    "QM aggregation timer 2 wraps around. In this case it isnt guaranteed that the aggregation will be closed on pre-defined timeout expiration. However the aggregation should be closed eventually.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND2_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND2_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND2_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_TIMER_WRAPAROUND3 *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND3_FIELD =
{
    "QM_TIMER_WRAPAROUND3",
#if RU_INCLUDE_DESC
    "",
    "QM aggregation timer 3 wraps around. In this case it isnt guaranteed that the aggregation will be closed on pre-defined timeout expiration. However the aggregation should be closed eventually.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND3_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND3_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND3_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_NORMAL_QUEUE_PD_NO_CREDIT *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_NORMAL_QUEUE_PD_NO_CREDIT_FIELD =
{
    "QM_NORMAL_QUEUE_PD_NO_CREDIT",
#if RU_INCLUDE_DESC
    "",
    "A PD arrived to the Normal queue without having any credits\n",
#endif
    { QM_INTR_CTRL_ISR_QM_NORMAL_QUEUE_PD_NO_CREDIT_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_NORMAL_QUEUE_PD_NO_CREDIT_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_NORMAL_QUEUE_PD_NO_CREDIT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: DQM_SEC_FLAG_HMB_ECC *****/
const ru_field_rec QM_INTR_CTRL_ISR_DQM_SEC_FLAG_HMB_ECC_FIELD =
{
    "DQM_SEC_FLAG_HMB_ECC",
#if RU_INCLUDE_DESC
    "",
    "DQM HMB memory ECC sec flag interrupt\n",
#endif
    { QM_INTR_CTRL_ISR_DQM_SEC_FLAG_HMB_ECC_FIELD_MASK },
    { QM_INTR_CTRL_ISR_DQM_SEC_FLAG_HMB_ECC_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_DQM_SEC_FLAG_HMB_ECC_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_NON_VALID_QUEUE *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_NON_VALID_QUEUE_FIELD =
{
    "QM_NON_VALID_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "N/A for CRDP Lotus 68660A0\nset as constant 0\n\nFor Redwood 68850:\nA PD arrived with a non valid queue number (>447)\n",
#endif
    { QM_INTR_CTRL_ISR_QM_NON_VALID_QUEUE_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_NON_VALID_QUEUE_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_NON_VALID_QUEUE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_PD_CONGESTION_DROP *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_PD_CONGESTION_DROP_FIELD =
{
    "QM_PD_CONGESTION_DROP",
#if RU_INCLUDE_DESC
    "",
    "QM drop on PD congestion:\nWhen drop on total_pd_thr, dqm pd congestion above thr (128K default)\n",
#endif
    { QM_INTR_CTRL_ISR_QM_PD_CONGESTION_DROP_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_PD_CONGESTION_DROP_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_PD_CONGESTION_DROP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_ESBPM_BUF_CNT_NEGATIVE *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_ESBPM_BUF_CNT_NEGATIVE_FIELD =
{
    "QM_ESBPM_BUF_CNT_NEGATIVE",
#if RU_INCLUDE_DESC
    "",
    "Negative esbpm_buf_cnt, counter going below zero (dec)\n",
#endif
    { QM_INTR_CTRL_ISR_QM_ESBPM_BUF_CNT_NEGATIVE_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_ESBPM_BUF_CNT_NEGATIVE_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_ESBPM_BUF_CNT_NEGATIVE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_FPM_POOL_SIZE_NONEXISTENT *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_FPM_POOL_SIZE_NONEXISTENT_FIELD =
{
    "QM_FPM_POOL_SIZE_NONEXISTENT",
#if RU_INCLUDE_DESC
    "",
    "A PD was marked to be copied, but there does not exist an FPM pool buffer large enough to hold it.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_FPM_POOL_SIZE_NONEXISTENT_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_FPM_POOL_SIZE_NONEXISTENT_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_FPM_POOL_SIZE_NONEXISTENT_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_EXCLUSIVE_DROP *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_EXCLUSIVE_DROP_FIELD =
{
    "QM_EXCLUSIVE_DROP",
#if RU_INCLUDE_DESC
    "",
    "From 68660A0 CRDP used as:\nExclusive PD is dropped\nqm_exclusive_drop\n",
#endif
    { QM_INTR_CTRL_ISR_QM_EXCLUSIVE_DROP_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_EXCLUSIVE_DROP_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_EXCLUSIVE_DROP_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_FORCE_EPSRAM_MULTICAST_CONTRADICTION *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_FORCE_EPSRAM_MULTICAST_CONTRADICTION_FIELD =
{
    "QM_FORCE_EPSRAM_MULTICAST_CONTRADICTION",
#if RU_INCLUDE_DESC
    "",
    "From 68660A0 CRDP used as:\nA PD was marked as force to EPSRAM and multicast together.\nmulticast_forced_to_epsram_err\n",
#endif
    { QM_INTR_CTRL_ISR_QM_FORCE_EPSRAM_MULTICAST_CONTRADICTION_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_FORCE_EPSRAM_MULTICAST_CONTRADICTION_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_FORCE_EPSRAM_MULTICAST_CONTRADICTION_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_TOTAL_BYTE_CNT_UNDERRUN *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_TOTAL_BYTE_CNT_UNDERRUN_FIELD =
{
    "QM_TOTAL_BYTE_CNT_UNDERRUN",
#if RU_INCLUDE_DESC
    "",
    "The Total byte counter was decremented to a negative value.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_TOTAL_BYTE_CNT_UNDERRUN_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_TOTAL_BYTE_CNT_UNDERRUN_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_TOTAL_BYTE_CNT_UNDERRUN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_TOTAL_PKT_CNT_UNDERRUN *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_TOTAL_PKT_CNT_UNDERRUN_FIELD =
{
    "QM_TOTAL_PKT_CNT_UNDERRUN",
#if RU_INCLUDE_DESC
    "",
    "The Total PD counter was decremented to a negative value.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_TOTAL_PKT_CNT_UNDERRUN_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_TOTAL_PKT_CNT_UNDERRUN_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_TOTAL_PKT_CNT_UNDERRUN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_FPM_UG0_UNDERRUN *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_FPM_UG0_UNDERRUN_FIELD =
{
    "QM_FPM_UG0_UNDERRUN",
#if RU_INCLUDE_DESC
    "",
    "The UG0 counter was decremented to a negative value.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_FPM_UG0_UNDERRUN_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_FPM_UG0_UNDERRUN_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_FPM_UG0_UNDERRUN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_FPM_UG1_UNDERRUN *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_FPM_UG1_UNDERRUN_FIELD =
{
    "QM_FPM_UG1_UNDERRUN",
#if RU_INCLUDE_DESC
    "",
    "The UG1 counter was decremented to a negative value.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_FPM_UG1_UNDERRUN_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_FPM_UG1_UNDERRUN_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_FPM_UG1_UNDERRUN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_FPM_UG2_UNDERRUN *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_FPM_UG2_UNDERRUN_FIELD =
{
    "QM_FPM_UG2_UNDERRUN",
#if RU_INCLUDE_DESC
    "",
    "The UG2 counter was decremented to a negative value.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_FPM_UG2_UNDERRUN_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_FPM_UG2_UNDERRUN_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_FPM_UG2_UNDERRUN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_FPM_UG3_UNDERRUN *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_FPM_UG3_UNDERRUN_FIELD =
{
    "QM_FPM_UG3_UNDERRUN",
#if RU_INCLUDE_DESC
    "",
    "The UG3 counter was decremented to a negative value.\n",
#endif
    { QM_INTR_CTRL_ISR_QM_FPM_UG3_UNDERRUN_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_FPM_UG3_UNDERRUN_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_FPM_UG3_UNDERRUN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_CNPL_DROP_COUNTER_INTR *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_CNPL_DROP_COUNTER_INTR_FIELD =
{
    "QM_CNPL_DROP_COUNTER_INTR",
#if RU_INCLUDE_DESC
    "",
    "QM CNPL drop/WRED/max occupancy (watermark) counter interrupt qm_accum_cnpl_int\n",
#endif
    { QM_INTR_CTRL_ISR_QM_CNPL_DROP_COUNTER_INTR_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_CNPL_DROP_COUNTER_INTR_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_CNPL_DROP_COUNTER_INTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_COPY_PLEN_ZERO *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_COPY_PLEN_ZERO_FIELD =
{
    "QM_COPY_PLEN_ZERO",
#if RU_INCLUDE_DESC
    "",
    "Packet with length = 0 is copied to DDR. FW/SW should take care that zero length packets arent copied to DDR.\n\n",
#endif
    { QM_INTR_CTRL_ISR_QM_COPY_PLEN_ZERO_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_COPY_PLEN_ZERO_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_COPY_PLEN_ZERO_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_INGRESS_BB_UNEXPECTED_MSG *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_INGRESS_BB_UNEXPECTED_MSG_FIELD =
{
    "QM_INGRESS_BB_UNEXPECTED_MSG",
#if RU_INCLUDE_DESC
    "",
    "Unexpected Message arrived at QM ingress BB.\n\n",
#endif
    { QM_INTR_CTRL_ISR_QM_INGRESS_BB_UNEXPECTED_MSG_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_INGRESS_BB_UNEXPECTED_MSG_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_INGRESS_BB_UNEXPECTED_MSG_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_EGRESS_BB_UNEXPECTED_MSG *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_EGRESS_BB_UNEXPECTED_MSG_FIELD =
{
    "QM_EGRESS_BB_UNEXPECTED_MSG",
#if RU_INCLUDE_DESC
    "",
    "Unexpected Message arrived at QM egress BB.\n\n",
#endif
    { QM_INTR_CTRL_ISR_QM_EGRESS_BB_UNEXPECTED_MSG_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_EGRESS_BB_UNEXPECTED_MSG_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_EGRESS_BB_UNEXPECTED_MSG_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: QM_CNPL_ACCUMULATED_COUNTER_INTR *****/
const ru_field_rec QM_INTR_CTRL_ISR_QM_CNPL_ACCUMULATED_COUNTER_INTR_FIELD =
{
    "QM_CNPL_ACCUMULATED_COUNTER_INTR",
#if RU_INCLUDE_DESC
    "",
    "QM CNPL egress accumulated counter interrupt qm_accum_cnpl_int\n",
#endif
    { QM_INTR_CTRL_ISR_QM_CNPL_ACCUMULATED_COUNTER_INTR_FIELD_MASK },
    { QM_INTR_CTRL_ISR_QM_CNPL_ACCUMULATED_COUNTER_INTR_FIELD_WIDTH },
    { QM_INTR_CTRL_ISR_QM_CNPL_ACCUMULATED_COUNTER_INTR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_INTR_CTRL_ISR_FIELDS[] =
{
    &QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND0_FIELD,
    &QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND1_FIELD,
    &QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND2_FIELD,
    &QM_INTR_CTRL_ISR_QM_TIMER_WRAPAROUND3_FIELD,
    &QM_INTR_CTRL_ISR_QM_NORMAL_QUEUE_PD_NO_CREDIT_FIELD,
    &QM_INTR_CTRL_ISR_DQM_SEC_FLAG_HMB_ECC_FIELD,
    &QM_INTR_CTRL_ISR_QM_NON_VALID_QUEUE_FIELD,
    &QM_INTR_CTRL_ISR_QM_PD_CONGESTION_DROP_FIELD,
    &QM_INTR_CTRL_ISR_QM_ESBPM_BUF_CNT_NEGATIVE_FIELD,
    &QM_INTR_CTRL_ISR_QM_FPM_POOL_SIZE_NONEXISTENT_FIELD,
    &QM_INTR_CTRL_ISR_QM_EXCLUSIVE_DROP_FIELD,
    &QM_INTR_CTRL_ISR_QM_FORCE_EPSRAM_MULTICAST_CONTRADICTION_FIELD,
    &QM_INTR_CTRL_ISR_QM_TOTAL_BYTE_CNT_UNDERRUN_FIELD,
    &QM_INTR_CTRL_ISR_QM_TOTAL_PKT_CNT_UNDERRUN_FIELD,
    &QM_INTR_CTRL_ISR_QM_FPM_UG0_UNDERRUN_FIELD,
    &QM_INTR_CTRL_ISR_QM_FPM_UG1_UNDERRUN_FIELD,
    &QM_INTR_CTRL_ISR_QM_FPM_UG2_UNDERRUN_FIELD,
    &QM_INTR_CTRL_ISR_QM_FPM_UG3_UNDERRUN_FIELD,
    &QM_INTR_CTRL_ISR_QM_CNPL_DROP_COUNTER_INTR_FIELD,
    &QM_INTR_CTRL_ISR_QM_COPY_PLEN_ZERO_FIELD,
    &QM_INTR_CTRL_ISR_QM_INGRESS_BB_UNEXPECTED_MSG_FIELD,
    &QM_INTR_CTRL_ISR_QM_EGRESS_BB_UNEXPECTED_MSG_FIELD,
    &QM_INTR_CTRL_ISR_QM_CNPL_ACCUMULATED_COUNTER_INTR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_INTR_CTRL_ISR *****/
const ru_reg_rec QM_INTR_CTRL_ISR_REG =
{
    "INTR_CTRL_ISR",
#if RU_INCLUDE_DESC
    "INTERRUPT_STATUS_REGISTER Register",
    "This register contains the current active QM interrupts. Each asserted bit represents an active interrupt source. The interrupt remains active until the software clears it by writing 1 to the corresponding bit.\n",
#endif
    32,
    { QM_INTR_CTRL_ISR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2094,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    23,
    QM_INTR_CTRL_ISR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_INTR_CTRL_ISM, TYPE: Type_QM_TOP_QM_INTR_CTRL_ISM
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ISM *****/
const ru_field_rec QM_INTR_CTRL_ISM_ISM_FIELD =
{
    "ISM",
#if RU_INCLUDE_DESC
    "",
    "Status Masked of corresponding interrupt source in the ISR\n",
#endif
    { QM_INTR_CTRL_ISM_ISM_FIELD_MASK },
    { QM_INTR_CTRL_ISM_ISM_FIELD_WIDTH },
    { QM_INTR_CTRL_ISM_ISM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_INTR_CTRL_ISM_FIELDS[] =
{
    &QM_INTR_CTRL_ISM_ISM_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_INTR_CTRL_ISM *****/
const ru_reg_rec QM_INTR_CTRL_ISM_REG =
{
    "INTR_CTRL_ISM",
#if RU_INCLUDE_DESC
    "INTERRUPT_STATUS_MASKED_REGISTER Register",
    "This register provides only the  enabled interrupts for each of the interrupt sources depicted in the ISR register.\n",
#endif
    32,
    { QM_INTR_CTRL_ISM_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2095,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_INTR_CTRL_ISM_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_INTR_CTRL_IER, TYPE: Type_QM_TOP_QM_INTR_CTRL_IER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: IEM *****/
const ru_field_rec QM_INTR_CTRL_IER_IEM_FIELD =
{
    "IEM",
#if RU_INCLUDE_DESC
    "",
    "Each bit in the mask controls the corresponding interrupt source in the IER\n",
#endif
    { QM_INTR_CTRL_IER_IEM_FIELD_MASK },
    { QM_INTR_CTRL_IER_IEM_FIELD_WIDTH },
    { QM_INTR_CTRL_IER_IEM_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_INTR_CTRL_IER_FIELDS[] =
{
    &QM_INTR_CTRL_IER_IEM_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_INTR_CTRL_IER *****/
const ru_reg_rec QM_INTR_CTRL_IER_REG =
{
    "INTR_CTRL_IER",
#if RU_INCLUDE_DESC
    "INTERRUPT_ENABLE_REGISTER Register",
    "This register provides an enable mask for each of the interrupt sources depicted in the ISR register.\n",
#endif
    32,
    { QM_INTR_CTRL_IER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2096,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_INTR_CTRL_IER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_INTR_CTRL_ITR, TYPE: Type_QM_TOP_QM_INTR_CTRL_ITR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: IST *****/
const ru_field_rec QM_INTR_CTRL_ITR_IST_FIELD =
{
    "IST",
#if RU_INCLUDE_DESC
    "",
    "Each bit in the mask tests the corresponding interrupt source in the ISR\nTRIGGERS_HW\n\n",
#endif
    { QM_INTR_CTRL_ITR_IST_FIELD_MASK },
    { QM_INTR_CTRL_ITR_IST_FIELD_WIDTH },
    { QM_INTR_CTRL_ITR_IST_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_INTR_CTRL_ITR_FIELDS[] =
{
    &QM_INTR_CTRL_ITR_IST_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_INTR_CTRL_ITR *****/
const ru_reg_rec QM_INTR_CTRL_ITR_REG =
{
    "INTR_CTRL_ITR",
#if RU_INCLUDE_DESC
    "INTERRUPT_TEST_REGISTER Register",
    "This register enables testing by simulating interrupt sources. When the software sets a bit in the ITR, the corresponding bit in the ISR shows an active interrupt. The interrupt remains active until software clears the bit in the ITR\n",
#endif
    32,
    { QM_INTR_CTRL_ITR_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2097,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_INTR_CTRL_ITR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_TIMESTAMP_RES_PROFILE_VALUE, TYPE: Type_QM_TOP_QM_TIMESTAMP_RES_PROFILE_VALUE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: START *****/
const ru_field_rec QM_TIMESTAMP_RES_PROFILE_VALUE_START_FIELD =
{
    "START",
#if RU_INCLUDE_DESC
    "",
    "AQM Timestamp resolution Profile, 4 profiles to select which 10bits of the timestamp counter 32bit will be written to the PD.\nValue represents the start of the 10bit offset in the 32bit:\n0d = [9:0], 1d = [10:1], 2d = [11:2] , 22d = [31:22]\ntotal 23 values (0d-22d).\n",
#endif
    { QM_TIMESTAMP_RES_PROFILE_VALUE_START_FIELD_MASK },
    { QM_TIMESTAMP_RES_PROFILE_VALUE_START_FIELD_WIDTH },
    { QM_TIMESTAMP_RES_PROFILE_VALUE_START_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_TIMESTAMP_RES_PROFILE_VALUE_FIELDS[] =
{
    &QM_TIMESTAMP_RES_PROFILE_VALUE_START_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_TIMESTAMP_RES_PROFILE_VALUE *****/
const ru_reg_rec QM_TIMESTAMP_RES_PROFILE_VALUE_REG =
{
    "TIMESTAMP_RES_PROFILE_VALUE",
#if RU_INCLUDE_DESC
    "VALUE Register",
    "AQM Timestamp resolution Profile, 8 profiles to select which 10bits of the timestamp counter 32bit will be written to the PD.\nValue represents the start of the 10bit offset in the 32bit:\n0d = [9:0], 1d = [10:1], 2d = [11:2] , 22d = [31:22]\ntotal 23 values (0d-22d).\n",
#endif
    32,
    { QM_TIMESTAMP_RES_PROFILE_VALUE_REG_OFFSET },
    { QM_TIMESTAMP_RES_PROFILE_VALUE_REG_RAM_CNT, 32 },
    { 0, 0 },
    2098,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_TIMESTAMP_RES_PROFILE_VALUE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CM_COMMON_INPUT_FIFO_DATA, TYPE: Type_QM_TOP_QM_CM_COMMON_INPUT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_CM_COMMON_INPUT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_CM_COMMON_INPUT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_CM_COMMON_INPUT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_CM_COMMON_INPUT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CM_COMMON_INPUT_FIFO_DATA_FIELDS[] =
{
    &QM_CM_COMMON_INPUT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CM_COMMON_INPUT_FIFO_DATA *****/
const ru_reg_rec QM_CM_COMMON_INPUT_FIFO_DATA_REG =
{
    "CM_COMMON_INPUT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..7 Register",
    "CM Common Input FIFO - debug access\n",
#endif
    32,
    { QM_CM_COMMON_INPUT_FIFO_DATA_REG_OFFSET },
    { QM_CM_COMMON_INPUT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2099,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_CM_COMMON_INPUT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_NORMAL_RMT_FIFO_DATA, TYPE: Type_QM_TOP_QM_NORMAL_RMT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_NORMAL_RMT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_NORMAL_RMT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_NORMAL_RMT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_NORMAL_RMT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_NORMAL_RMT_FIFO_DATA_FIELDS[] =
{
    &QM_NORMAL_RMT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_NORMAL_RMT_FIFO_DATA *****/
const ru_reg_rec QM_NORMAL_RMT_FIFO_DATA_REG =
{
    "NORMAL_RMT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..31 Register",
    "Normal Remote FIFO - debug access\n",
#endif
    32,
    { QM_NORMAL_RMT_FIFO_DATA_REG_OFFSET },
    { QM_NORMAL_RMT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2100,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_NORMAL_RMT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_NON_DELAYED_RMT_FIFO_DATA, TYPE: Type_QM_TOP_QM_NON_DELAYED_RMT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_NON_DELAYED_RMT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_NON_DELAYED_RMT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_NON_DELAYED_RMT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_NON_DELAYED_RMT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_NON_DELAYED_RMT_FIFO_DATA_FIELDS[] =
{
    &QM_NON_DELAYED_RMT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_NON_DELAYED_RMT_FIFO_DATA *****/
const ru_reg_rec QM_NON_DELAYED_RMT_FIFO_DATA_REG =
{
    "NON_DELAYED_RMT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..31 Register",
    "Non-delayed Remote FIFO - debug access\n",
#endif
    32,
    { QM_NON_DELAYED_RMT_FIFO_DATA_REG_OFFSET },
    { QM_NON_DELAYED_RMT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2101,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_NON_DELAYED_RMT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EGRESS_DQM_OFIFO_DATA, TYPE: Type_QM_TOP_QM_EGRESS_DQM_OFIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_EGRESS_DQM_OFIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_EGRESS_DQM_OFIFO_DATA_DATA_FIELD_MASK },
    { QM_EGRESS_DQM_OFIFO_DATA_DATA_FIELD_WIDTH },
    { QM_EGRESS_DQM_OFIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EGRESS_DQM_OFIFO_DATA_FIELDS[] =
{
    &QM_EGRESS_DQM_OFIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EGRESS_DQM_OFIFO_DATA *****/
const ru_reg_rec QM_EGRESS_DQM_OFIFO_DATA_REG =
{
    "EGRESS_DQM_OFIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..7 Register",
    "Egress dqm OFIFO - debug access\n",
#endif
    32,
    { QM_EGRESS_DQM_OFIFO_DATA_REG_OFFSET },
    { QM_EGRESS_DQM_OFIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2102,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_EGRESS_DQM_OFIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EGRESS_DQM_IFIFO_DATA, TYPE: Type_QM_TOP_QM_EGRESS_DQM_IFIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_EGRESS_DQM_IFIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_EGRESS_DQM_IFIFO_DATA_DATA_FIELD_MASK },
    { QM_EGRESS_DQM_IFIFO_DATA_DATA_FIELD_WIDTH },
    { QM_EGRESS_DQM_IFIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EGRESS_DQM_IFIFO_DATA_FIELDS[] =
{
    &QM_EGRESS_DQM_IFIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EGRESS_DQM_IFIFO_DATA *****/
const ru_reg_rec QM_EGRESS_DQM_IFIFO_DATA_REG =
{
    "EGRESS_DQM_IFIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..1 Register",
    "Egress dqm IFIFO - debug access\n",
#endif
    32,
    { QM_EGRESS_DQM_IFIFO_DATA_REG_OFFSET },
    { QM_EGRESS_DQM_IFIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2103,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_EGRESS_DQM_IFIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EGRESS_BB_INPUT_FIFO_DATA, TYPE: Type_QM_TOP_QM_EGRESS_BB_INPUT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_EGRESS_BB_INPUT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_EGRESS_BB_INPUT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_EGRESS_BB_INPUT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_EGRESS_BB_INPUT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EGRESS_BB_INPUT_FIFO_DATA_FIELDS[] =
{
    &QM_EGRESS_BB_INPUT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EGRESS_BB_INPUT_FIFO_DATA *****/
const ru_reg_rec QM_EGRESS_BB_INPUT_FIFO_DATA_REG =
{
    "EGRESS_BB_INPUT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..7 Register",
    "Egress BB Input FIFO - debug access\n",
#endif
    32,
    { QM_EGRESS_BB_INPUT_FIFO_DATA_REG_OFFSET },
    { QM_EGRESS_BB_INPUT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2104,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_EGRESS_BB_INPUT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EGRESS_BB_OUTPUT_FIFO_DATA, TYPE: Type_QM_TOP_QM_EGRESS_BB_OUTPUT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_EGRESS_BB_OUTPUT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_EGRESS_BB_OUTPUT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_EGRESS_BB_OUTPUT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_EGRESS_BB_OUTPUT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EGRESS_BB_OUTPUT_FIFO_DATA_FIELDS[] =
{
    &QM_EGRESS_BB_OUTPUT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EGRESS_BB_OUTPUT_FIFO_DATA *****/
const ru_reg_rec QM_EGRESS_BB_OUTPUT_FIFO_DATA_REG =
{
    "EGRESS_BB_OUTPUT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..31 Register",
    "Egress BB Output FIFO - debug access\n",
#endif
    32,
    { QM_EGRESS_BB_OUTPUT_FIFO_DATA_REG_OFFSET },
    { QM_EGRESS_BB_OUTPUT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2105,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_EGRESS_BB_OUTPUT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB_OUTPUT_FIFO_DATA, TYPE: Type_QM_TOP_QM_BB_OUTPUT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_BB_OUTPUT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_BB_OUTPUT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_BB_OUTPUT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_BB_OUTPUT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB_OUTPUT_FIFO_DATA_FIELDS[] =
{
    &QM_BB_OUTPUT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB_OUTPUT_FIFO_DATA *****/
const ru_reg_rec QM_BB_OUTPUT_FIFO_DATA_REG =
{
    "BB_OUTPUT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..31 Register",
    "QM BB Output FIFO - debug access\n",
#endif
    32,
    { QM_BB_OUTPUT_FIFO_DATA_REG_OFFSET },
    { QM_BB_OUTPUT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2106,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_BB_OUTPUT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_NON_DELAYED_OUT_FIFO_DATA, TYPE: Type_QM_TOP_QM_NON_DELAYED_OUT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_NON_DELAYED_OUT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_NON_DELAYED_OUT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_NON_DELAYED_OUT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_NON_DELAYED_OUT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_NON_DELAYED_OUT_FIFO_DATA_FIELDS[] =
{
    &QM_NON_DELAYED_OUT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_NON_DELAYED_OUT_FIFO_DATA *****/
const ru_reg_rec QM_NON_DELAYED_OUT_FIFO_DATA_REG =
{
    "NON_DELAYED_OUT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..31 Register",
    "Non delayed output FIFO - debug access\n",
#endif
    32,
    { QM_NON_DELAYED_OUT_FIFO_DATA_REG_OFFSET },
    { QM_NON_DELAYED_OUT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2107,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_NON_DELAYED_OUT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB0_EGR_MSG_OUT_FIFO_DATA, TYPE: Type_QM_TOP_QM_BB0_EGR_MSG_OUT_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_BB0_EGR_MSG_OUT_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_BB0_EGR_MSG_OUT_FIFO_DATA_DATA_FIELD_MASK },
    { QM_BB0_EGR_MSG_OUT_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_BB0_EGR_MSG_OUT_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB0_EGR_MSG_OUT_FIFO_DATA_FIELDS[] =
{
    &QM_BB0_EGR_MSG_OUT_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB0_EGR_MSG_OUT_FIFO_DATA *****/
const ru_reg_rec QM_BB0_EGR_MSG_OUT_FIFO_DATA_REG =
{
    "BB0_EGR_MSG_OUT_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..3 Register",
    "QM free messages from egress to BB0 Output FIFO - debug access\n",
#endif
    32,
    { QM_BB0_EGR_MSG_OUT_FIFO_DATA_REG_OFFSET },
    { QM_BB0_EGR_MSG_OUT_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2108,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_BB0_EGR_MSG_OUT_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_BB0_ING_FREE_MSG_FIFO_DATA, TYPE: Type_QM_TOP_QM_BB0_ING_FREE_MSG_FIFO_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_BB0_ING_FREE_MSG_FIFO_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_BB0_ING_FREE_MSG_FIFO_DATA_DATA_FIELD_MASK },
    { QM_BB0_ING_FREE_MSG_FIFO_DATA_DATA_FIELD_WIDTH },
    { QM_BB0_ING_FREE_MSG_FIFO_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_BB0_ING_FREE_MSG_FIFO_DATA_FIELDS[] =
{
    &QM_BB0_ING_FREE_MSG_FIFO_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_BB0_ING_FREE_MSG_FIFO_DATA *****/
const ru_reg_rec QM_BB0_ING_FREE_MSG_FIFO_DATA_REG =
{
    "BB0_ING_FREE_MSG_FIFO_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..3 Register",
    "QM free messages from Ingress to BB0 Output FIFO - debug access\n",
#endif
    32,
    { QM_BB0_ING_FREE_MSG_FIFO_DATA_REG_OFFSET },
    { QM_BB0_ING_FREE_MSG_FIFO_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2109,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_BB0_ING_FREE_MSG_FIFO_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_CLK_GATE_CLK_GATE_CNTRL, TYPE: Type_QM_TOP_QM_CLK_GATE_CLK_GATE_CNTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BYPASS_CLK_GATE *****/
const ru_field_rec QM_CLK_GATE_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD =
{
    "BYPASS_CLK_GATE",
#if RU_INCLUDE_DESC
    "",
    "If set to 1b1 will disable the clock gate logic such to always enable the clock\nTRIGGERS_HW\n\n",
#endif
    { QM_CLK_GATE_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD_MASK },
    { QM_CLK_GATE_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD_WIDTH },
    { QM_CLK_GATE_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: TIMER_VAL *****/
const ru_field_rec QM_CLK_GATE_CLK_GATE_CNTRL_TIMER_VAL_FIELD =
{
    "TIMER_VAL",
#if RU_INCLUDE_DESC
    "",
    "For how long should the clock stay active once all conditions for clock disable are met.\n\nTRIGGERS_HW\n\n",
#endif
    { QM_CLK_GATE_CLK_GATE_CNTRL_TIMER_VAL_FIELD_MASK },
    { QM_CLK_GATE_CLK_GATE_CNTRL_TIMER_VAL_FIELD_WIDTH },
    { QM_CLK_GATE_CLK_GATE_CNTRL_TIMER_VAL_FIELD_SHIFT },
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: KEEP_ALIVE_EN *****/
const ru_field_rec QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD =
{
    "KEEP_ALIVE_EN",
#if RU_INCLUDE_DESC
    "",
    "Enables the keep alive logic which will periodically enable the clock to assure that no deadlock of clock being removed completely will occur\nTRIGGERS_HW\n\n",
#endif
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD_MASK },
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD_WIDTH },
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: KEEP_ALIVE_INTRVL *****/
const ru_field_rec QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD =
{
    "KEEP_ALIVE_INTRVL",
#if RU_INCLUDE_DESC
    "",
    "If the KEEP alive option is enabled the field will determine for how many cycles should the clock be active\nTRIGGERS_HW\n\n",
#endif
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD_MASK },
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD_WIDTH },
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD_SHIFT },
    2,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: KEEP_ALIVE_CYC *****/
const ru_field_rec QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD =
{
    "KEEP_ALIVE_CYC",
#if RU_INCLUDE_DESC
    "",
    "If the KEEP alive option is enabled this field will determine for how many cycles should the clock be disabled (minus the KEEP_ALIVE_INTERVAL)\n\nSo KEEP_ALIVE_CYCLE must be larger than KEEP_ALIVE_INTERVAL.\nTRIGGERS_HW\n\n",
#endif
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD_MASK },
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD_WIDTH },
    { QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD_SHIFT },
    15,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_CLK_GATE_CLK_GATE_CNTRL_FIELDS[] =
{
    &QM_CLK_GATE_CLK_GATE_CNTRL_BYPASS_CLK_GATE_FIELD,
    &QM_CLK_GATE_CLK_GATE_CNTRL_TIMER_VAL_FIELD,
    &QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_EN_FIELD,
    &QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_INTRVL_FIELD,
    &QM_CLK_GATE_CLK_GATE_CNTRL_KEEP_ALIVE_CYC_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_CLK_GATE_CLK_GATE_CNTRL *****/
const ru_reg_rec QM_CLK_GATE_CLK_GATE_CNTRL_REG =
{
    "CLK_GATE_CLK_GATE_CNTRL",
#if RU_INCLUDE_DESC
    "CLOCK_GATE_CONTROL Register",
    "Clock Gate control register including timer config and bypass control\n",
#endif
    32,
    { QM_CLK_GATE_CLK_GATE_CNTRL_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2110,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    5,
    QM_CLK_GATE_CLK_GATE_CNTRL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR, TYPE: Type_QM_TOP_QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "Threshold.\n",
#endif
    { QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_THR_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_THR_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_THR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_FIELDS[] =
{
    &QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR *****/
const ru_reg_rec QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_REG =
{
    "AGGREGATION_PROFILE_SHORT_QUEUE_THR",
#if RU_INCLUDE_DESC
    "SHORT_QUEUE_THR Register",
    "Short queue Threshold. compared against bytes occupancy of total_valid (*includes the current agg but not including cur_pkt).\n",
#endif
    32,
    { QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_REG_OFFSET },
    { QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_REG_RAM_CNT, 68 },
    { 0, 0 },
    2111,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE, TYPE: Type_QM_TOP_QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "thr\n",
#endif
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_THR_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_THR_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_THR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_FIELDS[] =
{
    &QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE *****/
const ru_reg_rec QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_REG =
{
    "AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE",
#if RU_INCLUDE_DESC
    "MAX_AGG_BYTES_SHORT_QUEUE Register",
    "Target aggregation bytes for short queue thr\n",
#endif
    32,
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_REG_OFFSET },
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_REG_RAM_CNT, 68 },
    { 0, 0 },
    2112,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE, TYPE: Type_QM_TOP_QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: THR *****/
const ru_field_rec QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_THR_FIELD =
{
    "THR",
#if RU_INCLUDE_DESC
    "",
    "thr\n",
#endif
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_THR_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_THR_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_THR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_FIELDS[] =
{
    &QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_THR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE *****/
const ru_reg_rec QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_REG =
{
    "AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE",
#if RU_INCLUDE_DESC
    "MAX_AGG_BYTES_LONG_QUEUE Register",
    "Target aggregation bytes for long queue thr\n",
#endif
    32,
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_REG_OFFSET },
    { QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_REG_RAM_CNT, 68 },
    { 0, 0 },
    2113,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGGREGATION_PROFILE_MISC, TYPE: Type_QM_TOP_QM_AGGREGATION_PROFILE_MISC
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: CLOSE_ON_ECN_ENABLE *****/
const ru_field_rec QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_ENABLE_FIELD =
{
    "CLOSE_ON_ECN_ENABLE",
#if RU_INCLUDE_DESC
    "",
    "Enable aggregation closure on ecn change.\n\naggregation control - if set (=1), it enables aggregation closing when the ECN enable bit in the ingress packet PD changes compared to the previous packet.\n",
#endif
    { QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_ENABLE_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_ENABLE_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_ENABLE_FIELD_SHIFT },
    1,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: CLOSE_ON_ECN_MODE *****/
const ru_field_rec QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_MODE_FIELD =
{
    "CLOSE_ON_ECN_MODE",
#if RU_INCLUDE_DESC
    "",
    "aggregated ECN mode - if set to one, the ecn_en bit in the aggregated PD is the logical AND of all packets ecn_en bits present in the aggregate. If set to zero,              the aggregated ecn_en is the logical OR of all packet ecn_en bits.\n",
#endif
    { QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_MODE_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_MODE_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_MODE_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: MAX_PKT *****/
const ru_field_rec QM_AGGREGATION_PROFILE_MISC_MAX_PKT_FIELD =
{
    "MAX_PKT",
#if RU_INCLUDE_DESC
    "",
    "max packet to aggregate. Configured value is desired value - 1. Example: For 4 packets program value is 3.\n",
#endif
    { QM_AGGREGATION_PROFILE_MISC_MAX_PKT_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_MISC_MAX_PKT_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_MISC_MAX_PKT_FIELD_SHIFT },
    63,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: SOFT_EN *****/
const ru_field_rec QM_AGGREGATION_PROFILE_MISC_SOFT_EN_FIELD =
{
    "SOFT_EN",
#if RU_INCLUDE_DESC
    "",
    "Enable Soft aggregation closure on copy decision: When theres no hard requirement to switch target memory (e.g. force or no buffers) current aggregation may continue (at its selected destination memory) although soft copy decision directs to another memory. When disabled all indications for target memory change cause aggregation to be closed.\nShould not be 1 when transition fifos feature is enabled (qm_global_cfg_qm_enable_ctrl.TRF_DISABLE == 0)\n",
#endif
    { QM_AGGREGATION_PROFILE_MISC_SOFT_EN_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_MISC_SOFT_EN_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_MISC_SOFT_EN_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGGREGATION_PROFILE_MISC_FIELDS[] =
{
    &QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_ENABLE_FIELD,
    &QM_AGGREGATION_PROFILE_MISC_CLOSE_ON_ECN_MODE_FIELD,
    &QM_AGGREGATION_PROFILE_MISC_MAX_PKT_FIELD,
    &QM_AGGREGATION_PROFILE_MISC_SOFT_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGGREGATION_PROFILE_MISC *****/
const ru_reg_rec QM_AGGREGATION_PROFILE_MISC_REG =
{
    "AGGREGATION_PROFILE_MISC",
#if RU_INCLUDE_DESC
    "MISC Register",
    "Miscellaneous configurations\n",
#endif
    32,
    { QM_AGGREGATION_PROFILE_MISC_REG_OFFSET },
    { QM_AGGREGATION_PROFILE_MISC_REG_RAM_CNT, 68 },
    { 0, 0 },
    2114,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    4,
    QM_AGGREGATION_PROFILE_MISC_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP, TYPE: Type_QM_TOP_QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SHORT_QUEUE *****/
const ru_field_rec QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_SHORT_QUEUE_FIELD =
{
    "SHORT_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "short queue gap\n",
#endif
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_SHORT_QUEUE_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_SHORT_QUEUE_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_SHORT_QUEUE_FIELD_SHIFT },
    72,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LONG_QUEUE *****/
const ru_field_rec QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_LONG_QUEUE_FIELD =
{
    "LONG_QUEUE",
#if RU_INCLUDE_DESC
    "",
    "long queue gap\n",
#endif
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_LONG_QUEUE_FIELD_MASK },
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_LONG_QUEUE_FIELD_WIDTH },
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_LONG_QUEUE_FIELD_SHIFT },
    72,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_FIELDS[] =
{
    &QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_SHORT_QUEUE_FIELD,
    &QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_LONG_QUEUE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP *****/
const ru_reg_rec QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_REG =
{
    "AGGREGATION_PROFILE_AGG_REMAINING_GAP",
#if RU_INCLUDE_DESC
    "AGG_REMAINING_GAP Register",
    "The aggregation is closed if the remaining bytes to relevant max agg (short/long), are less than this configured value.\n\nif:\nmax_agg_short/long_size - current_agg_bytes < agg_remaining_gap\nthen:\nclose the current aggregation.\n\nConfigured size should include 8B EH,\nDefault for 64B is 72B.\n",
#endif
    32,
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_REG_OFFSET },
    { QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_REG_RAM_CNT, 68 },
    { 0, 0 },
    2115,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_EGRESS_AQM_CONTEXT_DATA, TYPE: Type_QM_TOP_QM_EGRESS_AQM_CONTEXT_DATA
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_EGRESS_AQM_CONTEXT_DATA_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_EGRESS_AQM_CONTEXT_DATA_DATA_FIELD_MASK },
    { QM_EGRESS_AQM_CONTEXT_DATA_DATA_FIELD_WIDTH },
    { QM_EGRESS_AQM_CONTEXT_DATA_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_EGRESS_AQM_CONTEXT_DATA_FIELDS[] =
{
    &QM_EGRESS_AQM_CONTEXT_DATA_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_EGRESS_AQM_CONTEXT_DATA *****/
const ru_reg_rec QM_EGRESS_AQM_CONTEXT_DATA_REG =
{
    "EGRESS_AQM_CONTEXT_DATA",
#if RU_INCLUDE_DESC
    "DATA 0..19 Register",
    "AQM Egress context\n4 bits per queue --> num_of_queuesx4b\n[2:0] - AQM timestamp resolution profile\nwhich 10b to take out of the 32b timestamp counter.\nMUST be identical to the same profile in the Queue context mem.\n[3] - AQM enable\n",
#endif
    32,
    { QM_EGRESS_AQM_CONTEXT_DATA_REG_OFFSET },
    { QM_EGRESS_AQM_CONTEXT_DATA_REG_RAM_CNT, 4 },
    { 0, 0 },
    2116,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_EGRESS_AQM_CONTEXT_DATA_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER, TYPE: Type_QM_TOP_QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_DATA_FIELD_MASK },
    { QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_DATA_FIELD_WIDTH },
    { QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_FIELDS[] =
{
    &QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER *****/
const ru_reg_rec QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_REG =
{
    "GLOBAL_EGRESS_DROP_COUNTER_COUNTER",
#if RU_INCLUDE_DESC
    "COUNTER Register",
    "Counter for non AQM drop, not per queue. Increment if Drop = 1 and AQM_drop = 0.\n\n",
#endif
    32,
    { QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2117,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER, TYPE: Type_QM_TOP_QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: DATA *****/
const ru_field_rec QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_DATA_FIELD =
{
    "DATA",
#if RU_INCLUDE_DESC
    "",
    "DATA\n",
#endif
    { QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_DATA_FIELD_MASK },
    { QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_DATA_FIELD_WIDTH },
    { QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_DATA_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_FIELDS[] =
{
    &QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_DATA_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER *****/
const ru_reg_rec QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_REG =
{
    "GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER",
#if RU_INCLUDE_DESC
    "COUNTER Register",
    "Global egress counter for AQM egress drop message, not per queue. Increment if Drop = 1 and AQM_drop = 1.\n",
#endif
    32,
    { QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_REG_OFFSET },
    { 0, 0 },
    { 0, 0 },
    2118,
#if RU_INCLUDE_ACCESS
    ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
    1,
    QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: QM_COPY_DECISION_FADT_PROFILE_THR, TYPE: Type_QM_TOP_COPY_DECISION_FADT_PROFILE_THR
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MIN_THR *****/
const ru_field_rec QM_COPY_DECISION_FADT_PROFILE_THR_MIN_THR_FIELD =
{
    "MIN_THR",
#if RU_INCLUDE_DESC
    "",
    "FADT min_queue_thr\n",
#endif
    { QM_COPY_DECISION_FADT_PROFILE_THR_MIN_THR_FIELD_MASK },
    { QM_COPY_DECISION_FADT_PROFILE_THR_MIN_THR_FIELD_WIDTH },
    { QM_COPY_DECISION_FADT_PROFILE_THR_MIN_THR_FIELD_SHIFT },
    10240,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ADJUST_FACTOR *****/
const ru_field_rec QM_COPY_DECISION_FADT_PROFILE_THR_ADJUST_FACTOR_FIELD =
{
    "ADJUST_FACTOR",
#if RU_INCLUDE_DESC
    "",
    "FADT Adjust Factor\n",
#endif
    { QM_COPY_DECISION_FADT_PROFILE_THR_ADJUST_FACTOR_FIELD_MASK },
    { QM_COPY_DECISION_FADT_PROFILE_THR_ADJUST_FACTOR_FIELD_WIDTH },
    { QM_COPY_DECISION_FADT_PROFILE_THR_ADJUST_FACTOR_FIELD_SHIFT },
    0,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *QM_COPY_DECISION_FADT_PROFILE_THR_FIELDS[] =
{
    &QM_COPY_DECISION_FADT_PROFILE_THR_MIN_THR_FIELD,
    &QM_COPY_DECISION_FADT_PROFILE_THR_ADJUST_FACTOR_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: QM_COPY_DECISION_FADT_PROFILE_THR *****/
const ru_reg_rec QM_COPY_DECISION_FADT_PROFILE_THR_REG =
{
    "COPY_DECISION_FADT_PROFILE_THR",
#if RU_INCLUDE_DESC
    "THR Register",
    "DDR Pipe and PSRAM threshold configurations for DDR copy decision logic\n",
#endif
    32,
    { QM_COPY_DECISION_FADT_PROFILE_THR_REG_OFFSET },
    { QM_COPY_DECISION_FADT_PROFILE_THR_REG_RAM_CNT, 4 },
    { 0, 0 },
    2119,
#if RU_INCLUDE_ACCESS
    ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
    2,
    QM_COPY_DECISION_FADT_PROFILE_THR_FIELDS,
#endif
};

unsigned long QM_ADDRS[] =
{
    0xD8000000,
};

static const ru_reg_rec *QM_REGS[] =
{
    &QM_GLOBAL_CFG_QM_ENABLE_CTRL_REG,
    &QM_GLOBAL_CFG_QM_SW_RST_CTRL_REG,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL_REG,
    &QM_GLOBAL_CFG_FPM_CONTROL_REG,
    &QM_GLOBAL_CFG_DDR_PD_CONGESTION_CONTROL_REG,
    &QM_GLOBAL_CFG_QM_PD_CONGESTION_CONTROL_REG,
    &QM_GLOBAL_CFG_AGGREGATION_CTRL_REG,
    &QM_GLOBAL_CFG_AGGREGATION_CTRL2_REG,
    &QM_GLOBAL_CFG_FPM_COHERENT_BASE_ADDR_REG,
    &QM_GLOBAL_CFG_DDR_SOP_OFFSET_REG,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL_REG,
    &QM_GLOBAL_CFG_BBHTX_FIFO_ADDR_REG,
    &QM_GLOBAL_CFG_QM_AGG_TO_GSU_CFG_REG,
    &QM_GLOBAL_CFG_QM_AGG_TO_TIMER_CFG_REG,
    &QM_GLOBAL_CFG_DQM_Q_BUF_INIT_REG,
    &QM_GLOBAL_CFG_QM_EGRESS_FLUSH_QUEUE_REG,
    &QM_GLOBAL_CFG_QM_AGGREGATION_TIMER_CTRL_REG,
    &QM_GLOBAL_CFG_QM_FPM_UG_GBL_CNT_REG,
    &QM_GLOBAL_CFG_DUMMY_SPARE_ROOM_PROFILE_ID_REG,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_REG,
    &QM_GLOBAL_CFG_MEM_AUTO_INIT_STS_REG,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_SIZE_TOKENS_REG,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_0_1_SIZE_BYTE_REG,
    &QM_GLOBAL_CFG_FPM_MPM_ENHANCEMENT_POOL_2_3_SIZE_BYTE_REG,
    &QM_GLOBAL_CFG_MC_CTRL_REG,
    &QM_GLOBAL_CFG_AQM_CLK_COUNTER_CYCLE_REG,
    &QM_GLOBAL_CFG_AQM_PUSH_TO_EMPTY_THR_REG,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL2_REG,
    &QM_GLOBAL_CFG_ESBPMCTRL_REG,
    &QM_GLOBAL_CFG_ESBPM_BB_ID_CTRL_REG,
    &QM_GLOBAL_CFG_ESBPM_EMPTY_THR_REG,
    &QM_GLOBAL_CFG_ESBPM_HIGH_THR_REG,
    &QM_GLOBAL_CFG_ESBPM_DROP_HIGH_THR_REG,
    &QM_GLOBAL_CFG_DDR_COPY_DECISION_SMOOTH_THR_REG,
    &QM_GLOBAL_CFG_TRF_DECISION_THR_REG,
    &QM_GLOBAL_CFG_CHANNEL_CONGESTION_COUNTER_THR_REG,
    &QM_GLOBAL_CFG_CHANNEL_CONGESTION_PKT_COUNTER_THR_REG,
    &QM_GLOBAL_CFG_CNPL_INGRS_FIFO_THR_REG,
    &QM_GLOBAL_CFG_QM_GENERAL_CTRL3_REG,
    &QM_GLOBAL_CFG_EPON_OVERHEAD_CTRL2_REG,
    &QM_GLOBAL_CFG_DDR_SPARE_ROOM_REG,
    &QM_GLOBAL_CFG_AGGREGATION_CONTEXT_VALID_REG,
    &QM_FPM_POOLS_THR_REG,
    &QM_FPM_USR_GRP_LOWER_THR_REG,
    &QM_FPM_USR_GRP_MID_THR_REG,
    &QM_FPM_USR_GRP_HIGHER_THR_REG,
    &QM_FPM_USR_GRP_CNT_REG,
    &QM_INTR_CTRL_ISR_REG,
    &QM_INTR_CTRL_ISM_REG,
    &QM_INTR_CTRL_IER_REG,
    &QM_INTR_CTRL_ITR_REG,
    &QM_CLK_GATE_CLK_GATE_CNTRL_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_CTRL_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_0_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_1_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_2_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_WR_DATA_3_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_0_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_1_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_2_REG,
    &QM_CPU_INDR_PORT_CPU_PD_INDIRECT_RD_DATA_3_REG,
    &QM_WRED_PROFILE_COLOR_MIN_THR_0_REG,
    &QM_WRED_PROFILE_COLOR_MIN_THR_1_REG,
    &QM_WRED_PROFILE_COLOR_MAX_THR_0_REG,
    &QM_WRED_PROFILE_COLOR_MAX_THR_1_REG,
    &QM_WRED_PROFILE_COLOR_SLOPE_0_REG,
    &QM_WRED_PROFILE_COLOR_SLOPE_1_REG,
    &QM_COPY_DECISION_PROFILE_THR_REG,
    &QM_COPY_DECISION_FADT_PROFILE_THR_REG,
    &QM_TIMESTAMP_RES_PROFILE_VALUE_REG,
    &QM_GLOBAL_EGRESS_DROP_COUNTER_COUNTER_REG,
    &QM_GLOBAL_EGRESS_AQM_DROP_COUNTER_COUNTER_REG,
    &QM_EPON_RPT_CNT_COUNTER_REG,
    &QM_EPON_RPT_CNT_QUEUE_STATUS_REG,
    &QM_RD_DATA_POOL0_REG,
    &QM_RD_DATA_POOL1_REG,
    &QM_RD_DATA_POOL2_REG,
    &QM_RD_DATA_POOL3_REG,
    &QM_POP_3_REG,
    &QM_RD_DATA_2_REG,
    &QM_POP_2_REG,
    &QM_RD_DATA_1_REG,
    &QM_POP_1_REG,
    &QM_RD_DATA_REG,
    &QM_POP_REG,
    &QM_CM_COMMON_INPUT_FIFO_DATA_REG,
    &QM_NORMAL_RMT_FIFO_DATA_REG,
    &QM_NON_DELAYED_RMT_FIFO_DATA_REG,
    &QM_EGRESS_DQM_OFIFO_DATA_REG,
    &QM_EGRESS_DQM_IFIFO_DATA_REG,
    &QM_EGRESS_BB_INPUT_FIFO_DATA_REG,
    &QM_EGRESS_BB_OUTPUT_FIFO_DATA_REG,
    &QM_BB_OUTPUT_FIFO_DATA_REG,
    &QM_NON_DELAYED_OUT_FIFO_DATA_REG,
    &QM_BB0_EGR_MSG_OUT_FIFO_DATA_REG,
    &QM_BB0_ING_FREE_MSG_FIFO_DATA_REG,
    &QM_FPM_BUFFER_RESERVATION_DATA_REG,
    &QM_PORT_CFG_REG,
    &QM_FC_UG_MASK_UG_EN_REG,
    &QM_FC_QUEUE_RANGE1_START_REG,
    &QM_FC_QUEUE_RANGE2_START_REG,
    &QM_DBG_REG,
    &QM_UG_OCCUPANCY_STATUS_REG,
    &QM_QUEUE_RANGE1_OCCUPANCY_STATUS_REG,
    &QM_QUEUE_RANGE2_OCCUPANCY_STATUS_REG,
    &QM_FC_QUEUE_MASK_REG,
    &QM_DEBUG_SEL_REG,
    &QM_DEBUG_BUS_LSB_REG,
    &QM_DEBUG_BUS_MSB_REG,
    &QM_QM_SPARE_CONFIG_REG,
    &QM_GOOD_LVL1_PKTS_CNT_REG,
    &QM_GOOD_LVL1_BYTES_CNT_REG,
    &QM_GOOD_LVL2_PKTS_CNT_REG,
    &QM_GOOD_LVL2_BYTES_CNT_REG,
    &QM_COPIED_PKTS_CNT_REG,
    &QM_COPIED_BYTES_CNT_REG,
    &QM_AGG_PKTS_CNT_REG,
    &QM_AGG_BYTES_CNT_REG,
    &QM_AGG_1_PKTS_CNT_REG,
    &QM_AGG_2_PKTS_CNT_REG,
    &QM_AGG_3_PKTS_CNT_REG,
    &QM_AGG_4_PKTS_CNT_REG,
    &QM_WRED_DROP_CNT_REG,
    &QM_FPM_CONGESTION_DROP_CNT_REG,
    &QM_DDR_WRPD_FIFO_CONGESTION_DROP_CNT_REG,
    &QM_DDR_PD_CONGESTION_DROP_CNT_REG,
    &QM_DDR_BYTE_CONGESTION_DROP_CNT_REG,
    &QM_QM_PD_CONGESTION_DROP_CNT_REG,
    &QM_FPM_PREFETCH_FIFO0_STATUS_REG,
    &QM_FPM_PREFETCH_FIFO1_STATUS_REG,
    &QM_FPM_PREFETCH_FIFO2_STATUS_REG,
    &QM_FPM_PREFETCH_FIFO3_STATUS_REG,
    &QM_NORMAL_RMT_FIFO_STATUS_REG,
    &QM_NON_DELAYED_RMT_FIFO_STATUS_REG,
    &QM_NON_DELAYED_OUT_FIFO_STATUS_REG,
    &QM_PRE_CM_FIFO_STATUS_REG,
    &QM_CM_RD_PD_FIFO_STATUS_REG,
    &QM_CM_WR_PD_FIFO_STATUS_REG,
    &QM_CM_COMMON_INPUT_FIFO_STATUS_REG,
    &QM_BB0_OUTPUT_FIFO_STATUS_REG,
    &QM_BB1_OUTPUT_FIFO_STATUS_REG,
    &QM_BB1_INPUT_FIFO_STATUS_REG,
    &QM_EGRESS_DQM_OFIFO_STATUS_REG,
    &QM_EGRESS_DQM_IFIFO_STATUS_REG,
    &QM_BB_ROUTE_OVR_REG,
    &QM_QM_INGRESS_STAT_REG,
    &QM_QM_EGRESS_STAT_REG,
    &QM_QM_CM_STAT_REG,
    &QM_QM_FPM_PREFETCH_STAT_REG,
    &QM_QM_CONNECT_ACK_COUNTER_REG,
    &QM_QM_DDR_WR_REPLY_COUNTER_REG,
    &QM_QM_DDR_PIPE_BYTE_COUNTER_REG,
    &QM_QM_ILLEGAL_PD_CAPTURE_REG,
    &QM_QM_INGRESS_PROCESSED_PD_CAPTURE_REG,
    &QM_QM_CM_PROCESSED_PD_CAPTURE_REG,
    &QM_FPM_POOL_DROP_CNT_REG,
    &QM_FPM_BUFFER_RES_DROP_CNT_REG,
    &QM_PSRAM_EGRESS_CONG_DRP_CNT_REG,
    &QM_BACKPRESSURE_REG,
    &QM_AQM_TIMESTAMP_CURR_COUNTER_REG,
    &QM_BB0_EGR_MSG_OUT_FIFO_STATUS_REG,
    &QM_COUNT_PKT_NOT_PD_MODE_BITS_REG,
    &QM_QM_INGRESS_STAT2_REG,
    &QM_CM_BBHTX_BB_ROUTE_OVR_REG,
    &QM_SBNFIFO0_REG,
    &QM_SBNFIFO1_REG,
    &QM_SBNFIFOPREFETCH0_REG,
    &QM_SBNFIFOPREFETCH1_REG,
    &QM_ESBPMSTAT_REG,
    &QM_ESBPMSTAT2_REG,
    &QM_CM_DDR_BURST_FIFO_STATUS_REG,
    &QM_CM_PSR_BURST_FIFO_STATUS_REG,
    &QM_CM_PSR_WR_PD_FIFO_STATUS_REG,
    &QM_CM_SEC_BN_FIFO_STATUS_REG,
    &QM_CM_ING_RD_BUF_FIFO_STATUS_REG,
    &QM_CM_CBPM_FIFO_STATUS_REG,
    &QM_CM_EGR_WRR_STATUS_REG,
    &QM_CM_DDR_EGR_FIFO_STATUS_REG,
    &QM_CM_PSR_EGR_FIFO_STATUS_REG,
    &QM_CM_TR_FIFO_STATUS_REG,
    &QM_BB_ROUTE_OVR_ADDR_REG,
    &QM_CM_BBHTX_BB_ROUTE_OVR_ADDR_REG,
    &QM_DQM_FLL_MEM_WR_PTR_REG,
    &QM_DQM_FLL_MEM_RD_PTR_REG,
    &QM_DQM_FLL_BUF_AVLBL_REG,
    &QM_DQM_FLL_BUF_AVLBL_MIN_REG,
    &QM_DQM_DBG_CNTR_CFG_REG,
    &QM_DQM_DBG_PUSH_ACK_CNTR_REG,
    &QM_DQM_DBG_PUSH_DONE_CNTR_REG,
    &QM_DQM_DBG_POP_REQ_CNTR_REG,
    &QM_DQM_DBG_POP_VLD_CNTR_REG,
    &QM_DQM_DBG_STALL_CNTR_REG,
    &QM_BB0_ING_FREE_MSG_FIFO_STATUS_REG,
    &QM_DQM_POP_PD_DATA_FIFO_STATUS_REG,
    &QM_MC_FIRST_CNT_REG,
    &QM_MC_REP_CNT_REG,
    &QM_MC_FIRST_DROP_CNT_REG,
    &QM_MC_BODY_DROP_CNT_REG,
    &QM_GLOBAL_DROP_CNT_REG,
    &QM_DROP_REQUEUE_PKT_CNT_REG,
    &QM_DROP_REQUEUE_PD_CNT_REG,
    &QM_GLOBAL_TOTAL_VALID_PKT_CNT_REG,
    &QM_GLOBAL_TOTAL_VALID_PD_CNT_REG,
    &QM_GLOBAL_DQM_VALID_PKT_CNT_REG,
    &QM_GLOBAL_DQM_VALID_PD_CNT_REG,
    &QM_CM_PD_CONG_BP_CYCLE_CNT_REG,
    &QM_FPM_PREFETCH_BP_CYCLE_CNT_REG,
    &QM_ESBPM_BP_CYCLE_CNT_REG,
    &QM_QM_CTRL_BP_CYCLE_CNT_MAX_VALUE_REG,
    &QM_TRF_STATUS_REG,
    &QM_QM_ENG_SPARE_CONFIG_REG,
    &QM_FPM_GRP_DROP_CNT_REG,
    &QM_CM_CFG_FPM_BASE_ADDR_REG,
    &QM_CM_CFG_EPSRAM_BASE_ADDR_REG,
    &QM_CM_CFG_CM_BBHTX_REG,
    &QM_CM_CFG_RESERVE_LOCAL_THRESH_GROUP_REG,
    &QM_CM_CFG_RESERVE_GLOBAL_THRESH_GROUP_REG,
    &QM_CM_CFG_CM_SOURCE_ID_REG,
    &QM_CM_CFG_ADDR_SPREADER_REG,
    &QM_CM_CFG_REQ_WRR_REG,
    &QM_CM_CFG_DDR_BURST_MAX_SIZE_THRSH_REG,
    &QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_HIGH_REG,
    &QM_CM_CFG_DDR_BURST_CONGESTION_THRSH_EXCL_REG,
    &QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_HIGH_REG,
    &QM_CM_CFG_DDR_WRPD_CONGESTION_THRSH_EXCL_REG,
    &QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_HIGH_REG,
    &QM_CM_CFG_PSR_BURST_CONGESTION_THRSH_EXCL_REG,
    &QM_CM_CFG_BURST_CONGESTION_STATUS_REG,
    &QM_CM_CFG_CACHE_LRU_THRSH_REG,
    &QM_CM_CFG_DDR_WRITE_REPLY_CNT_REG,
    &QM_CM_CFG_PSR_WRITE_REPLY_CNT_REG,
    &QM_CM_CFG_UBUS_CREDIT_DDR_REG,
    &QM_CM_CFG_UBUS_CREDIT_PSR_REG,
    &QM_CM_CFG_DDR_UBUS_CREDIT_CNT_REG,
    &QM_CM_CFG_PSR_UBUS_CREDIT_CNT_REG,
    &QM_RUNNER_GRP_RNR_CONFIG_REG,
    &QM_RUNNER_GRP_QUEUE_CONFIG_REG,
    &QM_RUNNER_GRP_PDFIFO_CONFIG_REG,
    &QM_RUNNER_GRP_UPDATE_FIFO_CONFIG_REG,
    &QM_QUEUE_QUEUE2GSU_REG,
    &QM_DATA_REG,
    &QM_TOTAL_VALID_COUNTER_COUNTER_REG,
    &QM_DQM_VALID_COUNTER_COUNTER_REG,
    &QM_CONTEXT_DATA_REG,
    &QM_QUEUE_CONTEXT_CONTEXT_REG,
    &QM_PDFIFO_PTR_REG,
    &QM_UPDATE_FIFO_PTR_REG,
    &QM_AGGREGATION_PROFILE_SHORT_QUEUE_THR_REG,
    &QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_SHORT_QUEUE_REG,
    &QM_AGGREGATION_PROFILE_MAX_AGG_BYTES_LONG_QUEUE_REG,
    &QM_AGGREGATION_PROFILE_MISC_REG,
    &QM_AGGREGATION_PROFILE_AGG_REMAINING_GAP_REG,
    &QM_EGRESS_AQM_CONTEXT_DATA_REG,
};

const ru_block_rec QM_BLOCK =
{
    "QM",
#if RU_INCLUDE_SIZE
    { 0x00304050 },
#endif
    { QM_ADDRS },
    { 1 },
    253,
    QM_REGS,
};
