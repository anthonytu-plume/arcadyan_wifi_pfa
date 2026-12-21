/*
 * ACPHY Channel Manager module implementation - iovar handlers & registration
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
 * $Id: phy_ac_chanmgr_iov.c 879429 2026-09-23 00:17:38Z $
 */

#include <phy_ac_chanmgr_iov.h>
#include <phy_ac_chanmgr.h>
#include <wlc_iocv_reg.h>
#include <phy_ac_info.h>
#include <phy_utils_reg.h>
#include <wlc_phyreg_ac.h>
#include <osl.h>

/* phy_check_farrows GET result: 8 counter values (same order as TCL display). */
typedef struct phy_check_farrows_buf {
	uint32 tx_fifo_overflow_cnt;
	uint32 tx_fifo_underflow_cnt;
	uint32 rxfe_fifo_oflow_cnt;
	uint32 rxfe_fifo_uflow_cnt;
	uint32 pktprocstuck_ofdmpaydecode;
	uint32 pktprocstuck_cckpaydecode;
	uint32 pktprocstuck_carriersearch;
	uint32 pktprocstuck_others;
} phy_check_farrows_buf_t;

/* iovar ids */
enum {
	IOV_PHY_CLBPRIO_2G = 1,
	IOV_PHY_CLBPRIO_5G = 2,
	IOV_PHYMODE = 3,
	IOV_SC_CHAN = 4,
	IOV_PHY_VCORE = 5,
	IOV_TD_SFO = 6,
	IOV_PHY_CHANUP = 8,
	IOV_UL_MAC_AIDED = 9,
	IOV_UL_MAC_AIDED_TIMING = 10,
	IOV_PHY_C2C_SYNC = 11,
	IOV_PHY_LOWRATETSSI = 12,
	IOV_PHY_LOWRATETSSI_OVRD = 13,
	IOV_PHY_VCO_PLL_ADJ_MODE = 14,
	IOV_PHY_PAPR_EN = 15,
	IOV_PHY_PAPR_GAMMA = 16,
	IOV_PHY_LOFTCOMPSHIFT_OVRD = 17,
	IOV_PHY_RXIQ_PPKT_EN = 18,
	IOV_PHY_SEGROT = 19,
	IOV_PHY_OFDMPAYDECODE_TMOUT = 20,
	IOV_PHY_DUALPAMODE_OVRD = 21,
	IOV_PHY_DUALPA_EN = 22,
	IOV_PHY_ILNA_PROTECT_EN = 23,
	IOV_PHY_ILNA_PROTECT_TIMER = 24,
	IOV_PHY_ILNA_PROTECT_CFG = 25,
	IOV_PHY_ILNA_PROTECT_CFG_AACI = 26,
	IOV_PHY_ILNA_PROTECT_STATUS = 27,
	IOV_PHY_ILNA_PROTECT_CNT_CLEAR = 28,
	IOV_PHY_OFDM11NPAYDECODE_TMOUT = 29,
	IOV_PHY_PADROOP_EN = 30,
	IOV_PHY_PADROOP_DIS_OVRD = 31,
	IOV_PHY_RXIQ_PPKT_EN_OVRD = 32,
	IOV_PHY_WIFI_WIFI_COEX_MODE = 33,
	IOV_PHY_WIFI_WIFI_COEX_MODE_OVRD = 34,
	IOV_PHY_WIFI_WIFI_COEX_LPTIMER = 35,
	IOV_PHY_WIFI_WIFI_COEX_LPTIMER_OVRD = 36,
	IOV_PHY_WIFI_WIFI_COEX_11B_SC = 37,
	IOV_PHY_WIFI_WIFI_COEX_11B_SC_OVRD = 38,
	IOV_PHY_WIFI_WIFI_COEX_MPC0 = 39,
	IOV_PHY_WIFI_WIFI_COEX_MPC0_OVRD = 40,
	IOV_PHY_WIFI_WIFI_COEX_MPC1 = 41,
	IOV_PHY_WIFI_WIFI_COEX_MPC1_OVRD = 42,
	IOV_PHY_WIFI_WIFI_COEX_TXPUCNT = 43,
	IOV_PHY_WIFI_WIFI_COEX_LOWTXPCNT = 44,
	IOV_PHY_DCFILTBYP_OVRD = 45,
	IOV_PHY_ICHUPD = 46,
	IOV_PHY_CHSM = 47,
	IOV_PHY_CHSM_TXBF_MCS = 48,
	IOV_PHY_DUALDAC_OVRD = 49,
	IOV_PHY_EN_SPR = 50,
	IOV_PHY_TXERR_CAPTURE = 51,
	IOV_PHY_WARENG_RXLOG_CAPTURE = 52,
	IOV_PHY_CHSM_ULMUMIMO = 53,
	IOV_PHY_CHECK_FARROWS = 54,
	IOV_PHY_AFEDIV_OVRD = 55,
	IOV_PHY_DTM_SETUP = 56
};

static const bcm_iovar_t phy_ac_chanmgr_iovars[] = {
	{"phy_clbprio2g", IOV_PHY_CLBPRIO_2G, 0, 0, IOVT_INT32, 0},
	{"phy_clbprio5g", IOV_PHY_CLBPRIO_5G, 0, 0, IOVT_INT32, 0},
	{"phymode", IOV_PHYMODE, 0, 0, IOVT_UINT16, 0},
#if defined(BCMDBG) || defined(WLTEST)
	{"sc_chan", IOV_SC_CHAN, 0, 0, IOVT_UINT16, 0},
	{"td_sfo", IOV_TD_SFO, 0, 0, IOVT_UINT16, 0},
	{"phy_chanup", IOV_PHY_CHANUP, 0, 0, IOVT_UINT32, 0},
	{"ul_mac_aided", IOV_UL_MAC_AIDED, IOVF_SET_UP, 0, IOVT_UINT16, 0},
	{"ul_mac_aided_timing", IOV_UL_MAC_AIDED_TIMING, IOVF_SET_UP, 0, IOVT_UINT16, 0},
	{"phy_c2c_sync", IOV_PHY_C2C_SYNC, IOVF_SET_UP | IOVF_GET_UP, 0, IOVT_INT16, 0},
	{"phy_lowratetssi", IOV_PHY_LOWRATETSSI, 0, 0, IOVT_INT8, 0},
	{"phy_lowratetssi_ovrd", IOV_PHY_LOWRATETSSI_OVRD, IOVF_SET_DOWN, 0, IOVT_UINT32, 0},
	{"phy_vco_pll_adj_mode", IOV_PHY_VCO_PLL_ADJ_MODE, 0, 0, IOVT_UINT16, 0},
	{"phy_papr_en", IOV_PHY_PAPR_EN, IOVF_SET_UP | IOVF_GET_UP, 0, IOVT_INT16, 0},
	{"phy_papr_gamma", IOV_PHY_PAPR_GAMMA, IOVF_SET_UP | IOVF_GET_UP, 0, IOVT_INT16, 0},
	{"phy_loftcompshift_ovrd", IOV_PHY_LOFTCOMPSHIFT_OVRD, IOVF_SET_DOWN, 0, IOVT_INT8, 0},
	{"phy_dualpamode_ovrd", IOV_PHY_DUALPAMODE_OVRD, 0, 0, IOVT_INT8, 0},
	{"phy_dualpa_en", IOV_PHY_DUALPA_EN, IOVF_SET_DOWN, 0, IOVT_INT8, 0},
	{"phy_rxiq_ppkt_en", IOV_PHY_RXIQ_PPKT_EN, IOVF_SET_UP | IOVF_GET_UP, 0, IOVT_INT16, 0},
#endif /* BCMDBG  || WLTEST */
	{"phy_ofdmdecodetimeout", IOV_PHY_OFDMPAYDECODE_TMOUT, IOVF_SET_DOWN, 0, IOVT_UINT16, 0},
	{"phy_ofdm11ndecodetimeout", IOV_PHY_OFDM11NPAYDECODE_TMOUT,
	IOVF_SET_DOWN, 0, IOVT_UINT16, 0},
	{"phy_vcore", IOV_PHY_VCORE, 0, 0, IOVT_UINT16, 0},
	{"phy_segrot", IOV_PHY_SEGROT, 0, 0, IOVT_UINT32, 0},
	{"phy_ilna_protect_en", IOV_PHY_ILNA_PROTECT_EN, 0, 0, IOVT_UINT32, 0},
	{"phy_ilna_protect_timer", IOV_PHY_ILNA_PROTECT_TIMER, 0, 0, IOVT_UINT32, 0},
	{"phy_ilna_protect_cfg", IOV_PHY_ILNA_PROTECT_CFG, 0, 0, IOVT_UINT32, 0},
	{"phy_ilna_protect_cfg_aaci", IOV_PHY_ILNA_PROTECT_CFG_AACI, 0, 0, IOVT_UINT32, 0},
	{"phy_ilna_protect_cnt_clear", IOV_PHY_ILNA_PROTECT_CNT_CLEAR, IOVF_GET_UP, 0,
	IOVT_UINT32, 0},
	{"phy_ilna_protect_status", IOV_PHY_ILNA_PROTECT_STATUS, IOVF_GET_UP, 0, IOVT_UINT32, 0},
	{"phy_padroop_en", IOV_PHY_PADROOP_EN, IOVF_GET_UP, 0, IOVT_INT8, 0},
	{"phy_padroop_dis_ovrd", IOV_PHY_PADROOP_DIS_OVRD, IOVF_GET_UP | IOVF_SET_UP, 0,
	IOVT_INT8, 0},
	{"phy_rxiq_ppkt_en_ovrd", IOV_PHY_RXIQ_PPKT_EN_OVRD, IOVF_GET_UP | IOVF_SET_UP, 0,
	IOVT_INT8, 0},
	{"phy_wifi_wifi_coex_mode", IOV_PHY_WIFI_WIFI_COEX_MODE, 0, 0, IOVT_INT8, 0},
	{"phy_wifi_wifi_coex_mode_ovrd", IOV_PHY_WIFI_WIFI_COEX_MODE_OVRD,
	IOVF_SET_DOWN, 0, IOVT_UINT32, 0},
	{"phy_wifi_wifi_coex_lptimer", IOV_PHY_WIFI_WIFI_COEX_LPTIMER, 0, 0, IOVT_INT8, 0},
	{"phy_wifi_wifi_coex_lptimer_ovrd", IOV_PHY_WIFI_WIFI_COEX_LPTIMER_OVRD,
	IOVF_GET_UP | IOVF_SET_UP, 0, IOVT_UINT32, 0},
	{"phy_wifi_wifi_coex_11b_sc", IOV_PHY_WIFI_WIFI_COEX_11B_SC, 0, 0, IOVT_INT8, 0},
	{"phy_wifi_wifi_coex_11b_sc_ovrd", IOV_PHY_WIFI_WIFI_COEX_11B_SC_OVRD,
	IOVF_GET_UP | IOVF_SET_UP, 0, IOVT_UINT32, 0},
	{"phy_wifi_wifi_coex_mpc0", IOV_PHY_WIFI_WIFI_COEX_MPC0, 0, 0, IOVT_INT8, 0},
	{"phy_wifi_wifi_coex_mpc0_ovrd", IOV_PHY_WIFI_WIFI_COEX_MPC0_OVRD,
	IOVF_GET_UP | IOVF_SET_UP, 0, IOVT_UINT32, 0},
	{"phy_wifi_wifi_coex_mpc1", IOV_PHY_WIFI_WIFI_COEX_MPC1, 0, 0, IOVT_INT8, 0},
	{"phy_wifi_wifi_coex_mpc1_ovrd", IOV_PHY_WIFI_WIFI_COEX_MPC1_OVRD,
	IOVF_GET_UP | IOVF_SET_UP, 0, IOVT_UINT32, 0},
	{"phy_wifi_wifi_coex_txpucnt", IOV_PHY_WIFI_WIFI_COEX_TXPUCNT,
	IOVF_GET_UP, 0, IOVT_UINT32, 0},
	{"phy_wifi_wifi_coex_lowtxpcnt", IOV_PHY_WIFI_WIFI_COEX_LOWTXPCNT,
	IOVF_GET_UP, 0, IOVT_UINT32, 0},
	{"phy_dcfiltbyp_20m_4k_ovrd", IOV_PHY_DCFILTBYP_OVRD,
	0, 0, IOVT_INT16, 0},
	{"phy_ichupd", IOV_PHY_ICHUPD, 0, 0, IOVT_INT16, 0},
	{"phy_chsm", IOV_PHY_CHSM, 0, 0, IOVT_INT16, 0},
	{"phy_chsm_txbf_mcs", IOV_PHY_CHSM_TXBF_MCS, 0, 0, IOVT_UINT16, 0},
	{"phy_dualdac_ovrd", IOV_PHY_DUALDAC_OVRD,
	IOVF_GET_UP | IOVF_SET_DOWN, 0, IOVT_UINT32, 0},
	{"phy_en_spr", IOV_PHY_EN_SPR, 0, 0, IOVT_UINT16, 0},
	{"phy_txerr_capture", IOV_PHY_TXERR_CAPTURE,
	IOVF_GET_UP | IOVF_SET_UP, 0, IOVT_UINT32, 0},
	{"phy_wareng_rxlog_capture", IOV_PHY_WARENG_RXLOG_CAPTURE,
	IOVF_GET_UP | IOVF_SET_UP, 0, IOVT_UINT32, 0},
	{"phy_chsm_ulmumimo", IOV_PHY_CHSM_ULMUMIMO, 0, 0, IOVT_INT16, 0},
	{"phy_check_farrows", IOV_PHY_CHECK_FARROWS,
	IOVF_GET_UP | IOVF_SET_UP, 0, IOVT_BUFFER,
	sizeof(phy_check_farrows_buf_t)},
	{"phy_afediv_ovrd", IOV_PHY_AFEDIV_OVRD, IOVF_GET_UP | IOVF_SET_DOWN, 0, IOVT_INT32, 0},
	{"phy_dtm_setup", IOV_PHY_DTM_SETUP, 0, 0, IOVT_BUFFER, sizeof(uint16)},
	{NULL, 0, 0, 0, 0, 0}
};

#include <wlc_patch.h>

/* Reset and/or read PHY farrow counters (same as TCL check_farrows).
 * If out is non-NULL and rev supports the regs, fills out with the 8 values.
 */
static void
phy_ac_chanmgr_phy_check_farrows(phy_info_t *pi, bool do_reset,
	phy_check_farrows_buf_t *out)
{
	uint16 rev = pi->pubpi->phy_rev;

	if (do_reset && rev < 147) {
		MOD_PHYREG(pi, timeoutEn, clearpktprocstuckcnt, 1);
		MOD_PHYREG(pi, timeoutEn, clearpktprocstuckcnt, 0);
		OSL_DELAY(100);
		MOD_PHYREG(pi, TxFIFOCLR0, txfifo_clr, 1);
		MOD_PHYREG(pi, TxFIFOCLR0, txfifo_clr, 0);
		OSL_DELAY(100);
		MOD_PHYREG(pi, RxFeTesMmuxCtrl, reset_fifo_status, 1);
		MOD_PHYREG(pi, RxFeTesMmuxCtrl, reset_fifo_status, 0);
		OSL_DELAY(100);
	}

	if (out == NULL || rev >= 147)
		return;

	out->tx_fifo_overflow_cnt = READ_PHYREGFLD(pi, TxFIFOOverflowCnt0,
		tx_fifo_overflow_cnt);
	out->tx_fifo_underflow_cnt = READ_PHYREGFLD(pi, TxFIFOUnderflowCnt0,
		tx_fifo_underflow_cnt);
	out->rxfe_fifo_oflow_cnt = READ_PHYREGFLD(pi, rxfe_fifo_oflow_cnt0,
		oflow_cnt0);
	out->rxfe_fifo_uflow_cnt = READ_PHYREGFLD(pi, rxfe_fifo_uflow_cnt0,
		uflow_cnt0);
	out->pktprocstuck_ofdmpaydecode = 0;
	out->pktprocstuck_cckpaydecode = 0;
	out->pktprocstuck_carriersearch = 0;
	out->pktprocstuck_others = 0;

	out->pktprocstuck_ofdmpaydecode = READ_PHYREGFLD(pi,
		pktprocstuckstatus0, pktprocstuckcnt_ofdmpaydecode);
	out->pktprocstuck_cckpaydecode = READ_PHYREGFLD(pi,
		pktprocstuckstatus0, pktprocstuckcnt_cckpaydecode);
	out->pktprocstuck_carriersearch = READ_PHYREGFLD(pi,
		pktprocstuckstatus1, pktprocstuckcnt_carriersearch);
	out->pktprocstuck_others = READ_PHYREGFLD(pi,
		pktprocstuckstatus1, pktprocstuckcnt_others);
}

static int
phy_ac_chanmgr_doiovar(void *ctx, uint32 aid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	phy_info_t *pi = (phy_info_t *)ctx;
	int32 int_val = 0;
	int err = BCME_OK;
	int32 *ret_int_ptr = (int32 *)a;
	phy_ac_chanmgr_info_t *chanmgri = pi->u.pi_acphy->chanmgri;
	phy_ac_info_t *aci = pi->u.pi_acphy;
	BCM_REFERENCE(chanmgri);
	BCM_REFERENCE(aci);

	if (plen >= (uint)sizeof(int_val))
		bcopy(p, &int_val, sizeof(int_val));

	switch (aid) {
		case IOV_GVAL(IOV_PHY_SEGROT):
			err = phy_ac_chanmgr_get_seg_rotation(chanmgri, ret_int_ptr);
			break;
		case IOV_SVAL(IOV_PHY_SEGROT):
			*ret_int_ptr = phy_ac_chanmgr_set_seg_rotation(chanmgri, int_val);
			break;
		case IOV_SVAL(IOV_PHY_ILNA_PROTECT_EN):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, TRUE, 0, int_val);
			break;
		case IOV_GVAL(IOV_PHY_ILNA_PROTECT_EN):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, FALSE, 0, 0);
			break;
		case IOV_SVAL(IOV_PHY_ILNA_PROTECT_TIMER):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, TRUE, 1, int_val);
			break;
		case IOV_GVAL(IOV_PHY_ILNA_PROTECT_TIMER):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, FALSE, 1, 0);
			break;
		case IOV_SVAL(IOV_PHY_ILNA_PROTECT_CFG):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, TRUE, 2, int_val);
			break;
		case IOV_GVAL(IOV_PHY_ILNA_PROTECT_CFG):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, FALSE, 2, 0);
			break;
		case IOV_SVAL(IOV_PHY_ILNA_PROTECT_CFG_AACI):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, TRUE, 3, int_val);
			break;
		case IOV_GVAL(IOV_PHY_ILNA_PROTECT_CFG_AACI):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_iov(chanmgri, FALSE, 3, 0);
			break;
		case IOV_GVAL(IOV_PHY_ILNA_PROTECT_CNT_CLEAR):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_cnt_clear(chanmgri);
			break;
		case IOV_GVAL(IOV_PHY_ILNA_PROTECT_STATUS):
			*ret_int_ptr = phy_ac_chanmgr_ilna_protect_status(chanmgri);
			break;
#if ACCONF || ACCONF2 || ACCONF5
		case IOV_GVAL(IOV_PHYMODE): {
			err = phy_ac_chanmgr_get_val_phymode(chanmgri, ret_int_ptr);
			break;
		}
#if defined(BCMDBG) || defined(WLTEST)
		case IOV_SVAL(IOV_PHYMODE): {
			err = phy_ac_chanmgr_set_val_phymode(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_SC_CHAN): {
			err = phy_ac_chanmgr_get_val_sc_chspec(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_SC_CHAN): {
			err = phy_ac_chanmgr_set_val_sc_chspec(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_VCORE): {
			err = phy_ac_chanmgr_get_val_phy_vcore(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_TD_SFO): {
			*ret_int_ptr = phy_ac_chanmgr_force_td_sfo(pi, TRUE, int_val);
			break;
		}
		case IOV_GVAL(IOV_TD_SFO): {
			*ret_int_ptr = phy_ac_chanmgr_force_td_sfo(pi, FALSE, 0);
			break;
		}
		case IOV_SVAL(IOV_PHY_CHANUP): {
			err = phy_ac_chanmgr_iovar_set_chanup_ovrd(pi, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_CHANUP): {
			err = phy_ac_chanmgr_iovar_get_chanup_ovrd(pi, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_UL_MAC_AIDED): {
			*ret_int_ptr = phy_ac_chanmgr_enable_mac_aided(pi, TRUE, int_val);
			break;
		}
		case IOV_GVAL(IOV_UL_MAC_AIDED): {
			*ret_int_ptr = phy_ac_chanmgr_enable_mac_aided(pi, FALSE, 0);
			break;
		}
		case IOV_SVAL(IOV_UL_MAC_AIDED_TIMING): {
			*ret_int_ptr = phy_ac_chanmgr_enable_mac_aided_timing(pi, TRUE, int_val);
			break;
		}
		case IOV_GVAL(IOV_UL_MAC_AIDED_TIMING): {
			*ret_int_ptr = phy_ac_chanmgr_enable_mac_aided_timing(pi, FALSE, 0);
			break;
		}
		case IOV_SVAL(IOV_PHY_C2C_SYNC): {
			switch (int_val) {
			case 0:
			case 1:
				if (!aci->c2c_sync_override) {
					aci->c2c_sync_saved = aci->c2c_sync_en;
					aci->c2c_sync_override = TRUE;
				}
				aci->c2c_sync_en = int_val;
				phy_ac_chanmgr_core2core_sync_setup(chanmgri,
				                                    (bool) int_val);
				break;
			case AUTO:
				if (aci->c2c_sync_override) {
					aci->c2c_sync_en = aci->c2c_sync_saved;
					aci->c2c_sync_override = FALSE;
					phy_ac_chanmgr_core2core_sync_setup(
					        chanmgri, (bool)(aci->c2c_sync_en));
				}
				break;
			default:
				err = BCME_RANGE;
				break;
			}
			break;
		}
		case IOV_GVAL(IOV_PHY_C2C_SYNC): {
			*ret_int_ptr = ((uint8)(aci->c2c_sync_override) << 4) + aci->c2c_sync_en;
			break;
		}
		case IOV_GVAL(IOV_PHY_LOWRATETSSI): {
			err = phy_ac_chanmgr_iovar_get_lowratetssi(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_LOWRATETSSI_OVRD): {
			err = phy_ac_chanmgr_iovar_get_lowratetssi_ovrd(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_LOWRATETSSI_OVRD): {
			err = phy_ac_chanmgr_iovar_set_lowratetssi_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_SVAL(IOV_PHY_VCO_PLL_ADJ_MODE): {
			*ret_int_ptr = phy_ac_chanmgr_enable_vco_pll_adj_mode(pi, TRUE, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_VCO_PLL_ADJ_MODE): {
			*ret_int_ptr = phy_ac_chanmgr_enable_vco_pll_adj_mode(pi, FALSE, 0);
			break;
		}
		case IOV_GVAL(IOV_PHY_PAPR_EN): {
			err = phy_ac_chanmgr_iovar_get_papr_en(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_PAPR_EN): {
			err = phy_ac_chanmgr_iovar_set_papr_en(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_PAPR_GAMMA): {
			err = phy_ac_chanmgr_iovar_get_papr_gamma(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_PAPR_GAMMA): {
			err = phy_ac_chanmgr_iovar_set_papr_gamma(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_LOFTCOMPSHIFT_OVRD): {
			err = phy_ac_chanmgr_iovar_get_loftcompshift_ovrd(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_LOFTCOMPSHIFT_OVRD): {
			err = phy_ac_chanmgr_iovar_set_loftcompshift_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_DUALPAMODE_OVRD): {
			err = phy_ac_chanmgr_iovar_get_dualpamode_ovrd(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_DUALPAMODE_OVRD): {
			err = phy_ac_chanmgr_iovar_set_dualpamode_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_DUALPA_EN): {
			err = phy_ac_chanmgr_iovar_get_dualpa_en(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_DUALPA_EN): {
			err = phy_ac_chanmgr_iovar_set_dualpa_en(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_RXIQ_PPKT_EN): {
			err = phy_ac_chanmgr_iovar_get_rxiq_ppkt_en(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_RXIQ_PPKT_EN): {
			err = phy_ac_chanmgr_iovar_set_rxiq_ppkt_en(chanmgri, int_val);
			break;
		}
#endif /* ACCONF || ACCONF2 || ACCONF5 */
#endif /* defined(BCMDBG) ||  defined(WLTEST) */
		case IOV_GVAL(IOV_PHY_OFDMPAYDECODE_TMOUT): {
			err = phy_ac_chanmgr_iovar_get_ofdmpaydecodetmout(chanmgri, ret_int_ptr,
				FALSE);
			break;
		}
		case IOV_SVAL(IOV_PHY_OFDMPAYDECODE_TMOUT): {
			err = phy_ac_chanmgr_iovar_set_ofdmpaydecodetmout(chanmgri, int_val,
				FALSE);
			break;
		}
		case IOV_GVAL(IOV_PHY_OFDM11NPAYDECODE_TMOUT): {
			err = phy_ac_chanmgr_iovar_get_ofdmpaydecodetmout(chanmgri, ret_int_ptr,
				TRUE);
			break;
		}
		case IOV_SVAL(IOV_PHY_OFDM11NPAYDECODE_TMOUT): {
			err = phy_ac_chanmgr_iovar_set_ofdmpaydecodetmout(chanmgri, int_val,
				TRUE);
			break;
		}
		case IOV_GVAL(IOV_PHY_PADROOP_EN): {
			err = phy_ac_chanmgr_iovar_get_padroop_en(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_PADROOP_DIS_OVRD): {
			err = phy_ac_chanmgr_iovar_get_padroop_dis_ovrd(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_PADROOP_DIS_OVRD): {
			err = phy_ac_chanmgr_iovar_set_padroop_dis_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_RXIQ_PPKT_EN_OVRD): {
			err = phy_ac_chanmgr_iovar_get_rxiq_ppkt_en_ovrd(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_RXIQ_PPKT_EN_OVRD): {
			err = phy_ac_chanmgr_iovar_set_rxiq_ppkt_en_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_MODE): {
		        err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_mode(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_MODE_OVRD): {
			err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_mode_ovrd
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_WIFI_WIFI_COEX_MODE_OVRD): {
			err = phy_ac_chanmgr_iovar_set_wifi_wifi_coex_mode_ovrd
			(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_LPTIMER): {
		        err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_lptimer
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_LPTIMER_OVRD): {
			err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_lptimer_ovrd
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_WIFI_WIFI_COEX_LPTIMER_OVRD): {
			err = phy_ac_chanmgr_iovar_set_wifi_wifi_coex_lptimer_ovrd
			(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_11B_SC): {
		        err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_11b_sc(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_11B_SC_OVRD): {
			err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_11b_sc_ovrd
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_WIFI_WIFI_COEX_11B_SC_OVRD): {
			err = phy_ac_chanmgr_iovar_set_wifi_wifi_coex_11b_sc_ovrd
			(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_MPC0): {
		        err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_mpc0(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_MPC0_OVRD): {
			err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_mpc0_ovrd
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_WIFI_WIFI_COEX_MPC0_OVRD): {
			err = phy_ac_chanmgr_iovar_set_wifi_wifi_coex_mpc0_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_MPC1): {
		        err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_mpc1(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_MPC1_OVRD): {
			err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_mpc1_ovrd
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_WIFI_WIFI_COEX_MPC1_OVRD): {
			err = phy_ac_chanmgr_iovar_set_wifi_wifi_coex_mpc1_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_TXPUCNT): {
			err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_txpucnt
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_WIFI_WIFI_COEX_LOWTXPCNT): {
			err = phy_ac_chanmgr_iovar_get_wifi_wifi_coex_lowtxpcnt
			(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_DCFILTBYP_OVRD): {
			err = phy_ac_chanmgr_iovar_set_dcfiltbyp_20M_4K_ovrd(pi, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_DCFILTBYP_OVRD): {
			err = phy_ac_chanmgr_iovar_get_dcfiltbyp_20M_4K_ovrd(pi, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_ICHUPD): {
			err = phy_ac_chanmgr_iovar_get_ichupd(pi, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_ICHUPD): {
			err = phy_ac_chanmgr_iovar_set_ichupd(pi, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_CHSM): {
			err = phy_ac_chanmgr_iovar_get_smth(pi, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_CHSM): {
			err = phy_ac_chanmgr_iovar_set_smth(pi, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_CHSM_TXBF_MCS): {
			err = phy_ac_chanmgr_iovar_get_smth_txbf_mcs(pi, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_CHSM_TXBF_MCS): {
			err = phy_ac_chanmgr_iovar_set_smth_txbf_mcs(pi, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_CHSM_ULMUMIMO): {
			err = phy_ac_chanmgr_iovar_get_smth_ulmumimo(pi, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_CHSM_ULMUMIMO): {
			err = phy_ac_chanmgr_iovar_set_smth_ulmumimo(pi, int_val);
			break;
		}
		case IOV_SVAL(IOV_PHY_DUALDAC_OVRD): {
			err = phy_ac_chanmgr_iovar_set_dualdac_ovrd(pi, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_DUALDAC_OVRD): {
			err = phy_ac_chanmgr_iovar_get_dualdac_ovrd(pi, ret_int_ptr);
			break;
		}
		case IOV_GVAL(IOV_PHY_EN_SPR): {
			err = phy_ac_chanmgr_iovar_get_en_spr(pi, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_EN_SPR): {
			err = phy_ac_chanmgr_iovar_set_en_spr(pi, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_TXERR_CAPTURE): {
			err = phy_ac_chanmgr_iovar_get_txerr_capture(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_TXERR_CAPTURE): {
			err = phy_ac_chanmgr_iovar_set_txerr_capture(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_WARENG_RXLOG_CAPTURE): {
			err = phy_ac_chanmgr_iovar_get_wareng_rxlog_capture(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_WARENG_RXLOG_CAPTURE): {
			err = phy_ac_chanmgr_iovar_set_wareng_rxlog_capture(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_CHECK_FARROWS): {
			if (alen < sizeof(phy_check_farrows_buf_t)) {
				err = BCME_BUFTOOSHORT;
				break;
			}
			phy_ac_chanmgr_phy_check_farrows(pi, FALSE,
				(phy_check_farrows_buf_t *)a);
			break;
		}
		case IOV_SVAL(IOV_PHY_CHECK_FARROWS): {
			phy_ac_chanmgr_phy_check_farrows(pi, (int_val == 1),
				(alen >= sizeof(phy_check_farrows_buf_t)) ?
				(phy_check_farrows_buf_t *)a : NULL);
			break;
		}
		case IOV_GVAL(IOV_PHY_AFEDIV_OVRD): {
			err = phy_ac_chanmgr_iovar_get_afediv_ovrd(chanmgri, ret_int_ptr);
			break;
		}
		case IOV_SVAL(IOV_PHY_AFEDIV_OVRD): {
			err = phy_ac_chanmgr_iovar_set_afediv_ovrd(chanmgri, int_val);
			break;
		}
		case IOV_GVAL(IOV_PHY_DTM_SETUP): {
			err = phy_ac_chanmgr_iovar_dtm_setup(pi, FALSE, a, alen);
			break;
		}
		case IOV_SVAL(IOV_PHY_DTM_SETUP): {
			err = phy_ac_chanmgr_iovar_dtm_setup(pi, TRUE, p, plen);
			break;
		}
		default:
			err = BCME_UNSUPPORTED;
			break;
	}

	return err;
}

/* register iovar table to the system */
int
BCMATTACHFN(phy_ac_chanmgr_register_iovt)(phy_info_t *pi, wlc_iocv_info_t *ii)
{
	wlc_iovt_desc_t iovd;
#if defined(WLC_PATCH_IOCTL)
	wlc_iov_disp_fn_t disp_fn = IOV_PATCH_FN;
	const bcm_iovar_t *patch_table = IOV_PATCH_TBL;
#else
	wlc_iov_disp_fn_t disp_fn = NULL;
	const bcm_iovar_t* patch_table = NULL;
#endif /* WLC_PATCH_IOCTL */

	ASSERT(ii != NULL);

	wlc_iocv_init_iovd(phy_ac_chanmgr_iovars,
	                   NULL, NULL,
	                   phy_ac_chanmgr_doiovar, disp_fn, patch_table, pi,
	                   &iovd);

	return wlc_iocv_register_iovt(ii, &iovd);
}
