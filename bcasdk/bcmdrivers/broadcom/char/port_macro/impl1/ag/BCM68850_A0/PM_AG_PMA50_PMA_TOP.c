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

#include "PM_AG_PMA50_PMA_TOP.h"

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_CFG, TYPE: Type_PMA8x50_TOP_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: TDM_CFG *****/
const ru_field_rec PMA50_PMA_TOP_CFG_TDM_CFG_FIELD =
{
	"TDM_CFG",
#if RU_INCLUDE_DESC
	"",
	"Determines the PFB channel - PM port mapping in the PMA.\n - 00 MODE_8PORTS - 8 Ports max 50Gbps each\n   The PM port to PMA PFB channel is as follows:\n   P0 -> A0\n   P1 -> A1\n   P2 -> B0\n   P3 -> UNUSED\n   P4 -> UNUSED\n   P5 -> UNUSED\n   P6 -> UNUSED\n   P7 -> UNUSED\n- 01 RESERVED- 10 RESERVED- 11 RESERVED\n",
#endif
	{ PMA50_PMA_TOP_CFG_TDM_CFG_FIELD_MASK },
	{ PMA50_PMA_TOP_CFG_TDM_CFG_FIELD_WIDTH },
	{ PMA50_PMA_TOP_CFG_TDM_CFG_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_CFG_FIELDS[] =
{
	&PMA50_PMA_TOP_CFG_TDM_CFG_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_CFG *****/
const ru_reg_rec PMA50_PMA_TOP_CFG_REG =
{
	"CFG",
#if RU_INCLUDE_DESC
	"PMA port configuration",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_CFG_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	141,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_CFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_FC_CFG, TYPE: Type_PMA_TOP_FC_CFG
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FC_RX_MODE_SEL *****/
const ru_field_rec PMA50_PMA_TOP_FC_CFG_FC_RX_MODE_SEL_FIELD =
{
	"FC_RX_MODE_SEL",
#if RU_INCLUDE_DESC
	"",
	"RX Flow Control mode select\n0 When receiving an ingress congestion message from BBHRX, PMA will relay it to the PM.\n1 When receiving an ingress congestion message from BBHRX, PMA will discard RX packets internally according to the method defined by FC_RX_DISCARD_SEL.\n",
#endif
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_MODE_SEL_FIELD_MASK },
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_MODE_SEL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_MODE_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FC_RX_DISCARD_SEL *****/
const ru_field_rec PMA50_PMA_TOP_FC_CFG_FC_RX_DISCARD_SEL_FIELD =
{
	"FC_RX_DISCARD_SEL",
#if RU_INCLUDE_DESC
	"",
	"Criteria to discard packets when either:\n- the RX_THRESHOLD has been reched or\n- FC_RX_MODE_SEL is set to 1 and an ingress congestion message from BBHRX has been received\n0 Discard all the RX packets it receives.\n1 Discard all the RX packets it receives, except those matching the settings on RX_PRIORITY_PATTERN/MASK/OFFSET.\n",
#endif
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_DISCARD_SEL_FIELD_MASK },
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_DISCARD_SEL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_DISCARD_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FC_RX_EN *****/
const ru_field_rec PMA50_PMA_TOP_FC_CFG_FC_RX_EN_FIELD =
{
	"FC_RX_EN",
#if RU_INCLUDE_DESC
	"",
	"Enable for the Flow Control messages from PM to be routed to BBHTX\n(note that RX in FC_RX_EN refers to the direction of the control message itself, as seen in PMA)\n0 disabled.\n1 enabled.\n",
#endif
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_EN_FIELD_MASK },
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_EN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_FC_CFG_FC_RX_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FC_TX_EN *****/
const ru_field_rec PMA50_PMA_TOP_FC_CFG_FC_TX_EN_FIELD =
{
	"FC_TX_EN",
#if RU_INCLUDE_DESC
	"",
	"Enable the Flow Control messages from BBHRX to be routed to PM\n(note that TX in FC_TX_EN refers to the direction of the control message itself, as seen in PMA)\n0 disabled.\n1 enabled.\n",
#endif
	{ PMA50_PMA_TOP_FC_CFG_FC_TX_EN_FIELD_MASK },
	{ PMA50_PMA_TOP_FC_CFG_FC_TX_EN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_FC_CFG_FC_TX_EN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_FC_CFG_FIELDS[] =
{
	&PMA50_PMA_TOP_FC_CFG_FC_RX_MODE_SEL_FIELD,
	&PMA50_PMA_TOP_FC_CFG_FC_RX_DISCARD_SEL_FIELD,
	&PMA50_PMA_TOP_FC_CFG_FC_RX_EN_FIELD,
	&PMA50_PMA_TOP_FC_CFG_FC_TX_EN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_FC_CFG *****/
const ru_reg_rec PMA50_PMA_TOP_FC_CFG_REG =
{
	"FC_CFG",
#if RU_INCLUDE_DESC
	"PMA flow control configuration",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_FC_CFG_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	142,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	4,
	PMA50_PMA_TOP_FC_CFG_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_ENABLE, TYPE: Type_PMA_TOP_TX_GLOBAL_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE *****/
const ru_field_rec PMA50_PMA_TOP_TX_ENABLE_ENABLE_FIELD =
{
	"ENABLE",
#if RU_INCLUDE_DESC
	"",
	"1: Enabled. On enable, the transmission starts from a reset state and at packet boundary (SOP).\n0: Disabled. On disable, the transmission stops inmediately and any internal data is lost. The PMA TX logic is held at reset state.\n",
#endif
	{ PMA50_PMA_TOP_TX_ENABLE_ENABLE_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_ENABLE_ENABLE_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_ENABLE_ENABLE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_ENABLE_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_ENABLE_ENABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_ENABLE *****/
const ru_reg_rec PMA50_PMA_TOP_TX_ENABLE_REG =
{
	"TX_ENABLE",
#if RU_INCLUDE_DESC
	"PMA global TX enable",
	"\nGLOBAL enable for the PM. Use to enable/disable the PMA on the TX direction\n",
#endif
	32,
	{ PMA50_PMA_TOP_TX_ENABLE_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	143,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_ENABLE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_FLUSH_ABORT, TYPE: Type_PMA_TOP_TX_FLUSH_ABORT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_0 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_0_FIELD =
{
	"FLUSH_0",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PM port 0.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_0_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_0_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_0_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_1 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_1_FIELD =
{
	"FLUSH_1",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PM port 1.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_1_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_1_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_1_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_2 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_2_FIELD =
{
	"FLUSH_2",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PM port 2.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_2_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_2_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_3 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_3_FIELD =
{
	"FLUSH_3",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PM port 3.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_3_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_3_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_3_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ABORT_0 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_0_FIELD =
{
	"ABORT_0",
#if RU_INCLUDE_DESC
	"",
	"Abort command for PM port 0.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_0_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_0_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_0_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ABORT_1 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_1_FIELD =
{
	"ABORT_1",
#if RU_INCLUDE_DESC
	"",
	"Abort command for PM port 1.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_1_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_1_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_1_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ABORT_2 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_2_FIELD =
{
	"ABORT_2",
#if RU_INCLUDE_DESC
	"",
	"Abort command for PM port 2.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_2_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_2_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: ABORT_3 *****/
const ru_field_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_3_FIELD =
{
	"ABORT_3",
#if RU_INCLUDE_DESC
	"",
	"Abort command for PM port 3.\n",
#endif
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_3_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_3_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_3_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_FLUSH_ABORT_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_0_FIELD,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_1_FIELD,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_2_FIELD,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_FLUSH_3_FIELD,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_0_FIELD,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_1_FIELD,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_2_FIELD,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_ABORT_3_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_FLUSH_ABORT *****/
const ru_reg_rec PMA50_PMA_TOP_TX_FLUSH_ABORT_REG =
{
	"TX_FLUSH_ABORT",
#if RU_INCLUDE_DESC
	"PMA TX flush/abort commands per port",
	"Tx transmission flush and abort commands per PM port.\nNote that the port number is the number of the port active in the PM.\n\nFLUSH command.  Completes the current packet transmission to PM and discards any new packet received in the PMA.\n1: When set to 1, the PMA will complete sending to the PM the current packet being received in its PFB interface, and it will drop any subsequent packets received in its PFB interface for as long as FLUSH is set to 1.\n0: When set to 0, the PMA will complete discarding the current packet being received in its PFB interface, and it will then send subsequent packets received in its PFB interface to the PM for as lon as FLUSH is set to 0.\n\nABORT command.  Stops the transmission without completing any ongoing current packet.\n1: When set to 1, the PMA will terminate the current packet sent to the PM with an eop and error, discard any internal data, and will drop any subsequent packets received in its PFB interface for as long as ABORT is set to 1.\n0: When set to 0, the PMA will complete discarding the current packet being received in its PFB interface, and it will then send subsequent packets received in its PFB interface to the PM for as lon as ABORT is set to 0.\n",
#endif
	32,
	{ PMA50_PMA_TOP_TX_FLUSH_ABORT_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	144,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA50_PMA_TOP_TX_FLUSH_ABORT_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_STATUS, TYPE: Type_PMA_TOP_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_0_FULL *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_0_FULL_FIELD =
{
	"FIFO_0_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 0 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_0_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_0_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_0_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_1_FULL *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_1_FULL_FIELD =
{
	"FIFO_1_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 1 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_1_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_1_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_1_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_2_FULL *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_2_FULL_FIELD =
{
	"FIFO_2_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 2 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_2_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_2_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_2_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_3_FULL *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_3_FULL_FIELD =
{
	"FIFO_3_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 3 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_3_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_3_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_3_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_0_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_0_EMPTY_FIELD =
{
	"FIFO_0_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 0 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_0_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_0_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_0_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_1_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_1_EMPTY_FIELD =
{
	"FIFO_1_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 1 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_1_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_1_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_1_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_2_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_2_EMPTY_FIELD =
{
	"FIFO_2_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 2 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_2_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_2_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_2_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_3_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_TX_STATUS_FIFO_3_EMPTY_FIELD =
{
	"FIFO_3_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 3 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_3_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_3_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_STATUS_FIFO_3_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_STATUS_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_STATUS_FIFO_0_FULL_FIELD,
	&PMA50_PMA_TOP_TX_STATUS_FIFO_1_FULL_FIELD,
	&PMA50_PMA_TOP_TX_STATUS_FIFO_2_FULL_FIELD,
	&PMA50_PMA_TOP_TX_STATUS_FIFO_3_FULL_FIELD,
	&PMA50_PMA_TOP_TX_STATUS_FIFO_0_EMPTY_FIELD,
	&PMA50_PMA_TOP_TX_STATUS_FIFO_1_EMPTY_FIELD,
	&PMA50_PMA_TOP_TX_STATUS_FIFO_2_EMPTY_FIELD,
	&PMA50_PMA_TOP_TX_STATUS_FIFO_3_EMPTY_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_STATUS *****/
const ru_reg_rec PMA50_PMA_TOP_TX_STATUS_REG =
{
	"TX_STATUS",
#if RU_INCLUDE_DESC
	"PMA TX status per port",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_STATUS_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	145,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA50_PMA_TOP_TX_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_ENABLE, TYPE: Type_PMA_TOP_RX_GLOBAL_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE *****/
const ru_field_rec PMA50_PMA_TOP_RX_ENABLE_ENABLE_FIELD =
{
	"ENABLE",
#if RU_INCLUDE_DESC
	"",
	"1: Enabled.\n0: Disabled. On disable, the transmission stops inmediately and any internal data is lost. The PMA RX logic is held at reset state.\n",
#endif
	{ PMA50_PMA_TOP_RX_ENABLE_ENABLE_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_ENABLE_ENABLE_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_ENABLE_ENABLE_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_ENABLE_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_ENABLE_ENABLE_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_ENABLE *****/
const ru_reg_rec PMA50_PMA_TOP_RX_ENABLE_REG =
{
	"RX_ENABLE",
#if RU_INCLUDE_DESC
	"PMA global RX enable",
	"\nGLOBAL enable for the PM. Enable/disable the PMA on the RX direction\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_ENABLE_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	146,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_ENABLE_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_FLUSH, TYPE: Type_PMA_TOP_RX_FLUSH
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_0 *****/
const ru_field_rec PMA50_PMA_TOP_RX_FLUSH_FLUSH_0_FIELD =
{
	"FLUSH_0",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PMA port 0.\n",
#endif
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_0_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_0_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_0_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_1 *****/
const ru_field_rec PMA50_PMA_TOP_RX_FLUSH_FLUSH_1_FIELD =
{
	"FLUSH_1",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PMA port 1.\n",
#endif
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_1_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_1_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_1_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_2 *****/
const ru_field_rec PMA50_PMA_TOP_RX_FLUSH_FLUSH_2_FIELD =
{
	"FLUSH_2",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PMA port 2.\n",
#endif
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_2_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_2_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FLUSH_3 *****/
const ru_field_rec PMA50_PMA_TOP_RX_FLUSH_FLUSH_3_FIELD =
{
	"FLUSH_3",
#if RU_INCLUDE_DESC
	"",
	"Flush command for PMA port 3.\n",
#endif
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_3_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_3_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FLUSH_FLUSH_3_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_FLUSH_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_FLUSH_FLUSH_0_FIELD,
	&PMA50_PMA_TOP_RX_FLUSH_FLUSH_1_FIELD,
	&PMA50_PMA_TOP_RX_FLUSH_FLUSH_2_FIELD,
	&PMA50_PMA_TOP_RX_FLUSH_FLUSH_3_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_FLUSH *****/
const ru_reg_rec PMA50_PMA_TOP_RX_FLUSH_REG =
{
	"RX_FLUSH",
#if RU_INCLUDE_DESC
	"PMA RX flush command per port",
	"Rx transmission flush command per PM port.\nNote that the port number is the number of the port active in the PM.\nFLUSH command.  Completes the current packet transmission to PFB and discards any new packet received in the PMA.\n1: When set to 1, the PMA will complete sending to the PFB the current packet being received in its PM interface, and it will drop any subsequent packets received in its PM interface for as long as FLUSH is set to 1.\n0: When set to 0, the PMA will complete discarding the current packet being received in its PM interface, and it will then send subsequent packets received in its PM interface to the PFB for as long as FLUSH is set to 0.\n\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_FLUSH_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	147,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	4,
	PMA50_PMA_TOP_RX_FLUSH_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_STATUS, TYPE: Type_PMA_TOP_STATUS
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_0_FULL *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_0_FULL_FIELD =
{
	"FIFO_0_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 0 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_0_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_0_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_0_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_1_FULL *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_1_FULL_FIELD =
{
	"FIFO_1_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 1 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_1_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_1_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_1_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_2_FULL *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_2_FULL_FIELD =
{
	"FIFO_2_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 2 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_2_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_2_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_2_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_3_FULL *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_3_FULL_FIELD =
{
	"FIFO_3_FULL",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 3 is full. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_3_FULL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_3_FULL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_3_FULL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_0_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_0_EMPTY_FIELD =
{
	"FIFO_0_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 0 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_0_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_0_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_0_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_1_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_1_EMPTY_FIELD =
{
	"FIFO_1_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 1 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_1_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_1_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_1_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_2_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_2_EMPTY_FIELD =
{
	"FIFO_2_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 2 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_2_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_2_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_2_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_3_EMPTY *****/
const ru_field_rec PMA50_PMA_TOP_RX_STATUS_FIFO_3_EMPTY_FIELD =
{
	"FIFO_3_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"When set, FIFO 3 is empty. This is field is not sticky.\n",
#endif
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_3_EMPTY_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_3_EMPTY_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_STATUS_FIFO_3_EMPTY_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_STATUS_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_STATUS_FIFO_0_FULL_FIELD,
	&PMA50_PMA_TOP_RX_STATUS_FIFO_1_FULL_FIELD,
	&PMA50_PMA_TOP_RX_STATUS_FIFO_2_FULL_FIELD,
	&PMA50_PMA_TOP_RX_STATUS_FIFO_3_FULL_FIELD,
	&PMA50_PMA_TOP_RX_STATUS_FIFO_0_EMPTY_FIELD,
	&PMA50_PMA_TOP_RX_STATUS_FIFO_1_EMPTY_FIELD,
	&PMA50_PMA_TOP_RX_STATUS_FIFO_2_EMPTY_FIELD,
	&PMA50_PMA_TOP_RX_STATUS_FIFO_3_EMPTY_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_STATUS *****/
const ru_reg_rec PMA50_PMA_TOP_RX_STATUS_REG =
{
	"RX_STATUS",
#if RU_INCLUDE_DESC
	"PMA RX status per channel",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_STATUS_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	148,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	8,
	PMA50_PMA_TOP_RX_STATUS_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_THRESHOLD0, TYPE: Type_PMA_TOP_RX_THRESHOLD
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_THRESHOLD *****/
const ru_field_rec PMA50_PMA_TOP_RX_THRESHOLD0_FIFO_THRESHOLD_FIELD =
{
	"FIFO_THRESHOLD",
#if RU_INCLUDE_DESC
	"",
	"Overflow threshold for the PMA RX FIFO.\nWhen the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to FC_RX_DISCARD_SEL\nA value of 0 means the whole length of the FIFO is used.\n",
#endif
	{ PMA50_PMA_TOP_RX_THRESHOLD0_FIFO_THRESHOLD_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_THRESHOLD0_FIFO_THRESHOLD_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_THRESHOLD0_FIFO_THRESHOLD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_THRESHOLD0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_THRESHOLD0_FIFO_THRESHOLD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_THRESHOLD0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_THRESHOLD0_REG =
{
	"RX_THRESHOLD0",
#if RU_INCLUDE_DESC
	"PMA RX FIFO threshold value for channel 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_THRESHOLD0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	149,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_THRESHOLD0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_THRESHOLD1, TYPE: Type_PMA_TOP_RX_THRESHOLD
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_THRESHOLD *****/
const ru_field_rec PMA50_PMA_TOP_RX_THRESHOLD1_FIFO_THRESHOLD_FIELD =
{
	"FIFO_THRESHOLD",
#if RU_INCLUDE_DESC
	"",
	"Overflow threshold for the PMA RX FIFO.\nWhen the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to FC_RX_DISCARD_SEL\nA value of 0 means the whole length of the FIFO is used.\n",
#endif
	{ PMA50_PMA_TOP_RX_THRESHOLD1_FIFO_THRESHOLD_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_THRESHOLD1_FIFO_THRESHOLD_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_THRESHOLD1_FIFO_THRESHOLD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_THRESHOLD1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_THRESHOLD1_FIFO_THRESHOLD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_THRESHOLD1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_THRESHOLD1_REG =
{
	"RX_THRESHOLD1",
#if RU_INCLUDE_DESC
	"PMA RX FIFO threshold value for channel 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_THRESHOLD1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	150,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_THRESHOLD1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_THRESHOLD2, TYPE: Type_PMA_TOP_RX_THRESHOLD
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_THRESHOLD *****/
const ru_field_rec PMA50_PMA_TOP_RX_THRESHOLD2_FIFO_THRESHOLD_FIELD =
{
	"FIFO_THRESHOLD",
#if RU_INCLUDE_DESC
	"",
	"Overflow threshold for the PMA RX FIFO.\nWhen the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to FC_RX_DISCARD_SEL\nA value of 0 means the whole length of the FIFO is used.\n",
#endif
	{ PMA50_PMA_TOP_RX_THRESHOLD2_FIFO_THRESHOLD_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_THRESHOLD2_FIFO_THRESHOLD_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_THRESHOLD2_FIFO_THRESHOLD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_THRESHOLD2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_THRESHOLD2_FIFO_THRESHOLD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_THRESHOLD2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_THRESHOLD2_REG =
{
	"RX_THRESHOLD2",
#if RU_INCLUDE_DESC
	"PMA RX FIFO threshold value for channel 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_THRESHOLD2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	151,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_THRESHOLD2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_THRESHOLD3, TYPE: Type_PMA_TOP_RX_THRESHOLD
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_THRESHOLD *****/
const ru_field_rec PMA50_PMA_TOP_RX_THRESHOLD3_FIFO_THRESHOLD_FIELD =
{
	"FIFO_THRESHOLD",
#if RU_INCLUDE_DESC
	"",
	"Overflow threshold for the PMA RX FIFO.\nWhen the amount of data in the RX FIFO size exceeds FIFO_THRESHOLD, PMA will discard data according to FC_RX_DISCARD_SEL\nA value of 0 means the whole length of the FIFO is used.\n",
#endif
	{ PMA50_PMA_TOP_RX_THRESHOLD3_FIFO_THRESHOLD_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_THRESHOLD3_FIFO_THRESHOLD_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_THRESHOLD3_FIFO_THRESHOLD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_THRESHOLD3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_THRESHOLD3_FIFO_THRESHOLD_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_THRESHOLD3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_THRESHOLD3_REG =
{
	"RX_THRESHOLD3",
#if RU_INCLUDE_DESC
	"PMA RX FIFO threshold value for channel 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_THRESHOLD3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	152,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_THRESHOLD3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0, TYPE: Type_PMA_TOP_RX_PACKET_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PACKET_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_PACKET_DROP_COUNT_FIELD =
{
	"PACKET_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX packets dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_PACKET_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_PACKET_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_PACKET_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_PACKET_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_REG =
{
	"RX_PACKET_DROP_COUNT0",
#if RU_INCLUDE_DESC
	"PMA RX priority pattern for port 0",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	153,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1, TYPE: Type_PMA_TOP_RX_PACKET_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PACKET_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_PACKET_DROP_COUNT_FIELD =
{
	"PACKET_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX packets dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_PACKET_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_PACKET_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_PACKET_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_PACKET_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_REG =
{
	"RX_PACKET_DROP_COUNT1",
#if RU_INCLUDE_DESC
	"PMA RX priority pattern for port 1",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	154,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2, TYPE: Type_PMA_TOP_RX_PACKET_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PACKET_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_PACKET_DROP_COUNT_FIELD =
{
	"PACKET_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX packets dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_PACKET_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_PACKET_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_PACKET_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_PACKET_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_REG =
{
	"RX_PACKET_DROP_COUNT2",
#if RU_INCLUDE_DESC
	"PMA RX priority pattern for port 2",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	155,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3, TYPE: Type_PMA_TOP_RX_PACKET_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PACKET_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_PACKET_DROP_COUNT_FIELD =
{
	"PACKET_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX packets dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_PACKET_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_PACKET_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_PACKET_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_PACKET_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_REG =
{
	"RX_PACKET_DROP_COUNT3",
#if RU_INCLUDE_DESC
	"PMA RX priority pattern for port 3",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	156,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0, TYPE: Type_PMA_TOP_RX_BYTE_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BYTE_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_BYTE_DROP_COUNT_FIELD =
{
	"BYTE_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX bytes dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_BYTE_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_BYTE_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_BYTE_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_BYTE_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_REG =
{
	"RX_BYTE_DROP_COUNT0",
#if RU_INCLUDE_DESC
	"PMA RX byte drop count for port 0",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	157,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1, TYPE: Type_PMA_TOP_RX_BYTE_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BYTE_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_BYTE_DROP_COUNT_FIELD =
{
	"BYTE_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX bytes dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_BYTE_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_BYTE_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_BYTE_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_BYTE_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_REG =
{
	"RX_BYTE_DROP_COUNT1",
#if RU_INCLUDE_DESC
	"PMA RX byte drop count for port 1",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	158,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2, TYPE: Type_PMA_TOP_RX_BYTE_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BYTE_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_BYTE_DROP_COUNT_FIELD =
{
	"BYTE_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX bytes dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_BYTE_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_BYTE_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_BYTE_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_BYTE_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_REG =
{
	"RX_BYTE_DROP_COUNT2",
#if RU_INCLUDE_DESC
	"PMA RX byte drop count for port 2",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	159,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3, TYPE: Type_PMA_TOP_RX_BYTE_DROP_COUNT
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: BYTE_DROP_COUNT *****/
const ru_field_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_BYTE_DROP_COUNT_FIELD =
{
	"BYTE_DROP_COUNT",
#if RU_INCLUDE_DESC
	"",
	"Number of RX bytes dropped in PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_BYTE_DROP_COUNT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_BYTE_DROP_COUNT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_BYTE_DROP_COUNT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_BYTE_DROP_COUNT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_REG =
{
	"RX_BYTE_DROP_COUNT3",
#if RU_INCLUDE_DESC
	"PMA RX byte drop count for port 3",
	"PMA will drop RX data when the RX_THRESHOLD has been reched or when it receives a flow control message and FC_RX_MODE_SEL==1.\n",
#endif
	32,
	{ PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	160,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN0, TYPE: Type_PMA_TOP_RX_MATCH_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN0_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 32b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN0_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN0_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN0_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN0_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN0_REG =
{
	"RX_MATCH_PATTERN0",
#if RU_INCLUDE_DESC
	"PMA RX match pattern 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	161,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN1, TYPE: Type_PMA_TOP_RX_MATCH_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN1_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 32b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN1_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN1_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN1_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN1_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN1_REG =
{
	"RX_MATCH_PATTERN1",
#if RU_INCLUDE_DESC
	"PMA RX match pattern 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	162,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN2, TYPE: Type_PMA_TOP_RX_MATCH_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN2_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 32b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN2_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN2_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN2_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN2_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN2_REG =
{
	"RX_MATCH_PATTERN2",
#if RU_INCLUDE_DESC
	"PMA RX match pattern 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	163,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN3, TYPE: Type_PMA_TOP_RX_MATCH_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN3_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 32b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN3_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN3_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN3_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN3_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN3_REG =
{
	"RX_MATCH_PATTERN3",
#if RU_INCLUDE_DESC
	"PMA RX match pattern 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	164,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN4, TYPE: Type_PMA_TOP_RX_MATCH_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN4_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 32b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN4_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN4_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN4_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN4_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN4_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN4 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN4_REG =
{
	"RX_MATCH_PATTERN4",
#if RU_INCLUDE_DESC
	"PMA RX match pattern 4",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN4_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	165,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN4_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN5, TYPE: Type_PMA_TOP_RX_MATCH_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN5_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 32b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 32b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN5_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN5_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN5_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN5_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN5_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN5 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN5_REG =
{
	"RX_MATCH_PATTERN5",
#if RU_INCLUDE_DESC
	"PMA RX match pattern 5",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN5_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	166,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN5_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN6_0, TYPE: Type_PMA_TOP_RX_MATCH_LONG_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"32b of the long Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 64b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN6_0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_REG =
{
	"RX_MATCH_PATTERN6_0",
#if RU_INCLUDE_DESC
	"PMA RX long match pattern 0, bottom 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	167,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN6_1, TYPE: Type_PMA_TOP_RX_MATCH_LONG_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"32b of the long Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 64b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN6_1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_REG =
{
	"RX_MATCH_PATTERN6_1",
#if RU_INCLUDE_DESC
	"PMA RX long match pattern 0, top 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	168,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN7_0, TYPE: Type_PMA_TOP_RX_MATCH_LONG_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"32b of the long Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 64b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN7_0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_REG =
{
	"RX_MATCH_PATTERN7_0",
#if RU_INCLUDE_DESC
	"PMA RX long match pattern 1, bottom 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	169,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_PATTERN7_1, TYPE: Type_PMA_TOP_RX_MATCH_LONG_PATTERN
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PATTERN *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_PATTERN_FIELD =
{
	"PATTERN",
#if RU_INCLUDE_DESC
	"",
	"32b of the long Match pattern for packet priority and VIQ identification.\nIf the RX_MATCH_ENABLE enables this RX_MATCH for a port, the 64b MATCH_PATTERN & MATCH_MASK are applied at the offset determined by the RX_MATCH_OFFSET.\nThe pattern can only be applied to 64b on the first 512b on a packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_PATTERN_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_PATTERN_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_PATTERN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_PATTERN_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_PATTERN7_1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_REG =
{
	"RX_MATCH_PATTERN7_1",
#if RU_INCLUDE_DESC
	"PMA RX long match pattern 1, top 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	170,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK0, TYPE: Type_PMA_TOP_RX_MATCH_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK0_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK0_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK0_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK0_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK0_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK0_REG =
{
	"RX_MATCH_MASK0",
#if RU_INCLUDE_DESC
	"PMA RX match mask 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	171,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK1, TYPE: Type_PMA_TOP_RX_MATCH_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK1_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK1_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK1_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK1_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK1_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK1_REG =
{
	"RX_MATCH_MASK1",
#if RU_INCLUDE_DESC
	"PMA RX match mask 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	172,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK2, TYPE: Type_PMA_TOP_RX_MATCH_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK2_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK2_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK2_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK2_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK2_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK2_REG =
{
	"RX_MATCH_MASK2",
#if RU_INCLUDE_DESC
	"PMA RX match mask 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	173,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK3, TYPE: Type_PMA_TOP_RX_MATCH_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK3_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK3_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK3_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK3_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK3_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK3_REG =
{
	"RX_MATCH_MASK3",
#if RU_INCLUDE_DESC
	"PMA RX match mask 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	174,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK4, TYPE: Type_PMA_TOP_RX_MATCH_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK4_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK4_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK4_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK4_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK4_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK4_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK4 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK4_REG =
{
	"RX_MATCH_MASK4",
#if RU_INCLUDE_DESC
	"PMA RX match mask 4",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK4_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	175,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK4_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK5, TYPE: Type_PMA_TOP_RX_MATCH_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK5_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK5_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK5_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK5_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK5_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK5_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK5 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK5_REG =
{
	"RX_MATCH_MASK5",
#if RU_INCLUDE_DESC
	"PMA RX match mask 5",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK5_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	176,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK5_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK6_0, TYPE: Type_PMA_TOP_RX_MATCH_LONG_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK6_0_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_0_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_0_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_0_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK6_0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK6_0_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK6_0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK6_0_REG =
{
	"RX_MATCH_MASK6_0",
#if RU_INCLUDE_DESC
	"PMA RX match mask 6, bottom 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	177,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK6_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK6_1, TYPE: Type_PMA_TOP_RX_MATCH_LONG_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK6_1_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_1_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_1_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_1_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK6_1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK6_1_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK6_1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK6_1_REG =
{
	"RX_MATCH_MASK6_1",
#if RU_INCLUDE_DESC
	"PMA RX match mask 6, top 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK6_1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	178,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK6_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK7_0, TYPE: Type_PMA_TOP_RX_MATCH_LONG_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK7_0_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_0_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_0_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_0_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK7_0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK7_0_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK7_0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK7_0_REG =
{
	"RX_MATCH_MASK7_0",
#if RU_INCLUDE_DESC
	"PMA RX match mask 7, bottom 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	179,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK7_0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_MASK7_1, TYPE: Type_PMA_TOP_RX_MATCH_LONG_MASK
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: MASK *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_MASK7_1_MASK_FIELD =
{
	"MASK",
#if RU_INCLUDE_DESC
	"",
	"Mask applied to the match pattern.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_1_MASK_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_1_MASK_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_1_MASK_FIELD_SHIFT },
	4294967295,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_MASK7_1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_MASK7_1_MASK_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_MASK7_1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_MASK7_1_REG =
{
	"RX_MATCH_MASK7_1",
#if RU_INCLUDE_DESC
	"PMA RX match mask 7, top 32b",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_MASK7_1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	180,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_MASK7_1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET0, TYPE: Type_PMA_TOP_RX_MATCH_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET0_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET0_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET0_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET0_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET0_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET0_REG =
{
	"RX_MATCH_OFFSET0",
#if RU_INCLUDE_DESC
	"PMA RX match offset 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	181,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET1, TYPE: Type_PMA_TOP_RX_MATCH_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET1_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET1_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET1_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET1_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET1_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET1_REG =
{
	"RX_MATCH_OFFSET1",
#if RU_INCLUDE_DESC
	"PMA RX match offset 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	182,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET2, TYPE: Type_PMA_TOP_RX_MATCH_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET2_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET2_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET2_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET2_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET2_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET2_REG =
{
	"RX_MATCH_OFFSET2",
#if RU_INCLUDE_DESC
	"PMA RX match offset 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	183,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET3, TYPE: Type_PMA_TOP_RX_MATCH_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET3_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET3_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET3_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET3_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET3_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET3_REG =
{
	"RX_MATCH_OFFSET3",
#if RU_INCLUDE_DESC
	"PMA RX match offset 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	184,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET4, TYPE: Type_PMA_TOP_RX_MATCH_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET4_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET4_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET4_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET4_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET4_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET4_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET4 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET4_REG =
{
	"RX_MATCH_OFFSET4",
#if RU_INCLUDE_DESC
	"PMA RX match offset 4",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET4_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	185,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET4_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET5, TYPE: Type_PMA_TOP_RX_MATCH_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET5_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET5_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET5_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET5_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET5_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET5_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET5 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET5_REG =
{
	"RX_MATCH_OFFSET5",
#if RU_INCLUDE_DESC
	"PMA RX match offset 5",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET5_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	186,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET5_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET6, TYPE: Type_PMA_TOP_RX_MATCH_LONG_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET6_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the 64b match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET6_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET6_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET6_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET6_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET6_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET6 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET6_REG =
{
	"RX_MATCH_OFFSET6",
#if RU_INCLUDE_DESC
	"PMA RX match offset 6",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET6_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	187,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET6_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_MATCH_OFFSET7, TYPE: Type_PMA_TOP_RX_MATCH_LONG_OFFSET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: OFFSET *****/
const ru_field_rec PMA50_PMA_TOP_RX_MATCH_OFFSET7_OFFSET_FIELD =
{
	"OFFSET",
#if RU_INCLUDE_DESC
	"",
	"Byte offset for the 64b match pattern.\nThe offset has a granularity of 1B, and covers the first 512b of the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET7_OFFSET_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET7_OFFSET_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET7_OFFSET_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_MATCH_OFFSET7_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_MATCH_OFFSET7_OFFSET_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_MATCH_OFFSET7 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_MATCH_OFFSET7_REG =
{
	"RX_MATCH_OFFSET7",
#if RU_INCLUDE_DESC
	"PMA RX match offset 7",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_MATCH_OFFSET7_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	188,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_MATCH_OFFSET7_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0, TYPE: Type_PMA_TOP_RX_PRIORITY_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_PRIORITY_MATCH *****/
const ru_field_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_ENABLE_PRIORITY_MATCH_FIELD =
{
	"ENABLE_PRIORITY_MATCH",
#if RU_INCLUDE_DESC
	"",
	"Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.\nIf FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet will be discarded inside PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_ENABLE_PRIORITY_MATCH_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_ENABLE_PRIORITY_MATCH_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_ENABLE_PRIORITY_MATCH_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_ENABLE_PRIORITY_MATCH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_REG =
{
	"RX_PRIORITY_MATCH_ENABLE0",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	189,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1, TYPE: Type_PMA_TOP_RX_PRIORITY_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_PRIORITY_MATCH *****/
const ru_field_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_ENABLE_PRIORITY_MATCH_FIELD =
{
	"ENABLE_PRIORITY_MATCH",
#if RU_INCLUDE_DESC
	"",
	"Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.\nIf FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet will be discarded inside PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_ENABLE_PRIORITY_MATCH_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_ENABLE_PRIORITY_MATCH_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_ENABLE_PRIORITY_MATCH_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_ENABLE_PRIORITY_MATCH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_REG =
{
	"RX_PRIORITY_MATCH_ENABLE1",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	190,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2, TYPE: Type_PMA_TOP_RX_PRIORITY_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_PRIORITY_MATCH *****/
const ru_field_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_ENABLE_PRIORITY_MATCH_FIELD =
{
	"ENABLE_PRIORITY_MATCH",
#if RU_INCLUDE_DESC
	"",
	"Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.\nIf FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet will be discarded inside PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_ENABLE_PRIORITY_MATCH_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_ENABLE_PRIORITY_MATCH_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_ENABLE_PRIORITY_MATCH_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_ENABLE_PRIORITY_MATCH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_REG =
{
	"RX_PRIORITY_MATCH_ENABLE2",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	191,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3, TYPE: Type_PMA_TOP_RX_PRIORITY_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_PRIORITY_MATCH *****/
const ru_field_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_ENABLE_PRIORITY_MATCH_FIELD =
{
	"ENABLE_PRIORITY_MATCH",
#if RU_INCLUDE_DESC
	"",
	"Bit i of ENABLE_PRIORITY_MATCH enables the match pattern i for packet priority identification.\nIf FC_RX_DISCARD_SEL is set, all the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will forward the packet. If there is not a match, the packet will be discarded inside PMA.\n",
#endif
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_ENABLE_PRIORITY_MATCH_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_ENABLE_PRIORITY_MATCH_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_ENABLE_PRIORITY_MATCH_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_ENABLE_PRIORITY_MATCH_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_REG =
{
	"RX_PRIORITY_MATCH_ENABLE3",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	192,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0, TYPE: Type_PMA_TOP_RX_DETECT_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_DETECT *****/
const ru_field_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_ENABLE_DETECT_FIELD =
{
	"ENABLE_DETECT",
#if RU_INCLUDE_DESC
	"",
	"Only applicable for MODE_2PORTS and MODE_1PORT.\nEach bit enables the match pattern i for VIQ detection.\nBit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.\nAll the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet descriptor when it forwards the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_ENABLE_DETECT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_ENABLE_DETECT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_ENABLE_DETECT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_ENABLE_DETECT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_REG =
{
	"RX_DETECT_MATCH_ENABLE0",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	193,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1, TYPE: Type_PMA_TOP_RX_DETECT_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_DETECT *****/
const ru_field_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_ENABLE_DETECT_FIELD =
{
	"ENABLE_DETECT",
#if RU_INCLUDE_DESC
	"",
	"Only applicable for MODE_2PORTS and MODE_1PORT.\nEach bit enables the match pattern i for VIQ detection.\nBit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.\nAll the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet descriptor when it forwards the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_ENABLE_DETECT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_ENABLE_DETECT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_ENABLE_DETECT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_ENABLE_DETECT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_REG =
{
	"RX_DETECT_MATCH_ENABLE1",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	194,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2, TYPE: Type_PMA_TOP_RX_DETECT_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_DETECT *****/
const ru_field_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_ENABLE_DETECT_FIELD =
{
	"ENABLE_DETECT",
#if RU_INCLUDE_DESC
	"",
	"Only applicable for MODE_2PORTS and MODE_1PORT.\nEach bit enables the match pattern i for VIQ detection.\nBit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.\nAll the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet descriptor when it forwards the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_ENABLE_DETECT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_ENABLE_DETECT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_ENABLE_DETECT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_ENABLE_DETECT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_REG =
{
	"RX_DETECT_MATCH_ENABLE2",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	195,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3, TYPE: Type_PMA_TOP_RX_DETECT_MATCH_ENABLE
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: ENABLE_DETECT *****/
const ru_field_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_ENABLE_DETECT_FIELD =
{
	"ENABLE_DETECT",
#if RU_INCLUDE_DESC
	"",
	"Only applicable for MODE_2PORTS and MODE_1PORT.\nEach bit enables the match pattern i for VIQ detection.\nBit i of ENABLE_DETECT enables the match pattern i for VIQ packet identification.\nAll the match patterns enabled by ENABLE_PRIORITY_MATCH are applied to the first 512b on a packet.\nIf all the enabled match patterns match, the PMA will indicate VIQ packet by setting a flag on the packet descriptor when it forwards the packet.\n",
#endif
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_ENABLE_DETECT_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_ENABLE_DETECT_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_ENABLE_DETECT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_ENABLE_DETECT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_REG =
{
	"RX_DETECT_MATCH_ENABLE3",
#if RU_INCLUDE_DESC
	"PMA RX match enable for port 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	196,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_IF_CTRL0, TYPE: Type_PMA_TOP_TX_IF_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SET_CREDITS *****/
const ru_field_rec PMA50_PMA_TOP_TX_IF_CTRL0_SET_CREDITS_FIELD =
{
	"SET_CREDITS",
#if RU_INCLUDE_DESC
	"",
	"Allows directly writing a credit value on the PMA TX TDM interface.\nPMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA counter. This is intended for debug.\nNote that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.\n",
#endif
	{ PMA50_PMA_TOP_TX_IF_CTRL0_SET_CREDITS_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_IF_CTRL0_SET_CREDITS_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_IF_CTRL0_SET_CREDITS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_IF_CTRL0_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_IF_CTRL0_SET_CREDITS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_IF_CTRL0 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_IF_CTRL0_REG =
{
	"TX_IF_CTRL0",
#if RU_INCLUDE_DESC
	"PMA TX PM interface control for port 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_IF_CTRL0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	197,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_IF_CTRL0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_IF_CTRL1, TYPE: Type_PMA_TOP_TX_IF_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SET_CREDITS *****/
const ru_field_rec PMA50_PMA_TOP_TX_IF_CTRL1_SET_CREDITS_FIELD =
{
	"SET_CREDITS",
#if RU_INCLUDE_DESC
	"",
	"Allows directly writing a credit value on the PMA TX TDM interface.\nPMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA counter. This is intended for debug.\nNote that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.\n",
#endif
	{ PMA50_PMA_TOP_TX_IF_CTRL1_SET_CREDITS_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_IF_CTRL1_SET_CREDITS_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_IF_CTRL1_SET_CREDITS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_IF_CTRL1_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_IF_CTRL1_SET_CREDITS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_IF_CTRL1 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_IF_CTRL1_REG =
{
	"TX_IF_CTRL1",
#if RU_INCLUDE_DESC
	"PMA TX PM interface control for port 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_IF_CTRL1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	198,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_IF_CTRL1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_IF_CTRL2, TYPE: Type_PMA_TOP_TX_IF_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SET_CREDITS *****/
const ru_field_rec PMA50_PMA_TOP_TX_IF_CTRL2_SET_CREDITS_FIELD =
{
	"SET_CREDITS",
#if RU_INCLUDE_DESC
	"",
	"Allows directly writing a credit value on the PMA TX TDM interface.\nPMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA counter. This is intended for debug.\nNote that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.\n",
#endif
	{ PMA50_PMA_TOP_TX_IF_CTRL2_SET_CREDITS_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_IF_CTRL2_SET_CREDITS_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_IF_CTRL2_SET_CREDITS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_IF_CTRL2_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_IF_CTRL2_SET_CREDITS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_IF_CTRL2 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_IF_CTRL2_REG =
{
	"TX_IF_CTRL2",
#if RU_INCLUDE_DESC
	"PMA TX PM interface control for port 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_IF_CTRL2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	199,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_IF_CTRL2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_IF_CTRL3, TYPE: Type_PMA_TOP_TX_IF_CTRL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: SET_CREDITS *****/
const ru_field_rec PMA50_PMA_TOP_TX_IF_CTRL3_SET_CREDITS_FIELD =
{
	"SET_CREDITS",
#if RU_INCLUDE_DESC
	"",
	"Allows directly writing a credit value on the PMA TX TDM interface.\nPMA has a internal credit counter that gets incremented every time PM sends a port_to_ep_cell_req, and decremented every time the PMA sends TX data. This register allows to overwrite the value of the internal PMA counter. This is intended for debug.\nNote that the credits are not reset to zero by the TX_ENABLE, a manual write is needed.\n",
#endif
	{ PMA50_PMA_TOP_TX_IF_CTRL3_SET_CREDITS_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_IF_CTRL3_SET_CREDITS_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_IF_CTRL3_SET_CREDITS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_IF_CTRL3_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_IF_CTRL3_SET_CREDITS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_IF_CTRL3 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_IF_CTRL3_REG =
{
	"TX_IF_CTRL3",
#if RU_INCLUDE_DESC
	"PMA TX PM interface control for port 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_IF_CTRL3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	200,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_IF_CTRL3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_FIFO_FILL_LVL0, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_FIFO_FILL_LVL0 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_REG =
{
	"TX_FIFO_FILL_LVL0",
#if RU_INCLUDE_DESC
	"PMA level for the TX FIFO for port 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	201,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_FIFO_FILL_LVL1, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_FIFO_FILL_LVL1 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_REG =
{
	"TX_FIFO_FILL_LVL1",
#if RU_INCLUDE_DESC
	"PMA level for the TX FIFO for port 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	202,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_FIFO_FILL_LVL2, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_FIFO_FILL_LVL2 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_REG =
{
	"TX_FIFO_FILL_LVL2",
#if RU_INCLUDE_DESC
	"PMA level for the TX FIFO for port 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	203,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_TX_FIFO_FILL_LVL3, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_FIELDS[] =
{
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_TX_FIFO_FILL_LVL3 *****/
const ru_reg_rec PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_REG =
{
	"TX_FIFO_FILL_LVL3",
#if RU_INCLUDE_DESC
	"PMA level for the TX FIFO for port 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	204,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_FIFO_FILL_LVL0, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_FIFO_FILL_LVL0 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_REG =
{
	"RX_FIFO_FILL_LVL0",
#if RU_INCLUDE_DESC
	"PMA level for the RX FIFO for port 0",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	205,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_FIFO_FILL_LVL1, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_FIFO_FILL_LVL1 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_REG =
{
	"RX_FIFO_FILL_LVL1",
#if RU_INCLUDE_DESC
	"PMA level for the RX FIFO for port 1",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	206,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_FIFO_FILL_LVL2, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_FIFO_FILL_LVL2 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_REG =
{
	"RX_FIFO_FILL_LVL2",
#if RU_INCLUDE_DESC
	"PMA level for the RX FIFO for port 2",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	207,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA50_PMA_TOP_RX_FIFO_FILL_LVL3, TYPE: Type_PMA_TOP_FIFO_FILL_LVL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: FIFO_FILL_LVL *****/
const ru_field_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD =
{
	"FIFO_FILL_LVL",
#if RU_INCLUDE_DESC
	"",
	"Fill level for the FIFO in 32B units.\n",
#endif
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD_MASK },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD_WIDTH },
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_FIELDS[] =
{
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_FIFO_FILL_LVL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA50_PMA_TOP_RX_FIFO_FILL_LVL3 *****/
const ru_reg_rec PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_REG =
{
	"RX_FIFO_FILL_LVL3",
#if RU_INCLUDE_DESC
	"PMA level for the RX FIFO for port 3",
	"",
#endif
	32,
	{ PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	208,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	1,
	PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_FIELDS,
#endif
};

unsigned long PMA50_PMA_TOP_ADDRS[] =
{
	0x80980000,
};

static const ru_reg_rec *PMA50_PMA_TOP_REGS[] =
{
	&PMA50_PMA_TOP_CFG_REG,
	&PMA50_PMA_TOP_FC_CFG_REG,
	&PMA50_PMA_TOP_TX_ENABLE_REG,
	&PMA50_PMA_TOP_TX_FLUSH_ABORT_REG,
	&PMA50_PMA_TOP_TX_STATUS_REG,
	&PMA50_PMA_TOP_RX_ENABLE_REG,
	&PMA50_PMA_TOP_RX_FLUSH_REG,
	&PMA50_PMA_TOP_RX_STATUS_REG,
	&PMA50_PMA_TOP_RX_THRESHOLD0_REG,
	&PMA50_PMA_TOP_RX_THRESHOLD1_REG,
	&PMA50_PMA_TOP_RX_THRESHOLD2_REG,
	&PMA50_PMA_TOP_RX_THRESHOLD3_REG,
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT0_REG,
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT1_REG,
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT2_REG,
	&PMA50_PMA_TOP_RX_PACKET_DROP_COUNT3_REG,
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT0_REG,
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT1_REG,
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT2_REG,
	&PMA50_PMA_TOP_RX_BYTE_DROP_COUNT3_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN0_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN1_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN2_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN3_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN4_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN5_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN6_0_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN6_1_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN7_0_REG,
	&PMA50_PMA_TOP_RX_MATCH_PATTERN7_1_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK0_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK1_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK2_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK3_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK4_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK5_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK6_0_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK6_1_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK7_0_REG,
	&PMA50_PMA_TOP_RX_MATCH_MASK7_1_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET0_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET1_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET2_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET3_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET4_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET5_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET6_REG,
	&PMA50_PMA_TOP_RX_MATCH_OFFSET7_REG,
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE0_REG,
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE1_REG,
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE2_REG,
	&PMA50_PMA_TOP_RX_PRIORITY_MATCH_ENABLE3_REG,
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE0_REG,
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE1_REG,
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE2_REG,
	&PMA50_PMA_TOP_RX_DETECT_MATCH_ENABLE3_REG,
	&PMA50_PMA_TOP_TX_IF_CTRL0_REG,
	&PMA50_PMA_TOP_TX_IF_CTRL1_REG,
	&PMA50_PMA_TOP_TX_IF_CTRL2_REG,
	&PMA50_PMA_TOP_TX_IF_CTRL3_REG,
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL0_REG,
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL1_REG,
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL2_REG,
	&PMA50_PMA_TOP_TX_FIFO_FILL_LVL3_REG,
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL0_REG,
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL1_REG,
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL2_REG,
	&PMA50_PMA_TOP_RX_FIFO_FILL_LVL3_REG,
};

const ru_block_rec PMA50_PMA_TOP_BLOCK =
{
	"PMA50_PMA_TOP",
	{ 0x00000170 },
	PMA50_PMA_TOP_ADDRS,
	1,
	68,
	PMA50_PMA_TOP_REGS,
};
