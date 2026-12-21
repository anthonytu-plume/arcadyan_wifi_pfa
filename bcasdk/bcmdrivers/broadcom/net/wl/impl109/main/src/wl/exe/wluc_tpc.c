/*
 * wl tpc command module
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
 * $Id: wluc_tpc.c 853315 2025-03-11 08:15:48Z $
 */

#include <wlioctl.h>

#if	defined(DONGLEBUILD)
#include <typedefs.h>
#include <osl.h>
#endif

#include <bcmutils.h>
#include <bcmendian.h>
#include "wlu_common.h"
#include "wlu.h"
#include "wlu_rates_matrix.h"

static cmd_func_t wl_tpc_lm;
static cmd_func_t wl_get_current_power;
static cmd_func_t wl_get_current_txctrl;

static cmd_t wl_tpc_cmds[] = {
	{ "tpc_mode", wl_varint, WLC_GET_VAR, WLC_SET_VAR,
	"Enable/disable AP TPC.\n"
	"Usage: wl tpc_mode <mode> \n"
	"\t0 - disable, 1 - BSS power control, 2 - AP power control, 3 - Both (1) and (2)"},
	{ "tpc_period", wl_varint, WLC_GET_VAR, WLC_SET_VAR,
	"Set AP TPC periodicity in secs.\n"
	"Usage: wl tpc_period <secs> "},
	{ "tpc_lm", wl_tpc_lm, WLC_GET_VAR, -1,
	"Get current link margins."},
	{ "curpower", wl_get_current_power, WLC_CURRENT_PWR, -1,
	"Return current tx power settings.\n"
	"\t-v, --verbose: display the power settings for every "
	"rate even when every rate in a rate group has the same power.\n"
	"\t-b, --brief: display current rate\n"
	"\t-he: display HE SU rates\n"
	"\t-d, --dlofdma: display DL-OFDMA target power setting of CURRENT FRAME\n"
	"\t-ub, --ub_he: display HE UB and LUB rates. Type UB and LUB are for DL-OFDMA\n"
	"\t-u, --ulofdma: display HE RU rates. Type RU is for UL-OFDMA\n"
	"\t-eht: display EHT SU rates\n"
	"\t-mru, --eht_mru: display EHT MRU rates\n"
	"\t-psu, --eht_psu: display EHT Punctured SU rates for 80/160/320MHz only\n"
	"\t-sp: display 6G SP(Standard Power) rates\n"
	"\t-lp: display 6G LP(Low Power) rates\n"
	"\t-afc: display 6G AFC rates\n"},
	{ "curtxctrl", wl_get_current_txctrl, WLC_CURRENT_TXCTRL, -1,
	"Return current txctrl settings." },
	{ NULL, NULL, 0, 0, NULL }
};

static char *buf;
static int8 wl_ppr_get_pwr(ppr_t* pprptr, reg_rate_index_t rate_idx, wl_tx_bw_t bw);
static void wl_txpwr_brief_array_row_print(ppr_t* pprptr, int8 channel_bandwidth,
	reg_rate_index_t rate_idx, bool verbose);
static void wl_txpwr_array_print(ppr_t* pprptr, ppr_ru_t* ppr_ru_ptr, ppr_ru_t* ppr_mru_ptr,
	ppr_t* ppr_psu_ptr, int8 channel_bandwidth, bool verbose, chanspec_t chspec_band,
	uint32 hw_txchain, uint32 curpower_flag);

/* SU printer functions */
static void wl_txpwr_ppr_print(ppr_t* pprptr, bool vb, ppr_rate_type_t type,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index, chanspec_t chspec_band,
	uint32 hw_txchain, uint32 curpower_flag);
static void wl_txpwr_ppr_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index, uint32 curpower_flag);
void wl_txpwr_ppr_get_rateset(ppr_t* pprptr, ppr_rate_type_t type,
	clm_rate_group_id_t gid, wl_tx_bw_t bw, int8* rateset);

/* RU printer functions */
static void wl_txpwr_ppr_he_ru_print(ppr_ru_t* ppr_ru_ptr, bool vb,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index,
	wl_tx_chains_t chains);
static void wl_txpwr_ppr_eht_ru_print(ppr_ru_t* ppr_ru_ptr, bool vb,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index,
	wl_tx_chains_t chains);
static void wl_txpwr_ppr_he_ru_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index);
static void wl_txpwr_ppr_eht_ru_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index);
static void wl_txpwr_ppr_he_ru_get_rateset(ppr_ru_t* ppr_ru_ptr, clm_rate_group_id_t gid,
	int8** rateset);
static void wl_txpwr_ppr_eht_ru_get_rateset(ppr_ru_t* ppr_ru_ptr, clm_rate_group_id_t gid,
	int8** rateset);

/* EHT MRU functions */
static void wl_txpwr_ppr_eht_mru_print(ppr_ru_t* ppr_mru_ptr, bool vb,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index,
	wl_tx_chains_t chains);
static void wl_txpwr_ppr_eht_mru_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index);
static void wl_txpwr_ppr_eht_mru_get_rateset(ppr_ru_t* ppr_mru_ptr, clm_rate_group_id_t gid,
	int8** rateset);

static bool wl_array_check_val(int8 *pwr, uint count, int8 val);
static void wl_txctrl_print_cmn(tx_ctrl_rpt_t* txctrl, uint32 phyrev, bool brief);

/* EHT PSU printer functions */
static void wl_txpwr_ppr_eht_psu_print(ppr_t* pprptr, bool vb, ppr_rate_type_t type,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index, wl_tx_chains_t chains);
static void wl_txpwr_ppr_eht_psu_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index);

/* module initialization */
void
wluc_tpc_module_init(void)
{
	(void)g_swap;

	/* get the global buf */
	buf = wl_get_buf();

	/* register tpc commands */
	wl_module_cmds_register(wl_tpc_cmds);
}

static int
wl_tpc_lm(void *wl, cmd_t *cmd, char **argv)
{
	int ret;
	uint16 val;
	int8 aplm, stalm;

	UNUSED_PARAMETER(argv);

	if ((ret = wlu_iovar_getint(wl, cmd->name, (int *)(uintptr)&val)) < 0)
		return ret;

	stalm = val & 0xff;
	aplm = (val >> 8) & 0xff;

	printf("TPC: APs link margin:%d\t STAs link margin:%d\n", aplm, stalm);

	return 0;
}

/* This version number must be incremented for every
 * modification to the curpower output format. Minor changes
 * warrant a decimal point increment. Major (potential
 * script-breaking) changes should be met with a major increment.
 */
#define CURPOWER_OUTPUT_FORMAT_VERSION "11"

#define RATE_STR_LEN 64

#ifdef WL_PLATCFG
static void print_pwr(int divquo, int divrem)
{
	bool neg = (divrem < 0) || (divquo < 0);

	if (divrem < 0 && divquo > 0) {
		divquo = -divquo;
	}

	divrem = ABS(divrem);

	if (neg && divquo == 0) {
		printf("-%1d.%02d  ", divquo, divrem);
	} else {
		printf("%2d.%02d  ", divquo, divrem);
	}
}
#endif /* WL_PLATCFG */

static void
wl_txpwr_print_summary(tx_pwr_rpt_t *ppr_wl, bool verbose, wl_country_t *out_country)
{
	int divquo, divrem;
	char chanspec_str[CHANSPEC_STR_LEN];
	char rate_str[RATE_STR_LEN];
	uint32 ppr_flag = dtoh32(ppr_wl->flags);
	char* bss_chan;
	int8 temp_val;
	bool neg;

	BCM_REFERENCE(verbose);
	printf("%-23s%s\n", "Output Format Version:", CURPOWER_OUTPUT_FORMAT_VERSION);
	printf("%-23s%s, %s\n", "Power Control:",
		(ppr_flag & WL_TX_POWER_F_ENABLED) ? "On" : "Off",
		(ppr_flag & WL_TX_POWER_F_HW) ? "HW" : "SW");

	printf("%-23s%s\n", "Current Channel:",
	       wf_chspec_ntoa(ppr_wl->chanspec, chanspec_str));

	if (ppr_wl->local_chanspec == 0) {
		bss_chan = "not associated";
	} else {
		bss_chan = wf_chspec_ntoa(ppr_wl->local_chanspec, chanspec_str);
	}
	printf("%-23s%s\n", "BSS Channel:", bss_chan ? bss_chan : "invalid");

	printf("%-23s%d.%d dBm\n", "BSS Local Max:",
	       DIV_QUO(ppr_wl->local_max, 4), DIV_REM(ppr_wl->local_max, 4));
	printf("%-23s%d.%d dB\n", "BSS Local Constraint:",
	       DIV_QUO(ppr_wl->local_constraint, 4), DIV_REM(ppr_wl->local_constraint, 4));

	printf("%-23s", "Channel Width:");
	switch (ppr_wl->channel_bandwidth) {
	case WL_BW_20MHZ:
		printf("20MHz\n");
		break;
	case WL_BW_40MHZ:
		printf("40MHz\n");
		break;
	case WL_BW_80MHZ:
		printf("80MHz\n");
		break;
	case WL_BW_160MHZ:
		printf("160MHz\n");
		break;
	case WL_BW_320MHZ:
		printf("320MHz\n");
		break;
	default:
		fprintf(stderr, "%s Error: Unknown bandwidth %d\n", __FUNCTION__,
				ppr_wl->channel_bandwidth);
		return;
	}

	temp_val = (int8)(ppr_wl->user_target & 0xff);
	divquo = DIV_QUO(temp_val, 4);
	divrem = DIV_REM(temp_val, 4);
	neg = (divrem < 0) || (divquo < 0);
	divrem = ABS(divrem);
	divquo = ABS(divquo);

	printf("%-23s%s%d.%d dBm\n", "User Target:", neg ? "-" : "", divquo, divrem);

	if (ppr_wl->version == TX_POWER_T_VERSION) {
		printf("%-23s%d.%d dB\n", "SROM Antgain 2G:",
			DIV_QUO(ppr_wl->antgain[0], 4), DIV_REM(ppr_wl->antgain[0], 4));
		printf("%-23s%d.%d dB\n", "SROM Antgain 5G:",
			DIV_QUO(ppr_wl->antgain[1], 4), DIV_REM(ppr_wl->antgain[1], 4));
		printf("%-23s%d.%d dB\n", "SROM Antgain 6G:",
			DIV_QUO(ppr_wl->antgain[2], 4), DIV_REM(ppr_wl->antgain[2], 4));
	} else if (ppr_wl->version == TX_POWER_T_VERSION45) {
		tx_pwr_rpt_ver45_t *ppr_wl_v45 = (tx_pwr_rpt_ver45_t *)ppr_wl;
		printf("%-23s%d.%d dB\n", "SROM Antgain 2G:",
			DIV_QUO(ppr_wl_v45->antgain[0], 4), DIV_REM(ppr_wl_v45->antgain[0], 4));
		printf("%-23s%d.%d dB\n", "SROM Antgain 5G:",
			DIV_QUO(ppr_wl_v45->antgain[1], 4), DIV_REM(ppr_wl_v45->antgain[1], 4));
	}

	printf("%-23s", "SAR:");
	if (ppr_wl->sar != WLC_TXPWR_MAX) {
		printf("%d.%d dB\n", DIV_QUO(ppr_wl->sar, 4), DIV_REM(ppr_wl->sar, 4));
	} else {
		printf("-\n");
	}

	if (out_country) {
		printf("%-23s%s/%d\n", "Country code:",
			out_country->ccode, out_country->rev);
	}

	printf("%-23s", "Open loop:");
	if (ppr_flag & WL_TX_POWER_F_OPENLOOP) {
		printf("On\n");
	} else {
		printf("Off\n");
	}

#ifdef WL_PLATCFG
	printf("%-23s", "6G DirGain:");
	print_pwr(DIV_QUO(ppr_wl->dir_gain, 4), DIV_REM(ppr_wl->dir_gain, 4));
	printf("dB\n");
#endif /* WL_PLATCFG */

	printf("%-23s%d\n", "PAMODE:", ppr_wl->pamode);
	printf("%-23s", "Current rate:");
	wl_rate_print(rate_str, ppr_wl->last_tx_ratespec);
	printf("[%s] %s\n", get_reg_rate_string_from_ratespec(ppr_wl->last_tx_ratespec),
		rate_str);
	printf("\n");
}

/* return error code when chanspec has altered */
static int
wl_chanspec_unaltered(chanspec_t new_chanspec, chanspec_t old_chanspec)
{
	int err = BCME_OK;
	if (new_chanspec != old_chanspec) {
		fprintf(stderr, "Error: chanspec different - Run wl curpower again\n");
		err = BCME_ERROR;
	}
	return err;
}

/* 32-bit flag for curpower options */
#define CURPOWER_HE_CAP		0x00000001	/* HE capable */
#define CURPOWER_DLOFDMA	0x00000002
#define CURPOWER_UB		0x00000004	/* Display type UB, LUB of DL-OFDMA */
#define CURPOWER_ULOFDMA	0x00000008	/* Display RU 26/52/106/242/484/996 of UL-OFDMA */
#define CURPOWER_HE_SU		0x00000010	/* Display HE SU rates */
#define CURPOWER_EHT_ENAB	0x00000020	/* EHT enabled */
#define CURPOWER_EHT_RU_CAP	0x00000040	/* EHT RU capable */
#define CURPOWER_EHT_MRU_CAP	0x00000080	/* EHT MRU capable */
#define CURPOWER_EHT_SU		0x00000100	/* Display EHT SU rates */
#define CURPOWER_EHT_MRU	0x00000200	/* Display EHT MRU rates */
#define CURPOWER_EHT_PSU	0x00000400	/* Display EHT Punctured SU rates */
#define CURPOWER_6G_SP		0x00000800	/* Display 6GHz SP(Standard Power) */
#define CURPOWER_LP		0x00001000	/* Display LP(Low Power) */
#define CURPOWER_6G_AFC		0x00002000	/* Display 6GHz AFC rates */

static int
wl_get_current_power(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	int mimo = 0;
	int i;
	int pprtype_count;
	bool verbose = FALSE;
	bool brief = FALSE;
	bool txcap = FALSE;
	int16 power_target;
	int clk;
	int val;
	chanspec_t chanspec;
	uint8 *ppr_ser = NULL;
	uint32 pprsize;
	uint32 ppr_tlv_size;
	uint32 ppr_ru_tlv_size = 0;
	uint32 ppr_mru_tlv_size = 0;
	uint32 ppr_psu_tlv_size = 0;
	size_t ppr_rpt_size;
	tx_pwr_rpt_t *ppr_wl = NULL;
	tx_pwr_rpt_t *ppr_wl_buf = NULL;
	tx_ctrl_rpt_t txctrl;
	ppr_t* ppr_board = NULL;
	ppr_t* ppr_target = NULL;
	ppr_t* ppr_reg = NULL;
	ppr_ru_t *ppr_ru_reg = NULL;
	ppr_ru_t *ppr_ru_board = NULL;
	ppr_ru_t *ppr_ru_target = NULL;
	ppr_ru_t *ppr_mru_reg = NULL;
	ppr_ru_t *ppr_mru_board = NULL;
	ppr_ru_t *ppr_mru_target = NULL;
	ppr_t *ppr_psu_reg = NULL;
	ppr_t *ppr_psu_board = NULL;
	ppr_t *ppr_psu_target = NULL;
	ppr_t *ppr_sp_reg = NULL;
	ppr_t *ppr_lp_reg = NULL;
	ppr_t *ppr_afc_reg = NULL;
	chanspec_t phy_chanspec_targetpower = {0};
	chanspec_t phy_chanspec_boardlimits;
	chanspec_t phy_chanspec_reglimits;
	chanspec_t phy_chanspec_rulimits;
	chanspec_t phy_chanspec_mrulimits;
	uint32 ppr_flag = 0;
	uint32 curpower_flag = 0;
	uint32 hw_txchain = 0;
	int divquo, divrem;
	bool neg;
	wl_wlc_version_t wlc_ver;
	bool legacy_curpower_mode = FALSE;
	int argn;
	uint8 eht_enab = 0;
	wl_country_t out_country;
	uint16 tx_pwr_rpt_version = 0;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phyrev;

	if (argv[1] && (!strcmp(argv[1], "--help") || !strcmp(argv[1], "-h"))) {
		return BCME_USAGE_ERROR;
	}

	memset(&wlc_ver, 0, sizeof(wlc_ver));
	err = wlu_iovar_get(wl, "wlc_ver", &wlc_ver, sizeof(wl_wlc_version_t));
	if (err != BCME_OK) {
		/* old firmware may not support it */
		legacy_curpower_mode = TRUE;
	} else {
		if ((wlc_ver.wlc_ver_major < 5) ||
			((wlc_ver.wlc_ver_major == 5) && (wlc_ver.wlc_ver_minor != 0)) ||
			(wlc_ver.wlc_ver_major == 6)) {
			/* older branches, Dingo branches other than 9.30, Iguana.13.10
			 * will use legacy curpower mode
			 */
			legacy_curpower_mode = TRUE;
		}
	}

	memset(&revinfo, 0, sizeof(revinfo));
	if ((ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo))) < 0)
		return ret;
	phyrev = dtoh32(revinfo.phyrev);

	if ((wlc_ver.ppr_version > PPR_VERSION) || (wlc_ver.ppr_ru_version > PPR_RU_VERSION)) {
		fprintf(stderr, "Need to update wl utility.\n");
		fprintf(stderr, "wl utility:  PPR_VERSION %d PPR_RU_VERSION %d\n",
			PPR_VERSION, PPR_RU_VERSION);
		fprintf(stderr, "DRV:         PPR_VERSION %d PPR_RU_VERSION %d\n",
			wlc_ver.ppr_version, wlc_ver.ppr_ru_version);
		return BCME_VERSION;
	}

	tx_pwr_rpt_version = wlc_ver.tx_pwr_rpt_version;

	for (argn = 1; argv[argn]; ++argn) {
		if (!strcmp(argv[argn], "--verbose") || !strcmp(argv[argn], "-v")) {
			verbose = TRUE;
		} else
		if (!strcmp(argv[argn], "--brief") || !strcmp(argv[argn], "-b")) {
			brief = TRUE;
		} else
		if (!strcmp(argv[argn], "-he")) {
			curpower_flag |= CURPOWER_HE_SU;
		} else
		if (!strcmp(argv[argn], "--dlofdma") || !strcmp(argv[argn], "-d")) {
			curpower_flag |= CURPOWER_DLOFDMA;
		} else
		if (!strcmp(argv[argn], "--ub_he") || !strcmp(argv[argn], "-ub")) {
			curpower_flag |= (CURPOWER_DLOFDMA | CURPOWER_UB);
		} else
		if (!strcmp(argv[argn], "--ulofdma") || !strcmp(argv[argn], "-u")) {
			curpower_flag |= CURPOWER_ULOFDMA;
		} else
		if (!strcmp(argv[argn], "-eht")) {
			curpower_flag |= CURPOWER_EHT_SU;
		} else
		if (!strcmp(argv[argn], "--eht_mru") || !strcmp(argv[argn], "-mru")) {
			curpower_flag |= CURPOWER_EHT_MRU;
		} else
		if (!strcmp(argv[argn], "--eht_psu") || !strcmp(argv[argn], "-psu")) {
			curpower_flag |= CURPOWER_EHT_PSU;
		} else
		if (!strcmp(argv[argn], "-sp")) {
			curpower_flag |= CURPOWER_6G_SP;
		} else
		if (!strcmp(argv[argn], "-lp")) {
			curpower_flag |= CURPOWER_LP;
		} else
		if (!strcmp(argv[argn], "-afc")) {
			curpower_flag |= CURPOWER_6G_AFC;
		}
	}

	if ((curpower_flag & (CURPOWER_UB | CURPOWER_ULOFDMA | CURPOWER_HE_SU |
			CURPOWER_EHT_SU | CURPOWER_EHT_MRU | CURPOWER_EHT_PSU |
			CURPOWER_6G_SP | CURPOWER_LP | CURPOWER_6G_AFC)) &&
			(brief == TRUE)) {
		/* These options don't support brief mode */
		fprintf(stderr, "-he|-u|-ub|-eht|-mru|-psu|-sp|-lp|-afc "
			"don't support brief mode(-b).\n");
		return BCME_BADOPTION;
	}

	/* firmware will crash if clk = 0 while using curpower */
	if ((err = wlu_get(wl, WLC_GET_CLK, &clk, sizeof(int))) < 0)
		goto exit;

	if (!clk) {
		fprintf(stderr, "Error: clock not active, do wl up (if not done already) "
				"and force mpc 0 to active clock\n");
		err = BCME_ERROR;
		goto exit;
	}

	/* check HE capability */
	if (wl_is_he(wl)) {
		curpower_flag |= CURPOWER_HE_CAP;
	}

	/* check EHT enabled */
	if (wl_is_eht(wl)) {
		if ((wlu_iovar_get(wl, "eht", &eht_enab, sizeof(eht_enab)) == BCME_OK) &&
			(eht_enab)) {
			curpower_flag |= CURPOWER_EHT_ENAB;
		}
	}

	if ((curpower_flag & (CURPOWER_DLOFDMA | CURPOWER_UB | CURPOWER_ULOFDMA |
			CURPOWER_HE_SU)) && !(curpower_flag & CURPOWER_HE_CAP)) {
		fprintf(stderr, "HE rate is not supported.\n");
		err = BCME_BADARG;
		goto exit;
	}

	if ((curpower_flag & (CURPOWER_EHT_SU | CURPOWER_EHT_MRU)) &&
			!(curpower_flag & CURPOWER_EHT_ENAB)) {
		fprintf(stderr, "EHT rate is not supported.\n");
		err = BCME_BADARG;
		goto exit;
	}

	if ((err = wlu_iovar_getint(wl, "chanspec", (int *)&val)) < 0) {
		goto exit;
	}

	chanspec = wl_chspec32_from_driver(val);

	if (curpower_flag & CURPOWER_EHT_PSU) {
		if (wlc_ver.ppr_version < 4) {
			/* EHT Punctured SU is not supported by FW */
			fprintf(stderr, "option -psu not supported by DRV: PPR_VERSION %d < 4\n",
					wlc_ver.ppr_version);
			err = BCME_BADOPTION;
			goto exit;
		}

		if (CHSPEC_IS20(chanspec) || CHSPEC_IS40(chanspec)) {
			/* EHT Punctured SU is specified for 80/160/320MHz only */
			fprintf(stderr, "bandwidth must be set to 80/160/320MHz for option -psu\n");
			err = BCME_BADOPTION;
			goto exit;
		}
	}

	if ((curpower_flag & CURPOWER_6G_SP) && !CHSPEC_IS6G(chanspec)) {
		fprintf(stderr, "SP(Standard Power) is only supported for 6GHz\n");
		err = BCME_BADOPTION;
		goto exit;
	}

	if ((curpower_flag & CURPOWER_6G_AFC) && !CHSPEC_IS6G(chanspec)) {
		fprintf(stderr, "AFC is only supported for 6GHz\n");
		err = BCME_BADOPTION;
		goto exit;
	}

	if ((ppr_board = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
		err = BCME_NOMEM;
		goto exit;
	}

	if ((ppr_target = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
		err = BCME_NOMEM;
		goto exit;
	}

	if ((ppr_reg = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
		err = BCME_NOMEM;
		goto exit;
	}

	if (curpower_flag & CURPOWER_ULOFDMA) {
		if ((ppr_ru_reg = ppr_ru_create(NULL)) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
		if ((ppr_ru_board = ppr_ru_create(NULL)) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
		if ((ppr_ru_target = ppr_ru_create(NULL)) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
	}

	if (curpower_flag & CURPOWER_EHT_MRU) {
		if ((ppr_mru_reg = ppr_ru_create(NULL)) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
		if ((ppr_mru_board = ppr_ru_create(NULL)) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
		if ((ppr_mru_target = ppr_ru_create(NULL)) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
	}

	if (curpower_flag & CURPOWER_EHT_PSU) {
		if ((ppr_psu_reg = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
		if ((ppr_psu_board = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
		if ((ppr_psu_target = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
	}

	if (curpower_flag & CURPOWER_6G_SP) {
		if ((ppr_sp_reg = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
	}

	if (curpower_flag & CURPOWER_LP) {
		if ((ppr_lp_reg = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
	}

	if (curpower_flag & CURPOWER_6G_AFC) {
		if ((ppr_afc_reg = ppr_create(NULL, ppr_chanspec_bw(chanspec))) == NULL) {
			err = BCME_NOMEM;
			goto exit;
		}
	}

	ppr_tlv_size = ppr_get_tlv_size(ppr_target, ppr_chanspec_bw(chanspec), PPR_MAX_TX_CHAINS);

	/* Correct pprsize for legacy FW that does not populate the EHT SU TLVs.
	 * Needed because the initialization with values WL_RATE_DISABLED gets lost for input
	 * buffers beyond 2k due to DHD.
	 */
	if (wlc_ver.ppr_version < 3 || legacy_curpower_mode) {
		ppr_tlv_size -= ppr_get_eht_tlv_size(ppr_target, ppr_chanspec_bw(chanspec),
			PPR_MAX_TX_CHAINS);
	}

	/* PPR RU version 3 and up support EHT RU.
	 * PPR RU version 4 and up support EHT MRU.
	 * Adjust buffer size for FW to fill EHT RU/MRU PPR TLVs.
	 */
	if (curpower_flag & CURPOWER_EHT_ENAB) {
		if (wlc_ver.ppr_ru_version >= 3) {
			curpower_flag |= CURPOWER_EHT_RU_CAP;
			ppr_ru_tlv_size = ppr_eht_ru_get_size(ppr_ru_reg, PPR_MAX_TX_CHAINS);
		}

		if (wlc_ver.ppr_ru_version >= 4) {
			curpower_flag |= CURPOWER_EHT_MRU_CAP;
			ppr_mru_tlv_size = ppr_eht_mru_get_size(ppr_mru_reg, PPR_MAX_TX_CHAINS);
		}

	} else {
		ppr_ru_tlv_size = ppr_he_ru_get_size(ppr_ru_reg, PPR_MAX_TX_CHAINS);
	}

	/* PPR version 4 and up support EHT Punctured SU. */
	if (curpower_flag & CURPOWER_EHT_ENAB) {
		if (wlc_ver.ppr_version >= 4) {
			ppr_psu_tlv_size = ppr_get_eht_psu_tlv_size(ppr_psu_reg,
					ppr_chanspec_bw(chanspec), PPR_MAX_TX_CHAINS);
		}
	}

	if (legacy_curpower_mode) {
		tx_pwr_rpt_ver45_t *ppr_wl_v45 = NULL;
		pprsize = ppr_tlv_size - ppr_get_he_tlv_size(ppr_target, ppr_chanspec_bw(chanspec),
			PPR_MAX_TX_CHAINS);
		ppr_rpt_size = sizeof(tx_pwr_rpt_ver45_t) + (pprsize * WL_LEGACY_TXPPR_SER_BUF_NUM);
		ppr_wl_buf = (tx_pwr_rpt_t *)malloc(ppr_rpt_size);
		if (ppr_wl_buf == NULL) {
			fprintf(stderr, "Allocating mem failed for curpower\n");
			err = BCME_NOMEM;
			goto exit;
		}

		ppr_wl = ppr_wl_buf;
		ppr_wl_v45 = (tx_pwr_rpt_ver45_t *)ppr_wl;
		memset(ppr_wl, (uint8)WL_RATE_DISABLED, ppr_rpt_size);

		ppr_wl->ppr_len = pprsize;
		ppr_wl->version = TX_POWER_T_VERSION45;

		if ((err = wlu_get(wl, cmd->get, ppr_wl, ppr_rpt_size)) < 0) {
			fprintf(stderr, "Error: Curpower failed. %d ", err);
			fprintf(stderr, "Bring up interface and disable mpc "
				"if necessary (wl mpc 0)\n");
			goto exit;
		}

		/* parse */
		if (ppr_wl->version != TX_POWER_T_VERSION45) {
			printf("error: version mismatch - driver %d, "
				"wl executable was expecting %d\n",
				ppr_wl->version, TX_POWER_T_VERSION45);
			err = BCME_ERROR;
			goto exit;
		}

		ppr_flag = ppr_wl->flags = dtoh32(ppr_wl->flags);
		ppr_wl->chanspec = wl_chspec_from_driver(ppr_wl->chanspec);
		ppr_wl->local_chanspec = wl_chspec_from_driver(ppr_wl->local_chanspec);

		mimo = (ppr_flag & WL_TX_POWER_F_HT) | (ppr_flag & WL_TX_POWER_F_MIMO) |
			(ppr_flag & WL_TX_POWER_F_SISO);
		ppr_ser = ppr_wl_v45->pprdata;

		(void)ppr_convert_from_tlv(ppr_board, ppr_wl_v45->pprdata, ppr_wl->ppr_len);
		ppr_ser += ppr_wl->ppr_len;
		(void)ppr_convert_from_tlv(ppr_target, ppr_ser, ppr_wl->ppr_len);
		ppr_ser += ppr_wl->ppr_len;
		(void)ppr_convert_from_tlv(ppr_reg, ppr_ser, ppr_wl->ppr_len);
	} else {
		uint8 *pprdata_ref = NULL;

		/* size for TARGETPOWER, BOARDLIMITS, REGLIMITS */
		ppr_rpt_size = (sizeof(tx_pwr_rpt_t) + ppr_tlv_size) * WL_LEGACY_TXPPR_SER_BUF_NUM;

		if (curpower_flag & CURPOWER_ULOFDMA) {
			/* Add size RU_REGLIMITS, RU_BOARDLIMITS, RU_TARGETPOWER */
			ppr_rpt_size += (sizeof(tx_pwr_rpt_t) + ppr_ru_tlv_size) *
					(WL_TXPPR_SER_BUF_NUM - WL_LEGACY_TXPPR_SER_BUF_NUM);
		}

		if ((curpower_flag & CURPOWER_EHT_MRU)) {
			/* Add size MRU_REGLIMITS, MRU_BOARDLIMITS, MRU_TARGETPOWER */
			ppr_rpt_size += (sizeof(tx_pwr_rpt_t) + ppr_mru_tlv_size) *
					(WL_MRU_TXPPR_SER_BUF_NUM);
		}

		if ((curpower_flag & CURPOWER_EHT_PSU)) {
			/* Add size PSU_REGLIMITS, PSU_BOARDLIMITS, PSU_TARGETPOWER */
			ppr_rpt_size += (sizeof(tx_pwr_rpt_t) + ppr_psu_tlv_size) *
					(WL_PSU_TXPPR_SER_BUF_NUM);
		}

		if ((curpower_flag & CURPOWER_6G_SP)) {
			/* Add size CURPOWER_6G_SP */
			ppr_rpt_size += sizeof(tx_pwr_rpt_t) + ppr_tlv_size;
		}

		if ((curpower_flag & CURPOWER_LP)) {
			/* Add size CURPOWER_LP */
			ppr_rpt_size += sizeof(tx_pwr_rpt_t) + ppr_tlv_size;
		}

		if ((curpower_flag & CURPOWER_6G_AFC)) {
			/* Add size CURPOWER_6G_AFC */
			ppr_rpt_size += sizeof(tx_pwr_rpt_t) + ppr_tlv_size;
		}

		/* allocate buffer for FW to fill PPR TLVs for all pprtypes */
		ppr_wl_buf = (tx_pwr_rpt_t *)malloc(ppr_rpt_size);
		if (ppr_wl_buf == NULL) {
			fprintf(stderr, "Allocating mem failed for curpower\n");
			err = BCME_NOMEM;
			goto exit;
		}

		ppr_wl = ppr_wl_buf;
		memset(ppr_wl, (uint8)WL_RATE_DISABLED, ppr_rpt_size);

		/* submit curpower cmd for each PPRTYPE to fill ppr TLV values */
		for (pprtype_count = PPRTYPE_TARGETPOWER; pprtype_count <= PPRTYPE_6G_AFC_REGLIMITS;
				pprtype_count++) {

			if (!(curpower_flag & CURPOWER_ULOFDMA)) {
				/* Excluding RU_REGLIMITS, RU_BOARDLIMITS, RU_TARGETPOWER */
				if (pprtype_count >= PPRTYPE_RU_REGLIMITS &&
						pprtype_count <= PPRTYPE_RU_TARGETPOWER) {
					continue;
				}
			}

			if (!(curpower_flag & CURPOWER_EHT_MRU)) {
				/* Excluding MRU_REGLIMITS, MRU_BOARDLIMITS, MRU_TARGETPOWER */
				if (pprtype_count >= PPRTYPE_MRU_REGLIMITS &&
						pprtype_count <= PPRTYPE_MRU_TARGETPOWER) {
					continue;
				}
			}

			if (!(curpower_flag & CURPOWER_EHT_PSU)) {
				/* Excluding PSU_REGLIMITS, PSU_BOARDLIMITS, PSU_TARGETPOWER */
				if (pprtype_count >= PPRTYPE_PSU_REGLIMITS &&
						pprtype_count <= PPRTYPE_PSU_TARGETPOWER) {
					continue;
				}
			}

			if (!(curpower_flag & CURPOWER_6G_SP)) {
				/* Excluding CURPOWER_6G_SP */
				if (pprtype_count == PPRTYPE_6G_SP_REGLIMITS) {
					continue;
				}
			}

			if (!(curpower_flag & CURPOWER_LP)) {
				/* Excluding CURPOWER_LP */
				if (pprtype_count == PPRTYPE_LP_REGLIMITS) {
					continue;
				}
			}

			if (!(curpower_flag & CURPOWER_6G_AFC)) {
				/* Excluding CURPOWER_6G_AFC */
				if (pprtype_count == PPRTYPE_6G_AFC_REGLIMITS) {
					continue;
				}
			}
			/* adjust buffer len for FW, matching the required size for each PPRTYPE */
			switch (pprtype_count) {
				case PPRTYPE_REGLIMITS:
				case PPRTYPE_BOARDLIMITS:
				case PPRTYPE_TARGETPOWER:
				case PPRTYPE_6G_SP_REGLIMITS:
				case PPRTYPE_LP_REGLIMITS:
				case PPRTYPE_6G_AFC_REGLIMITS:
					ppr_rpt_size = (sizeof(tx_pwr_rpt_t) + ppr_tlv_size);
					ppr_wl->ppr_len = ppr_tlv_size;
					break;
				case PPRTYPE_RU_REGLIMITS:
				case PPRTYPE_RU_BOARDLIMITS:
				case PPRTYPE_RU_TARGETPOWER:
					ppr_rpt_size = (sizeof(tx_pwr_rpt_t) + ppr_ru_tlv_size);
					ppr_wl->ppr_len = ppr_ru_tlv_size;
					break;
				case PPRTYPE_MRU_REGLIMITS:
				case PPRTYPE_MRU_BOARDLIMITS:
				case PPRTYPE_MRU_TARGETPOWER:
					ppr_rpt_size = (sizeof(tx_pwr_rpt_t) + ppr_mru_tlv_size);
					ppr_wl->ppr_len = ppr_mru_tlv_size;
					break;
				case PPRTYPE_PSU_REGLIMITS:
				case PPRTYPE_PSU_BOARDLIMITS:
				case PPRTYPE_PSU_TARGETPOWER:
					ppr_rpt_size = (sizeof(tx_pwr_rpt_t) + ppr_psu_tlv_size);
					ppr_wl->ppr_len = ppr_psu_tlv_size;
					break;
			}

			ppr_wl->flags = pprtype_count;
			ppr_wl->version = TX_POWER_T_VERSION;

			/* submit curpower cmd to have FW fill ppr TLVs per PPRTYPE */
			if ((err = wlu_get(wl, cmd->get, ppr_wl, ppr_rpt_size)) < 0) {
				if (tx_pwr_rpt_version <= TX_POWER_T_VERSION45) {
					ppr_wl->version = TX_POWER_T_VERSION45;
					ppr_rpt_size = (sizeof(tx_pwr_rpt_ver45_t) +
						ppr_wl->ppr_len);
					/* For backward compatibility */
					err = wlu_get(wl, cmd->get, ppr_wl, ppr_rpt_size);
				}
				if ((tx_pwr_rpt_version > TX_POWER_T_VERSION45) ||
					((tx_pwr_rpt_version <= TX_POWER_T_VERSION45) &&
					(err < 0))) {
					fprintf(stderr, "Error: Curpower failed. %d ", err);
					fprintf(stderr, "Bring up interface and disable mpc "
						"if necessary (wl mpc 0)\n");
					goto exit;
				}
			}

			/* parse resulting PPR TLVs per pprtype */
			if (ppr_wl->version == TX_POWER_T_VERSION) {
				pprdata_ref = ppr_wl->pprdata;
			} else if (ppr_wl->version == TX_POWER_T_VERSION45) {
				tx_pwr_rpt_ver45_t *ppr_wl_v45 = (tx_pwr_rpt_ver45_t *)ppr_wl;
				pprdata_ref = ppr_wl_v45->pprdata;
			} else {
				printf("error: version mismatch - driver %d, "
					"wl executable was expecting %d or %d\n",
					ppr_wl->version,
					TX_POWER_T_VERSION45, TX_POWER_T_VERSION);
				err = BCME_ERROR;
				goto exit;
			}

			switch (pprtype_count) {
			case PPRTYPE_TARGETPOWER:
				ppr_flag = dtoh32(ppr_wl->flags);
				phy_chanspec_targetpower = ppr_wl->chanspec =
					wl_chspec_from_driver(ppr_wl->chanspec);

				mimo = (ppr_flag & WL_TX_POWER_F_HT) |
					(ppr_flag & WL_TX_POWER_F_MIMO) |
					(ppr_flag & WL_TX_POWER_F_SISO);

				(void)ppr_convert_from_tlv(ppr_target,
					pprdata_ref, ppr_wl->ppr_len);
				break;
			case PPRTYPE_BOARDLIMITS:
				phy_chanspec_boardlimits = wl_chspec_from_driver(ppr_wl->chanspec);

				if (phy_chanspec_boardlimits != phy_chanspec_targetpower) {
					fprintf(stderr, "Error: chanspec different - "
						"Run wl curpower again\n");
					err = BCME_ERROR;
					goto exit;
				}
				(void)ppr_convert_from_tlv(ppr_board, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_REGLIMITS:
				phy_chanspec_reglimits = wl_chspec_from_driver(ppr_wl->chanspec);

				if (phy_chanspec_reglimits != phy_chanspec_targetpower) {
					err = BCME_ERROR;
					fprintf(stderr, "Error: chanspec different - "
						"Run wl curpower again\n");
					goto exit;
				}
				(void)ppr_convert_from_tlv(ppr_reg, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_RU_REGLIMITS:
				phy_chanspec_rulimits = wl_chspec_from_driver(ppr_wl->chanspec);
				if (phy_chanspec_rulimits != phy_chanspec_targetpower) {
					fprintf(stderr, "Error: chanspec"
						" different - Run wl"
						" curpower again\n");
					err = BCME_ERROR;
					goto exit;
				}
				/* fill PPR RU from HE/EHT RU TLVs */
				(void)ppr_ru_convert_from_tlv(
					ppr_ru_reg,
					pprdata_ref,
					ppr_wl->ppr_len,
					wlc_ver.ppr_ru_version);
				break;
			case PPRTYPE_RU_BOARDLIMITS:
				phy_chanspec_rulimits = wl_chspec_from_driver(ppr_wl->chanspec);
				if (phy_chanspec_rulimits != phy_chanspec_targetpower) {
					fprintf(stderr, "Error: chanspec"
						" different - Run wl"
						" curpower again\n");
					err = BCME_ERROR;
					goto exit;
				}
				/* fill PPR RU from HE/EHT RU TLVs */
				(void)ppr_ru_convert_from_tlv(
					ppr_ru_board,
					pprdata_ref,
					ppr_wl->ppr_len,
					wlc_ver.ppr_ru_version);
				break;
			case PPRTYPE_RU_TARGETPOWER:
				phy_chanspec_rulimits = wl_chspec_from_driver(ppr_wl->chanspec);
				if (phy_chanspec_rulimits != phy_chanspec_targetpower) {
					fprintf(stderr, "Error: chanspec"
						" different - Run wl"
						" curpower again\n");
					err = BCME_ERROR;
					goto exit;
				}
				/* fill PPR RU from HE/EHT RU TLVs */
				(void)ppr_ru_convert_from_tlv(
					ppr_ru_target,
					pprdata_ref,
					ppr_wl->ppr_len,
					wlc_ver.ppr_ru_version);
				break;
			case PPRTYPE_MRU_REGLIMITS:
				phy_chanspec_mrulimits = wl_chspec_from_driver(ppr_wl->chanspec);
				if (phy_chanspec_mrulimits != phy_chanspec_targetpower) {
					fprintf(stderr, "Error: chanspec"
						" different - Run wl"
						" curpower again\n");
					err = BCME_ERROR;
					goto exit;
				}
				/* fill reg. PPR MRU from EHT MRU TLVs */
				(void)ppr_mru_convert_from_tlv(ppr_mru_reg, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_MRU_BOARDLIMITS:
				phy_chanspec_mrulimits = wl_chspec_from_driver(ppr_wl->chanspec);
				if (phy_chanspec_mrulimits != phy_chanspec_targetpower) {
					fprintf(stderr, "Error: chanspec"
						" different - Run wl"
						" curpower again\n");
					err = BCME_ERROR;
					goto exit;
				}
				/* fill board PPR MRU from EHT MRU TLVs */
				(void)ppr_mru_convert_from_tlv(ppr_mru_board, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_MRU_TARGETPOWER:
				phy_chanspec_mrulimits = wl_chspec_from_driver(ppr_wl->chanspec);
				if (phy_chanspec_mrulimits != phy_chanspec_targetpower) {
					fprintf(stderr, "Error: chanspec"
						" different - Run wl"
						" curpower again\n");
					err = BCME_ERROR;
					goto exit;
				}
				/* fill target PPR MRU from EHT MRU TLVs */
				(void)ppr_mru_convert_from_tlv(ppr_mru_target, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_PSU_REGLIMITS:
				if ((err = wl_chanspec_unaltered(
						wl_chspec_from_driver(ppr_wl->chanspec),
						phy_chanspec_targetpower)) == BCME_ERROR) {
					goto exit;
				}
				/* fill reg. PPR PSU from EHT PSU TLVs */
				(void)ppr_convert_from_tlv(ppr_psu_reg, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_PSU_BOARDLIMITS:
				if ((err = wl_chanspec_unaltered(
						wl_chspec_from_driver(ppr_wl->chanspec),
						phy_chanspec_targetpower)) == BCME_ERROR) {
					goto exit;
				}
				/* fill board PPR PSU from EHT PSU TLVs */
				(void)ppr_convert_from_tlv(ppr_psu_board, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_PSU_TARGETPOWER:
				if ((err = wl_chanspec_unaltered(
						wl_chspec_from_driver(ppr_wl->chanspec),
						phy_chanspec_targetpower)) == BCME_ERROR) {
					goto exit;
				}
				/* fill target PPR PSU from EHT PSU TLVs */
				(void)ppr_convert_from_tlv(ppr_psu_target, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_6G_SP_REGLIMITS:
				if ((err = wl_chanspec_unaltered(
						wl_chspec_from_driver(ppr_wl->chanspec),
						phy_chanspec_targetpower)) == BCME_ERROR) {
					goto exit;
				}
				(void)ppr_convert_from_tlv(ppr_sp_reg, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_LP_REGLIMITS:
				if ((err = wl_chanspec_unaltered(
						wl_chspec_from_driver(ppr_wl->chanspec),
						phy_chanspec_targetpower)) == BCME_ERROR) {
					goto exit;
				}
				(void)ppr_convert_from_tlv(ppr_lp_reg, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			case PPRTYPE_6G_AFC_REGLIMITS:
				if ((err = wl_chanspec_unaltered(
						wl_chspec_from_driver(ppr_wl->chanspec),
						phy_chanspec_targetpower)) == BCME_ERROR) {
					goto exit;
				}
				(void)ppr_convert_from_tlv(ppr_afc_reg, pprdata_ref,
					ppr_wl->ppr_len);
				break;
			default:
				fprintf(stderr, "Error: pprtype invalid\n");
				goto exit;
			}

			/* move WL buffer pointer beyond last processed ppr TLV PPRTYPE values */
			ppr_wl = (tx_pwr_rpt_t *)(((uint8 *)ppr_wl) + ppr_rpt_size);
		}
		ppr_wl = ppr_wl_buf;
	}

	if ((err = wlu_iovar_get(wl, "country", &out_country, sizeof(out_country))) < 0) {
		fprintf(stderr, "Fail to get country!\n");
		goto exit;
	}

	/* first print summary e.g. Current channel, rate and country info */
	wl_txpwr_print_summary(ppr_wl, verbose, &out_country);

	if ((err = wlu_iovar_get(wl, "hw_txchain", &hw_txchain, sizeof(hw_txchain))) < 0) {
		fprintf(stderr, "Fail to get hw_txchain!\n");
		goto exit;
	}
	hw_txchain = bcm_bitcount((uint8 *)&hw_txchain, sizeof(uint8));

	if (brief) {
		wl_txpwr_print_header(ppr_wl->channel_bandwidth, verbose, curpower_flag);
	}

	printf("Regulatory Limits:\n");
	if (brief) {
		wl_txpwr_brief_array_row_print(ppr_reg, ppr_wl->channel_bandwidth,
			get_reg_rate_index_from_ratespec(ppr_wl->last_tx_ratespec), verbose);
	} else {
		if (curpower_flag & CURPOWER_6G_SP) {
			wl_txpwr_array_print(ppr_sp_reg, ppr_ru_reg, ppr_mru_reg, ppr_psu_reg,
				ppr_wl->channel_bandwidth, verbose,
				chanspec & WL_CHANSPEC_BAND_MASK, hw_txchain, curpower_flag);
		} else if (curpower_flag & CURPOWER_LP) {
			wl_txpwr_array_print(ppr_lp_reg, ppr_ru_reg, ppr_mru_reg, ppr_psu_reg,
				ppr_wl->channel_bandwidth, verbose,
				chanspec & WL_CHANSPEC_BAND_MASK, hw_txchain, curpower_flag);
		} else if (curpower_flag & CURPOWER_6G_AFC) {
			wl_txpwr_array_print(ppr_afc_reg, ppr_ru_reg, ppr_mru_reg, ppr_psu_reg,
				ppr_wl->channel_bandwidth, verbose,
				chanspec & WL_CHANSPEC_BAND_MASK, hw_txchain, curpower_flag);
		} else {
			wl_txpwr_array_print(ppr_reg, ppr_ru_reg, ppr_mru_reg, ppr_psu_reg,
				ppr_wl->channel_bandwidth, verbose,
				chanspec & WL_CHANSPEC_BAND_MASK, hw_txchain, curpower_flag);
		}
	}
	printf("\n");

	if ((curpower_flag & CURPOWER_6G_SP) || (curpower_flag & CURPOWER_6G_AFC) ||
		(curpower_flag & CURPOWER_LP)) {
		goto exit;
	}
	printf("%-23s%d\n", "Core Index:", ppr_wl->display_core);

	printf("Board Limits:\n");
	if (brief) {
		wl_txpwr_brief_array_row_print(ppr_board, ppr_wl->channel_bandwidth,
			get_reg_rate_index_from_ratespec(ppr_wl->last_tx_ratespec), verbose);
	} else {
		wl_txpwr_array_print(ppr_board, ppr_ru_board, ppr_mru_board, ppr_psu_board,
			ppr_wl->channel_bandwidth, verbose, chanspec & WL_CHANSPEC_BAND_MASK,
			hw_txchain, curpower_flag);
	}
	printf("\n");

	printf("Power Targets:\n");
	if (brief) {
		wl_txpwr_brief_array_row_print(ppr_target, ppr_wl->channel_bandwidth,
			get_reg_rate_index_from_ratespec(ppr_wl->last_tx_ratespec), verbose);
	} else {
		wl_txpwr_array_print(ppr_target, ppr_ru_target, ppr_mru_target, ppr_psu_target,
			ppr_wl->channel_bandwidth, verbose, chanspec & WL_CHANSPEC_BAND_MASK,
			hw_txchain, curpower_flag);
	}
	printf("\n");

	/* print the different power estimate combinations */
	if (mimo) {
		txcap = (ppr_flag & WL_TX_POWER_F_TXCAP) != 0;
		if (txcap) {
			printf("Tx pwr Cap                                :\t");

			for (i = 0; i < ppr_wl->rf_cores; i++) {
				printf("%2d.%02d  ",
					DIV_QUO((int8)ppr_wl->SARLIMIT[i], 4),
					DIV_REM(ppr_wl->SARLIMIT[i], 4));
			}
			printf("\n");
		}

		printf("PHY Maximum Power Target among all rates  :\t");
		for (i = 0; i < ppr_wl->rf_cores; i++) {
			power_target = (int8)ppr_wl->tx_power_max[i];
			divquo = DIV_QUO(power_target, 4);
			divrem = DIV_REM(power_target, 4);
			neg = (divrem < 0) || (divquo < 0);
			divrem = ABS(divrem);
			divquo = ABS(divquo);
			divquo = neg ? -divquo : divquo;
			if ((divquo == 0) && neg) {
				printf(" -0.%02d  ", divrem);
			} else {
				printf("%3d.%02d  ", divquo, divrem);
			}
		}
		printf("\n");
		if (curpower_flag & CURPOWER_DLOFDMA) {
			if ((err = wlu_get(wl, WLC_CURRENT_TXCTRL, &txctrl,
				sizeof(tx_ctrl_rpt_t))) < 0) {
				goto exit;
			}
			if (txctrl.txctrlwd_version != TX_CTRLWD_T_VERSION) {
				goto exit;
			}
			printf("PHY Power Target for the current rate	  :\t");
			for (i = 0; i < ppr_wl->rf_cores; i++) {
				if (ppr_wl->target_offsets[i] != WL_RATE_DISABLED) {
					power_target = (int8)ppr_wl->tx_power_max[i] -
						(int8)(txctrl.pwr_offset[i]);

					/*      for ACPHY, clip the power_target if it
					        is larger than the SAR limit for the
					        current path. For non-ACPHY or
					        WLC_SARLIMIT disabled, this threshold is
					        set to be MAX pwr, ie. 127
					*/
					if (power_target > ppr_wl->SARLIMIT[i]) {
						power_target = ppr_wl->SARLIMIT[i];
					}
					divquo = DIV_QUO(power_target, 4);
					divrem = DIV_REM(power_target, 4);
					neg = (divrem < 0) || (divquo < 0);
					divrem = ABS(divrem);
					divquo = ABS(divquo);
					divquo = neg ? -divquo : divquo;

					if ((divquo == 0) && neg) {
						printf(" -0.%02d  ", divrem);
					} else {
						printf("%3d.%02d  ", divquo, divrem);
					}
				} else {
					printf("   -    ");
				}
			}
			printf("\n");
		} else {
			if (txcap) {
				printf("Final Maximum Power Target among all rates:\t");
				for (i = 0; i < ppr_wl->rf_cores; i++) {
					power_target = MIN((int8)ppr_wl->tx_power_max[i],
						ppr_wl->SARLIMIT[i]);
					divquo = DIV_QUO(power_target, 4);
					divrem = DIV_REM(power_target, 4);
					neg = (divrem < 0) || (divquo < 0);
					divrem = ABS(divrem);
					divquo = ABS(divquo);
					divquo = neg ? -divquo : divquo;

					if ((divquo == 0) && neg) {
						printf(" -0.%02d  ", divrem);
					} else {
						printf("%3d.%02d  ", divquo, divrem);
					}
				}
				printf("\n");

				printf("PHY Power Target for the current rate     :\t");
				for (i = 0; i < ppr_wl->rf_cores; i++) {
					if (ppr_wl->target_offsets[i] != WL_RATE_DISABLED) {
						power_target = (int8)ppr_wl->tx_power_max[i] -
							ppr_wl->target_offsets[i];
						divquo = DIV_QUO(power_target, 4);
						divrem = DIV_REM(power_target, 4);
						neg = (divrem < 0) || (divquo < 0);
						divrem = ABS(divrem);
						divquo = ABS(divquo);
						divquo = neg ? -divquo : divquo;

						if ((divquo == 0) && neg) {
							printf(" -0.%02d  ", divrem);
						} else {
							printf("%3d.%02d  ", divquo, divrem);
						}
					} else {
						printf("   -    ");
					}
				}
				printf("\n");
				printf("Final Power Target for the current rate   :\t");
			} else {
				printf("PHY Power Target for the current rate     :\t");
			}

			for (i = 0; i < ppr_wl->rf_cores; i++) {
				if (ppr_wl->target_offsets[i] != WL_RATE_DISABLED) {
					power_target = (int8)ppr_wl->tx_power_max[i] -
						ppr_wl->target_offsets[i];

					/*      for ACPHY, clip the power_target if it
						is larger than the SAR limit for the
						current path. For non-ACPHY or
						WLC_SARLIMIT disabled, this threshold is
						set to be MAX pwr, ie. 127
					*/
					if (power_target > ppr_wl->SARLIMIT[i]) {
						power_target = ppr_wl->SARLIMIT[i];
					}
					divquo = DIV_QUO(power_target, 4);
					divrem = DIV_REM(power_target, 4);
					neg = (divrem < 0) || (divquo < 0);
					divrem = ABS(divrem);
					divquo = ABS(divquo);
					divquo = neg ? -divquo : divquo;

					if ((divquo == 0) && neg) {
						printf(" -0.%02d  ", divrem);
					} else {
						printf("%3d.%02d  ", divquo, divrem);
					}
				} else {
					printf("   -    ");
				}
			}
			printf("\n");
		}

		printf("Last est. power                           :\t");
		for (i = 0; i < ppr_wl->rf_cores; i++) {
			if (ppr_wl->target_offsets[i] != WL_RATE_DISABLED) {
				divquo = DIV_QUO((int8)ppr_wl->est_Pout[i], 4);
				divrem = DIV_REM((int8)ppr_wl->est_Pout[i], 4);
				neg = (divrem < 0) || (divquo < 0);
				divrem = ABS(divrem);
				divquo = ABS(divquo);
				divquo = neg ? -divquo : divquo;

				if ((divquo == 0) && neg) {
					printf(" -0.%02d  ", divrem);
				} else {
					printf("%3d.%02d  ", divquo, divrem);
				}
			} else {
				printf("   -    ");
			}
		}
		printf("\n");

		printf("Last adjusted est. power                  :\t");
		for (i = 0; i < ppr_wl->rf_cores; i++) {
			if (ppr_wl->target_offsets[i] != WL_RATE_DISABLED) {
				divquo = DIV_QUO((int8)ppr_wl->est_Pout_act[i], 4);
				divrem = DIV_REM((int8)ppr_wl->est_Pout_act[i], 4);
				neg = (divrem < 0) || (divquo < 0);
				divrem = ABS(divrem);
				divquo = ABS(divquo);
				divquo = neg ? -divquo : divquo;

				if ((divquo == 0) && neg) {
					printf(" -0.%02d  ", divrem);
				} else {
					printf("%3d.%02d  ", divquo, divrem);
				}
			} else {
				printf("   -    ");
			}
		}
		printf("\n");
		if ((curpower_flag & CURPOWER_DLOFDMA) &&
			(txctrl.txctrlwd_version == TX_CTRLWD_T_VERSION)) {
			reg_rate_index_t rate_index;
			uint nss = 0, mcs = 0;
			int8 min_tp = 127, min_rl = 127, mu_tp = 127, tmp = 127;
			wl_tx_bw_t bw;
			switch (ppr_wl->channel_bandwidth) {
				case WL_BW_20MHZ:
					bw = WL_TX_BW_20;
					break;
				case WL_BW_40MHZ:
					if (txctrl.pktbw == 0) {
						bw = WL_TX_BW_20IN40;
					} else {
						bw = WL_TX_BW_40;
					}
					break;
				case WL_BW_80MHZ:
					if (txctrl.pktbw == 0) {
						bw = WL_TX_BW_20IN80;
					} else if (txctrl.pktbw == 1) {
						bw = WL_TX_BW_40IN80;
					} else {
						bw = WL_TX_BW_80;
					}
					break;
				case WL_BW_160MHZ:
					if (txctrl.pktbw == 0) {
						bw = WL_TX_BW_20IN160;
					} else if (txctrl.pktbw == 1) {
						bw = WL_TX_BW_40IN160;
					} else if (txctrl.pktbw == 2) {
						bw = WL_TX_BW_80IN160;
					} else {
						bw = WL_TX_BW_160;
					}
					break;
				case WL_TX_BW_320:
					if (txctrl.pktbw == 0) {
						bw = WL_TX_BW_20IN320;
					} else if (txctrl.pktbw == 1) {
						bw = WL_TX_BW_40IN320;
					} else if (txctrl.pktbw == 2) {
						bw = WL_TX_BW_80IN320;
					} else if (txctrl.pktbw == 3) {
						bw = WL_TX_BW_160IN320;
					} else {
						bw = WL_TX_BW_320;
					}
					break;
				default:
					printf("ERROR: Illegal bw %d\n", ppr_wl->channel_bandwidth);
					err = BCME_ERROR;
					goto exit;
			}
			wl_txctrl_print_cmn(&txctrl, phyrev, TRUE);
			if ((txctrl.frame_type == WL_FRAME_TYPE_HE &&
				txctrl.he_format == WL_HE_FORMAT_MU) ||
				(txctrl.frame_type == WL_FRAME_TYPE_VHT &&
				txctrl.mu == 1)) {
				uint8 n_core;
				bool bfm_en = FALSE;
				n_core = bcm_bitcount((uint8*)&txctrl.core_mask,
						sizeof(txctrl.core_mask));
				printf("n_user			  :\t%d\n", txctrl.n_user);
				for (i = 0; i < txctrl.n_user; i++) {
					nss = (txctrl.mcs_nss_mu[i]>>4) & 0x7;
					nss = nss + 1;
					mcs = (txctrl.mcs_nss_mu[i]) & 0xf;
					bfm_en = (txctrl.bfm_mu[i]>>7) & 0x1;
					printf("   user-%d:\n", i);
					printf("	  bfm_en_mu   :\t%d\n", (uint)(bfm_en));
					printf("	   ruidx_mu   :\t%d\n",
						txctrl.ruidx_mu[i]);
					printf("	 mcs_nss_mu   :\tx%ds%d\n", mcs, nss);
					printf("	    ldpc_mu   :\t%d\n",
						(uint)(txctrl.ldpc_mu[i]));
					if (bfm_en == TRUE) {
						rate_index = get_he_reg_rate_index(mcs,
							nss, n_core-nss, EXP_MODE_ID_TXBF);
					} else {
						rate_index = get_he_reg_rate_index(mcs,
							nss, n_core-nss, EXP_MODE_ID_DEF);
					}
					tmp = wl_ppr_get_pwr(ppr_target, rate_index, bw);
					if (tmp < min_tp) {
						min_tp = tmp;
					}
					printf("	    SU_TP     :\t");
					printf("%2d.%02d\n", DIV_QUO((int8)tmp, 4),
						DIV_REM(tmp, 4));
					tmp = wl_ppr_get_pwr(ppr_reg, rate_index, bw);
					if (tmp < min_rl) {
						min_rl = tmp;
					}
					printf("	    SU_RL     :\t");
					printf("%2d.%02d\n", DIV_QUO((int8)tmp, 4),
						DIV_REM(tmp, 4));
				}
				printf("\n");
				printf("Min TP of each users	  :\t");
				printf("%2d.%02d dBm\n", DIV_QUO((int8)min_tp, 4),
					DIV_REM(min_tp, 4));
				printf("Min RL of each users	  :\t");
				printf("%2d.%02d dBm\n", DIV_QUO((int8)min_rl, 4),
					DIV_REM(min_rl, 4));
				printf("PSD back-off of Min RL	  :\t");
				printf("%2d.%02d dB\n", DIV_QUO((int8)txctrl.rl_backoff, 4),
					DIV_REM(txctrl.rl_backoff, 4));
				min_rl = min_rl - txctrl.rl_backoff - 6;
				mu_tp = (min_tp < min_rl) ? min_tp : min_rl;
				printf("HE MU TP		  :\t");
				printf("%2d.%02d dBm\n", DIV_QUO((int8)mu_tp, 4),
					DIV_REM(mu_tp, 4));
			}
		}
	} else {
		printf("Last est. power:\t%3d.%02d dBm\n",
		       DIV_QUO((int8)ppr_wl->est_Pout[0], 4),
		       DIV_REM(ppr_wl->est_Pout[0], 4));
	}

	if (!mimo && CHSPEC_IS2G(chanspec)) {
		printf("Last CCK est. power                       :\t%3d.%02d dBm\n",
		       DIV_QUO((int8)ppr_wl->est_Pout_cck, 4),
		       DIV_REM(ppr_wl->est_Pout_cck, 4));
	}
exit:
	if (ppr_board != NULL) {
		ppr_delete(NULL, ppr_board);
	}
	if (ppr_target != NULL) {
		ppr_delete(NULL, ppr_target);
	}
	if (ppr_reg != NULL) {
		ppr_delete(NULL, ppr_reg);
	}
	if (ppr_ru_reg != NULL) {
		ppr_ru_delete(NULL, ppr_ru_reg);
	}
	if (ppr_ru_board != NULL) {
		ppr_ru_delete(NULL, ppr_ru_board);
	}
	if (ppr_ru_target != NULL) {
		ppr_ru_delete(NULL, ppr_ru_target);
	}
	if (ppr_mru_reg != NULL) {
		ppr_ru_delete(NULL, ppr_mru_reg);
	}
	if (ppr_mru_board != NULL) {
		ppr_ru_delete(NULL, ppr_mru_board);
	}
	if (ppr_mru_target != NULL) {
		ppr_ru_delete(NULL, ppr_mru_target);
	}
	if (ppr_psu_reg != NULL) {
		ppr_delete(NULL, ppr_psu_reg);
	}
	if (ppr_psu_board != NULL) {
		ppr_delete(NULL, ppr_psu_board);
	}
	if (ppr_psu_target != NULL) {
		ppr_delete(NULL, ppr_psu_target);
	}
	if (ppr_sp_reg != NULL) {
		ppr_delete(NULL, ppr_sp_reg);
	}
	if (ppr_lp_reg != NULL) {
		ppr_delete(NULL, ppr_lp_reg);
	}
	if (ppr_afc_reg != NULL) {
		ppr_delete(NULL, ppr_afc_reg);
	}
	free(ppr_wl_buf);
	return err;
}

static int
wl_get_current_txctrl(void *wl, cmd_t *cmd, char **argv)
{
	int err;
	int i;
	bool is_he = FALSE;
	tx_ctrl_rpt_t txctrl;
	int ret = -1;
	wlc_rev_info_t revinfo;
	uint32 phyrev;

	memset(&revinfo, 0, sizeof(revinfo));
	if ((ret = wlu_get(wl, WLC_GET_REVINFO, &revinfo, sizeof(revinfo))) < 0)
		return ret;
	phyrev = dtoh32(revinfo.phyrev);

	is_he = wl_is_he(wl);
	argv++;

	if (*argv != NULL) {
		err = BCME_UNSUPPORTED;
		fprintf(stderr, "Error: No arguments supported\n");
		goto exit;
	}

	if (!is_he) {
		err = BCME_UNSUPPORTED;
		fprintf(stderr, "Error: Only supported for HE\n");
		goto exit;
	}

	if ((err = wlu_get(wl, cmd->get,
		&txctrl, sizeof(tx_ctrl_rpt_t))) < 0) {
		fprintf(stderr, "Error: Curpower failed. %d ", err);
		goto exit;
	}
	if (txctrl.txctrlwd_version != TX_CTRLWD_T_VERSION) {
		printf("!! TXCTRLWD PARSING MAYBE INCORRECT !!\n");
	}

	wl_txctrl_print_cmn(&txctrl, phyrev, FALSE);
	if ((txctrl.frame_type == WL_FRAME_TYPE_EHT) ||
	    ((txctrl.frame_type == WL_FRAME_TYPE_HE) && (txctrl.he_format != WL_HE_FORMAT_SU)))  {
		if ((phyrev >= 132)) {
			printf("\n=== PER-User TXCTL_EXT Starts Here (Total 0x%x users) ===\n\n",
			       txctrl.n_user);
			for (i = 0; i < txctrl.n_user; i++) {
				uint nss = ((txctrl.mcs_nss_mu[i]>>4) & 0x7) + 1;
				uint mcs = (txctrl.mcs_nss_mu[i]) & 0xf;
				bool bfm_en = (txctrl.bfm_mu[i]>>7) & 0x1;
				uint8 bfm_idx = (txctrl.bfm_mu[i]) & 0x7f;
				bool dcm_en = txctrl.aid_mu[i] & 0x1;
				uint8 power_loading = (txctrl.aid_mu[i]>>4) & 0x7;

				printf("TXCTL_EXT_%d:\n", i);
				printf("	txbfUsrIdx	:\t0x%x\n", bfm_idx);
				printf("	bfmEn		:\t%d\n", (uint)(bfm_en));
				if (txctrl.frame_type == WL_FRAME_TYPE_VHT) {
					printf("	drop_mask	:\t%x\n",
						txctrl.usridx_mu[i]);
				} else {
					uint8 drop_ind = (txctrl.usridx_mu[i]>>7) & 0x1;
					uint8 usr_idx = (txctrl.usridx_mu[i]) & 0x7f;
					printf("	user_idx	:\t0x%x\n", usr_idx);
					printf("	user_drop	:\t%d\n", drop_ind);
				}
				printf("	ru_idx		:\t0x%x\n", txctrl.ruidx_mu[i]);
				printf("	mcsNss		:\tx%ds%d\n", mcs, nss);
				printf("	ldpc		:\t%d\n",
					(uint)(txctrl.ldpc_mu[i]));
				printf("	DCM		:\t%d\n", (uint)(dcm_en));
				printf("	pwr_atten	:\t0x%x\n", power_loading);
			}

			if ((txctrl.frame_type == WL_FRAME_TYPE_EHT)) {
				if ((txctrl.he_format == WL_HE_FORMAT_SU) ||
				    (txctrl.he_format == WL_HE_FORMAT_MU)) {
					printf("\n=== EHTSIG EXT fields for SU/MU frames ===\n\n");
					printf("	cp_ltf_size	:\t%d\n",
					    txctrl.cp_ltf_size);
					printf("	num_heltf	:\t%d\n",
					    txctrl.num_heltf);
					printf("	heltf_mask	:\t%d\n",
					    (uint)txctrl.heltf_mask);
					printf("	ldpc_extra	:\t%d\n",
					    (uint)txctrl.ldpc_extra);
					printf("	afactor		:\t%d\n",
					    txctrl.afactor);
					printf("	disamb		:\t%d\n",
					    (uint)txctrl.disamb);
				} else if ((txctrl.he_format == WL_HE_FORMAT_TRI)) {
					printf("\n=== EHTSIG EXT fields for UL TB frames ===\n\n");
					printf("	cp_ltf_size	:\t%d\n",
					    txctrl.cp_ltf_size);
					printf("	num_heltf	:\t%d\n",
					    txctrl.num_heltf);
					printf("	heltf_mask	:\t%d\n",
					    (uint)txctrl.heltf_mask);
					printf("	LDPC		:\t%d\n",
					    (uint)txctrl.ldpc);
					printf("	mcs		:\t%d\n",
					    txctrl.mcs);
					printf("	nss		:\t%d\n",
					    txctrl.nss);
					printf("	nss_start_pos	:\t%d\n",
					    txctrl.nss_start_pos);
					printf("	ldpc_extra	:\t%d\n",
					    (uint)txctrl.ldpc_extra);
					printf("	afactor		:\t%d\n",
					    txctrl.afactor);
					printf("	disamb		:\t%d\n",
					    (uint)txctrl.disamb);
					printf("	Doppler		:\t%d\n",
					    (uint)txctrl.doppler);
				}
			} else if ((txctrl.frame_type == WL_FRAME_TYPE_HE) &&
			           (txctrl.he_format == WL_HE_FORMAT_TRI)) {
				printf("\n=== HESIG EXT fields for UL TB frames ===\n\n");
				printf("	cp_ltf_size	:\t%d\n", txctrl.cp_ltf_size);
				printf("	num_heltf	:\t%d\n", txctrl.num_heltf);
				printf("	heltf_mask	:\t%d\n", (uint)txctrl.heltf_mask);
				printf("	LDPC		:\t%d\n", (uint)txctrl.ldpc);
				printf("	mcs		:\t%d\n", txctrl.mcs);
				printf("	nss		:\t%d\n", txctrl.nss);
				printf("	nss_start_pos	:\t%d\n", txctrl.nss_start_pos);
				printf("	DCM		:\t%d\n", (uint)txctrl.dcm);
				printf("	ldpc_extra	:\t%d\n", (uint)txctrl.ldpc_extra);
				printf("	afactor		:\t%d\n", txctrl.afactor);
				printf("	disamb		:\t%d\n", (uint)txctrl.disamb);
				printf("	Doppler		:\t%d\n", (uint)txctrl.doppler);
			}
		} else if ((phyrev < 130) || (txctrl.cp_ltf_size == 0xff)) {
			printf("\n=== PER-User TXCTL_EXT Starts Here (Total 0x%x users) ===\n\n",
			       txctrl.n_user);
			for (i = 0; i < txctrl.n_user; i++) {
				uint nss = ((txctrl.mcs_nss_mu[i]>>4) & 0x7) + 1;
				uint mcs = (txctrl.mcs_nss_mu[i]) & 0xf;
				bool bfm_en = (txctrl.bfm_mu[i]>>7) & 0x1;
				uint8 bfm_idx = (txctrl.bfm_mu[i]) & 0x7f;
				uint16 aid_idx = (txctrl.aid_mu[i]) & 0x7ff;
				bool dcm_en = (txctrl.aid_mu[i]>>11) & 0x1;
				uint8 power_loading = (txctrl.aid_mu[i]>>12) & 0xf;

				printf("TXCTL_EXT_%d:\n", i);
				printf("	txbfUsrIdx	:\t0x%x\n", bfm_idx);
				printf("	bfmEn		:\t%d\n", (uint)(bfm_en));
				if (txctrl.frame_type == WL_FRAME_TYPE_VHT) {
					printf("	drop_mask	:\t%x\n",
						txctrl.usridx_mu[i]);
				} else {
					uint8 drop_ind = (txctrl.usridx_mu[i]>>7) & 0x1;
					uint8 usr_idx = (txctrl.usridx_mu[i]) & 0x7f;
					printf("	user_idx	:\t0x%x\n", usr_idx);
					printf("	user_drop	:\t%d\n", drop_ind);
				}
				printf("	ru_idx		:\t0x%x\n", txctrl.ruidx_mu[i]);
				printf("	mcsNss		:\tx%ds%d\n", mcs, nss);
				printf("	ldpc		:\t%d\n",
					(uint)(txctrl.ldpc_mu[i]));
				printf("	AID		:\t%d\n", aid_idx);
				printf("	DCM		:\t%d\n", (uint)(dcm_en));
				printf("	pwr_atten	:\t0x%x\n", power_loading);
			}
		} else {
			printf("\n=== HESIG EXT fields for UL TB frames ===\n\n");
			printf("	cp_ltf_size	:\t%d\n", txctrl.cp_ltf_size);
			printf("	num_heltf	:\t%d\n", txctrl.num_heltf);
			printf("	heltf_mask	:\t%d\n", (uint)txctrl.heltf_mask);
			printf("	LDPC		:\t%d\n", (uint)txctrl.ldpc);
			printf("	mcs		:\t%d\n", txctrl.mcs);
			printf("	nss		:\t%d\n", txctrl.nss);
			printf("	nss_start_pos	:\t%d\n", txctrl.nss_start_pos);
			printf("	DCM		:\t%d\n", (uint)txctrl.dcm);
			printf("	ldpc_extra	:\t%d\n", (uint)txctrl.ldpc_extra);
			printf("	afactor		:\t%d\n", txctrl.afactor);
			printf("	disamb		:\t%d\n", (uint)txctrl.disamb);
			printf("	Doppler		:\t%d\n", (uint)txctrl.doppler);
		}
	}
exit:
	return err;
}

static void
wl_txctrl_print_cmn(tx_ctrl_rpt_t* txctrl, uint32 phyrev, bool brief)
{
	if (phyrev < 132) {
		uint nss = 0, mcs = 0, legacy_mbps = 1;
		uint n = 0;
		printf("**************TxCtrlWd Parsing**************\n");
		printf("frameType		  :\t");
		switch (txctrl->frame_type) {
			case WL_FRAME_TYPE_CCK:
				printf("0x0 (CCK)\n");
				break;
			case WL_FRAME_TYPE_11AG:
				printf("0x1 (OFDM)\n");
				break;
			case WL_FRAME_TYPE_HT:
				printf("0x2 (HT)\n");
				break;
			case WL_FRAME_TYPE_VHT:
				printf("0x3 (VHT)\n");
				break;
			case WL_FRAME_TYPE_HE:
				printf("0x4 (HE)\n");
				break;
			case WL_FRAME_TYPE_EHT:
				printf("0x5 (EHT)\n");
				break;
		}
		if (txctrl->frame_type == WL_FRAME_TYPE_HE ||
			txctrl->frame_type == WL_FRAME_TYPE_EHT) {
			printf("heFormat		  :\t");
			switch (txctrl->he_format) {
				case WL_HE_FORMAT_SU:
					printf("0x0 (SU)\n");
					break;
				case WL_HE_FORMAT_ER:
					printf("0x1 (Range extension)\n");
					break;
				case WL_HE_FORMAT_MU:
					printf("0x2 (MU)\n");
					break;
				case WL_HE_FORMAT_TRI:
					printf("0x3 (Trigger)\n");
					break;
			}
		}
		if (brief == FALSE) {
		      printf("notSounding		  :\t0x%x\n", (uint)(txctrl->not_sounding));
		      printf("preambInfo		  :\t0x%x\n", (uint)(txctrl->preamble));
		}
		if (txctrl->frame_type == WL_FRAME_TYPE_VHT ||
			txctrl->frame_type == WL_FRAME_TYPE_HE ||
			txctrl->frame_type == WL_FRAME_TYPE_EHT) {
			char *he = "x";
			nss = ((txctrl->mcs_nss)>>4) & 0x7;
			nss = nss + 1;
			mcs = (txctrl->mcs_nss) & 0xf;
			if (txctrl->frame_type == WL_FRAME_TYPE_VHT)
				he = "c";
			if (txctrl->frame_type == WL_FRAME_TYPE_EHT)
				he = "e";
			printf("mcs+Nss			  :\t%s%ds%d\n", he, mcs, nss);
		} else if (txctrl->frame_type == WL_FRAME_TYPE_HT) {
			printf("mcs+Nss			  :\tm%d\n", txctrl->mcs_nss);
		} else if (txctrl->frame_type == WL_FRAME_TYPE_11AG) {
			switch (txctrl->mcs_nss) {
				case 11:
					legacy_mbps = 6;
					break;
				case 15:
					legacy_mbps = 9;
					break;
				case 10:
					legacy_mbps = 12;
					break;
				case 14:
					legacy_mbps = 18;
					break;
				case 9:
					legacy_mbps = 24;
					break;
				case 13:
					legacy_mbps = 36;
					break;
				case 8:
					legacy_mbps = 48;
					break;
				case 12:
					legacy_mbps = 54;
					break;
			}
			printf("mcs+Nss			  :\t%d mpbs\n", legacy_mbps);
		} else if (txctrl->frame_type == WL_FRAME_TYPE_CCK) {
			printf("mcs+Nss			  :\t%d mpbs\n", (txctrl->mcs_nss/10));
		}
		if (brief == FALSE) {
		      printf("stbc			  :\t0x%x\n", (uint)(txctrl->stbc));
		}
		if (brief == FALSE) {
			printf("pktbw			  :\t0x%x\n", txctrl->pktbw);
			printf("subband_location	  :\t0x%x\n", txctrl->subband);
			printf("partial_ofdma_subband	  :\t0x%x\n",
			        txctrl->partial_ofdma_subband);
			printf("dynBW_present		  :\t0x%x\n",
			        txctrl->dynBW_present);
			printf("dynBW_mode		  :\t0x%x\n", txctrl->dynBW_mode);
			printf("MU			  :\t0x%x\n", (uint)(txctrl->mu));
		}
		printf("core_mask		  :\t0x%x\n", txctrl->core_mask);
		if (brief == FALSE) {
			printf("antcfg			  :\t0x%x\n", txctrl->ant_cfg);
			printf("scrambler_init_value	  :\t0x%x\n",
			        (txctrl->scrambler >> 1) & 0x7f);
			printf("scrambler_init_en	  :\t0x%x\n",
			        (txctrl->scrambler >> 7) & 0x1);
			printf("CFO_comp_value		  :\t0x%x\n", txctrl->cfo_comp_val);
			printf("CFO_comp_en		  :\t0x%x\n", txctrl->cfo_comp_en);
			printf("has_trigger_info	  :\t0x%x\n", txctrl->has_trigger_info);
			printf("num_txpwr_offset	  :\t0x%x\n", txctrl->n_pwr);
			for (n = 0; n < txctrl->n_pwr; n++) {
				printf("txpwr_offset%d		  :\t0x%x\n",
				       n, txctrl->pwr_offset[0]);
			}
		}
	} else {
		uint nss = 0, mcs = 0, legacy_mbps = 1;
		uint n = 0;
		uint k = 0;
		printf("**************TxCtrlWd Parsing**************\n");
		printf("frameType		  :\t");
		switch (txctrl->frame_type) {
			case WL_FRAME_TYPE_CCK:
				printf("0x0 (CCK)\n");
				break;
			case WL_FRAME_TYPE_11AG:
				printf("0x1 (OFDM)\n");
				break;
			case WL_FRAME_TYPE_HT:
				printf("0x2 (HT)\n");
				break;
			case WL_FRAME_TYPE_VHT:
				printf("0x3 (VHT)\n");
				break;
			case WL_FRAME_TYPE_HE:
				printf("0x4 (HE)\n");
				break;
			case WL_FRAME_TYPE_EHT:
				printf("0x5 (EHT)\n");
				break;
			case WL_FRAME_TYPE_AZ:
				printf("0x6 (AZ)\n");
				break;
		}
		if (txctrl->frame_type == WL_FRAME_TYPE_HE) {
			printf("ppdu_format (HE)	  :\t");
			switch (txctrl->he_format) {
				case WL_HE_FORMAT_SU:
					printf("0x0 (SU)\n");
					break;
				case WL_HE_FORMAT_ER:
					printf("0x1 (Range extension)\n");
					break;
				case WL_HE_FORMAT_MU:
					printf("0x2 (MU)\n");
					break;
				case WL_HE_FORMAT_TRI:
					printf("0x3 (Trigger)\n");
					break;
			}
		}

		if (txctrl->frame_type == WL_FRAME_TYPE_EHT) {
			printf("ppdu_format (EHT)	  :\t");
			switch (txctrl->he_format) {
				case WL_HE_FORMAT_SU:
					printf("0x0 (SU)\n");
					break;
				case WL_HE_FORMAT_ER:
					printf("0x1 (Range extension)\n");
					break;
				case WL_HE_FORMAT_MU:
					printf("0x2 (MU)\n");
					break;
				case WL_HE_FORMAT_TRI:
					printf("0x3 (Trigger)\n");
					break;
			}
		}

		if (brief == FALSE) {
		      printf("notSounding		  :\t0x%x\n", (uint)(txctrl->not_sounding));
		}
		if (txctrl->frame_type == WL_FRAME_TYPE_VHT ||
			txctrl->frame_type == WL_FRAME_TYPE_HE ||
			txctrl->frame_type == WL_FRAME_TYPE_EHT) {
			char *he = "x";
			nss = ((txctrl->mcs_nss)>>4) & 0x7;
			nss = nss + 1;
			mcs = (txctrl->mcs_nss) & 0xf;
			if (txctrl->frame_type == WL_FRAME_TYPE_VHT)
				he = "c";
			if (txctrl->frame_type == WL_FRAME_TYPE_EHT)
				he = "e";
			printf("mcs+Nss			  :\t%s%ds%d\n", he, mcs, nss);
		} else if (txctrl->frame_type == WL_FRAME_TYPE_HT) {
			printf("mcs+Nss			  :\tm%d\n", txctrl->mcs_nss);
		} else if (txctrl->frame_type == WL_FRAME_TYPE_11AG) {
			switch (txctrl->mcs_nss) {
				case 11:
					legacy_mbps = 6;
					break;
				case 15:
					legacy_mbps = 9;
					break;
				case 10:
					legacy_mbps = 12;
					break;
				case 14:
					legacy_mbps = 18;
					break;
				case 9:
					legacy_mbps = 24;
					break;
				case 13:
					legacy_mbps = 36;
					break;
				case 8:
					legacy_mbps = 48;
					break;
				case 12:
					legacy_mbps = 54;
					break;
			}
			printf("mcs+Nss			  :\t%d mpbs\n", legacy_mbps);
		} else if (txctrl->frame_type == WL_FRAME_TYPE_CCK) {
			if (txctrl->mcs_nss == 55) {
				printf("mcs+Nss			  :\t5.5 mpbs\n");
			} else {
				printf("mcs+Nss			  :\t%d mpbs\n",
				       (txctrl->mcs_nss/10));
			}
		}
		if (brief == FALSE) {
			printf("pktbw			  :\t0x%x\n", txctrl->pktbw);
			printf("subband_location	  :\t0x%x\n", txctrl->subband);
			printf("MU			  :\t0x%x\n", (uint)(txctrl->mu));
			printf("preambInfo		  :\t0x%x\n", (uint)(txctrl->preamble));
			printf("stbc			  :\t0x%x\n", (uint)(txctrl->stbc));
			printf("dynBW_present		  :\t0x%x\n",
			        (uint)(txctrl->dynBW_present));
			printf("dynBW_mode		  :\t0x%x\n",
			        (uint)(txctrl->dynBW_mode));
			printf("partial_ofdma_subband	  :\t0x%x\n",
			        txctrl->partial_ofdma_subband);
		}
		printf("core_mask		  :\t0x%x\n", txctrl->core_mask);
		if (phyrev > 132) {
			printf("pamode			  :\t0x%x\n", txctrl->pamode);
		}
		if (brief == FALSE) {
			printf("scrambler_init_value	  :\t0x%x\n", txctrl->scrambler);
			printf("triggered_fb_data	  :\t0x%x\n",
			        (uint)(txctrl->triggered_fb_data));
			printf("has_trigger_info	  :\t0x%x\n",
			        (uint)(txctrl->has_trigger_info));
			printf("scrambler_init_en	  :\t0x%x\n", (uint)(txctrl->scrambler_en));
			printf("antcfg			  :\t0x%x\n", txctrl->ant_cfg);
			printf("CFO_comp_en		  :\t0x%x\n", (uint)(txctrl->cfo_comp_en));
			printf("CFO_comp_value		  :\t0x%x\n", txctrl->cfo_comp_val);
			printf("num_txpwr_offset	  :\t0x%x\n", txctrl->n_pwr);
			for (n = 0; n < txctrl->n_pwr; n++) {
				printf("txpwr_offset%d		  :\t0x%x\n",
				       n, txctrl->pwr_offset[n]);
			}
			if (phyrev > 132) {
				printf("service_field_value	  :\t0x%x\n",
					txctrl->service_field_value);
				printf("service_field_en	  :\t0x%x\n",
					txctrl->service_field_en);
			}
		}

		if (brief == FALSE) {
			for (n = 0; n < 3; n++) {
				printf("lsig byte %d		  :\t0x%x\n",
				        n, txctrl->lsig[n]);
			}
			for (n = 0; n < 6; n++) {
				printf("hesiga/usig byte %d	  :\t0x%x\n",
				        n, txctrl->hesiga_usig[n]);
			}

			if (txctrl->frame_type == WL_FRAME_TYPE_EHT) {
				for (k = 1; k < 4; k++) {
					for (n = 0; n < 6; n++) {
						printf("usig-%d byte %d		  :\t0x%x\n",
						        k, n, txctrl->hesiga_usig[k*6+n]);
					}
				}
			}
		}
	}
}

/*	print a row of MRU powers in dB.
	print dash "-" if rate is disabled.
 */
static void
wl_txpwr_mru_print_row(const char *label, uint8 chains, txpwr_row_t powers,
	int8 unsupported_rate, int8 channel_bandwidth, bool verbose)
{
	char tmp[]		= "-            ";
	char mru52_26[]		= "-            ";
	char mru106_26[]	= "-            ";
	char mru484_242[]	= "-            ";
	char mru996_484[]	= "-            ";
	char mru996_484_242[]	= "-            ";
	char mru996_2_484[]	= "-            ";
	char mru996_3[]		= "-            ";
	char mru996_3_484[]	= "-            ";

	if (powers.pwrmru52_26 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru52_26/4);
		memcpy(mru52_26, tmp, strlen(tmp));
		mru52_26[sizeof(mru52_26) - 1] = '\0';
	}
	if (powers.pwrmru106_26 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru106_26/4);
		memcpy(mru106_26, tmp, strlen(tmp));
		mru106_26[sizeof(mru106_26) - 1] = '\0';
	}
	if (powers.pwrmru484_242 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru484_242/4);
		memcpy(mru484_242, tmp, strlen(tmp));
		mru484_242[sizeof(mru484_242) - 1] = '\0';
	}
	if (powers.pwrmru996_484 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru996_484/4);
		memcpy(mru996_484, tmp, strlen(tmp));
		mru996_484[sizeof(mru996_484) - 1] = '\0';
	}
	if (powers.pwrmru996_484_242 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru996_484_242/4);
		memcpy(mru996_484_242, tmp, strlen(tmp));
		mru996_484_242[sizeof(mru996_484_242) - 1] = '\0';
	}
	if (powers.pwrmru996_2_484 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru996_2_484/4);
		memcpy(mru996_2_484, tmp, strlen(tmp));
		mru996_2_484[sizeof(mru996_2_484) - 1] = '\0';
	}
	if (powers.pwrmru996_3 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru996_3/4);
		memcpy(mru996_3, tmp, strlen(tmp));
		mru996_3[sizeof(mru996_3) - 1] = '\0';
	}
	if (powers.pwrmru996_3_484 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrmru996_3_484/4);
		memcpy(mru996_3_484, tmp, strlen(tmp));
		mru996_3_484[sizeof(mru996_3_484) - 1] = '\0';
	}

	printf("%-23s%d     ", label, chains);
	if (!verbose) {
		switch (channel_bandwidth) {
		case WL_BW_20MHZ:
			printf("%s%s\n",
					mru52_26, mru106_26);
			break;
		case WL_BW_40MHZ:
			printf("%s%s\n",
					mru52_26, mru106_26);
			break;
		case WL_BW_80MHZ:
			printf("%s%s%s\n",
					mru52_26, mru106_26, mru484_242);
			break;
		case WL_BW_160MHZ:
			printf("%s%s%s%s%s\n",
					mru52_26, mru106_26, mru484_242, mru996_484,
					mru996_484_242);
			break;
		case WL_BW_320MHZ:
			printf("%s%s%s%s%s%s%s%s\n",
					mru52_26, mru106_26, mru484_242, mru996_484, mru996_484_242,
					mru996_2_484, mru996_3, mru996_3_484);
			break;
		}
	} else {
		printf("%s%s%s%s%s%s%s%s\n",
				mru52_26, mru106_26, mru484_242, mru996_484, mru996_484_242,
				mru996_2_484, mru996_3, mru996_3_484);
	}
}

/*	print a single row of the RU power data.
	convert data from dB to qdB;
	decide if the pwr data is 20 or 40MHz data;
	print "-" in the other channels
 */
static void
wl_txpwr_ru_print_row(const char *label, uint8 chains, txpwr_row_t powers,
	int8 unsupported_rate, int8 channel_bandwidth, bool verbose)
{
	char tmp[]	  = "-      ";
	char rate20[]     = "-      ";
	char rate20in40[] = "-      ";
	char rate40[]     = "-      ";
	char rate80[]     = "-      ";
	char rate20in80[] = "-      ";
	char rate40in80[] = "-      ";
	char rate160[]       = "-      ";
	char rate20in160[]   = "-      ";
	char rate40in160[]   = "-      ";
	char rate80in160[]   = "-      ";
	char rate320[]       = "-      ";
	char rate20in320[]   = "-      ";
	char rate40in320[]   = "-      ";
	char rate80in320[]   = "-      ";
	char rate160in320[]   = "-      ";
	char ru26[]          = "-      ";
	char ru52[]          = "-      ";
	char ru106[]         = "-      ";
	char ru242[]         = "-      ";
	char ru484[]         = "-      ";
	char ru996[]         = "-      ";
	char ru996_2[]         = "-      ";
	char ru996_4[]         = "-      ";

	if (powers.pwrru26 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru26/4);
		memcpy(ru26, tmp, strlen(tmp));
		ru26[sizeof(ru26) - 1] = '\0';
	}
	if (powers.pwrru52 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru52/4);
		memcpy(ru52, tmp, strlen(tmp));
		ru52[sizeof(ru52) - 1] = '\0';
	}
	if (powers.pwrru106 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru106/4);
		memcpy(ru106, tmp, strlen(tmp));
		ru106[sizeof(ru106) - 1] = '\0';
	}
	if (powers.pwrru242 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru242/4);
		memcpy(ru242, tmp, strlen(tmp));
		ru242[sizeof(ru242) - 1] = '\0';
	}
	if (powers.pwrru484 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru484/4);
		memcpy(ru484, tmp, strlen(tmp));
		ru484[sizeof(ru484) - 1] = '\0';
	}
	if (powers.pwrru996 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru996/4);
		memcpy(ru996, tmp, strlen(tmp));
		ru996[sizeof(ru996) - 1] = '\0';
	}
	if (powers.pwrru996_2 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru996_2/4);
		memcpy(ru996_2, tmp, strlen(tmp));
		ru996_2[sizeof(ru996_2) - 1] = '\0';
	}
	if (powers.pwrru996_4 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrru996_4/4);
		memcpy(ru996_4, tmp, strlen(tmp));
		ru996_4[sizeof(ru996_4) - 1] = '\0';
	}

	printf("%-23s%d     ", label, chains);
	if (!verbose) {
		switch (channel_bandwidth) {
		case WL_BW_20MHZ:
			printf("%s%s%s%s\n",
					ru26, ru52, ru106, ru242);
			break;
		case WL_BW_40MHZ:
			printf("%s%s%s%s%s\n",
					ru26, ru52, ru106, ru242, ru484);
			break;
		case WL_BW_80MHZ:
			printf("%s%s%s%s%s%s\n",
					ru26, ru52, ru106, ru242, ru484, ru996);
			break;
		case WL_BW_160MHZ:
			printf("%s%s%s%s%s%s%s\n",
					ru26, ru52, ru106, ru242, ru484, ru996, ru996_2);
			break;
		case WL_BW_320MHZ:
			printf("%s%s%s%s%s%s%s%s\n",
					ru26, ru52, ru106, ru242, ru484, ru996, ru996_2, ru996_4);
			break;
		}
	} else {
		printf("%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s\n",
				rate20, rate20in40, rate40, rate20in80, rate40in80, rate80,
				rate20in160, rate40in160, rate80in160, rate160,
				rate20in320, rate40in320, rate80in320, rate160in320, rate320,
				ru26, ru52, ru106, ru242, ru484, ru996, ru996_2, ru996_4);
	}
}

/*	print a single row of PSU power data.
	convert data from dB to qdB;
	print "-" in the other channels
 */
static void
wl_txpwr_psu_print_row(const char *label, uint8 chains, txpwr_row_t powers,
	int8 unsupported_rate, int8 channel_bandwidth, bool verbose)
{
	char tmp[]		= "-      ";
	char rate60in80[]	= "-      ";
	char rate60in160[]	= "-      ";
	char rate120in160[]	= "-      ";
	char rate140in160[]	= "-      ";
	char rate60in320[]	= "-      ";
	char rate120in320[]	= "-      ";
	char rate140in320[]	= "-      ";
	char rate200in320[]	= "-      ";
	char rate240in320[]	= "-      ";
	char rate280in320[]	= "-      ";

	if (powers.pwrpsu60in80 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu60in80/4);
		memcpy(rate60in80, tmp, strlen(tmp));
		rate60in80[sizeof(rate60in80) - 1] = '\0';
	}
	if (powers.pwrpsu60in160 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu60in160/4);
		memcpy(rate60in160, tmp, strlen(tmp));
		rate60in160[sizeof(rate60in160) - 1] = '\0';
	}
	if (powers.pwrpsu120in160 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu120in160/4);
		memcpy(rate120in160, tmp, strlen(tmp));
		rate120in160[sizeof(rate120in160) - 1] = '\0';
	}
	if (powers.pwrpsu140in160 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu140in160/4);
		memcpy(rate140in160, tmp, strlen(tmp));
		rate140in160[sizeof(rate140in160) - 1] = '\0';
	}
	if (powers.pwrpsu60in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu60in320/4);
		memcpy(rate60in320, tmp, strlen(tmp));
		rate60in320[sizeof(rate60in320) - 1] = '\0';
	}
	if (powers.pwrpsu120in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu120in320/4);
		memcpy(rate120in320, tmp, strlen(tmp));
		rate120in320[sizeof(rate120in320) - 1] = '\0';
	}
	if (powers.pwrpsu140in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu140in320/4);
		memcpy(rate140in320, tmp, strlen(tmp));
		rate140in320[sizeof(rate140in320) - 1] = '\0';
	}
	if (powers.pwrpsu200in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu200in320/4);
		memcpy(rate200in320, tmp, strlen(tmp));
		rate200in320[sizeof(rate200in320) - 1] = '\0';
	}
	if (powers.pwrpsu240in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu240in320/4);
		memcpy(rate240in320, tmp, strlen(tmp));
		rate240in320[sizeof(rate240in320) - 1] = '\0';
	}
	if (powers.pwrpsu280in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwrpsu280in320/4);
		memcpy(rate280in320, tmp, strlen(tmp));
		rate280in320[sizeof(rate280in320) - 1] = '\0';
	}

	printf("%-23s%d     ", label, chains);
	if (!verbose) {
		switch (channel_bandwidth) {
		case WL_BW_80MHZ:
			printf("%s\n", rate60in80);
			break;
		case WL_BW_160MHZ:
			printf("%s%s%s\n",
				rate60in160, rate120in160, rate140in160);
			break;
		case WL_BW_320MHZ:
			printf("%s%s%s%s%s%s\n",
				rate60in320, rate120in320, rate140in320, rate200in320,
				rate240in320, rate280in320);
			break;
		}
	} else {
		printf("%s%s%s%s%s%s%s%s%s%s\n",
				rate60in80, rate60in160, rate120in160, rate140in160, rate60in320,
				rate120in320, rate140in320, rate200in320, rate240in320,
				rate280in320);
	}
}

/*	print a single row of the power data.
	convert data from dB to qdB;
	decide if the pwr data is 20 or 40MHz data;
	print "-" in the other channels
 */
void
wl_txpwr_print_row(const char *label, uint8 chains, txpwr_row_t powers,
	int8 unsupported_rate, int8 channel_bandwidth, bool verbose, uint32 curpower_flag)
{
	char tmp[]	  = "-      ";
	char rate20[]     = "-      ";
	char rate20in40[] = "-      ";
	char rate40[]     = "-      ";
	char rate80[]     = "-      ";
	char rate20in80[] = "-      ";
	char rate40in80[] = "-      ";
	char rate160[]       = "-      ";
	char rate20in160[]   = "-      ";
	char rate40in160[]   = "-      ";
	char rate80in160[]   = "-      ";
	char rate320[]       = "-      ";
	char rate20in320[]   = "-      ";
	char rate40in320[]   = "-      ";
	char rate80in320[]   = "-      ";
	char rate160in320[]   = "-      ";

	if (powers.pwr20 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr20/4);
		memcpy(rate20, tmp, strlen(tmp));
		rate20[sizeof(rate20) - 1] = '\0';
	}
	if (powers.pwr20in40 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr20in40/4);
		memcpy(rate20in40, tmp, strlen(tmp));
		rate20in40[sizeof(rate20in40) - 1] = '\0';
	}
	if (powers.pwr40 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr40/4);
		memcpy(rate40, tmp, strlen(tmp));
		rate40[sizeof(rate40) - 1] = '\0';
	}
	if (powers.pwr80 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr80/4);
		memcpy(rate80, tmp, strlen(tmp));
		rate80[sizeof(rate80) - 1] = '\0';
	}
	if (powers.pwr20in80 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr20in80/4);
		memcpy(rate20in80, tmp, strlen(tmp));
		rate20in80[sizeof(rate20in80) - 1] = '\0';
	}
	if (powers.pwr40in80 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr40in80/4);
		memcpy(rate40in80, tmp, strlen(tmp));
		rate40in80[sizeof(rate40in80) - 1] = '\0';
	}
	if (powers.pwr160 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr160/4);
		memcpy(rate160, tmp, strlen(tmp));
		rate160[sizeof(rate160) - 1] = '\0';
	}
	if (powers.pwr20in160 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr20in160/4);
		memcpy(rate20in160, tmp, strlen(tmp));
		rate20in160[sizeof(rate20in160) - 1] = '\0';
	}
	if (powers.pwr40in160 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr40in160/4);
		memcpy(rate40in160, tmp, strlen(tmp));
		rate40in160[sizeof(rate40in160) - 1] = '\0';
	}
	if (powers.pwr80in160 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr80in160/4);
		memcpy(rate80in160, tmp, strlen(tmp));
		rate80in160[sizeof(rate80in160) - 1] = '\0';
	}
	if (powers.pwr320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr320/4);
		memcpy(rate320, tmp, strlen(tmp));
		rate320[sizeof(rate320) - 1] = '\0';
	}
	if (powers.pwr20in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr20in320/4);
		memcpy(rate20in320, tmp, strlen(tmp));
		rate20in320[sizeof(rate20in320) - 1] = '\0';
	}
	if (powers.pwr40in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr40in320/4);
		memcpy(rate40in320, tmp, strlen(tmp));
		rate40in320[sizeof(rate40in320) - 1] = '\0';
	}
	if (powers.pwr80in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr80in320/4);
		memcpy(rate80in320, tmp, strlen(tmp));
		rate80in320[sizeof(rate80in320) - 1] = '\0';
	}
	if (powers.pwr160in320 != unsupported_rate) {
		sprintf(tmp, "%2.2f", (float)powers.pwr160in320/4);
		memcpy(rate160in320, tmp, strlen(tmp));
		rate160in320[sizeof(rate160in320) - 1] = '\0';
	}

	printf("%-23s%d     ", label, chains);
	if (!verbose) {
		switch (channel_bandwidth) {
		case WL_BW_20MHZ:
			printf("%s\n", rate20);
			break;
		case WL_BW_40MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("%s\n", rate40);
			} else {
				printf("%s%s\n", rate20in40, rate40);
			}
			break;
		case WL_BW_80MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("%s\n", rate80);
			} else {
				printf("%s%s%s\n", rate20in80, rate40in80, rate80);
			}
			break;
		case WL_BW_160MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("%s\n", rate160);
			} else {
				printf("%s%s%s%s\n",
					rate20in160, rate40in160, rate80in160, rate160);
			}
			break;
		case WL_BW_320MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("%s\n", rate320);
			} else {
				printf("%s%s%s%s%s\n",
					rate20in320, rate40in320, rate80in320, rate160in320,
					rate320);
			}
			break;
		}
	} else {
		printf("%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s\n",
				rate20, rate20in40, rate40, rate20in80, rate40in80, rate80,
				rate20in160, rate40in160, rate80in160, rate160,
				rate20in320, rate40in320, rate80in320, rate160in320, rate320);
	}
}

static void
wl_txpwr_brief_array_row_print(ppr_t *pprptr, int8 channel_bandwidth,
	reg_rate_index_t rate_index, bool verbose)
{
	const char *label;
	txpwr_row_t powers;
	memset(&powers, (unsigned char)WL_RATE_DISABLED, sizeof(txpwr_row_t));

	if (rate_index == NO_RATE)
	{
		printf("(NO_RATE)\n");
	}
	else
	{
		clm_rate_group_id_t group_id = ppr_table[rate_index].id;
		label = ppr_table[rate_index].label;

		switch (channel_bandwidth) {
		case WL_BW_20MHZ:
			powers.pwr20     = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_20);
			break;

		case WL_BW_40MHZ:
			powers.pwr20in40 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_20IN40);
			powers.pwr40     = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_40);
			break;

		case WL_BW_80MHZ:
			powers.pwr80     = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_80);
			powers.pwr20in80 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_20IN80);
			powers.pwr40in80 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_40IN80);
			break;

		case WL_BW_160MHZ:
			powers.pwr160     = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_160);
			powers.pwr20in160 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_20IN160);
			powers.pwr40in160 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_40IN160);
			powers.pwr80in160 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_80IN160);
			break;

		case WL_BW_320MHZ:
			powers.pwr320     = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_320);
			powers.pwr20in320 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_20IN320);
			powers.pwr40in320 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_40IN320);
			powers.pwr80in320 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_80IN320);
			powers.pwr160in320 = wl_ppr_get_pwr(pprptr, rate_index, WL_TX_BW_160IN320);
			break;
		}

		wl_txpwr_print_row(label, ppr_group_table[group_id].chain, powers,
			WL_RATE_DISABLED, channel_bandwidth, verbose, 0);
	}
}

static void
wl_txpwr_psu_print_header(int8 channel_bandwidth, bool verbose)
{
	if (!verbose)
	{
		switch (channel_bandwidth) {
		case WL_BW_80MHZ:
			printf("                             "
				"PSU\n");
			printf("                             "
				"60in\n");
			printf("Rate                  Chains "
				"80\n");
			break;
		case WL_BW_160MHZ:
			printf("                             "
				"PSU    PSU    PSU\n");
			printf("                             "
				"60in   120in  140in\n");
			printf("Rate                  Chains "
				"160    160    160\n");
			break;
		case WL_BW_320MHZ:
			printf("                             "
				"PSU    PSU    PSU    PSU    PSU"
				"    PSU\n");
			printf("                             "
				"60in   120in  140in  200in  240in"
				"  280in\n");
			printf("Rate                  Chains "
				"320    320    320    320    320       "
				" 320\n");
			break;
		}
	} else {
		printf("                             "
			"PSU    PSU    PSU    PSU    PSU    PSU"
			"    PSU    PSU    PSU    PSU\n");
		printf("                             "
			"60in   60in   120in  140in  60in   120in"
			"  140in  200in  240in  280in\n");
		printf("Rate                  Chains "
			"80     160    160    160    320    320"
			"    320    320    320    320\n");
	}
}

static void
wl_txpwr_mru_print_header(int8 channel_bandwidth, bool verbose)
{
	if (!verbose)
	{
		switch (channel_bandwidth) {
		case WL_BW_20MHZ:
			printf("                             "
				"MRU          MRU\n");
			printf("Rate                  Chains "
				"52_26        106_26\n");
			break;
		case WL_BW_40MHZ:
			printf("                             "
				"MRU          MRU\n");
			printf("Rate                  Chains "
				"52_26        106_26\n");
			break;
		case WL_BW_80MHZ:
			printf("                             "
				"MRU          MRU          MRU\n");
			printf("Rate                  Chains "
				"52_26        106_26       484_242\n");
			break;
		case WL_BW_160MHZ:
			printf("                             "
				"MRU          MRU          MRU          MRU"
				"          MRU\n");
			printf("Rate                  Chains "
				"52_26        106_26       484_242      996_484"
				"      996_484_242\n");
			break;
		case WL_BW_320MHZ:
			printf("                             "
				"MRU          MRU          MRU          MRU          MRU"
				"          MRU          MRU          MRU\n");
			printf("Rate                  Chains "
				"52_26        106_26       484_242      996_484      996_484_242"
				" 996_2_484    996_3        996_3_484\n");
			break;
		}
	} else {
		printf("                             "
			"MRU          MRU          MRU          MRU          MRU          MRU"
			"          MRU          MRU\n");
		printf("Rate                  Chains "
			"52_26        106_26       484_242      996_484      996_484_242  996_2_484"
			"    996_3        996_3_484\n");
	}
}

static void
wl_txpwr_ru_print_header(int8 channel_bandwidth, bool verbose)
{
	if (!verbose)
	{
		switch (channel_bandwidth) {
		case WL_BW_20MHZ:
			printf("Rate                  "
				"Chains RU26   RU52   RU106  RU242\n");
			break;
		case WL_BW_40MHZ:
			printf("Rate                  "
				"Chains RU26   RU52   RU106  RU242  RU484\n");
			break;
		case WL_BW_80MHZ:
			printf("Rate                  "
				"Chains RU26   RU52   RU106  RU242  RU484  RU996\n");
			break;
		case WL_BW_160MHZ:
			printf("                             "
				"RU     RU     RU     RU     RU     RU     RU\n");
			printf("Rate                  Chains "
				"26     52     106    242    484    996    996_2\n");
			break;
		case WL_BW_320MHZ:
			printf("                             "
				"RU     RU     RU     RU     RU     RU     RU     RU\n");
			printf("Rate                  Chains "
				"26     52     106    242    484    996    996_2  996_4\n");
			break;
		}
	} else {
		printf("                                    20in          "
			"20in   40in          20in   40in   80in          "
			"20in   40in   80in   160in         "
			"RU     RU     RU     RU     RU     RU     RU     RU\n");
		printf("Rate                  Chains 20     40     40     "
			"80     80     80     160    160    160    160    "
			"320    320    320    320    320    "
			"26     52     106    242    484    996    996_2  996_4\n");
	}
}

void
wl_txpwr_print_header(int8 channel_bandwidth, bool verbose, uint32 curpower_flag)
{
	if (!verbose)
	{
		switch (channel_bandwidth) {
		case WL_BW_20MHZ:
			printf("Rate                  Chains 20MHz\n");
			break;
		case WL_BW_40MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("Rate                  Chains 40MHz\n");
			} else {
				printf("Rate                  Chains 20in40 40MHz\n");
			}
			break;
		case WL_BW_80MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("Rate                  Chains 80MHz\n");
			} else {
				printf("Rate                  Chains 20in80 40in80 80MHz\n");
			}
			break;
		case WL_BW_160MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("Rate                  Chains 160MHz\n");
			} else {
				printf("                             20in   40in   80in\n");
				printf("Rate                  Chains 160    160    160    160\n");
			}
			break;
		case WL_BW_320MHZ:
			if (curpower_flag & CURPOWER_UB) {
				printf("Rate                  Chains 320MHz\n");
			} else {
				printf("                             20in   40in   80in   160in\n");
				printf("Rate                  Chains 320    320    320    320"
					"    320\n");
			}
			break;
		}
	} else {
		printf("                                    20in          "
			"20in   40in          20in   40in   80in          "
			"20in   40in   80in   160in\n");
		printf("Rate                  Chains 20     40     40     "
			"80     80     80     160    160    160    160    "
			"320    320    320    320    320\n");
	}
}

static void
wl_txpwr_array_print(ppr_t* pprptr, ppr_ru_t* ppr_ru_ptr, ppr_ru_t* ppr_mru_ptr, ppr_t* ppr_psu_ptr,
	int8 bw, bool verbose, chanspec_t chspec_band, uint32 hw_txchain, uint32 curpower_flag)
{
	clm_rate_group_id_t gid;
	clm_rate_group_id_t start;
	clm_rate_group_id_t end;
	reg_rate_index_t rate_index;
	bool skip_he_ub_lub_rates = FALSE;

	if (curpower_flag & CURPOWER_UB) {
		/* curpower -ub */
		start = RATE_GROUP_ID_HE_UBSS1;
		end = RATE_GROUP_ID_EHTSS1;
		rate_index = HEUB0SS1;
	} else if (curpower_flag & CURPOWER_EHT_PSU) {
		/* curpower -psu */
		start = RATE_GROUP_ID_EHTSS1;
		end = RATE_GROUP_ID_COUNT;
		rate_index = EHT0SS1;
	} else if (curpower_flag & CURPOWER_EHT_MRU) {
		/* curpower -mru */
		start = RATE_GROUP_ID_EHTSS1;
		end = RATE_GROUP_ID_COUNT;
		rate_index = EHT0SS1;
	} else if ((curpower_flag & CURPOWER_ULOFDMA) && (curpower_flag & CURPOWER_EHT_RU_CAP) &&
			!(curpower_flag & CURPOWER_EHT_SU) && !(curpower_flag & CURPOWER_HE_SU)) {
		/* curpower -u and EHT RU capable but w/o arguments -eht or -he being set */
		start = RATE_GROUP_ID_HESS1;
		end = RATE_GROUP_ID_COUNT;
		rate_index = HE0SS1;
	} else if (curpower_flag & CURPOWER_EHT_SU) {
		/* curpower -eht */
		start = RATE_GROUP_ID_EHTSS1;
		end = RATE_GROUP_ID_COUNT;
		rate_index = EHT0SS1;
	} else if ((curpower_flag & CURPOWER_ULOFDMA) || (curpower_flag & CURPOWER_HE_SU)) {
		/* curpower -u or -he */
		start = RATE_GROUP_ID_HESS1;
		end = RATE_GROUP_ID_HE_UBSS1;
		rate_index = HE0SS1;
	} else if ((curpower_flag & CURPOWER_HE_CAP) && (curpower_flag & CURPOWER_EHT_ENAB)) {
		/* curpower for HE capable and EHT enabled devices */
		start = RATE_GROUP_ID_DSSS;
		end = RATE_GROUP_ID_COUNT;
		rate_index = DSSS1;
		skip_he_ub_lub_rates = TRUE;
	} else if (curpower_flag & CURPOWER_HE_CAP) {
		/* curpower for HE CAP devices */
		start = RATE_GROUP_ID_DSSS;
		end = RATE_GROUP_ID_HE_UBSS1;
		rate_index = DSSS1;
	} else {
		/* curpower for legacy pre HE devices */
		start = RATE_GROUP_ID_DSSS;
		end = RATE_GROUP_ID_HESS1;
		rate_index = DSSS1;
	}

	/* print Header for PSU, MRU, RU or SU power */
	if (curpower_flag & CURPOWER_EHT_PSU) {
		wl_txpwr_psu_print_header(bw, verbose);
	} else if (curpower_flag & CURPOWER_EHT_MRU) {
		wl_txpwr_mru_print_header(bw, verbose);
	} else if (curpower_flag & CURPOWER_ULOFDMA) {
		wl_txpwr_ru_print_header(bw, verbose);
	} else {
		wl_txpwr_print_header(bw, verbose, curpower_flag);
	}

	/* print power levels for rates traversing a subset of enum list clm Rate Group IDs */
	for (gid = start; gid < end; gid++) {
		if (curpower_flag & CURPOWER_EHT_PSU) {
			/* skip power levels for numb. chains is higher than HW chains */
			if (ppr_group_table[gid].chain > hw_txchain) {
				rate_index += sizeof(ppr_eht_mcs_rateset_t);
				continue;
			}

			wl_txpwr_ppr_eht_psu_print(ppr_psu_ptr, verbose,
					ppr_group_table[gid].rate_type, gid, bw,
					&rate_index, ppr_group_table[gid].chain);

		} else if (curpower_flag & CURPOWER_EHT_MRU) {
			/* skip power levels for numb. chains is higher than HW chains */
			if (ppr_group_table[gid].chain > hw_txchain) {
				rate_index += sizeof(ppr_eht_mcs_rateset_t);
				continue;
			}

			wl_txpwr_ppr_eht_mru_print(ppr_mru_ptr, verbose, gid, bw,
				&rate_index, ppr_group_table[gid].chain);

		} else if (curpower_flag & CURPOWER_ULOFDMA) {
			/* skip HE UB/LUB Rate Group IDs for RU flow */
			if ((ppr_group_table[gid].rate_type == PPR_RATE_HE_UB) ||
					(ppr_group_table[gid].rate_type == PPR_RATE_HE_LUB)) {
				/* move rate_index used to access labels from array ppr_table */
				rate_index += sizeof(ppr_he_mcs_rateset_t);
				continue;
			}

			/* print HE RU power levels */
			if (ppr_group_table[gid].rate_type == PPR_RATE_HE) {

				/* skip power levels for numb. chains is higher than HW chains */
				if (ppr_group_table[gid].chain > hw_txchain) {
					rate_index += sizeof(ppr_he_mcs_rateset_t);
					continue;
				}

				wl_txpwr_ppr_he_ru_print(ppr_ru_ptr, verbose, gid, bw,
					&rate_index, ppr_group_table[gid].chain);

			/* print EHT RU power levels */
			} else if (ppr_group_table[gid].rate_type == PPR_RATE_EHT) {

				/* skip power levels for numb. chains is higher than HW chains */
				if (ppr_group_table[gid].chain > hw_txchain) {
					rate_index += sizeof(ppr_eht_mcs_rateset_t);
					continue;
				}

				wl_txpwr_ppr_eht_ru_print(ppr_ru_ptr, verbose, gid, bw,
					&rate_index, ppr_group_table[gid].chain);
			}
		} else {
			if (skip_he_ub_lub_rates) {
				/* skip HE UB/LUB Rate Group IDs */
				if ((ppr_group_table[gid].rate_type == PPR_RATE_HE_UB) ||
					(ppr_group_table[gid].rate_type == PPR_RATE_HE_LUB)) {

					/* move rate_index when skipping Rate Group ID */
					rate_index += sizeof(ppr_he_mcs_rateset_t);
					continue;
				}
			}

			/* print SU power levels */
			wl_txpwr_ppr_print(pprptr, verbose, ppr_group_table[gid].rate_type, gid, bw,
				&rate_index, chspec_band, hw_txchain, curpower_flag);
		}

		/* VHT rates are printed in three parts: MCS + VHT8_9 and VHT10_11 */
		if (ppr_group_table[gid].rate_type == PPR_RATE_VHT) {
			gid+=2; /* Skip VHT groups because it is alread printed */
		}
	}
}

#define SU_MAX_SUBCHAN		(5)
#define NUM_HE_RU_TYPES		(7)
#define NUM_EHT_RU_TYPES	(8)
#define NUM_EHT_MRU_TYPES	(8)
#define PSU_MAX_SUBCHAN		(6)

/* Print HE RU power values for a group of rates. If not in verbose mode and rates
 * are uniform, only one power value per channel is printed for the whole group
 *
 * @param[in]	ppr_ru_ptr	RU power per rate values
 * @param[in]	vb		Verbose print level request
 * @param[in]	gid		Rate Group Index
 * @param[in]	rate_index	Rate Index
 * @param[in]	chains		number of chains
 *
 */
static void
wl_txpwr_ppr_he_ru_print(ppr_ru_t* ppr_ru_ptr, bool vb,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index,
	wl_tx_chains_t chains)
{
	int8 *rates[NUM_HE_RU_TYPES] = {NULL}; /* rateset for each HE RU type */
	uint nchannels, rateset_sz;
	uint i, j;
	const char *label;
	bool is_uniform;

	nchannels = NUM_HE_RU_TYPES;
	rateset_sz = sizeof(ppr_he_mcs_rateset_t);

	/* Allocate nchannel * rateset_sz array of powers */
	for (i = 0; i < nchannels; i++) {
		if ((rates[i] = (int8*)malloc(sizeof(int8) * rateset_sz)) == NULL) {
			fprintf(stderr, "Error allocating rates array\n");
			for (j = 0; j < i; j++) free(rates[j]);
			return;
		}
	}

	/* Load channel ratesets for specific type and group id into rate array */
	wl_txpwr_ppr_he_ru_get_rateset(ppr_ru_ptr, gid, &rates[0]);

	/* Uniform group if for each channel all rates are equal */
	is_uniform = !vb;
	for (i = 0; i < nchannels && is_uniform; i++) {
		is_uniform &= wl_array_check_val(rates[i], rateset_sz, rates[i][0]);
	}

	if (is_uniform) {
		/* Uniform, so just print first rate */
		label = get_clm_rate_group_label(gid);
		if (strcmp(label, ""))
			wl_txpwr_ppr_he_ru_print_row(label, chains, bw, vb, rates, 0);
	} else {
		for (i = 0; i < rateset_sz; i++) {
			label = ppr_table[*rate_index + i].label;
			if (strcmp(label, ""))
				wl_txpwr_ppr_he_ru_print_row(label, chains, bw, vb, rates, i);
		}
	}

	*rate_index += rateset_sz;

	for (i = 0; i < nchannels; i++) {
		free(rates[i]);
	}
}

/* Print EHT RU power values for a group of rates. If not in verbose mode and rates
 * are uniform, only one power value per channel is printed for the whole group
 *
 * @param[in]	ppr_ru_ptr	RU power per rate values
 * @param[in]	vb		Verbose print level request
 * @param[in]	gid		Rate Group Index
 * @param[in]	rate_index	Rate Index
 *
 */
static void
wl_txpwr_ppr_eht_ru_print(ppr_ru_t* ppr_ru_ptr, bool vb,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index,
	wl_tx_chains_t chains)
{
	int8 *rates[NUM_EHT_RU_TYPES] = {NULL}; /* rateset for each EHT RU type */
	uint nchannels, rateset_sz;
	uint i, j;
	const char *label;
	bool is_uniform;

	nchannels = NUM_EHT_RU_TYPES;
	rateset_sz = sizeof(ppr_eht_mcs_rateset_t);

	/* Allocate nchannel * rateset_sz array of powers */
	for (i = 0; i < nchannels; i++) {
		if ((rates[i] = (int8*)malloc(sizeof(int8) * rateset_sz)) == NULL) {
			fprintf(stderr, "Error allocating rates array\n");
			for (j = 0; j < i; j++) free(rates[j]);
			return;
		}
	}

	/* Load channel ratesets for specific type and group id into rate array */
	wl_txpwr_ppr_eht_ru_get_rateset(ppr_ru_ptr, gid, &rates[0]);

	/* Uniform group if for each channel all rates are equal */
	is_uniform = !vb;
	for (i = 0; i < nchannels && is_uniform; i++) {
		label = get_clm_rate_group_label(gid);
		/* skip EHT MCS 14 and 15 for NSS >1 */
		if (!(strstr(label, "SS1"))) {
			is_uniform &= wl_array_check_val(rates[i], (rateset_sz - 2), rates[i][0]);
		} else {
			is_uniform &= wl_array_check_val(rates[i], rateset_sz, rates[i][0]);
		}
	}

	if (is_uniform) {
		/* Uniform, so just print first rate */
		label = get_clm_rate_group_label(gid);
		if (strcmp(label, "")) {
			wl_txpwr_ppr_eht_ru_print_row(label, chains, bw, vb, rates, 0);
		}
	} else {
		for (i = 0; i < rateset_sz; i++) {
			label = ppr_table[*rate_index + i].label;

			/* skip EHT MCS 14 for RU and EHT MCS 15 for NSS >1 */
			if ((i == 14) || ((i == 15) && !(strstr(label, "SS1")))) {
				continue;
			}

			if (strcmp(label, "")) {
				wl_txpwr_ppr_eht_ru_print_row(label, chains, bw, vb, rates, i);
			}
		}
	}

	*rate_index += rateset_sz;

	for (i = 0; i < nchannels; i++) {
		free(rates[i]);
	}
}

/* Print EHT MRU power values for a group of rates. If not in verbose mode and rates
 * are uniform, only one power value per channel is printed for the whole group
 *
 * @param[in]	ppr_mru_ptr	MRU power per rate values
 * @param[in]	vb		Verbose print level request
 * @param[in]	gid		Rate Group Index
 * @param[in]	rate_index	Rate Index
 *
 */
static void
wl_txpwr_ppr_eht_mru_print(ppr_ru_t* ppr_mru_ptr, bool vb,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index,
	wl_tx_chains_t chains)
{
	int8 *rates[NUM_EHT_MRU_TYPES] = {NULL}; /* rateset for each EHT MRU type */
	uint nchannels, rateset_sz;
	uint i, j;
	const char *label;
	bool is_uniform;

	nchannels = NUM_EHT_MRU_TYPES;
	rateset_sz = sizeof(ppr_eht_mcs_rateset_t);

	/* Allocate nchannel * rateset_sz array of powers */
	for (i = 0; i < nchannels; i++) {
		if ((rates[i] = (int8*)malloc(sizeof(int8) * rateset_sz)) == NULL) {
			fprintf(stderr, "Error allocating rates array\n");
			for (j = 0; j < i; j++) free(rates[j]);
			return;
		}
	}

	/* Load channel ratesets for specific type and group id into rate array */
	wl_txpwr_ppr_eht_mru_get_rateset(ppr_mru_ptr, gid, &rates[0]);

	/* Uniform group if for each channel all rates are equal */
	is_uniform = !vb;
	for (i = 0; i < nchannels && is_uniform; i++) {
		label = get_clm_rate_group_label(gid);
		/* skip EHT MCS 14 and 15 for NSS >1 */
		if (!(strstr(label, "SS1"))) {
			is_uniform &= wl_array_check_val(rates[i], (rateset_sz - 2), rates[i][0]);
		} else {
			is_uniform &= wl_array_check_val(rates[i], rateset_sz, rates[i][0]);
		}
	}

	if (is_uniform) {
		/* Uniform, so just print first rate */
		label = get_clm_rate_group_label(gid);
		if (strcmp(label, "")) {
			wl_txpwr_ppr_eht_mru_print_row(label, chains, bw, vb, rates, 0);
		}
	} else {
		for (i = 0; i < rateset_sz; i++) {
			label = ppr_table[*rate_index + i].label;

			/* skip EHT MCS 14 for MRU and EHT MCS 15 for NSS >1 */
			if ((i == 14) || ((i == 15) && !(strstr(label, "SS1")))) {
				continue;
			}

			if (strcmp(label, "")) {
				wl_txpwr_ppr_eht_mru_print_row(label, chains, bw, vb, rates, i);
			}
		}
	}

	*rate_index += rateset_sz;

	for (i = 0; i < nchannels; i++) {
		free(rates[i]);
	}
}

/* Print PSU power values for a group of rates. If not in verbose mode and rates
 * are uniform, only one power value per channel is printed for the whole group
 *
 * @param[in]	ppr_psu_ptr	PSU power per rate values
 * @param[in]	vb		Verbose print level request
 * @param[in]	type		Rate Type EHT
 * @param[in]	gid		Rate Group Index
 * @param[in]	rate_index	Rate Index
 *
 */
static void
wl_txpwr_ppr_eht_psu_print(ppr_t* ppr_psu_ptr, bool vb, ppr_rate_type_t type,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index,
	wl_tx_chains_t chains)
{
	int8 *rates[PSU_MAX_SUBCHAN] = {NULL}; /* rateset for each PSU type */
	uint nchannels, rateset_sz;
	uint i, j;
	const char *label;
	bool is_uniform;

	switch (bw) {
		case WL_BW_80MHZ:
			/* 60IN80 */
			nchannels = 1;
			break;
		case WL_BW_160MHZ:
			/* 60IN160, 120IN160, 140IN160 */
			nchannels = 3;
			break;
		case WL_BW_320MHZ:
			/* 60IN320, 120IN320, 140IN320, 200IN320, 240IN320, 280IN320 */
			nchannels = 6;
			break;
		default:
			fprintf(stderr, "%s Error: Unknown bandwidth %d\n", __FUNCTION__, bw);
			return;
	}

	rateset_sz = sizeof(ppr_eht_mcs_rateset_t);

	/* Allocate nchannel * rateset_sz array of powers */
	for (i = 0; i < nchannels; i++) {
		if ((rates[i] = (int8*)malloc(sizeof(int8) * rateset_sz)) == NULL) {
			fprintf(stderr, "Error allocating rates array\n");
			for (j = 0; j < i; j++) free(rates[j]);
			return;
		}
	}

	/* Load channel ratesets for specific type and group id into rate array */
	switch (bw) {
		case WL_BW_80MHZ:
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_60IN80,
					rates[0]);
			break;
		case WL_BW_160MHZ:
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_60IN160,
					rates[0]);
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_120IN160,
					rates[1]);
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_140IN160,
					rates[2]);
			break;
		case WL_BW_320MHZ:
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_60IN320,
					rates[0]);
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_120IN320,
					rates[1]);
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_140IN320,
					rates[2]);
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_200IN320,
					rates[3]);
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_240IN320,
					rates[4]);
			wl_txpwr_ppr_get_rateset(ppr_psu_ptr, type, gid, WL_TX_BW_280IN320,
					rates[5]);
			break;
	}

	/* Uniform group per channel if all rates are equal */
	is_uniform = !vb;
	for (i = 0; i < nchannels && is_uniform; i++) {
		label = get_clm_rate_group_label(gid);
		/* skip EHT MCS 14 and 15 for NSS >1 */
		if ((type == PPR_RATE_EHT) && !(strstr(label, "SS1"))) {
			is_uniform &= wl_array_check_val(rates[i], (rateset_sz - 2), rates[i][0]);
		} else {
			is_uniform &= wl_array_check_val(rates[i], rateset_sz, rates[i][0]);
		}
	}

	if (is_uniform) {
		/* Uniform, so just print first rate */
		label = get_clm_rate_group_label(gid);
		if (strcmp(label, ""))
			wl_txpwr_ppr_eht_psu_print_row(label, chains, bw, vb, rates, 0);
	} else {
		for (i = 0; i < rateset_sz; i++) {
			label = ppr_table[*rate_index + i].label;

			/* skip EHT MCS 14 and 15 for NSS >1 */
			if ((type == PPR_RATE_EHT) && (i == 14 || i == 15) &&
					!(strstr(label, "SS1"))) {
				continue;
			}

			if (strcmp(label, "")) {
				wl_txpwr_ppr_eht_psu_print_row(label, chains, bw, vb, rates, i);
			}
		}
	}

	/* move rate index beyond processed rateset size */
	*rate_index += rateset_sz;

	for (i = 0; i < nchannels; i++) {
		free(rates[i]);
	}
}

/* Print power values for a group of rates. If not in verbose mode and rates
 * are uniform, only one power value per channel is printed for the whole group
 *
 * @param[in]	pprptr		power per rate values
 * @param[in]	vb		Verbose print level request
 * @param[in]	type		Rate Type DSSS/OFDM/HT/VHT...
 * @param[in]	gid		Rate Group Index
 * @param[in]	rate_index	Rate Index
 * @param[in]	curpower_flag	Flag indicating which set of PPR values to print
 *
 */
static void
wl_txpwr_ppr_print(ppr_t* pprptr, bool vb, ppr_rate_type_t type,
	clm_rate_group_id_t gid, int8 bw, reg_rate_index_t *rate_index, chanspec_t chspec_band,
	uint32 hw_txchain, uint32 curpower_flag)
{
	int8 *rates[SU_MAX_SUBCHAN] = {NULL}; /* rateset for each SU type */
	uint nchannels, rateset_sz;
	uint vht_extra_rateset_sz = WL_RATESET_SZ_VHT_MCS - WL_RATESET_SZ_HT_MCS;
	uint vht_prop_sz = WL_RATESET_SZ_VHT_MCS_P - WL_RATESET_SZ_VHT_MCS;
	uint i, j;
	const char *label;
	bool is_uniform;
	uint8 chains = ppr_group_table[gid].chain;

	if (curpower_flag & CURPOWER_UB) {
		/* CLM Blob format 23.0 supports only main channel for type UB and LUB */
		nchannels = 1;
	} else {
		switch (bw) {
			case WL_BW_20MHZ:
				/* BW20 */
				nchannels = 1;
				break;
			case WL_BW_40MHZ:
				/* BW20in40, BW40 */
				nchannels = 2;
				break;
			case WL_BW_80MHZ:
				/* BW20in80, BW40in80, BW80 */
				nchannels = 3;
				break;
			case WL_BW_160MHZ:
				/* BW20in160, BW40in160, BW80in160, BW160 */
				nchannels = 4;
				break;
			case WL_BW_320MHZ:
				/* BW20in320, BW40in320, BW80in320, BW160in320, BW320 */
				nchannels = 5;
				break;
			default:
				fprintf(stderr, "%s Error: Unknown bandwidth %d\n", __FUNCTION__,
						bw);
				return;
		}
	}

	switch (type) {
		case PPR_RATE_DSSS:
			rateset_sz = sizeof(ppr_dsss_rateset_t);
			break;
		case PPR_RATE_OFDM:
			rateset_sz = sizeof(ppr_ofdm_rateset_t);
			break;
		case PPR_RATE_HT:
			rateset_sz = sizeof(ppr_ht_mcs_rateset_t);
			break;
		case PPR_RATE_VHT:
			rateset_sz = sizeof(ppr_vht_mcs_rateset_t);
			break;
		case PPR_RATE_HE:
		case PPR_RATE_HE_UB:
		case PPR_RATE_HE_LUB:
			rateset_sz = sizeof(ppr_he_mcs_rateset_t);
			break;
		case PPR_RATE_EHT:
			rateset_sz = sizeof(ppr_eht_mcs_rateset_t);
			break;
		default:
			fprintf(stderr, "%s Error: Unknown ppr rate type %d\n", __FUNCTION__, type);
			return;
	}

	if (chains > hw_txchain) {
		/* Not display the power limits that chains are more than HW txchain */
		*rate_index += rateset_sz;
		return;
	}

	/* Allocate nchannel * rateset_sz array of powers */
	for (i = 0; i < nchannels; i++) {
		if ((rates[i] = (int8*)malloc(sizeof(int8) * rateset_sz)) == NULL) {
			fprintf(stderr, "Error allocating rates array\n");
			for (j = 0; j < i; j++) free(rates[j]);
			return;
		}
	}

	/* Load channel ratesets for specific type and group id into rate array */
	switch (bw) {
		case WL_BW_20MHZ:
			wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_20, rates[0]);
			break;
		case WL_BW_40MHZ:
			if (curpower_flag & CURPOWER_UB) {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_40, rates[0]);
			} else {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_40, rates[0]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_20IN40,
					rates[1]);
			}
			break;
		case WL_BW_80MHZ:
			if (curpower_flag & CURPOWER_UB) {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_80, rates[0]);
			} else {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_80, rates[0]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_40IN80,
					rates[1]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_20IN80,
					rates[2]);
			}
			break;
		case WL_BW_160MHZ:
			if (curpower_flag & CURPOWER_UB) {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_160, rates[0]);
			} else {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_160, rates[0]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_80IN160,
					rates[1]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_40IN160,
					rates[2]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_20IN160,
					rates[3]);
			}
			break;
		case WL_BW_320MHZ:
			if (curpower_flag & CURPOWER_UB) {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_320, rates[0]);
			} else {
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_320, rates[0]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_160IN320,
					rates[1]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_80IN320,
					rates[2]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_40IN320,
					rates[3]);
				wl_txpwr_ppr_get_rateset(pprptr, type, gid, WL_TX_BW_20IN320,
					rates[4]);
			}
			break;
	}

	if (type == PPR_RATE_DSSS && chspec_band == WL_CHANSPEC_BAND_5G) {
		int tx_pwr_min = ppr_get_min(pprptr, WL_RATE_DISABLED);
		for (i = 0; i < nchannels; i++) {
			for (j = 0; j < rateset_sz; j++) {
				if (rates[i][j] == tx_pwr_min)
					rates[i][j] = WL_RATE_DISABLED;
			}
		}
	}

	/* Split VHT rates into different groups. */
	if (type == PPR_RATE_VHT) {
		rateset_sz -= (sizeof(ppr_vht_mcs_rateset_t) - sizeof(ppr_ht_mcs_rateset_t));

	}

	/* Uniform group if for each channel, all rates are equal */
	is_uniform = !vb;
	for (i = 0; i < nchannels && is_uniform; i++) {
		label = get_clm_rate_group_label(gid);
		/* skip EHT MCS 14 and 15 for NSS >1 */
		if ((type == PPR_RATE_EHT) && !(strstr(label, "SS1"))) {
			is_uniform &= wl_array_check_val(rates[i], (rateset_sz - 2), rates[i][0]);
		} else {
			is_uniform &= wl_array_check_val(rates[i], rateset_sz, rates[i][0]);
		}
	}

	if (is_uniform) {
		/* Uniform, so just print first rate */
		label = get_clm_rate_group_label(gid);
		if (strcmp(label, ""))
			wl_txpwr_ppr_print_row(label, chains, bw, vb, rates, 0, curpower_flag);
	} else {
		for (i = 0; i < rateset_sz; i++) {
			label = ppr_table[*rate_index + i].label;

			/* skip EHT MCS 14 for BW 20/40 MHz */
			if ((type == PPR_RATE_EHT) && (i == 14) &&
					(bw == WL_BW_20MHZ || bw == WL_BW_40MHZ)) {
				continue;
			}

			/* skip EHT MCS 14 and 15 for NSS >1 */
			if ((type == PPR_RATE_EHT) && (i == 14 || i == 15) &&
					!(strstr(label, "SS1"))) {
				continue;
			}

			if (strcmp(label, "")) {
				wl_txpwr_ppr_print_row(label, chains, bw, vb, rates, i,
					curpower_flag);
			}
		}
	}

	/* Print VHT8-9 and VHT10-11 as seperate groups */
	if (type == PPR_RATE_VHT) {
		/* VHT8-9 */
		is_uniform = !vb;
		for (i = 0; i < nchannels && is_uniform; i++) {
			int8* vht_extra_rateset = &rates[i][rateset_sz];
			is_uniform &= wl_array_check_val(vht_extra_rateset, vht_extra_rateset_sz,
				vht_extra_rateset[0]);
		}

		if (is_uniform) {
			/* Uniform, so just print first extra rate */
			label = get_clm_rate_group_label(gid+1); /* VHT8-9 label */
			if (strcmp(label, ""))
				wl_txpwr_ppr_print_row(label, chains, bw, vb, rates, rateset_sz,
					curpower_flag);
		} else {
			for (i = rateset_sz; i < (rateset_sz + vht_extra_rateset_sz); i++) {
				label = ppr_table[*rate_index + i].label;
				if (strcmp(label, ""))
					wl_txpwr_ppr_print_row(label, chains, bw, vb, rates, i,
						curpower_flag);
			}
		}

		/* VHT10-11 */
		is_uniform = !vb;
		for (i = 0; i < nchannels && is_uniform; i++) {
			int8* vht_prop_rateset = &rates[i][rateset_sz + vht_extra_rateset_sz];
			is_uniform &= wl_array_check_val(vht_prop_rateset, vht_prop_sz,
				vht_prop_rateset[0]);
		}

		if (is_uniform) {
			/* Uniform, so just print first extra rate */
			label = get_clm_rate_group_label(gid+2); /* VHT10-11 label */
			if (strcmp(label, ""))
				wl_txpwr_ppr_print_row(label, chains, bw, vb, rates,
					rateset_sz + vht_extra_rateset_sz, curpower_flag);
		} else {
			i = rateset_sz + vht_extra_rateset_sz;
			for (; i < (rateset_sz + vht_extra_rateset_sz + vht_prop_sz);
				i++) {
				label = ppr_table[*rate_index + i].label;
				if (strcmp(label, ""))
					wl_txpwr_ppr_print_row(label, chains, bw, vb, rates, i,
						curpower_flag);
			}
		}
	}

	*rate_index += rateset_sz;
	if (type == PPR_RATE_VHT) {
		*rate_index += (vht_extra_rateset_sz + vht_prop_sz);
	}

	for (i = 0; i < nchannels; i++) {
		free(rates[i]);
	}
}

/* Print row of HE RU power values for a specific rate. */
void wl_txpwr_ppr_he_ru_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index)
{
	txpwr_row_t powers;
	memset(&powers, (unsigned char)WL_RATE_DISABLED, sizeof(txpwr_row_t));

	/* Set relevant HE RU power values */
	powers.pwrru26 = rates[0][rate_index];
	powers.pwrru52 = rates[1][rate_index];
	powers.pwrru106 = rates[2][rate_index];
	powers.pwrru242 = rates[3][rate_index];
	powers.pwrru484 = rates[4][rate_index];
	powers.pwrru996 = rates[5][rate_index];
	powers.pwrru996_2 = rates[6][rate_index];

	wl_txpwr_ru_print_row(label, chains, powers, WL_RATE_DISABLED, bw, vb);
}

/* Print row of EHT RU power values for a specific rate. */
void wl_txpwr_ppr_eht_ru_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index)
{
	txpwr_row_t powers;
	memset(&powers, (unsigned char)WL_RATE_DISABLED, sizeof(txpwr_row_t));

	/* Set relevant EHT RU power values */
	powers.pwrru26 = rates[0][rate_index];
	powers.pwrru52 = rates[1][rate_index];
	powers.pwrru106 = rates[2][rate_index];
	powers.pwrru242 = rates[3][rate_index];
	powers.pwrru484 = rates[4][rate_index];
	powers.pwrru996 = rates[5][rate_index];
	powers.pwrru996_2 = rates[6][rate_index];
	powers.pwrru996_4 = rates[7][rate_index];

	wl_txpwr_ru_print_row(label, chains, powers, WL_RATE_DISABLED, bw, vb);
}

/* Print row of EHT MRU power values for a specific rate. */
void wl_txpwr_ppr_eht_mru_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index)
{
	txpwr_row_t powers;
	memset(&powers, (unsigned char)WL_RATE_DISABLED, sizeof(txpwr_row_t));

	/* Set relevant EHT MRU power values */
	powers.pwrmru52_26 = rates[0][rate_index];
	powers.pwrmru106_26 = rates[1][rate_index];
	powers.pwrmru484_242 = rates[2][rate_index];
	powers.pwrmru996_484 = rates[3][rate_index];
	powers.pwrmru996_484_242 = rates[4][rate_index];
	powers.pwrmru996_2_484 = rates[5][rate_index];
	powers.pwrmru996_3 = rates[6][rate_index];
	powers.pwrmru996_3_484 = rates[7][rate_index];

	wl_txpwr_mru_print_row(label, chains, powers, WL_RATE_DISABLED, bw, vb);
}

/* Print row of EHT PSU power values for a specific rate. */
void wl_txpwr_ppr_eht_psu_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index)
{
	txpwr_row_t powers;
	memset(&powers, (unsigned char)WL_RATE_DISABLED, sizeof(txpwr_row_t));

	/* Set relevant power values based on bandwidth */
	switch (bw) {
		case WL_BW_80MHZ:
			powers.pwrpsu60in80 = rates[0][rate_index];
			break;
		case WL_BW_160MHZ:
			powers.pwrpsu60in160 = rates[0][rate_index];
			powers.pwrpsu120in160 = rates[1][rate_index];
			powers.pwrpsu140in160 = rates[2][rate_index];
			break;
		case WL_BW_320MHZ:
			powers.pwrpsu60in320 = rates[0][rate_index];
			powers.pwrpsu120in320 = rates[1][rate_index];
			powers.pwrpsu140in320 = rates[2][rate_index];
			powers.pwrpsu200in320 = rates[3][rate_index];
			powers.pwrpsu240in320 = rates[4][rate_index];
			powers.pwrpsu280in320 = rates[5][rate_index];
			break;
		default:
			break;
	}

	wl_txpwr_psu_print_row(label, chains, powers, WL_RATE_DISABLED, bw, vb);
}

/* Print row of power values for a specific rate. */
void wl_txpwr_ppr_print_row(const char* label, int8 chains, int8 bw, bool vb,
	int8** rates, uint rate_index, uint32 curpower_flag)
{
	txpwr_row_t powers;
	memset(&powers, (unsigned char)WL_RATE_DISABLED, sizeof(txpwr_row_t));

	/* Set relevant power values based on bandwidth */
	switch (bw) {
		case WL_BW_20MHZ:
			powers.pwr20 = rates[0][rate_index];
			break;
		case WL_BW_40MHZ:
			if (curpower_flag & CURPOWER_UB) {
				powers.pwr40 = rates[0][rate_index];
			} else {
				powers.pwr40 = rates[0][rate_index];
				powers.pwr20in40 = rates[1][rate_index];
			}
			break;
		case WL_BW_80MHZ:
			if (curpower_flag & CURPOWER_UB) {
				powers.pwr80 = rates[0][rate_index];
			} else {
				powers.pwr80 = rates[0][rate_index];
				powers.pwr40in80 = rates[1][rate_index];
				powers.pwr20in80 = rates[2][rate_index];
			}
			break;
		case WL_BW_160MHZ:
			if (curpower_flag & CURPOWER_UB) {
				powers.pwr160 = rates[0][rate_index];
			} else {
				powers.pwr160 = rates[0][rate_index];
				powers.pwr80in160 = rates[1][rate_index];
				powers.pwr40in160 = rates[2][rate_index];
				powers.pwr20in160 = rates[3][rate_index];
			}
			break;
		case WL_BW_320MHZ:
			if (curpower_flag & CURPOWER_UB) {
				powers.pwr320 = rates[0][rate_index];
			} else {
				powers.pwr320 = rates[0][rate_index];
				powers.pwr160in320 = rates[1][rate_index];
				powers.pwr80in320 = rates[2][rate_index];
				powers.pwr40in320 = rates[3][rate_index];
				powers.pwr20in320 = rates[4][rate_index];
			}
			break;
		default:
			break;
	}

	wl_txpwr_print_row(label, chains, powers, WL_RATE_DISABLED, bw, vb, curpower_flag);
}

static void wl_txpwr_ppr_he_ru_get_rateset(ppr_ru_t* ppr_ru_ptr, clm_rate_group_id_t gid,
	int8** rateset)
{
	const ppr_group_t* group = &ppr_group_table[gid];
	wl_he_rate_type_t he_ru_enum_array[] = {FOREACH_HE_RU(GENERATE_ARRAY)};
	uint32 i = 0;

	for (i = 0; i < ARRAYSIZE(he_ru_enum_array); i++) {
		ppr_get_he_ru_mcs(ppr_ru_ptr, he_ru_enum_array[i], group->nss, group->mode,
				group->chain, (ppr_he_mcs_rateset_t*)rateset[i]);
	}
}

static void wl_txpwr_ppr_eht_ru_get_rateset(ppr_ru_t* ppr_ru_ptr, clm_rate_group_id_t gid,
	int8** rateset)
{
	const ppr_group_t* group = &ppr_group_table[gid];
	wl_eht_rate_type_t eht_ru_enum_array[] = {FOREACH_EHT_RU(GENERATE_ARRAY)};
	uint32 i = 0;

	for (i = 0; i < ARRAYSIZE(eht_ru_enum_array); i++) {
		ppr_get_eht_ru_mcs(ppr_ru_ptr, eht_ru_enum_array[i], group->nss, group->mode,
				group->chain, (ppr_eht_mcs_rateset_t*)rateset[i]);
	}
}

static void wl_txpwr_ppr_eht_mru_get_rateset(ppr_ru_t* ppr_mru_ptr, clm_rate_group_id_t gid,
	int8** rateset)
{
	const ppr_group_t* group = &ppr_group_table[gid];
	wl_eht_rate_type_t eht_mru_enum_array[] = {FOREACH_EHT_MRU(GENERATE_ARRAY)};
	uint32 i = 0;

	for (i = 0; i < ARRAYSIZE(eht_mru_enum_array); i++) {
		ppr_get_eht_ru_mcs(ppr_mru_ptr, eht_mru_enum_array[i], group->nss, group->mode,
				group->chain, (ppr_eht_mcs_rateset_t*)rateset[i]);
	}
}

/* Helper function which gets arbitrary rateset as a function of rate_type.
 * Returns rateset into a int8 array.
 */
void wl_txpwr_ppr_get_rateset(ppr_t* pprptr, ppr_rate_type_t type,
	clm_rate_group_id_t gid, wl_tx_bw_t bw, int8* rateset)
{
	const ppr_group_t* group = &ppr_group_table[gid];
	switch (type) {
		case PPR_RATE_DSSS:
			/* ASSERT(rateset_sz == sizeof(ppr_dsss_rateset_t)) */
			ppr_get_dsss(pprptr, bw, group->chain,
				(ppr_dsss_rateset_t*)rateset);
			break;
		case PPR_RATE_OFDM:
			/* ASSERT(rateset_sz == sizeof(ppr_ofdm_rateset_t)) */
			ppr_get_ofdm(pprptr, bw, group->mode, group->chain,
				(ppr_ofdm_rateset_t*)rateset);
			break;
		case PPR_RATE_HT:
			/* ASSERT(rateset_sz == sizeof(ppr_ht_mcs_rateset_t)) */
			ppr_get_ht_mcs(pprptr, bw, group->nss, group->mode, group->chain,
				(ppr_ht_mcs_rateset_t*)rateset);
			break;
		case PPR_RATE_VHT:
			/* ASSERT(rateset_sz == sizeof(ppr_vht_mcs_rateset_t)) */
			ppr_get_vht_mcs(pprptr, bw, group->nss, group->mode, group->chain,
				(ppr_vht_mcs_rateset_t*)rateset);
			break;
		case PPR_RATE_HE:
			/* ASSERT(rateset_sz == sizeof(ppr_he_mcs_rateset_t)) */
			ppr_get_he_mcs(pprptr, bw, group->nss, group->mode, group->chain,
				(ppr_he_mcs_rateset_t*)rateset, WL_HE_RT_SU);
			break;
		case PPR_RATE_HE_UB:
			ppr_get_he_mcs(pprptr, bw, group->nss, group->mode, group->chain,
				(ppr_he_mcs_rateset_t*)rateset, WL_HE_RT_UB);
			break;
		case PPR_RATE_HE_LUB:
			ppr_get_he_mcs(pprptr, bw, group->nss, group->mode, group->chain,
				(ppr_he_mcs_rateset_t*)rateset, WL_HE_RT_LUB);
			break;
		case PPR_RATE_EHT:
			/* ASSERT(rateset_sz == sizeof(ppr_eht_mcs_rateset_t)) */
			ppr_get_eht_mcs(pprptr, bw, group->nss, group->mode, group->chain,
				(ppr_eht_mcs_rateset_t*)rateset, WL_EHT_RT_SU);
			break;
		default:
			/* ASSERT(0) */
			break;
	}
}

/* helper function to check if the array are uniformly same as the input value */
static bool wl_array_check_val(int8 *pwr, uint count, int8 val)
{
	uint i;
	for (i = 0; i < count; i++) {
		if (pwr[i] != val)
			return FALSE;
	}
	return TRUE;
}

/* get a power value from the opaque ppr structure */
static int8 wl_ppr_get_pwr(ppr_t* pprptr, reg_rate_index_t rate_idx, wl_tx_bw_t bw)
{
	clm_rate_group_id_t group_id = ppr_table[rate_idx].id;
	int8 power = WL_RATE_DISABLED;
	switch (ppr_group_table[group_id].rate_type) {
		case PPR_RATE_DSSS:
			{
				ppr_dsss_rateset_t rateset;
				ppr_get_dsss(pprptr, bw, ppr_group_table[group_id].chain, &rateset);
				power = rateset.pwr[rate_idx-ppr_group_table[group_id].first_rate];
			}
			break;
		case PPR_RATE_OFDM:
			{
				ppr_ofdm_rateset_t rateset;
				ppr_get_ofdm(pprptr, bw, ppr_group_table[group_id].mode,
					ppr_group_table[group_id].chain, &rateset);
				power = rateset.pwr[rate_idx-ppr_group_table[group_id].first_rate];
			}
			break;
		case PPR_RATE_HT:
			{
				ppr_ht_mcs_rateset_t rateset;
				ppr_get_ht_mcs(pprptr, bw, ppr_group_table[group_id].nss,
					ppr_group_table[group_id].mode,
					ppr_group_table[group_id].chain, &rateset);
				power = rateset.pwr[rate_idx-ppr_group_table[group_id].first_rate];
			}
			break;
		case PPR_RATE_VHT:
			{
				ppr_vht_mcs_rateset_t rateset;
				ppr_get_vht_mcs(pprptr, bw, ppr_group_table[group_id].nss,
					ppr_group_table[group_id].mode,
					ppr_group_table[group_id].chain, &rateset);
				power = rateset.pwr[rate_idx-ppr_group_table[group_id].first_rate];
			}
			break;
		case PPR_RATE_HE:
		case PPR_RATE_HE_UB:
		case PPR_RATE_HE_LUB:
			{
				ppr_he_mcs_rateset_t rateset;
				wl_he_rate_type_t type;

				if (ppr_group_table[group_id].rate_type == PPR_RATE_HE) {
					type = WL_HE_RT_SU;
				} else if (ppr_group_table[group_id].rate_type == PPR_RATE_HE_UB) {
					type = WL_HE_RT_UB;
				} else if (ppr_group_table[group_id].rate_type == PPR_RATE_HE_LUB) {
					type = WL_HE_RT_LUB;
				}
				ppr_get_he_mcs(pprptr, bw, ppr_group_table[group_id].nss,
					ppr_group_table[group_id].mode,
					ppr_group_table[group_id].chain, &rateset, type);
				power = rateset.pwr[rate_idx-ppr_group_table[group_id].first_rate];
			}
			break;
		case PPR_RATE_EHT:
			{
				ppr_eht_mcs_rateset_t rateset;
				wl_eht_rate_type_t type;

				if (ppr_group_table[group_id].rate_type == PPR_RATE_EHT) {
					type = WL_EHT_RT_SU;
				}
				ppr_get_eht_mcs(pprptr, bw, ppr_group_table[group_id].nss,
					ppr_group_table[group_id].mode,
					ppr_group_table[group_id].chain, &rateset, type);
				power = rateset.pwr[rate_idx-ppr_group_table[group_id].first_rate];
			}
			break;
		default:
			break;
	}

	return power;
}
