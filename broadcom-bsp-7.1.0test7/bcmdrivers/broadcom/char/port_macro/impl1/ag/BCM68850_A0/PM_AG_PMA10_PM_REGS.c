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

#include "PM_AG_PMA10_PM_REGS.h"

/******************************************************************************
 * Register: NAME: PMA10_PM_REGS_PM_CONFIG1, TYPE: Type_PMA_PM_REG_PM_CONFIG1
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: EEE_PWRDN *****/
const ru_field_rec PMA10_PM_REGS_PM_CONFIG1_EEE_PWRDN_FIELD =
{
	"EEE_PWRDN",
#if RU_INCLUDE_DESC
	"",
	"eee_powerdown_en\n",
#endif
	{ PMA10_PM_REGS_PM_CONFIG1_EEE_PWRDN_FIELD_MASK },
	{ PMA10_PM_REGS_PM_CONFIG1_EEE_PWRDN_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_CONFIG1_EEE_PWRDN_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PRTAD_STRAP_DEST *****/
const ru_field_rec PMA10_PM_REGS_PM_CONFIG1_PRTAD_STRAP_DEST_FIELD =
{
	"PRTAD_STRAP_DEST",
#if RU_INCLUDE_DESC
	"",
	"PM4x10 serdes Port Address.\n\n",
#endif
	{ PMA10_PM_REGS_PM_CONFIG1_PRTAD_STRAP_DEST_FIELD_MASK },
	{ PMA10_PM_REGS_PM_CONFIG1_PRTAD_STRAP_DEST_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_CONFIG1_PRTAD_STRAP_DEST_FIELD_SHIFT },
	1,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PHYADDR_OVRD *****/
const ru_field_rec PMA10_PM_REGS_PM_CONFIG1_PHYADDR_OVRD_FIELD =
{
	"PHYADDR_OVRD",
#if RU_INCLUDE_DESC
	"",
	"phy address override.\nBy default, the PMA output  o_pm_prtad_strap_dest is determined by the input i_phy_addr.\nIf the override bit is set, then the output will be determined by the PRTAD_STRAP_DEST of this register.\n",
#endif
	{ PMA10_PM_REGS_PM_CONFIG1_PHYADDR_OVRD_FIELD_MASK },
	{ PMA10_PM_REGS_PM_CONFIG1_PHYADDR_OVRD_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_CONFIG1_PHYADDR_OVRD_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: REFSEL *****/
const ru_field_rec PMA10_PM_REGS_PM_CONFIG1_REFSEL_FIELD =
{
	"REFSEL",
#if RU_INCLUDE_DESC
	"",
	"This register is connected to the PM4x10 i_refsel[2:0].\n000 Internal REFCLK CML XTAL (i_pll_refclk_intp/n)\n001 XTAL (Refclock is provided by pad_i_refclkp/n)\n010 XTAL bypass/External REFCLK (Refclock is provided by host chip externally at pad_i_refclkp/n)\n011 XTAL bypass/External REFCLK with 100 ohm termination (Refclock is provided by host chip externally at pad_i_refclkp/n. There is no input resistor termination).\n100 Reserved/No output REFCLK from o_pll_cmos_refclk.\n101 LC internal reference (i_lcrefn/p) NOT AVAILABLE IN REDWOOD.\n",
#endif
	{ PMA10_PM_REGS_PM_CONFIG1_REFSEL_FIELD_MASK },
	{ PMA10_PM_REGS_PM_CONFIG1_REFSEL_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_CONFIG1_REFSEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PMD_REFCLK_TERM_SEL *****/
const ru_field_rec PMA10_PM_REGS_PM_CONFIG1_PMD_REFCLK_TERM_SEL_FIELD =
{
	"PMD_REFCLK_TERM_SEL",
#if RU_INCLUDE_DESC
	"",
	"This register is connected to the PM4x10 i_pmd_refclk_term_sel[1:0].\n",
#endif
	{ PMA10_PM_REGS_PM_CONFIG1_PMD_REFCLK_TERM_SEL_FIELD_MASK },
	{ PMA10_PM_REGS_PM_CONFIG1_PMD_REFCLK_TERM_SEL_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_CONFIG1_PMD_REFCLK_TERM_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: LPI *****/
const ru_field_rec PMA10_PM_REGS_PM_CONFIG1_LPI_FIELD =
{
	"LPI",
#if RU_INCLUDE_DESC
	"",
	"ext_lpi_indicate to the relevant PHY, per port.\n",
#endif
	{ PMA10_PM_REGS_PM_CONFIG1_LPI_FIELD_MASK },
	{ PMA10_PM_REGS_PM_CONFIG1_LPI_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_CONFIG1_LPI_FIELD_SHIFT },
	15,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_REGS_PM_CONFIG1_FIELDS[] =
{
	&PMA10_PM_REGS_PM_CONFIG1_EEE_PWRDN_FIELD,
	&PMA10_PM_REGS_PM_CONFIG1_PRTAD_STRAP_DEST_FIELD,
	&PMA10_PM_REGS_PM_CONFIG1_PHYADDR_OVRD_FIELD,
	&PMA10_PM_REGS_PM_CONFIG1_REFSEL_FIELD,
	&PMA10_PM_REGS_PM_CONFIG1_PMD_REFCLK_TERM_SEL_FIELD,
	&PMA10_PM_REGS_PM_CONFIG1_LPI_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_REGS_PM_CONFIG1 *****/
const ru_reg_rec PMA10_PM_REGS_PM_CONFIG1_REG =
{
	"PM_CONFIG1",
#if RU_INCLUDE_DESC
	"PM_CONFIG1 Register",
	"Port Macro config1\n",
#endif
	32,
	{ PMA10_PM_REGS_PM_CONFIG1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	96,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	6,
	PMA10_PM_REGS_PM_CONFIG1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_REGS_PM_PM_SYNCE_SEL, TYPE: Type_PM_SYNCE_SEL
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_SYNCE_0_SEL *****/
const ru_field_rec PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_0_SEL_FIELD =
{
	"PM_SYNCE_0_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects which clock drives the PMA10 synce0 outputs (clock and clk_vld).\nThe tx_clks are strictly for clock observe.  They are added to the synce_clk mux just to reduce top level clock routes.\n4'd0  : o_synce0_clk = pm4x10_synce_clk[0];\n4'd1  : o_synce0_clk = pm4x10_synce_clk[1];\n4'd2  : o_synce0_clk = pm4x10_synce_clk[2];\n4'd3  : o_synce0_clk = pm4x10_synce_clk[3];\n4'd4  : o_synce0_clk = '0;\n4'd5  : o_synce0_clk = '0;\n4'd6  : o_synce0_clk = '0;\n4'd7  : o_synce0_clk = '0;\n4'd4, 4'd0  : o_synce0_clk_vld = pm4x10_synce_clk_vld[0];\n4'd5, 4'd1  : o_synce0_clk_vld = pm4x10_synce_clk_vld[1];\n4'd6, 4'd2  : o_synce0_clk_vld = pm4x10_synce_clk_vld[2];\n4'd7, 4'd3  : o_synce0_clk_vld = pm4x10_synce_clk_vld[3];\n",
#endif
	{ PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_0_SEL_FIELD_MASK },
	{ PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_0_SEL_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_0_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_SYNCE_1_SEL *****/
const ru_field_rec PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_1_SEL_FIELD =
{
	"PM_SYNCE_1_SEL",
#if RU_INCLUDE_DESC
	"",
	"Selects which clock drives the PMA10 synce1 outputs (clock and clk_vld).\nThe tx_clks are strictly for clock observe.  They are added to the synce_clk mux just to reduce top level clock routes.\n4'd0  : o_synce0_clk = pm4x10_synce_clk[0];\n4'd0  : o_synce1_clk = pm4x10_synce_clk[0];\n4'd1  : o_synce1_clk = pm4x10_synce_clk[1];\n4'd2  : o_synce1_clk = pm4x10_synce_clk[2];\n4'd3  : o_synce1_clk = pm4x10_synce_clk[3];\n4'd4  : o_synce1_clk = '0;\n4'd5  : o_synce1_clk = '0;\n4'd6  : o_synce1_clk = '0;\n4'd7  : o_synce1_clk = '0;\n4'd4, 4'd0  : o_synce1_clk_vld = pm4x10_synce_clk_vld[0];\n4'd5, 4'd1  : o_synce1_clk_vld = pm4x10_synce_clk_vld[1];\n4'd6, 4'd2  : o_synce1_clk_vld = pm4x10_synce_clk_vld[2];\n4'd7, 4'd3  : o_synce1_clk_vld = pm4x10_synce_clk_vld[3];\n",
#endif
	{ PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_1_SEL_FIELD_MASK },
	{ PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_1_SEL_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_1_SEL_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_REGS_PM_PM_SYNCE_SEL_FIELDS[] =
{
	&PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_0_SEL_FIELD,
	&PMA10_PM_REGS_PM_PM_SYNCE_SEL_PM_SYNCE_1_SEL_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_REGS_PM_PM_SYNCE_SEL *****/
const ru_reg_rec PMA10_PM_REGS_PM_PM_SYNCE_SEL_REG =
{
	"PM_PM_SYNCE_SEL",
#if RU_INCLUDE_DESC
	"PM_SYNCE_SEL Register",
	"",
#endif
	32,
	{ PMA10_PM_REGS_PM_PM_SYNCE_SEL_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	97,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	2,
	PMA10_PM_REGS_PM_PM_SYNCE_SEL_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_REGS_PM_STATUS0, TYPE: Type_PMA_PM_REG_PM_STATUS0
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_LANE_0_STATUS *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS0_PM_LANE_0_STATUS_FIELD =
{
	"PM_LANE_0_STATUS",
#if RU_INCLUDE_DESC
	"",
	"Per Port -\n2: CDR_LOCK\n1: Signal_OK - this is a filtered version of los signal input.\n0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer to indicate link up/down.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_0_STATUS_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_0_STATUS_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_0_STATUS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_LANE_1_STATUS *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS0_PM_LANE_1_STATUS_FIELD =
{
	"PM_LANE_1_STATUS",
#if RU_INCLUDE_DESC
	"",
	"Per Port -\n2: CDR_LOCK\n1: Signal_OK - this is a filtered version of los signal input.\n0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer to indicate link up/down.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_1_STATUS_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_1_STATUS_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_1_STATUS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_LANE_2_STATUS *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS0_PM_LANE_2_STATUS_FIELD =
{
	"PM_LANE_2_STATUS",
#if RU_INCLUDE_DESC
	"",
	"Per Port -\n2: CDR_LOCK\n1: Signal_OK - this is a filtered version of los signal input.\n0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer to indicate link up/down.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_2_STATUS_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_2_STATUS_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_2_STATUS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_LANE_3_STATUS *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS0_PM_LANE_3_STATUS_FIELD =
{
	"PM_LANE_3_STATUS",
#if RU_INCLUDE_DESC
	"",
	"Per Port -\n2: CDR_LOCK\n1: Signal_OK - this is a filtered version of los signal input.\n0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer to indicate link up/down.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_3_STATUS_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_3_STATUS_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS0_PM_LANE_3_STATUS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_REGS_PM_STATUS0_FIELDS[] =
{
	&PMA10_PM_REGS_PM_STATUS0_PM_LANE_0_STATUS_FIELD,
	&PMA10_PM_REGS_PM_STATUS0_PM_LANE_1_STATUS_FIELD,
	&PMA10_PM_REGS_PM_STATUS0_PM_LANE_2_STATUS_FIELD,
	&PMA10_PM_REGS_PM_STATUS0_PM_LANE_3_STATUS_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_REGS_PM_STATUS0 *****/
const ru_reg_rec PMA10_PM_REGS_PM_STATUS0_REG =
{
	"PM_STATUS0",
#if RU_INCLUDE_DESC
	"PM_STATUS0 Register",
	"Port Macro Status\nPer Port -\n2: CDR_LOCK\n1: Signal_OK - this is a filtered version of los signal input.\n0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer to indicate link up/down.\n",
#endif
	32,
	{ PMA10_PM_REGS_PM_STATUS0_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	98,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	4,
	PMA10_PM_REGS_PM_STATUS0_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_REGS_PM_STATUS1, TYPE: Type_PMA_PM_REG_PM_STATUS1
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_PORT_TO_CMIC_LINK_STATUS *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_CMIC_LINK_STATUS_FIELD =
{
	"PM_PORT_TO_CMIC_LINK_STATUS",
#if RU_INCLUDE_DESC
	"",
	"This signal indicates the link status of each subport.\nIt is received on the RX interface. If the port is disabled, this signal is always 1.\n\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_CMIC_LINK_STATUS_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_CMIC_LINK_STATUS_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_CMIC_LINK_STATUS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_PORT_TO_IP_LINK_STATUS *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_IP_LINK_STATUS_FIELD =
{
	"PM_PORT_TO_IP_LINK_STATUS",
#if RU_INCLUDE_DESC
	"",
	"This signal indicates the link status of each subport.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_IP_LINK_STATUS_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_IP_LINK_STATUS_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_IP_LINK_STATUS_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_PORT_EN_IND *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS1_PM_PORT_EN_IND_FIELD =
{
	"PM_PORT_EN_IND",
#if RU_INCLUDE_DESC
	"",
	"bit per port indicating that the port is enabled\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_EN_IND_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_EN_IND_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS1_PM_PORT_EN_IND_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_REGS_PM_STATUS1_FIELDS[] =
{
	&PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_CMIC_LINK_STATUS_FIELD,
	&PMA10_PM_REGS_PM_STATUS1_PM_PORT_TO_IP_LINK_STATUS_FIELD,
	&PMA10_PM_REGS_PM_STATUS1_PM_PORT_EN_IND_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_REGS_PM_STATUS1 *****/
const ru_reg_rec PMA10_PM_REGS_PM_STATUS1_REG =
{
	"PM_STATUS1",
#if RU_INCLUDE_DESC
	"PM_STATUS1 Register",
	"Port Macro Status1\n",
#endif
	32,
	{ PMA10_PM_REGS_PM_STATUS1_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	99,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	3,
	PMA10_PM_REGS_PM_STATUS1_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_REGS_PM_STATUS2, TYPE: Type_PMA_PM_REG_PM_STATUS2
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_RX_LINK_INTERRUPTION *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS2_PM_RX_LINK_INTERRUPTION_FIELD =
{
	"PM_RX_LINK_INTERRUPTION",
#if RU_INCLUDE_DESC
	"",
	"Indicates the per port link interruption status in the receive direction.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_LINK_INTERRUPTION_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_LINK_INTERRUPTION_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_LINK_INTERRUPTION_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_RX_LOCAL_FAULT *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS2_PM_RX_LOCAL_FAULT_FIELD =
{
	"PM_RX_LOCAL_FAULT",
#if RU_INCLUDE_DESC
	"",
	"Indicates the local fault status in the receive direction.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_LOCAL_FAULT_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_LOCAL_FAULT_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_LOCAL_FAULT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_RX_REMOTE_FAULT *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS2_PM_RX_REMOTE_FAULT_FIELD =
{
	"PM_RX_REMOTE_FAULT",
#if RU_INCLUDE_DESC
	"",
	"Indicates the remote fault status in the receive direction.\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_REMOTE_FAULT_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_REMOTE_FAULT_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS2_PM_RX_REMOTE_FAULT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_1588_NOT_EMPTY *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS2_PM_1588_NOT_EMPTY_FIELD =
{
	"PM_1588_NOT_EMPTY",
#if RU_INCLUDE_DESC
	"",
	"Indicates the 1588 fifo empty status\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS2_PM_1588_NOT_EMPTY_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS2_PM_1588_NOT_EMPTY_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS2_PM_1588_NOT_EMPTY_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_EEE_LPI_DETECT *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS2_PM_EEE_LPI_DETECT_FIELD =
{
	"PM_EEE_LPI_DETECT",
#if RU_INCLUDE_DESC
	"",
	"Indicates the EEE LPI was detected\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS2_PM_EEE_LPI_DETECT_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS2_PM_EEE_LPI_DETECT_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS2_PM_EEE_LPI_DETECT_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_REGS_PM_STATUS2_FIELDS[] =
{
	&PMA10_PM_REGS_PM_STATUS2_PM_RX_LINK_INTERRUPTION_FIELD,
	&PMA10_PM_REGS_PM_STATUS2_PM_RX_LOCAL_FAULT_FIELD,
	&PMA10_PM_REGS_PM_STATUS2_PM_RX_REMOTE_FAULT_FIELD,
	&PMA10_PM_REGS_PM_STATUS2_PM_1588_NOT_EMPTY_FIELD,
	&PMA10_PM_REGS_PM_STATUS2_PM_EEE_LPI_DETECT_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_REGS_PM_STATUS2 *****/
const ru_reg_rec PMA10_PM_REGS_PM_STATUS2_REG =
{
	"PM_STATUS2",
#if RU_INCLUDE_DESC
	"PM_STATUS2 Register",
	"Port Macro Status2\n",
#endif
	32,
	{ PMA10_PM_REGS_PM_STATUS2_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	100,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	5,
	PMA10_PM_REGS_PM_STATUS2_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_REGS_PM_STATUS3, TYPE: Type_PMA_PM_REG_PM_STATUS3
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: RS0 *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS3_RS0_FIELD =
{
	"RS0",
#if RU_INCLUDE_DESC
	"",
	"lane 0 resolved speed\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS3_RS0_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS3_RS0_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS3_RS0_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RS1 *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS3_RS1_FIELD =
{
	"RS1",
#if RU_INCLUDE_DESC
	"",
	"lane 1 resolved speed\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS3_RS1_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS3_RS1_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS3_RS1_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RS2 *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS3_RS2_FIELD =
{
	"RS2",
#if RU_INCLUDE_DESC
	"",
	"lane 2 resolved speed\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS3_RS2_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS3_RS2_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS3_RS2_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: RS3 *****/
const ru_field_rec PMA10_PM_REGS_PM_STATUS3_RS3_FIELD =
{
	"RS3",
#if RU_INCLUDE_DESC
	"",
	"lane 3 resolved speed\n",
#endif
	{ PMA10_PM_REGS_PM_STATUS3_RS3_FIELD_MASK },
	{ PMA10_PM_REGS_PM_STATUS3_RS3_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_STATUS3_RS3_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_REGS_PM_STATUS3_FIELDS[] =
{
	&PMA10_PM_REGS_PM_STATUS3_RS0_FIELD,
	&PMA10_PM_REGS_PM_STATUS3_RS1_FIELD,
	&PMA10_PM_REGS_PM_STATUS3_RS2_FIELD,
	&PMA10_PM_REGS_PM_STATUS3_RS3_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_REGS_PM_STATUS3 *****/
const ru_reg_rec PMA10_PM_REGS_PM_STATUS3_REG =
{
	"PM_STATUS3",
#if RU_INCLUDE_DESC
	"PM_STATUS3 Register",
	"Port Macro Status4\n",
#endif
	32,
	{ PMA10_PM_REGS_PM_STATUS3_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	101,
#if RU_INCLUDE_ACCESS
	ru_access_read,
#endif
#if RU_INCLUDE_FIELD_DB
	4,
	PMA10_PM_REGS_PM_STATUS3_FIELDS,
#endif
};

/******************************************************************************
 * Register: NAME: PMA10_PM_REGS_PM_RESET, TYPE: Type_PMA_PM_REG_PM_RESET
 ******************************************************************************/

#if RU_INCLUDE_FIELD_DB
/***** Field: PM_CORE_RST_N *****/
const ru_field_rec PMA10_PM_REGS_PM_RESET_PM_CORE_RST_N_FIELD =
{
	"PM_CORE_RST_N",
#if RU_INCLUDE_DESC
	"",
	"Set 0 to reset the entire Ethernet Port Macro core.\nSet 1 to release the reset for the entire Ethernet Port Macro core.\nThis RDB register is connected to the Active Low Hard reset core_rst_l of the Port Macro.\nIt will reset all PM registers and logics including TSCBH, CDMAC and port logic. SBUS and LED cannot work during the reset\n",
#endif
	{ PMA10_PM_REGS_PM_RESET_PM_CORE_RST_N_FIELD_MASK },
	{ PMA10_PM_REGS_PM_RESET_PM_CORE_RST_N_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_RESET_PM_CORE_RST_N_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
/***** Field: PMA_SBUS_RST *****/
const ru_field_rec PMA10_PM_REGS_PM_RESET_PMA_SBUS_RST_FIELD =
{
	"PMA_SBUS_RST",
#if RU_INCLUDE_DESC
	"",
	"Set 1 to reset the PMA RBUS2SBUS interface. This will reset the PM_SBUS registers in the PMA space and its logic. Use in case of an SBUS interface lock-up. This will not reset the side of the interface inside the Port Macro. PM_CORE_RST_N will need to be used for that.\nSet 0 to release the reset for the PMA RBUS2SBUS interface.\n",
#endif
	{ PMA10_PM_REGS_PM_RESET_PMA_SBUS_RST_FIELD_MASK },
	{ PMA10_PM_REGS_PM_RESET_PMA_SBUS_RST_FIELD_WIDTH },
	{ PMA10_PM_REGS_PM_RESET_PMA_SBUS_RST_FIELD_SHIFT },
	0,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
};
#endif

#if RU_INCLUDE_FIELD_DB
static const ru_field_rec *PMA10_PM_REGS_PM_RESET_FIELDS[] =
{
	&PMA10_PM_REGS_PM_RESET_PM_CORE_RST_N_FIELD,
	&PMA10_PM_REGS_PM_RESET_PMA_SBUS_RST_FIELD,
};
#endif /* RU_INCLUDE_FIELD_DB */

/***** Register struct: PMA10_PM_REGS_PM_RESET *****/
const ru_reg_rec PMA10_PM_REGS_PM_RESET_REG =
{
	"PM_RESET",
#if RU_INCLUDE_DESC
	"PM_RESET Register",
	"Port Macro reset register\n",
#endif
	32,
	{ PMA10_PM_REGS_PM_RESET_REG_OFFSET },
	{ 0, 0 },
	{ 0, 0 },
	102,
#if RU_INCLUDE_ACCESS
	ru_access_rw,
#endif
#if RU_INCLUDE_FIELD_DB
	2,
	PMA10_PM_REGS_PM_RESET_FIELDS,
#endif
};

unsigned long PMA10_PM_REGS_ADDRS[] =
{
	0x80880400,
};

static const ru_reg_rec *PMA10_PM_REGS_REGS[] =
{
	&PMA10_PM_REGS_PM_CONFIG1_REG,
	&PMA10_PM_REGS_PM_PM_SYNCE_SEL_REG,
	&PMA10_PM_REGS_PM_STATUS0_REG,
	&PMA10_PM_REGS_PM_STATUS1_REG,
	&PMA10_PM_REGS_PM_STATUS2_REG,
	&PMA10_PM_REGS_PM_STATUS3_REG,
	&PMA10_PM_REGS_PM_RESET_REG,
};

const ru_block_rec PMA10_PM_REGS_BLOCK =
{
	"PMA10_PM_REGS",
	{ 0x00000038 },
	PMA10_PM_REGS_ADDRS,
	1,
	7,
	PMA10_PM_REGS_REGS,
};
