/*
 *	ACPHY TXGAIN TABLE CAL module implementation
 *	This module calibrated the Tx gain table at the switch attenuation points
 *	so as to get a 0.5dB step between any two gain indices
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
 */
#include <phy_ac_info.h>
#include <phy_type_rxiqcal.h>
#include <phy_ac_radio.h>
#include <bcm_math.h>
#include <phy_utils_channel.h>
#include <phy_utils_math.h>
#include <phy_utils_reg.h>
#include <phy_utils_var.h>
#include <phy_rstr.h>
#include <phy_calmgr_api.h>
#include <phy_antdiv_api.h>
#include <phy_rxgcrs_api.h>
#include <phy_ac_rxiqcal.h>
#include <phy_ac_txgaincal.h>
#include <phy_ac_tbl.h>
#include <phy_cfg.h>

#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmstdlib_s.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <wlc_phytbl_ac.h>
#include <phy_ac.h>
#include "phy_type_tbl.h"
#include <wlc_phyreg_ac.h>

#include <wlc_radioreg_30719.h>
#include <wlc_radioreg_30730.h>

#include <phy_ac_radio_30719.h>
#include <phy_ac_radio_30730.h>

/* Division of integers with output rounded to the nearest integer */
#define ROUND_DIV(numr, denomr)		(((numr) + ((denomr)>>1))/(denomr))

#define	TXGAIN_MAX_RF_ATTEN_POINTS			16u
#define NUM_BITS_FOR_SCALE_FACTOR			15u

/* Bit mask for Tx Gain code 48 bits */
#define TXGAIN_SCALAR_UNITYGAIN         256
#define TXGAIN_SCALAR_POS2DBGAIN        322
#define TXGAIN_SCALAR_NEG2DBGAIN        203

/* Tx gain cal done related */
/* HR: added instead of phy_sbankmgr.h */
#define PHY_SBANK_NUM_MAX                               2u
#define	MAX_NUM_BANDS					2u
#define	BAND_TXGAINCAL_2G				0u
#define	BAND_TXGAINCAL_5G				0u
#define	BAND_TXGAINCAL_6G				1u

#define Sublut3BiasFor2GiPA	-2

/* module private states */
struct phy_ac_txgaincal_info {
	phy_info_t		*pi;
	phy_ac_info_t		*aci;
	phy_txgaincal_info_t	*cmn_info;

	/* cal status and srom vars */
	bool	cal_done_current_channel[PHY_SBANK_NUM_MAX];
	bool	cal_interupted_due_to_cts2self[PHY_SBANK_NUM_MAX];

	uint8	avswitch_idx; /* index at which AvVmid is switched to maximize idle tssi range */
	uint8	num_atten_switch; /* number of atten switch */

	/* Gain table parsing related info */
	uint8	skipcal_idx[PHY_TXGAINCAL_MAXNUM_RFATTENCHNG]; /* indicates cal skip idx */
	uint8	gaincal_idx[PHY_TXGAINCAL_MAXNUM_RFATTENCHNG]; /* idx where sublut switches */
	uint8	sublut_idx[PHY_TXGAINCAL_MAXNUM_RFATTENCHNG]; /* sublutidx for cal comp */

	/* last computed fine-gain comp value per core/atten-switch idx, for debug dump */
	int8	compval[PHY_CORE_MAX][PHY_TXGAINCAL_MAXNUM_RFATTENCHNG];
};

typedef struct {
	phy_ac_txgaincal_info_t		info;
} phy_ac_txgaincal_mem_t;

static void phy_ac_txgaincal_nvram_attach(phy_info_t *pi, phy_ac_txgaincal_info_t *txgaincali);
static void phy_ac_txgaincal_save_restore_txpwrindex(phy_ac_txgaincal_info_t *txgaincali,
		uint8 restore, uint8 *txpwrindex, uint16 *bbmult);
static void phy_ac_txgaincal_using_tssi_path(phy_ac_txgaincal_info_t *txgaincali);
static void phy_ac_txgaincal_parse_gaintbl(phy_info_t *pi, phy_ac_txgaincal_info_t *txgaincali);
static int8 phy_ac_gaincorr_finegain_dB2scalar(int32 gaincorr);

/* register phy type specific implementation */
phy_ac_txgaincal_info_t *
BCMATTACHFN(phy_ac_txgaincal_register_impl)(phy_info_t *pi, phy_ac_info_t *aci,
	phy_txgaincal_info_t *cmn_info)
{
	phy_ac_txgaincal_info_t *ac_info;
	phy_type_txgaincal_fns_t fns;

	PHY_CAL(("phy_ac_txgaincal_register_impl\n"));

	/* allocate all storage together */
	if ((ac_info = phy_malloc(pi, sizeof(phy_ac_txgaincal_mem_t))) == NULL) {
		PHY_ERROR(("phy_ac_txgaincal_register_impl: phy_malloc failed\n"));
		goto fail;
	}

	/* Initialize params */
	ac_info->pi = pi;
	ac_info->aci = aci;
	ac_info->cmn_info = cmn_info;
	/* Read srom params from nvram */
	phy_ac_txgaincal_nvram_attach(pi, ac_info);

	/* register PHY type specific implementation */
	bzero(&fns, sizeof(fns));
	fns.ctx = ac_info;

	if (phy_txgaincal_register_impl(cmn_info, &fns) != BCME_OK) {
		PHY_ERROR(("phy_ac_txgaincal_register_impl: phy_txgancal_register_impl failed\n"));
		goto fail;
	}

	return ac_info;

	/* error handling */
fail:
	phy_ac_txgaincal_unregister_impl(ac_info);
	return NULL;
}

void
BCMATTACHFN(phy_ac_txgaincal_unregister_impl)(phy_ac_txgaincal_info_t *ac_info)
{
	phy_txgaincal_info_t *cmn_info;
	phy_info_t *pi;

	if (ac_info == NULL)
		return;

	cmn_info = ac_info->cmn_info;
	pi = ac_info->pi;

	PHY_CAL(("phy_ac_txgaincal_unregister_impl\n"));

	/* unregister from common */
	phy_txgaincal_unregister_impl(cmn_info);

	// pi->u.pi_acphy->ac_rxcal_phyregs_orig = NULL;
	phy_mfree(pi, ac_info, sizeof(phy_ac_txgaincal_mem_t));
}

static void
BCMATTACHFN(phy_ac_txgaincal_nvram_attach)(phy_info_t *pi, phy_ac_txgaincal_info_t *txgaincali)
{
	/* phy_info_t *pi = txgaincali->pi; */
	int cal_en = 0;

	cal_en = 1;

	if (cal_en) {
		txgaincali->avswitch_idx = 0;
		for (uint idx = 0; idx < PHY_TXGAINCAL_MAXNUM_RFATTENCHNG; idx++) {
			txgaincali->skipcal_idx[idx] = 0;
		}
		/* phy_ac_txgaincal_parse_gaintbl(pi, txgaincali); */
	}
}

static void
phy_ac_txgaincal_parse_gaintbl(phy_info_t *pi, phy_ac_txgaincal_info_t *txgaincali)
{
	txgaincali->num_atten_switch = 0;
	if (IS_67195G(pi) || ACMAJORREV_140(pi->pubpi->phy_rev)) {

		switch (pi->u.pi_acphy->sromi->srom_txgaintbl_idx_epa5g) {
			case 0:
				txgaincali->num_atten_switch = 3;
				txgaincali->gaincal_idx[0] = 20;
				txgaincali->gaincal_idx[1] = 45;
				txgaincali->gaincal_idx[2] = 58;
				txgaincali->sublut_idx[0] = 4;
				txgaincali->sublut_idx[1] = 6;
				txgaincali->sublut_idx[2] = 3;

				break;
			case 1:
				txgaincali->num_atten_switch = 3;
				txgaincali->gaincal_idx[0] = 11;
				txgaincali->gaincal_idx[1] = 51;
				txgaincali->gaincal_idx[2] = 67;
				txgaincali->sublut_idx[0] = 7;
				txgaincali->sublut_idx[1] = 6;
				txgaincali->sublut_idx[2] = 3;

				break;
			case 2:
				txgaincali->num_atten_switch = 2;
				txgaincali->gaincal_idx[0] = 40;
				txgaincali->gaincal_idx[1] = 56;
				txgaincali->sublut_idx[0] = 6;
				txgaincali->sublut_idx[1] = 3;

				break;
			default:
				txgaincali->num_atten_switch = 3;
				txgaincali->gaincal_idx[0] = 20;
				txgaincali->gaincal_idx[1] = 45;
				txgaincali->gaincal_idx[2] = 58;
				txgaincali->sublut_idx[0] = 4;
				txgaincali->sublut_idx[1] = 6;
				txgaincali->sublut_idx[2] = 3;

		}

	} else if (IS_67192G(pi) || ACMAJORREV_144(pi->pubpi->phy_rev)) {
		if (PHY_IPA(pi)) {
			txgaincali->num_atten_switch = 2;
			txgaincali->gaincal_idx[0] = 47;
			txgaincali->gaincal_idx[1] = 55;
			txgaincali->sublut_idx[0] = 2;
			txgaincali->sublut_idx[1] = 3;
		} else {
			switch (pi->u.pi_acphy->sromi->srom_txgaintbl_idx_epa2g) {
			case 0:
				txgaincali->num_atten_switch = 2;
				txgaincali->gaincal_idx[0] = 47;
				txgaincali->gaincal_idx[1] = 55;
				txgaincali->sublut_idx[0] = 2;
				txgaincali->sublut_idx[1] = 3;
				break;
			case 1:
				// Designed for WSD FEM with txidx0 = -1dBm under room temp
				txgaincali->num_atten_switch = 2;
				txgaincali->gaincal_idx[0] = 28;
				txgaincali->gaincal_idx[1] = 36;
				txgaincali->sublut_idx[0] = 2;
				txgaincali->sublut_idx[1] = 3;
				break;
			default:
				txgaincali->num_atten_switch = 2;
				txgaincali->gaincal_idx[0] = 47;
				txgaincali->gaincal_idx[1] = 55;
				txgaincali->sublut_idx[0] = 2;
				txgaincali->sublut_idx[1] = 3;
			}
		}
	}
}

static void
phy_ac_txgaincal_save_restore_txpwrindex(phy_ac_txgaincal_info_t *txgaincali, uint8 restore,
	uint8 *txpwrindex, uint16 *bbmult)
{
	phy_info_t *pi = txgaincali->pi;
	uint8 core;

	FOREACH_CORE(pi, core) {
		if (restore == 1) {
			wlc_phy_set_txpwr_by_index_acphy(pi, (1 << core), txpwrindex[core]);
			wlc_phy_set_tx_bbmult_acphy(pi, &(bbmult[core]), core);
		} else {
			txpwrindex[core] = pi->u.pi_acphy->txpwrindex[core];
			wlc_phy_get_tx_bbmult_acphy(pi, &(bbmult[core]), core);
		}
	}
}

void
phy_ac_txgaincal_getcorr(phy_info_t *pi, uint16* gaincaltbl, uint8 core)
{
	phy_ac_info_t *pi_ac = (phy_ac_info_t *)pi->u.pi_acphy;
	phy_ac_txgaincal_info_t *ti = pi_ac->txgaincali;

	// ASSERT(PHY_TX_CAP(pi));   Not supported in Access

	/*  Coomented out for now since the radio functions are not ready.
	for (int k = 0; k < ti->num_atten_switch; k++) {
		gaincaltbl[k] = phy_ac_radio_gaincorr_read_lut(pi, ti->sublut_idx[k], core);
	}
	*/

	uint16 fg_offset = 0;
	for (int k = 0; k < ti->num_atten_switch; k++) {
		gaincaltbl[k] = fg_offset;
	}
}

uint8
phy_ac_txgaincal_get_num_atten_switch(phy_ac_txgaincal_info_t *txgaincali)
{
	return txgaincali->num_atten_switch;
}

int8
phy_ac_txgaincal_get_compval(phy_ac_txgaincal_info_t *txgaincali, uint8 core, uint8 k)
{
	return txgaincali->compval[core][k];
}

bool
phy_ac_txgaincal_get_cal_done(phy_ac_txgaincal_info_t *txgaincali)
{
	uint8 sbidx = 0;
	return txgaincali->cal_done_current_channel[sbidx];
}

void
phy_ac_txgaincal_reset(phy_info_t *pi)
{
	phy_ac_info_t *pi_ac = (phy_ac_info_t *)pi->u.pi_acphy;
	phy_ac_txgaincal_info_t *ti = pi_ac->txgaincali;
	uint8  core;
	uint8  k;
	uint8 sbidx = 0;
	/* phy_sbank_idx_t sbidx = phy_sbankmgr_sbidx_curr_get(pi); */

	ti->cal_done_current_channel[sbidx] = FALSE;

	FOREACH_CORE(pi, core) {
		for (k = 0; k < ti->num_atten_switch; k++) {
			ti->compval[core][k] = 0;
		}
	}
	/* do not call radio subtable rest proc on emulation platform */
	if (ISSIM_ENAB(pi->sh->sih)) {
		return;
	}
	// write back the default values to the subtable locations
	// changed during gain-step cal
	/* Radio functions are not ready for writting the luts
		FOREACH_CORE(pi, core) {
			for (k = 0; k < ti->num_atten_switch; k++) {
				phy_ac_radio_gaincorr_update_lut(pi, 0,
					ti->sublut_idx[k], core, sbidx);
			}
		}
	*/
}

int
phy_ac_txgaincal_top(phy_info_t *pi)
{
	phy_ac_info_t *pi_ac = (phy_ac_info_t *)pi->u.pi_acphy;
	phy_ac_txgaincal_info_t *ti = pi_ac->txgaincali;
	uint8 txpwrindex[PHY_CORE_MAX];
	uint16 bbmult[PHY_CORE_MAX];
	uint8 tx_pwr_ctrl_state = PHY_TPC_HW_OFF;
	bool suspend = FALSE;

	phy_ac_txgaincal_parse_gaintbl(pi, pi_ac->txgaincali);

	/* if the gainstep cal and comp has NOT been
		already done for this channel, do the cal */
	if (phy_ac_txgaincal_check_skip(pi)) {
		PHY_CAL(("Tx gaintable step cal done already\n"));
		return BCME_OK;
	} else {
		PHY_CAL(("Tx gaintable step cal - \n"));
	}

	wlc_phy_conditional_suspend(pi, &suspend);
	phy_rxgcrs_stay_in_carriersearch(pi->rxgcrsi, TRUE);

	/* Disable TxPwrCtrl */
	tx_pwr_ctrl_state = pi->txpwrctrl;
	if (tx_pwr_ctrl_state != PHY_TPC_HW_OFF) {
		wlc_phy_txpwrctrl_enable_acphy(pi, PHY_TPC_HW_OFF);
	}

	/* Save Tx power index */
	phy_ac_txgaincal_save_restore_txpwrindex(ti, 0, txpwrindex, bbmult);
	phy_ac_txgaincal_using_tssi_path(ti);

	/* Restore Tx Power index */
	phy_ac_txgaincal_save_restore_txpwrindex(ti, 1, txpwrindex, bbmult);
	/* Restore TxPwrCtrl */
	if (tx_pwr_ctrl_state != PHY_TPC_HW_OFF) {
		wlc_phy_txpwrctrl_enable_acphy(pi, tx_pwr_ctrl_state);
	}

	/* Return to Rx operation */
	phy_rxgcrs_stay_in_carriersearch(pi->rxgcrsi, FALSE);
	wlc_phy_resetcca_acphy(pi);
	/* Resume MAC */
	wlc_phy_conditional_resume(pi, &suspend);

	return BCME_OK;
}

bool
phy_ac_txgaincal_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode)
{
	if (!IS_COMPACTRF(pi->pubpi->phy_rev))
		return TRUE;

	phy_ac_txgaincal_reset(pi);
	phy_ac_txgaincal_top(pi);

	return TRUE;
}

static void
phy_ac_txgaincal_poll_tssi(phy_info_t *pi, int pamode, int32 *tssi)
{
	uint8 core;
	#define CTS2SELF_DURATION_SINGLESHOT	80
	wlc_phy_cts2self(pi, CTS2SELF_DURATION_SINGLESHOT);
	OSL_DELAY(100);

	FOREACH_CORE(pi, core) {
		tssi[core] = READ_PHYREGFLDCE(pi, TssiVal_path, core, TSSIVal);
		tssi[core] -= (tssi[core] > 511) ? 1024 : 0;
	}
}

static bool
phy_ac_txgaincal_meas_high(phy_info_t *pi, int32 *tssi_c, int32 *tssi_n)
{
	uint8 core;
	bool retval = FALSE;
	FOREACH_CORE(pi, core) {
		retval = retval || (tssi_c[core] < tssi_n[core]);
	}
	return retval;
}

static bool
phy_ac_txgaincal_meas_low(phy_info_t *pi, int32 *tssi_c, int32 *tssi_n)
{
	uint8 core;
	bool retval = FALSE;
	FOREACH_CORE(pi, core) {
		retval = retval || (tssi_c[core] >= tssi_n[core]);
	}
	return retval;
}

static void
forceFineGain(phy_info_t *pi, uint8 core, uint16 fineGain)
{
	/* This function forces the fineGain */
	if (fineGain > 0x3FF) {
		PHY_ERROR(("%s: fineGain (%d) overflows 10-bit range, "
			"clamping to 0x3FF\n", __FUNCTION__, fineGain));
		fineGain = 0x3FF;
	}
	if (IS_67192G(pi)) {
		MOD_RADIO_REG_30730(pi, DPA2G_9, core, phy2dtx2g_fineGainAdjustment, fineGain);
		MOD_RADIO_REG_30730(pi, DPA2G_OVR_2, core, ovr_phy2dtx2g_fineGainAdjustment, 1);
	} else if (IS_67195G(pi)) {
		MOD_RADIO_REG_30719(pi, DTX5G_10, core, phy2dtx5g_fineGainAdjustment, fineGain);
		MOD_RADIO_REG_30719(pi, DTX5G_OVR_1, core, ovr_phy2dtx5g_fineGainAdjustment, 1);
	}
}

static void
forceFineGainCleanup(phy_info_t *pi, uint8 core)
{
	/* undo whatever forceFineGain set */
	if (IS_67192G(pi)) {
		MOD_RADIO_REG_30730(pi, DPA2G_OVR_2, core, ovr_phy2dtx2g_fineGainAdjustment, 0);
		MOD_RADIO_REG_30730(pi, DPA2G_9, core, phy2dtx2g_fineGainAdjustment, 0);
	} else if (IS_67195G(pi)) {
		MOD_RADIO_REG_30719(pi, DTX5G_OVR_1, core, ovr_phy2dtx5g_fineGainAdjustment, 0);
		MOD_RADIO_REG_30719(pi, DTX5G_10, core, phy2dtx5g_fineGainAdjustment, 0);
	}
}

static void
phy_ac_txgaincal_using_tssi_path(phy_ac_txgaincal_info_t *txgaincali)
{
	phy_info_t *pi = txgaincali->pi;
	uint8 txindx_start;
	uint8 k, core;
	uint8 sbidx = 0;
	uint8 pamode_link;
	// phy_sbank_idx_t sbidx;
	/* current and next idx tssi */
	int32 tssi_c[PHY_CORE_MAX] = {0}, tssi_n[PHY_CORE_MAX] = {0};

	// int8 origval_pamode_ovr;
	int32 gaincorr_p125steps[PHY_CORE_MAX] = {0};

	/* tssi at +2 & -2 dB for current idx */
	int32 tssi_lo[PHY_CORE_MAX] = {0}, tssi_hi[PHY_CORE_MAX] = {0};

	uint8 tssipos = READ_PHYREGFLD(pi, TSSIMode, tssiPosSlope);
	/* uint16 tx_gainscalctrl_orig = PHY_READ_REG(pi, tx_gain_scalar_ctrl); */

	uint16 bbmult_save[PHY_CORE_MAX] = {0};
	uint16 bbMultPos2dBGain[PHY_CORE_MAX] = {0};
	uint16 bbMultNeg2dBGain[PHY_CORE_MAX] = {0};
	bool lowPwrMode = FALSE;
	uint16 bbmult_save_lowPwr[PHY_CORE_MAX] = {0};
	uint16 bbMultPos2dBGain_lowPwr[PHY_CORE_MAX] = {0};
	uint16 bbMultNeg2dBGain_lowPwr[PHY_CORE_MAX] = {0};
	bool highPwrMode = FALSE;
	uint16 bbmult_save_highPwr[PHY_CORE_MAX] = {0};
	uint16 bbMultPos2dBGain_highPwr[PHY_CORE_MAX] = {0};
	uint16 bbMultNeg2dBGain_highPwr[PHY_CORE_MAX] = {0};

	uint16 dtxAttnLutAddress = 2;   //attenuator lut address in DTX radiodig
	int8 compValue = 0;
	uint8 coreMask = (1<<PHY_CORE_MAX)-1;
	uint8 gain_code;
	txgain_setting_t txgain_settings;
	uint16 rad_gain, rad_gain_mi;
	uint16 fineGain;

	FOREACH_CORE(pi, core) {
		wlc_phy_get_tx_bbmult_acphy(pi, &(bbmult_save[core]), core);
		bbMultPos2dBGain[core] = (bbmult_save[core]*644 + 256) >> 9 ; // *1.2589;
		bbMultNeg2dBGain[core] = (bbmult_save[core]*402 + 256) >> 9;  // *.7943

		bbmult_save_lowPwr[core] = 85; /* 2dB increased */
		bbMultPos2dBGain_lowPwr[core] = (bbmult_save_lowPwr[core]*730 + 256) >> 9 ;
		bbMultNeg2dBGain_lowPwr[core] = (bbmult_save_lowPwr[core]*380 + 256) >> 9;

		/* Reducing the Tx power by 6dB */
		bbmult_save_highPwr[core] = (bbmult_save[core]*256 + 256) >> 9;
		bbMultPos2dBGain_highPwr[core] =
			(bbmult_save_highPwr[core]*644 + 256) >> 9; // *1.2589
		bbMultNeg2dBGain_highPwr[core] =
			(bbmult_save_highPwr[core]*402 + 256) >> 9; // *.7943

		PHY_CAL(("core: %d, bb_lowPwr = %d, bb_lowPwr_p2 = %d, bb_lowPwr_N2 = %d\n", core,
			bbmult_save_lowPwr[core], bbMultPos2dBGain_lowPwr[core],
			bbMultNeg2dBGain_lowPwr[core]));

		PHY_CAL(("core: %d, bb_highPwr = %d, bb_highPwr_p2 = %d, bb_highPwr_N2 = %d\n",
			core, bbmult_save_highPwr[core], bbMultPos2dBGain_highPwr[core],
			bbMultNeg2dBGain_highPwr[core]));

		if (IS_67195G(pi)) {
			MOD_RADIO_REG_30719(pi, FINE_GAIN_STEP, core, fine_gain_step, 12);
			MOD_RADIO_REG_30719(pi, BIAS_GAIN_STEP, core, bias_gain_step , 12);
			MOD_RADIO_REG_30719(pi, ATT_GAIN_STEP, core, att_gain_step , 12);
		} else if (IS_67192G(pi)) {
			MOD_RADIO_REG_30730(pi, FINE_GAIN_STEP, core, fine_gain_step , 12);
			MOD_RADIO_REG_30730(pi, BIAS_GAIN_STEP, core, bias_gain_step , 12);
			MOD_RADIO_REG_30730(pi, ATT_GAIN_STEP, core, att_gain_step , 12);
		}
		for (k = 0; k < txgaincali->num_atten_switch; k++) {
			/* Resetting the fineGain offset lut */
		    if (IS_67195G(pi)) {
				WRITE_RADIO_REG_30719(pi, TABLENUMBER, core, dtxAttnLutAddress);
				WRITE_RADIO_REG_30719(pi, TABLEINDEX, core,
					txgaincali->sublut_idx[k]);
				WRITE_RADIO_REG_30719(pi, TABLEDATA, core, 0);
				/* radio WAR requires reading back from the LUTs */
				READ_RADIO_REG_30719(pi, TABLEDATA, core);
			} else if (IS_67192G(pi)) {
				WRITE_RADIO_REG_30730(pi, TABLENUMBER, core, dtxAttnLutAddress);
				WRITE_RADIO_REG_30730(pi, TABLEINDEX, core,
					txgaincali->sublut_idx[k]);
				WRITE_RADIO_REG_30730(pi, TABLEDATA, core, 0);
				/* radio WAR requires reading back from the LUTs */
				READ_RADIO_REG_30730(pi, TABLEDATA, core);
			}
		}
	}

	pamode_link = 0; /* EMLSR Support is dropped for ACCESS chips */
	txgaincali->cal_interupted_due_to_cts2self[sbidx] = FALSE;

	for (k = 0; k < txgaincali->num_atten_switch; k++) {
		txindx_start = txgaincali->gaincal_idx[k];
		if (txindx_start > 50) {
			lowPwrMode = TRUE;
		} else {
			if ((PHY_IPA(pi))&(txindx_start > 40)) {
				lowPwrMode = TRUE;
			} else {
				lowPwrMode = FALSE;
			}
		}
		if (txindx_start < 20) {
			highPwrMode = TRUE;
		} else {
			highPwrMode = FALSE;
		}

		wlc_phy_set_txpwr_by_index_acphy(pi, coreMask, txindx_start);
		if ((PHY_IPA(pi))&&(lowPwrMode)&&(txindx_start < 50)) {
			gain_code = txindx_start;
			wlc_phy_get_txgain_settings_by_index_acphy(pi,
				&txgain_settings, gain_code);
			rad_gain = txgain_settings.rad_gain;
			rad_gain_mi = txgain_settings.rad_gain_mi;
			fineGain = ((rad_gain & 0xff00) >> 8) +
				((rad_gain_mi & 0x0003) << 8);
			fineGain = 2 * fineGain; /* Boosting digital Power by 6dB */
			FOREACH_CORE(pi, core) {
				forceFineGain(pi, core, fineGain);
			}
		}

		FOREACH_CORE(pi, core) {
			if (lowPwrMode) {
				PHY_CAL(("Tx gain cal bbmult lowPwr mode is enabled \n"));
				wlc_phy_set_tx_bbmult_acphy(pi, &bbmult_save_lowPwr[core], core);
			} else {
				if (highPwrMode) {
					PHY_CAL(("Tx gain cal bbmult HighPwr mode is enabled \n"));
					wlc_phy_set_tx_bbmult_acphy(pi,
						&bbmult_save_highPwr[core], core);
				} else {
					wlc_phy_set_tx_bbmult_acphy(pi, &bbmult_save[core], core);
				}
			}
		}

		if (pi->sh->up && !(SCAN_INPROG_PHY(pi)) ) {
			phy_ac_txgaincal_poll_tssi(pi, pamode_link, tssi_n);
		} else {
			txgaincali->cal_interupted_due_to_cts2self[sbidx] = TRUE;
		}

		wlc_phy_set_txpwr_by_index_acphy(pi, coreMask, txindx_start - 1); // current index
		if ((PHY_IPA(pi))&&(lowPwrMode)&&(txindx_start < 50)) {
			gain_code = txindx_start - 1;
			wlc_phy_get_txgain_settings_by_index_acphy(pi,
				&txgain_settings, gain_code);
			rad_gain = txgain_settings.rad_gain;
			rad_gain_mi = txgain_settings.rad_gain_mi;
			fineGain = ((rad_gain & 0xff00) >> 8) +
				((rad_gain_mi & 0x0003) << 8);
			fineGain = 2 * fineGain; /* Boosting digital Power by 6dB */
			FOREACH_CORE(pi, core) {
				forceFineGain(pi, core, fineGain);
			}
		}

		FOREACH_CORE(pi, core) {
			if (lowPwrMode) {
				PHY_CAL(("Tx gain cal bbmult lowPwr mode is enabled \n"));
				wlc_phy_set_tx_bbmult_acphy(pi, &bbmult_save_lowPwr[core], core);
			} else {
				if (highPwrMode) {
					PHY_CAL(("Tx gain cal bbmult HighPwr mode is enabled \n"));
					wlc_phy_set_tx_bbmult_acphy(pi,
						&bbmult_save_highPwr[core], core);
				} else {
					wlc_phy_set_tx_bbmult_acphy(pi, &bbmult_save[core], core);
				}
			}
		}

		if (pi->sh->up && !(SCAN_INPROG_PHY(pi)) ) {
			phy_ac_txgaincal_poll_tssi(pi, pamode_link, tssi_c);
		} else {
			txgaincali->cal_interupted_due_to_cts2self[sbidx] = TRUE;
		}

		/*  if tssi_n > tssi_c then tssi_hi captures tssi > tssi_c
		    for +ve slope tssi use 2dB higher gain, for -ve slope tssi use 2dB lower gain
		*/
		wlc_phy_set_txpwr_by_index_acphy(pi, coreMask, txindx_start - 1); // current index
		if ((PHY_IPA(pi))&&(lowPwrMode)&&(txindx_start < 50)) {
			gain_code = txindx_start - 1;
			wlc_phy_get_txgain_settings_by_index_acphy(pi,
				&txgain_settings, gain_code);
			rad_gain = txgain_settings.rad_gain;
			rad_gain_mi = txgain_settings.rad_gain_mi;
			fineGain = ((rad_gain & 0xff00) >> 8) +
				((rad_gain_mi & 0x0003) << 8);
			fineGain = 2 * fineGain; /* Boosting digital Power by 6dB */
			FOREACH_CORE(pi, core) {
				forceFineGain(pi, core, fineGain);
			}
		}

		if (phy_ac_txgaincal_meas_high(pi, tssi_c, tssi_n)) {
			FOREACH_CORE(pi, core) {
				if (lowPwrMode) {
					wlc_phy_set_tx_bbmult_acphy(pi,
						tssipos ? &bbMultPos2dBGain_lowPwr[core] :
						&bbMultNeg2dBGain_lowPwr[core], core);
				} else if (highPwrMode) {
					wlc_phy_set_tx_bbmult_acphy(pi,
						tssipos ? &bbMultPos2dBGain_highPwr[core] :
						&bbMultNeg2dBGain_highPwr[core], core);
				} else {
					wlc_phy_set_tx_bbmult_acphy(pi,
						tssipos ? &bbMultPos2dBGain[core] :
						&bbMultNeg2dBGain[core], core);
				}
			}
			if (pi->sh->up && !(SCAN_INPROG_PHY(pi)) ) {
				phy_ac_txgaincal_poll_tssi(pi, pamode_link, tssi_hi);
			} else {
				txgaincali->cal_interupted_due_to_cts2self[sbidx] = TRUE;
			}
		}

		/* if tssi_n < tssi_c then tssi_lo captures tssi < tssi_c
		for +ve slope tssi use 2dB lower gain, for -ve slope tssi use 2dB higher gain
		*/

		wlc_phy_set_txpwr_by_index_acphy(pi, coreMask, txindx_start - 1); // current index
		if ((PHY_IPA(pi))&&(lowPwrMode)&&(txindx_start < 50)) {
			gain_code = txindx_start - 1;
			wlc_phy_get_txgain_settings_by_index_acphy(pi,
				&txgain_settings, gain_code);
			rad_gain = txgain_settings.rad_gain;
			rad_gain_mi = txgain_settings.rad_gain_mi;
			fineGain = ((rad_gain & 0xff00) >> 8) +
				((rad_gain_mi & 0x0003) << 8);
			fineGain = 2 * fineGain; /* Boosting digital Power by 6dB */
			FOREACH_CORE(pi, core) {
				forceFineGain(pi, core, fineGain);
			}
		}
		if (phy_ac_txgaincal_meas_low(pi, tssi_c, tssi_n)) {
			FOREACH_CORE(pi, core) {
				if (lowPwrMode) {
					wlc_phy_set_tx_bbmult_acphy(pi,
						tssipos ? &bbMultNeg2dBGain_lowPwr[core] :
						&bbMultPos2dBGain_lowPwr[core], core);
				} else if (highPwrMode) {
					wlc_phy_set_tx_bbmult_acphy(pi,
						tssipos ? &bbMultNeg2dBGain_highPwr[core] :
						&bbMultPos2dBGain_highPwr[core], core);
				} else {
					wlc_phy_set_tx_bbmult_acphy(pi,
						tssipos ? &bbMultNeg2dBGain[core] :
						&bbMultPos2dBGain[core], core);
				}
			}
			if (pi->sh->up && !(SCAN_INPROG_PHY(pi)) ) {
				phy_ac_txgaincal_poll_tssi(pi, pamode_link, tssi_lo);
			} else {
				txgaincali->cal_interupted_due_to_cts2self[sbidx] = TRUE;
			}
		}

		FOREACH_CORE(pi, core) {
			forceFineGainCleanup(pi, core);
		}

		FOREACH_CORE(pi, core) {
			// find the scaled power corresponding to the measured TSSI
			// assuming TSSI linerity for a short range (~2-3 dB)
			int32 tssid, signerr;
			bool bypass_cal = FALSE;

			if (tssi_c[core] < tssi_n[core]) {
				signerr = tssipos ? 1 : -1;
				tssid = tssi_hi[core];
				/* ensure atleast 12 ticks resolution (0.125db per tick) */
				if ((tssid - tssi_c[core]) < 12) {
					bypass_cal = TRUE;
				}
			} else {
				signerr = tssipos ? -1 : 1;
				tssid = tssi_lo[core];
				/* ensure atleast 12 ticks resolution (0.125db per tick) */
				if ((tssi_c[core] - tssid) < 12) {
					bypass_cal = TRUE;
				}
			}

			PHY_CAL(("slice%d core-%d: tssi_c=%d tssi_n=%d lo=%d hi=%d tssid=%d\n",
				PI_SLICE(pi), core, tssi_c[core], tssi_n[core],
				tssi_lo[core], tssi_hi[core],tssid));

			if (!bypass_cal) {
				/* GTstep = signerr * ( [(tssi_n - tss1)/(tssid - tssi_c)]*2] )
				 */
				int32 gainsteperr_1_8db = signerr * ROUND_DIV(
					((tssi_n[core] - tssi_c[core])
					<< (4)), (tssid - tssi_c[core]));
				// calculate error from the nominal gain step of -0.5dB
				gainsteperr_1_8db = gainsteperr_1_8db + 4;
				gaincorr_p125steps[core] = -1*gainsteperr_1_8db;
				compValue = phy_ac_gaincorr_finegain_dB2scalar(
								gaincorr_p125steps[core]);
				txgaincali->compval[core][k] = compValue;
				PHY_CAL(("slice%d core-%d: txgain cal k=%d gainsteperr=%d"
					" compValue=%d\n",
					PI_SLICE(pi), core, k, gaincorr_p125steps[core],
					compValue));

				PHY_CAL(("Core %d, gaincorr_p125 is %d ",
					 core, gaincorr_p125steps[core]));
				PHY_CAL((" and the comp is %d : sublut_idx[k] = %d\n", compValue,
					 txgaincali->sublut_idx[k]));
			} else {
				/* If the resolution is not high enough the same comp value
				 from the previous sublut offset has to be applied to make sure
				 the gain table at leaset follows the design values
				*/
				if ( k > 0) {
					txgaincali->compval[core][k] =
						txgaincali->compval[core][k-1];
					if (PHY_IPA(pi) && (k == 1)) {
						PHY_CAL((" Tx Gain Cal special WAR "
							"for iPA sublut 3\n"));
						txgaincali->compval[core][k] =
							txgaincali->compval[core][k-1] +
								Sublut3BiasFor2GiPA;
					}
					PHY_CAL((" Cal is bypassed due to no enough TSSI "
						"res: k = %d, sublut_idx[k] = %d, comp is %d\n",
						k, txgaincali->sublut_idx[k],
						txgaincali->compval[core][k]));
				}
			}
			/* Programming the radio luts if the offset is non-zero */
			if (txgaincali->compval[core][k]) {
				if (IS_67195G(pi)) {
					WRITE_RADIO_REG_30719(pi, TABLENUMBER, core,
						dtxAttnLutAddress);
					WRITE_RADIO_REG_30719(pi, TABLEINDEX, core,
						txgaincali->sublut_idx[k]);
					WRITE_RADIO_REG_30719(pi, TABLEDATA, core,
						txgaincali->compval[core][k]);
					// radio WAR requires reading back from the LUTs.
					READ_RADIO_REG_30719(pi, TABLEDATA, core);
				} else if (IS_67192G(pi)) {
					WRITE_RADIO_REG_30730(pi, TABLENUMBER, core,
						dtxAttnLutAddress);
					WRITE_RADIO_REG_30730(pi, TABLEINDEX, core,
						txgaincali->sublut_idx[k]);
					WRITE_RADIO_REG_30730(pi, TABLEDATA, core,
						txgaincali->compval[core][k]);
					// radio WAR requires reading back from the LUTs.
					READ_RADIO_REG_30730(pi, TABLEDATA, core);
				}
			}
		} // FOREACH_CORE(pi, core)
	} // for (k = 0; k < txgaincali->num_atten_switch ; k++)

	FOREACH_CORE(pi, core) {
		wlc_phy_set_tx_bbmult_acphy(pi, &(bbmult_save[core]) , core);
	}

	// Let's record the fact that we have done gain-step cal.
	txgaincali->cal_done_current_channel[sbidx] =
		!(txgaincali->cal_interupted_due_to_cts2self[sbidx]);
}

static int8
phy_ac_gaincorr_finegain_dB2scalar(int32 gaincorr)
{
	/* dB2offset_lut idx0 holds offset for gaincorr = -16 (-4dB), idx1 for -15 and so.
	 * the choice to start from -16 is to make sure the values are with-in -32 to 31
	 */
	/* static const int8 dB2offset_lut[] = {
		-31, -30, -28, -27, -25, -23, -21, -19, -18, -16,
		-14, -11,  -9,  -7,  -5,  -2,   0,   2,   5,   8,
		10,   13,  16,  19,  22,  25,  28,  31
	}; */
	static const int8 dB2offset_lut[] = {
		-31, -31, -30, -29, -28, -28, -27, -26, -25, -24,
		-23, -22, -21, -20, -19, -18, -18, -17, -16, -15,
		-14, -12, -11, -10,  -9,  -8,  -7,  -6,  -5,  -4,
		 -2,  -1,   0,   1,   2,   4,   5,   6,   8,   9,
		 10,  12,  13,  15,  16,  18,  19,  21,  22,  24,
		 25,  27,  28,  30,  31
	};
	uint8 lut_idx = MAX(MIN(gaincorr + 32, (int)(sizeof(dB2offset_lut) - 1)), 0);
	return dB2offset_lut[lut_idx];
}

bool
phy_ac_txgaincal_check_skip(phy_info_t *pi)
{
	phy_ac_txgaincal_info_t *ti = pi->u.pi_acphy->txgaincali;
	// phy_sbank_idx_t sbidx = phy_sbankmgr_sbidx_curr_get(pi);
	uint8 sbidx = 0;

	return (ti->cal_done_current_channel[sbidx] || !ti->num_atten_switch);
}

int32
phy_ac_txgaincal_update_ctx(phy_ac_txgaincal_info_t *txgaincali)
{
	/*
	phy_info_t *pi = txgaincali->pi;
	phy_ac_calcache_t *cache = (phy_ac_calcache_t *) pi->cal_info->phy_type_cache;
	phy_ac_txgaincal_calcache_t *txgaincal_params = cache->txgaincal_params;
	uint8 core;
	uint16 *gaincaltbl;
	*/
	//phy_sbank_idx_t sbidx = phy_sbankmgr_sbidx_curr_get(pi);
	// ASSERT(txgaincal_params);

	/* save the calibration to cache */
	/* Needs to be added after EMLSR support
	txgaincal_params->cal_done = txgaincali->cal_done_current_channel[sbidx];
	FOREACH_CORE(pi, core) {
		gaincaltbl = &(txgaincal_params->subtblIndx[core][0]);
		phy_ac_txgaincal_getcorr(pi, gaincaltbl, core);
	}
	*/
	return BCME_OK;
}

int32
phy_ac_txgaincal_restore_ctx(phy_ac_txgaincal_info_t *txgaincali)
{
	/*
	phy_info_t *pi = txgaincali->pi;
	phy_ac_calcache_t *cache = (phy_ac_calcache_t *) pi->cal_info->phy_type_cache;
	phy_ac_txgaincal_calcache_t *txgaincal_params = cache->txgaincal_params;
	uint8 core, indx;
	*/

	/* For EMLSR support.
	phy_sbank_idx_t sbidx = phy_sbankmgr_sbidx_curr_get(pi);

	// restore the cal-done status
	txgaincali->cal_done_current_channel[sbidx] = txgaincal_params->cal_done;

	for (indx = 0; indx < txgaincali->num_atten_switch; indx++) {
		FOREACH_CORE(pi, core) {
			phy_ac_radio_gaincorr_write_lut(pi,
				txgaincal_params->subtblIndx[core][indx],
				txgaincali->sublut_idx[indx], core, sbidx);
		}
	}
	*/
	return BCME_OK;
}
