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
 * $Id: phy_ac_radio_30730.c 858666 2025-07-17 20:37:00Z $
 */

#include <typedefs.h>
#include <bcmdefs.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <bcm_math.h>
#include "phy_type_radio.h"
#include <phy_ac.h>
#include <phy_ac_radio_30730.h>
#include <phy_ac_misc.h>
#include <phy_ac_tbl.h>
#include <phy_papdcal.h>
#include <phy_type_papdcal.h>
#include <phy_tpc.h>
#include <phy_utils_reg.h>
#include <wlc_phytbl_ac.h>
#include <wlc_radioreg_30730.h>
#include <wlc_phyreg_ac.h>
#include <sbchipc.h>
#include <hndpmu.h>
#include "wlc_phytbl_30730.h"
#include "phy_ac_tpc.h"
#include "phy_ac_vcocal.h"
#include "bcmutils.h"
/* #include "phy_ac_pllconfig_30730.h" */
#include "phy_utils_var.h"
#include "phy_rstr.h"
#include <phy_stf.h>
#include <wlc_phy_shim.h>
#include "phy_ac_phy_ac_cg_mem_ctrl.h"
#include <phy_fake_reg.h>

#ifdef ATE_BUILD
#include <wl_ate.h>
#include "phy_ac_temp.h"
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
static void wlc_phy_radio30730_upd_band_related_reg(phy_info_t *pi);

#ifdef ATE_BUILD
static void wlc_phy_radio30730_gpaio_sel_tp_by_num(phy_info_t *pi, uint8 tpnum);
#endif /* ATE_BUILD */

/* macro for loading 30730 tuning table */
#define LOAD_RF_TUNING_REG_30730(pllcore, regnm, fldnm)	\
	if (pllcore == 0) { \
		MOD_RADIO_REG_30730(pi, regnm, 0, fldnm, RADIO_TUNING_REGS(RF, 0, regnm, fldnm)); \
		MOD_RADIO_REG_30730(pi, regnm, 1, fldnm, RADIO_TUNING_REGS(RF, 1, regnm, fldnm)); \
		MOD_RADIO_REG_30730(pi, regnm, 2, fldnm, RADIO_TUNING_REGS(RF, 2, regnm, fldnm)); \
		MOD_RADIO_REG_30730(pi, regnm, 3, fldnm, RADIO_TUNING_REGS(RF, 3, regnm, fldnm)); \
	} else {	\
		MOD_RADIO_REG_30730(pi, regnm, 3, fldnm, RADIO_TUNING_REGS(RF, 3, regnm, fldnm)); \
	}

/* /\* Work-arounds *\/ */
/* static void wlc_phy_radio30730_wars(phy_info_t *pi) */
/* { */
/* 	// Nothing yet. */
/* } */

void wlc_phy_radio30730_readovr_state(phy_info_t *pi, uint8 mode)
{
	/* proc 30730_readovr_state */
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

#ifdef FAKECHAN
	/* While READOVERRIDES is engaged, reads of the registers it gates return
	 * the value the radio is currently driving instead of the value last
	 * written to them. A write/mod captured in that window would record the
	 * wrong orig_val (and, for a MOD, corrupt the preserved bits of what is
	 * actually written). Nothing on the chanspec_set path enables
	 * override-read mode while fake-reg capture is active today, but that
	 * invariant isn't otherwise enforced -- assert it so a future caller
	 * can't violate it silently.
	 */
	if (mode != 0) {
		ASSERT(!phy_fake_reg_is_enabled(pi) &&
			!phy_fake_reg_is_capture_radio_only(pi));
	}
#endif /* FAKECHAN */

	FOREACH_CORE(pi, core) {
		ri->RF_readoverrides[core] = READ_RADIO_REG_30730(pi, READOVERRIDES, core);
	}
	ri->RFP_readoverrides[0] = READ_RADIO_PLLREG_30730(pi, READOVERRIDES);

	FOREACH_CORE(pi, core) {
		WRITE_RADIO_REG_30730(pi, READOVERRIDES, core, mode);
	}
	WRITE_RADIO_PLLREG_30730(pi, READOVERRIDES, mode);
}

void wlc_phy_radio30730_readovr_restore(phy_info_t *pi)
{
	/* proc 30730_readovr_restore */
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	FOREACH_CORE(pi, core) {
		WRITE_RADIO_REG_30730(pi, READOVERRIDES, core, ri->RF_readoverrides[core]);
	}
	WRITE_RADIO_PLLREG_30730(pi, READOVERRIDES, ri->RFP_readoverrides[0]);
}

void wlc_phy_radio30730_abuck_code_cal(phy_info_t *pi)
{
	/* default abuck code at 1.0V, code 0xd. To be changed from srom/nvram */
	if (pi->u.pi_acphy->sromi->srom_abuck_volt_2g == 0xff) {
		MOD_RADIO_PLLREG_30730(pi, WLPMU_7, wlpmu_VrefBB_i_abuck_code, 0xd);
	} else {
		MOD_RADIO_PLLREG_30730(pi, WLPMU_7, wlpmu_VrefBB_i_abuck_code,
			pi->u.pi_acphy->sromi->srom_abuck_volt_2g & 0xF);
	}
}

void wlc_phy_radio30730_afe_reset(phy_info_t *pi)
{
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_4, pu_outbuf_rst, 0x1);
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0, ovr_pu_outbuf_rst, 0x1);
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0, ovr_arst_fromPHY, 0x1);
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_4, arst_fromPHY, 0);
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_4, arst_fromPHY, 1);
	PHY_OSL_DELAY(pi, 1); //nsleep 100
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_4, arst_fromPHY, 0);
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0, ovr_arst_fromPHY, 0x0);
}

void wlc_phy_radio30730_dtx_reset(phy_info_t *pi)
{
	/* proc 30730_dtx_reset */
	uint8 core;
	uint8 DTX_resetSeq_mode = 0; // 0: planA, 1: planB

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (DTX_resetSeq_mode == 0) {
		PHY_INFORM(("Default DTX reset mode0:"));
		PHY_INFORM(("planA, reset will be done post PLL lock\n"));
		FOREACH_CORE(pi, core) {
			RADIO_REG_LIST_START
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_OVR_0, core,
					ovr_dtx2g_clk_op_en, 0x1)
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_OVR_1, core,
					ovr_dtx2g_rstb, 0x1)
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_OVR_2, core,
					ovr_dtx2g_inputValid, 0x1)
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_22, core,
					dtx2g_clk_op_en, 0x1)
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_22, core,
					dtx2g_rstb, 0x1)
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_25, core,
					dtx2g_inputValid, 0x0)
			RADIO_REG_LIST_EXECUTE(pi, core);
		}
		MOD_RADIO_PLLREG_30730(pi, LOGEN2G_OVR_0, ovr_logen2g_sync, 0x1);
		MOD_RADIO_PLLREG_30730(pi, LOGEN2G_3, logen2g_sync, 0x1);

		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30730(pi, DPA2G_22, core, dtx2g_clk_op_en, 0x0);
			MOD_RADIO_REG_30730(pi, DPA2G_22, core, dtx2g_rstb, 0x0);
		}
		/* LOGEN_sync should go LOW after all core reset goes LOW */
		MOD_RADIO_PLLREG_30730(pi, LOGEN2G_3, logen2g_sync, 0x0);

		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30730(pi, DPA2G_22, core, dtx2g_clk_op_en, 0x1);
			MOD_RADIO_REG_30730(pi, DPA2G_22, core, dtx2g_rstb, 0x1);
		}
		/* LOGEN_sync should go Hi after all core reset goes Hi */
		MOD_RADIO_PLLREG_30730(pi, LOGEN2G_3, logen2g_sync, 0x1);

		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30730(pi, DPA2G_25, core, dtx2g_inputValid, 0x1);
		}
	} else {
		PHY_INFORM(("DTX reset mode1:"));
		PHY_INFORM(("planB, RFSEQ will do reset during T2R R2T\n"));
		FOREACH_CORE(pi, core) {
			RADIO_REG_LIST_START
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_OVR_0, core,
					ovr_dtx2g_clk_op_en, 0x0)
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_OVR_1, core,
					ovr_dtx2g_rstb, 0x0)
				MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_OVR_2, core,
					ovr_dtx2g_inputValid, 0x0)
			RADIO_REG_LIST_EXECUTE(pi, core);
		}
		MOD_RADIO_PLLREG_30730(pi, LOGEN2G_OVR_0, ovr_logen2g_sync, 0x0);
	}
}

void wlc_phy_radio30730_logen_pwrup(phy_info_t *pi, uint8 mode)
{
	/*
	 * proc 30730_logen_pwrup
	 * mode mapping:
	 *   0-3: power up logen 2G for afe & CORE3 to CORE{mode}
	 *   4 ("afe"): power up logen 2G for afe only
	 *   5 ("off"): power down logen 2G
	 */
	/* Table values indexed by idx (0-5):
	 * idx 0 = core0, idx 1 = core1, idx 2 = core2, idx 3 = core3,
	 * idx 4 = afe, idx 5 = off
	 */
	const uint8 logen2g_pu[6]          = {1, 1, 1, 1, 1, 0};
	const uint8 logen2g_pu_repeater3[6] = {1, 1, 1, 1, 0, 0};
	const uint8 logen2g_pu_repeater2[6] = {1, 1, 1, 0, 0, 0};
	const uint8 logen2g_pu_repeater1[6] = {1, 1, 0, 0, 0, 0};
	const uint8 logen2g_pu_repeater0[6] = {1, 0, 0, 0, 0, 0};

	/* Validate mode input */
	if (mode > 5) {
		PHY_ERROR(("wl%d: %s: Invalid mode %d! "
			"Only 0-3 (cores), 4 (afe), 5 (off) are valid\n",
			pi->sh->unit, __FUNCTION__, mode));
		return;
	}

	/* for afe / core3 / core2 / core1 / core0 */
	MOD_RADIO_PLLREG_30730(pi, LOGEN2G_2, logen2g_pu, logen2g_pu[mode]);
	/* for core3 / core2 / core1 / core0 */
	MOD_RADIO_PLLREG_30730(pi, LOGEN2G_2, logen2g_pu_repeater3,
		logen2g_pu_repeater3[mode]);
	/* for core2 / core1 / core0 */
	MOD_RADIO_PLLREG_30730(pi, LOGEN2G_2, logen2g_pu_repeater2,
		logen2g_pu_repeater2[mode]);
	/* for core1 / core0 */
	MOD_RADIO_PLLREG_30730(pi, LOGEN2G_2, logen2g_pu_repeater1,
		logen2g_pu_repeater1[mode]);
	/* for core0 */
	MOD_RADIO_PLLREG_30730(pi, LOGEN2G_2, logen2g_pu_repeater0,
		logen2g_pu_repeater0[mode]);
}

/* Load additional perferred values after power up */
void wlc_phy_radio30730_upd_prfd_values(phy_info_t *pi)
{
	uint i = 0;
	const radio_20xx_prefregs_t *prefregs_30730_ptr = NULL;

	ASSERT(RADIOID(pi->pubpi->radioid) == BCM30730_ID);

	/* Choose the right table to use */
	switch (RADIOREV(pi->pubpi->radiorev)) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 6:
			prefregs_30730_ptr = prefregs_30730_rev0;
			break;
		case 7:
			prefregs_30730_ptr = prefregs_30730_rev7;
			break;
		case 8:
			prefregs_30730_ptr = prefregs_30730_rev8;
			break;
		default:
			PHY_ERROR(("wl%d: %s: Unsupported radio revision %d\n",
			pi->sh->unit, __FUNCTION__, RADIOREV(pi->pubpi->radiorev)));
			ASSERT(FALSE);
	}

	/* Update preferred values */
	while (prefregs_30730_ptr[i].address != 0xffff) {
		phy_utils_write_radioreg(pi, prefregs_30730_ptr[i].address,
		(uint16)prefregs_30730_ptr[i].init);
		i++;
	}
}

void
wlc_phy_radio30730_minipmu_pwron_seq(phy_info_t *pi)
{
	/* proc 30730_minipmu_pwron_seq */
	uint8 core;
	/* 1. Power up Aux bandgap 1p8 core */
	MOD_RADIO_PLLREG_30730(pi, MASTER_OVR_0, ovr_wlpmu_i_cntl_en_vcore, 0x1);
	MOD_RADIO_PLLREG_30730(pi, MASTER_1, wlpmu_i_cntl_en_vcore, 0x1);
	MOD_RADIO_PLLREG_30730(pi, BG_7, bgcore_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, BG_7, bg_pu_cs_bgcore, 0x1);
	PHY_OSL_DELAY(pi, 15);

	/* 2. Power up Aux V2I, BB reference generator and bias reset */
	MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_sel_bgref, 0x0);
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_pu_vrefgen, 0x1);
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_BB_LDO_i_ldo_pu, 0x1);
	MOD_RADIO_REG_30730(pi, BG_0, 0, bg_v2i_pu_cs, 0x1);
	MOD_RADIO_REG_30730(pi, BG_0, 0, bg_v2i_pu_mirror, 0x1);
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_unshortR_LPF, 0x0);
	PHY_OSL_DELAY(pi, 35);
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_unshortR_LPF, 0x1);

	/* 3.Power up BB-LDO, ADC-LDO, RX-LDO and toggle Vrefgen bias reset */
	FOREACH_CORE(pi, core) {
		RADIO_REG_LIST_START
		MOD_RADIO_REG_30730_ENTRY(pi, BG_0, core, bg_v2i_pu_cs, 0x1);
		MOD_RADIO_REG_30730_ENTRY(pi, BG_0, core, bg_v2i_pu_mirror, 0x1);
		MOD_RADIO_REG_30730_ENTRY(pi, BG_0, core, bg_v2i_pu, 0x1);
		MOD_RADIO_REG_30730_ENTRY(pi, WLPMU_8, core, wlpmu_BB_LDO_i_ldo_pu, 0x1);
		MOD_RADIO_REG_30730_ENTRY(pi, WLPMU_8, core, wlpmu_ADC_LDO_i_ldo_pu, 0x1);
		MOD_RADIO_REG_30730_ENTRY(pi, WLPMU_8, core, wlpmu_RX5G_RF_ldo_pu, 0x1);
		RADIO_REG_LIST_EXECUTE(pi, core);
	}
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_unshortR_LPF, 0x0);
	FOREACH_CORE(pi, core) {
		MOD_RADIO_REG_30730(pi, WLPMU_8, core, wlpmu_RX5G_RF_ldo_Vref_bias_rst, 0x1);
	}
	PHY_OSL_DELAY(pi, 35);
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_unshortR_LPF, 0x1);
	FOREACH_CORE(pi, core) {
		MOD_RADIO_REG_30730(pi, WLPMU_8, core, wlpmu_RX5G_RF_ldo_Vref_bias_rst, 0x0);
	}
	PHY_OSL_DELAY(pi, 35);

	/* 4. Check if vrefgen calibration was previously run  (FW Init) */
	/* Go minipmu cal (check caldone bit in proc 30730_minipmu_cal) */
}

/* TCL proc 30730_channel & 30730_fc */
void
wlc_phy_chanspec_radio30730_setup(phy_info_t *pi, chanspec_t chanspec, uint8 toggle_logen_reset)
{
	const chan_info_radio30730_pll_tune_t *pll_tune = NULL;
#ifdef FAKECHAN
	bool prev_suppress = FALSE;
#endif /* FAKECHAN */

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	// 30730_upd_band_related_reg $freq
	wlc_phy_radio30730_upd_band_related_reg(pi);
	wlc_phy_radio30730_afe_list(pi, chanspec);

	/* Get PLL tuning parameters */
	if (wlc_phy_radio30730_get_pll_tune(pi, chanspec, &pll_tune) != 0) {
		PHY_ERROR(("wl%d: %s: Failed to get PLL tune data for chanspec %d\n",
			pi->sh->unit, __FUNCTION__, chanspec));
		return;
	}

#ifdef FAKECHAN
	if (phy_fake_reg_is_enabled(pi) &&
	    !phy_fake_reg_is_capture_with_write(pi)) {
		/* Pure fake mode: skip PLL/VCO entirely -- live PLL/VCO
		 * calibration cannot be correctly replayed as static
		 * register pokes.
		 */
	} else {
		if (phy_fake_reg_is_capture_with_write(pi) ||
		    phy_fake_reg_is_capture_radio_only(pi)) {
			prev_suppress = phy_fake_reg_is_suppress_capture(pi);
			phy_fake_reg_set_suppress_capture(pi, TRUE);
		}
#endif /* FAKECHAN */
	/* Load PLL tuning table */
	wlc_phy_radio30730_pll_tune(pi, pll_tune);

	/* Run VCO calibration */
	wlc_phy_30730_radio_vcocal_11be(pi);

	// DTx reset (Plan A): the clock reset occurs only after PLL relock or refresh
	if (READ_RADIO_PLLREGFLD_30730(pi, PLL2G_RDBK_2, PLL_2g_need_refresh) == 0 &&
		READ_RADIO_PLLREGFLD_30730(pi, PLL2G_RDBK_2, PLL_2g_VCOCAL_calDone) == 1) {
		wlc_phy_radio30730_dtx_reset(pi);
	}
#ifdef FAKECHAN
		if (phy_fake_reg_is_capture_with_write(pi) ||
		    phy_fake_reg_is_capture_radio_only(pi))
			phy_fake_reg_set_suppress_capture(pi, prev_suppress);
	}
#endif /* FAKECHAN */
}

int
wlc_phy_chan2freq_30730(phy_info_t *pi, chanspec_t chanspec,
		const chan_info_radio30730_pll_t **chan_info)
{
	uint32 index;
	uint32 tbl_len = 0;
	const chan_info_radio30730_pll_t *p_pll_tbl = NULL;
	uint8 channel = CHSPEC_CHANNEL(chanspec);

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	tbl_len = phy_get_chan_pll_tune_tbl_30730(pi, &p_pll_tbl);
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
wlc_phy_radio30730_upd_band_related_reg(phy_info_t *pi)
{
	uint8 bwIdx;
	uint16 adc_PHYdiv_rx[4] = {15, 15};
	uint16 adc_PHYdiv_tssi[4] = {15, 15};

	bwIdx = (CHSPEC_IS20(pi->radio_chanspec)) ? 0 : 1;

	MOD_RADIO_PLLREG_30730(pi, AFEDIV_2, adc_PHYdiv, adc_PHYdiv_rx[bwIdx]);
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_TSSI_MODE, afediv_tssi_adc_PHYdiv,
	  adc_PHYdiv_tssi[bwIdx]);
}

void
chanspec_tune_radio_30730(phy_info_t *pi)
{
	uint8 core;
	uint16 bbmult[PHY_CORE_MAX], bbmult_zero = 0;
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;
	pi_ac->radioi->data->dac_mode = pi->dacratemode2g;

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

void
wlc_phy_radio30730_opamp_bias_setup(phy_info_t *pi)
{
}

void wlc_phy_radio30730_pwron_seq_phyregs(phy_info_t *pi)
{
	/* proc 30730_pwron_seq_phyregs
	 * Based on 20718/20730 version
	 */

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

	/* Reset radio, jtag */
	WRITE_PHYREG(pi, RfctrlCmd, 0x7);
	PHY_OSL_DELAY(pi, 100);
	WRITE_PHYREG(pi, RfctrlCmd, 0x6);

	/* Update preferred values */
	wlc_phy_radio30730_upd_prfd_values(pi);

	/* {rfpll, pllldo, logen}_{pu, reset} */
	WRITE_PHYREG(pi, RfctrlCoreGlobalPus, 0xd);
	WRITE_PHYREG(pi, RfctrlCmd, 0x2);

	ACPHYREG_BCAST(pi, RfctrlCoreTxPus0, 0x180);
	PHY_OSL_DELAY(pi, 100);
	WRITE_PHYREG(pi, RfctrlCoreGlobalPus, 0x4);
	ACPHYREG_BCAST(pi, RfctrlCoreTxPus0, 0x80);
	ACPHYREG_BCAST(pi, RfctrlOverrideTxPus0, 0x180);
}

bool
wlc_phy_radio30730_r_cal(phy_info_t *pi, uint8 mode)
{
	/* proc 30730_r_cal */
	/* Mode 0 = Don't run cal, use rcal value stored in OTP. This is what driver
	   should do but is not good for bringup because the OTP is not programmed yet
	   Mode 1 = Don't run cal, don't use OTP rcal value, use static rcal value
	   given here
	*/

	phy_ac_radio_data_t *data = pi->u.pi_acphy->radioi->data;
	bool fail = FALSE;
	uint8 rcal_nom = 47; // based on 5G-slice measurement
	uint8 rcal_value;
	uint8 otp_data[2];
	int ret;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (mode == 0) {
		/* Use OTP stored rcal value */
		/* The R-Cal OTP region by radiodig direct connection cannot be used */
		MOD_RADIO_PLLREG_30730(pi, OVR_OTP_RCAL_SEL, ovr_otp_rcal_sel, 0);
		MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_ate_rcal_trim_en, 0);
		MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_rcal_pu, 0);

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
			wlc_phy_radio30730_r_cal(pi, 1);
		} else {
			PHY_INFORM(("wl%d: %s: mode-0 : (2G) OTP R-CAL value %d.\n",
				pi->sh->unit, __FUNCTION__, rcal_value));
			MOD_RADIO_PLLREG_30730(pi, V2I_1, v2i_aux_rcal_trim, rcal_value);
			data->rcal_value = rcal_value;
		}
	} else if (mode == 1) {
		/* Default RCal code to be used with mode 1 is 0x2f */
		/* value taken from 30730_procs.tcl */
		rcal_value = rcal_nom;
		MOD_RADIO_PLLREG_30730(pi, OVR_OTP_RCAL_SEL, ovr_otp_rcal_sel, 0);
		MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_ate_rcal_trim_en, 0);
		MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_rcal_pu, 0);
		MOD_RADIO_PLLREG_30730(pi, V2I_1, v2i_aux_rcal_trim, rcal_value);
		data->rcal_value = rcal_value;
		PHY_INFORM(("wl%d: %s: mode-1 : (2G) Using static R-CAL value %d.\n",
			pi->sh->unit, __FUNCTION__, rcal_value));
	}
#ifdef ATE_BUILD
	else if (mode == 2) {
		/* ATE to program R-CAL value into ate_buffer_regval memory prior to wl up */
		rcal_value = ate_buffer_regval[0].rcal_value[0];
		if (rcal_value == 0) {
			PHY_ERROR(("wl%d: %s: ATE R-CAL value read out 0, use mode 1 instead.\n",
				pi->sh->unit, __FUNCTION__));
			wlc_phy_radio30730_r_cal(pi, 1);
			return fail;
		} else {
			MOD_RADIO_PLLREG_30730(pi, OVR_OTP_RCAL_SEL, ovr_otp_rcal_sel, 0);
			MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_ate_rcal_trim_en, 0);
			MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_rcal_pu, 0);
			MOD_RADIO_PLLREG_30730(pi, V2I_1, v2i_aux_rcal_trim, rcal_value);
			data->rcal_value = rcal_value;
			PHY_INFORM(("wl%d: %s: mode-2 : (2G) ATE R-CAL value %d.\n",
				pi->sh->unit, __FUNCTION__, rcal_value));
		}
	}
#endif /* ATE_BUILD */
	return fail;
}

void
wlc_phy_radio30730_txdac_bw_setup(phy_info_t *pi, uint8 bwIdx)
{
}

void
wlc_phy_radio30730_rxadc_bw_setup(phy_info_t *pi, uint8 bwIdx)
{
}

/* OTP locations of the ATE-programmed cal codes
 * https://docs.google.com/spreadsheets/d/1K8EXlCszyFqcxTu88XRv7_S-K67gfu9T/\
 * edit?gid=927829455#gid=927829455 */
#define OTP_30730_MINIPMU_CAL_START_BIT		3782
#define OTP_30730_MINIPMU_CAL_BITS		6
/* core0 start bit; core n is at START_BIT + n * BITS. Q6 format */
#define OTP_30730_TIA_DCDAC_OFFSET_START_BIT	3398
#define OTP_30730_TIA_DCDAC_OFFSET_BITS		7

/* dcdac_offset = 1.0 -> 256 in Q8 format */
#define DCDAC_OFFSET_Q8_NOM_30730		256

#ifndef ATE_BUILD
/* Read the MiniPMU cal code from OTP. Returns 0 if OTP is not programmed
 * (or on read failure).
 */
static uint8
wlc_phy_radio30730_otp_read_minipmu_cal_code(phy_info_t *pi)
{
	/* proc 30730_otp_read_minipmu_cal_code */
	uint8 otp_data[1] = {0};

	if (otp_read_bits(pi->sh->sih, OTP_30730_MINIPMU_CAL_START_BIT,
		OTP_30730_MINIPMU_CAL_BITS, otp_data) != 0) {
		PHY_ERROR(("wl%d: %s: Failed to read OTP MiniPMU cal code\n",
			pi->sh->unit, __FUNCTION__));
		return 0;
	}

	return (otp_data[0] & ((1 << OTP_30730_MINIPMU_CAL_BITS) - 1));
}
#endif /* !ATE_BUILD */

/* Read the TIA dcdac offset cal codes (Q6) from OTP, one per core.
 * otp_code[core] is 0 if OTP is not programmed (or on read failure).
 */
static void
wlc_phy_radio30730_otp_read_tia_dcdac_offset_cal_code(phy_info_t *pi,
	uint8 *otp_code)
{
	/* proc 30730_otp_read_tia_dcdac_offset_cal_code */
	uint8 core, otp_data[1];
	uint32 start_bit;

	FOREACH_CORE(pi, core) {
		otp_data[0] = 0;
		start_bit = OTP_30730_TIA_DCDAC_OFFSET_START_BIT +
			core * OTP_30730_TIA_DCDAC_OFFSET_BITS;
		if (otp_read_bits(pi->sh->sih, start_bit,
			OTP_30730_TIA_DCDAC_OFFSET_BITS, otp_data) == 0) {
			otp_code[core] = otp_data[0] &
				((1 << OTP_30730_TIA_DCDAC_OFFSET_BITS) - 1);
		} else {
			PHY_ERROR(("wl%d: %s: Failed to read OTP core %d dcdac offset "
				"cal code\n", pi->sh->unit, __FUNCTION__, core));
			otp_code[core] = 0;
		}
	}
}

void wlc_phy_radio30730_minipmu_cal(phy_info_t *pi)
{
	/* proc 30730_minipmu_cal */
	bool calsuccessful, skip_cal = FALSE;
	uint16 reg_value, tempcalcode = 0;
	uint16 waitcounter;
	uint8 core, cal_code_offs;
#ifdef ATE_BUILD
	static bool minipmu_cal_done = FALSE;
#else
	uint8 minipmu_otp_value;
#endif

	phy_ac_radio_data_t *data = pi->u.pi_acphy->radioi->data;

	/* default cal_code_offs 0. To be changed from srom/nvram */
	if (pi->u.pi_acphy->sromi->srom_abuck_volt_2g == 0xff) {
		cal_code_offs = 0;
	} else {
		cal_code_offs = (pi->u.pi_acphy->sromi->srom_abuck_volt_2g >> 4) & 0xF;
	}

	calsuccessful = READ_RADIO_PLLREGFLD_30730(pi, WLPMU_RDBK_2,
		wlpmu_VrefBB_caldone_0p8);
	if (calsuccessful > 0) {
		PHY_INFORM(("wl%d: %s: Warning : Mini PMU Cal already done.\n",
			pi->sh->unit, __FUNCTION__));
		return;
	}

	/* MiniPMU Calibration
	 * ATE builds: Run MiniPMU cal only once on the first wl up.
	 *	Use the minipmu_cal_done flag to track if the cal has been run before.
	 *	The minipmu_cal_done flag is persistent over wl down/wl up cycles.
	 * Non-ATE builds: Skip running the cal if OTP is programmed with a valid value.
	 */
#ifdef ATE_BUILD
	if (minipmu_cal_done) {
		skip_cal = TRUE;
	}
#else
	minipmu_otp_value = wlc_phy_radio30730_otp_read_minipmu_cal_code(pi);
	if (minipmu_otp_value != 0) {
		skip_cal = TRUE;
		PHY_INFORM(("wl%d: %s: MiniPMU Calcode is OTP programmed - "
			"Using OTP value: %d\n", pi->sh->unit, __FUNCTION__,
			minipmu_otp_value));
	}
#endif

	if (!skip_cal) {
		/* Power up Vrefgen before MiniPMU cal */
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_pu_vrefgen, 0x1);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_BB_LDO_i_ldo_pu, 0x1);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_unshortR_LPF,
			0x0); // R bypassed

		/* 5. vref calibration */
		/* a. Enable calibration clock clkrst2wrf_calclk_10M_aux */
		MOD_RADIO_REG_30730(pi, BG_CLK_EN, 0, bg_i_calclk_10M_en, 0x1);
		/* b. Run LOGENLDO vrefgen calibration; Vref calibration AMS */
		/* Select Abuck reference (if calibration was previously ran,
			this would be set to 1)
		*/
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_sel_bgref, 0x0);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_4, pmu_man_code_en, 0x0);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_4, pmu_start_cal, 0x0);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_4, pmu_start_cal, 0x1);

		/* readovr_state 1 */
		wlc_phy_radio30730_readovr_state(pi, 1);

		/* usleep 100 */
		PHY_OSL_DELAY(pi, 100);

		/* Wait for cal_done */
		calsuccessful = TRUE;
		waitcounter = 0;
		while (READ_RADIO_PLLREGFLD_30730(pi, WLPMU_RDBK_2,
			wlpmu_VrefBB_caldone_0p8) == 0) {
			PHY_OSL_DELAY(pi, 10);
			waitcounter++;
			if (waitcounter > 100) {
				/* This means the cal_done bit is not 1 after waiting a while */
				/* Exit gracefully */
				PHY_INFORM(("wl%d: %s: Warning : Mini PMU Cal Failed\n",
					pi->sh->unit, __FUNCTION__));
#ifndef ATE_BUILD
				calsuccessful = FALSE;
#else
				/* ATE build: Use tempcalcode = 0x30 + cal_code_offs (i.e., use
				 * default calcode 0x10 with bit-6 set to 1 to indicate cal failure)
				 * and continue with the calsuccessful path.
				 */
				tempcalcode = 0x30 + cal_code_offs;
				calsuccessful = TRUE;
#endif /* ATE_BUILD */
				break;
			}
		}
	} else {
		/* We skipped calibration due to prior run or OTP.
		 * Treat this as a successful "calibration" so we can program the registers. */
		calsuccessful = TRUE;
	}

	if (calsuccessful) {
		if (!skip_cal) {
			if (tempcalcode == 0) {
				tempcalcode = READ_RADIO_PLLREGFLD_30730(pi, WLPMU_RDBK_1,
					wlpmu_VrefBB_calcode_0p8);
			}

			data->minipmu_calcode = (tempcalcode > cal_code_offs) ?
				tempcalcode - cal_code_offs : 0;

			PHY_INFORM(("wl%d: %s MiniPMU done. Cal Code = %d, cal_code_offs = %d, "
				"Final Cal Code = %d\n",
				pi->sh->unit, __FUNCTION__, tempcalcode, cal_code_offs,
				data->minipmu_calcode));
		} else {
			/* Read from saved state (cal_code_offs already applied) */
#ifdef ATE_BUILD
			data->minipmu_calcode = ate_buffer_regval[0].minipmu_calcode;
#else
			/* The OTP cal_code is already trimmed in ATE */
			data->minipmu_calcode = minipmu_otp_value;
#endif
		}

		/* Switch to Bandgap Reference */
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_sel_bgref, 0x1);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_4, pmu_man_code, data->minipmu_calcode & 0x1f);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_4, pmu_man_code_en, 0x1);

		/* Power down Vrefgen */
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_pu_vrefgen, 0x0);

		/* Write mini-pmu calcode to local bg replica */
		FOREACH_CORE(pi, core) {
			/* ADC LDO: Core0 thru Core3 -> ADC_LDO_i_ldo_cntl<12:8> */
			reg_value = READ_RADIO_REGFLD_30730(pi, RF, WLPMU_0,
				core, wlpmu_ADC_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30730(pi, WLPMU_0, core, wlpmu_ADC_LDO_i_ldo_cntl,
				((reg_value & 0xe0ff) + ((data->minipmu_calcode & 0x1f) << 8)));

			/* BB LDO: Core0 thru Core3 -> BB_LDO_i_ldo_cntl<12:8> */
			reg_value = READ_RADIO_REGFLD_30730(pi, RF, WLPMU_1, core,
				wlpmu_BB_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30730(pi, WLPMU_1, core, wlpmu_BB_LDO_i_ldo_cntl,
				((reg_value & 0xe0ff) + ((data->minipmu_calcode & 0x1f) << 8)));
		}
	} else {
		PHY_ERROR(("wl%d: %s Main Mini-PMU cal Timed-out. Using abuck reference.\n",
			pi->sh->unit, __FUNCTION__));

		data->minipmu_calcode = 0x20;

		/* Keeping abuck reference on */
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_sel_bgref, 0x0);
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_pu_vrefgen, 0x1);

		FOREACH_CORE(pi, core) {
			/* ADC LDO: Core0 thru Core3 -> ADC_LDO_i_ldo_cntl<13> = 1 */
			/* to use global abuck Vref */
			reg_value = READ_RADIO_REGFLD_30730(pi, RF, WLPMU_0,
				core, wlpmu_ADC_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30730(pi, WLPMU_0, core, wlpmu_ADC_LDO_i_ldo_cntl,
				(reg_value | BIT13));

			/* BBB LDO: Core0 thru Core3 -> BB_LDO_i_ldo_cntl<13> = 1 */
			/* to use global abuck Vref */
			reg_value = READ_RADIO_REGFLD_30730(pi, RF, WLPMU_1, core,
				wlpmu_BB_LDO_i_ldo_cntl);
			MOD_RADIO_REG_30730(pi, WLPMU_1, core, wlpmu_BB_LDO_i_ldo_cntl,
				(reg_value | BIT13));
		}
	}

	/* MiniPMU Calibration Cleanup
	 * ATE builds: Skip cleanup if calibration was skipped.
	 * Non-ATE builds: Skip cleanup if OTP is programmed with a valid value.
	 */
	if (!skip_cal) {
		MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_unshortR_LPF,
			0x1); // R engaged
		MOD_RADIO_REG_30730(pi, BG_CLK_EN, 0, bg_i_calclk_10M_en, 0x0);
		/* Set VrefBB_i_cal_cntl<0> = 0 to de-assert start_cal
			(Note: This will also cause caldone to go low)
		*/
		MOD_RADIO_PLLREG_30730(pi, WLPMU_4, pmu_start_cal, 0x0);
		/* 30730_readovr_restore */
		wlc_phy_radio30730_readovr_restore(pi);

#ifdef ATE_BUILD
		/* Write mini-pmu calcode to ATE buffer
		 * Cal Successful: Calcode ranges from 0x0 to 0x1f (5-bits).
		 * Cal Failed: Calcode is set to 0x30 (i.e., use default calcode 0x10 with bit-6 set
		 * to 1 to indicate cal failure).
		 */
		ate_buffer_regval[0].minipmu_calcode = data->minipmu_calcode;

		/* Set the flag to TRUE to indicate that the cal has been run */
		minipmu_cal_done = TRUE;
#endif /* ATE_BUILD */
	}
}

#define PHY_GMULT_VAL_VERNIER_WAR_CNT 45u
#define PHY_COR_VAL_FOR_VERNIER_WAR_CNT PHY_GMULT_VAL_VERNIER_WAR_CNT
static uint16
phy_ac_radio30730_rccal_vernier_war_main(uint16 gmult)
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

#define NUM_RC_CALS_30730 2
#define LUT_30730_LUT2RDIG_TIA_C11_LEN 32
#define LUT_30730_LUT2RDIG_TIA_C22_LUT_LEN 32
void
wlc_phy_radio30730_rc_cal(phy_info_t *pi, uint8 mode)
{
	/* 30730_procs.tcl 30730_rc_cal */
	/* Mode 0 = Don't run cal, use rccal value stored in OTP. This will be supported
	   when ATE rccal is ready, after 2 months of Bring-up
	   Mode 1 = Don't run cal, don't use OTP rcal value, use static/hard-coded rccal
	   value. This will be supported for the first 2 months.
	*/

	/* Note: in case Q1 value (currently Q1=1; Q1_cycles=4*(Q1+1)=8) is changed
	 * when chip is back, gmult_lpf_k should be re-calculated
	 * rnom = 400k, cnom = 0.994pF, 1pF
	 * gmult_lpf_k = round(1 / (400e3 *  0.994e-12 * 2*log(2) * Q1 * 16) * 12);
	 * gmult_lpf_k = round(1 / (400e3 *  1.0e-12 * 2*log(2) * Q1 * 16) * 12);
	 * *12 is moved from xtal_freq divider
	 */

	int ret;
	uint8 otp_data[4];

	uint32 rccal_gmult_32;
	uint16 rccal_gmult[NUM_RC_CALS_30730] = {4096, 4096}; // 500fF, 250fF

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
			wlc_phy_radio30730_rc_cal(pi, 1);
			return;
		} else {
			PHY_INFORM(("wl%d: %s mode-0 : (2G) OTP RC-CAL "
				"rccal_gmult[0] = %d rccal_gmult[1] = %d\n", pi->sh->unit,
				__FUNCTION__, rccal_gmult[0], rccal_gmult[1]));
		}
	} else if (mode == 1) {
		PHY_INFORM(("wl%d: Use default RC CAL nominal gmult (%d, %d)\n",
			pi->sh->unit, rccal_gmult[0], rccal_gmult[1]));
	}
#ifdef ATE_BUILD
	else if (mode == 2) {
		/* ATE to program RC CAL coeffs into ate_buffer_regval memory prior to wl up */
		rccal_gmult[0] = ate_buffer_regval[0].rccal_gmult_rc;
		rccal_gmult[1] = ate_buffer_regval[0].rccal_cmult_rc;
		if (rccal_gmult[0] == 0 || rccal_gmult[1] == 0) {
			PHY_INFORM(("wl%d: ATE RC CAL coeffs are not valid, use default RC CAL "
				"nominal gmult (%d, %d)\n",
				pi->sh->unit, rccal_gmult[0], rccal_gmult[1]));
			rccal_gmult[0] = 4096;
			rccal_gmult[1] = 4096;
		} else {
			PHY_INFORM(("wl%d: Use ATE RC CAL coeffs (%d, %d)\n",
				pi->sh->unit, rccal_gmult[0], rccal_gmult[1]));
		}
	}
#endif /* ATE_BUILD */

	// Main LPF 500fF => opamp1 uses 500fF, result in rccal_gmult[0]
	// Main LPF 250fF => opamp2 uses 250fF, result in rccal_gmult[1]
	data->rccal_gmult_rc = rccal_gmult[0];
	data->rccal_cmult_rc = rccal_gmult[1];

	rccal_gmult_32 = rccal_gmult[0] * rccal_gmult[1];
	rccal_gmult_32 = math_sqrt_int_32(rccal_gmult_32);
	rccal_gmult[0] = (rccal_gmult_32 & 0x1fff);
	rccal_gmult[0] = phy_ac_radio30730_rccal_vernier_war_main(rccal_gmult[0]);
	data->rccal_gmult = rccal_gmult[0];

	PHY_INFORM(("wl%d: %s lpf_gmult_rc = %d\n", pi->sh->unit,
		__FUNCTION__, rccal_gmult[0]));

	// Apply RC-CAL result
	WRITE_RADIO_ALLREG_30730(pi, LPF_GMULT_RC, rccal_gmult[0]);
}

void wlc_phy_radio30730_load_tbl(phy_info_t *pi)
{
	uint8 lutidx;

	wlc_phy_radio30730_readovr_state(pi, 1);

	/* Choose the right table to use */
	switch (RADIOREV(pi->pubpi->radiorev)) {
		case 0:
		case 1:
		case 2:
		case 3:
		case 6:
		case 7:
			for (lutidx = 0; lutidx < LUT_30730_LUT2RDIG_GENERIC_REV6_NUM_TBLS;
				lutidx++) {
				wlc_phy_radio30730_lut_write_array(pi,
					lut_30730_generic_rev6[lutidx].LUT_ADDR,
					lut_30730_generic_rev6[lutidx].LUT_LEN,
					lut_30730_generic_rev6[lutidx].LUT_VAL,
					lut_30730_generic_rev6[lutidx].LUT_TYPE,
					TRUE, TRUE, TRUE);
			}
			break;
		case 8:
			for (lutidx = 0; lutidx < LUT_30730_LUT2RDIG_GENERIC_REV8_NUM_TBLS;
				lutidx++) {
				wlc_phy_radio30730_lut_write_array(pi,
					lut_30730_generic_rev8[lutidx].LUT_ADDR,
					lut_30730_generic_rev8[lutidx].LUT_LEN,
					lut_30730_generic_rev8[lutidx].LUT_VAL,
					lut_30730_generic_rev8[lutidx].LUT_TYPE,
					TRUE, TRUE, TRUE);
			}
			break;
		default:
			PHY_ERROR(("wl%d: %s: Unsupported radio revision %d\n",
			pi->sh->unit, __FUNCTION__, RADIOREV(pi->pubpi->radiorev)));
			ASSERT(FALSE);
	}

	wlc_phy_radio30730_readovr_restore(pi);
}

void chanspec_setup_radio_30730(phy_info_t *pi)
{
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	/* Do resetcca to send out band_sel signal */
	wlc_phy_resetcca_acphy(pi);

	wlc_phy_chanspec_radio30730_setup(pi, pi->radio_chanspec,
		CCT_BAND_CHG(pi_ac) | CCT_BW_CHG(pi_ac));
}

void wlc_phy_logen_2g_sync_30730(phy_info_t *pi)
{
	wlc_phy_radio30730_dtx_reset(pi);
	wlc_phy_radio30730_afe_reset(pi);
}

void
wlc_phy_radio30730_tx2cal_normal_adc_rate(phy_info_t *pi, bool use_ovr, bool is_lowrate_mode)
{
}

/* Structure to hold ADC calibration results per core
 * cal_result is stored in fixed-point format with Q16 scaling
 * (16 fractional bits, value = cal_result_q16 / 65536)
 */
typedef struct {
	uint32 cal_result_q16;
	bool valid;
} adc_cal_result_30730_t;

/* Internal capture sample collection for VCRO ADC calibration
 * Returns signed average DC value from 1024 samples
 * 30730 is 2G only with single-ring VCRO (vcro_mode 0 or 1 only)
 */
static int16
wlc_phy_radio30730_vcro_adc_sample(phy_info_t *pi, uint8 core,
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
	 * For 30730 (2G single-ring): vcro_mode 0=20MHz, 1=40MHz
	 * ich_adc_outd: {30, 33}
	 * qch_adc_outd: {63, 66}
	 */
	const uint16 ich_test_sel_tbl[2] = {30, 33};
	const uint16 qch_test_sel_tbl[2] = {63, 66};

	PHY_CAL(("wl%d: %s core %d rail %s vcro_mode %d\n",
		pi->sh->unit, __FUNCTION__, core, use_i_rail ? "I" : "Q", vcro_mode));

	if (use_i_rail) {
		test_sel = ich_test_sel_tbl[vcro_mode];
	} else {
		test_sel = qch_test_sel_tbl[vcro_mode];
	}

	/* Set test_sel MSB (bit 6) in rx2g_adc_spares field (bit 13 of VCRO_2)
	 * test_sel LSBs [5:0] maps to rx2g_adc_dig_test_sel
	 */
	reg_val = READ_RADIO_REG_30730(pi, VCRO_2, core);
	reg_val &= 0xdfff;
	reg_val |= ((test_sel & 0x40) << 7);
	WRITE_RADIO_REG_30730(pi, VCRO_2, core, reg_val);

	/* Set test_sel[5:0] */
	MOD_RADIO_REG_30730(pi, VCRO_0, core,
		rx2g_adc_dig_test_sel, (test_sel & 0x3f));

	/* Start sample capture */
	MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_dig_sc_capture, 1);

	/* Wait for capture to complete (longest capture time ~1.6us) */
	PHY_OSL_DELAY(pi, 2);

	/* Stop capture */
	MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_dig_sc_capture, 0);

	/* Read back samples and compute average */
	for (i = 1; i <= num_samples; i++) {
		/* Hardware always does 1024 samples, last sample at addr 0
		 * First sample in time is at address 1
		 */
		MOD_RADIO_REG_30730(pi, VCRO_0, core, rx2g_adc_dig_sc_addr, i % 1024);

		data = READ_RADIO_REGFLD_30730(pi, RF, VCRO_RDBK_0, core,
			rx2g_adc_dig_sc_rd_data);

		/* Convert to 8-bit signed value */
		if (data >= (1 << 7)) {
			data_signed = (int16)(data - (1 << 8));
		} else {
			data_signed = (int16)data;
		}

		avg += data_signed;
	}

	// avg = avg / (int32)num_samples;
	// assume always 1024 samples, for simplicity, shift 10 bits to get avg
	avg = (avg >> 10);

	PHY_CAL(("Core%d internal capture avg DC: %d\n", core, (int16)avg));

	/* Disable test clock by setting test_sel to 0 */
	MOD_RADIO_REG_30730(pi, VCRO_0, core, rx2g_adc_dig_test_sel, 0);
	reg_val = READ_RADIO_REG_30730(pi, VCRO_2, core);
	reg_val &= 0xdfff;
	WRITE_RADIO_REG_30730(pi, VCRO_2, core, reg_val);

	return (int16)avg;
}

/* VCRO ADC full-scale calibration - core function
 * Returns result in Q16 fixed-point format (16 fractional bits)
 *
 * For 30730 (2G only), uses internal capture mode
 */
static uint32
wlc_phy_radio30730_vcro_adc_fs_cal_core(phy_info_t *pi, uint8 core,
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
	uint8 only_half = 0;

	/* VCRO mode parameters for 30730 (2G single-ring)
	 * num_vcro_phases: {4, 8}
	 * vcro_adc_dec_gain: {54, 54} (not used when use_intcap=1)
	 * max_bit_width: {7, 8}
	 */
	const uint16 vcro_nphaseBYdecgain_tbl[2] = {216, 432};
	/* When use_intcap=1, dec_gain=1, so nphaseBYdecgain = num_phases only */
	const uint16 vcro_nphases_tbl[2] = {4, 8};
	const uint8 max_bit_width_tbl[2] = {7, 8};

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
	MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_dig_adc_scale, 1);
	MOD_RADIO_REG_30730(pi, VCRO_1, core, rx2g_adc_dig_adc_scale, 0x10);

	/* Power down RF mixer to cut off mixer output */
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_cmres_pu, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_cmres_pu, 0);
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_cmref_pu, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_cmref_pu, 0);
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_gm_bias_pu, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_gm_bias_pu, 0);
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_gm_cmfb_pu, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_gm_cmfb_pu, 0);
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_gm_nap, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_gm_nap, 0);
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_gm_pu, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_gm_pu, 0);
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_mix_pu, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_mix_pu, 0);
	MOD_RADIO_REG_30730(pi, RX2G_OVR_0, core, ovr_rx2g_mix_bias_pu, 1);
	MOD_RADIO_REG_30730(pi, RX2G_9, core, rx2g_mix_bias_pu, 0);

	/* Setup DC-DAC */
	MOD_RADIO_REG_30730(pi, TIA_24, core, tia_dcdac_bias_uncal_sel, 0x1);
	MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_pu, 1);
	MOD_RADIO_REG_30730(pi, TIA_24, core, tia_dcdac_pu, 1);
	/* Set the DC-DAC bias to make the LSB current = 0.25 uA */
	MOD_RADIO_REG_30730(pi, TIA_0, core, tia_dcdac_bias, 0x3);

	/* Enable VCRO off detection */
	MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_dig_core_out_clip_en, 0x1);

	/* Toggle VCRO input enable */
	MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_vcro_in_en, 1);
	MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 0);
	MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 1);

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
			MOD_RADIO_REG_30730(pi, TIA_10, core, tia_dcdac_i, dcdac_code_comp);
			MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_i, 1);
		} else {
			MOD_RADIO_REG_30730(pi, TIA_11, core, tia_dcdac_q, dcdac_code_comp);
			MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_q, 1);
		}

		PHY_OSL_DELAY(pi, 2);

		/* Check for VCRO switch off */
		if (use_i_rail) {
			vcro_off = READ_RADIO_REGFLD_30730(pi, RF,
				VCRO_RDBK_1, core, adc_vcro_off_detection_I);
		} else {
			vcro_off = READ_RADIO_REGFLD_30730(pi, RF,
				VCRO_RDBK_1, core, adc_vcro_off_detection_Q);
		}

		if (vcro_off == 1) {
			PHY_CAL(("VCRO off detected at positive DC-DAC"
				" code %d\n", dcdac_code));
			/* Toggle VCRO input enable */
			MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 0);
			MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 1);
			break;
		} else {
			if (use_intcap) {
				/* Use internal capture for DC measurement */
				adc_out_dc =
					wlc_phy_radio30730_vcro_adc_sample(
						pi, core, use_i_rail,
						vcro_mode);

				/* Check if max bit width reached */
				if ((adc_out_dc < (-(1 << (maxbit - 1)))) ||
					(adc_out_dc > 0)) {
					PHY_CAL(("Max bit width reached"
						" at positive sweep\n"));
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

	if ((vcro_off == 1) && (adc_out_dc_last == 0)) {
		only_half = 1;
	}

	PHY_OSL_DELAY(pi, 6);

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
			MOD_RADIO_REG_30730(pi, TIA_10, core, tia_dcdac_i, dcdac_code_comp);
			MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_i, 1);
		} else {
			MOD_RADIO_REG_30730(pi, TIA_11, core, tia_dcdac_q, dcdac_code_comp);
			MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_q, 1);
		}

		PHY_OSL_DELAY(pi, 2);

		/* Check for VCRO switch off */
		if (use_i_rail) {
			vcro_off = READ_RADIO_REGFLD_30730(pi, RF,
				VCRO_RDBK_1, core,
				adc_vcro_off_detection_I);
		} else {
			vcro_off = READ_RADIO_REGFLD_30730(pi, RF,
				VCRO_RDBK_1, core,
				adc_vcro_off_detection_Q);
		}

		if (vcro_off == 1) {
			PHY_CAL(("VCRO off detected at negative DC-DAC"
				" code %d\n", dcdac_code));
			/* Toggle VCRO input enable */
			MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 0);
			MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 1);
			break;
		} else {
			if (use_intcap) {
				/* Use internal capture for DC measurement */
				adc_out_dc =
					wlc_phy_radio30730_vcro_adc_sample(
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

	if ((vcro_off == 1) && (adc_out_dc_last == 0)) {
		only_half = 1;
	}

	PHY_OSL_DELAY(pi, 6);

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
		MOD_RADIO_REG_30730(pi, TIA_10, core, tia_dcdac_i, 0);
		MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_i, 1);
	} else {
		MOD_RADIO_REG_30730(pi, TIA_11, core, tia_dcdac_q, 0);
		MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_q, 1);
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
	 * max num_lo value bitwidth is 27
	 */
	num_lo = (nphaseBYdecgain * 1000) << 8;
	cal_result_q16 = num_lo / fcal_mhz;

	/* Denominator: * afediv * 2^16 / adc_fs_diff_q8
	 * If one FS measurement was invalid (vcro_off
	 * on first code), adc_fs_diff_q8 is ~half its expected magnitude;
	 * compensate by scaling by 2^15 instead
	 */
	numerator_scaled = ((uint64)cal_result_q16 * afediv_div_ratio)
		<< (only_half ? 15 : 16);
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

/* VCRO ADC full-scale calibration - main function
 * dcdac_offset_q8: per-core array (indexed by core) of dcdac offsets in Q8
 */
static void
wlc_phy_radio30730_vcro_adc_fs_cal_main(phy_info_t *pi, uint8 cores_bitmap,
	uint8 vcro_mode, bool use_i_rail, uint32 fcal_mhz, uint16 fc_div_ratio,
	const uint16 *dcdac_offset_q8, adc_cal_result_30730_t *results)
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
			wlc_phy_radio30730_vcro_adc_fs_cal_core(pi, core,
				vcro_mode, use_i_rail, fcal_mhz, fc_div_ratio,
				dcdac_offset_q8[core], FALSE);
		results[core].valid = TRUE;
	}

	/* Release RF gain force */
	wlc_phy_force_rfgain_8nm(pi, -1, -1, FALSE);
}

/* ADC calibration main function for 30730 (2G only)
 * dcdac_offset_q8: per-core array (indexed by core) of dcdac offsets in Q8
 */
static void
wlc_phy_radio30730_adc_cal_main(phy_info_t *pi, uint8 cores_bitmap,
	uint8 cal_mode, bool use_i_rail, bool bypass_dc,
	const uint16 *dcdac_offset_q8)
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
	adc_cal_result_30730_t cal_results[PHY_CORE_MAX];
	bool use_rx_cal = FALSE;
	const chan_info_radio30730_pll_t *chan_info;

	phy_ac_radio_data_t *data = pi->u.pi_acphy->radioi->data;

	/* Calibration parameters by VCRO mode for 30730 (2G only)
	 * k values in .2d format (2 decimals):
	 * 2.37 -> 237
	 */
	const uint16 k_2d_tbl[2] = {237, 237};
	const uint8 afediv_div_ratio_tbl[2] = {8, 4};

	/* Fixed cal results for bypass mode in Q16 format
	 * 9.09e-11 -> 5957e-9, 9.35e-11 -> 6127e-9
	 */
	const uint32 fixed_cal_results_q16[2] = {5957, 6127};

	PHY_TRACE(("wl%d: %s mode %d\n", pi->sh->unit, __FUNCTION__,
		cal_mode));

	/* 30730 is 2G only, so bwIdx is 0 (20MHz) or 1 (40MHz) */
	bwIdx = CHSPEC_IS20(pi->radio_chanspec) ? 0 : 1;

	if (cal_mode == 0) {
		/* RX mode */
		vcro_mode = bwIdx;
		fc_div_ratio =
			phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_rx;
	} else if (cal_mode == 1) {
		/* DPD mode - always 40M for 30730 */
		vcro_mode = 1;
		fc_div_ratio =
			phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_dpdcal;

		/* Check if we can use same ADC scale as RX */
		if ((fc_div_ratio ==
			phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_rx) &&
			(bwIdx == 1)) {
			use_rx_cal = TRUE;
		}
	} else {
		/* TSSI mode */
		vcro_mode = 0;
		fc_div_ratio =
			phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_tssi;

		/* Check if we can use same ADC scale as RX */
		if ((fc_div_ratio ==
			phy_ac_chanmgr_get_data(pi->u.pi_acphy->chanmgri)->adc_div_rx) &&
			(bwIdx == 0)) {
			use_rx_cal = TRUE;
		}
	}

	if (!use_rx_cal) {
		k_2d = k_2d_tbl[bwIdx];
		cal_div_ratio = afediv_div_ratio_tbl[vcro_mode];

		/* Override ADC bandwidth */
		FOREACH_CORE(pi, core) {
			origRfctrlOverrideLpfCT[core] =
				READ_PHYREGCE(pi, RfctrlOverrideLpfCT, core);
			origRfctrlCoreRCDACBuf[core] =
				READ_PHYREGCE(pi, RfctrlCoreRCDACBuf, core);

			MOD_PHYREGCE(pi, RfctrlOverrideLpfCT, core, adc_bw, 1);
			MOD_PHYREGCE(pi, RfctrlCoreRCDACBuf, core, adc_bw, vcro_mode);
		}

		/* Set AFE divider ratio */
		MOD_RADIO_PLLREG_30730(pi, AFEDIV_0, adc_div1, fc_div_ratio);
		/* Enable AFE divider override */
		MOD_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0, ovr_adc_div1, 0x1);

		/* AFE reset */
		wlc_phy_radio30730_afe_reset(pi);

		/* ADC reset */
		FOREACH_CORE(pi, core) {
			MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core,
				ovr_rx2g_adc_vcro_in_en, 0x1);
			MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 0x0);
			MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 0x1);
		}

		fcal_mhz = wlc_phy_chan2freq_30730(pi,
			pi->radio_chanspec, &chan_info);

		/* Initialize results */
		FOREACH_CORE(pi, core) {
			cal_results[core].valid = FALSE;
			cal_results[core].cal_result_q16 =
				fixed_cal_results_q16[vcro_mode];
		}

		/* Run calibration or use bypass values */
		if (!bypass_dc) {
			wlc_phy_radio30730_vcro_adc_fs_cal_main(pi,
				cores_bitmap, vcro_mode, use_i_rail, fcal_mhz,
				fc_div_ratio, dcdac_offset_q8, cal_results);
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

			/* Write to LUT 0x2b */
			WRITE_RADIO_REG_30730(pi, TABLENUMBER, core, 0x2b);

			if (cal_mode == 0) {
				/* RX mode */
				PHY_CAL(("Core%d ADC Scale (RX mode): %d\n",
					core, adc_scale_value));
				WRITE_RADIO_REG_30730(pi, TABLEINDEX, core, bwIdx);
				WRITE_RADIO_REG_30730(pi, TABLEDATA, core, adc_scale_value);
				/* SW WAR for radio LUT write */
				READ_RADIO_REG_30730(pi, TABLEDATA, core);

				data->vcro_adc_scale[0][core] = adc_scale_value;
				data->vcro_adc_scale_tssifrac[core] =
					(temp >> 1) - adc_scale_value * 50000;
			} else if (cal_mode == 1) {
				/* DPD mode */
				PHY_CAL(("Core%d ADC Scale (DPD mode): %d\n",
					core, adc_scale_value));
				WRITE_RADIO_REG_30730(pi, TABLEINDEX, core, vcro_mode);
				WRITE_RADIO_REG_30730(pi, TABLEDATA, core, adc_scale_value);
				/* SW WAR for radio LUT write */
				READ_RADIO_REG_30730(pi, TABLEDATA, core);

				data->vcro_adc_scale[1][core] = adc_scale_value;
			} else {
				/* TSSI mode */
				PHY_CAL(("Core%d ADC Scale (TSSI mode): %d\n",
					core, adc_scale_value));
				/* low-rate TSSI 20MHz indexing 16+0 always */
				WRITE_RADIO_REG_30730(pi, TABLEINDEX, core, 16);
				WRITE_RADIO_REG_30730(pi, TABLEDATA, core, adc_scale_value);
				/* SW WAR for radio LUT write */
				READ_RADIO_REG_30730(pi, TABLEDATA, core);

				/* WAR for 6719B0, where adc_bw indexing ADC LUT comes from
				 * core0 always. In case txcore0 is not active, adc_bw[0] does
				 * not change to 0 for TSSI. So the WAR is to write the TSSI
				 * scale for all adc_bw = 0:1
				 */
				WRITE_RADIO_REG_30730(pi, TABLEINDEX, core, 17);
				WRITE_RADIO_REG_30730(pi, TABLEDATA, core, adc_scale_value);
				READ_RADIO_REG_30730(pi, TABLEDATA, core);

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

			WRITE_RADIO_REG_30730(pi, TABLENUMBER, core, 0x2b);
			WRITE_RADIO_REG_30730(pi, TABLEINDEX, core, bwIdx);
			adc_scale_value = READ_RADIO_REG_30730(pi, TABLEDATA, core);

			// when cal_mode == 1, DPD mode (40M) uses RX mode (40M)
			// 0x2b table 40M entry has been written by RX mode
			if (cal_mode == 2) {
				// Only need to write TSSI entry if use RX mode results
				/* low-rate TSSI 20MHz indexing 16+0 always */
				WRITE_RADIO_REG_30730(pi, TABLEINDEX, core, 16);
				WRITE_RADIO_REG_30730(pi, TABLEDATA, core, adc_scale_value);
				/* SW WAR for radio LUT write */
				READ_RADIO_REG_30730(pi, TABLEDATA, core);

				/* WAR for 6719B0, where adc_bw indexing ADC LUT comes from
				 * core0 always. In case txcore0 is not active, adc_bw[0] does
				 * not change to 0 for TSSI. So the WAR is to write the TSSI
				 * scale for all adc_bw = 0:1
				 */
				WRITE_RADIO_REG_30730(pi, TABLEINDEX, core, 17);
				WRITE_RADIO_REG_30730(pi, TABLEDATA, core, adc_scale_value);
				READ_RADIO_REG_30730(pi, TABLEDATA, core);
			}

			if (cal_mode == 1) {
				PHY_CAL(("Core%d DPD mode: Using RX scale %d\n",
					core, adc_scale_value));
			} else if (cal_mode == 2) {
				PHY_CAL(("Core%d TSSI mode: Using RX scale %d\n",
					core, adc_scale_value));
			}

			data->vcro_adc_scale[cal_mode][core] = adc_scale_value;
		}
	}
}

void
wlc_phy_radio30730_afe_cal_pllreg_save(phy_info_t *pi, bool save)
{
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (save) {
		ri->RFP_afediv_0 =
			READ_RADIO_PLLREG_30730(pi, AFEDIV_0);
		ri->RFP_afediv_ovr_0[0] =
			READ_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0);
		ri->RFP_afediv_4 =
			READ_RADIO_PLLREG_30730(pi, AFEDIV_4);
	} else {
		WRITE_RADIO_PLLREG_30730(pi, AFEDIV_0,
			ri->RFP_afediv_0);
		WRITE_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0,
			ri->RFP_afediv_ovr_0[0]);
		WRITE_RADIO_PLLREG_30730(pi, AFEDIV_4,
			ri->RFP_afediv_4);
	}
}

void
wlc_phy_radio30730_papd_pllreg_save(phy_info_t *pi, bool save)
{
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	if (save) {
		ri->RFP_pll2g_42 = READ_RADIO_PLLREG_30730(pi, PLL2G_42);
		ri->RFP_pll2g_ovr_1 = READ_RADIO_PLLREG_30730(pi, PLL2G_OVR_1);
		ri->RFP_loopback_3 = READ_RADIO_PLLREG_30730(pi, LOOPBACK_3);
		ri->RFP_loopback_7 = READ_RADIO_PLLREG_30730(pi, LOOPBACK_7);
	} else {
		WRITE_RADIO_PLLREG_30730(pi, PLL2G_42, ri->RFP_pll2g_42);
		WRITE_RADIO_PLLREG_30730(pi, PLL2G_OVR_1, ri->RFP_pll2g_ovr_1);
		WRITE_RADIO_PLLREG_30730(pi, LOOPBACK_3, ri->RFP_loopback_3);
		WRITE_RADIO_PLLREG_30730(pi, LOOPBACK_7, ri->RFP_loopback_7);
	}
}

/* Save VCRO ADC setup registers for all cores.
 * Used by calmgr to save state before calibrations run on all cores.
 */
void
wlc_phy_radio30730_vcro_adc_setup_save(phy_info_t *pi, uint8 cores_bitmap)
{
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_CAL(("wl%d: %s cores_bitmap=0x%x\n",
		pi->sh->unit, __FUNCTION__, cores_bitmap));

	FOREACH_CORE(pi, core) {
		if (!(cores_bitmap & (1 << core))) {
			continue;
		}
		ri->vcro_6_save[core] = READ_RADIO_REG_30730(pi, VCRO_6, core);
		ri->vcro_ovr_0_save[core] =
			READ_RADIO_REG_30730(pi, VCRO_OVR_0, core);
	}
}

/* Restore VCRO ADC setup registers for all cores.
 * Used by calmgr to restore state after calibrations complete.
 */
void
wlc_phy_radio30730_vcro_adc_setup_restore(phy_info_t *pi, uint8 cores_bitmap)
{
	uint8 core;
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_CAL(("wl%d: %s cores_bitmap=0x%x\n",
		pi->sh->unit, __FUNCTION__, cores_bitmap));

	FOREACH_CORE(pi, core) {
		if (!(cores_bitmap & (1 << core))) {
			continue;
		}
		WRITE_RADIO_REG_30730(pi, VCRO_6, core, ri->vcro_6_save[core]);
		WRITE_RADIO_REG_30730(pi, VCRO_OVR_0, core,
			ri->vcro_ovr_0_save[core]);
	}
}

/* Setup VCRO ADC for all cores.
 * This function powers up the ADC and enables VCRO input for calibrations.
 * Can be called by AFE cal internally or by calmgr for all-core calibrations.
 */
void
wlc_phy_radio30730_vcro_adc_setup(phy_info_t *pi, uint8 cores_bitmap)
{
	uint8 core;

	PHY_CAL(("wl%d: %s cores_bitmap=0x%x\n",
		pi->sh->unit, __FUNCTION__, cores_bitmap));

	/* Setup radio registers for all cores in bitmap */
	FOREACH_CORE(pi, core) {
		if (!(cores_bitmap & (1 << core))) {
			continue;
		}

		/* ADC power up (2G uses rx2g_ prefix and VCRO_6 register) */
		MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_ich_pu, 1);
		MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_qch_pu, 1);
		MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_pu, 1);
		MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_ich_pu, 1);
		MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_vcro_pu, 1);
	}
}

/* Main AFE calibration entry point */
void wlc_phy_radio30730_afecal(phy_info_t *pi)
{
	uint8 core, max_chains;
	uint16 rfctrlIntc[PHY_CORE_MAX];
	uint8 otp_dcdac_code[PHY_CORE_MAX] = {0};
	uint16 dcdac_offset_q8[PHY_CORE_MAX];
	/* Local copy of phyrxchains & EnTx bits before overwrite */
	uint8 enRx = 0;
	uint8 enTx = 0;
	bool save_rxchain = FALSE;
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	/* Save rfctrlIntc value before rfseq setting */
	FOREACH_CORE(pi, core)
		rfctrlIntc[core] = READ_PHYREGCE(pi, RfctrlIntc, core);

	/* Disable PA during rfseq setting */
	FOREACH_CORE(pi, core) {
		MOD_PHYREGCE(pi, RfctrlIntc, core, override_ext_pa, 1);
		MOD_PHYREGCE(pi, RfctrlIntc, core, ext_2g_papu, 0);
	}

	/* Save and overwrite chains, Cals over all possible Tx/Rx cores */
	max_chains = stf_shdata->hw_phytxchain | stf_shdata->hw_phyrxchain;

	/* Save and overwrite chains if needed */
	if (stf_shdata->phyrxchain != stf_shdata->hw_phyrxchain) {
		wlc_phy_update_rxchains((wlc_phy_t *)pi, &enRx, &enTx,
			max_chains, max_chains);
		save_rxchain = TRUE;
	}

	/* Save radio and PLL registers */
	phy_ac_reg_cache_save(pi_ac, RADIOREGS_AFECAL);
	wlc_phy_radio30730_afe_cal_pllreg_save(pi, TRUE);

	/* Setup radio registers for all cores. */
	wlc_phy_radio30730_vcro_adc_setup(pi, max_chains);

	/* Per-core dcdac_offset in Q8 format. Default is 1.0 -> 256. If a valid
	 * (non-zero) ATE-calibrated code is programmed in OTP for the core, use it
	 * instead. The OTP code is in Q6, so shift left by 2 to get Q8.
	 */
	wlc_phy_radio30730_otp_read_tia_dcdac_offset_cal_code(pi,
		otp_dcdac_code);
	for (core = 0; core < PHY_CORE_MAX; core++) {
		if (otp_dcdac_code[core] != 0) {
			dcdac_offset_q8[core] =
				(uint16)otp_dcdac_code[core] << 2;
			PHY_CAL(("wl%d: %s: core %d using OTP dcdac_offset code %d "
				"(Q8 = %d)\n", pi->sh->unit, __FUNCTION__, core,
				otp_dcdac_code[core], dcdac_offset_q8[core]));
		} else {
			dcdac_offset_q8[core] = DCDAC_OFFSET_Q8_NOM_30730;
		}
	}

	/* Run ADC calibration for all modes */

	/* RX mode (cal_mode=0), I-rail, bypass_dc=0 */
	wlc_phy_radio30730_adc_cal_main(pi, max_chains, 0, TRUE, FALSE,
		dcdac_offset_q8);

	/* DPD mode (cal_mode=1), I-rail, bypass_dc=0 */
	wlc_phy_radio30730_adc_cal_main(pi, max_chains, 1, TRUE, FALSE,
		dcdac_offset_q8);

	/* TSSI mode (cal_mode=2), I-rail, bypass_dc=0 */
	wlc_phy_radio30730_adc_cal_main(pi, max_chains, 2, TRUE, FALSE,
		dcdac_offset_q8);

	/* Restore radio and PLL registers */
	phy_ac_reg_cache_restore(pi_ac, RADIOREGS_AFECAL);
	wlc_phy_radio30730_afe_cal_pllreg_save(pi, FALSE);

	/* Restore Rx and Tx chains */
	if (save_rxchain)
		wlc_phy_restore_rxchains((wlc_phy_t *)pi, enRx, enTx);

	/* Restore rfctrlIntc value after rfseq setting */
	FOREACH_CORE(pi, core)
		WRITE_PHYREGCE(pi, RfctrlIntc, core, rfctrlIntc[core]);
}

void
wlc_phy_radio30730_afe_cal_main(phy_info_t *pi)
{
	/* Alias to the main AFE cal function */
	wlc_phy_radio30730_afecal(pi);
}

void
wlc_phy_radio30730_rx_iq_cal_pllreg_save(phy_info_t *pi, bool save)
{
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));
	if (save) {
		ri->RFP_pll2g_42 = READ_RADIO_PLLREG_30730(pi, PLL2G_42);
		ri->RFP_pll2g_ovr_1 = READ_RADIO_PLLREG_30730(pi, PLL2G_OVR_1);
	} else {
		WRITE_RADIO_PLLREG_30730(pi, PLL2G_42, ri->RFP_pll2g_42);
		WRITE_RADIO_PLLREG_30730(pi, PLL2G_OVR_1, ri->RFP_pll2g_ovr_1);
	}
}

void
wlc_phy_radio30730_hs_loopback(phy_info_t *pi, bool swap_ab, uint16 DepthCount, bool wbcal)
{
}

void
wlc_phy_radio30730_adc_offset_gain_cal(phy_info_t *pi, bool wbcal, int8 cal_core)
{
}

void
wlc_phy_radio30730_afe_div_ratio(phy_info_t *pi, uint8 use_ovr, chanspec_t chanspec_sc,
	uint8 sc_mode, bool wbcal_duallane_mode, uint8 dac_rate_mode, bool wbcal)
{
}

void
wlc_phy_radio30730_set_tx_notch(phy_info_t *pi)
{
}

void
wlc_phy_radio30730_pmu_pll_pwrup(phy_info_t *pi, bool pwrup)
{
	/* proc 30730_pmu_pll_pwrup to power up aux PLL
	 * pll_num = 0 always, RADIO_PLL_OVR = 1 always
	 */
	uint8 pupdbit = pwrup ? 0x1 : 0x0;
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* 1. LDO power up and LDO reset */
	/* Master VCO LDO power up - also enables PFD and MMD LDO */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_ldo_pu, pupdbit);

	/* Power up ADC supply switch */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_1, ovr_AUX_PLL_spurcal_ADC_en, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_45, AUX_PLL_spurcal_ADC_en, 0x1);
	/* Reset signal for big R bypass ON */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_44, AUX_PLL_pulse1, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_44, AUX_PLL_pulse3, 0x1);
	/* Reset ADC digital ON */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_dtemp_rst_n, 0x0);

	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_ctr_var_bias_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_ctr_var_bias_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_Xtal_buff_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_Xtal_buff_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_Ref_buff_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_Ref_buff_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_clk_vcocal_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_clk_vcocal_pu,
		ISSIM_ENAB(pi->sh->sih) ? 0x0 : pupdbit);

	/* VCO CAL reset ON */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_VCO_VCOCAL_rstb, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_VCO_VCOCAL_rstb, 0x0);
	/* VCO nmos/pmos bias reset ON */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_bias_nmos_rst, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_bias_pmos_rst, 0x1);
	/* VCO LDO reset toggle */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0,
		ovr_AUX_PLL_VCO_ctr_ldo_bias_rst, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_ldo_bias_rst, 0x1);
	PHY_OSL_DELAY(pi, 2);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_ldo_bias_rst, 0x0);

	/* 2. PLL power up */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_PhaseDtector_Pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_PhaseDtector_Pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_VCO_ctr_core_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_core_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_1, ovr_AUX_PLL_vco_div1_logen_pu,
		0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_vco_div1_logen_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_1, ovr_AUX_PLL_vco_div2_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_vco_div2_pu, pupdbit);
	/* Power up ADC related type2 path */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_ADC_clk_en_at_mmd, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_clk_adc_en_at_adc, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_preamp_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_preamp_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_adc_bias_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_adc_bias_pu, pupdbit);

	/* ADC reset ON */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_reset_adc, 0x1);
	/* MMD, Int Div6, DSM reset ON */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_MMD_rst, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_44, AUX_PLL_int_div_reset_in, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_DSM_rst_n, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_DSM_rst_n, 0x0);

	/* VCO CAL reset OFF */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_VCO_VCOCAL_rstb, 0x1);
	/* VCO nmos/pmos bias reset OFF */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_bias_nmos_rst, 0x0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_bias_pmos_rst, 0x0);

	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_MMD_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_MMD_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_int_div_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_int_div_pu, pupdbit);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_1, ovr_AUX_PLL_synth_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_synth_pu, pupdbit);

	/* 3. After 2us */
	PHY_OSL_DELAY(pi, 2);
	/* MMD, Int Div6, DSM reset OFF */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_MMD_rst, 0x0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_44, AUX_PLL_int_div_reset_in, 0x0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_DSM_rst_n, 0x1);

	/* 4. After 2us */
	PHY_OSL_DELAY(pi, 2);
	/* ADC reset OFF */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_reset_adc, 0x0);
	/* Reset ADC digital OFF */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_41, AUX_PLL_dtemp_rst_n, 0x1);
	/* Reset signal for big R bypass OFF */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_44, AUX_PLL_pulse1, 0x0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_44, AUX_PLL_pulse3, 0x0);
}

void
wlc_phy_radio30730_pu_rx_core(phy_info_t *pi, uint core, uint ch, bool restore)
{
}

void wlc_phy_radio30730_afediv_pu(phy_info_t *pi, uint8 pll_core, bool pwrup)
{
}

void wlc_phy_radio30730_afediv_control(phy_info_t *pi, uint8 mode)
{
}

void
wlc_phy_radio30730_afe_list(phy_info_t *pi, chanspec_t chanspec)
{
	const chan_afediv2G_t *chan_afediv;
	uint16 rxadc_div = 0;
	uint16 tssiadc_div = 0;
	uint16 adcdiv_tssi = 0;
	bool  low_rate_tssi = pi->u.pi_acphy->sromi->srom_low_adc_rate_en;

	/* Get the AFE divide ratio's from tuning file */
	wlc_phy_radio30730_get_afe_div(pi, chanspec, &chan_afediv);

	/* Setting Main Path 4x4 AFE div settings */
	rxadc_div = CHSPEC_IS20(chanspec) ? chan_afediv->rx_adc_div_20M :
		chan_afediv->rx_adc_div_40M;
	tssiadc_div = CHSPEC_IS20(chanspec) ? chan_afediv->tssi_adc_div_20M :
		chan_afediv->tssi_adc_div_40M;

	/* afediv block does not provide fs for txdac at aux, txdac_fs is directly from dtx */
	/* no low_rate_tssi_divider ratio for afediv block at Aux, loopback fs from dtx 300M */

	if (low_rate_tssi) {
		adcdiv_tssi = tssiadc_div;
	} else {
		adcdiv_tssi = rxadc_div;
	}
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_TSSI_MODE, afediv_tssi_div_value, adcdiv_tssi);
	MOD_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0, ovr_adc_div1, 0);
}

void wlc_phy_radio30730_pll_logen_pu_sel(phy_info_t *pi, uint8 mode_p1c, uint8 pll_core)
{
}

void wlc_phy_radio30730_logen_core_setup(phy_info_t *pi, chanspec_t chanspec_sc,
	bool zwdfs, bool restore)
{
}

void wlc_phy_radio30730_refdoubler_delay_cal(phy_info_t *pi)
{
}

void wlc_phy_radio30730_vco2afeclk_remove(phy_info_t *pi)
{
}

void wlc_phy_radio30730_vco2afeclk(phy_info_t *pi, uint8 vco_dac_div, uint8 vco_adc_div1)
{
}

void
wlc_phy_radio30730_lut_write_array(phy_info_t *pi, uint16 address,
	uint16 array_size, const uint16 *values, uint8 lut_core_num,
	bool use_broadcast, bool reverse_order, bool sw_war)
{
	uint16 idx;
	uint8 core;
	if (lut_core_num == LUT_30730_ALL_CORES) {
		if (use_broadcast) {
			WRITE_RADIO_ALLREG_30730(pi, TABLENUMBER, address);
			for (idx = 0; idx < array_size; idx++) {
				WRITE_RADIO_ALLREG_30730(pi, TABLEINDEX,
					reverse_order ? array_size - idx - 1 : idx);
				WRITE_RADIO_ALLREG_30730(pi, TABLEDATA, values[idx]);
				if (sw_war) {
					READ_RADIO_ALLREG_30730(pi, TABLEDATA);
				}
			}
		} else {
			FOREACH_CORE(pi, core) {
				WRITE_RADIO_REG_30730(pi, TABLENUMBER, core, address);
				for (idx = 0; idx < array_size; idx++) {
					WRITE_RADIO_REG_30730(pi, TABLEINDEX, core,
						reverse_order ? array_size - idx - 1 : idx);
					WRITE_RADIO_REG_30730(pi, TABLEDATA, core, values[idx]);
					if (sw_war) {
						READ_RADIO_REG_30730(pi, TABLEDATA, core);
					}
				}
			}
		}
	} else {
		WRITE_RADIO_REG_30730(pi, TABLENUMBER, lut_core_num, address);
		for (idx = 0; idx < array_size; idx++) {
			WRITE_RADIO_REG_30730(pi, TABLEINDEX, lut_core_num,
				reverse_order ? array_size - idx - 1 : idx);
			WRITE_RADIO_REG_30730(pi, TABLEDATA, lut_core_num, values[idx]);
			if (sw_war) {
				READ_RADIO_REG_30730(pi, TABLEDATA, lut_core_num);
			}
		}
	}
}

void
wlc_phy_radio30730_get_afe_div(phy_info_t *pi, chanspec_t chanspec,
	const chan_afediv2G_t **chan_afediv)
{
	uint32 index;
	uint32 tbl_len = 0;
	const chan_afediv2G_t *p_chan_afediv_tbl = NULL;
	uint8 channel = CHSPEC_CHANNEL(chanspec);

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Choose the right table to use */
	tbl_len = phy_get_chan_afediv_tbl_30730(pi, &p_chan_afediv_tbl);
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
wlc_phy_radio30730_get_pll_tune(phy_info_t *pi, chanspec_t chanspec,
	const chan_info_radio30730_pll_tune_t **pll_tune)
{
	uint32 index;
	uint32 tbl_len = 0;
	const chan_info_radio30730_pll_t *p_pll_tbl = NULL;
	uint freq;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	freq = wf_channel2mhz(CHSPEC_CHANNEL(chanspec),
		WF_CHAN_FACTOR_2_4_G);

	/* Get PLL tuning table */
	tbl_len = phy_get_chan_pll_tune_tbl_30730(pi, &p_pll_tbl);

	/* Find matching frequency entry */
	for (index = 0; index < tbl_len && p_pll_tbl[index].freq != freq;
		index++);

	if (index >= tbl_len) {
		PHY_ERROR(("wl%d: %s: freq %d MHz not found in PLL tune table\n",
			pi->sh->unit, __FUNCTION__, freq));
		if (!PHY_ISSIM_ENAB(pi->sh->sih)) {
			ASSERT(index < tbl_len);
		}
		return -1;
	}

	*pll_tune = &p_pll_tbl[index].pll_tune;
	return 0;
}

void
wlc_phy_radio30730_pll_tune(phy_info_t *pi,
	const chan_info_radio30730_pll_tune_t *pll_tune)
{
	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Write PLL tuning register values
	 * Based on 30730_rev6_tuning.tcl mimorf_def(30730_rev6_pll_regs_2g)
	 */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_0,
		AUX_PLL_VCO_VCOCAL_TargetCount20_lsb,
		pll_tune->AUX_PLL_VCO_VCOCAL_TargetCount20_lsb);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_1,
		AUX_PLL_VCO_VCOCAL_TargetCountAdjust_lsb,
		pll_tune->AUX_PLL_VCO_VCOCAL_TargetCountAdjust_lsb);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_14, pll_2g_dsm_wild_base_lsb,
		pll_tune->pll_2g_dsm_wild_base_lsb);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_15, AUX_PLL_VCO_VCOCAL_LoFreq,
		pll_tune->AUX_PLL_VCO_VCOCAL_LoFreq);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_16, pll_2g_dsm_wild_base_msb,
		pll_tune->pll_2g_dsm_wild_base_msb);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_17, AUX_PLL_VCO_VCOCAL_InitCap,
		pll_tune->AUX_PLL_VCO_VCOCAL_InitCap);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_17,
		AUX_PLL_VCO_VCOCAL_TargetCount20_msb,
		pll_tune->AUX_PLL_VCO_VCOCAL_TargetCount20_msb);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_19, AUX_PLL_VCO_VCOCAL_Slope6,
		pll_tune->AUX_PLL_VCO_VCOCAL_Slope6);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_19,
		AUX_PLL_VCO_VCOCAL_TargetCountAdjust_msb,
		pll_tune->AUX_PLL_VCO_VCOCAL_TargetCountAdjust_msb);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_7, AUX_PLL_VCO_VCOCAL_XtalCount16,
		pll_tune->AUX_PLL_VCO_VCOCAL_XtalCount16);

	/* PLL settings for PN improvement */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_39, AUX_PLL_ctr_KVCO_mode, 0x0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_32, AUX_PLL_VCO_ctr_ldo_vref_ctrl, 0x10);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_core_hp_mode_en, 0x1);

	/* KVCO enable settings */
	MOD_RADIO_PLLREG_30730(pi, PLL2G_OVR_0, ovr_AUX_PLL_VCO_ctr_kvco_en, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_43, AUX_PLL_VCO_ctr_kvco_en, 0x1);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_31, AUX_PLL_VCO_ctr_kvco, 0xf);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_29, AUX_PLL_VCO_VCOCAL_Overlap, 0xe);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_35, AUX_PLL_ctr_KVCO_doubler, 0x7);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_44, AUX_PLL_sign_res_feed_through, 0x0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_45, AUX_PLL_switch_double_kvco_cap, 0x1);
}

/* Setting up Av/Vmid for TSSI or tempsense purpose */
void
wlc_phy_radio30730_set_AvVmid(phy_info_t *pi, uint8 Av, uint8 Vref, uint8 Attn, uint8 core)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	uint8 Av_tbl[8] = {3, 4, 5, 6, 7, 8, 9, 10};
	Av = Av & 0x7; // make sure Av is in range [0:7], not out of bound of Av_tbl

	MOD_RADIO_REG_30730(pi, LOOPBACK_2, core, loopback_iqcal_voltage_mode_RinTIA,
			Av_tbl[Av]);
	MOD_RADIO_REG_30730(pi, TSSI_TIA_1, core, tia_g22_tssi, 8);
	/* Reduce TIA Filt BW */
	MOD_RADIO_REG_30730(pi, TSSI_TIA_2, core, tia_c22_tssi, 0x1f);
	MOD_RADIO_REG_30730(pi, LOOPBACK_2, core, loopback_eTSSI_att, Attn);
	MOD_RADIO_REG_30730(pi, LOOPBACK_0, core, loopback_vref_gen, Vref);
}

void
wlc_phy_radio30730_tssi_rail(phy_info_t *pi, uint8 core, bool is_i_rail)
{
	// phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	/* save radio config before changing it */
	// phy_ac_reg_cache_save(pi_ac, RADIOREGS_TSSI_RAIL);

	/* This stores off and sets Radio-Registers for Tx-iqlo-Calibration;
	 * inits & abbreviations
	 */
	if (is_i_rail) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_ich_path_on, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_qch_path_on, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx2g_adc_ich_pu, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx2g_adc_qch_pu, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_6, core,
				rx2g_adc_ich_pu, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_6, core,
				rx2g_adc_qch_pu, 0)
		RADIO_REG_LIST_EXECUTE(pi, core);
	} else {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_ich_path_on, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_TSSI_MODE, core,
				tssi_qch_path_on, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx2g_adc_ich_pu, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_OVR_0, core,
				ovr_rx2g_adc_qch_pu, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_6, core,
				rx2g_adc_ich_pu, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, VCRO_6, core,
				rx2g_adc_qch_pu, 1)
		RADIO_REG_LIST_EXECUTE(pi, core);
	}

	return;
}

void
wlc_phy_radio30730_loopback_setup(phy_info_t *pi, loopback_setup_type_radio30730_t mode, uint8 core)
{
	// phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	/* save radio config before changing it */
	// phy_ac_reg_cache_save(pi_ac, RADIOREGS_LOOPBACK);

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
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_bias_pu, loopback_bias_pu[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_iqcal_or_itssi_sw_sel, loopback_iqcal_or_itssi_sw_sel[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_eTSSI_sw_en, loopback_eTSSI_sw_en[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_sel_etssi_or_itssi, loopback_sel_etssi_or_itssi[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_vref_gen_pu, loopback_vref_gen_pu[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_testbuf_PU, loopback_testbuf_PU[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_2, core,
			loopback_testbuf_sel_test_port, loopback_testbuf_sel_test_port[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_iqcal_acbuf_pu, loopback_iqcal_acbuf_pu[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_5, core,
			loopback_iqcal2tia_sel, loopback_iqcal2tia_sel[mode])
		MOD_RADIO_REG_30730_ENTRY(pi, LOOPBACK_2, core,
			loopback_iqcal_voltage_mode_RinTIA,
			loopback_iqcal_voltage_mode_RinTIA[mode])
	RADIO_REG_LIST_EXECUTE(pi, core);

	return;
}

void
wlc_phy_radio30730_rx_bb_switch_setup(phy_info_t *pi,
	rx_bb_switch_setup_type_radio30730_t mode, uint8 core, uint8 ovrd)
{
	//phy_info_acphy_t *pi_ac = pi->u.pi_acphy;

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	/* save radio config before changing it */
	//phy_ac_reg_cache_save(pi_ac, RADIOREGS_RX_BB_SWITCH);

	if (mode == loopback_setup_radio30730_rx_wlan) {
		/* No TCL implement yet */
	} else if (mode == loopback_setup_radio30730_auxpga) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_6, core,
				tia_sw_gpaio, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_sw_aux_adc, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_sw_aux_adc, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_bias_pu, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_qch_pu, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_ich_pu, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_opamp_pu, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_input_aux_bias_rst, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core,
				ovr_tia_input_opamp_bias_rst, ovrd)

			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_bias_pu, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_ich_pu, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_qch_pu, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_opamp_pu, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_25, core,
				tia_short, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_input_aux_bias_rst, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_input_opamp_bias_rst, 1)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core,
				tia_opamp_input_bias_rst, 0)

			MOD_RADIO_REG_30730_ENTRY(pi, TIA_2, core,
				tia_g22, 8)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g22, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_10, core,
				tia_gs_aux, 0x3f)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_gs_aux, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_c22, ovrd)
			/* c22 is always zero per Mahnaz request: */
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_8, core,
				tia_c22, 0);

			/* cutoff path between tia opamp1 and opamp2 */
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_8, core,
				tia_g12, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_1, core,
				tia_g21, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g12, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g21, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_18, core,
				tia_c11, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_c11, ovrd)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_0, core,
				tia_g11, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_g11, ovrd)

			/* power down opamp1 */
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_18, core,
				tia_opamp1_bias, 0)
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_0, core,
				ovr_tia_opamp1_bias, ovrd)
		RADIO_REG_LIST_EXECUTE(pi, core);
	} else if (mode == loopback_setup_radio30730_wbpga) {
		/* No TCL implement yet */
	} else {
		PHY_ERROR(("wl%d: %s: Unsupported mode\n",
			pi->sh->unit, __FUNCTION__));
			ASSERT(FALSE);
	}

	return;
}

void
wlc_phy_radio30730_txiqcal_pllreg_save(phy_info_t *pi, bool save)
{
	/* reuse phy_ac_radio_info_t defined in afe_cal */
	phy_ac_radio_info_t *ri = pi->u.pi_acphy->radioi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (save) {
		ri->RFP_afediv_0 =
			READ_RADIO_PLLREG_30730(pi, AFEDIV_0);
		ri->RFP_afediv_ovr_0[0] =
			READ_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0);
	} else {
		WRITE_RADIO_PLLREG_30730(pi, AFEDIV_0,
			ri->RFP_afediv_0);
		WRITE_RADIO_PLLREG_30730(pi, AFEDIV_OVR_0,
			ri->RFP_afediv_ovr_0[0]);
	}
}

#ifdef ATE_BUILD
static void wlc_phy_radio30730_dcdac_offset_cal_setup(phy_info_t *pi, uint8 core)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Save radio registers */
	phy_ac_reg_cache_save(pi->u.pi_acphy, RADIOREGS_DCDAC_OFFSET_CAL);

	/* Step 1: Force RF gain */
	wlc_phy_force_rfgain_8nm(pi, 3, 9, FALSE);

	RADIO_REG_LIST_START
		/* Step 2: Power down the RF mixer and input LO signal driving the mixer. */
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_cmres_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_cmres_pu, 0);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_cmref_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_cmref_pu, 0);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_gm_bias_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_gm_bias_pu, 0);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_gm_cmfb_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_gm_cmfb_pu, 0);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_gm_nap, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_gm_nap, 0);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_gm_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_gm_pu, 0);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_mix_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_mix_pu, 0);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_OVR_0, core, ovr_rx2g_mix_bias_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, RX2G_9, core, rx2g_mix_bias_pu, 0);

		/* Step 3: (SKIPPED) */

		/* Step 4: Setup the DC-DAC */
		/* Make the DC-DAC use uncal BG current for bias */
		MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core, tia_dcdac_bias_uncal_sel, 0x1);
		/* Power up the DC-DAC */
		MOD_RADIO_REG_30730_ENTRY(pi, TIA_OVR_1, core, ovr_tia_dcdac_pu, 1);
		MOD_RADIO_REG_30730_ENTRY(pi, TIA_24, core, tia_dcdac_pu, 0x1);
		/* Set the DC-DAC bias to make the LSB current = 0.25 uA */
		MOD_RADIO_REG_30730_ENTRY(pi, TIA_0, core, tia_dcdac_bias, 0x3);
	RADIO_REG_LIST_EXECUTE(pi, core);

	return;
}

static void wlc_phy_radio30730_dcdac_offset_cal_setcode(phy_info_t *pi, uint8 core,
	bool use_i_rail, int16 dcdac_code)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	if (use_i_rail) {
		MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_i, 0x1);
		MOD_RADIO_REG_30730(pi, TIA_10, core, tia_dcdac_i, dcdac_code);
	} else {
		MOD_RADIO_REG_30730(pi, TIA_OVR_1, core, ovr_tia_dcdac_q, 0x1);
		MOD_RADIO_REG_30730(pi, TIA_11, core, tia_dcdac_q, dcdac_code);
	}

	return;
}

static void wlc_phy_radio30730_dcdac_offset_cal_cleanup(phy_info_t *pi, uint8 core)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Release RF gain force */
	wlc_phy_force_rfgain_8nm(pi, -1, -1, FALSE);

	/* Restore radio registers */
	phy_ac_reg_cache_restore(pi->u.pi_acphy, RADIOREGS_DCDAC_OFFSET_CAL);

	return;
}

void wlc_phy_radio30730_dcdac_offset_cal(phy_info_t *pi, uint8 core, uint8 mode)
{
	/* Track if the setup is done for each core */
	static bool is_setup[PHY_CORE_MAX] = {FALSE};

	PHY_TRACE(("wl%d: %s: core %d, mode %d\n", pi->sh->unit, __FUNCTION__, core, mode));

	ASSERT(RADIOID_IS(pi->pubpi->radioid, BCM30730_ID));

	/* Configure for DC-DAC offset calibration:
	 * mode 0: setup
	 * mode 1: use i_rail = TRUE and dcdac_code = 200
	 * mode 2: use i_rail = TRUE and dcdac_code = -200
	 * mode 3: cleanup
	 *
	 * Measure the differential voltage across TSSI0 and TSSI1 pins using the
	 * GPAIO_TIA_OPAMP2_OUT_I_DIFF test point at each dcdac_code.
	 */
	if (mode == 0) {
		if (!is_setup[core]) {
			wlc_phy_radio30730_dcdac_offset_cal_setup(pi, core);
			is_setup[core] = TRUE;
		}
	} else if (mode == 1) {
		if (is_setup[core]) {
			wlc_phy_radio30730_dcdac_offset_cal_setcode(pi, core, TRUE, 200);
		}
	} else if (mode == 2) {
		if (is_setup[core]) {
			wlc_phy_radio30730_dcdac_offset_cal_setcode(pi, core, TRUE, -200);
		}
	} else if (mode == 3) {
		if (is_setup[core]) {
			wlc_phy_radio30730_dcdac_offset_cal_cleanup(pi, core);
			is_setup[core] = FALSE;
		}
	}
}

static void wlc_phy_radio30730_gpaio_sel_tp_by_num(phy_info_t *pi, uint8 tpnum)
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
	MOD_RADIO_PLLREG_30730(pi, MISC_0, gpaio_sel_15to0_port, val1);
	MOD_RADIO_PLLREG_30730(pi, MISC_1, gpaio_sel_31to16_port, val2);
	MOD_RADIO_PLLREG_30730(pi, MISC_2, gpaio_sel_47to32_port, val3);
}

void wlc_phy_radio30730_gpaio_acphy(phy_info_t *pi, wl_gpaio_option_t option, int core)
{
	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	uint8 c;
	uint16 reg_value;
	static bool tempsense_gpaio_active[PHY_CORE_MAX] = {FALSE};

	/* Power down gpaio top and other GPAIO blocks, powerdown rcal, clear all test point
	 * selection. Powering up gpaio blocks will be done inside the respective blocks.
	 */

	/* core independent registers */
	MOD_RADIO_PLLREG_30730(pi, MISC_7, gpaio_pu, 0x1);
	MOD_RADIO_PLLREG_30730(pi, MISC_7, gpaio_rcal_pu, 0x0);
	MOD_RADIO_PLLREG_30730(pi, MISC_0, gpaio_sel_15to0_port, 0x0);
	MOD_RADIO_PLLREG_30730(pi, MISC_1, gpaio_sel_31to16_port, 0x0);
	MOD_RADIO_PLLREG_30730(pi, MISC_2, gpaio_sel_47to32_port, 0x0);
	MOD_RADIO_PLLREG_30730(pi, BG_4, bg_gpaio_ctrl, 0x0);
	MOD_RADIO_PLLREG_30730(pi, BG_7, bg_pu_test_bgcore, 0x0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_39, AUX_PLL_gpaio_sel, 0x0);
	reg_value = READ_RADIO_PLLREGFLD_30730(pi, PLL2G_33, AUX_PLL_PDLDO_i_ldo_cntl);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_33, AUX_PLL_PDLDO_i_ldo_cntl, (reg_value & ~BIT0));
	reg_value = READ_RADIO_PLLREGFLD_30730(pi, PLL2G_33, AUX_PLL_MMD_LDO_ctrl);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_33, AUX_PLL_MMD_LDO_ctrl, (reg_value & ~BIT0));
	MOD_RADIO_PLLREG_30730(pi, PLL2G_37, AUX_PLL_VCO_ctr_testpoint_sel, 0x0);
	reg_value = READ_RADIO_PLLREGFLD_30730(pi, PLL2G_34, AUX_PLL_VCO_ctr_ldo_cntl);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_34, AUX_PLL_VCO_ctr_ldo_cntl, (reg_value & ~BIT0));

	/* core specific registers */
	FOREACH_CORE(pi, c) {
		RADIO_REG_LIST_START
			MOD_RADIO_REG_30730_ENTRY(pi, WLPMU_8, c, wlpmu_ADC_LDO_i_test_en, 0x0);
			MOD_RADIO_REG_30730_ENTRY(pi, WLPMU_8, c, wlpmu_BB_LDO_i_test_en, 0x0);
			MOD_RADIO_REG_30730_ENTRY(pi, DPA2G_13, c, dtx2g_gpaio_ctrl, 0x0);
			MOD_RADIO_REG_30730_ENTRY(pi, TIA_6, c, tia_sw_gpaio, 0x0);
		RADIO_REG_LIST_EXECUTE(pi, c);

		reg_value = READ_RADIO_REGFLD_30730(pi, RF, WLPMU_5, c, wlpmu_RX5G_RF_ldo_cntl);
		MOD_RADIO_REG_30730(pi, WLPMU_5, c, wlpmu_RX5G_RF_ldo_cntl, (reg_value & ~BIT0));
		reg_value = READ_RADIO_REGFLD_30730(pi, RF, VCRO_2, c, rx2g_adc_spares);
		MOD_RADIO_REG_30730(pi, VCRO_2, c, rx2g_adc_spares, (reg_value & ~BIT2));
	}

	if (option != GPAIO_TEMPSENSE_VBG_P && option != GPAIO_TEMPSENSE_VBE_P) {
		FOREACH_CORE(pi, c) {
			if (tempsense_gpaio_active[c]) {
				wlc_phy_tempsense_radio_cleanup_acphy_cacherestore(pi, c);
				tempsense_gpaio_active[c] = FALSE;
			}
		}
	}

	/* Select GPAIO test point */
	switch (option) {
		case GPAIO_OFF:
			MOD_RADIO_PLLREG_30730(pi, MISC_7, gpaio_pu, 0x0);
			break;
		case GPAIO_PMU_ADCLDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 38);
			MOD_RADIO_REG_30730(pi, WLPMU_8, core, wlpmu_ADC_LDO_i_test_en, 0x1);
			break;
		case GPAIO_PMU_BBLDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 38);
			MOD_RADIO_REG_30730(pi, WLPMU_8, core, wlpmu_BB_LDO_i_test_en, 0x1);
			break;
		case GPAIO_TEMPSENSE_VBG_P:
			if (!tempsense_gpaio_active[core]) {
				wlc_phy_tempsense_radio_setup_acphy_30730(pi, 0, 0, core);
				tempsense_gpaio_active[core] = TRUE;
			}
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 29);
			MOD_RADIO_REG_30730(pi, LOOPBACK_5, core, loopback_testbuf_GPIO_EN, 1);
			MOD_RADIO_REG_30730(pi, TEMPSENSE_0, core, WL_AUX_TS_sel_Vbe_Vbg, 0);
			break;
		case GPAIO_TEMPSENSE_VBE_P:
			if (!tempsense_gpaio_active[core]) {
				wlc_phy_tempsense_radio_setup_acphy_30730(pi, 0, 0, core);
				tempsense_gpaio_active[core] = TRUE;
			}
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 29);
			MOD_RADIO_REG_30730(pi, LOOPBACK_5, core, loopback_testbuf_GPIO_EN, 1);
			MOD_RADIO_REG_30730(pi, TEMPSENSE_0, core, WL_AUX_TS_sel_Vbe_Vbg, 1);
			break;
		case GPAIO_RX_LDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 32);
			reg_value = READ_RADIO_REGFLD_30730(pi, RF, WLPMU_5, core,
				wlpmu_RX5G_RF_ldo_cntl);
			MOD_RADIO_REG_30730(pi, WLPMU_5, core, wlpmu_RX5G_RF_ldo_cntl,
				(reg_value | BIT0));
			break;
		case GPAIO_RX_ADC_VDD:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 26);
			reg_value = READ_RADIO_REGFLD_30730(pi, RF, VCRO_2, core, rx2g_adc_spares);
			MOD_RADIO_REG_30730(pi, VCRO_2, core, rx2g_adc_spares, (reg_value | BIT2));
			break;
		case GPAIO_TX_CORE_LDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 34);
			MOD_RADIO_REG_30730(pi, DPA2G_13, core, dtx2g_gpaio_ctrl, 0x4);
			break;
		case GPAIO_TX_DIG_LDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 34);
			MOD_RADIO_REG_30730(pi, DPA2G_13, core, dtx2g_gpaio_ctrl, 0x5);
			break;
		case GPAIO_PLL_PFD_LDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 1);
			MOD_RADIO_PLLREG_30730(pi, PLL2G_39, AUX_PLL_gpaio_sel, 0x0);
			reg_value = READ_RADIO_PLLREGFLD_30730(pi, PLL2G_33,
				AUX_PLL_PDLDO_i_ldo_cntl);
			MOD_RADIO_PLLREG_30730(pi, PLL2G_33, AUX_PLL_PDLDO_i_ldo_cntl,
				(reg_value | BIT0));
			break;
		case GPAIO_PLL_MMD_LDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 1);
			MOD_RADIO_PLLREG_30730(pi, PLL2G_39, AUX_PLL_gpaio_sel, 0x0);
			reg_value = READ_RADIO_PLLREGFLD_30730(pi, PLL2G_33, AUX_PLL_MMD_LDO_ctrl);
			MOD_RADIO_PLLREG_30730(pi, PLL2G_33, AUX_PLL_MMD_LDO_ctrl,
				(reg_value | BIT0));
			break;
		case GPAIO_VCO_LDO:
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 0);
			MOD_RADIO_PLLREG_30730(pi, PLL2G_37, AUX_PLL_VCO_ctr_testpoint_sel, 0x1);
			reg_value = READ_RADIO_PLLREGFLD_30730(pi, PLL2G_34,
				AUX_PLL_VCO_ctr_ldo_cntl);
			MOD_RADIO_PLLREG_30730(pi, PLL2G_34, AUX_PLL_VCO_ctr_ldo_cntl,
				(reg_value | BIT0));
			break;
		case GPAIO_TIA_OPAMP2_OUT_I_DIFF:
			/* Measure at TSSI_C0 (tia_outp) and TSSI_C1 (tia_outn) ports */
			wlc_phy_radio30730_gpaio_sel_tp_by_num(pi, 39);
			MOD_RADIO_REG_30730(pi, TIA_6, core, tia_sw_gpaio, 0x2);
			break;
		default:
			break;
	}
}
#endif /* ATE_BUILD */

// Enabling chip in Iddq mode. (only LPO & XTAL will be ON)
void wlc_phy_radio30730_iddq_en(phy_info_t *pi)
{
	uint8 core = 0;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_BB_LDO_i_ldo_pu, 0);
	MOD_RADIO_PLLREG_30730(pi, WLPMU_10, wlpmu_VrefBB_i_pu_vrefgen, 0);
	MOD_RADIO_PLLREG_30730(pi, BG_7, bg_pu_cs_bgcore, 0);
	MOD_RADIO_PLLREG_30730(pi, BG_7, bgcore_pu, 0);
	MOD_RADIO_PLLREG_30730(pi, V2I_3, v2i_aux_pu, 0);
	MOD_RADIO_PLLREG_30730(pi, PLL2G_42, AUX_PLL_VCO_ctr_ldo_pu, 0);

	// hard-coded the for-loop to be all 4 cores always for 6719
	for (core = 0; core < 4; core++) {
		MOD_RADIO_REG_30730(pi, WLPMU_8, core, wlpmu_RX5G_RF_ldo_pu, 0);
		MOD_RADIO_REG_30730(pi, WLPMU_8, core, wlpmu_ADC_LDO_i_ldo_pu, 0);
		MOD_RADIO_REG_30730(pi, WLPMU_8, core, wlpmu_BB_LDO_i_ldo_pu, 0);

		MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_dig_pu, 0);
		MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_ich_pu, 0);
		MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_qch_pu, 0);
		MOD_RADIO_REG_30730(pi, VCRO_6, core, rx2g_adc_vcro_in_en, 0);

		MOD_RADIO_REG_30730(pi, BG_0, core, bg_v2i_pu, 0);
		MOD_RADIO_REG_30730(pi, BG_0, core, bg_v2i_pu_cs, 0);
		MOD_RADIO_REG_30730(pi, BG_0, core, bg_v2i_pu_mirror, 0);

		MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_dig_pu, 1);
		MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_ich_pu, 1);
		MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_qch_pu, 1);
		MOD_RADIO_REG_30730(pi, VCRO_OVR_0, core, ovr_rx2g_adc_vcro_in_en, 1);
	}
}
