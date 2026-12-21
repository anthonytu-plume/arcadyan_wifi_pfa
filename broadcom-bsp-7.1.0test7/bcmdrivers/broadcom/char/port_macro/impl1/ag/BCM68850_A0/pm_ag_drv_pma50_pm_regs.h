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

#ifndef _PM_AG_DRV_PMA50_PM_REGS_H_
#define _PM_AG_DRV_PMA50_PM_REGS_H_

#include <ru.h>

typedef struct
{
	uint8_t pll0_refin_en;
	uint8_t pll0_refout_en;
	uint8_t pll1_refin_en;
	uint8_t pll1_refout_en;
	uint8_t pmd_pll0_en_ext_cml_refclk_in;
	uint8_t pmd_pll0_en_ext_cml_refclk_out;
	uint8_t pmd_pll0_en_ext_cmos_refclk_in;
	uint8_t pmd_pll1_en_ext_cml_refclk_in;
	uint8_t pmd_pll1_en_ext_cml_refclk_out;
	uint8_t pmd_pll1_en_ext_cmos_refclk_in;
	uint8_t pmd_pll0_refclk_div2;
	uint8_t pmd_pll0_refclk_div4;
	uint8_t pmd_pll1_refclk_div2;
	uint8_t pmd_pll1_refclk_div4;
} pma50_pm_regs_pm_config2;


/**********************************************************************************************************************
 * drvh:
 * 		assume High Voltage Driver (HVD) mode and TVDD1P2 supply is at 1.2V.  This is required for both functional and
 * 		scan modes, i.e. during LBIST and burn-in. Set to 1 if TVDD1P2 supply is at 0.8V.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_regs_pm_config1_set(uint8_t instance, uint8_t drvh);
int pm_ag_drv_pma50_pm_regs_pm_config1_get(uint8_t instance, uint8_t *drvh);

/**********************************************************************************************************************
 * pll0_refin_en:
 * 		PLL0 is a receiving core for reference clock. It takes its reference clock from the global reference clock
 * 		channel.
 * pll0_refout_en:
 * 		Enables the reference clock buffer that delivers a copy of pad_i_refclkp0/n0, reference clock from the global
 * 		channel, or a clock of (/40, /80, /160, or /320) from the RTL divider.
 * pll1_refin_en:
 * 		PLL1 is a receiving core for reference clock. It takes its reference clock from the global reference clock channel
 * pll1_refout_en:
 * 		Enables the reference clock buffer that delivers a copy of pad_i_refclkp0/n0, reference clock from the global
 * 		channel, or a clock of (/40, /80, /160, or /320) from the RTL divider. pll1_refout_en has no effect as the TCSBH
 * 		pll1_refout is not connected in PM8x50.
 * pmd_pll0_en_ext_cml_refclk_in:
 * 		Enable external CML refclk input buffer. 0:disable, 1: enable. NOT AVAILABLE in Redwood.
 * pmd_pll0_en_ext_cml_refclk_out:
 * 		Enable external CML refclk output buffer. 0:disable, 1: enable.
 * pmd_pll0_en_ext_cmos_refclk_in:
 * 		Enable external CMOS refclk input buffer: 0: disable, 1: enable.  NOT AVAILABLE in Redwood.
 * pmd_pll1_en_ext_cml_refclk_in:
 * 		Enable external CML refclk input buffer. 0:disable, 1: enable.  NOT AVAILABLE in Redwood.
 * pmd_pll1_en_ext_cml_refclk_out:
 * 		Enable external CML refclk output buffer. 0:disable, 1: enable.
 * pmd_pll1_en_ext_cmos_refclk_in:
 * 		Enable external CMOS refclk input buffer: 0: disable, 1: enable. NOT AVAILABLE in Redwood.
 * pmd_pll0_refclk_div2:
 * 		Enable divide by 2 on pll0_refclk input
 * pmd_pll0_refclk_div4:
 * 		Enable divide by 4 on pll0_refclk input
 * pmd_pll1_refclk_div2:
 * 		Enable divide by 2 on pll0_refclk input
 * pmd_pll1_refclk_div4:
 * 		Enable divide by 4 on pll0_refclk input
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_regs_pm_config2_set(uint8_t instance, const pma50_pm_regs_pm_config2 *pm_config2);
int pm_ag_drv_pma50_pm_regs_pm_config2_get(uint8_t instance, pma50_pm_regs_pm_config2 *pm_config2);

/**********************************************************************************************************************
 * pm_synce_0_sel:
 * 		Selects which clock drives the PMA50 synce0 outputs (clock and clk_vld).
 * 		The tx_clks are strictly for clock observe.  They are added to the synce_clk mux just to reduce top level clock
 * 		routes.  Connected to the PM per-lane TX clock. This is the transmit data clock used in PMD core
 * 		4'd0  : o_synce0_clk = pm8x50_synce_clk[0];
 * 		4'd1  : o_synce0_clk = pm8x50_synce_clk[1];
 * 		4'd2  : o_synce0_clk = pm8x50_synce_clk[2];
 * 		4'd3  : o_synce0_clk = pm8x50_synce_clk[3];
 * 		4'd4  : o_synce0_clk = pm8x50_xpmd_tclk20[0];
 * 		4'd5  : o_synce0_clk = pm8x50_xpmd_tclk20[1];
 * 		4'd6  : o_synce0_clk = pm8x50_xpmd_tclk20[2];
 * 		4'd7  : o_synce0_clk = pm8x50_xpmd_tclk20[3];
 * 		
 * 		4'd4 , 4'd0  : o_synce0_clk_vld = pm8x50_synce_clk_vld[0];
 * 		4'd5 , 4'd1  : o_synce0_clk_vld = pm8x50_synce_clk_vld[1];
 * 		4'd6 , 4'd2  : o_synce0_clk_vld = pm8x50_synce_clk_vld[2];
 * 		4'd7 , 4'd3  : o_synce0_clk_vld = pm8x50_synce_clk_vld[3];
 * pm_synce_1_sel:
 * 		Selects which clock drives the PMA50 synce1 outputs (clock and clk_vld).
 * 		The tx_clks are strictly for clock observe.  They are added to the synce_clk mux just to reduce top level clock
 * 		routes.  Connected to the PM per-lane TX clock. This is the transmit data clock used in PMD core
 * 		4'd0  : o_synce1_clk = pm8x50_synce_clk[0];
 * 		4'd1  : o_synce1_clk = pm8x50_synce_clk[1];
 * 		4'd2  : o_synce1_clk = pm8x50_synce_clk[2];
 * 		4'd3  : o_synce1_clk = pm8x50_synce_clk[3];
 * 		4'd4  : o_synce1_clk = pm8x50_xpmc_tclk20[0];
 * 		4'd5  : o_synce1_clk = pm8x50_xpmc_tclk20[1];
 * 		4'd6  : o_synce1_clk = pm8x50_xpmc_tclk20[2];
 * 		4'd7  : o_synce1_clk = pm8x50_xpmc_tclk20[3];
 * 		
 * 		4'd4 , 4'd0  : o_synce1_clk_vld = pm8x50_synce_clk_vld[0];
 * 		4'd5 , 4'd1  : o_synce1_clk_vld = pm8x50_synce_clk_vld[1];
 * 		4'd6 , 4'd2  : o_synce1_clk_vld = pm8x50_synce_clk_vld[2];
 * 		4'd7 , 4'd3  : o_synce1_clk_vld = pm8x50_synce_clk_vld[3];
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_regs_pm_pm_synce_sel_set(uint8_t instance, uint8_t pm_synce_0_sel, uint8_t pm_synce_1_sel);
int pm_ag_drv_pma50_pm_regs_pm_pm_synce_sel_get(uint8_t instance, uint8_t *pm_synce_0_sel, uint8_t *pm_synce_1_sel);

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
int pm_ag_drv_pma50_pm_regs_pm_status0_get(uint8_t instance, uint8_t *pm_lane_0_status, uint8_t *pm_lane_1_status, uint8_t *pm_lane_2_status, uint8_t *pm_lane_3_status);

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
int pm_ag_drv_pma50_pm_regs_pm_status1_get(uint8_t instance, uint8_t *pm_port_to_cmic_link_status, uint8_t *pm_port_to_ip_link_status, uint8_t *pm_port_en_ind);

/**********************************************************************************************************************
 * pm_rx_link_interruption:
 * 		Indicates the per port link interruption status in the receive direction.
 * pm_rx_local_fault:
 * 		Indicates the local fault status in the receive direction.
 * pm_rx_remote_fault:
 * 		Indicates the remote fault status in the receive direction.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_regs_pm_status2_get(uint8_t instance, uint8_t *pm_rx_link_interruption, uint8_t *pm_rx_local_fault, uint8_t *pm_rx_remote_fault);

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
int pm_ag_drv_pma50_pm_regs_pm_status3_get(uint8_t instance, uint8_t *rs0, uint8_t *rs1, uint8_t *rs2, uint8_t *rs3);

/**********************************************************************************************************************
 * pm_core_rst_n:
 * 		Set 0 to reset the entire Ethernet Port Macro core.
 * 		Set 1 to release the reset for the entire Ethernet Port Macro core.
 * 		This RDB register is connected to the Active Low Hard reset core_rst_l of the Port Macro.
 * 		It will reset all PM registers and logics including TSCBH, CDMAC and port logic. SBUS and LED cannot work during
 * 		the reset
 * pma_sbus_rst_n:
 * 		Set 0 to reset the PMA RBUS2SBUS interface. This will reset the PM_SBUS registers in the PMA space and its logic.
 * 		Use in case of an SBUS interface lock-up. This will not reset the side of the interface inside the Port Macro.
 * 		PM_CORE_RST_N will need to be used for that.
 * 		Set 1 to release the reset for the PMA RBUS2SBUS interface.
 **********************************************************************************************************************/
int pm_ag_drv_pma50_pm_regs_pm_reset_set(uint8_t instance, uint8_t pm_core_rst_n, uint8_t pma_sbus_rst_n);
int pm_ag_drv_pma50_pm_regs_pm_reset_get(uint8_t instance, uint8_t *pm_core_rst_n, uint8_t *pma_sbus_rst_n);

#endif
