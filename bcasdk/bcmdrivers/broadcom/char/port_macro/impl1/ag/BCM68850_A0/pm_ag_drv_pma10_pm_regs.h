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

#ifndef _PM_AG_DRV_PMA10_PM_REGS_H_
#define _PM_AG_DRV_PMA10_PM_REGS_H_

#include <ru.h>

typedef struct
{
	uint8_t eee_pwrdn;
	uint8_t prtad_strap_dest;
	uint8_t phyaddr_ovrd;
	uint8_t refsel;
	uint8_t pmd_refclk_term_sel;
	uint8_t lpi;
} pma10_pm_regs_pm_config1;

typedef struct
{
	uint8_t pm_rx_link_interruption;
	uint8_t pm_rx_local_fault;
	uint8_t pm_rx_remote_fault;
	uint8_t pm_1588_not_empty;
	uint8_t pm_eee_lpi_detect;
} pma10_pm_regs_pm_status2;


/**********************************************************************************************************************
 * eee_pwrdn:
 * 		eee_powerdown_en
 * prtad_strap_dest:
 * 		PM4x10 serdes Port Address.
 * 		
 * phyaddr_ovrd:
 * 		phy address override.
 * 		By default, the PMA output  o_pm_prtad_strap_dest is determined by the input i_phy_addr.
 * 		If the override bit is set, then the output will be determined by the PRTAD_STRAP_DEST of this register.
 * refsel:
 * 		This register is connected to the PM4x10 i_refsel[2:0].
 * 		000 Internal REFCLK CML XTAL (i_pll_refclk_intp/n)
 * 		001 XTAL (Refclock is provided by pad_i_refclkp/n)
 * 		010 XTAL bypass/External REFCLK (Refclock is provided by host chip externally at pad_i_refclkp/n)
 * 		011 XTAL bypass/External REFCLK with 100 ohm termination (Refclock is provided by host chip externally at
 * 		pad_i_refclkp/n. There is no input resistor termination).
 * 		100 Reserved/No output REFCLK from o_pll_cmos_refclk.
 * 		101 LC internal reference (i_lcrefn/p) NOT AVAILABLE IN REDWOOD.
 * pmd_refclk_term_sel:
 * 		This register is connected to the PM4x10 i_pmd_refclk_term_sel[1:0].
 * lpi:
 * 		ext_lpi_indicate to the relevant PHY, per port.
 **********************************************************************************************************************/
int pm_ag_drv_pma10_pm_regs_pm_config1_set(uint8_t instance, const pma10_pm_regs_pm_config1 *pm_config1);
int pm_ag_drv_pma10_pm_regs_pm_config1_get(uint8_t instance, pma10_pm_regs_pm_config1 *pm_config1);

/**********************************************************************************************************************
 * pm_synce_0_sel:
 * 		Selects which clock drives the PMA10 synce0 outputs (clock and clk_vld).
 * 		The tx_clks are strictly for clock observe.  They are added to the synce_clk mux just to reduce top level clock
 * 		routes.
 * 		4'd0  : o_synce0_clk = pm4x10_synce_clk[0];
 * 		4'd1  : o_synce0_clk = pm4x10_synce_clk[1];
 * 		4'd2  : o_synce0_clk = pm4x10_synce_clk[2];
 * 		4'd3  : o_synce0_clk = pm4x10_synce_clk[3];
 * 		4'd4  : o_synce0_clk = '0;
 * 		4'd5  : o_synce0_clk = '0;
 * 		4'd6  : o_synce0_clk = '0;
 * 		4'd7  : o_synce0_clk = '0;
 * 		4'd4, 4'd0  : o_synce0_clk_vld = pm4x10_synce_clk_vld[0];
 * 		4'd5, 4'd1  : o_synce0_clk_vld = pm4x10_synce_clk_vld[1];
 * 		4'd6, 4'd2  : o_synce0_clk_vld = pm4x10_synce_clk_vld[2];
 * 		4'd7, 4'd3  : o_synce0_clk_vld = pm4x10_synce_clk_vld[3];
 * pm_synce_1_sel:
 * 		Selects which clock drives the PMA10 synce1 outputs (clock and clk_vld).
 * 		The tx_clks are strictly for clock observe.  They are added to the synce_clk mux just to reduce top level clock
 * 		routes.
 * 		4'd0  : o_synce0_clk = pm4x10_synce_clk[0];
 * 		4'd0  : o_synce1_clk = pm4x10_synce_clk[0];
 * 		4'd1  : o_synce1_clk = pm4x10_synce_clk[1];
 * 		4'd2  : o_synce1_clk = pm4x10_synce_clk[2];
 * 		4'd3  : o_synce1_clk = pm4x10_synce_clk[3];
 * 		4'd4  : o_synce1_clk = '0;
 * 		4'd5  : o_synce1_clk = '0;
 * 		4'd6  : o_synce1_clk = '0;
 * 		4'd7  : o_synce1_clk = '0;
 * 		4'd4, 4'd0  : o_synce1_clk_vld = pm4x10_synce_clk_vld[0];
 * 		4'd5, 4'd1  : o_synce1_clk_vld = pm4x10_synce_clk_vld[1];
 * 		4'd6, 4'd2  : o_synce1_clk_vld = pm4x10_synce_clk_vld[2];
 * 		4'd7, 4'd3  : o_synce1_clk_vld = pm4x10_synce_clk_vld[3];
 **********************************************************************************************************************/
int pm_ag_drv_pma10_pm_regs_pm_pm_synce_sel_set(uint8_t instance, uint8_t pm_synce_0_sel, uint8_t pm_synce_1_sel);
int pm_ag_drv_pma10_pm_regs_pm_pm_synce_sel_get(uint8_t instance, uint8_t *pm_synce_0_sel, uint8_t *pm_synce_1_sel);

/**********************************************************************************************************************
 * pm_lane_0_status:
 * 		Per Port -
 * 		2: CDR_LOCK
 * 		1: Signal_OK - this is a filtered version of los signal input.
 * 		0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer
 * 		to indicate link up/down.
 * pm_lane_1_status:
 * 		Per Port -
 * 		2: CDR_LOCK
 * 		1: Signal_OK - this is a filtered version of los signal input.
 * 		0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer
 * 		to indicate link up/down.
 * pm_lane_2_status:
 * 		Per Port -
 * 		2: CDR_LOCK
 * 		1: Signal_OK - this is a filtered version of los signal input.
 * 		0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer
 * 		to indicate link up/down.
 * pm_lane_3_status:
 * 		Per Port -
 * 		2: CDR_LOCK
 * 		1: Signal_OK - this is a filtered version of los signal input.
 * 		0: Link Status - this signal indicate the status of the port. This indication is output by the relevant Phy layer
 * 		to indicate link up/down.
 **********************************************************************************************************************/
int pm_ag_drv_pma10_pm_regs_pm_status0_get(uint8_t instance, uint8_t *pm_lane_0_status, uint8_t *pm_lane_1_status, uint8_t *pm_lane_2_status, uint8_t *pm_lane_3_status);

/**********************************************************************************************************************
 * pm_port_to_cmic_link_status:
 * 		This signal indicates the link status of each subport.
 * 		It is received on the RX interface. If the port is disabled, this signal is always 1.
 * 		
 * pm_port_to_ip_link_status:
 * 		This signal indicates the link status of each subport.
 * pm_port_en_ind:
 * 		bit per port indicating that the port is enabled
 **********************************************************************************************************************/
int pm_ag_drv_pma10_pm_regs_pm_status1_get(uint8_t instance, uint8_t *pm_port_to_cmic_link_status, uint8_t *pm_port_to_ip_link_status, uint8_t *pm_port_en_ind);

/**********************************************************************************************************************
 * pm_rx_link_interruption:
 * 		Indicates the per port link interruption status in the receive direction.
 * pm_rx_local_fault:
 * 		Indicates the local fault status in the receive direction.
 * pm_rx_remote_fault:
 * 		Indicates the remote fault status in the receive direction.
 * pm_1588_not_empty:
 * 		Indicates the 1588 fifo empty status
 * pm_eee_lpi_detect:
 * 		Indicates the EEE LPI was detected
 **********************************************************************************************************************/
int pm_ag_drv_pma10_pm_regs_pm_status2_get(uint8_t instance, pma10_pm_regs_pm_status2 *pm_status2);

/**********************************************************************************************************************
 * rs0:
 * 		lane 0 resolved speed
 * rs1:
 * 		lane 1 resolved speed
 * rs2:
 * 		lane 2 resolved speed
 * rs3:
 * 		lane 3 resolved speed
 **********************************************************************************************************************/
int pm_ag_drv_pma10_pm_regs_pm_status3_get(uint8_t instance, uint8_t *rs0, uint8_t *rs1, uint8_t *rs2, uint8_t *rs3);

/**********************************************************************************************************************
 * pm_core_rst_n:
 * 		Set 0 to reset the entire Ethernet Port Macro core.
 * 		Set 1 to release the reset for the entire Ethernet Port Macro core.
 * 		This RDB register is connected to the Active Low Hard reset core_rst_l of the Port Macro.
 * 		It will reset all PM registers and logics including TSCBH, CDMAC and port logic. SBUS and LED cannot work during
 * 		the reset
 * pma_sbus_rst:
 * 		Set 1 to reset the PMA RBUS2SBUS interface. This will reset the PM_SBUS registers in the PMA space and its logic.
 * 		Use in case of an SBUS interface lock-up. This will not reset the side of the interface inside the Port Macro.
 * 		PM_CORE_RST_N will need to be used for that.
 * 		Set 0 to release the reset for the PMA RBUS2SBUS interface.
 **********************************************************************************************************************/
int pm_ag_drv_pma10_pm_regs_pm_reset_set(uint8_t instance, uint8_t pm_core_rst_n, uint8_t pma_sbus_rst);
int pm_ag_drv_pma10_pm_regs_pm_reset_get(uint8_t instance, uint8_t *pm_core_rst_n, uint8_t *pma_sbus_rst);

#endif
