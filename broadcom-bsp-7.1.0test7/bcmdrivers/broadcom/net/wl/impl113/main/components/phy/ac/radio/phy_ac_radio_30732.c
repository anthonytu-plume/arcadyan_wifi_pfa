/*
 * ACPHY RADIO control module implementation
 *
 * Copyright 2026 Broadcom
 *
 * This program is the proprietary software of Broadcom and/or
 * its licensors, and may only be used, duplicated, modified or distributed
 * pursuant to the terms and conditions of a separate, written license
 * agreement executed between you and Broadcom (an "Authorized License").
 * Except as set forth in an Authorized License, Broadcom grants no license
 * (express or implied), right to use, or waiver of any kind with respect to
 * the Software, and Broadcom expressly reserves all rights in and to the
 * Software and all intellectual property rights therein.  IF YOU HAVE NO
 * AUTHORIZED LICENSE, THEN YOU HAVE NO RIGHT TO USE THIS SOFTWARE IN ANY
 * WAY, AND SHOULD IMMEDIATELY NOTIFY BROADCOM AND DISCONTINUE ALL USE OF
 * THE SOFTWARE.
 *
 * Except as expressly set forth in the Authorized License,
 *
 * 1. This program, including its structure, sequence and organization,
 * constitutes the valuable trade secrets of Broadcom, and you shall use
 * all reasonable efforts to protect the confidentiality thereof, and to
 * use this information only in connection with your use of Broadcom
 * integrated circuit products.
 *
 * 2. TO THE MAXIMUM EXTENT PERMITTED BY LAW, THE SOFTWARE IS PROVIDED
 * "AS IS" AND WITH ALL FAULTS AND BROADCOM MAKES NO PROMISES,
 * REPRESENTATIONS OR WARRANTIES, EITHER EXPRESS, IMPLIED, STATUTORY, OR
 * OTHERWISE, WITH RESPECT TO THE SOFTWARE.  BROADCOM SPECIFICALLY
 * DISCLAIMS ANY AND ALL IMPLIED WARRANTIES OF TITLE, MERCHANTABILITY,
 * NONINFRINGEMENT, FITNESS FOR A PARTICULAR PURPOSE, LACK OF VIRUSES,
 * ACCURACY OR COMPLETENESS, QUIET ENJOYMENT, QUIET POSSESSION OR
 * CORRESPONDENCE TO DESCRIPTION. YOU ASSUME THE ENTIRE RISK ARISING
 * OUT OF USE OR PERFORMANCE OF THE SOFTWARE.
 *
 * 3. TO THE MAXIMUM EXTENT PERMITTED BY LAW, IN NO EVENT SHALL
 * BROADCOM OR ITS LICENSORS BE LIABLE FOR (i) CONSEQUENTIAL, INCIDENTAL,
 * SPECIAL, INDIRECT, OR EXEMPLARY DAMAGES WHATSOEVER ARISING OUT OF OR
 * IN ANY WAY RELATING TO YOUR USE OF OR INABILITY TO USE THE SOFTWARE EVEN
 * IF BROADCOM HAS BEEN ADVISED OF THE POSSIBILITY OF SUCH DAMAGES; OR (ii)
 * ANY AMOUNT IN EXCESS OF THE AMOUNT ACTUALLY PAID FOR THE SOFTWARE ITSELF
 * OR U.S. $1, WHICHEVER IS GREATER. THESE LIMITATIONS SHALL APPLY
 * NOTWITHSTANDING ANY FAILURE OF ESSENTIAL PURPOSE OF ANY LIMITED REMEDY.
 *
 *
 * <<Broadcom-WL-IPTag/Proprietary:>>
 *
 * $Id: phy_ac_radio_30732.c 858666 2025-07-17 20:37:00Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <bcm_math.h>
#include "phy_type_radio.h"
#include <phy_ac.h>
#include <phy_ac_info.h>
#include <phy_ac_radio_30732.h>
#include <phy_ac_misc.h>
#include <phy_ac_tbl.h>
#include <phy_papdcal.h>
#include <phy_type_papdcal.h>
#include <phy_tpc.h>
#include <phy_utils_reg.h>
#include <wlc_phytbl_ac.h>
#include <wlc_radioreg_30732.h>
#include <wlc_phyreg_ac.h>
#include <sbchipc.h>
#include <hndpmu.h>
#include "wlc_phytbl_30732.h"
#include "phy_ac_tpc.h"
#include "phy_ac_vcocal.h"
#include "bcmutils.h"
/* #include "phy_ac_pllconfig_30732.h" */
#include "phy_utils_var.h"
#include "phy_rstr.h"
#include <phy_stf.h>
#include <wlc_phy_shim.h>
#include "phy_ac_phy_ac_cg_mem_ctrl.h"

#ifdef ATE_BUILD
#include <wl_ate.h>
#endif
#include <phy_dbg.h>

#include <phy_rstr.h>
#include <bcmdevs.h>

#ifndef ALL_NEW_PHY_MOD
/* < TODO: all these are going away... */
#include <wlc_phy_int.h>
#include <wlc_phy_hal.h>
/* TODO: all these are going away... > */
#endif

#include <phy_ac_info.h>
#include <bcmotp.h>

/* local functions */
static void wlc_phy_radio30732_afe_list(phy_info_t *pi, chanspec_t chanspec);
static void wlc_phy_radio30732_upd_band_related_reg(phy_info_t *pi, chanspec_t chanspec);
static void wlc_phy_radio30732_pll_tune_11be(phy_info_t *pi,
	const chan_info_radio30732_pll_tune_t *pll_tune);

#ifdef ATE_BUILD
static void wlc_phy_radio30732_gpaio_sel_tp_by_num(phy_info_t *pi, uint8 tpnum);
#endif /* ATE_BUILD */

#define MAX_30732_RCCAL_WAITLOOPS 100

/* macro for loading 30732 tuning table */
#define LOAD_RF_TUNING_REG_30732(regnm, fldnm)	\
	do { \
		MOD_RADIO_REG_30732(pi, regnm, 0, fldnm, RADIO_TUNING_REGS(RF, 0, regnm, fldnm)); \
		MOD_RADIO_REG_30732(pi, regnm, 1, fldnm, RADIO_TUNING_REGS(RF, 1, regnm, fldnm)); \
	} while(0)

/* /\* Work-arounds *\/ */
/* static void wlc_phy_radio30732_wars(phy_info_t *pi) */
/* { */
/* 	// Nothing yet. */
/* } */

void wlc_phy_radio30732_readovr_state(phy_info_t *pi, uint8 mode)
{
	/* proc 30732_readovr_state */
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	FOREACH_CORE(pi, core) {
		ri->RF_readoverrides[core] = READ_RADIO_REG_30732(pi, READOVERRIDES, core);
	}
	/* BCM6712 has only PLL0 (no DFS PLL1) */
	ri->RFP_readoverrides[0] = READ_RADIO_PLLREG_30732(pi, READOVERRIDES, 0);

	FOREACH_CORE(pi, core) {
		WRITE_RADIO_REG_30732(pi, READOVERRIDES, core, mode);
	}
	WRITE_RADIO_PLLREG_30732(pi, READOVERRIDES, 0, mode);
}

void wlc_phy_radio30732_readovr_restore(phy_info_t *pi)
{
	/* proc 30732_readovr_restore */
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	FOREACH_CORE(pi, core) {
		WRITE_RADIO_REG_30732(pi, READOVERRIDES, core, ri->RF_readoverrides[core]);
	}
	/* BCM6712 has only PLL0 (no DFS PLL1) */
	WRITE_RADIO_PLLREG_30732(pi, READOVERRIDES, 0, ri->RFP_readoverrides[0]);
}

void wlc_phy_radio30732_abuck_code_cal(phy_info_t *pi)
{
	/* default abuck code at 1.0V, code 0xd. To be changed from srom/nvram */
	if (pi->u.pi_acphy->sromi->srom_abuck_volt_5g == 0xff) {
		MOD_RADIO_REG_30732(pi, LDO_1, 0, wlpmu_VrefBB_i_abuck_code, 0xd);
	} else {
		MOD_RADIO_REG_30732(pi, LDO_1, 0, wlpmu_VrefBB_i_abuck_code,
			pi->u.pi_acphy->sromi->srom_abuck_volt_5g & 0xF);
	}
}

void wlc_phy_radio30732_dtx_reset(phy_info_t *pi)
{
	/* proc 30732_dtx_reset */
	uint8 core;
	uint8 DTX_resetSeq_mode = 0; // 0: planA, 1: planB

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (DTX_resetSeq_mode == 0) {
		PHY_INFORM(("Default DTX reset mode0:"));
		PHY_INFORM(("planA, reset will be done post PLL lock\n"));

		/* Below 3 registers are redundant if corresponding OVRs are enabled */
		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30732(pi, DTX_CLK_OP_OVR, core, ovr_use_txrf_rstb, 0x1);
			MOD_RADIO_REG_30732(pi, DTX_CLK_OP_OVR, core, ovr_use_txrf_valid, 0x1);
			MOD_RADIO_REG_30732(pi, DTX_CLK_OP_OVR, core, ovr_use_txrf_clk_op, 0x1);
		}

		/* planA: keep gn/gp same between Tx and Rx. Use OVR */
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_2, 0, ovr_progx_gp_c0, 0x1);
		MOD_RADIO_REG_30732(pi, DTX5G_16_C0, 0, progx_gp_c0, 0x3);
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_2, 0, ovr_progx_gp_q_c0, 0x1);
		MOD_RADIO_REG_30732(pi, DTX5G_27_C0, 0, progx_gp_q_c0, 0x3);
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_3, 1, ovr_progx_gp_c1, 0x1);
		MOD_RADIO_REG_30732(pi, DTX5G_16_C1, 1, progx_gp_c1, 0xb);
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_3, 1, ovr_progx_gp_q_c1, 0x1);
		MOD_RADIO_REG_30732(pi, DTX5G_27_C1, 1, progx_gp_q_c1, 0xb);

		FOREACH_CORE(pi, core) {
			RADIO_REG_LIST_START
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_dtx5g_clk_op_en, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_fcby2_clken, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_rstb, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_dtx5g_inputValid, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_23, core,
					dtx5g_inputValid_ovr_en, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_23, core,
					dtx5g_inputValid_ovr_val, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_20, core,
					bias_ocasc_diffamp_en, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_21, core,
					dtx5g_clk_op_en, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_21, core,
					fcby2_clken, 0x1)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_21, core,
					rstb, 0x0)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_23, core,
					dtx5g_inputValid, 0x0)
			RADIO_REG_LIST_EXECUTE(pi, core);
		}
		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, logen5g_sync, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_1, 0, ovr_logen5g_sync, 0x1);

		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30732(pi, DTX5G_21, core, dtx5g_clk_op_en, 0x0);
			MOD_RADIO_REG_30732(pi, DTX5G_21, core, rstb, 0x0);
			MOD_RADIO_REG_30732(pi, DTX5G_21, core, fcby2_clken, 0x0);
		}

		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, logen5g_sync, 0x0);

		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30732(pi, DTX5G_21, core, dtx5g_clk_op_en, 0x1);
			MOD_RADIO_REG_30732(pi, DTX5G_21, core, fcby2_clken, 0x1);
			MOD_RADIO_REG_30732(pi, DTX5G_21, core, rstb, 0x1);
		}

		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, logen5g_sync, 0x1);

		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30732(pi, DTX5G_23, core, dtx5g_inputValid, 0x1);
		}
	} else {
		PHY_INFORM(("DTX reset mode1:"));
		PHY_INFORM(("planB, RFSEQ will do reset during T2R R2T\n"));

		/* Disable txrf_pwrup, enable dtx_digital_clk_op_en/dtx_intf_rst_n */
		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30732(pi, DTX_CLK_OP_OVR, core, ovr_use_txrf_rstb, 0x0);
			MOD_RADIO_REG_30732(pi, DTX_CLK_OP_OVR, core, ovr_use_txrf_valid, 0x0);
			MOD_RADIO_REG_30732(pi, DTX_CLK_OP_OVR, core, ovr_use_txrf_clk_op, 0x0);
		}

		/* For LUT to take effect */
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_2, 0, ovr_progx_gp_c0, 0x0);
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_2, 0, ovr_progx_gp_q_c0, 0x0);
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_3, 1, ovr_progx_gp_c1, 0x0);
		MOD_RADIO_REG_30732(pi, DTX5G_OVR_3, 1, ovr_progx_gp_q_c1, 0x0);

		FOREACH_CORE(pi, core) {
			RADIO_REG_LIST_START
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_dtx5g_clk_op_en, 0x0)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_fcby2_clken, 0x0)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_rstb, 0x0)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_OVR_1, core,
					ovr_dtx5g_inputValid, 0x0)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_23, core,
					dtx5g_inputValid_ovr_en, 0x0)
				MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_23, core,
					dtx5g_inputValid_ovr_val, 0x0)
			RADIO_REG_LIST_EXECUTE(pi, core);
		}
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_1, 0, ovr_logen5g_sync, 0x0);
	}
}

void wlc_phy_radio30732_sel_logen_mode(phy_info_t *pi, uint8 mode)
{
	/* 30732_procs 30732_sel_logen_mode */

	/* mode 0 off */
	/* mode 1 2x2, PLL0 only (both cores) */
	/* mode 2 1+1, PLL0 for Tx core0/core1, BBPLL for Rx core1 (TxIQ cal) */

	uint16 spare;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	ASSERT(mode < 3);
	if (mode == 0) {
		PHY_INFORM(("mode-0 : turning off the repeaters.\n"));
	} else if (mode == 1) {
		PHY_INFORM(("mode-1 : powering up logen 5g for Core0 and Core1.\n"));
	} else if (mode == 2) {
		PHY_INFORM(("mode-2 : powering up logen 5g for Core0/Core1 Tx, "
			"BBPLL for Core1 Rx (TxIQ cal).\n"));
	}

	const uint8 logen5g_pu[3]          = {0, 1, 1};
	const uint8 logen5g_pu_repeater1[3] = {0, 1, 1};
	const uint8 logen5g_pu_repeater0[3] = {0, 1, 1};
	/* selects BBPLL (rather than main PLL5G) as the DFS/cal LO source, TCL
	 * table sel_dfs_lo; bit 2 of the logen5g_ctrl_spare catch-all field
	 */
	const uint8 sel_dfs_lo[3]          = {0, 0, 1};

	MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, logen5g_pu, logen5g_pu[mode]);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, logen5g_pu_repeater0,
		logen5g_pu_repeater0[mode]);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, logen5g_pu_repeater1,
		logen5g_pu_repeater1[mode]);

	spare = READ_RADIO_PLLREGFLD_30732(pi, LO5G_2, 0, logen5g_ctrl_spare);
	if (sel_dfs_lo[mode]) {
		spare |= (1 << 2);
	} else {
		spare &= ~(uint16)(1 << 2);
	}
	MOD_RADIO_PLLREG_30732(pi, LO5G_2, 0, logen5g_ctrl_spare, spare);
}

/* Load additional perferred values after power up */
void wlc_phy_radio30732_upd_prfd_values(phy_info_t *pi)
{
	uint i = 0;
	const radio_20xx_prefregs_t *prefregs_30732_ptr = NULL;
	bool xtal_sharing_enable = FALSE;

	ASSERT(RADIOID(pi->pubpi->radioid) == BCM30732_ID);

	/* Choose the right table to use */
	switch (RADIOREV(pi->pubpi->radiorev)) {
		case 0:
		case 1:
			prefregs_30732_ptr = prefregs_30732_rev1;
			break;
		default:
			PHY_ERROR(("wl%d: %s: Unsupported radio revision %d\n",
			pi->sh->unit, __FUNCTION__, RADIOREV(pi->pubpi->radiorev)));
			ASSERT(FALSE);

	}

	/* check if xtal sharing is enabled by DHD */
	if (phy_utils_read_radioreg(pi, RFP0_30732_XTAL_10(0)) & BIT2) {
		xtal_sharing_enable = TRUE;
	}

	/* Update preferred values */
	while (prefregs_30732_ptr[i].address != 0xffff) {
		if (prefregs_30732_ptr[i].address == RFP0_30732_XTAL_10(0) &&
			xtal_sharing_enable) {
			phy_utils_write_radioreg(pi, RFP0_30732_XTAL_10(0),
				(uint16)prefregs_30732_ptr[i].init | BIT2);
		} else {
			phy_utils_write_radioreg(pi, prefregs_30732_ptr[i].address,
				(uint16)prefregs_30732_ptr[i].init);
		}
		i++;
	}
}

/* TCL proc 30732_xtal_powerupxtal: with ovr=0/xtal strapping, override-enable the
 * xtal reset/startup/bias-reset fields so they can be driven manually; if the board
 * is strapped for "lpo" instead (xtal_strapping == FALSE), the PMU sequencer powers
 * up the xtal at cold start and nothing needs to be done here. ovr=1 (powerup via
 * override) is unimplemented upstream in the TCL reference model as well.
 */
void
wlc_phy_radio30732_xtal_powerupxtal(phy_info_t *pi, bool ovr, bool xtal_strapping)
{
	if (!ovr && xtal_strapping) {
		MOD_RADIO_PLLREG_30732(pi, XTAL_OVR_0, 0, ovr_XTAL_reset_ACL, 0x1);
		MOD_RADIO_PLLREG_30732(pi, XTAL_10, 0, XTAL_reset_ACL, 0x0);

		MOD_RADIO_PLLREG_30732(pi, XTAL_OVR_0, 0, ovr_XTAL_startup_rst_n, 0x1);
		MOD_RADIO_PLLREG_30732(pi, XTAL_10, 0, XTAL_startup_rst_n, 0x1);

		MOD_RADIO_PLLREG_30732(pi, XTAL_OVR_0, 0, ovr_XTAL_en_bias_reset_manual, 0x1);
		MOD_RADIO_PLLREG_30732(pi, XTAL_9, 0, XTAL_en_bias_reset_manual, 0x0);
	}
}

void
wlc_phy_radio30732_minipmu_pwron_seq(phy_info_t *pi)
{
	/* proc 30732_minipmu_pwron_seq */
	uint8 core;
	/* 1. following supplies to be up first: a.Abuck; b.VDDC; c.VDD1P8 */

	/* 2. Power up BGAP */
	MOD_RADIO_REG_30732(pi, MASTER_OVR_0, 0, ovr_wlpmu_i_cntl_en_vcore, 0x1);
	MOD_RADIO_REG_30732(pi, MASTER_0, 0, wlpmu_i_cntl_en_vcore, 0x1);
	MOD_RADIO_REG_30732(pi, BG_6, 0, bgcore_pu, 0x1);
	MOD_RADIO_REG_30732(pi, BG_6, 0, bg_pu_cs_bgcore, 0x1);
	OSL_DELAY(15);
	/* usleep 15 */

	/* 3. Pulse AON reference generator, LDO and bias reset */
	MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_pu, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BG_9, 0, v2i_main_pu, 0x1);
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_sel_bgref,
		0x0); // sets Abuck as reference
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_pu_vrefgen,
		0x1); // Can be turned off after cold start-up
	MOD_RADIO_REG_30732(pi, BG_8, 0, bg_v2i_pu_cs, 0x1);
	MOD_RADIO_REG_30732(pi, BG_8, 0, bg_v2i_pu_mirror, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BG_9, 0, bg_v2i_pu_cs, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BG_9, 0, bg_v2i_pu_mirror, 0x1);
	MOD_RADIO_REG_30732(pi, WLPMU_9, 0, wlpmu_BB_LDO_i_ldo_pu, 0x1);
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_unshortR_LPF, 0x0);
	/* usleep 35 */
	OSL_DELAY(35);
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_unshortR_LPF, 0x1);

	/* 4. Power up BB-LDO, ADC-LDO, RX-LDO and toggle Vrefgen bias reset */
	FOREACH_CORE(pi, core) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, BG_8, core, bg_v2i_pu_cs, 0x1)
			MOD_RADIO_REG_30732_ENTRY(pi, BG_8, core, bg_v2i_pu_mirror, 0x1)
			MOD_RADIO_REG_30732_ENTRY(pi, BG_8, core, v2i_pu, 0x1)
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, core,
				wlpmu_BB_LDO_i_ldo_pu, 0x1)
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, core,
				wlpmu_ADC_LDO_i_ldo_pu, 0x1)
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, core,
				wlpmu_RX5G_RF_ldo_pu, 0x1)
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, core,
				wlpmu_RX5G_RF_ldo_Vref_bias_rst, 0x1)
		RADIO_REG_LIST_EXECUTE(pi, core);
	}
	MOD_RADIO_PLLREG_30732(pi, BG_9, 0, bg_v2i_pu_cs, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BG_9, 0, bg_v2i_pu_mirror, 0x1);

	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_unshortR_LPF, 0x0);
	/* usleep 35 */
	OSL_DELAY(35);
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_unshortR_LPF, 0x1);

	FOREACH_CORE(pi, core) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, core,
				wlpmu_RX5G_RF_ldo_Vref_bias_rst, 0x0)
		RADIO_REG_LIST_EXECUTE(pi, core);
	}
	OSL_DELAY(35);

	/* 5. Check if Vrefgen calibration was previously run (FW Init) */
	OSL_DELAY(10);
}

/* TCL proc 30732_channel & 30732_fc */
static void
wlc_phy_chanspec_radio30732_setup(phy_info_t *pi, chanspec_t chanspec,
	uint8 toggle_logen_reset, int8 rfcore, uint8 logen_mode)
{
	uint8 core;
	const chan_info_radio30732_pll_tune_t *pll_tune = NULL;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	wlc_phy_radio30732_afe_list(pi, chanspec);
	wlc_phy_radio30732_upd_band_related_reg(pi, chanspec);

	/* Get PLL tuning parameters from table */
	if (wlc_phy_radio30732_get_pll_tune(pi, chanspec, &pll_tune) != 0) {
		PHY_ERROR(("wl%d: %s: Failed to get PLL tuning parameters\n",
			pi->sh->unit, __FUNCTION__));
		return;
	}

	/* 30732_pll_config main */
	wlc_phy_radio30732_pll_tune_11be(pi, pll_tune);
	wlc_phy_30732_radio_vcocal_11be(pi);
	wlc_phy_radio30732_dtx_reset(pi);

	/* set DTX upsampling ratio based on phybw */
	FOREACH_CORE(pi, core) {
		MOD_RADIO_REG_30732(pi, DTX5G_15, core, phy2dtx5g_upsampling_ratio,
			CHSPEC_IS160(chanspec) ? 0x0 : 0x2);
	}
}

int
wlc_phy_chan2freq_30732(phy_info_t *pi, chanspec_t chanspec,
		const chan_info_radio30732_pll_t **chan_info)
{
	uint32 index;
	uint32 tbl_len = 0;
	const chan_info_radio30732_pll_t *p_pll_tbl = NULL;
	uint8 channel = CHSPEC_CHANNEL(chanspec);

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	tbl_len = phy_get_chan_pll_tune_tbl_30732(pi, &p_pll_tbl);
	for (index = 0; index < tbl_len && p_pll_tbl[index].channel != channel;
	     index++);
	if (index >= tbl_len) {
		PHY_ERROR(("wl%d: %s: channel %d not found in PLL tune table\n",
			pi->sh->unit, __FUNCTION__, channel));
		if (!PHY_ISSIM_ENAB(pi->sh->sih)) {
			/* Do not assert on QT since we leave the tables empty on purpose */
				ASSERT(index < tbl_len);
		}
		return -1;
	}
	*chan_info = p_pll_tbl + index;
	return p_pll_tbl[index].freq;
}

static void
wlc_phy_radio30732_upd_band_related_reg(phy_info_t *pi, chanspec_t chanspec)
{
	uint8 bwIdx;
	uint16 adc_PHYdiv_rx[4] = {15, 15, 14, 14};
	uint16 adc_PHYdiv_tssi[4] = {15, 15, 15, 15};

	bwIdx = (CHSPEC_IS20(chanspec)) ? 0 :
		(CHSPEC_IS40(chanspec)) ? 1 :
		(CHSPEC_IS80(chanspec)) ? 2 : 3;
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_3, 0, afediv0_PHYdiv, adc_PHYdiv_rx[bwIdx]);
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_TSSI_MODE, 0, afediv_tssi_adc_PHYdiv,
		  adc_PHYdiv_tssi[bwIdx]);
}

void
chanspec_tune_radio_30732(phy_info_t *pi)
{
	uint8 core;
	uint16 bbmult[PHY_CORE_MAX], bbmult_zero = 0;
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;
	pi_ac->radioi->data->dac_mode = pi->dacratemode5g;

	/* adc_cal */
	if (CCT_INIT(pi_ac) || CCT_BW_CHG(pi_ac) || CCT_BAND_CHG(pi_ac)) {
		FOREACH_CORE(pi, core) {
			wlc_phy_get_tx_bbmult_acphy(pi, &bbmult[core], core);
			wlc_phy_set_tx_bbmult_acphy(pi, &bbmult_zero, core);
		}
		wlc_phy_radio_afecal(pi);

		FOREACH_CORE(pi, core) {
			wlc_phy_set_tx_bbmult_acphy(pi, &bbmult[core], core);
		}
	}
}

/* static void wlc_phy_radio30732_duallane_dacclk_forcing(phy_info_t *pi) */
/* } */

void wlc_phy_radio30732_duallane_dacclk_resync(phy_info_t *pi, int pll_idx)
{
}

void
wlc_phy_radio30732_opamp_bias_setup(phy_info_t *pi)
{
}

void wlc_phy_radio30732_pwron_seq_phyregs(phy_info_t *pi)
{
	/* proc 30732_pwron_seq_phyregs
	 * Based on 20718/20719 version
	 */
	bool xtal_sharing_enable = FALSE;

	/* Note: if RfctrlCmd.rfctrl_bundle_en = 0, then rfpll_pu = radio_pu */
	/* rfpll_pu = 0 & radio_pwrup = 1, make RfctrlCmd.rfctrl_bundle_en = 1 */

	/* power down everything except tia/lpf as that causes rccal issue */
	ACPHYREG_BCAST(pi, RfctrlCoreTxPus0, 0);
	ACPHYREG_BCAST(pi, RfctrlOverrideTxPus0, 0x3ff);

	/* Using usleep of 100us below, so don't need these */
	WRITE_PHYREG(pi, Pllldo_resetCtrl, 0);
	WRITE_PHYREG(pi, Rfpll_resetCtrl, 0);
	WRITE_PHYREG(pi, Logen_AfeDiv_reset, 0x2000);

	/* Start with everything off: {radio, rfpll, plldlo, logen}_{pu, reset} = 0 */
	WRITE_PHYREG(pi, RfctrlCmd, 0);
	WRITE_PHYREG(pi, RfctrlCoreGlobalPus, 0);
	WRITE_PHYREG(pi, RfctrlOverrideGlobalPus, 0xd);

	/* check if xtal sharing is enabled by DHD */
	if (phy_utils_read_radioreg(pi, RFP0_30732_XTAL_10(0)) & BIT2) {
		xtal_sharing_enable = TRUE;
	}

	/* Reset radio, jtag */
	WRITE_PHYREG(pi, RfctrlCmd, 0x7);
	OSL_DELAY(100);
	WRITE_PHYREG(pi, RfctrlCmd, 0x6);

	/* 6719 TB: re-enable XTAL sharing after radio reset if enabled by DHD
	 * Here bits[15:12] offchip strength would be override by radio reset.
	 * So re-config the bits[15:12] offchip strength to max 0xf.
	 */
	if (xtal_sharing_enable) {
		phy_utils_mod_radioreg(pi, RFP0_30732_XTAL_10(0), BIT2, BIT2);
		MOD_RADIO_PLLREG_30732(pi, XTAL_11, 0, XTAL_offchipstrg_p, 0xf);
		MOD_RADIO_PLLREG_30732(pi, XTAL_4, 0, XTAL_offchipstrg_n, 0xf);
	}

	/* Update preferred values */
	wlc_phy_radio30732_upd_prfd_values(pi);

	/* {rfpll, pllldo, logen}_{pu, reset} */
	WRITE_PHYREG(pi, RfctrlCoreGlobalPus, 0xd);
	WRITE_PHYREG(pi, RfctrlCmd, 0x2);

	ACPHYREG_BCAST(pi, RfctrlCoreTxPus0, 0x180);
	OSL_DELAY(100);
	WRITE_PHYREG(pi, RfctrlCoreGlobalPus, 0x4);
	ACPHYREG_BCAST(pi, RfctrlCoreTxPus0, 0x80);
	ACPHYREG_BCAST(pi, RfctrlOverrideTxPus0, 0x180);
}

/**
 * wlc_phy_radio30732_gpaio_main_rcal - Configure GPAIO for R-Cal mode
 *
 * This function implements the rcal-specific subset of 30732_gpaio_main.
 * It either enables GPAIO for rcal (connects 10k resistor on GPAIO pin) or
 * turns off GPAIO after rcal is complete.
 */
static void
wlc_phy_radio30732_gpaio_main_rcal(phy_info_t *pi, bool enable)
{
	uint16 reg_value;
	uint8 core;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Common initialization: Powerup gpaio block, powerdown rcal,
	 * clear all test point selection
	 */
	MOD_RADIO_REG_30732(pi, DTX5G_22, 0, gpaio_pu, 0x1);
	MOD_RADIO_REG_30732(pi, GPAIO_3, 0, gpaio_rcal_pu, 0x0);
	MOD_RADIO_REG_30732(pi, RCAL_1, 0, rcal_en_gpaio, 0x0);
	MOD_RADIO_REG_30732(pi, GPAIO_0, 0, gpaio_sel_15to0_port, 0x0);
	MOD_RADIO_REG_30732(pi, GPAIO_1, 0, gpaio_sel_31to16_port, 0x0);
	MOD_RADIO_REG_30732(pi, GPAIO_2, 0, gpaio_sel_47to32_port, 0x0);
	MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_gpio_en, 0x0);
	MOD_RADIO_REG_30732(pi, ENABLE_CAL_CLK, 0, enable_rccal_rcal_clk, 0x0);
	MOD_RADIO_REG_30732(pi, LPO_1, 0, lpo_gpio_en_synth0, 0x0);
	MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_pu, 0x0);
	MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_sr, 0x0);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_24, 0, LOGEN5g_PLL_gpaio_sel, 0x0);
	MOD_RADIO_REG_30732(pi, BG_6, 0, bg_pu_test_bgcore, 0x0);
	MOD_RADIO_REG_30732(pi, BG_3, 0, bg_gpaio_ctrl, 0x0);
	MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_en_gpaio_ctat, 0x0);
	MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_en_gpaio_ptat, 0x0);

	/* Clear bit 0 of various PLL LDO control registers */
	/* PLL5G_35.PLL_5g_MMD_LDO_ctrl: clear bit 0 */
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_35, 0, PLL_5g_MMD_LDO_ctrl);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_35, 0, PLL_5g_MMD_LDO_ctrl,
		reg_value & 0xE);

	/* PLL5G_35.PLL_5g_PLL_LDO_ctrl: clear bit 0 */
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_35, 0, PLL_5g_PLL_LDO_ctrl);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_35, 0, PLL_5g_PLL_LDO_ctrl,
		reg_value & 0xE);

	/* PLL5G_40.PLL_5g_ctr_testpoint_sel: clear bit 0 */
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_40, 0, PLL_5g_ctr_testpoint_sel);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_40, 0, PLL_5g_ctr_testpoint_sel,
		reg_value & 0xE);

	/* LOGEN5G_21.LOGEN5g_PLL_ldo_ctrl: clear bit 0 */
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, LOGEN5G_21, 0, LOGEN5g_PLL_ldo_ctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_21, 0, LOGEN5g_PLL_ldo_ctrl,
		reg_value & 0xE);

	/* LOGEN5G_23.LOGEN5g_VCO_ldo_ctrl: clear bit 0 */
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, LOGEN5G_23, 0, LOGEN5g_VCO_ldo_ctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_23, 0, LOGEN5g_VCO_ldo_ctrl,
		reg_value & 0xE);

	/* LOGEN5G_20.LOGEN5g_LO_ldo_ctrl: clear bit 0 */
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, LOGEN5G_20, 0, LOGEN5g_LO_ldo_ctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_20, 0, LOGEN5g_LO_ldo_ctrl,
		reg_value & 0xE);

	FOREACH_CORE(pi, core) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, core,
				wlpmu_ADC_LDO_i_test_en, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, core,
				wlpmu_BB_LDO_i_test_en, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_14, core,
				dtx5g_gpaio_ctrl, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
				loopback_testbuf_GPIO_EN, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, RX5G_9, core,
				rx5g_gpaio_sel, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_21, core,
				logicldo_powersw_en, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, DTX5G_21, core,
				digldo_powersw_en, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
				loopback_testbuf_PU, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_7, core,
				tia_sw_gpaio, 0x0);
		RADIO_REG_LIST_EXECUTE(pi, core);

		reg_value = READ_RADIO_REGFLD_30732(pi, RF, WLPMU_6, core,
			wlpmu_RX5G_RF_ldo_cntl);
		MOD_RADIO_REG_30732(pi, WLPMU_6, core, wlpmu_RX5G_RF_ldo_cntl,
			reg_value & 0xE);
	}

	if (enable) {
		/* rcal mode: Enable GPAIO for rcal measurement */
		MOD_RADIO_REG_30732(pi, GPAIO_3, 0, gpaio_rcal_pu, 0x1);
		MOD_RADIO_REG_30732(pi, RCAL_1, 0, rcal_en_gpaio, 0x1);
	} else {
		/* off mode: Turn off GPAIO */
		MOD_RADIO_REG_30732(pi, DTX5G_22, 0, gpaio_pu, 0x0);
	}
}

bool
wlc_phy_radio30732_r_cal(phy_info_t *pi, uint8 mode)
{
	/* proc 30732_r_cal */
	/* Mode 0 = Don't run cal, use rcal value stored in OTP. This is what driver
	   should do but is not good for bringup because the OTP is not programmed yet
	   Mode 1 = Don't run cal, don't use OTP rcal value, use static rcal value
	   given here
	   Mode 2 = Run rcal and use the return value in bandgap. Needs the external
	   10k resistor to be connected to GPAIO otherwise cal will return bogus value
	*/

	uint8 rcal_valid, loop_iter;
	phy_ac_radio_data_t *data = pi->u.pi_acphy->radioi->data;
	bool fail = FALSE;
	/* Nominal R-cal value is 50, compactRF ATE does not invalidate any value */
	const uint8 rcal_lo = 2, rcal_hi = 63;
	uint8 rcal_nom = 47;
	uint8 rcal_value;
	uint8 otp_data[2];
	int ret;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (mode == 0) {
		/* Use OTP stored rcal value */
		/* The R-Cal OTP region by radiodig direct connection cannot be used */
		MOD_RADIO_REG_30732(pi, OVR_OTP_RCAL, 0, ovr_otp_rcal_sel, 0x0);
		MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_ate_rcal_trim_en,
			0x0); // Disable ATE trim enable
		MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_rcal_pu, 0x0);

		/* Read the R-Cal from OTP */
		ret = otp_read_bits(pi->sh->sih, 3040, 12, otp_data);
		if (ret == 0) {
			rcal_value = (otp_data[0] & 0x3f);
			PHY_INFORM(("Get OTP bits = 0x%x\n", rcal_value));
		} else {
			rcal_value = 0;
			PHY_ERROR(("Failed to read OTP R-CAL bits\n"));
		}

		if (rcal_value == 0) {
			PHY_ERROR(("wl%d: %s: OTP R-CAL value read out 0, use mode 1 instead. "
				"(Note: may be testing on a non-OTP part)\n",
				pi->sh->unit, __FUNCTION__));
			wlc_phy_radio30732_r_cal(pi, 1);
		} else {
			PHY_INFORM(("wl%d: %s: mode-0 : (5G) OTP R-CAL value %d.\n",
				pi->sh->unit, __FUNCTION__, rcal_value));
			MOD_RADIO_REG_30732(pi, BG_1, 0, v2i_main_rcal_trim,
				rcal_value); // Write the rcal code to bg_rcal_trim
			data->rcal_value = rcal_value;
		}
	} else if (mode == 1) {
		/* Default RCal code to be used with mode 1 is 0x32 */
		/* value taken from 30732_procs.tcl */
		rcal_value = rcal_nom;
		MOD_RADIO_REG_30732(pi, OVR_OTP_RCAL, 0, ovr_otp_rcal_sel, 0x0); // Don't use OTP
		MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_ate_rcal_trim_en,
			0x0); // Disable ATE trim enable
		MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_rcal_pu, 0x0);
		MOD_RADIO_REG_30732(pi, BG_1, 0, v2i_main_rcal_trim,
			rcal_value); // Write the rcal code to bg_rcal_trim
		data->rcal_value = rcal_value;
		PHY_INFORM(("wl%d: %s: mode-1 : (5G) Using static R-CAL value %d.\n",
			pi->sh->unit, __FUNCTION__, rcal_value));
	} else if (mode == 2) {
		/* Connect the 10k resistor on GPAIO pin */
		wlc_phy_radio30732_gpaio_main_rcal(pi, TRUE);

		/* Powerup other R-Cal related blocks/clks/etc */
		/* This is the xtal clock going to both RCAL and the 2G PLL.
			This should be always on, and reset value = 1 already.
		*/
		MOD_RADIO_PLLREG_30732(pi, XTAL_9, 0, XTAL_pu_auxpll, 0x1);
		MOD_RADIO_REG_30732(pi, RCAL_0, 0, rcal_comp_bias, 0x1);
		MOD_RADIO_REG_30732(pi, ENABLE_CAL_CLK, 0, enable_rccal_rcal_clk, 0x1);

		/* R-Cal digital block is triggered at rising edge of rcal_pu's */
		MOD_RADIO_REG_30732(pi, RCAL_1, 0, rcal_analog_pu, 0x0);
		MOD_RADIO_REG_30732(pi, BG_6, 0, rcal_reset_n, 0x0); // rcal_engine_pu
		MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_rcal_pu, 0x1);
		OSL_DELAY(1);
		MOD_RADIO_REG_30732(pi, RCAL_1, 0, rcal_analog_pu, 0x1);
		MOD_RADIO_REG_30732(pi, BG_6, 0, rcal_reset_n, 0x1); // rcal_engine_pu

		rcal_valid = 0;
		loop_iter = 0;
		while ((rcal_valid == 0) && (loop_iter <= 100)) {
			/* 1 ms delay wait time */
			OSL_DELAY(1000);
			rcal_valid = READ_RADIO_REGFLD_30732(pi, RF, RCAL_RDBK_2, 0,
				wrf2phy_rcal_done);
			loop_iter++;
		}

		/* Check if cal sucessfully finished or we need to use static value */
		if (rcal_valid == 1) {
			rcal_value = READ_RADIO_REGFLD_30732(pi, RF, RCAL_RDBK_0, 0,
				wrf2phy_rcal_code);
			rcal_value = (rcal_value >> 1) + 1; // Drop LSB, +1 tick per RFDVT char

			MOD_RADIO_REG_30732(pi, BG_6, 0, rcal_reset_n, 0x1); // rcal_engine_pu

			MOD_RADIO_REG_30732(pi, OVR_OTP_RCAL, 0, ovr_otp_rcal_sel,
				0x0); // Don't use OTP
			MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_ate_rcal_trim_en,
				0x0); // Disable ATE trim enable

			/* sanity check */
			if ((rcal_value < rcal_lo) || (rcal_value > rcal_hi)) {
				PHY_ERROR(("*** ERROR: R-Cal value out of range."
					" 6bit R-Cal value = %d.\n", rcal_value));
				rcal_value = rcal_nom;
				fail = TRUE;
			} else {
				PHY_INFORM(("(5G) 6bit R-Cal value = %d.\n", rcal_value));
			}
		} else {
			PHY_ERROR(("%s R-Cal unsuccessful. R-Cal valid bit is %d.\n",
				__FUNCTION__, rcal_valid));
			MOD_RADIO_REG_30732(pi, BG_6, 0, rcal_reset_n, 0x0); // rcal_engine_pu
			/* take some sane default value */
			rcal_value = rcal_nom;
			fail = TRUE;

			MOD_RADIO_REG_30732(pi, OVR_OTP_RCAL, 0, ovr_otp_rcal_sel,
				0x0); // Don't use OTP
			MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_ate_rcal_trim_en,
				0x0); // Disable ATE trim enable
		}
		/* Turn off R-Cal Main slice gpaio path */
		wlc_phy_radio30732_gpaio_main_rcal(pi, FALSE);

		/* Turn off other R-Cal related blocks/clk/etc */
		MOD_RADIO_REG_30732(pi, ENABLE_CAL_CLK, 0, enable_rccal_rcal_clk, 0x0);
		MOD_RADIO_REG_30732(pi, RCAL_1, 0, rcal_analog_pu, 0x0);

		MOD_RADIO_REG_30732(pi, BG_6, 0, v2i_main_rcal_pu, 0x0);
		MOD_RADIO_REG_30732(pi, BG_1, 0, v2i_main_rcal_trim, rcal_value);
		data->rcal_value = rcal_value;
#ifdef ATE_BUILD
		/* Write mode 2 R-Cal value to ATE buffer */
		ate_buffer_regval[0].rcal_value[0] = rcal_value;
#endif
	}

	return fail;
}

void
wlc_phy_radio30732_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx)
{
}

void
wlc_phy_radio30732_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx)
{
}

/* set for 6719a0 plus1 core */
void
wlc_phy_radio30732_rxadc_bw_setup_p1c(phy_info_t *pi, chanspec_t chanspec)
{
}

void wlc_phy_radio30732_minipmu_cal(phy_info_t *pi)
{
	/* proc 30732_minipmu_cal */
	bool calsuccessful;
	uint16 reg_value;
	uint16 waitcounter;
	uint8 core, cal_code_offs;

	phy_ac_radio_data_t *data = pi->u.pi_acphy->radioi->data;

	/* default cal_code_offs 0. To be changed from srom/nvram */
	if (pi->u.pi_acphy->sromi->srom_abuck_volt_5g == 0xff) {
		cal_code_offs = 0;
	} else {
		cal_code_offs = (pi->u.pi_acphy->sromi->srom_abuck_volt_5g >> 4) & 0xF;
	}

	calsuccessful = READ_RADIO_REGFLD_30732(pi, RF, LDO_RDBK_1,
		0, wlpmu_VrefBB_caldone_0p8);
	if (calsuccessful > 0) {
		PHY_INFORM(("wl%d: %s: Warning : Mini PMU Cal already done.\n",
			pi->sh->unit, __FUNCTION__));
		return;
	}

	/* Power up Vrefgen before MiniPMU cal */
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_pu_vrefgen, 0x1);
	MOD_RADIO_REG_30732(pi, WLPMU_9, 0, wlpmu_BB_LDO_i_ldo_pu,
		0x1); // Vrefgen BB LDO pu shared with core0 signal
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_unshortR_LPF,
		0x0); // R bypassed

	/* 5. vref calibration */
	/* a. Enable calibration clock clkrst2wrf_calclk_10M_aux */
	MOD_RADIO_REG_30732(pi, BG_CLK_EN, 0, bg_i_calclk_10M_en, 0x1);

	/* b. Run LOGENLDO vrefgen calibration; Vref calibration AMS */
	/* Select Abuck reference (if calibration was previously ran,
		this would be set to 1)
	*/
	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_sel_bgref, 0x0);
	MOD_RADIO_REG_30732(pi, WLPMU_4, 0, pmu_man_code_en, 0x0);
	MOD_RADIO_REG_30732(pi, WLPMU_4, 0, pmu_start_cal, 0x0);
	MOD_RADIO_REG_30732(pi, WLPMU_4, 0, pmu_start_cal, 0x1);

	/* readovr_state 1 */
	wlc_phy_radio30732_readovr_state(pi, 1);

	/* usleep 100 */
	OSL_DELAY(100);

	/* Wait for cal_done */
	calsuccessful = TRUE;
	waitcounter = 0;
	while (READ_RADIO_REGFLD_30732(pi, RF, LDO_RDBK_1, 0,
		wlpmu_VrefBB_caldone_0p8) == 0) {
		OSL_DELAY(10);
		waitcounter++;
		if (waitcounter > 100) {
			/* This means the cal_done bit is not 1 even after waiting a while */
			/* Exit gracefully */
			PHY_INFORM(("wl%d: %s: Warning : Mini PMU Cal Failed\n",
				pi->sh->unit, __FUNCTION__));
			calsuccessful = FALSE;
			break;
		}
	}

	if (calsuccessful) {
		uint16 tempcalcode;

		tempcalcode = READ_RADIO_REGFLD_30732(pi, RF, LDO_RDBK_0,
			0, wlpmu_VrefBB_calcode_0p8);
		PHY_INFORM(("wl%d: %s MiniPMU done. Cal Code = %d, cal_code_offs = %d\n",
			 pi->sh->unit, __FUNCTION__, tempcalcode, cal_code_offs));

		data->minipmu_calcode = tempcalcode;

		/* Switch to Bandgap Reference */
		MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_sel_bgref, 0x1);
		MOD_RADIO_REG_30732(pi, WLPMU_4, 0, pmu_man_code, tempcalcode-cal_code_offs);
		MOD_RADIO_REG_30732(pi, WLPMU_4, 0, pmu_man_code_en, 0x1);

		/* Power down Vrefgen */
		MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_pu_vrefgen, 0x0);

		/* Write mini-pmu calcode to local bg replica */
		FOREACH_CORE(pi, core) {
			/* ADC LDO: Core0 thru Core1 -> ADC_LDO_i_ldo_cntl<12:8> */
			reg_value = READ_RADIO_REGFLD_30732(pi, RF, WLPMU_2,
				core, wlpmu_ADC_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30732(pi, WLPMU_2, core, wlpmu_ADC_LDO_i_ldo_cntl,
				((reg_value & 0xe0ff) + (tempcalcode << 8)));

			/* BB LDO: Core0 thru Core1 -> BB_LDO_i_ldo_cntl<12:8> */
			reg_value = READ_RADIO_REGFLD_30732(pi, RF, WLPMU_3, core,
				wlpmu_BB_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30732(pi, WLPMU_3, core, wlpmu_BB_LDO_i_ldo_cntl,
				((reg_value & 0xe0ff) + (tempcalcode << 8)));
		}
	} else {
		PHY_ERROR(("wl%d: %s Main Mini-PMU cal Timed-out. Using abuck reference.\n",
			pi->sh->unit, __FUNCTION__));

		data->minipmu_calcode = 0x20;

		/* Keeping abuck reference on */
		MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_sel_bgref, 0x0);
		MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_pu_vrefgen, 0x1);
		FOREACH_CORE(pi, core) {
			/* ADC LDO: Core0 thru Core1 -> ADC_LDO_i_ldo_cntl<13> = 1 */
			/* to use global abuck Vref */
			reg_value = READ_RADIO_REGFLD_30732(pi, RF, WLPMU_2,
				core, wlpmu_ADC_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30732(pi, WLPMU_2, core, wlpmu_ADC_LDO_i_ldo_cntl,
				(reg_value | BIT13));

			/* BBB LDO: Core0 thru Core1 -> BB_LDO_i_ldo_cntl<13> = 1 */
			/* to use global abuck Vref */
			reg_value = READ_RADIO_REGFLD_30732(pi, RF, WLPMU_3, core,
				wlpmu_BB_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30732(pi, WLPMU_3, core, wlpmu_BB_LDO_i_ldo_cntl,
				(reg_value | BIT13));
		}
	}

	MOD_RADIO_REG_30732(pi, LDO_2, 0, wlpmu_VrefBB_i_unshortR_LPF,
		0x1); // R engaged
	MOD_RADIO_REG_30732(pi, BG_CLK_EN, 0, bg_i_calclk_10M_en, 0x0);
	/* Set VrefBB_i_cal_cntl<0> = 0 to de-assert start_cal
		(Note: This will also cause caldone to go low)
	*/
	MOD_RADIO_REG_30732(pi, WLPMU_4, 0, pmu_start_cal, 0x0);
	/* 30732_readovr_restore */
	wlc_phy_radio30732_readovr_restore(pi);
}

#define PHY_GMULT_VAL_VERNIER_WAR_CNT 45u
#define PHY_COR_VAL_FOR_VERNIER_WAR_CNT PHY_GMULT_VAL_VERNIER_WAR_CNT
static uint16
phy_ac_radio30732_rccal_vernier_war_main(uint16 gmult)
{
	uint8 i = 0;
	/* Due to vernier encoder HW bug, gxx can be encoded to 0.
	 * Limiting the RC-cal'ed gmult to avoid this condition
	 */
	static const uint16 gmult_err_list_main[PHY_GMULT_VAL_VERNIER_WAR_CNT] = {
		2906, 2914, 2920,
		2963, 2968, 3149,
		3334, 3339, 3778,
		4098, 4212, 4218,
		4579, 4580, 4600,
		5145, 5146, 5489,
		5501, 5502, 5516,
		5518, 5538, 5550,
		5551, 5563, 5564,
		5569, 5589, 5590,
		5638, 5649, 5650,
		5659, 5705, 5778,
		5796, 5941, 5942,
		5967, 6506, 7725,
		7726, 7952, 7953
	};
	/* Correction factor corresponding to gmult value
	* Reducing the value by 1 to avoid gxx being encoded to 0
	* In some cases two consecutive gmult can trigger the HW Bug
	* For those gmult values, correction factor used is 2
	*/
	static const uint16 gmult_corr_list_main[PHY_COR_VAL_FOR_VERNIER_WAR_CNT] = {
		1, 1, 1,
		1, 1, 1,
		1, 1, 1,
		1, 1, 1,
		1, 2, 1,
		1, 2, 1,
		1, 2, 1,
		1, 1, 1,
		2, 1, 2,
		1, 1, 2,
		1, 1, 2,
		1, 1, 1,
		1, 1, 2,
		1, 1, 1,
		2, 1, 2
	};

	for (i = 0; i < PHY_GMULT_VAL_VERNIER_WAR_CNT; i++) {
		if (gmult_err_list_main[i] == gmult) {
			gmult = gmult - gmult_corr_list_main[i];
			break;
		}
	}

	return gmult;
}

#define NUM_RC_CALS_30732 2
void wlc_phy_radio30732_rc_cal(phy_info_t *pi, uint8 mode)
{
	/* 30732_procs.tcl 30732_rc_cal */
	uint8 cal, done, timeout_counter;
	uint16 rccal_itr;

	int16 n0, n1;
	uint32 dn;

	int ret;
	uint8 otp_data[4];

	/* Note: in case Q1 value (currently Q1=0; Q1_cycles=4*(Q1+1)=4)
	 * when chip is back, gmult_lpf_k should be re-calculated
	 * rnom = 400k, cnom = 0.994pF, 1pF
	 * gmult_lpf_k = round(1 / (400e3 *  0.994e-12 * 2*log(2) * Q1 * 16) * 8);
	 * gmult_lpf_k = round(1 / (400e3 *  1.0e-12 * 2*log(2) * Q1 * 16) * 8);
	 * Extra factor of 16 comes from clk divide-by-16 block for area reduction
	 * *8 is to keep more LSBs, will be compesated by extra >> 3 in the end
	 */
	uint32 gmult_lpf_k[NUM_RC_CALS_30732] = {226782, 225421};

	uint32 rccal_gmult_32;
	uint16 rccal_gmult[NUM_RC_CALS_30732] = {4096, 4096}; // 500fF, 250fF

	phy_ac_radio_data_t *data = pi->u.pi_acphy->radioi->data;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (ISSIM_ENAB(pi->sh->sih)) {
		PHY_INFORM(("wl%d: Bypass RC CAL for Veloce, use nominal gmult 4096\n",
			pi->sh->unit));
	} else if (mode == 0) {
		/* Use OTP stored rc-cal value */
		/* Read the R-Cal from OTP */
		ret = otp_read_bits(pi->sh->sih, 3048, 32, otp_data);
		if (ret == 0) {
			rccal_gmult[0] = ((otp_data[0] >> 4) |
				(otp_data[1] << 4) | ((otp_data[2] & 0x1) << 12)); // [12:0] 500fF
			rccal_gmult[1] = ((otp_data[2] >> 1) |
				((otp_data[3] & 0x3F) << 7)); // [25:13] 250fF
			PHY_INFORM(("Get OTP bits = 0x%04x 0x%04x\n",
				rccal_gmult[0], rccal_gmult[1]));
		} else {
			PHY_ERROR(("Failed to read OTP RC-CAL bits\n"));
		}

		if ((rccal_gmult[0] == 0) || (rccal_gmult[1] == 0)) {
			PHY_ERROR(("wl%d: %s: OTP RC-CAL value read out 0, use mode 1 instead. "
				"(Note: may be testing on a non-OTP part)\n",
				pi->sh->unit, __FUNCTION__));
			wlc_phy_radio30732_rc_cal(pi, 1);
			return;
		} else {
			PHY_INFORM(("wl%d: %s mode-0 : (5G) OTP RC-CAL "
				"rccal_gmult[0] = %d rccal_gmult[1] = %d\n", pi->sh->unit,
				__FUNCTION__, rccal_gmult[0], rccal_gmult[1]));
		}
	} else if (mode == 1) {
		PHY_INFORM(("wl%d: Use default RC CAL nominal gmult 4096\n",
			pi->sh->unit));
	} else if (mode == 2) {
		MOD_RADIO_REG_30732(pi, ENABLE_CAL_CLK, 0, enable_rccal_rcal_clk, 0x1);
		MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, XTAL_9, 0, XTAL_pu_rccal_dig, 0x1);

		for (cal = 0; cal < NUM_RC_CALS_30732; cal++) {
			// Set number of cycles for Q1
			// 0 --> 4cycles, 1 --> 8 cycles, 2 --> 16 cycles
			MOD_RADIO_REG_30732(pi, RCCAL_CFG1, 0, rccal_Q1, 0x0);

			if (cal == 0) { // 500fF
				MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_sr, 0x1);
				MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_sc, 0x1);
			} else if (cal == 1) { // 250fF
				MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_sr, 0x1);
				MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_sc, 0x2);
			} else {
				ASSERT(0);
			}

			// Start RC Cal
			MOD_RADIO_REG_30732(pi, RCCAL_CFG1, 0, rccal_START, 0x0);
			MOD_RADIO_REG_30732(pi, RCCAL_CFG1, 0, rccal_START, 0x1);

			OSL_DELAY(35);

			/* Wait for rcal to be done, max = 100us * 100 = 10ms  */
			done = READ_RADIO_REGFLD_30732(pi, RF, RCCAL_CFG3, 0, rccal_DONE);
			timeout_counter = 100;

			//Wait for RCcal to become 1
			for (rccal_itr = 0;
					(rccal_itr < MAX_30732_RCCAL_WAITLOOPS) && (done == 0);
					rccal_itr++) {
				OSL_DELAY(timeout_counter);
				done = READ_RADIO_REGFLD_30732(pi, RF, RCCAL_CFG3, 0, rccal_DONE);
			}

			/* Make sure that RC Cal ran to completion */
			ASSERT(done);

			/* Stop RCCAL */
			MOD_RADIO_REG_30732(pi, RCCAL_CFG1, 0, rccal_START, 0);

			/* Intentional delay before reading out valid N0/N1 */
			OSL_DELAY(5);

			/* N0 and N1 are 13 bit unsigned and can overflow/wrap around */
			n0 = READ_RADIO_REGFLD_30732(pi, RF, RCCAL_CFG4, 0, rccal_N0);
			n1 = READ_RADIO_REGFLD_30732(pi, RF, RCCAL_CFG5, 0, rccal_N1);

			/* Mask with 0x1FFF to cover for overflow/wrap around */
			dn = (n1 - n0) & 0x1fff;

			PHY_INFORM(("wl%d: %s Block: %s n0 = %d n1 = %d\n", pi->sh->unit,
				__FUNCTION__, (cal == 0) ? "500fF" : "250fF", n0, n1));

			/* nominal values when rc cal failes  */
			if (done == 0) {
				rccal_gmult[cal] = 4096;
			} else {
				/* lpf values */
				rccal_gmult_32 = (gmult_lpf_k[cal] * dn) / (pi->xtalfreq >> 12);
				rccal_gmult[cal] = (rccal_gmult_32 >> 3);
			}
			PHY_INFORM(("wl%d: %s rccal_gmult[%d] = %d\n", pi->sh->unit,
				__FUNCTION__, cal, rccal_gmult[cal]));
		}

		// Turn RC cal OFF
		MOD_RADIO_REG_30732(pi, RCCAL_CFG0, 0, rccal_pu, 0x0);
		MOD_RADIO_REG_30732(pi, ENABLE_CAL_CLK, 0, enable_rccal_rcal_clk, 0x0);
		MOD_RADIO_PLLREG_30732(pi, XTAL_9, 0, XTAL_pu_rccal_dig, 0x0);

#ifdef ATE_BUILD
		/* Write mode 2 RC CAL values to ATE buffer */
		ate_buffer_regval[0].rccal_gmult_rc = rccal_gmult[0];
		ate_buffer_regval[0].rccal_cmult_rc = rccal_gmult[1];
#endif
	}

	// Main LPF 500fF => opamp1 uses 500fF, result in rccal_gmult[0]
	// Main LPF 250fF => opamp2 uses 250fF, result in rccal_gmult[1]
	data->rccal_gmult_rc = rccal_gmult[0];
	data->rccal_cmult_rc = rccal_gmult[1];

	rccal_gmult_32 = rccal_gmult[0] * rccal_gmult[1];
	rccal_gmult_32 = math_sqrt_int_32(rccal_gmult_32);
	rccal_gmult[0] = (rccal_gmult_32 & 0x1fff);
	rccal_gmult[0] = phy_ac_radio30732_rccal_vernier_war_main(rccal_gmult[0]);
	data->rccal_gmult = rccal_gmult[0];

	PHY_INFORM(("wl%d: %s lpf_gmult_rc = %d\n", pi->sh->unit,
		__FUNCTION__, rccal_gmult[0]));

	// Apply RC-CAL result
	WRITE_RADIO_ALLREG_30732(pi, LPF_GMULT_RC, rccal_gmult[0]);
}

void chanspec_setup_radio_30732(phy_info_t *pi)
{
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	/* Do resetcca to send out band_sel signal */
	wlc_phy_resetcca_acphy(pi);

	wlc_phy_chanspec_radio30732_setup(pi, pi->radio_chanspec,
		CCT_BAND_CHG(pi_ac) | CCT_BW_CHG(pi_ac), -1, 0);
}

void
wlc_phy_radio30732_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr, bool is_lowrate_mode)
{
}

/* Structure to hold ADC calibration results per core
 * cal_result is stored in fixed-point format with Q16 scaling
 * (16 fractional bits, value = cal_result_q16 / 65536)
 */
typedef struct {
	uint32 cal_result_q16;
	bool valid;
} adc_cal_result_t;

/* Internal capture sample collection for VCRO ADC calibration
 * Returns signed average DC value from 1024 samples
 */
static int16
wlc_phy_radio30732_vcro_adc_sample(phy_info_t *pi, uint8 core,
	bool use_i_rail, uint8 vcro_mode)
{
	uint16 test_sel;
	uint16 i;
	int16 data_signed;
	int32 avg = 0;
	uint16 data;
	uint16 reg_val;
	const uint16 num_samples = 1024;

	/* Test select values for I and Q channels by vcro_mode
	 * ich_adc_outd: {30, 33, 27, 27, 27}
	 * qch_adc_outd: {63, 66, 60, 60, 60}
	 */
	const uint16 ich_test_sel_tbl[5] = {30, 33, 27, 27, 27};
	const uint16 qch_test_sel_tbl[5] = {63, 66, 60, 60, 60};

	PHY_CAL(("wl%d: %s core %d rail %s vcro_mode %d\n",
		pi->sh->unit, __FUNCTION__, core,
		use_i_rail ? "I" : "Q", vcro_mode));

	if (use_i_rail) {
		test_sel = ich_test_sel_tbl[vcro_mode];
	} else {
		test_sel = qch_test_sel_tbl[vcro_mode];
	}

	/* Set test_sel MSB (bit 6) in rx5g_adc_spares field (bit 13 of RX5G_2)
	 * test_sel LSBs [5:0] maps to rx5g_adc_dig_test_sel
	 */
	reg_val = READ_RADIO_REG_30732(pi, RX5G_2, core);
	reg_val &= 0xdfff;
	reg_val |= ((test_sel & 0x40) << 7);
	WRITE_RADIO_REG_30732(pi, RX5G_2, core, reg_val);

	/* Set test_sel[5:0] */
	MOD_RADIO_REG_30732(pi, RX5G_8, core,
		rx5g_adc_dig_test_sel, (test_sel & 0x3f));

	/* Start sample capture */
	MOD_RADIO_REG_30732(pi, RX5G_13, core,
		rx5g_adc_dig_sc_capture, 1);

	/* Wait for capture to complete (longest capture time ~1.6us) */
	OSL_DELAY(2);

	/* Stop capture */
	MOD_RADIO_REG_30732(pi, RX5G_13, core,
		rx5g_adc_dig_sc_capture, 0);

	/* Read back samples and compute average */
	for (i = 1; i <= num_samples; i++) {
		/* Hardware always does 1024 samples, last sample at addr 0
		 * First sample in time is at address 1
		 */
		MOD_RADIO_REG_30732(pi, RX5G_1, core,
			rx5g_adc_dig_sc_addr, i % 1024);

		data = READ_RADIO_REGFLD_30732(pi, RF, RX5G_RDBK_0, core,
			rx5g_adc_dig_sc_rd_data);

		/* Convert to 8-bit signed value */
		if (data >= (1 << 7)) {
			data_signed = (int16)(data - (1 << 8));
		} else {
			data_signed = (int16)data;
		}

		/* For 320MHz BW (vcro_mode >= 4), internal capture is
		 * truncated to 8 bits (original 9 bits), so multiply by 2
		 */
		if (vcro_mode >= 4) {
			data_signed = data_signed << 1;
		}

		avg += data_signed;
	}

	// avg = avg / (int32)num_samples;
	// assume always 1024 samples, for simplicity, shift 10 bits to get avg
	avg = (avg >> 10);

	PHY_CAL(("Core%d internal capture avg DC: %d\n", core, (int16)avg));

	/* Disable test clock by setting test_sel to 0 */
	MOD_RADIO_REG_30732(pi, RX5G_8, core, rx5g_adc_dig_test_sel, 0);
	reg_val = READ_RADIO_REG_30732(pi, RX5G_2, core);
	reg_val &= 0xdfff;
	WRITE_RADIO_REG_30732(pi, RX5G_2, core, reg_val);

	return (int16)avg;
}

/* VCRO ADC full-scale calibration - core function
 * Returns result in Q16 fixed-point format (16 fractional bits)
 *
 * use_intcap: Use internal capture (TRUE) or PHY DCestimate registers (FALSE)
 */
static uint32
wlc_phy_radio30732_vcro_adc_fs_cal_core(phy_info_t *pi, uint8 core,
	uint8 vcro_mode, bool use_i_rail, uint32 fcal_mhz, uint16 afediv_div_ratio,
	uint16 dcdac_offset_q8, bool use_intcap)
{
	int16 dcdac_code, dcdac_code_last, dcdac_code_max = 200;
	int16 dcdac_code_comp;
	int16 adc_out_dc = 0;
	int16 adc_out_dc_last = 0;
	uint16 vcro_off;
	int32 adc_outp_fs_q8, adc_outn_fs_q8;
	int32 adc_fs_diff_q8;
	uint32 cal_result_q16;
	uint16 nphaseBYdecgain;
	uint64 numerator_scaled;
	uint32 num_hi, num_lo;
	uint16 swap_iq;
	uint8 maxbit;

	/* VCRO mode parameters
	 * num_vcro_phases: {4, 8, 16, 32, 64}
	 * vcro_adc_dec_gain: {54, 54, 32, 32, 32} (not used when use_intcap=1)
	 * max_bit_width: {7, 8, 8, 8, 9}
	 */
	const uint16 vcro_nphaseBYdecgain_tbl[5] = {216, 432, 512, 1024, 2048};
	/* When use_intcap=1, dec_gain=1, so nphaseBYdecgain = num_phases only */
	const uint16 vcro_nphases_tbl[5] = {4, 8, 16, 32, 64};
	const uint8 max_bit_width_tbl[5] = {7, 8, 8, 8, 9};

	PHY_CAL(("wl%d: %s core %d vcro_mode %d rail %s use_intcap %d\n",
		pi->sh->unit, __FUNCTION__, core, vcro_mode,
		use_i_rail ? "I" : "Q", use_intcap));

	/* Select nphaseBYdecgain based on internal capture mode */
	if (use_intcap) {
		/* When using internal capture, dec_gain = 1.0 */
		nphaseBYdecgain = vcro_nphases_tbl[vcro_mode];
	} else {
		nphaseBYdecgain = vcro_nphaseBYdecgain_tbl[vcro_mode];
	}
	maxbit = max_bit_width_tbl[vcro_mode];

	PHY_CAL(("Forced AFE div ratio = %d, nphaseBYdecgain = %d\n",
		afediv_div_ratio, nphaseBYdecgain));

	/* Set adc_scale to 0.5 to avoid clipping at decimator output */
	MOD_RADIO_REG_30732(pi, VCRO_OVR_0, core,
		ovr_rx5g_adc_dig_adc_scale, 1);
	MOD_RADIO_REG_30732(pi, VCRO_3, core,
		rx5g_adc_dig_adc_scale, 0x10);

	/* Power down RF mixer to cut off mixer output */
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core, ovr_rx5g_cmres_pu, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_cmres_pu, 0);
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core, ovr_rx5g_cmref_pu, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_cmref_pu, 0);
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core,
		ovr_rx5g_gm_bias_pu, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_gm_bias_pu, 0);
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core,
		ovr_rx5g_gm_cmfb_pu, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_gm_cmfb_pu, 0);
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core, ovr_rx5g_gm_nap, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_gm_nap, 0);
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core, ovr_rx5g_gm_pu, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_gm_pu, 0);
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core, ovr_rx5g_mix_pu, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_mix_pu, 0);
	MOD_RADIO_REG_30732(pi, RX5G_OVR_0, core,
		ovr_rx5g_mix_bias_pu, 1);
	MOD_RADIO_REG_30732(pi, RX5G_11, core, rx5g_mix_bias_pu, 0);

	/* Setup DC-DAC */
	MOD_RADIO_REG_30732(pi, TIA_26, core,
		tia_dcdac_bias_uncal_sel, 0x1);
	MOD_RADIO_REG_30732(pi, TIA_26, core, tia_dcdac_pu, 1);
	MOD_RADIO_REG_30732(pi, TIA_OVR_1, core, ovr_tia_dcdac_pu, 1);
	/* Set the DC-DAC bias to make the LSB current = 0.25 uA */
	MOD_RADIO_REG_30732(pi, TIA_3, core, tia_dcdac_bias, 0x3);

	/* Enable VCRO off detection */
	MOD_RADIO_REG_30732(pi, RX5G_13, core,
		rx5g_adc_dig_core_out_clip_en, 0x1);

	/* Toggle VCRO input enable */
	MOD_RADIO_REG_30732(pi, VCRO_8, core, rx5g_adc_vcro_in_en, 0);
	MOD_RADIO_REG_30732(pi, VCRO_8, core, rx5g_adc_vcro_in_en, 1);

	/* Check PHY IQ swap (only needed when not using internal capture) */
	swap_iq = 0;
	if (!use_intcap) {
		switch (core) {
		case 0:
			swap_iq = READ_PHYREGFLD(pi, RxFeCtrl1, swap_iq0);
			break;
		case 1:
			swap_iq = READ_PHYREGFLD(pi, RxFeCtrl1, swap_iq1);
			break;
		case 2:
			swap_iq = READ_PHYREGFLD(pi, RxFeCtrl1, swap_iq2);
			break;
		case 3:
			swap_iq = READ_PHYREGFLD(pi, RxFeCtrl1, swap_iq3);
			break;
		default:
			swap_iq = 0;
		}
	}

	/* DC sweep up to positive full-scale */
	vcro_off = 0;
	dcdac_code_last = 125;
	adc_out_dc_last = 0;
	for (dcdac_code = 125; dcdac_code <= dcdac_code_max; dcdac_code += 25) {
		/* dcdac_offset_q8 is in Q8 format (8 fractional bits) */
		dcdac_code_comp =
			(int16)((dcdac_code * dcdac_offset_q8 + 128) >> 8);

		/* Set DC-DAC code */
		if (use_i_rail) {
			MOD_RADIO_REG_30732(pi, TIA_12, core,
				tia_dcdac_i, dcdac_code_comp);
			MOD_RADIO_REG_30732(pi, TIA_OVR_1, core,
				ovr_tia_dcdac_i, 1);
		} else {
			MOD_RADIO_REG_30732(pi, TIA_13, core,
				tia_dcdac_q, dcdac_code_comp);
			MOD_RADIO_REG_30732(pi, TIA_OVR_1, core,
				ovr_tia_dcdac_q, 1);
		}

		/* Check for VCRO switch off */
		if (use_i_rail) {
			vcro_off = READ_RADIO_REGFLD_30732(pi, RF,
				RX5G_RDBK_1, core,
				adc_vcro_off_detection_I);
		} else {
			vcro_off = READ_RADIO_REGFLD_30732(pi, RF,
				RX5G_RDBK_1, core,
				adc_vcro_off_detection_Q);
		}

		if (vcro_off == 1) {
			PHY_CAL(("VCRO off detected at positive DC-DAC"
				" code %d\n", dcdac_code));
			break;
		} else {
			if (use_intcap) {
				/* Use internal capture for DC measurement */
				adc_out_dc =
					wlc_phy_radio30732_vcro_adc_sample(
						pi, core, use_i_rail,
						vcro_mode);

				/* Check if max bit width reached */
				if ((adc_out_dc < -(1 << (maxbit - 1))) ||
					(adc_out_dc > 0)) {
					PHY_CAL(("Max bit width reached at positive sweep\n"));
					break;
				}
			} else {
				/* Read ADC output DC from PHY registers
				 * Note IQ swap from PHY side
				 */
				if ((use_i_rail && (swap_iq == 1)) ||
					(!use_i_rail && (swap_iq == 0))) {
					adc_out_dc = (int16)READ_PHYREGCE(pi,
						DCestimateQ, core);
				} else {
					adc_out_dc = (int16)READ_PHYREGCE(pi,
						DCestimateI, core);
				}
			}
			dcdac_code_last = dcdac_code;
			adc_out_dc_last = adc_out_dc;
		}
	}

	OSL_DELAY(6);

	PHY_CAL(("Core%d dcdac_code_last_positive=%d, adc_out_dc_last=%d\n",
		core, dcdac_code_last, adc_out_dc_last));

	/* Calculate positive full-scale in Q8 fixed-point
	 * When use_intcap=1: int cap is already at ADC output, no /8 needed
	 *   adc_outp_fs = adc_out_dc_last * dcdac_code_max / dcdac_last
	 *   In Q8: adc_outp_fs_q8 = adc_out_dc_last * dcdac_code_max * 256
	 *                           / dcdac_code_last
	 * When use_intcap=0: need to divide by 8
	 *   adc_outp_fs = (adc_out_dc_last / 8) * (dcdac_code_max / dcdac_last)
	 *   In Q8: adc_outp_fs_q8 = adc_out_dc_last * dcdac_code_max * 256 /
	 *                           (8 * dcdac_code_last)
	 *        = adc_out_dc_last * dcdac_code_max * 32 / dcdac_code_last
	 */
	if (use_intcap) {
		adc_outp_fs_q8 = (adc_out_dc_last * dcdac_code_max * 256) /
			dcdac_code_last;
	} else {
		adc_outp_fs_q8 = (adc_out_dc_last * dcdac_code_max * 32) /
			dcdac_code_last;
	}

	PHY_CAL(("Core%d positive FS: adc_out=%d, dcdac_last=%d,"
		" adc_outp_fs_q8=%d\n", core, adc_out_dc_last,
		dcdac_code_last, adc_outp_fs_q8));

	/* DC sweep down to negative full-scale */
	vcro_off = 0;
	adc_out_dc = 0;
	adc_out_dc_last = 0;
	dcdac_code_last = -125;
	for (dcdac_code = -125; dcdac_code >= -dcdac_code_max; dcdac_code -= 25) {
		/* dcdac_offset_q8 is in Q8 format (8 fractional bits) */
		dcdac_code_comp =
			(int16)((dcdac_code * dcdac_offset_q8 + 128) >> 8);

		/* Set DC-DAC code */
		if (use_i_rail) {
			MOD_RADIO_REG_30732(pi, TIA_12, core,
				tia_dcdac_i, dcdac_code_comp);
			MOD_RADIO_REG_30732(pi, TIA_OVR_1, core,
				ovr_tia_dcdac_i, 1);
		} else {
			MOD_RADIO_REG_30732(pi, TIA_13, core,
				tia_dcdac_q, dcdac_code_comp);
			MOD_RADIO_REG_30732(pi, TIA_OVR_1, core,
				ovr_tia_dcdac_q, 1);
		}

		/* Check for VCRO switch off */
		if (use_i_rail) {
			vcro_off = READ_RADIO_REGFLD_30732(pi, RF,
				RX5G_RDBK_1, core,
				adc_vcro_off_detection_I);
		} else {
			vcro_off = READ_RADIO_REGFLD_30732(pi, RF,
				RX5G_RDBK_1, core,
				adc_vcro_off_detection_Q);
		}

		if (vcro_off == 1) {
			PHY_CAL(("VCRO off detected at negative DC-DAC"
				" code %d\n", dcdac_code));
			break;
		} else {
			if (use_intcap) {
				/* Use internal capture for DC measurement */
				adc_out_dc =
					wlc_phy_radio30732_vcro_adc_sample(
						pi, core, use_i_rail,
						vcro_mode);

				/* Check if max bit width reached */
				if ((adc_out_dc >= (1 << (maxbit - 1))) ||
					(adc_out_dc < 0)) {
					PHY_CAL(("Max bit width reached at"
						" negative sweep\n"));
					break;
				}
			} else {
				/* Read ADC output DC from PHY registers
				 * Note IQ swap from PHY side
				 */
				if ((use_i_rail && (swap_iq == 1)) ||
					(!use_i_rail && (swap_iq == 0))) {
					adc_out_dc = (int16)READ_PHYREGCE(pi,
						DCestimateQ, core);
				} else {
					adc_out_dc = (int16)READ_PHYREGCE(pi,
						DCestimateI, core);
				}
			}
			dcdac_code_last = dcdac_code;
			adc_out_dc_last = adc_out_dc;
		}
	}

	OSL_DELAY(6);

	PHY_CAL(("Core%d dcdac_code_last_negative=%d, adc_out_dc_last=%d\n",
		core, dcdac_code_last, adc_out_dc_last));

	/* Calculate negative full-scale in Q8 fixed-point
	 * When use_intcap=1: int cap is already at ADC output, no /8 needed
	 *   adc_outn_fs = adc_out_dc_last * (-dcdac_code_max) / dcdac_last
	 *   In Q8: adc_outn_fs_q8 = adc_out_dc_last * (-dcdac_code_max) * 256 /
	 *                           dcdac_code_last
	 * When use_intcap=0: need to divide by 8
	 *   adc_outn_fs = (adc_out_dc_last / 8) * (-dcdac_code_max / dcdac_last)
	 *   In Q8: adc_outn_fs_q8 = adc_out_dc_last * (-dcdac_code_max) * 256 /
	 *                           (8 * dcdac_code_last)
	 *        = adc_out_dc_last * (-dcdac_code_max) * 32 / dcdac_code_last
	 */
	if (use_intcap) {
		adc_outn_fs_q8 = (adc_out_dc_last * (-dcdac_code_max) * 256) /
			dcdac_code_last;
	} else {
		adc_outn_fs_q8 = (adc_out_dc_last * (-dcdac_code_max) * 32) /
			dcdac_code_last;
	}

	PHY_CAL(("Core%d negative FS: adc_out=%d, dcdac_last=%d,"
		" adc_outn_fs_q8=%d\n", core, adc_out_dc_last,
		dcdac_code_last, adc_outn_fs_q8));

	/* Reset DC-DAC to 0 */
	if (use_i_rail) {
		MOD_RADIO_REG_30732(pi, TIA_12, core, tia_dcdac_i, 0);
		MOD_RADIO_REG_30732(pi, TIA_OVR_1, core,
			ovr_tia_dcdac_i, 1);
	} else {
		MOD_RADIO_REG_30732(pi, TIA_13, core, tia_dcdac_q, 0);
		MOD_RADIO_REG_30732(pi, TIA_OVR_1, core,
			ovr_tia_dcdac_q, 1);
	}

	/* Calculate calibration result * 1e9 in Q16 fixed-point
	 * Formula: cal_result = (num_phases * afediv * dec_gain) * 1e9 /
	 *                        (fcal_mhz * 1e6 * (adc_outn_fs - adc_outp_fs))
	 * Rearranging to avoid large intermediate values:
	 * cal_result_q16 = (num_phases * afediv * dec_gain * 2^16) * 1e3 /
	 *                   (fcal_mhz * adc_fs_diff_q8 / 2^8)
	 *                = (num_phases * afediv * dec_gain * 2^24) * 1e3 /
	 *                   (fcal_mhz * adc_fs_diff_q8)
	 * To avoid overflow, factor out common terms:
	 * = (num_phases * afediv * dec_gain * 2^24 * 1000) /
	 *    (fcal_mhz * adc_fs_diff_q8)
	 * = (nphaseBYdecgain * 1000 * 2^8) / fcal_mhz
	 *   * afediv * 2^16 / adc_fs_diff_q8
	 */
	adc_fs_diff_q8 = adc_outn_fs_q8 - adc_outp_fs_q8;

	/* Protect against division by zero */
	if (adc_fs_diff_q8 == 0) {
		PHY_ERROR(("wl%d: %s core %d: Zero FS difference!\n",
			pi->sh->unit, __FUNCTION__, core));
		return 0;
	}

	/* Scale numerator: num_phases * dec_gain * 1000 * 2^8 / fcal_mhz
	 * max num_lo value bitwidth is 29
	 */
	num_lo = (nphaseBYdecgain * 1000) << 8;
	cal_result_q16 = num_lo / fcal_mhz;

	/* Denominator: * afediv * 2^16 / adc_fs_diff_q8 */
	numerator_scaled = ((uint64)cal_result_q16 * afediv_div_ratio) << 16;
	num_hi = (uint32)(numerator_scaled >> 32);
	num_lo = (uint32)(numerator_scaled & 0xFFFFFFFF);
	math_uint64_divide(&cal_result_q16, num_hi, num_lo,
		(uint32)adc_fs_diff_q8);

	PHY_CAL(("Core%d cal_result_q16 = 0x%x (approx %u.%05u e-9)\n",
		core, cal_result_q16,
		(uint16)(cal_result_q16 >> 16),
		(uint16)(((cal_result_q16 & 0xffff) * 100000) >> 16)));

	return cal_result_q16;
}

/* VCRO ADC full-scale calibration - main function */
static void
wlc_phy_radio30732_vcro_adc_fs_cal_main(phy_info_t *pi, uint8 cores_bitmap,
	uint8 vcro_mode, bool use_i_rail, uint32 fcal_mhz, uint16 fc_div_ratio,
	uint16 dcdac_offset_q8, adc_cal_result_t *results)
{
	uint8 core;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Force RF gain */
	wlc_phy_force_rfgain_8nm(pi, 3, 9, FALSE);

	FOREACH_CORE(pi, core) {
		if (!(cores_bitmap & (1 << core))) {
			continue;
		}

		results[core].cal_result_q16 =
			wlc_phy_radio30732_vcro_adc_fs_cal_core(pi, core,
				vcro_mode, use_i_rail, fcal_mhz, fc_div_ratio,
				dcdac_offset_q8, FALSE);
		results[core].valid = TRUE;
	}

	/* Release RF gain force */
	wlc_phy_force_rfgain_8nm(pi, -1, -1, FALSE);
}

/* ADC calibration main function */
static void
wlc_phy_radio30732_adc_cal_main(phy_info_t *pi, uint8 cores_bitmap,
	uint8 cal_mode, bool use_i_rail, bool bypass_dc,
	uint16 dcdac_offset_q8)
{
	uint8 core, vcro_mode, bwIdx;
	uint16 fc_div_ratio;
	uint16 k_2d, cal_div_ratio;
	uint32 fcal_mhz;
	uint32 temp;
	uint32 adc_scale_value_raw;
	uint16 adc_scale_value;
	uint16 origRfctrlOverrideLpfCT[PHY_CORE_MAX];
	uint16 origRfctrlCoreRCDACBuf[PHY_CORE_MAX];
	adc_cal_result_t cal_results[PHY_CORE_MAX];
	bool use_rx_cal = FALSE;
	const chan_info_radio30732_pll_t *chan_info;

	phy_ac_radio_data_t *data = pi->u.pi_acphy->radioi->data;

	/* Calibration parameters by VCRO mode
	 * k values in .2d format (2 decimals):
	 * 2.37 -> 237, 2.0 -> 200, 1.0 -> 100
	 */
	const uint16 k_2d_tbl[5] = {237, 237, 200, 200, 100};
	const uint8 afediv_div_ratio_tbl[5] = {8, 4, 4, 2, 2};

	/* Fixed cal results for bypass mode in Q16 format
	 * 9.09e-11 -> 5957e-9, 9.35e-11 -> 6127e-9, 9.43e-11 -> 6180e-9,
	 * 9.91e-11 -> 6494e-9, 1.04e-10 -> 6815e-9
	 */
	const uint32 fixed_cal_results_q16[5] =
		{5957, 6127, 6180, 6494, 6815};

	PHY_TRACE(("wl%d: %s mode %d\n", pi->sh->unit, __FUNCTION__,
		cal_mode));

	bwIdx = CHSPEC_IS20(pi->radio_chanspec) ? 0 :
		CHSPEC_IS40(pi->radio_chanspec) ? 1 :
		CHSPEC_IS80(pi->radio_chanspec) ? 2 : 3;

	if (cal_mode == 0) {
		/* RX mode */
		vcro_mode = bwIdx;
		fc_div_ratio = phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_rx;
	} else if (cal_mode == 1) {
		/* DPD mode */
		if (bwIdx <= 1) {
			vcro_mode = 2;
		} else if (phy_ac_chanmgr_mdpd_en_status(pi)) {
			// for mDPD phybw = 80M & 160M, use vcro_mode = 4
			vcro_mode = 4;
		} else {
			// for WBPAPD phybw = 80M & 160M, use vcro_mode = $def(phybw)
			vcro_mode = bwIdx;
		}
		fc_div_ratio = phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_dpdcal;
	} else {
		/* TSSI mode */
		vcro_mode = 0;
		fc_div_ratio = phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_tssi;

		/* Check if we can use same ADC scale as RX */
		if ((fc_div_ratio ==
			phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_rx) &&
			(bwIdx == 0)) {
			use_rx_cal = TRUE;
		}
	}

	if (!use_rx_cal) {
		k_2d = k_2d_tbl[vcro_mode];
		cal_div_ratio = afediv_div_ratio_tbl[vcro_mode];

		/* Override ADC bandwidth */
		FOREACH_CORE(pi, core) {
			origRfctrlOverrideLpfCT[core] =
				READ_PHYREGCE(pi, RfctrlOverrideLpfCT, core);
			origRfctrlCoreRCDACBuf[core] =
				READ_PHYREGCE(pi, RfctrlCoreRCDACBuf, core);
		}
		wlc_phy_compactRF_rxadc_bw_setup(pi, vcro_mode, TRUE);

		/* Set AFE divider ratio */
		MOD_RADIO_PLLREG_30732(pi, AFEDIV_1, 0, afediv0,
			fc_div_ratio);
		/* Enable AFE divider override */
		MOD_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, 0, ovr_afediv0, 0x1);

		/* AFE reset */
		wlc_phy_radio30732_afe_reset(pi);

		/* ADC reset */
		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30732(pi, VCRO_OVR_0, core,
				ovr_rx5g_adc_vcro_in_en, 0x1);
			MOD_RADIO_REG_30732(pi, VCRO_8, core, rx5g_adc_vcro_in_en, 0x0);
			MOD_RADIO_REG_30732(pi, VCRO_8, core, rx5g_adc_vcro_in_en, 0x1);
		}

		fcal_mhz = wlc_phy_chan2freq_30732(pi,
			pi->radio_chanspec, &chan_info);

		/* Initialize results */
		FOREACH_CORE(pi, core) {
			cal_results[core].valid = FALSE;
			cal_results[core].cal_result_q16 =
				fixed_cal_results_q16[vcro_mode];
		}

		/* Run calibration or use bypass values */
		if (!bypass_dc) {
			wlc_phy_radio30732_vcro_adc_fs_cal_main(pi,
				cores_bitmap, vcro_mode, use_i_rail, fcal_mhz, fc_div_ratio,
				dcdac_offset_q8, cal_results);
		}

		/* Calculate and write ADC scale values
		 * Formula: adc_scale = k * cal_result * fcal_mhz * 1e6 *
		 *                      (cal_div_ratio / fc_div_ratio) * 32
		 * With k in .2d, cal_result in Q16/1e9:
		 * adc_scale = (k_2d/100 * cal_result_q16/2^16/1e9 * fcal_mhz * 1e6 *
		 *              cal_div_ratio * 32) / fc_div_ratio
		 *           = (k_2d * cal_result_q16/2^11/1e5 * fcal_mhz *
		 *              cal_div_ratio) / fc_div_ratio
		 * Ex:       = (237/100 * 5957/2^16/1e9 * 5825 * 1e6 *
		 *              cal_div_ratio * 32) / fc_div_ratio
		 *           = (237 * 5957/2^11/1e5 * 5825 *
		 *              cal_div_ratio) / fc_div_ratio
		 * Simplify to avoid overflow:
		 * = ((k_2d * cal_result_q16) >> 11 * fcal_mhz * cal_div_ratio) /
		 *   (fc_div_ratio * 1e5)
		 */
		FOREACH_CORE(pi, core) {
			if (!(cores_bitmap & (1 << core))) {
				continue;
			}

			/* Calculate in steps to avoid overflow, rounding */
			temp = (k_2d * cal_results[core].cal_result_q16 + 1024) >> 11;
			temp = (temp * fcal_mhz * cal_div_ratio) / fc_div_ratio;
			adc_scale_value_raw = (temp + 50000) / 100000;
			adc_scale_value = (uint16)(adc_scale_value_raw & 0xffff);

			/* Write to LUT 0x28 */
			WRITE_RADIO_REG_30732(pi, TABLENUMBER, core, 0x28);

			if (cal_mode == 0) {
				/* RX mode */
				PHY_CAL(("Core%d ADC Scale (RX mode): %d\n",
					core, adc_scale_value));
				WRITE_RADIO_REG_30732(pi, TABLEINDEX, core,
					bwIdx);
				WRITE_RADIO_REG_30732(pi, TABLEDATA, core,
					adc_scale_value);
				/* SW WAR for 6719B0 radio LUT write */
				READ_RADIO_REG_30732(pi, TABLEDATA, core);

				data->vcro_adc_scale[0][core] = adc_scale_value;
				data->vcro_adc_scale_tssifrac[core] =
					(temp >> 1) - adc_scale_value * 50000;
			} else if (cal_mode == 1) {
				/* DPD mode */
				PHY_CAL(("Core%d ADC Scale (DPD mode): %d\n",
					core, adc_scale_value));
				WRITE_RADIO_REG_30732(pi, TABLEINDEX, core,
					vcro_mode);
				WRITE_RADIO_REG_30732(pi, TABLEDATA, core,
					adc_scale_value);
				/* SW WAR for 6719B0 radio LUT write */
				READ_RADIO_REG_30732(pi, TABLEDATA, core);
				if (vcro_mode == 4) {
					WRITE_RADIO_REG_30732(pi, TABLEINDEX, core, 9);
					WRITE_RADIO_REG_30732(pi, TABLEDATA, core, adc_scale_value);
					READ_RADIO_REG_30732(pi, TABLEDATA, core);
				}

				data->vcro_adc_scale[1][core] = adc_scale_value;
			} else {
				/* TSSI mode */
				PHY_CAL(("Core%d ADC Scale (TSSI mode): %d\n",
					core, adc_scale_value));
				/* low-rate TSSI 20MHz indexing 16+0 always */
				WRITE_RADIO_REG_30732(pi, TABLEINDEX, core, 16);
				WRITE_RADIO_REG_30732(pi, TABLEDATA, core, adc_scale_value);
				/* SW WAR for 6719B0 radio LUT write */
				READ_RADIO_REG_30732(pi, TABLEDATA, core);

				data->vcro_adc_scale[2][core] = adc_scale_value;
				data->vcro_adc_scale_tssifrac[core] =
					(temp >> 1) - adc_scale_value * 50000;
			}
		}

		/* Remove ADC bandwidth override */
		FOREACH_CORE(pi, core) {
			WRITE_PHYREGCE(pi, RfctrlOverrideLpfCT, core,
				origRfctrlOverrideLpfCT[core]);
			WRITE_PHYREGCE(pi, RfctrlCoreRCDACBuf, core,
				origRfctrlCoreRCDACBuf[core]);
		}
	} else {
		/* Use same scale as RX mode */
		FOREACH_CORE(pi, core) {
			if (!(cores_bitmap & (1 << core))) {
				continue;
			}

			WRITE_RADIO_REG_30732(pi, TABLENUMBER, core, 0x28);
			WRITE_RADIO_REG_30732(pi, TABLEINDEX, core, bwIdx);
			adc_scale_value = READ_RADIO_REG_30732(pi, TABLEDATA, core);

			/* low-rate TSSI 20MHz indexing 16+0 always */
			WRITE_RADIO_REG_30732(pi, TABLEINDEX, core, 16);
			WRITE_RADIO_REG_30732(pi, TABLEDATA, core, adc_scale_value);
			/* SW WAR for 6719B0 radio LUT write */
			READ_RADIO_REG_30732(pi, TABLEDATA, core);

			PHY_CAL(("Core%d TSSI mode: Using RX scale %d\n",
				core, adc_scale_value));

			data->vcro_adc_scale[2][core] = adc_scale_value;
		}
	}
}

void wlc_phy_radio30732_afe_reset(phy_info_t *pi)
{
	/* AFE reset */
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_5, 0, afediv0_pu_outbuf_rst, 0x1);
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, 0,
		ovr_afediv0_pu_outbuf_rst, 0x1);
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, 0,
		ovr_afediv0_arst_fromPHY, 0x1);
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_5, 0, afediv0_arst_fromPHY, 0x0);
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_5, 0, afediv0_arst_fromPHY, 0x1);
	OSL_DELAY(1); //nsleep 100
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_5, 0, afediv0_arst_fromPHY, 0x0);
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, 0,
		ovr_afediv0_arst_fromPHY, 0x0);
}

/* Save VCRO ADC setup registers for all cores.
 * Used by calmgr to save state before calibrations run on all cores.
 */
void
wlc_phy_radio30732_vcro_adc_setup_save(phy_info_t *pi, uint8 cores_bitmap)
{
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_CAL(("wl%d: %s cores_bitmap=0x%x\n",
		pi->sh->unit, __FUNCTION__, cores_bitmap));

	FOREACH_CORE(pi, core) {
		if (!(cores_bitmap & (1 << core))) {
			continue;
		}
		ri->vcro_8_save[core] = READ_RADIO_REG_30732(pi, VCRO_8, core);
		ri->vcro_ovr_0_save[core] =
			READ_RADIO_REG_30732(pi, VCRO_OVR_0, core);
	}
}

/* Restore VCRO ADC setup registers for all cores.
 * Used by calmgr to restore state after calibrations complete.
 */
void
wlc_phy_radio30732_vcro_adc_setup_restore(phy_info_t *pi, uint8 cores_bitmap)
{
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_CAL(("wl%d: %s cores_bitmap=0x%x\n",
		pi->sh->unit, __FUNCTION__, cores_bitmap));

	FOREACH_CORE(pi, core) {
		if (!(cores_bitmap & (1 << core))) {
			continue;
		}
		WRITE_RADIO_REG_30732(pi, VCRO_8, core, ri->vcro_8_save[core]);
		WRITE_RADIO_REG_30732(pi, VCRO_OVR_0, core,
			ri->vcro_ovr_0_save[core]);
	}
}

/* Setup VCRO ADC for all cores.
 * This function powers up the ADC and enables VCRO input for calibrations.
 * Can be called by AFE cal internally or by calmgr for all-core calibrations.
 */
void
wlc_phy_radio30732_vcro_adc_setup(phy_info_t *pi, uint8 cores_bitmap)
{
	uint8 core;

	PHY_CAL(("wl%d: %s cores_bitmap=0x%x\n",
		pi->sh->unit, __FUNCTION__, cores_bitmap));

	/* Setup radio registers for all cores in bitmap */
	FOREACH_CORE(pi, core) {
		if (!(cores_bitmap & (1 << core))) {
			continue;
		}

		/* ADC power up */
		MOD_RADIO_REG_30732(pi, VCRO_8, core, rx5g_adc_ich_pu, 1);
		MOD_RADIO_REG_30732(pi, VCRO_8, core, rx5g_adc_qch_pu, 1);
		MOD_RADIO_REG_30732(pi, VCRO_8, core, rx5g_adc_vcro_pu, 1);
		MOD_RADIO_REG_30732(pi, VCRO_OVR_0, core, ovr_rx5g_adc_ich_pu, 1);
		MOD_RADIO_REG_30732(pi, VCRO_OVR_0, core, ovr_rx5g_adc_vcro_pu, 1);
	}
}

/* Main AFE calibration entry point */
void
wlc_phy_radio30732_afecal(phy_info_t *pi)
{
	uint8 core, max_chains;
	uint16 rfctrlIntc[PHY_CORE_MAX];
	/* Local copy of phyrxchains & EnTx bits before overwrite */
	uint8 enRx = 0;
	uint8 enTx = 0;
	bool save_rxchain = FALSE;
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	/* Save rfctrlIntc value before rfseq setting */
	FOREACH_CORE(pi, core)
		rfctrlIntc[core] = READ_PHYREGCE(pi, RfctrlIntc, core);

	/* Disable PA during rfseq setting */
	FOREACH_CORE(pi, core) {
		MOD_PHYREGCE(pi, RfctrlIntc, core, override_ext_pa, 1);
		MOD_PHYREGCE(pi, RfctrlIntc, core, ext_5g_papu, 0);
	}

	/* Save and overwrite chains, Cals over all possible Tx/Rx cores */
	max_chains = stf_shdata->hw_phytxchain | stf_shdata->hw_phyrxchain;

	/* Save and overwrite chains if needed */
	if (stf_shdata->phyrxchain != stf_shdata->hw_phyrxchain) {
		wlc_phy_update_rxchains((wlc_phy_t *)pi, &enRx, &enTx, max_chains, max_chains);
		save_rxchain = TRUE;
	}

	/* Save radio and PLL registers */
	phy_ac_reg_cache_save(pi_ac, RADIOREGS_AFECAL);
	wlc_phy_radio30732_afe_cal_pllreg_save(pi, TRUE);

	/* Setup radio registers for all cores. */
	wlc_phy_radio30732_vcro_adc_setup(pi, max_chains);

	/* Run ADC calibration for all modes
	 * dcdac_offset = 1.0 -> 256 in Q8 format
	 */

	/* RX mode (cal_mode=0), I-rail, bypass_dc=0, dcdac_offset=1.0 */
	wlc_phy_radio30732_adc_cal_main(pi, max_chains, 0, TRUE, FALSE,
		256);

	if (PHY_PAPDEN(pi)) {
		/* DPD mode (cal_mode=1), I-rail, bypass_dc=0, dcdac_offset=1.0 */
		wlc_phy_radio30732_adc_cal_main(pi, max_chains, 1, TRUE, FALSE,
			256);
	}

	/* TSSI mode (cal_mode=2), I-rail, bypass_dc=0, dcdac_offset=1.0 */
	wlc_phy_radio30732_adc_cal_main(pi, max_chains, 2, TRUE, FALSE,
		256);

	/* Restore radio and PLL registers */
	phy_ac_reg_cache_restore(pi_ac, RADIOREGS_AFECAL);
	wlc_phy_radio30732_afe_cal_pllreg_save(pi, FALSE);

	/* Restore Rx and Tx chains */
	if (save_rxchain)
		wlc_phy_restore_rxchains((wlc_phy_t *)pi, enRx, enTx);

	/* Restore rfctrlIntc value after rfseq setting */
	FOREACH_CORE(pi, core)
		WRITE_PHYREGCE(pi, RfctrlIntc, core, rfctrlIntc[core]);
}

void
wlc_phy_radio30732_afe_cal_main(phy_info_t *pi)
{
	/* Alias to the main AFE cal function */
	wlc_phy_radio30732_afecal(pi);
}

/* static void */
/* wlc_phy_radio30732_afe_cal_reg_save(phy_info_t *pi, bool save, uint8 core) */
/* } */

/* static void */
/* wlc_phy_radio30732_afe_cal_setup(phy_info_t *pi, uint8 core, uint8 num_adc_rails) */
/* } */

void
wlc_phy_radio30732_papd_pllreg_save(phy_info_t *pi, bool save)
{
	uint8 pllcore;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	if (save) {
		pllcore = 0;
		ri->RFP_misc_3[pllcore] = READ_RADIO_PLLREG_30732(pi,
			MISC_3, pllcore);
		ri->RFP_misc_8[pllcore] = READ_RADIO_PLLREG_30732(pi,
			MISC_8, pllcore);
		ri->RFP_misc_ovr_0[pllcore] = READ_RADIO_PLLREG_30732(pi,
			MISC_OVR_0, pllcore);
		ri->RFP_afediv_3[pllcore] = READ_RADIO_PLLREG_30732(pi,
			AFEDIV_3, pllcore);
	} else {
		pllcore = 0;
		WRITE_RADIO_PLLREG_30732(pi, MISC_3, pllcore,
			ri->RFP_misc_3[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, MISC_8, pllcore,
			ri->RFP_misc_8[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, MISC_OVR_0, pllcore,
			ri->RFP_misc_ovr_0[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, AFEDIV_3, pllcore,
			ri->RFP_afediv_3[pllcore]);
	}
}

void
wlc_phy_radio30732_rx_iq_cal_pllreg_save(phy_info_t *pi, bool save)
{
	uint8 pllcore;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	if (save) {
		pllcore = 0;
		ri->RFP_misc_3[pllcore] = READ_RADIO_PLLREG_30732(pi,
			MISC_3, pllcore);
		ri->RFP_misc_8[pllcore] = READ_RADIO_PLLREG_30732(pi,
			MISC_8, pllcore);
		ri->RFP_lo5g_1[pllcore] = READ_RADIO_PLLREG_30732(pi,
			LO5G_1, pllcore);
		ri->RFP_misc_ovr_0[pllcore] = READ_RADIO_PLLREG_30732(pi,
			MISC_OVR_0, pllcore);
	} else {
		pllcore = 0;
		WRITE_RADIO_PLLREG_30732(pi, MISC_3, pllcore,
			ri->RFP_misc_3[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, MISC_8, pllcore,
			ri->RFP_misc_8[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, LO5G_1, pllcore,
			ri->RFP_lo5g_1[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, MISC_OVR_0, pllcore,
			ri->RFP_misc_ovr_0[pllcore]);
	}
}

void
wlc_phy_radio30732_afe_cal_pllreg_save(phy_info_t *pi, bool save)
{
	uint8 pllcore;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	pllcore = 0;
	if (save) {
		ri->RFP_afediv_1[pllcore] =
			READ_RADIO_PLLREG_30732(pi, AFEDIV_1, pllcore);
		ri->RFP_afediv_ovr_0[pllcore] =
			READ_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, pllcore);
		ri->RFP_afediv_5[pllcore] =
			READ_RADIO_PLLREG_30732(pi, AFEDIV_5, pllcore);
	} else {
		WRITE_RADIO_PLLREG_30732(pi, AFEDIV_1, pllcore,
			ri->RFP_afediv_1[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, pllcore,
			ri->RFP_afediv_ovr_0[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, AFEDIV_5, pllcore,
			ri->RFP_afediv_5[pllcore]);
	}
}

void
wlc_phy_radio30732_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount, bool wbcal)
{
}

void
wlc_phy_radio30732_adc_offset_gain_cal(phy_info_t *pi, bool wbcal, int8 cal_core)
{
}

static void
wlc_phy_radio30732_afe_list(phy_info_t *pi, chanspec_t chanspec)
{
	const chan_afediv5G_t *chan_afediv;
	uint16 rxadc_div = 0;
	uint16 tssiadc_div = 0;
	uint16 adcdiv_tssi = 0;
	bool  low_rate_tssi = pi->u.pi_acphy->sromi->srom_low_adc_rate_en;

	/* Get the AFE divide ratio's from tuning file */
	wlc_phy_radio30732_get_afe_div(pi, chanspec, &chan_afediv);

	rxadc_div = chan_afediv->mc_adc_div;
	tssiadc_div = chan_afediv->tssi_adc_div;

	if (low_rate_tssi) {
		adcdiv_tssi = tssiadc_div;
	} else {
		adcdiv_tssi = rxadc_div;
	}
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_TSSI_MODE, 0, afediv_tssi_div_value, adcdiv_tssi);
	MOD_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, 0, ovr_afediv0, 0);
}

void
wlc_phy_radio30732_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal)
{
}

void
wlc_phy_radio30732_set_tx_notch(phy_info_t *pi)
{
}

void
wlc_phy_radio30732_powerup_RFPll(phy_info_t *pi, uint core, bool pwrup)
{
	/* proc 30732_powerup_RFPll */
	uint8 pupd = pwrup ? 1 : 0;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (core == 0) {
		if (pwrup) {
			MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_MMD_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_MMD_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_int_div_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_int_div_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_DSM_rstb, 0x1);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_DSM_rstb, 0x1);
		}

		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_ctr_ldo_pu, pupd);
		/* type2 supply */
		MOD_RADIO_PLLREG_30732(pi, PLL5G_47, 0, PLL_5g_spurcal_ADC_en, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_45, 0, PLL_5g_tempco_digi_filter_rst_n, 0x0);
		/* type2 path reset */
		MOD_RADIO_PLLREG_30732(pi, PLL5G_46, 0, PLL_5g_ctr_pulse0, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_47, 0, PLL_5g_ctr_pulse1, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_47, 0, PLL_5g_ctr_pulse2, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_47, 0, PLL_5g_ctr_pulse3, pupd);

		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_PFD_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_Xtal_buf_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_PFD_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_Xtal_buf_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_clk_cal_up,
			ISSIM_ENAB(pi->sh->sih) ? 0x0 : pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_VCOCAL_rstb, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_VCOCAL_rstb, 0x0);

		/* LDO reset */
		WRITE_RADIO_PLLREG_30732(pi, PLL5G_44, 0, 0x31D);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_ctr_ldo_bias_rst, 0x1);
		OSL_DELAY(10);
		WRITE_RADIO_PLLREG_30732(pi, PLL5G_44, 0, 0x200);

		/* VCO */
		MOD_RADIO_PLLREG_30732(pi, PLL5G_45, 0, PLL_5g_DSM_rst_n_sel, 0x0);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_ctr_bias_midrail_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_ctr_buf_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_ctr_core_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_ctr_var_bias_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_ctr_ibias_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_ctr_pll_buf_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_ctr_buf_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_ctr_var_bias_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_ctr_ibias_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_ctr_core_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_ctr_pll_buf_pu, 0x1);

		/* MMD */
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_mmd_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_44, 0, PLL_5g_int_div_Div6_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_DSM_synth_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_1, 0, ovr_PLL_5g_mmd_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_int_div_Div6_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_DSM_synth_pu, 0x1);

		/* ADC pu and its reset */
		MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_adc_bias_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_0, 0, ovr_PLL_5g_adc_bias_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_45, 0, PLL_5g_preamp_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_1, 0, ovr_PLL_5g_preamp_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_45, 0, PLL_5g_reset_adc, pupd);
		MOD_RADIO_PLLREG_30732(pi, PLL5G_OVR_1, 0, ovr_PLL_5g_reset_adc, 0x1);

		if (pwrup) {
			MOD_RADIO_PLLREG_30732(pi, PLL5G_43, 0, PLL_5g_VCOCAL_rstb, 0x1);
			OSL_DELAY(2);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_45, 0, PLL_5g_reset_adc, 0x0);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_45, 0,
				PLL_5g_tempco_digi_filter_rst_n, 0x1);

			/* type2 path reset */
			MOD_RADIO_PLLREG_30732(pi, PLL5G_46, 0, PLL_5g_ctr_pulse0, 0x0);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_47, 0, PLL_5g_ctr_pulse1, 0x0);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_47, 0, PLL_5g_ctr_pulse2, 0x0);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_47, 0, PLL_5g_ctr_pulse3, 0x0);
		}

		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_27, 0, LOGEN5g_VCO_ldo_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_27, 0, LOGEN5g_VCO_ldoref_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_TXLO_ldo_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_27, 0, LOGEN5g_VCO_ctr_var_bias_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0,
			ovr_LOGEN5g_VCO_ctr_var_bias_pu, 0x1);

		/* LDO reset */
		if (pwrup) {
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_VCO_ldo_bias_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_27, 0,
				LOGEN5g_VCO_ctr_var_bias_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_TXLO_ldo_bias_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0,
				ovr_LOGEN5g_VCO_ldo_bias_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0,
				ovr_LOGEN5g_VCO_ctr_var_bias_rst, 0x1);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0,
				ovr_LOGEN5g_TXLO_ldo_bias_rst, 0x1);

			OSL_DELAY(10);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_VCO_ldo_bias_rst, 0x0);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_27, 0,
				LOGEN5g_VCO_ctr_var_bias_rst, 0x0);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_TXLO_ldo_bias_rst, 0x0);
		}

		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_PLL_div_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0, ovr_LOGEN5g_PLL_div_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_PLL_xor_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0, ovr_LOGEN5g_PLL_xor_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_PLL_opamp_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0, ovr_LOGEN5g_PLL_opamp_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LO5G_1, 0, LOGEN5g_VCO_buf_LO_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LO5G_OVR_0, 0, ovr_LOGEN5g_VCO_buf_LO_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_VCO_core_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0, ovr_LOGEN5g_VCO_core_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_27, 0, LOGEN5g_VCO_pll_buf_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0, ovr_LOGEN5g_VCO_pll_buf_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_PLL_vcobuf_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0, ovr_LOGEN5g_PLL_vcobuf_pu, 0x1);

		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_VCOCAL_clk_cal_up, pupd);
		MOD_RADIO_PLLREG_30732(pi, LO5G_1, 0, LOGEN5g_VCOCAL_Xtal_buf_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LO5G_OVR_0, 0, ovr_LOGEN5g_VCOCAL_Xtal_buf_pu, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_VCO_buf_VCOCAL_pu, pupd);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_OVR_0, 0, ovr_LOGEN5g_VCOCAL_rstb, 0x1);
		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_VCOCAL_rstb, 0x0);

		MOD_RADIO_PLLREG_30732(pi, LOGEN5G_26, 0, LOGEN5g_VCOCAL_rstb, 0x1);
	} /* end if (core == 0) */
}

void
wlc_phy_radio30732_pu_rx_core(phy_info_t *pi, uint core, uint ch, bool restore)
{
}

void wlc_phy_radio30732_afediv_pu(phy_info_t *pi, uint8 pll_core, bool pwrup)
{
}

void wlc_phy_radio30732_afediv_control(phy_info_t *pi, uint8 mode)
{
}

void wlc_phy_radio30732_pll_logen_pu_sel(phy_info_t *pi, uint8 mode_p1c, uint8 pll_core)
{
}

void wlc_phy_radio30732_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool zwdfs, bool restore)
{
}

void wlc_phy_radio30732_refdoubler_delay_cal(phy_info_t *pi)
{
}

void wlc_phy_radio30732_vco2afeclk_remove(phy_info_t *pi)
{
}

void wlc_phy_radio30732_vco2afeclk(phy_info_t *pi, uint8 vco_dac_div, uint8 vco_adc_div1)
{
}

void wlc_phy_radio30732_load_tbl(phy_info_t *pi)
{
	uint8 lutidx;

	wlc_phy_radio30732_readovr_state(pi, 1);

	/* Choose the right table to use */
	switch (RADIOREV(pi->pubpi->radiorev)) {
		case 0:
		case 1:
			for (lutidx = 0; lutidx < LUT_30732_LUT2RDIG_GENERIC_REV1_NUM_TBLS;
				lutidx++) {
				wlc_phy_radio30732_lut_write_array(pi,
					lut_30732_generic_rev1[lutidx].LUT_ADDR,
					lut_30732_generic_rev1[lutidx].LUT_LEN,
					lut_30732_generic_rev1[lutidx].LUT_VAL,
					lut_30732_generic_rev1[lutidx].LUT_TYPE,
					TRUE, TRUE, TRUE);
			}
			break;
                 default:
			PHY_ERROR(("wl%d: %s: Unsupported radio revision %d\n",
			pi->sh->unit, __FUNCTION__, RADIOREV(pi->pubpi->radiorev)));
			ASSERT(FALSE);
	}

	wlc_phy_radio30732_readovr_restore(pi);
}

void
wlc_phy_radio30732_lut_write_array(phy_info_t *pi, uint16 address,
	uint16 array_size, const uint16 *values, uint8 lut_core_num,
	bool use_broadcast, bool reverse_order, bool sw_war)
{
	uint16 idx;
	uint8 core;
	if (lut_core_num == LUT_30732_ALL_CORES) {
		if (use_broadcast) {
			WRITE_RADIO_ALLREG_30732(pi, TABLENUMBER, address);
			for (idx = 0; idx < array_size; idx++) {
				WRITE_RADIO_ALLREG_30732(pi, TABLEINDEX,
					reverse_order ? array_size - idx - 1 : idx);
				WRITE_RADIO_ALLREG_30732(pi, TABLEDATA, values[idx]);
				if (sw_war) {
					READ_RADIO_ALLREG_30732(pi, TABLEDATA);
				}
			}
		} else {
			FOREACH_CORE(pi, core) {
				WRITE_RADIO_REG_30732(pi, TABLENUMBER, core, address);
				for (idx = 0; idx < array_size; idx++) {
					WRITE_RADIO_REG_30732(pi, TABLEINDEX, core,
						reverse_order ? array_size - idx - 1 : idx);
					WRITE_RADIO_REG_30732(pi, TABLEDATA, core, values[idx]);
					if (sw_war) {
						READ_RADIO_REG_30732(pi, TABLEDATA, core);
					}
				}
			}
		}
	} else {
		WRITE_RADIO_REG_30732(pi, TABLENUMBER, lut_core_num, address);
		for (idx = 0; idx < array_size; idx++) {
			WRITE_RADIO_REG_30732(pi, TABLEINDEX, lut_core_num,
				reverse_order ? array_size - idx - 1 : idx);
			WRITE_RADIO_REG_30732(pi, TABLEDATA, lut_core_num, values[idx]);
			if (sw_war) {
				READ_RADIO_REG_30732(pi, TABLEDATA, lut_core_num);
			}
		}
	}
}

void
wlc_phy_radio30732_get_afe_div(phy_info_t *pi, chanspec_t chanspec,
	const chan_afediv5G_t **chan_afediv)
{
	uint32 index;
	uint32 tbl_len = 0;
	const chan_afediv5G_t *p_chan_afediv_tbl = NULL;
	uint8 channel = CHSPEC_CHANNEL(chanspec);

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Choose the right table to use */
	tbl_len = phy_get_chan_afediv_tbl_30732(pi, &p_chan_afediv_tbl);
	for (index = 0; index < tbl_len && p_chan_afediv_tbl[index].channel != channel;
		index++);
	if (index >= tbl_len) {
		PHY_ERROR(("wl%d: %s: channel %d not found in afediv table\n",
			pi->sh->unit, __FUNCTION__, channel));
		if (!PHY_ISSIM_ENAB(pi->sh->sih)) {
			/* Do not assert on QT since we leave the tables empty on purpose */
			ASSERT(index < tbl_len);
		}
	}
	*chan_afediv = p_chan_afediv_tbl + index;
}

int
wlc_phy_radio30732_get_pll_tune(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio30732_pll_tune_t **pll_tune)
{
	uint32 index;
	uint32 tbl_len = 0;
	const chan_info_radio30732_pll_t *p_chan_pll_tbl = NULL;
	uint16 freq;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	freq = wf_channel2mhz(CHSPEC_CHANNEL(chanspec), WF_CHAN_FACTOR_5_G);

	tbl_len = phy_get_chan_pll_tune_tbl_30732(pi, &p_chan_pll_tbl);

	for (index = 0; index < tbl_len &&
		p_chan_pll_tbl[index].freq != freq; index++);

	if (index >= tbl_len) {
		PHY_ERROR(("wl%d: %s: freq %d not found in PLL tune table\n",
			pi->sh->unit, __FUNCTION__, freq));
		if (!PHY_ISSIM_ENAB(pi->sh->sih)) {
			ASSERT(index < tbl_len);
		}
		return -1;
	}

	*pll_tune = &(p_chan_pll_tbl[index].pll_tune);
	return 0;
}

/* TCL proc 30732_rf_bbpll_config computes these values at runtime from lo_freq via a
 * cubic VCO-band curve fit and an ndiv division; since BBPLL is only ever configured
 * at the current channel's LO (+5MHz cal tone offset, TCL proc 30732_dfs_iqcal_LO_setup),
 * the values are precomputed per-channel here, matching the pll_tune table above.
 */
int
wlc_phy_radio30732_get_bbpll_tune(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio30732_bbpll_tune_t **bbpll_tune)
{
	uint32 index;
	uint32 tbl_len = 0;
	const chan_info_radio30732_pll_t *p_chan_pll_tbl = NULL;
	uint16 freq;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	freq = wf_channel2mhz(CHSPEC_CHANNEL(chanspec), WF_CHAN_FACTOR_5_G);

	tbl_len = phy_get_chan_pll_tune_tbl_30732(pi, &p_chan_pll_tbl);

	for (index = 0; index < tbl_len &&
		p_chan_pll_tbl[index].freq != freq; index++);

	if (index >= tbl_len) {
		PHY_ERROR(("wl%d: %s: freq %d not found in PLL tune table\n",
			pi->sh->unit, __FUNCTION__, freq));
		if (!PHY_ISSIM_ENAB(pi->sh->sih)) {
			ASSERT(index < tbl_len);
		}
		return -1;
	}

	*bbpll_tune = &(p_chan_pll_tbl[index].bbpll_tune);
	return 0;
}

/* Configure and power up the BBPLL, used as the TxIQ-cal loopback core1 receiver PLL
 * on 6712A0 (TCL proc 30732_rf_bbpll_config, called from 30732_dfs_iqcal_LO_setup)
 */
void
wlc_phy_radio30732_bbpll_config(phy_info_t *pi, chanspec_t chanspec)
{
	const chan_info_radio30732_bbpll_tune_t *bbpll_tune = NULL;
	uint16 lock, lock_lost;

	if (wlc_phy_radio30732_get_bbpll_tune(pi, chanspec, &bbpll_tune) != 0) {
		PHY_ERROR(("wl%d: %s: Failed to get BBPLL tuning parameters\n",
			pi->sh->unit, __FUNCTION__));
		return;
	}

	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_resetb, 0x0);

	MOD_RADIO_PLLREG_30732(pi, BBPLL_7, 0, bbpll_i_ka, bbpll_tune->bbpll_i_ka);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_6, 0, bbpll_i_kp, bbpll_tune->bbpll_i_kp);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_6, 0, bbpll_i_ki, bbpll_tune->bbpll_i_ki);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_4, 0, bbpll_i_dco_band, bbpll_tune->bbpll_i_dco_band);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_4, 0, bbpll_i_ndiv_int, bbpll_tune->bbpll_i_ndiv_int);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_vco_fb_div2,
		bbpll_tune->bbpll_i_vco_fb_div2);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_7, 0, bbpll_i_ndiv_frac_msb,
		bbpll_tune->bbpll_i_ndiv_frac_msb);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_12, 0, bbpll_i_ndiv_frac_lsb,
		bbpll_tune->bbpll_i_ndiv_frac_lsb);

	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_ldo_analog_AON, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_ldo_dcore_AON, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_ldo_postdiv_AON, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_pll_AON, 0x1);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_resetb, 0x1);
	OSL_DELAY(2);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_resetb, 0x0);
	OSL_DELAY(2);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_resetb, 0x1);

	if (!PHY_ISSIM_ENAB(pi->sh->sih)) {
		lock = READ_RADIO_PLLREGFLD_30732(pi, BBPLL_RDBK_1, 0, bbpll_o_lock);
		lock_lost = READ_RADIO_PLLREGFLD_30732(pi, BBPLL_RDBK_1, 0, bbpll_o_lock_lost);
		if (lock != 1 || lock_lost != 0) {
			PHY_INFORM(("wl%d: %s: BBPLL not locked; lock=%d lock_lost=%d\n",
				pi->sh->unit, __FUNCTION__, lock, lock_lost));
		}
	}
}

/* Power down the BBPLL after TxIQ cal cleanup (TCL proc 30732_tx_iq_cal_cleanup_main) */
void
wlc_phy_radio30732_bbpll_powerdown(phy_info_t *pi)
{
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_ldo_analog_AON, 0x0);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_ldo_dcore_AON, 0x0);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_ldo_postdiv_AON, 0x0);
	MOD_RADIO_PLLREG_30732(pi, BBPLL_11, 0, bbpll_i_pwron_pll_AON, 0x0);
}

/* Write Main PLL tuning parameters to radio registers */
static void
wlc_phy_radio30732_pll_tune_11be(phy_info_t *pi,
	const chan_info_radio30732_pll_tune_t *pll_tune)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Write LOGEN5G registers */
	MOD_RADIO_PLLREG_30732(pi, LO5G_0, 0, LOGEN5g_VCOCAL_XtalCount16,
		pll_tune->RFP0_lo5g_0_LOGEN5g_VCOCAL_XtalCount16);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_0, 0, logen5g_vcocal_targetcount20_lsb,
		pll_tune->RFP0_logen5g_0_logen5g_vcocal_targetcount20_lsb);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_11, 0, LOGEN5g_VCOCAL_InitCap,
		pll_tune->RFP0_logen5g_11_LOGEN5g_VCOCAL_InitCap);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_11, 0, LOGEN5g_VCO_KVCO_ctrl,
		pll_tune->RFP0_logen5g_11_LOGEN5g_VCO_KVCO_ctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_12, 0, LOGEN5g_PLL_LPF1_Rctrl,
		pll_tune->RFP0_logen5g_12_LOGEN5g_PLL_LPF1_Rctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_13, 0, LOGEN5g_VCOCAL_Slope,
		pll_tune->RFP0_logen5g_13_LOGEN5g_VCOCAL_Slope);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_15, 0, LOGEN5g_PLL_lo_mode,
		pll_tune->RFP0_logen5g_15_LOGEN5g_PLL_lo_mode);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_16, 0, LOGEN5g_VCO_cap_tail_ctrl,
		pll_tune->RFP0_logen5g_16_LOGEN5g_VCO_cap_tail_ctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_19, 0, logen5g_vcocal_targetcount20_msb,
		pll_tune->RFP0_logen5g_19_logen5g_vcocal_targetcount20_msb);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_22, 0, LOGEN5g_VCO_Nbias_ctrl,
		pll_tune->RFP0_logen5g_22_LOGEN5g_VCO_Nbias_ctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_3, 0, LOGEN5g_VCOCAL_DelayEndLong,
		pll_tune->RFP0_logen5g_3_LOGEN5g_VCOCAL_DelayEndLong);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_4, 0, LOGEN5g_VCOCAL_DelayEndShort,
		pll_tune->RFP0_logen5g_4_LOGEN5g_VCOCAL_DelayEndShort);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_5, 0, LOGEN5g_VCOCAL_DelayStartCold,
		pll_tune->RFP0_logen5g_5_LOGEN5g_VCOCAL_DelayStartCold);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_6, 0, LOGEN5g_VCOCAL_DelayStartWarm,
		pll_tune->RFP0_logen5g_6_LOGEN5g_VCOCAL_DelayStartWarm);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_7, 0, LOGEN5g_VCOCAL_PauseCnt,
		pll_tune->RFP0_logen5g_7_LOGEN5g_VCOCAL_PauseCnt);

	/* Write PLL5G registers */
	MOD_RADIO_PLLREG_30732(pi, PLL5G_18, 0, pll_5g_dsm_wild_base_msb,
		pll_tune->RFP0_pll5g_18_pll_5g_dsm_wild_base_msb);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_19, 0, PLL_5g_VCOCAL_InitCap,
		pll_tune->RFP0_pll5g_19_PLL_5g_VCOCAL_InitCap);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_19, 0, pll_5g_vcocal_targetcount_msb,
		pll_tune->RFP0_pll5g_19_pll_5g_vcocal_targetcount_msb);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_2, 0, pll_5g_dsm_wild_base_lsb,
		pll_tune->RFP0_pll5g_2_pll_5g_dsm_wild_base_lsb);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_21, 0, PLL_5g_VCOCAL_Slope,
		pll_tune->RFP0_pll5g_21_PLL_5g_VCOCAL_Slope);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_28, 0, PLL_5g_VCOCAL_Overlap,
		pll_tune->RFP0_pll5g_28_PLL_5g_VCOCAL_Overlap);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_3, 0, pll_5g_vcocal_targetcount_lsb,
		pll_tune->RFP0_pll5g_3_pll_5g_vcocal_targetcount_lsb);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_30, 0, PLL_5g_ctr_cap_tail,
		pll_tune->RFP0_pll5g_30_PLL_5g_ctr_cap_tail);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_4, 0, PLL_5g_VCOCAL_XtalCount,
		pll_tune->RFP0_pll5g_4_PLL_5g_VCOCAL_XtalCount);
}

/* Setting up Av/Vmid for TSSI or tempsense purpose */
void
wlc_phy_radio30732_set_AvVmid(phy_info_t *pi, uint8 Av, uint8 Vref, uint8 Attn, uint8 core)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	uint8 Av_tbl[8] = {3, 4, 5, 6, 7, 8, 9, 10};
	Av = Av & 0x7; // make sure Av is in range [0:7], not out of bound of Av_tbl

	MOD_RADIO_REG_30732(pi, IQCAL_0, core, loopback_iqcal_voltage_mode_RinTIA,
			Av_tbl[Av]);
	MOD_RADIO_REG_30732(pi, TSSI_TIA_1, core, tia_g22_tssi, 8);
	MOD_RADIO_REG_30732(pi, ETSSI_0, core, loopback_eTSSI_att, Attn);
	MOD_RADIO_REG_30732(pi, LOOPBACK_1, core, loopback_vref_gen, Vref);
}

void
wlc_phy_radio30732_tssi_rail(phy_info_t *pi, uint8 core, bool is_i_rail)
{
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	/* save radio config before changing it */
	phy_ac_reg_cache_save(pi_ac, RADIOREGS_TSSI_RAIL);

	/* This stores off and sets Radio-Registers for Tx-iqlo-Calibration;
	 * inits & abbreviations
	 */

	if (is_i_rail) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_ich_path_on, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_qch_path_on, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx5g_adc_ich_pu, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx5g_adc_qch_pu, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, VCRO_8, core,
				rx5g_adc_ich_pu, 1)
		RADIO_REG_LIST_EXECUTE(pi, core);
	} else {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_ich_path_on, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_qch_path_on, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx5g_adc_ich_pu, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx5g_adc_qch_pu, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, VCRO_8, core,
				rx5g_adc_ich_pu, 1)
		RADIO_REG_LIST_EXECUTE(pi, core);
	}

	return;
}

void
wlc_phy_radio30732_loopback_setup(phy_info_t *pi, loopback_setup_type_radio30732_t mode, uint8 core)
{
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	/* save radio config before changing it */
	phy_ac_reg_cache_save(pi_ac, RADIOREGS_LOOPBACK);

	/* Keep the unused tables as TCL, for now */
	uint16 loopback_bias_pu[5] =                   {1, 1, 1, 1, 0};
	uint16 loopback_iqcal_or_itssi_sw_sel[5] =     {0, 0, 1, 0, 0};
	uint16 loopback_eTSSI_sw_en[5] =               {1, 0, 0, 0, 1};
	// uint16 loopback_eTSSI_att[5] =                 {0, 0, 0, 0, 0};
	// uint16 loopback_eTSSI_filt_bw_ctrl[5] =        {4, 4, 4, 4, 4};
	uint16 loopback_sel_etssi_or_itssi[5] =        {1, 0, 0, 0, 1};
	// uint16 loopback_sel_interSwap_tssi[5] =        {1, 1, 1, 1, 1};
	// uint16 loopback_iqcal_tssi_GPIO_ctrl[5] =      {0, 0, 0, 0, 0};
	uint16 loopback_vref_gen_pu[5] =               {1, 1, 0, 1, 0};
	// uint16 loopback_vref_gen[5] =                  {210, 210, 210, 210, 210};
	uint16 loopback_testbuf_PU[5] =                {1, 1, 0, 1, 0};
	// uint16 loopback_testbuf_GPIO_EN[5] =           {0, 0, 0, 0, 0};
	uint16 loopback_testbuf_sel_test_port[5] =     {1, 1, 0, 2, 1};
	// uint16 loopback_iqcal_acbuf_hpc_reset[5] =     {0, 0, 0, 0, 0};
	// uint16 loopback_iqcal_acbuf_idac[5] =          {1, 1, 1, 1, 1};
	uint16 loopback_iqcal_acbuf_pu[5] =            {0, 0, 1, 0, 0};
	uint16 loopback_iqcal2tia_sel[5] =             {0, 0, 1, 0, 0};
	// uint16 loopback_iqcal_current_mode_sel[5] =    {0, 0, 0, 0, 0};
	// uint16 loopback_iqcal_voltage_mode_sel[5] =    {0, 0, 0, 0, 0};
	uint16 loopback_iqcal_voltage_mode_RinTIA[5] = {6, 6, 1, 8, 6};
	// uint16 loopback_spares[5] =                    {0, 0, 0, 0, 0};

	RADIO_REG_LIST_START
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_bias_pu, loopback_bias_pu[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_iqcal_or_itssi_sw_sel, loopback_iqcal_or_itssi_sw_sel[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_eTSSI_sw_en, loopback_eTSSI_sw_en[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_sel_etssi_or_itssi, loopback_sel_etssi_or_itssi[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_vref_gen_pu, loopback_vref_gen_pu[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_testbuf_PU, loopback_testbuf_PU[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_4, core,
			loopback_testbuf_sel_test_port, loopback_testbuf_sel_test_port[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_iqcal_acbuf_pu, loopback_iqcal_acbuf_pu[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, LOOPBACK_6, core,
			loopback_iqcal2tia_sel, loopback_iqcal2tia_sel[mode])
		MOD_RADIO_REG_30732_ENTRY(pi, IQCAL_0, core,
			loopback_iqcal_voltage_mode_RinTIA,
			loopback_iqcal_voltage_mode_RinTIA[mode])
	RADIO_REG_LIST_EXECUTE(pi, core);

	return;
}

void
wlc_phy_radio30732_rx_bb_switch_setup(phy_info_t *pi,
	rx_bb_switch_setup_type_radio30732_t mode, uint8 core, uint8 ovrd)
{
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	/* save radio config before changing it */
	phy_ac_reg_cache_save(pi_ac, RADIOREGS_RX_BB_SWITCH);

	if (mode == loopback_setup_radio30732_rx) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_7, core,
				tia_sw_gpaio, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_sw_aux_adc, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_sw_aux_adc, 0)
		RADIO_REG_LIST_EXECUTE(pi, core);
	} else if (mode == loopback_setup_radio30732_auxpga) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_7, core,
				tia_sw_gpaio, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_sw_aux_adc, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_sw_aux_adc, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_bias_pu, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_qch_pu, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_ich_pu, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_opamp_pu, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_input_aux_bias_rst, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_input_opamp_bias_rst, ovrd)

			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_bias_pu, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_ich_pu, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_qch_pu, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_opamp_pu, 1)

			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_input_aux_bias_rst, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_input_opamp_bias_rst, 1)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_26, core,
				tia_opamp_input_bias_rst, 0)

			MOD_RADIO_REG_30732_ENTRY(pi, TIA_5, core,
				tia_g22, 8)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g22, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_12, core,
				tia_gs_aux, 0x3f)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_gs_aux, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_c22, ovrd)
			/* c22 is always zero per Mahnaz request */
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_9, core,
				tia_c22, 0);

			/* cutoff path between tia opamp1 and opamp2 */
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_9, core,
				tia_g12, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_4, core,
				tia_g21, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g12, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g21, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_20, core,
				tia_c11, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_c11, ovrd)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_3, core,
				tia_g11, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g11, ovrd)

			/* power down opamp1 */
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_20, core,
				tia_opamp1_bias, 0)
			MOD_RADIO_REG_30732_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_opamp1_bias, ovrd)
		RADIO_REG_LIST_EXECUTE(pi, core);
	} else if (mode == loopback_setup_radio30732_wbpga) {
		/* No TCL implement yet */
	} else {
		PHY_ERROR(("wl%d: %s: Unsupported mode\n",
			pi->sh->unit, __FUNCTION__));
			ASSERT(FALSE);
	}

	return;
}

/* TCL proc 30732_dfs_iqcal_LO_setup: configure and power up the BBPLL at the
 * current channel's LO + 5MHz cal tone offset, for use as the TxIQ-cal loopback
 * core1 receiver PLL. (BCM6712 has no DFS PLL/core3 - superseded by BBPLL/core1.)
 */
void
wlc_phy_radio30732_dfs_iqcal_LO_setup(phy_info_t *pi)
{
	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30732_ID));

	wlc_phy_radio30732_bbpll_config(pi, pi->radio_chanspec);
}

void
wlc_phy_radio30732_txiqcal_pllreg_save(phy_info_t *pi, bool save)
{
	uint8 pllcore = 0;
	/* reuse phy_ac_radio_info_t defined in afe_cal */
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (save) {
		ri->RFP_afediv_1[pllcore] =
			READ_RADIO_PLLREG_30732(pi, AFEDIV_1, pllcore);
		ri->RFP_afediv_ovr_0[pllcore] =
			READ_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, pllcore);
	} else {
		WRITE_RADIO_PLLREG_30732(pi, AFEDIV_1, pllcore,
			ri->RFP_afediv_1[pllcore]);
		WRITE_RADIO_PLLREG_30732(pi, AFEDIV_OVR_0, pllcore,
			ri->RFP_afediv_ovr_0[pllcore]);
	}
}

#ifdef ATE_BUILD
static void wlc_phy_radio30732_gpaio_sel_tp_by_num(phy_info_t *pi, uint8 tpnum)
{
	uint16 val1 = 0, val2 = 0, val3 = 0;

	ASSERT(tpnum < 48);
	if (tpnum < 16) {
		val1 = 1 << tpnum;
	} else if (tpnum < 32) {
		val2 = 1 << (tpnum - 16);
	} else {
		val3 = 1 << (tpnum - 32);
	}

	/* Configure test point selection */
	MOD_RADIO_REG_30732(pi, GPAIO_0, 0, gpaio_sel_15to0_port, val1);
	MOD_RADIO_REG_30732(pi, GPAIO_1, 0, gpaio_sel_31to16_port, val2);
	MOD_RADIO_REG_30732(pi, GPAIO_2, 0, gpaio_sel_47to32_port, val3);
}

void wlc_phy_radio30732_gpaio_acphy(phy_info_t *pi, wl_gpaio_option_t option, int core)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	uint8 c;
	uint16 reg_value;

	/* Power down gpaio top and other GPAIO blocks, powerdown rcal, clear all test point
	 * selection. Powering up gpaio blocks will be done inside the respective blocks.
	 */

	/* core independent registers */
	MOD_RADIO_REG_30732(pi, DTX5G_22, 0, gpaio_pu, 0x1);
	MOD_RADIO_REG_30732(pi, GPAIO_3, 0, gpaio_rcal_pu, 0x0);
	MOD_RADIO_REG_30732(pi, RCAL_1, 0, rcal_en_gpaio, 0x0);
	MOD_RADIO_REG_30732(pi, GPAIO_0, 0, gpaio_sel_15to0_port, 0x0);
	MOD_RADIO_REG_30732(pi, GPAIO_1, 0, gpaio_sel_31to16_port, 0x0);
	MOD_RADIO_REG_30732(pi, GPAIO_2, 0, gpaio_sel_47to32_port, 0x0);
	MOD_RADIO_REG_30732(pi, BG_6, 0, bg_pu_test_bgcore, 0x0);
	MOD_RADIO_REG_30732(pi, BG_3, 0, bg_gpaio_ctrl, 0x0);
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, LOGEN5G_23, 0, LOGEN5g_VCO_ldo_ctrl);
	MOD_RADIO_PLLREG_30732(pi, LOGEN5G_23, 0, LOGEN5g_VCO_ldo_ctrl, (reg_value & ~BIT0));
	MOD_RADIO_PLLREG_30732(pi, PLL5G_36, 0, PLL_5g_ctr_ldo_cntl, 0x0);
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_40, 0, PLL_5g_ctr_testpoint_sel);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_40, 0, PLL_5g_ctr_testpoint_sel, (reg_value & ~BIT0));
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_35, 0, PLL_5g_MMD_LDO_ctrl);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_35, 0, PLL_5g_MMD_LDO_ctrl, (reg_value & ~BIT0));
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_35, 0, PLL_5g_PLL_LDO_ctrl);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_35, 0, PLL_5g_PLL_LDO_ctrl, (reg_value & ~BIT0));
	MOD_RADIO_PLLREG_30732(pi, PLL5G_37, 0, PLL_5g_gpaio_sel, 0x0);
	reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_35, 1, PLL_5g_MMD_LDO_ctrl);
	MOD_RADIO_PLLREG_30732(pi, PLL5G_35, 0, PLL_5g_MMD_LDO_ctrl, (reg_value & ~BIT0));

	/* core specific registers */
	FOREACH_CORE(pi, c) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, c, wlpmu_ADC_LDO_i_test_en, 0x0);
			MOD_RADIO_REG_30732_ENTRY(pi, WLPMU_9, c, wlpmu_BB_LDO_i_test_en, 0x0);
		RADIO_REG_LIST_EXECUTE(pi, c);

		reg_value = READ_RADIO_REGFLD_30732(pi, RF, WLPMU_6, c, wlpmu_RX5G_RF_ldo_cntl);
		MOD_RADIO_REG_30732(pi, WLPMU_6, c, wlpmu_RX5G_RF_ldo_cntl, (reg_value & ~BIT0));
	}

	/* Select GPAIO test point */
	switch (option) {
		case GPAIO_OFF:
			MOD_RADIO_REG_30732(pi, DTX5G_22, 0, gpaio_pu, 0x0);
			break;
		case GPAIO_PMU_ADCLDO:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 38);
			MOD_RADIO_REG_30732(pi, WLPMU_9, core, wlpmu_ADC_LDO_i_test_en, 0x1);
			break;
		case GPAIO_PMU_BBLDO:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 38);
			MOD_RADIO_REG_30732(pi, WLPMU_9, core, wlpmu_BB_LDO_i_test_en, 0x1);
			break;
		case GPAIO_TEMPSENSE_VBG_P:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 37);
			MOD_RADIO_REG_30732(pi, BG_6, 0, bg_pu_test_bgcore, 0x1);
			MOD_RADIO_REG_30732(pi, BG_3, 0, bg_gpaio_ctrl, 0x2);
			break;
		case GPAIO_TEMPSENSE_VBE_P:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 36);
			MOD_RADIO_REG_30732(pi, BG_6, 0, bg_pu_test_bgcore, 0x1);
			MOD_RADIO_REG_30732(pi, BG_3, 0, bg_gpaio_ctrl, 0x1);
			break;
		case GPAIO_RX_LDO:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 32);
			reg_value = READ_RADIO_REGFLD_30732(pi, RF, WLPMU_6, core,
				wlpmu_RX5G_RF_ldo_cntl);
			MOD_RADIO_REG_30732(pi, WLPMU_6, core, wlpmu_RX5G_RF_ldo_cntl,
				(reg_value | BIT0));
			break;
		case GPAIO_VCO_LDO:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 1);
			reg_value = READ_RADIO_PLLREGFLD_30732(pi, LOGEN5G_23, 0,
				LOGEN5g_VCO_ldo_ctrl);
			MOD_RADIO_PLLREG_30732(pi, LOGEN5G_23, 0, LOGEN5g_VCO_ldo_ctrl,
				(reg_value | BIT0));
			break;
		case GPAIO_APLL_PFD_LDO:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 0);
			reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_35, 0,
				PLL_5g_PLL_LDO_ctrl);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_35, 0, PLL_5g_PLL_LDO_ctrl,
				(reg_value | BIT0));
			break;
		case GPAIO_APLL_MMD_LDO:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 0);
			reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_35, 0,
				PLL_5g_MMD_LDO_ctrl);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_35, 0, PLL_5g_MMD_LDO_ctrl,
				(reg_value | BIT0));
			break;
		case GPAIO_APLL_VCO_LDO:
			wlc_phy_radio30732_gpaio_sel_tp_by_num(pi, 0);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_36, 0, PLL_5g_ctr_ldo_cntl, 0x1);
			reg_value = READ_RADIO_PLLREGFLD_30732(pi, PLL5G_40, 0,
				PLL_5g_ctr_testpoint_sel);
			MOD_RADIO_PLLREG_30732(pi, PLL5G_40, 0, PLL_5g_ctr_testpoint_sel,
				(reg_value | BIT0));
			break;
		default:
			break;
	}
}
#endif /* ATE_BUILD */
