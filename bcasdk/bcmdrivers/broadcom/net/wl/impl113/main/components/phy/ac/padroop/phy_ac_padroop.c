/*
 * ACPHY PA droop compensation module implementation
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
 * $Id$
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <phy_ac_info.h>
#include <phy_ac_padroop.h>
#include <phy_type_padroop.h>
#include <phy_rstr.h>
#include <phy_mem.h>
#include <wlc_phyreg_ac.h>
#include <phy_utils_var.h>
#include <phy_utils_reg.h>
#include <phy_temp_api.h>

struct phy_ac_padroop_band {
	/* PA Droop compensation configuration elements per band */
	bool pa_droop_en;
	bool pa_droopcap_en;
	bool padroop_dis_ovrd;
	uint16 pa_droop_freq[PHY_CORE_MAX][PADROOP_MAX_NUM_TXIDX][PADROOP_NUM_STAGES];
	uint16 pa_droop_gain[PHY_CORE_MAX][PADROOP_MAX_NUM_TXIDX][PADROOP_NUM_STAGES];
	uint8 pa_droop_num_tx_idx[PHY_CORE_MAX];
	uint8 pa_droop_tx_idx_start[PHY_CORE_MAX];
	uint8 pa_droop_tx_idx_step[PHY_CORE_MAX];
	uint8 pa_droop_standard_bypass;
	bool pa_droop_sounding_bypass;
	uint8 pa_droop_minimum_mcs;
	uint8 num_cores;
	uint8 band;
	/* per-subband PA droop compensation variables */
	bool is_per_subband_cfg; /* true to indicate per-subband coefficients configuration */
	bool is_per_core_slot;   /* true to indicate per-core coefficient-slot */
	int8 low_temp_thrd;      /* threshold for low temperature coefficients */
	int8 high_temp_thrd;     /* threshold for high temperature coefficients */
	uint8 last_temp_idx;	 /* the last temperature index used to load droop coefficients */
	uint8 num_subband;	 /* number of configured subbands within the current band */
	uint8 *pa_droop_pa_mode;	/* PA modes of subbands configured */
	uint8 *pa_droop_subband_idx;	/* Indices of subbands configured */
	uint8 *pa_droop_core_idx;	/* Core indices of subbands configured */
	uint8 *pa_droop_temp_idx;	/* Temperature indices of subbands configured */
	uint16 ***pa_droop_subband_freq; /* Frequencies f0/f1, [subband][core][exp_idx] */
	uint16 ***pa_droop_subband_gain; /* Gains g0/g1, [subband][core][exp_idx] */
};

struct phy_ac_padroop_info {
	phy_info_t *pi;
	phy_ac_info_t *aci;
	phy_padroop_info_t *ri;

	/* separate support for ALL three bands -iPA and ePA */
	phy_ac_padroop_band_t *padroop2g, *padroop5g, *padroop6g;
};

/* ATTACH functions - store all the required data */
static void BCMATTACHFN(phy_ac_padroop_release_ptrs)(phy_info_t *pi,
		phy_ac_padroop_band_t *padroop);
static int BCMATTACHFN(phy_ac_padroop_nvram_attach)(phy_ac_padroop_info_t *ac_info);
static int BCMATTACHFN(phy_ac_padroop_nvram_populate)(phy_info_t *pi,
		phy_ac_padroop_band_t *padroop);

#define STR_PA_DROOP_FREQ		"pa_droop_freq%d_%dg_a%d"
#define STR_PA_DROOP_GAIN		"pa_droop_gain%d_%dg_a%d"
#define STR_PA_DROOP_NUM_TX_IDX		"pa_droop_num_tx_idx_%dg_a%d"
#define STR_PA_DROOP_TX_IDX_START	"pa_droop_tx_idx_start_%dg_a%d"
#define STR_PA_DROOP_TX_IDX_STEP	"pa_droop_tx_idx_step_%dg_a%d"
#define STR_PA_DROOP_EN			"pa_droop_en_%dg"
#define STR_PA_DROOP_MINIMUM_MAC	"pa_droop_minimum_mcs_%dg"
#define STR_PA_DROOP_STD_BYPASS		"pa_droop_standard_bypass_%dg"
#define STR_PA_DROOP_SOUNDING_BYPASS	"pa_droop_sounding_bypass_%dg"

#define STR_PA_DROOP_NUM_SUBBAND	"pa_droop_num_subband"
#define STR_PA_DROOP_MAX_NUM_SUBBAND	"pa_droop_max_num_subband"
#define STR_PA_DROOP_PA_MODE		"pa_droop_pa_mode"
#define STR_PA_DROOP_SUBBAND_IDX	"pa_droop_subband_idx"
#define STR_PA_DROOP_SUBBAND_GAIN	"pa_droop_gain%d_a%d"
#define STR_PA_DROOP_SUBBAND_FREQ	"pa_droop_freq%d_a%d"

#define STR_PA_DROOP_IS_PER_CORE_SLOT		"pa_droop_is_per_core_slot"
#define STR_PA_DROOP_LOW_TEMP_THRD		"pa_droop_low_temp_thrd"
#define STR_PA_DROOP_HIGH_TEMP_THRD		"pa_droop_high_temp_thrd"
#define STR_PA_DROOP_SUBBAND_IDX_PERCORE	"pa_droop_subband_idx_percore"
#define STR_PA_DROOP_PA_MODE_PERCORE		"pa_droop_pa_mode_percore"
#define STR_PA_DROOP_CORE_IDX			"pa_droop_core_idx"
#define STR_PA_DROOP_TEMP_IDX			"pa_droop_temp_idx"
#define STR_PA_DROOP_SUBBAND_GAIN_PERCORE	"pa_droop_gain%d"
#define STR_PA_DROOP_SUBBAND_FREQ_PERCORE	"pa_droop_freq%d"

static const char BCMATTACHDATA(rstr_pa_droop_freq)[] = STR_PA_DROOP_FREQ;
static const char BCMATTACHDATA(rstr_pa_droop_gain)[] = STR_PA_DROOP_GAIN;
static const char BCMATTACHDATA(rstr_pa_droop_num_tx_idx)[] = STR_PA_DROOP_NUM_TX_IDX;
static const char BCMATTACHDATA(rstr_pa_droop_tx_idx_start)[] = STR_PA_DROOP_TX_IDX_START;
static const char BCMATTACHDATA(rstr_pa_droop_tx_idx_step)[] = STR_PA_DROOP_TX_IDX_STEP;
static const char BCMATTACHDATA(rstr_pa_droop_en)[] = STR_PA_DROOP_EN;
static const char BCMATTACHDATA(rstr_pa_droop_minimum_mcs)[] = STR_PA_DROOP_MINIMUM_MAC;
static const char BCMATTACHDATA(rstr_pa_droop_standard_bypass)[] = STR_PA_DROOP_STD_BYPASS;
static const char BCMATTACHDATA(rstr_pa_droop_sounding_bypass)[] = STR_PA_DROOP_SOUNDING_BYPASS;

static const char BCMATTACHDATA(rstr_pa_droop_num_subband)[] = STR_PA_DROOP_NUM_SUBBAND;
static const char BCMATTACHDATA(rstr_pa_droop_max_num_subband)[] = STR_PA_DROOP_MAX_NUM_SUBBAND;
static const char BCMATTACHDATA(rstr_pa_droop_pa_mode)[] = STR_PA_DROOP_PA_MODE;
static const char BCMATTACHDATA(rstr_pa_droop_subband_idx)[] = STR_PA_DROOP_SUBBAND_IDX;
static const char BCMATTACHDATA(rstr_pa_droop_subband_gain)[] = STR_PA_DROOP_SUBBAND_GAIN;
static const char BCMATTACHDATA(rstr_pa_droop_subband_freq)[] = STR_PA_DROOP_SUBBAND_FREQ;

static const char BCMATTACHDATA(rstr_pa_droop_is_per_core_slot)[] = STR_PA_DROOP_IS_PER_CORE_SLOT;
static const char BCMATTACHDATA(rstr_pa_droop_low_temp_thrd)[] = STR_PA_DROOP_LOW_TEMP_THRD;
static const char BCMATTACHDATA(rstr_pa_droop_high_temp_thrd)[] = STR_PA_DROOP_HIGH_TEMP_THRD;
static const char BCMATTACHDATA(rstr_pa_droop_subband_idx_percore)[] =
	STR_PA_DROOP_SUBBAND_IDX_PERCORE;
static const char BCMATTACHDATA(rstr_pa_droop_pa_mode_percore)[] =
	STR_PA_DROOP_PA_MODE_PERCORE;
static const char BCMATTACHDATA(rstr_pa_droop_core_idx)[] = STR_PA_DROOP_CORE_IDX;
static const char BCMATTACHDATA(rstr_pa_droop_temp_idx)[] = STR_PA_DROOP_TEMP_IDX;
static const char BCMATTACHDATA(rstr_pa_droop_subband_gain_percore)[] =
	STR_PA_DROOP_SUBBAND_GAIN_PERCORE;
static const char BCMATTACHDATA(rstr_pa_droop_subband_freq_percore)[] =
	STR_PA_DROOP_SUBBAND_FREQ_PERCORE;

/* register phy type specific implementation */
phy_ac_padroop_info_t *
BCMATTACHFN(phy_ac_padroop_register_impl)(phy_info_t *pi, phy_ac_info_t *aci,
		phy_padroop_info_t *ri)
{
	int status = BCME_OK;
	phy_ac_padroop_info_t *info = NULL;
	phy_type_padroop_fns_t fns;

	PHY_TRACE(("wl%d:%s\n", pi->sh->unit, __FUNCTION__));

	/* allocate all storage together */
	if ((info = phy_malloc(pi, sizeof(phy_ac_padroop_info_t))) == NULL) {
		PHY_ERROR(("wl%d: %s: main struct phy_malloc failed\n",
				pi->sh->unit, __FUNCTION__));
		status = BCME_NOMEM;
		goto fail;
	}
	info->pi = pi;
	info->aci = aci;
	info->ri = ri;

	if ((info->padroop2g = phy_malloc(pi, sizeof(phy_ac_padroop_band_t))) == NULL) {
		PHY_ERROR(("wl%d: %s: padroop2g phy_malloc failed\n", pi->sh->unit, __FUNCTION__));
		goto fail;
	}
	if ((info->padroop5g = phy_malloc(pi, sizeof(phy_ac_padroop_band_t))) == NULL) {
		PHY_ERROR(("wl%d: %s: padroop5g phy_malloc failed\n", pi->sh->unit, __FUNCTION__));
		goto fail;
	}
	if ((info->padroop6g = phy_malloc(pi, sizeof(phy_ac_padroop_band_t))) == NULL) {
		PHY_ERROR(("wl%d: %s: padroop6g phy_malloc failed\n", pi->sh->unit, __FUNCTION__));
		goto fail;
	}

	info->padroop2g->band = 2;
	info->padroop5g->band = 5;
	info->padroop6g->band = 6;

	/* register PHY type specific implementation */
	bzero(&fns, sizeof(fns));
	fns.ctx = info;

	status = phy_ac_padroop_nvram_attach(info);
	if (status == BCME_NOMEM) {
		goto fail;
	}

	phy_padroop_register_impl(ri, &fns);
	return info;

	/* error handling for memory allocation issues */
fail:
	phy_ac_padroop_unregister_impl(info);
	return NULL;
}

void
BCMATTACHFN(phy_ac_padroop_unregister_impl)(phy_ac_padroop_info_t *info)
{
	phy_info_t *pi;

	if (info == NULL) return;

	pi = info->pi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	phy_ac_padroop_release_ptrs(pi, info->padroop2g);
	phy_ac_padroop_release_ptrs(pi, info->padroop5g);
	phy_ac_padroop_release_ptrs(pi, info->padroop6g);

	/* unregister from common */
	phy_padroop_unregister_impl(info->ri);

	phy_mfree(pi, info, sizeof(phy_ac_padroop_info_t));
}

static void
BCMATTACHFN(phy_ac_padroop_release_ptrs)(phy_info_t *pi, phy_ac_padroop_band_t *padroop)
{
	uint8 core, num_cores, sb_idx;

	if (padroop == NULL) return;
	/* To save memory there are no memory allocs if droop comp is off */

	/* Determine size of data structure, starting with cores */

	num_cores = padroop->num_cores;

	/*
	 * New per-subband variables
	 */
	if (padroop->pa_droop_subband_idx != NULL) {
		phy_mfree(pi, padroop->pa_droop_subband_idx,
				padroop->num_subband * sizeof(uint8));
		padroop->pa_droop_subband_idx = NULL;
	}

	if (padroop->pa_droop_pa_mode != NULL) {
		phy_mfree(pi, padroop->pa_droop_pa_mode, padroop->num_subband * sizeof(uint8));
		padroop->pa_droop_pa_mode = NULL;
	}

	if (padroop->pa_droop_core_idx != NULL) {
		phy_mfree(pi, padroop->pa_droop_core_idx, padroop->num_subband * sizeof(uint8));
		padroop->pa_droop_core_idx = NULL;
	}

	if (padroop->pa_droop_temp_idx != NULL) {
		phy_mfree(pi, padroop->pa_droop_temp_idx, padroop->num_subband * sizeof(uint8));
		padroop->pa_droop_temp_idx = NULL;
	}

	if (padroop->pa_droop_subband_freq != NULL) {
		for (sb_idx = 0; sb_idx < padroop->num_subband; sb_idx ++) {
			if (padroop->pa_droop_subband_freq[sb_idx] != NULL) {
				FOREACH_CORE(pi, core) {
					if (padroop->pa_droop_subband_freq[sb_idx][core] != NULL) {
						phy_mfree(pi,
						    padroop->pa_droop_subband_freq[sb_idx][core],
						    PADROOP_NUM_STAGES * sizeof(uint16));
						padroop->pa_droop_subband_freq[sb_idx][core]
									= NULL;
					}
				}
				phy_mfree(pi, padroop->pa_droop_subband_freq[sb_idx],
						num_cores * sizeof(uint16 *));
				padroop->pa_droop_subband_freq[sb_idx] = NULL;
			}
		}
		phy_mfree(pi, padroop->pa_droop_subband_freq,
				padroop->num_subband * sizeof(uint16 **));
		padroop->pa_droop_subband_freq = NULL;
	}

	if (padroop->pa_droop_subband_gain != NULL) {
		for (sb_idx = 0; sb_idx < padroop->num_subband; sb_idx ++) {
			if (padroop->pa_droop_subband_gain[sb_idx] != NULL) {
				FOREACH_CORE(pi, core) {
					if (padroop->pa_droop_subband_gain[sb_idx][core] != NULL) {
						phy_mfree(pi,
						    padroop->pa_droop_subband_gain[sb_idx][core],
						    PADROOP_NUM_STAGES * sizeof(uint16));
						padroop->pa_droop_subband_gain[sb_idx][core]
									= NULL;
					}
				}
				phy_mfree(pi, padroop->pa_droop_subband_gain[sb_idx],
						num_cores * sizeof(uint16 *));
				padroop->pa_droop_subband_gain[sb_idx] = NULL;
			}
		}
		phy_mfree(pi, padroop->pa_droop_subband_gain,
				padroop->num_subband * sizeof(uint16 **));
		padroop->pa_droop_subband_gain = NULL;
	}

		phy_mfree(pi, padroop, sizeof(phy_ac_padroop_band_t));
		padroop = NULL;
}

static int
BCMATTACHFN(phy_ac_padroop_nvram_attach)(phy_ac_padroop_info_t *ac_info)
{
	phy_info_t *pi = ac_info->pi;

	PHY_TRACE(("wl%d: %s\n", pi->sh->unit, __FUNCTION__));

	/* Only SROM19+ supported. Unsupported will be silently ignored */
	if (SROMREV(pi->sh->sromrev) <= 18) return BCME_UNSUPPORTED;

	/* PA Droop compensation configuration elements per band */
	/* Upon a memory allocation error abort */
	if (phy_ac_padroop_nvram_populate(pi, ac_info->padroop2g) == BCME_NOMEM)
		return BCME_NOMEM;
	if (phy_ac_padroop_nvram_populate(pi, ac_info->padroop5g) == BCME_NOMEM)
		return BCME_NOMEM;
	if (phy_ac_padroop_nvram_populate(pi, ac_info->padroop6g) == BCME_NOMEM)
		return BCME_NOMEM;

	return BCME_OK;
}

static int
BCMATTACHFN(phy_ac_padroop_nvram_populate)(phy_info_t *pi, phy_ac_padroop_band_t *padroop)
{
	uint8 num_cores, core, exp_idx, tx_idx, num_tx_idx, temp;
	uint8 sb_srom_idx;	/* sb_srom_idx for indexing the subbands in SROM in all bands */
	uint8 sb_idx;		/* sb_idx for indexing the subbands in the current band */
	uint8 subband_index_tmp, num_all_subband = 0;
	bool is_srom_var_ready = TRUE; /* true if SROM variables are ready for 6711/6716 */

	char nvram_variable_name[64];
	uint8 band = padroop->band;

	sprintf(nvram_variable_name, rstr_pa_droop_en, band);
	if (IS_WIFI8(pi->pubpi->phy_rev)) {
		if (ISSIM_ENAB(pi->sh->sih)) {
			padroop->pa_droop_en = 1;
		} else {
			padroop->pa_droop_en = PHY_GETINTVAR_DEFAULT_SLICE(pi,
				nvram_variable_name, 0);
		}
	} else if (ACMAJORREV_137(pi->pubpi->phy_rev)) {
	//6711 has no nvram, also padroop params are not defined before srom19. Use hard-coding
		if (!PHY_IPA(pi)) {
			padroop->pa_droop_en = 0;
		} else {
			if (SROMREV(pi->sh->sromrev) < 20) {
				/* No PA droop enabling params before SROM20 */
				padroop->pa_droop_en = 1;
			} else {
				padroop->pa_droop_en = PHY_GETINTVAR_DEFAULT_SLICE(pi,
					nvram_variable_name, 0);
			}
		}
	} else if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
		if (SROMREV(pi->sh->sromrev) < 20) {
			/* No PA droop enabling params before SROM20 */
			padroop->pa_droop_en = 1;
		} else {
			padroop->pa_droop_en = PHY_GETINTVAR_DEFAULT_SLICE(pi,
				nvram_variable_name, 0);
		}
	} else if (ACMAJORREV_135(pi->pubpi->phy_rev) ||
		ACMAJORREV_134_136_138(pi->pubpi->phy_rev)) {
		padroop->pa_droop_en = PHY_GETINTVAR_DEFAULT_SLICE(pi,
			nvram_variable_name, 0);
	} else {
		/* Turn off PA droop compensation for ACMAJORREV other than 133~138 */
		padroop->pa_droop_en = 0;
		if (PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0) == 1) {
			PHY_ERROR(("wl%d: %s: PA droop compensation disabled for this ACMAJORREV, "
				"revise the driver to turn it on\n", pi->sh->unit, __FUNCTION__));
		}
	}

	/* If PA droop is hardcoded or from NVRAM, then maintain original status here
	** Since it can be dynamically disabled
	*/
	padroop->pa_droopcap_en = padroop->pa_droop_en;

	padroop->padroop_dis_ovrd = FALSE;

	/* set default low and high temperature thresholds */
	padroop->low_temp_thrd  = PADROOP_LOW_TEMPERATURE_THRESHOLD;
	padroop->high_temp_thrd = PADROOP_HIGH_TEMPERATURE_THRESHOLD;
	padroop->last_temp_idx = PADROOP_ROOM_TEMPERATURE;

	/* To save memory don't do any memory allocations, if droop is off */
	if (padroop->pa_droop_en == 0) {
		return BCME_OK;
	}

	/* Determine size of data structure, starting with cores */
	num_cores = PHYCORENUM(pi->pubpi->phy_corenum);
	padroop->num_cores = num_cores;

	/* Recover the number of number of TX indices */

	FOREACH_CORE(pi, core) {

		/* Ensure that array access is not out of bounds */
		ASSERT(core < PHY_CORE_MAX);
		sprintf(nvram_variable_name, rstr_pa_droop_num_tx_idx,
			band, core);
		if (ACMAJORREV_133_137(pi->pubpi->phy_rev)) {
			padroop->pa_droop_num_tx_idx[core] = 1;
		} else if (IS_WIFI8(pi->pubpi->phy_rev)) {
			padroop->pa_droop_num_tx_idx[core] =
				(uint8) PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 1);
		} else {
			padroop->pa_droop_num_tx_idx[core] =
				(uint8) PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0xFF);
		}
		if (padroop->pa_droop_num_tx_idx[core] == 0 ||
				padroop->pa_droop_num_tx_idx[core] > PADROOP_MAX_NUM_TXIDX) {
			PHY_ERROR(("wl%d: %s: param  "STR_PA_DROOP_NUM_TX_IDX
				" = %d,but should be non-zero and < %d\n",
				pi->sh->unit, __FUNCTION__, band, core,
				padroop->pa_droop_num_tx_idx[core], PADROOP_MAX_NUM_TXIDX));
			goto config_error;
		}

		sprintf(nvram_variable_name, rstr_pa_droop_tx_idx_start,
			band, core);
		if (ACMAJORREV_133_137(pi->pubpi->phy_rev)) {
			padroop->pa_droop_tx_idx_start[core] = 1;
		} else if (IS_WIFI8(pi->pubpi->phy_rev)) {
			padroop->pa_droop_tx_idx_start[core] =
				(uint8) PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 1);
		} else {
			padroop->pa_droop_tx_idx_start[core] =
				(uint8) PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0xFF);
		}
		if (padroop->pa_droop_tx_idx_start[core] == 0xFF) {
			PHY_ERROR(("wl%d: %s: param "STR_PA_DROOP_TX_IDX_START" not defined\n",
				pi->sh->unit, __FUNCTION__, band, core));
			goto config_error;
		}

		sprintf(nvram_variable_name, rstr_pa_droop_tx_idx_step,
			band, core);
		if (ACMAJORREV_133_137(pi->pubpi->phy_rev)) {
			padroop->pa_droop_tx_idx_step[core] = 0;
		} else if (IS_WIFI8(pi->pubpi->phy_rev)) {
			padroop->pa_droop_tx_idx_step[core] =
				(uint8) PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0);
		} else {
			padroop->pa_droop_tx_idx_step[core] =
				(uint8) PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0xFF);
		}
		if (padroop->pa_droop_tx_idx_step[core] == 0xFF) {
			PHY_ERROR(("wl%d: %s: param "STR_PA_DROOP_TX_IDX_STEP" not defined\n",
				pi->sh->unit, __FUNCTION__, band, core));
			goto config_error;
		}
	}

	/*
	 * Check if SROM/NVRAM per-subband coefficients is enabled
	 */
	if (ACMAJORREV_133_137(pi->pubpi->phy_rev) && SROMREV(pi->sh->sromrev) < 20) {
		/* No per-subband PA droop comp variables before SROM20 */
		is_srom_var_ready = FALSE;
		padroop->is_per_subband_cfg = FALSE;
		padroop->is_per_core_slot = FALSE;
		padroop->num_subband = 0;
	} else {
		/* Get number of subbands in all bands */
		sprintf(nvram_variable_name, rstr_pa_droop_num_subband);
		if (ACMAJORREV_133_137(pi->pubpi->phy_rev)) {
		/* REF boards with SROM (like 6726 and 6711) uses 0x1F as default value */
		num_all_subband = PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 31);
		} else {
		/* REF boards with NVRAM (like 6766 and other SOC chips) uses 0 as default value */
		/* align all wifi8 chips to use 0 by default if that is not defined in NVRAM/SROM */
		num_all_subband = PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0);
		}

		if ((ACMAJORREV_133_137(pi->pubpi->phy_rev) ||
			IS_WIFI8(pi->pubpi->phy_rev)) &&
			(num_all_subband == 31 || num_all_subband == 0)) {
			/* When 5-bit num_subband is 31, legacy SROM is being used,
			 * i.e., per-subband SROM variables are not ready yet
			 */
			is_srom_var_ready = FALSE;
			padroop->is_per_subband_cfg = FALSE;
			padroop->is_per_core_slot = FALSE;
			padroop->num_subband = 0;
		} else {
			sprintf(nvram_variable_name, rstr_pa_droop_is_per_core_slot);
			padroop->is_per_core_slot = PHY_GETINTVAR_DEFAULT_SLICE(pi,
				nvram_variable_name, 0);

			if (ACMAJORREV_133_137(pi->pubpi->phy_rev)) {
				/* Maximum 9 subbands in SROM in all bands */
				ASSERT(num_all_subband <= PADROOP_MAX_NUM_SUBBAND_SROM);
			} else if (IS_WIFI8(pi->pubpi->phy_rev)) {
				/* For NVRAM, it can define pa_droop_max_num_subband in NVRAM */
				sprintf(nvram_variable_name, rstr_pa_droop_max_num_subband);
				/* decide the maximum number of subbands for
				 * either legacy 4-core slot or new per-core slot
				 */
				if (!padroop->is_per_core_slot) {
					ASSERT(num_all_subband <= (uint8)
					PHY_GETINTVAR_DEFAULT_SLICE(pi,	nvram_variable_name,
					PADROOP_MAX_NUM_SUBBAND_SROM));
				} else {
					ASSERT(num_all_subband <= (uint8)
					PHY_GETINTVAR_DEFAULT_SLICE(pi,	nvram_variable_name,
					PADROOP_MAX_NUM_SUBBAND_SROM_PERCORE));
				}
			}

			padroop->is_per_subband_cfg = (num_all_subband > 0);

			/* Get number of subbands within the current band */
			padroop->num_subband = 0;
			if (!padroop->is_per_core_slot) {
				sprintf(nvram_variable_name, rstr_pa_droop_subband_idx);
			} else {
				sprintf(nvram_variable_name, rstr_pa_droop_subband_idx_percore);
			}
			for (sb_srom_idx = 0; sb_srom_idx < num_all_subband; sb_srom_idx ++) {
				subband_index_tmp = (uint8) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, sb_srom_idx, 0xFF);
				if (phy_ac_padroop_is_band_match(padroop->band,
						subband_index_tmp)) {
					padroop->num_subband += 1;
				}
			}
		}
	}

	FOREACH_CORE(pi, core) {

		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			for (exp_idx = 0; exp_idx < PADROOP_NUM_STAGES; exp_idx ++) {
				sprintf(nvram_variable_name, rstr_pa_droop_freq,
					exp_idx+1, band, core);
				if (ACMAJORREV_133_137(pi->pubpi->phy_rev) ||
						padroop->is_per_subband_cfg) {
					/* Non-zero PA droop coefficients will be set later
					 * in phy_ac_padroop_setup based on channel and FEM ID
					 */
					padroop->pa_droop_freq[core][tx_idx][exp_idx] = 0;
				} else if (IS_WIFI8(pi->pubpi->phy_rev)) {
					padroop->pa_droop_freq[core][tx_idx][exp_idx] =
						(uint16) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, tx_idx, 0);
				} else {
					padroop->pa_droop_freq[core][tx_idx][exp_idx] =
						(uint16) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, tx_idx, 0xFFFF);
				}
				if (padroop->pa_droop_freq[core][tx_idx][exp_idx] == 0xFFFF) {
					PHY_ERROR(("wl%d: %s: param "STR_PA_DROOP_FREQ
						" for idx %d not defined\n",
						pi->sh->unit, __FUNCTION__,
						exp_idx+1, band, core, tx_idx));
					goto config_error;
				}
				sprintf(nvram_variable_name, rstr_pa_droop_gain,
					exp_idx+1, band, core);
				if (ACMAJORREV_133_137(pi->pubpi->phy_rev) ||
						padroop->is_per_subband_cfg) {
					/* Non-zero PA droop coefficients will be set later
					 * in phy_ac_padroop_setup based on channel and FEM ID
					 */
					padroop->pa_droop_gain[core][tx_idx][exp_idx] = 0;
				} else if (IS_WIFI8(pi->pubpi->phy_rev)) {
					padroop->pa_droop_gain[core][tx_idx][exp_idx] =
						(uint16) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, tx_idx, 0);
				} else {
					padroop->pa_droop_gain[core][tx_idx][exp_idx] =
						(uint16) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, tx_idx, 0xFFFF);
				}
				if (padroop->pa_droop_gain[core][tx_idx][exp_idx] == 0xFFFF) {
					PHY_ERROR(("wl%d: %s: param "STR_PA_DROOP_GAIN
						" for idx %d not defined\n",
						pi->sh->unit, __FUNCTION__,
						exp_idx+1, band, core, tx_idx));
					goto config_error;
				}
			}
		}
	}

	/*
	 * New SROM/NVRAM variables for per-subband coefficients
	 */

	if (padroop->num_subband > 0) {
		if ((padroop->pa_droop_pa_mode = phy_malloc(pi,
			padroop->num_subband * sizeof(uint8))) == NULL) {
			PHY_ERROR(("wl%d: %s: pa_mode-param phy_malloc failed\n",
				pi->sh->unit, __FUNCTION__));
			return BCME_NOMEM;
		}
		if ((padroop->pa_droop_subband_idx = phy_malloc(pi,
			padroop->num_subband * sizeof(uint8))) == NULL) {
			PHY_ERROR(("wl%d: %s: subband_idx-param phy_malloc failed\n",
				pi->sh->unit, __FUNCTION__));
			return BCME_NOMEM;
		}

		if ((padroop->pa_droop_core_idx = phy_malloc(pi,
			padroop->num_subband * sizeof(uint8))) == NULL) {
			PHY_ERROR(("wl%d: %s: core_idx-param phy_malloc failed\n",
				pi->sh->unit, __FUNCTION__));
			return BCME_NOMEM;
		}
		if ((padroop->pa_droop_temp_idx = phy_malloc(pi,
			padroop->num_subband * sizeof(uint8))) == NULL) {
			PHY_ERROR(("wl%d: %s: temp_idx-param phy_malloc failed\n",
				pi->sh->unit, __FUNCTION__));
			return BCME_NOMEM;
		}

		if ((padroop->pa_droop_subband_freq = phy_malloc(pi,
			padroop->num_subband * sizeof(uint16 **))) == NULL) {
			PHY_ERROR(("wl%d: %s: subband_freq-param phy_malloc failed\n",
				pi->sh->unit, __FUNCTION__));
			return BCME_NOMEM;
		}
		if ((padroop->pa_droop_subband_gain = phy_malloc(pi,
			padroop->num_subband * sizeof(uint16 **))) == NULL) {
			PHY_ERROR(("wl%d: %s: subband_gain-param phy_malloc failed\n",
				pi->sh->unit, __FUNCTION__));
			return BCME_NOMEM;
		}

		/* thresholds for low and high temperature coefficients */
		if (padroop->is_per_core_slot) {
			sprintf(nvram_variable_name, rstr_pa_droop_low_temp_thrd);
			padroop->low_temp_thrd = PHY_GETINTVAR_DEFAULT_SLICE(pi,
					nvram_variable_name, PADROOP_LOW_TEMPERATURE_THRESHOLD);
			sprintf(nvram_variable_name, rstr_pa_droop_high_temp_thrd);
			padroop->high_temp_thrd = PHY_GETINTVAR_DEFAULT_SLICE(pi,
					nvram_variable_name, PADROOP_HIGH_TEMPERATURE_THRESHOLD);
		}

		for (sb_idx = -1, sb_srom_idx = 0; sb_srom_idx < num_all_subband; sb_srom_idx ++) {
			/* subband_idx */
			if (!padroop->is_per_core_slot) {
				sprintf(nvram_variable_name, rstr_pa_droop_subband_idx);
			} else {
				sprintf(nvram_variable_name, rstr_pa_droop_subband_idx_percore);
			}
			subband_index_tmp = (uint8) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
					nvram_variable_name, sb_srom_idx, 0xFF);
			if (subband_index_tmp == 0xFF) {
				if (!padroop->is_per_core_slot) {
					PHY_ERROR(("wl%d: %s: param "
						STR_PA_DROOP_SUBBAND_IDX" not defined\n",
						pi->sh->unit, __FUNCTION__));
				} else {
					PHY_ERROR(("wl%d: %s: param "
						STR_PA_DROOP_SUBBAND_IDX_PERCORE" not defined\n",
						pi->sh->unit, __FUNCTION__));
				}
				goto config_error;
			}
			if (phy_ac_padroop_is_band_match(padroop->band,	subband_index_tmp)) {
				/* The subband is in the current band */
				sb_idx += 1;
				padroop->pa_droop_subband_idx[sb_idx] = subband_index_tmp;
			} else {
				/* The subband is not in the current band */
				continue;
			}

			/* pa_mode */
			if (!padroop->is_per_core_slot) {
				sprintf(nvram_variable_name, rstr_pa_droop_pa_mode);
			} else {
				sprintf(nvram_variable_name, rstr_pa_droop_pa_mode_percore);
			}
			padroop->pa_droop_pa_mode[sb_idx] =
				(uint8) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
					nvram_variable_name, sb_srom_idx, 0xFF);
			if (padroop->pa_droop_pa_mode[sb_idx] == 0xFF) {
				if (!padroop->is_per_core_slot) {
					PHY_ERROR(("wl%d: %s: param "
						STR_PA_DROOP_PA_MODE" not defined\n",
						pi->sh->unit, __FUNCTION__));
				} else {
					PHY_ERROR(("wl%d: %s: param "
						STR_PA_DROOP_PA_MODE_PERCORE" not defined\n",
						pi->sh->unit, __FUNCTION__));
				}
				goto config_error;
			}

			if (!padroop->is_per_core_slot) {
				padroop->pa_droop_core_idx[sb_idx] = PADROOP_ALL_CORES;
				padroop->pa_droop_temp_idx[sb_idx] = PADROOP_ALL_TEMPERATURE;
			} else {
				/* core_idx */
				sprintf(nvram_variable_name, rstr_pa_droop_core_idx);
				padroop->pa_droop_core_idx[sb_idx] =
					(uint8) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, sb_srom_idx, 0xFF);
				if (padroop->pa_droop_core_idx[sb_idx] == 0xFF) {
					PHY_ERROR(("wl%d: %s: param "
						STR_PA_DROOP_CORE_IDX" not defined\n",
						pi->sh->unit, __FUNCTION__));
					goto config_error;
				}

				/* temp_idx */
				sprintf(nvram_variable_name, rstr_pa_droop_temp_idx);
				padroop->pa_droop_temp_idx[sb_idx] =
					(uint8) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, sb_srom_idx, 0xFF);
				if (padroop->pa_droop_temp_idx[sb_idx] == 0xFF) {
					PHY_ERROR(("wl%d: %s: param "
						STR_PA_DROOP_TEMP_IDX" not defined\n",
						pi->sh->unit, __FUNCTION__));
					goto config_error;
				}
			}

			if ((padroop->pa_droop_subband_freq[sb_idx] = phy_malloc(pi,
				num_cores * sizeof(uint16 *))) == NULL) {
				PHY_ERROR(("wl%d: %s: subband_freq per subband phy_malloc failed\n",
					pi->sh->unit, __FUNCTION__));
				return BCME_NOMEM;
			}
			if ((padroop->pa_droop_subband_gain[sb_idx] = phy_malloc(pi,
				num_cores * sizeof(uint16 *))) == NULL) {
				PHY_ERROR(("wl%d: %s: subband_gain per subband phy_malloc failed\n",
					pi->sh->unit, __FUNCTION__));
				return BCME_NOMEM;
			}

			FOREACH_CORE(pi, core) {

				/* subband_freq and subband_gain */
				if ((padroop->pa_droop_subband_freq[sb_idx][core] = phy_malloc(pi,
					PADROOP_NUM_STAGES * sizeof(uint16))) == NULL) {
					PHY_ERROR(("wl%d: %s: subband_freq per core"
						" per core phy_malloc failed\n",
						pi->sh->unit, __FUNCTION__));
					return BCME_NOMEM;
				}
				if ((padroop->pa_droop_subband_gain[sb_idx][core] = phy_malloc(pi,
					PADROOP_NUM_STAGES * sizeof(uint16))) == NULL) {
					PHY_ERROR(("wl%d: %s: subband_gain per core"
						" per core phy_malloc failed\n",
						pi->sh->unit, __FUNCTION__));
					return BCME_NOMEM;
				}

				for (exp_idx = 0; exp_idx < PADROOP_NUM_STAGES; exp_idx ++) {
					/* subband_freq */
					if (!padroop->is_per_core_slot) {
						sprintf(nvram_variable_name,
							rstr_pa_droop_subband_freq,
							exp_idx+1, core);
					} else {
						sprintf(nvram_variable_name,
							rstr_pa_droop_subband_freq_percore,
							exp_idx+1);
					}
					padroop->pa_droop_subband_freq[sb_idx][core][exp_idx] =
						(uint16) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, sb_srom_idx, 0xFFFF);
					if (padroop->pa_droop_subband_freq[sb_idx][core][exp_idx]
							 == 0xFFFF) {
						if (!padroop->is_per_core_slot) {
							PHY_ERROR(("wl%d: %s: param "
								STR_PA_DROOP_SUBBAND_FREQ
								" not defined\n",
								pi->sh->unit, __FUNCTION__,
								exp_idx+1, core));
						} else {
							PHY_ERROR(("wl%d: %s: param "
								STR_PA_DROOP_SUBBAND_FREQ_PERCORE
								" not defined\n",
								pi->sh->unit, __FUNCTION__,
								exp_idx+1));
						}
						goto config_error;
					}

					/* subband_gain */
					if (!padroop->is_per_core_slot) {
						sprintf(nvram_variable_name,
							rstr_pa_droop_subband_gain,
							exp_idx+1, core);
					} else {
						sprintf(nvram_variable_name,
							rstr_pa_droop_subband_gain_percore,
							exp_idx+1);
					}
					padroop->pa_droop_subband_gain[sb_idx][core][exp_idx] =
						(uint16) PHY_GETINTVAR_ARRAY_DEFAULT_SLICE(pi,
						nvram_variable_name, sb_srom_idx, 0xFFFF);
					if (padroop->pa_droop_subband_gain[sb_idx][core][exp_idx]
							 == 0xFFFF) {
						if (!padroop->is_per_core_slot) {
							PHY_ERROR(("wl%d: %s: param "
								STR_PA_DROOP_SUBBAND_GAIN
								" not defined\n",
								pi->sh->unit, __FUNCTION__,
								exp_idx+1, core));
						} else {
							PHY_ERROR(("wl%d: %s: param "
								STR_PA_DROOP_SUBBAND_GAIN_PERCORE
								" not defined\n",
								pi->sh->unit, __FUNCTION__,
								exp_idx+1));
						}
						goto config_error;
					}
				} /* exp_idx */
			} /* core */
		} /* sb_srom_idx */
	} /* if (padroop->is_per_subband_cfg) */

	sprintf(nvram_variable_name, rstr_pa_droop_minimum_mcs, band);
	if (ACMAJORREV_133_137_139(pi->pubpi->phy_rev) && !is_srom_var_ready) {
		padroop-> pa_droop_minimum_mcs = 0;
	} else {
		padroop->pa_droop_minimum_mcs =
			(uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0xFF);
	}
	if (padroop->pa_droop_minimum_mcs > 15) {
		PHY_ERROR(("wl%d: %s: param "STR_PA_DROOP_MINIMUM_MAC" = %d, but should be < 15\n",
			pi->sh->unit, __FUNCTION__, band,
			padroop->pa_droop_minimum_mcs));
		goto config_error;
	}

	sprintf(nvram_variable_name, rstr_pa_droop_standard_bypass, band);
	if (ACMAJORREV_133_137_139(pi->pubpi->phy_rev) && !is_srom_var_ready) {
		padroop-> pa_droop_standard_bypass = 0;
	} else {
		padroop->pa_droop_standard_bypass =
			(uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0xFF);
	}
	if (padroop->pa_droop_standard_bypass > 127) {
		PHY_ERROR(("wl%d: %s: param "STR_PA_DROOP_STD_BYPASS
			" should be <= 127 but is:%d \n",
			pi->sh->unit, __FUNCTION__, band,
			padroop->pa_droop_standard_bypass));
		goto config_error;
	}

	sprintf(nvram_variable_name, rstr_pa_droop_sounding_bypass, band);

	if (ACMAJORREV_133_137(pi->pubpi->phy_rev) && !is_srom_var_ready) {
		temp = 1;
	} else if (IS_WIFI8(pi->pubpi->phy_rev)) {
		temp = (uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 1);
	} else {
		temp = (uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, nvram_variable_name, 0xFF);
	}
	if (temp > 1) {
		PHY_ERROR(("wl%d: %s: param "STR_PA_DROOP_SOUNDING_BYPASS
			" should be 0 or 1 but is:%d \n",
			pi->sh->unit, __FUNCTION__, band, temp));
		goto config_error;
	}
	padroop->pa_droop_sounding_bypass = (bool) temp;

	return BCME_OK;

config_error:
	padroop->pa_droop_en = 0;
	padroop->pa_droopcap_en = 0;
	PHY_ERROR(("wl%d: %s: Disabled PA Droop for band:%d\n",
			pi->sh->unit, __FUNCTION__, padroop->band));
	return BCME_OK;
}

void phy_ac_padroop_setup(phy_info_t *pi)
{
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	phy_ac_padroop_band_t *padroop = NULL;
	uint8 num_tx_idx, core, tx_idx, tx_idx_step, tx_idx_start, stall_val;
	bool suspend;

	if (SROMREV(pi->sh->sromrev) <= 18) return;

	if (info == NULL) return;

	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	if (!padroop->pa_droopcap_en) return;

	if (padroop->padroop_dis_ovrd) {
		/* Force to disable PA droop compensation */
		phy_ac_padroop_config_disable(pi, info->padroop2g);
		phy_ac_padroop_config_disable(pi, info->padroop5g);
		phy_ac_padroop_config_disable(pi, info->padroop6g);
	} else {
		/* Set PA droop enabling and coefficients based on FEM ID, channel, etc */
		if (padroop->is_per_subband_cfg) {
			/* SROM/NVRAM based per-subband PA droop comp configurations */
			phy_ac_padroop_subband_config(pi);
		} else if (ACMAJORREV_133(pi->pubpi->phy_rev)) {
			phy_ac_padroop_config_majrev133(pi);
		} else if (ACMAJORREV_134_138(pi->pubpi->phy_rev)) {
			phy_ac_padroop_config_majrev134(pi);
		} else if (ACMAJORREV_135(pi->pubpi->phy_rev)) {
			phy_ac_padroop_config_majrev135(pi);
		} else if (ACMAJORREV_136(pi->pubpi->phy_rev)) {
			/* PA droop comp params from NVRAM and no hard coding for ACMAJORREV 136 */
		} else if (ACMAJORREV_137(pi->pubpi->phy_rev)) {
			phy_ac_padroop_config_majrev137(pi);
		} else if (ACMAJORREV_139(pi->pubpi->phy_rev)) {
			phy_ac_padroop_config_majrev139(pi);
		} else if (IS_COMPACTRF(pi->pubpi->phy_rev)) {
			/* also covers 6712A0 (147/148), which reuses this compact-RF config */
			phy_ac_padroop_config_6719_compactRF(pi);
		} else if (IS_6719(pi) && IS_CLASSICRF(pi->pubpi->phy_rev)) {
			phy_ac_padroop_config_6719_classicRF(pi);
		} else if (IS_6776(pi)) {
			phy_ac_padroop_config_6776(pi);
		} else if (ACMAJORREV_145_146(pi->pubpi->phy_rev)) {
			phy_ac_padroop_config_6775(pi);
		} else {
			/* PA droop comp config for future new ACMAJORREV to be added here */
			PHY_TRACE(("wl%d: %s PA droop compensation is forced to be DISABLED"
					" due to missing config \n", pi->sh->unit, __FUNCTION__));
			return;
		}
	}

	PHY_TRACE(("wl%d: %s PA droop compensation is updated \n",
			pi->sh->unit, __FUNCTION__));

	suspend = !(R_REG(pi->sh->osh, D11_MACCONTROL(pi)) & MCTL_EN_MAC);
	if (!suspend) {
		wlapi_bmac_suspend_mac_and_wait(pi->sh->physhim,
			MAC_SUSPEND_RSN_PHY_PADROOP_CONFIG);
	}
	stall_val = READ_PHYREGFLD(pi, RxFeCtrl1, disable_stalls);
	ACPHY_DISABLE_STALL(pi);

	/* Non-core specific droop registers */

	MOD_PHYREG(pi, PA_droop_control_group0,
			pa_droop_comp_en, padroop->pa_droop_en);

	/* Lowest MCS for which PA droop will be active (mcs 14, 15, DCM are all MCS 0) */

	MOD_PHYREG(pi, PA_droop_control_group0,
			pa_droop_comp_minimum_mcs, padroop->pa_droop_minimum_mcs);

	/* Bypass sounding */

	MOD_PHYREG(pi, PA_droop_control_group0,
			pa_droop_comp_sounding_bypass, padroop->pa_droop_sounding_bypass);

	/* bypass standards */

	MOD_PHYREG(pi, PA_droop_control_group0,
			pa_droop_comp_standard_bypass, padroop->pa_droop_standard_bypass);

	/* PA droop memory can be messed up during initialization and cause bimodal EVM issues.
	 * Force a reset to resolve it.
	 */
	MOD_PHYREG(pi, PA_droop_control_misc, pa_droop_init_ovr_reset, 1);

	/* disable overrides - hardcoded debug register */

	MOD_PHYREG(pi, PA_droop_control_group0,
			pa_droop_comp_droop_init_ovr_en, 0);

	/* chip mode (as opposed to DV mode) - hardcoded */

	MOD_PHYREG(pi, PA_droop_control_misc, pa_droop_chip_dv_en, 1);

	/* Set iPA or ePA mode */

	MOD_PHYREG(pi, PA_droop_control_misc,
			pa_droop_int_papu_sel, PHY_IPA(pi));

	/* Write the droop gain/frequency model */

	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];
		tx_idx_start = padroop->pa_droop_tx_idx_start[core];
		tx_idx_step = padroop->pa_droop_tx_idx_step[core];

		/* Program TX index related registers */

		MOD_PHYREGCE(pi, tx_index_group0,
				core, pa_droop_comp_num_txindex, num_tx_idx);
		MOD_PHYREGCE(pi, tx_index_group0,
				core, pa_droop_comp_txindex_step, tx_idx_step);
		MOD_PHYREGCE(pi, tx_index_group1,
				core, pa_droop_comp_txindex_start_core, tx_idx_start);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			PHY_TRACE(("wl%d: %s PA Droop exp 0, idx %d, gain %d, freq %d\n",
				pi->sh->unit, __FUNCTION__,
				tx_idx, padroop->pa_droop_gain[core][tx_idx][0],
				padroop->pa_droop_freq[core][tx_idx][0]));
			PHY_TRACE(("wl%d: %s PA Droop exp 1, idx %d, gain %d, freq %d\n",
				pi->sh->unit, __FUNCTION__,
				tx_idx, padroop->pa_droop_gain[core][tx_idx][1],
				padroop->pa_droop_freq[core][tx_idx][1]));
			if (tx_idx == 0) {
				WRITE_PHYREGCE(pi, comp_model_gain0_idx0_core,
					core, padroop->pa_droop_gain[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_gain1_idx0_core,
					core, padroop->pa_droop_gain[core][tx_idx][1]);
				WRITE_PHYREGCE(pi, comp_model_freq0_idx0_core,
					core, padroop->pa_droop_freq[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_freq1_idx0_core,
					core, padroop->pa_droop_freq[core][tx_idx][1]);
			} else if (tx_idx == 1) {
				WRITE_PHYREGCE(pi, comp_model_gain0_idx1_core,
					core, padroop->pa_droop_gain[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_gain1_idx1_core,
					core, padroop->pa_droop_gain[core][tx_idx][1]);
				WRITE_PHYREGCE(pi, comp_model_freq0_idx1_core,
					core, padroop->pa_droop_freq[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_freq1_idx1_core,
					core, padroop->pa_droop_freq[core][tx_idx][1]);
			} else if (tx_idx == 2) {
				WRITE_PHYREGCE(pi, comp_model_gain0_idx2_core,
					core, padroop->pa_droop_gain[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_gain1_idx2_core,
					core, padroop->pa_droop_gain[core][tx_idx][1]);
				WRITE_PHYREGCE(pi, comp_model_freq0_idx2_core,
					core, padroop->pa_droop_freq[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_freq1_idx2_core,
					core, padroop->pa_droop_freq[core][tx_idx][1]);
			} else if (tx_idx == 3) {
				WRITE_PHYREGCE(pi, comp_model_gain0_idx3_core,
					core, padroop->pa_droop_gain[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_gain1_idx3_core,
					core, padroop->pa_droop_gain[core][tx_idx][1]);
				WRITE_PHYREGCE(pi, comp_model_freq0_idx3_core,
					core, padroop->pa_droop_freq[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_freq1_idx3_core,
					core, padroop->pa_droop_freq[core][tx_idx][1]);
			} else if (tx_idx == 4) {
				WRITE_PHYREGCE(pi, comp_model_gain0_idx4_core,
					core, padroop->pa_droop_gain[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_gain1_idx4_core,
					core, padroop->pa_droop_gain[core][tx_idx][1]);
				WRITE_PHYREGCE(pi, comp_model_freq0_idx4_core,
					core, padroop->pa_droop_freq[core][tx_idx][0]);
				WRITE_PHYREGCE(pi, comp_model_freq1_idx4_core,
					core, padroop->pa_droop_freq[core][tx_idx][1]);
			} else {
				/* HW limit to 5 TX indices */
				ASSERT(0);
			}
		}
	}

	ACPHY_ENABLE_STALL(pi, stall_val);
	if (!suspend) {
		wlapi_enable_mac(pi->sh->physhim);
	}
	return;
}

/*
 * Subband indices for per-subband PA droop compensation configuration
 * 2G band
 *	Subband index 0 for whole 2G band
 * 5G band
 *	Subbands with 20/40/80/160M channels
 *		Subband index 1~5 for 5 subbands
 *		(LCH (36~50), LCH (52~64), MCH (100~118), MCH (120~144), and HCH (149~181))
 *		Subband index 22 for LCH (36~64)
 *		Subband index 23 for MCH (100~144)
 *	160M-channels
 *		Subband index 6~8 for 3 160M-channels (50/114/163)
 *		Subband index 25 for all 3 160M-channels
 *	Subband index 24 for whole 5G band
 * 6G band
 *	160M-subbands
 *		Subband index 9~15 for 7 160M-subbands (6G band0 ~ band6)
 *		Subband index 26 for all 7 160M-subbands
 *	320M-channels
 *		Subband index 16~21 for 6 320M-channels (31/63/95/127/159/191)
 *		Subband index 27 for first 3 320M-channels (31/63/95)
 *		Subband index 28 for second 3 320M-channels (127/159/191)
 *		Subband index 29 for all 6 320M-channels
 * Subband index 30 for whole 5G/6G band
 * Totally 31 subbands defined for subband indexing, with 22 individual subband indices (0~21)
 * and 9 group subband indices (22~30).
 */

bool phy_ac_padroop_is_band_match(uint8 band, uint8 subband_idx)
{
	bool is_band_match = FALSE;

	if (band == 2 && subband_idx == 0) {
		is_band_match = TRUE;
	} else if (band == 5 && ((subband_idx >= 1 && subband_idx <= 8) ||
		(subband_idx >= 22 && subband_idx <= 25) || subband_idx == 30)) {
		is_band_match = TRUE;
	} else if (band == 6 && ((subband_idx >= 9 && subband_idx <= 21) || subband_idx >= 26)) {
		is_band_match = TRUE;
	}

	return is_band_match;
}

bool phy_ac_padroop_is_subband_match(chanspec_t chanspec, uint8 subband_idx)
{
	bool is_subband_match = FALSE;

	uint16 ch_id = CHSPEC_CHANNEL(chanspec);

	if (CHSPEC_IS2G(chanspec)) {
		is_subband_match = (subband_idx == 0);
	} else if (CHSPEC_IS5G(chanspec)) {
		if (subband_idx == 1 && ch_id <= 50) {
			is_subband_match = TRUE;
		} else if (subband_idx == 2 && ch_id > 50 && ch_id <= 64) {
			is_subband_match = TRUE;
		} else if (subband_idx == 3 && ch_id > 64 && ch_id <= 118) {
			is_subband_match = TRUE;
		} else if (subband_idx == 4 && ch_id > 118 && ch_id <= 144) {
			is_subband_match = TRUE;
		} else if (subband_idx == 5 && ch_id > 144) {
			is_subband_match = TRUE;
		} else if (subband_idx == 6 && ch_id == 50) {
			is_subband_match = TRUE;
		} else if (subband_idx == 7 && ch_id == 114) {
			is_subband_match = TRUE;
		} else if (subband_idx == 8 && ch_id == 163) {
			is_subband_match = TRUE;
		} else if (subband_idx == 22 && ch_id <= 64) {
			is_subband_match = TRUE;
		} else if (subband_idx == 23 && ch_id > 64 && ch_id <= 144) {
			is_subband_match = TRUE;
		} else if (subband_idx == 25 && CHSPEC_IS160(chanspec)) {
			is_subband_match = TRUE;
		} else if (subband_idx == 24 || subband_idx == 30) {
			is_subband_match = TRUE;
		}
	} else {
		if (CHSPEC_IS320(chanspec)) {
			if (subband_idx == 16 && ch_id == 31) {
				is_subband_match = TRUE;
			} else if (subband_idx == 17 && ch_id == 63) {
				is_subband_match = TRUE;
			} else if (subband_idx == 18 && ch_id == 95) {
				is_subband_match = TRUE;
			} else if (subband_idx == 19 && ch_id == 127) {
				is_subband_match = TRUE;
			} else if (subband_idx == 20 && ch_id == 159) {
				is_subband_match = TRUE;
			} else if (subband_idx == 21 && ch_id == 191) {
				is_subband_match = TRUE;
			} else if (subband_idx == 27 && ch_id <= 95) {
				is_subband_match = TRUE;
			} else if (subband_idx == 28 && ch_id >= 127) {
				is_subband_match = TRUE;
			} else if (subband_idx == 29 || subband_idx == 30) {
				is_subband_match = TRUE;
			}
		} else {
			if (subband_idx == 9 && ch_id <= 29) {
				is_subband_match = TRUE;
			} else if (subband_idx == 10 && ch_id > 29 && ch_id <= 61) {
				is_subband_match = TRUE;
			} else if (subband_idx == 11 && ch_id > 61 && ch_id <= 93) {
				is_subband_match = TRUE;
			} else if (subband_idx == 12 && ch_id > 93 && ch_id <= 125) {
				is_subband_match = TRUE;
			} else if (subband_idx == 13 && ch_id > 125 && ch_id <= 157) {
				is_subband_match = TRUE;
			} else if (subband_idx == 14 && ch_id > 157 && ch_id <= 189) {
				is_subband_match = TRUE;
			} else if (subband_idx == 15 && ch_id > 189) {
				is_subband_match = TRUE;
			} else if (subband_idx == 26 || subband_idx == 30) {
				is_subband_match = TRUE;
			}
		}
	}

	return is_subband_match;
}

void phy_ac_padroop_subband_config(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx, sb_idx;
	uint16 g0, f0, g1, f1;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;

	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	/* For WiFi-7, PA droop compensation is turned on for WSD HP FiFEM7 only */
	bool is_wsd_hp_fifem7 = phy_ac_padroop_is_wsd_hp_fifem7(pi);

	/* get the temperature index to decide PA droop coefficients for 6G 320M channels */
	uint8 curr_temp_idx = phy_ac_padroop_get_curr_temp_idx(pi, padroop);
	/* store the temp index to monitor temperature change for droop coefficients updating */
	padroop->last_temp_idx = curr_temp_idx;

	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		/* Get the per-subband coefficients first */
		/* Turn off PA droop comp by default */
		g0 = 0;
		f0 = 0;
		g1 = 0;
		f1 = 0;
		padroop->pa_droop_en = 0;
		/* Turn on PA droop comp if a subband index matches channel ID
		 * For 5G and 6G bands, SROM/NVRAM (subband) based PA droop comp is on for
		 * WSD HP FiFEM7 or WiFi-8. So SROM/NVRAM need to be properly programmed so that
		 * either PA droop comp is turned off or desired droop coefficients are filled out.
		 */
		if (CHSPEC_IS2G(pi->radio_chanspec) || is_wsd_hp_fifem7 ||
				IS_WIFI8(pi->pubpi->phy_rev)) {
			for (sb_idx = 0; sb_idx < padroop->num_subband; sb_idx ++) {
				/* Subbands on the bottom of the array have higher priority,
				 * so when there are multiple subbands matching the channel ID,
				 * the last subband configuration is applied.
				 * Core and temperature indices have to be matched as well
				 * Core index of 7 indicates the coefficients apply to all cores
				 * Temperature index of 3 indicates the coefficients apply to
				 * all temperature.
				 */
				uint8 sel_core_idx = padroop->pa_droop_core_idx[sb_idx];
				uint8 sel_temp_idx = padroop->pa_droop_temp_idx[sb_idx];
				if (phy_ac_padroop_is_subband_match(pi->radio_chanspec,
					padroop->pa_droop_subband_idx[sb_idx]) == TRUE &&
					(sel_core_idx == PADROOP_ALL_CORES ||
					sel_core_idx == core) &&
					(sel_temp_idx == PADROOP_ALL_TEMPERATURE ||
					sel_temp_idx == curr_temp_idx)) {
					padroop->pa_droop_en = 1;
					/* frequency register is of 16 bits, with 4-bit exponent
					 * (MSB) and 12-bit mantissa (LSB). In SROM, the mantissa
					 * bitwidth is reduced to 8 bits, assuming the 4 LSB's
					 * being all zeros. So the frequency in SROM needs to be
					 * multiplied by 16 to conver to original 16-bit format.
					 * For consistency, NVRAM configuration of the frequency
					 * also uses reduced 8-bit mantissa.
					 */
					g0 = padroop->pa_droop_subband_gain[sb_idx][core][0];
					f0 = padroop->pa_droop_subband_freq[sb_idx][core][0]*16;
					g1 = padroop->pa_droop_subband_gain[sb_idx][core][1];
					f1 = padroop->pa_droop_subband_freq[sb_idx][core][1]*16;
				}
			}
		}

		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			padroop->pa_droop_gain[core][tx_idx][0] = g0;
			padroop->pa_droop_freq[core][tx_idx][0] = f0;
			padroop->pa_droop_gain[core][tx_idx][1] = g1;
			padroop->pa_droop_freq[core][tx_idx][1] = f1;
		}
	}

	return;
}

bool phy_ac_padroop_is_wsd_hp_fifem7(phy_info_t *pi)
{
	bool is_wsd_hp_fifem7 = FALSE;
	rfem_srom_info_t *rfem_srom = pi->sromi->rfem_srom;
	uint8 pa_type  = rfem_srom->pa_type;

	if (rfem_srom->ver == RFEM7) {
		if (CHSPEC_IS5G(pi->radio_chanspec) && (pi->sromi->fem_id[1] == 1)) {
			/* PA type 6 and 10 for WSD A4A HP DAC v4.1 (5G) */
			is_wsd_hp_fifem7 = (pa_type == 6) || (pa_type == 10);
		} else if (CHSPEC_IS6G(pi->radio_chanspec) && (pi->sromi->fem_id[2] == 1)) {
			/* PA type 4 and  8 for WSD A3A HP DAC v3.3 (6G) */
			is_wsd_hp_fifem7 = (pa_type == 4) || (pa_type == 8);
		}
	}

	return is_wsd_hp_fifem7;
}

bool phy_ac_padroop_is_wsd_hp_fifem8_A1A(phy_info_t *pi)
{
	bool is_wsd_hp_fifem8_A1A = FALSE;
	rfem_srom_info_t *rfem_srom = pi->sromi->rfem_srom;
	uint8 pa_type  = rfem_srom->pa_type;

	if (rfem_srom->ver == RFEM8) {
		if (CHSPEC_IS5G(pi->radio_chanspec) && (pi->sromi->fem_id[1] == 1)) {
			/* PA type 0 for WSD HP FiFEM8 5G A1A W850 */
			is_wsd_hp_fifem8_A1A = (pa_type == 0);
		} else if (CHSPEC_IS6G(pi->radio_chanspec) && (pi->sromi->fem_id[2] == 1)) {
			/* PA type 0 for WSD HP FiFEM8 6G A1A W860 */
			is_wsd_hp_fifem8_A1A = (pa_type == 0);
		}
	}

	return is_wsd_hp_fifem8_A1A;
}

void phy_ac_padroop_config_majrev133(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	rfem_srom_info_t *rfem_srom = pi->sromi->rfem_srom;
	uint16 rfem_boardrev = rfem_srom->boardrev;

	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	uint16 ch_id = CHSPEC_CHANNEL(pi->radio_chanspec);

	/* PA type 4 and  8 for WSD A3A HP DAC v3.3 (6G) */
	/* PA type 6 and 10 for WSD A4A HP DAC v4.1 (5G) */
	/* PA droop compensation is turned on for WSD HP FEM only */
	bool is_wsd_hp_fem = (rfem_srom->pa_type == 4) || (rfem_srom->pa_type == 6) ||
			(rfem_srom->pa_type == 8) || (rfem_srom->pa_type == 10);

	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			if (CHSPEC_IS5G(pi->radio_chanspec) && (pi->sromi->fem_id[1] == 1) &&
				is_wsd_hp_fem && (rfem_boardrev == 2 || rfem_boardrev == 3)) {
				/* The following coefficients are for WSD 5G A4B HP DAC v4.4.
				 * Optimzed for Comcast only:
				 * rfem_boardrev == 2 for XB10 and 3 for XER10.
				 * First index used for rfem_boardrev.
				 */
				uint16 band0_160m[2][4][4] =
				           {{{300, 57844, 0, 0}, { 50, 57644, 0, 0},
				             {100, 57644, 0, 0}, {300, 57844, 0, 0}},
				            {{300, 57844, 0, 0}, {150, 57644, 0, 0},
				             {250, 57944, 0, 0}, {275, 57844, 0, 0}}},
				       band2_160m[2][4][4] =
				           {{{150, 57744, 0, 0}, {100, 57744, 0, 0},
				             {150, 57744, 0, 0}, {100, 57544, 0, 0}},
				            {{150, 57944, 0, 0}, {200, 57844, 0, 0},
				             {300, 57844, 0, 0}, {100, 57544, 0, 0}}},
				       band0[2][4][4] =
				           {{{300, 57944, 0, 0}, { 50, 57744, 0, 0},
				             {100, 57744, 0, 0}, {300, 57944, 0, 0}},
				            {{300, 57944, 0, 0}, {150, 57744, 0, 0},
				             {225, 57844, 0, 0}, {300, 57944, 0, 0}}},
				       band1[2][4][4] =
				           {{{350, 57944, 0, 0}, {100, 57644, 0, 0},
				             {150, 57644, 0, 0}, {350, 57944, 0, 0}},
				            {{350, 57944, 0, 0}, {200, 57944, 0, 0},
				             {300, 57944, 0, 0}, {300, 57944, 0, 0}}},
				       band2[2][4][4] =
				           {{{150, 57744, 0, 0}, {100, 57544, 0, 0},
				             {150, 57544, 0, 0}, {100, 57544, 0, 0}},
				            {{200, 57744, 0, 0}, {200, 57744, 0, 0},
				             {300, 57944, 0, 0}, {125, 57644, 0, 0}}},
				       band3[2][4][4] =
				           {{{100, 57644, 0, 0}, {100, 57644, 0, 0},
				             {200, 57644, 0, 0}, {  0, 57344, 0, 0}},
				            {{200, 57744, 0, 0}, {250, 57844, 0, 0},
				             {300, 57944, 0, 0}, {100, 57544, 0, 0}}},
				       band4[2][4][4] =
				           {{{  0, 57344, 0, 0}, {150, 57744, 0, 0},
				             {200, 57844, 0, 0}, {  0, 57344, 0, 0}},
				            {{100, 57544, 0, 0}, {250, 57844, 0, 0},
				             {250, 57844, 0, 0}, { 25, 57444, 0, 0}}};
				uint16 padroop_coeff[4] = {0, 0, 0, 0};
				uint8 rev = (rfem_boardrev == 2) ? 0 : 1;
				padroop->pa_droop_en = 1;
				if (ch_id <= 48) {
					padroop_coeff[0] = band0[rev][core][0];
					padroop_coeff[1] = band0[rev][core][1];
					padroop_coeff[2] = band0[rev][core][2];
					padroop_coeff[3] = band0[rev][core][3];
				} else if (ch_id <= 64) {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						padroop_coeff[0] = band0_160m[rev][core][0];
						padroop_coeff[1] = band0_160m[rev][core][1];
						padroop_coeff[2] = band0_160m[rev][core][2];
						padroop_coeff[3] = band0_160m[rev][core][3];
					} else {
						padroop_coeff[0] = band1[rev][core][0];
						padroop_coeff[1] = band1[rev][core][1];
						padroop_coeff[2] = band1[rev][core][2];
						padroop_coeff[3] = band1[rev][core][3];
					}
				} else if (ch_id <= 118) {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						padroop_coeff[0] = band2_160m[rev][core][0];
						padroop_coeff[1] = band2_160m[rev][core][1];
						padroop_coeff[2] = band2_160m[rev][core][2];
						padroop_coeff[3] = band2_160m[rev][core][3];
					} else {
						padroop_coeff[0] = band2[rev][core][0];
						padroop_coeff[1] = band2[rev][core][1];
						padroop_coeff[2] = band2[rev][core][2];
						padroop_coeff[3] = band2[rev][core][3];
					}
				} else if (ch_id <= 144) {
					padroop_coeff[0] = band3[rev][core][0];
					padroop_coeff[1] = band3[rev][core][1];
					padroop_coeff[2] = band3[rev][core][2];
					padroop_coeff[3] = band3[rev][core][3];
				} else {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						padroop->pa_droop_en = 0;
						padroop_coeff[0] = 0;
						padroop_coeff[1] = 0;
						padroop_coeff[2] = 0;
						padroop_coeff[3] = 0;
					} else {
						padroop_coeff[0] = band4[rev][core][0];
						padroop_coeff[1] = band4[rev][core][1];
						padroop_coeff[2] = band4[rev][core][2];
						padroop_coeff[3] = band4[rev][core][3];
					}
				}
				padroop->pa_droop_gain[core][tx_idx][0] = padroop_coeff[0]; //g0
				padroop->pa_droop_freq[core][tx_idx][0] = padroop_coeff[1]; //f0
				padroop->pa_droop_gain[core][tx_idx][1] = padroop_coeff[2]; //g1
				padroop->pa_droop_freq[core][tx_idx][1] = padroop_coeff[3]; //f1
			} else if (CHSPEC_IS5G(pi->radio_chanspec) && ch_id <= 64 &&
				pi->sromi->fem_id[1] == 1 && is_wsd_hp_fem) {
				/* Enable PA droop compensation for WSD HP FEM and low 5G channels
				 * within 5170~5330MHz. The below coefficients are used for
				 * WSD 5G A4A HP DAC v4.1
				 */
				padroop->pa_droop_en = 1;
				padroop->pa_droop_gain[core][tx_idx][0] = 150;	  //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 57744;  //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 150;	  //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 57944;  //f1
			} else if (CHSPEC_IS6G(pi->radio_chanspec) & (pi->sromi->fem_id[2] == 1) &&
				is_wsd_hp_fem && (rfem_boardrev == 2 || rfem_boardrev == 3)) {
				/* The following coefficients are for WSD 6G A4A HP DAC v3.3.
				 * Optimzed for Comcast only:
				 * rfem_boardrev == 2 for XB10 and 3 for XER10.
				 */
				uint16 low_320m[4][4]  = {{150, 57744, 0, 0}, {250, 57744, 0, 0},
				                          {300, 57744, 0, 0}, {175, 57744, 0, 0}},
				       mid_320m[4][4]  = {{150, 57744, 0, 0}, {200, 57744, 0, 0},
				                          {250, 57744, 0, 0}, {150, 57744, 0, 0}},
				       high_320m[4][4] = {{200, 57744, 0, 0}, {200, 57744, 0, 0},
				                          {250, 57744, 0, 0}, {150, 57744, 0, 0}},
				       band0[4][4]     = {{200, 57644, 0, 0}, {250, 57744, 0, 0},
				                          {250, 57744, 0, 0}, {150, 57744, 0, 0}},
				       band5[4][4]     = {{125, 57644, 0, 0}, {175, 57644, 0, 0},
				                          {200, 57644, 0, 0}, {125, 57644, 0, 0}},
				       band6[4][4]     = {{100, 57544, 0, 0}, {175, 57644, 0, 0},
				                          {150, 57644, 0, 0}, {100, 57544, 0, 0}};
				uint16 padroop_coeff[4] = {0, 0, 0, 0};
				if (CHSPEC_IS320(pi->radio_chanspec)) {
					padroop->pa_droop_en = 1;
					if (ch_id <= 47) {
						padroop_coeff[0] = low_320m[core][0];
						padroop_coeff[1] = low_320m[core][1];
						padroop_coeff[2] = low_320m[core][2];
						padroop_coeff[3] = low_320m[core][3];
					} else if (ch_id <= 175) {
						padroop_coeff[0] = mid_320m[core][0];
						padroop_coeff[1] = mid_320m[core][1];
						padroop_coeff[2] = mid_320m[core][2];
						padroop_coeff[3] = mid_320m[core][3];
					} else {
						padroop_coeff[0] = high_320m[core][0];
						padroop_coeff[1] = high_320m[core][1];
						padroop_coeff[2] = high_320m[core][2];
						padroop_coeff[3] = high_320m[core][3];
					}
				} else {
					padroop->pa_droop_en = 1;
					if (ch_id <= 29) {
						padroop_coeff[0] = band0[core][0];
						padroop_coeff[1] = band0[core][1];
						padroop_coeff[2] = band0[core][2];
						padroop_coeff[3] = band0[core][3];
					} else if (ch_id >= 161 && ch_id <= 189) {
						padroop_coeff[0] = band5[core][0];
						padroop_coeff[1] = band5[core][1];
						padroop_coeff[2] = band5[core][2];
						padroop_coeff[3] = band5[core][3];
					} else if (ch_id >= 193 && ch_id <= 233) {
						padroop_coeff[0] = band6[core][0];
						padroop_coeff[1] = band6[core][1];
						padroop_coeff[2] = band6[core][2];
						padroop_coeff[3] = band6[core][3];
					} else {
						padroop->pa_droop_en = 0;
						padroop_coeff[0] = 0;
						padroop_coeff[1] = 0;
						padroop_coeff[2] = 0;
						padroop_coeff[3] = 0;
					}
				}
				padroop->pa_droop_gain[core][tx_idx][0] = padroop_coeff[0]; //g0
				padroop->pa_droop_freq[core][tx_idx][0] = padroop_coeff[1]; //f0
				padroop->pa_droop_gain[core][tx_idx][1] = padroop_coeff[2]; //g1
				padroop->pa_droop_freq[core][tx_idx][1] = padroop_coeff[3]; //f1
			} else if (CHSPEC_IS6G(pi->radio_chanspec) &&
					pi->sromi->fem_id[2] == 1 && is_wsd_hp_fem) {
				/* The below coefficients are used for WSD 6G A3A HP DAC v3.3 */
				if (CHSPEC_IS320(pi->radio_chanspec)) {
					/* Enable PA droop compensation for all 320M channels */
					padroop->pa_droop_en = 1;
					padroop->pa_droop_gain[core][tx_idx][0] = 200;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57744;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id <= 29) {
					/* Enable PA droop compensation for 6G band 0 */
					padroop->pa_droop_en = 1;
					padroop->pa_droop_gain[core][tx_idx][0] = 200;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57744;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if ((ch_id >= 193) || (ch_id >= 33 && ch_id <= 61)) {
					/* Enable PA droop compensation for 6G band 1 and 6 */
					padroop->pa_droop_en = 1;
					padroop->pa_droop_gain[core][tx_idx][0] = 100;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57544;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else {
					padroop->pa_droop_en = 0;
					padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				}
			} else {
				padroop->pa_droop_en = 0;
				padroop->pa_droop_gain[core][tx_idx][0] = 0;	  //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 0;	  //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 0;	  //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 0;	  //f1
			}
		}
	}

	return;
}

void phy_ac_padroop_config_majrev139(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;

	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	uint16 ch_id = CHSPEC_CHANNEL(pi->radio_chanspec);

	/* PA droop compensation is on for WSD HP FiFEM8 A1A W850 (5G) and A1A W860 (6G) only */
	bool is_wsd_hp_fifem8_A1A = phy_ac_padroop_is_wsd_hp_fifem8_A1A(pi);

	/* get the temperature index to decide PA droop coefficients for 6G 320M channels */
	uint8 curr_temp_idx = phy_ac_padroop_get_curr_temp_idx(pi, padroop);
	/* store the temp index to monitor temperature change for droop coefficients updating */
	padroop->last_temp_idx = curr_temp_idx;

	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			if (CHSPEC_IS5G(pi->radio_chanspec) && is_wsd_hp_fifem8_A1A) {
				/* Enable PA droop compensation for WSD HP FEM and low/mid 5G
				 * channels within 5170~5730MHz. The below coefficients are used
				 * for WSD FiFEM8 5G HP DAC v1.0
				 */
				if (ch_id <= 64) {
					padroop->pa_droop_en = 1;
					padroop->pa_droop_gain[core][tx_idx][0] = 300;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57544;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id <= 144) {
					padroop->pa_droop_en = 1;
					padroop->pa_droop_gain[core][tx_idx][0] = 150;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57644;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else {
					padroop->pa_droop_en = 0;
					padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				}
			} else if (CHSPEC_IS6G(pi->radio_chanspec) && is_wsd_hp_fifem8_A1A) {
				/* The below coefficients are used for WSD FiFEM8 6G HP DAC v1.2 */
				padroop->pa_droop_en = 1;
				if (CHSPEC_IS320(pi->radio_chanspec) &&
					curr_temp_idx == PADROOP_LOW_TEMPERATURE) {
					/* PA droop comp is off under temperature of -40c */
					padroop->pa_droop_en = 0;
					padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (CHSPEC_IS320(pi->radio_chanspec) &&
						curr_temp_idx == PADROOP_ROOM_TEMPERATURE) {
					/* droop coefficients under room temperature */
					if (ch_id == 31) {
						/* 320M-1031h */
						padroop->pa_droop_gain[core][tx_idx][0] = 175;
						padroop->pa_droop_freq[core][tx_idx][0] = 57944;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id == 63) {
						/* 320M-1063h */
						padroop->pa_droop_gain[core][tx_idx][0] = 125;
						padroop->pa_droop_freq[core][tx_idx][0] = 57844;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id == 95 || ch_id == 127) {
						/* 320M-1095h and 320M-1127h */
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id == 159 || ch_id == 191) {
						/* 320M-1159h and 320M-1191h */
						padroop->pa_droop_gain[core][tx_idx][0] = 125;
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					}
				} else if (CHSPEC_IS320(pi->radio_chanspec)) {
					/* droop coefficients under temperature of 85c */
					if (ch_id == 31) {
						/* 320M-1031h */
						padroop->pa_droop_gain[core][tx_idx][0] = 600;
						padroop->pa_droop_freq[core][tx_idx][0] = 58544;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id == 63) {
						/* 320M-1063h */
						padroop->pa_droop_gain[core][tx_idx][0] = 500;
						padroop->pa_droop_freq[core][tx_idx][0] = 58544;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id == 95) {
						/* 320M-1095h */
						padroop->pa_droop_gain[core][tx_idx][0] = 500;
						padroop->pa_droop_freq[core][tx_idx][0] = 58444;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id == 127) {
						/* 320M-1127h */
						padroop->pa_droop_gain[core][tx_idx][0] = 500;
						padroop->pa_droop_freq[core][tx_idx][0] = 58644;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id == 159 || ch_id == 191) {
						/* 320M-1159h and 320M-1191h */
						padroop->pa_droop_gain[core][tx_idx][0] = 475;
						padroop->pa_droop_freq[core][tx_idx][0] = 58544;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					}
				} else if (ch_id <= 29) {
					/* 6G band 0 */
					padroop->pa_droop_gain[core][tx_idx][0] = 275;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57744;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id >= 33 && ch_id <= 61) {
					/* 6G band 1 */
					padroop->pa_droop_gain[core][tx_idx][0] = 50;     //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57744;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id >= 65 && ch_id <= 93) {
					/* 6G band 2 */
					padroop->pa_droop_gain[core][tx_idx][0] = 50;     //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57644;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id >= 97 && ch_id <= 125) {
					/* 6G band 3 */
					padroop->pa_droop_gain[core][tx_idx][0] = 75;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57744;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id >= 129 && ch_id <= 157) {
					/* 6G band 4 */
					padroop->pa_droop_gain[core][tx_idx][0] = 50;     //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57744;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id >= 161 && ch_id <= 189) {
					/* 6G band 5 */
					padroop->pa_droop_gain[core][tx_idx][0] = 50;     //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57644;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else if (ch_id >= 193 && ch_id <= 233) {
					/* 6G band 6 */
					padroop->pa_droop_gain[core][tx_idx][0] = 150;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 57644;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				} else {
					padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
				}
			} else {
				padroop->pa_droop_en = 0;
				padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
			}
		}
	}

	return;
}

void phy_ac_padroop_config_majrev134(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	rfem_srom_info_t *rfem_srom = pi->sromi->rfem_srom;

	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}
	uint16 ch_id = CHSPEC_CHANNEL(pi->radio_chanspec);
	/* PA type 4 and  8 for WSD A3A HP DAC v3.3 (6G) */
	/* PA type 6 and 10 for WSD A4A HP DAC v4.1 (5G) */
	bool is_wsd_hp_fem = (rfem_srom->pa_type == 4) || (rfem_srom->pa_type == 6) ||
			(rfem_srom->pa_type == 8) || (rfem_srom->pa_type == 10);
	/* PA type 5 for WSD A3B MP (6G) */
	/* PA type 7 for WSD A4B MP (5G) */
	bool is_wsd_mp_fem = (rfem_srom->pa_type == 5) || (rfem_srom->pa_type == 7);
	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];
		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);
		/* Coefficients in order G0, F0, G1, F1.
		 * Frequencies should be in the format [F1 or F0]x4 + 57344.
		 */
		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			if (CHSPEC_IS5G(pi->radio_chanspec) &&
				pi->sromi->fem_id[1] == 1 && (is_wsd_hp_fem || is_wsd_mp_fem)) {
				/* Enable PA droop compensation for WSD HP FEM and low 5G channels
				 * within 5170~5330MHz. The below coefficients are used for
				 * WSD 5G A4A HP DAC v4.1
				 */
				if (rfem_srom->boardrev == 1) {
					/* PA droop tuning v 1.0 24Feb2023 */
					padroop->pa_droop_en = 1;
					if (core == 0) {
						/* Core0 */
						if (ch_id <= 64) {
							/* LCH */
							padroop->pa_droop_gain[core][tx_idx][0] =
								150;
							padroop->pa_droop_freq[core][tx_idx][0] =
								57544;
							padroop->pa_droop_gain[core][tx_idx][1] =
								200;
							padroop->pa_droop_freq[core][tx_idx][1] =
								57744;
						} else if (ch_id <= 144) {
							/* MCH */
							padroop->pa_droop_gain[core][tx_idx][0] =
								0;
							padroop->pa_droop_freq[core][tx_idx][0] =
								0;
							padroop->pa_droop_gain[core][tx_idx][1] =
								100;
							padroop->pa_droop_freq[core][tx_idx][1] =
								57944;
						} else {
							/* HCH */
							padroop->pa_droop_gain[core][tx_idx][0] =
								0;
							padroop->pa_droop_freq[core][tx_idx][0] =
								57544;
							padroop->pa_droop_gain[core][tx_idx][1] =
								150;
							padroop->pa_droop_freq[core][tx_idx][1] =
								57944;
						}
					} else {
						/* Core1 */
						if (ch_id <= 64) {
							/* LCH */
							padroop->pa_droop_gain[core][tx_idx][0] =
								0;
							padroop->pa_droop_freq[core][tx_idx][0] =
								0;
							padroop->pa_droop_gain[core][tx_idx][1] =
								150;
							padroop->pa_droop_freq[core][tx_idx][1] =
								57744;
						} else if (ch_id <= 144) {
							/* MCH */
							padroop->pa_droop_gain[core][tx_idx][0] =
								0;
							padroop->pa_droop_freq[core][tx_idx][0] =
								0;
							padroop->pa_droop_gain[core][tx_idx][1] =
								200;
							padroop->pa_droop_freq[core][tx_idx][1] =
								58144;
						} else {
							/* HCH */
							padroop->pa_droop_gain[core][tx_idx][0] =
								100;
							padroop->pa_droop_freq[core][tx_idx][0] =
								0;
							padroop->pa_droop_gain[core][tx_idx][1] =
								200;
							padroop->pa_droop_freq[core][tx_idx][1] =
								57944;
						}
					}
				} else {
					/* Legacy droop comp */
					if (ch_id <= 64) {
						padroop->pa_droop_en = 1;
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 100;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					} else if (ch_id > 64) {
						padroop->pa_droop_en = 0;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					}
				}
			} else if (CHSPEC_IS6G(pi->radio_chanspec) &&
				pi->sromi->fem_id[2] == 1 && (is_wsd_hp_fem || is_wsd_mp_fem)) {
				/* Enable PA droop compensation for WSD HP 6G FEM
				 * The below coefficients are used for
				 * WSD 6G A3A HP DAC v3.3
				 */
				if (CHSPEC_IS320(pi->radio_chanspec)) {
					padroop->pa_droop_en = 1;
					if ((ch_id <= 93) || ((ch_id <= 125) &&
						CHSPEC_IS320_1(pi->radio_chanspec))) {
						padroop->pa_droop_gain[core][tx_idx][0] = 200;
						padroop->pa_droop_freq[core][tx_idx][0] = 57644;
						padroop->pa_droop_gain[core][tx_idx][1] = 100;
						padroop->pa_droop_freq[core][tx_idx][1] = 58144;
					} else {
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 100;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				} else {
					if (ch_id <= 29) {
						padroop->pa_droop_en = 1;
						padroop->pa_droop_gain[core][tx_idx][0] = 200;
						padroop->pa_droop_freq[core][tx_idx][0] = 57644;
						padroop->pa_droop_gain[core][tx_idx][1] = 100;
						padroop->pa_droop_freq[core][tx_idx][1] = 58144;
					} else if (ch_id <= 157) {
						padroop->pa_droop_en = 0;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else if (ch_id <= 189) {
						padroop->pa_droop_en = 1;
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 100;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					} else {
						padroop->pa_droop_en = 1;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 100;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				}
			}
		}
	}
	return;
}

void phy_ac_padroop_config_majrev135(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	rfem_srom_info_t *rfem_srom = pi->sromi->rfem_srom;

	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}
	uint16 ch_id = CHSPEC_CHANNEL(pi->radio_chanspec);
	/* PA type 4 and  8 for WSD A3A HP DAC v3.3 (6G) */
	/* PA type 6 and 10 for WSD A4A HP DAC v4.1 (5G) */
	/* PA droop compensation is turned on for WSD HP FEM only */
	bool is_wsd_hp_fem = (rfem_srom->pa_type == 4) || (rfem_srom->pa_type == 6) ||
			(rfem_srom->pa_type == 8) || (rfem_srom->pa_type == 10);
	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];
		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);
		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			if (CHSPEC_IS5G(pi->radio_chanspec) &&
				pi->sromi->fem_id[1] == 1 && is_wsd_hp_fem) {
				/* Enable PA droop compensation for WSD HP FEM and low 5G channels
				 * within 5170~5330MHz. The below coefficients are used for
				 * WSD 5G A4A HP DAC v4.1
				 */
				if (core == 1 && ch_id <= 48) {
					padroop->pa_droop_en = 1;
					padroop->pa_droop_gain[core][tx_idx][0] = 58;     //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 41104;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 96;     //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 49336;  //f1
				} else if ((core == 1 && ch_id >= 52 && ch_id <= 64) ||
					(core != 1 && ch_id <= 64)) {
					padroop->pa_droop_en = 1;
					padroop->pa_droop_gain[core][tx_idx][0] = 150;    //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 45228;  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 150;    //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52236;  //f1
				} else {
					// for the others, turn off pa drooping comp
					padroop->pa_droop_en = 0;
					padroop->pa_droop_gain[core][tx_idx][0] = 0;	  //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 0;	  //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 0;	  //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 0;	  //f1
				}
			}
		}
	}
	return;
}

void phy_ac_padroop_config_majrev137(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}
	/* PA droop compensation is turned on for IPA only */
	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];
		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);
		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			if (PHY_IPA(pi)) {
				padroop->pa_droop_en = 1;
				padroop->pa_droop_gain[core][tx_idx][0] = 180;	  //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 160;	  //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 250;	  //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 1200;	  //f1
			} else {
				// for the others, turn off pa drooping comp
				padroop->pa_droop_en = 0;
				padroop->pa_droop_gain[core][tx_idx][0] = 0;	  //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 0;	  //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 0;	  //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 0;	  //f1
			}
		}
	}
	return;
}

void phy_ac_padroop_config_6719_compactRF(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	uint16 ch_id = CHSPEC_CHANNEL(pi->radio_chanspec);

	/* PA droop compensation is turned on for WSD HP FiFEM8 A1A W850 only */
	bool is_wsd_hp_fifem8_A1A = phy_ac_padroop_is_wsd_hp_fifem8_A1A(pi);

	/* get the temperature index to decide PA droop coefficients for 6G 320M channels */
	uint8 curr_temp_idx = phy_ac_padroop_get_curr_temp_idx(pi, padroop);
	/* store the temp index to monitor temperature change for droop coefficients updating */
	padroop->last_temp_idx = curr_temp_idx;

	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			if (CHSPEC_IS5G(pi->radio_chanspec) && is_wsd_hp_fifem8_A1A) {
				/*
				 * BCM967198TBHDSW WBPAPD 5G Performance opt  v0.1
				 * for WSD FiFEM8 5G HP DAC v1.0
				 */
				if (ch_id <= 64) {
					padroop->pa_droop_en = 1;
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						padroop->pa_droop_gain[core][tx_idx][0] = 300;
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else {
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				} else if (ch_id <= 144) {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						if (core == 0) {
							padroop->pa_droop_gain[core][tx_idx][0] =
								300;
							padroop->pa_droop_gain[core][tx_idx][1] =
								0;
						} else {
							padroop->pa_droop_gain[core][tx_idx][0] =
								150;
							padroop->pa_droop_gain[core][tx_idx][1] =
								200;
						}
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_freq[core][tx_idx][1] = 57744;
					} else {
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				} else {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						// BW160 HCH: no need
						padroop->pa_droop_en = 0;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else {
						padroop->pa_droop_en = 1;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				}
			} else if (CHSPEC_IS2G(pi->radio_chanspec) && PHY_IPA(pi)) {
				// Enable PA droop compensation for 2G IPA 3.3V
				padroop->pa_droop_en = 1;
				padroop->pa_droop_gain[core][tx_idx][0] = 402;    //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 49253;  //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 170;    //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 52161;  //f1
			} else {
				padroop->pa_droop_en = 0;
				padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
			}
		}
	}

	return;
}

void phy_ac_padroop_config_6719_classicRF(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	/* get the temperature index to decide PA droop coefficients (for future use) */
	uint8 curr_temp_idx = phy_ac_padroop_get_curr_temp_idx(pi, padroop);
	/* store the temp index to monitor temperature change for droop coefficients updating */
	padroop->last_temp_idx = curr_temp_idx;

	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			if (CHSPEC_IS2G(pi->radio_chanspec) && PHY_IPA(pi)) {
				/* Enable PA droop compensation for 2G IPA 3.3V
				 * these are the first-cut coefficients
				 */
				switch (core) {
				case 0:
					padroop->pa_droop_gain[core][tx_idx][0] = 566;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49253;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 278;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52349;    //f1
					break;
				case 1:
					padroop->pa_droop_gain[core][tx_idx][0] = 366;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49272;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 313;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52054;    //f1
					break;
				case 2:
					padroop->pa_droop_gain[core][tx_idx][0] = 290;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49293;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 293;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52021;    //f1
					break;
				case 3:
					padroop->pa_droop_gain[core][tx_idx][0] = 248;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49285;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 285;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52586;    //f1
					break;
				default:
					ASSERT(0);
				}
			} else {
				padroop->pa_droop_en = 0;
				padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
			}
		}
	}

	return;
}

void phy_ac_padroop_config_6776(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	uint16 ch_id = CHSPEC_CHANNEL(pi->radio_chanspec);

	/* PA type 3 for WSD FiFEM8 HP FEM */
	bool is_wsd_hp_fem = (pi->sromi->rfem_srom->pa_type == 3);

	/* get the temperature index to decide PA droop coefficients (for future use) */
	uint8 curr_temp_idx = phy_ac_padroop_get_curr_temp_idx(pi, padroop);
	/* store the temp index to monitor temperature change for droop coefficients updating */
	padroop->last_temp_idx = curr_temp_idx;

	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {

			if (CHSPEC_IS5G(pi->radio_chanspec) &&
					pi->sromi->fem_id[1] == 1 && is_wsd_hp_fem) {
				/*
				 * for WSD FiFEM8 5G HP DAC v1.0
				 */
				if (ch_id <= 64) {
					padroop->pa_droop_en = 1;
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						padroop->pa_droop_gain[core][tx_idx][0] = 300;
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else {
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				} else if (ch_id <= 144) {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						if (core == 0) {
							padroop->pa_droop_gain[core][tx_idx][0] =
								300;
							padroop->pa_droop_gain[core][tx_idx][1] =
								0;
						} else {
							padroop->pa_droop_gain[core][tx_idx][0] =
								150;
							padroop->pa_droop_gain[core][tx_idx][1] =
								200;
						}
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_freq[core][tx_idx][1] = 57744;
					} else {
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				} else {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						// BW160 HCH: no need
						padroop->pa_droop_en = 0;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else {
						padroop->pa_droop_en = 1;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				}

			} else if (CHSPEC_IS2G(pi->radio_chanspec) && PHY_IPA(pi)) {
				/* Enable PA droop compensation for 2G IPA 3.3V
				 * these are the first-cut coefficients
				 */
				switch (core) {
				case 0:
					padroop->pa_droop_gain[core][tx_idx][0] = 566;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49253;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 278;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52349;    //f1
					break;
				case 1:
					padroop->pa_droop_gain[core][tx_idx][0] = 366;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49272;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 313;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52054;    //f1
					break;
				default:
					ASSERT(0);
				}
			} else {
				padroop->pa_droop_en = 0;
				padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
			}
		}
	}

	return;
}

void phy_ac_padroop_config_6775(phy_info_t *pi)
{
	uint8 num_tx_idx, core, tx_idx;
	phy_ac_padroop_band_t *padroop = NULL;
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	uint16 ch_id = CHSPEC_CHANNEL(pi->radio_chanspec);

	/* PA type 3 for WSD FiFEM8 HP FEM */
	bool is_wsd_hp_fem = (pi->sromi->rfem_srom->pa_type == 3);

	/* get the temperature index to decide PA droop coefficients (for future use) */
	uint8 curr_temp_idx = phy_ac_padroop_get_curr_temp_idx(pi, padroop);
	/* store the temp index to monitor temperature change for droop coefficients updating */
	padroop->last_temp_idx = curr_temp_idx;

	/* Set the droop gain/frequency */
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];

		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);

		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {

			if (CHSPEC_IS5G(pi->radio_chanspec) &&
					pi->sromi->fem_id[1] == 1 && is_wsd_hp_fem) {
				/*
				 * for WSD FiFEM8 5G HP DAC v1.0
				 */
				if (ch_id <= 64) {
					padroop->pa_droop_en = 1;
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						padroop->pa_droop_gain[core][tx_idx][0] = 300;
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else {
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				} else if (ch_id <= 144) {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						if (core == 0) {
							padroop->pa_droop_gain[core][tx_idx][0] =
								300;
							padroop->pa_droop_gain[core][tx_idx][1] =
								0;
						} else {
							padroop->pa_droop_gain[core][tx_idx][0] =
								150;
							padroop->pa_droop_gain[core][tx_idx][1] =
								200;
						}
						padroop->pa_droop_freq[core][tx_idx][0] = 57744;
						padroop->pa_droop_freq[core][tx_idx][1] = 57744;
					} else {
						padroop->pa_droop_gain[core][tx_idx][0] = 150;
						padroop->pa_droop_freq[core][tx_idx][0] = 57544;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				} else {
					if (CHSPEC_IS160(pi->radio_chanspec)) {
						// BW160 HCH: no need
						padroop->pa_droop_en = 0;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 0;
						padroop->pa_droop_freq[core][tx_idx][1] = 0;
					} else {
						padroop->pa_droop_en = 1;
						padroop->pa_droop_gain[core][tx_idx][0] = 0;
						padroop->pa_droop_freq[core][tx_idx][0] = 0;
						padroop->pa_droop_gain[core][tx_idx][1] = 200;
						padroop->pa_droop_freq[core][tx_idx][1] = 57944;
					}
				}

			} else if (CHSPEC_IS2G(pi->radio_chanspec) && PHY_IPA(pi)) {
				/* Enable PA droop compensation for 2G IPA 3.3V
				 * these are the first-cut coefficients
				 */
				switch (core) {
				case 0:
					padroop->pa_droop_gain[core][tx_idx][0] = 241;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49330;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 404;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52493;    //f1
					break;
				case 1:
					padroop->pa_droop_gain[core][tx_idx][0] = 241;      //g0
					padroop->pa_droop_freq[core][tx_idx][0] = 49330;    //f0
					padroop->pa_droop_gain[core][tx_idx][1] = 404;      //g1
					padroop->pa_droop_freq[core][tx_idx][1] = 52493;    //f1
					break;
				default:
					ASSERT(0);
				}
			} else {
				padroop->pa_droop_en = 0;
				padroop->pa_droop_gain[core][tx_idx][0] = 0;      //g0
				padroop->pa_droop_freq[core][tx_idx][0] = 0;      //f0
				padroop->pa_droop_gain[core][tx_idx][1] = 0;      //g1
				padroop->pa_droop_freq[core][tx_idx][1] = 0;      //f1
			}
		}
	}

	return;
}

void phy_ac_padroop_config_disable(phy_info_t *pi, phy_ac_padroop_band_t *padroop)
{
	uint8 num_tx_idx, core, tx_idx;

	/* Turn off PA droop compensation */
	padroop->pa_droop_en = 0;
	FOREACH_CORE(pi, core) {
		num_tx_idx = padroop->pa_droop_num_tx_idx[core];
		/* Hardware limitation in silicon */
		ASSERT(num_tx_idx < PADROOP_MAX_NUM_TXIDX);
		for (tx_idx = 0; tx_idx < num_tx_idx; tx_idx ++) {
			padroop->pa_droop_gain[core][tx_idx][0] = 0;	  //g0
			padroop->pa_droop_freq[core][tx_idx][0] = 0;	  //f0
			padroop->pa_droop_gain[core][tx_idx][1] = 0;	  //g1
			padroop->pa_droop_freq[core][tx_idx][1] = 0;	  //f1
		}
	}
	return;
}

bool phy_ac_padroop_iovar_get_en(phy_info_t *pi)
{
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	phy_ac_padroop_band_t *padroop = NULL;

	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	return padroop->pa_droop_en;
}

bool phy_ac_padroop_iovar_get_dis_ovrd(phy_info_t *pi)
{
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	phy_ac_padroop_band_t *padroop = NULL;

	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	return padroop->padroop_dis_ovrd;
}

void phy_ac_padroop_iovar_set_dis_ovrd(phy_info_t *pi, bool is_disable)
{
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;

	info->padroop2g->padroop_dis_ovrd = is_disable;
	info->padroop5g->padroop_dis_ovrd = is_disable;
	info->padroop6g->padroop_dis_ovrd = is_disable;

	phy_ac_padroop_setup(pi);

	return;
}

/* Reload droop coefficients when temperature changes */
void phy_ac_padroop_update_coeff_by_temp(phy_info_t *pi)
{
	phy_ac_padroop_info_t *info = pi->u.pi_acphy->padroopi;
	phy_ac_padroop_band_t *padroop = NULL;

	if (CHSPEC_IS6G(pi->radio_chanspec)) {
		padroop = info->padroop6g;
	} else if (CHSPEC_IS5G(pi->radio_chanspec)) {
		padroop = info->padroop5g;
	} else {
		padroop = info->padroop2g;
	}

	bool padroop_update_coeff = FALSE;

	/* temperature dependent PA droop coefficients for 6718A0 with WSD HP FiFEM8 A1A W860
	 * over 6G 320M channels only
	 */
	if (ACMAJORREV_139(pi->pubpi->phy_rev)) {
		bool is_wsd_hp_fifem8_A1A = phy_ac_padroop_is_wsd_hp_fifem8_A1A(pi);
		if (CHSPEC_IS320(pi->radio_chanspec) && !padroop->padroop_dis_ovrd &&
				is_wsd_hp_fifem8_A1A) {
			padroop_update_coeff = TRUE;
		}
	}

	if (padroop_update_coeff) {
		/* get current temperature index */
		uint8 curr_temp_idx = phy_ac_padroop_get_curr_temp_idx(pi, padroop);
		/* reload droop coefficients when the temperature index changes */
		if (curr_temp_idx != padroop->last_temp_idx) {
			bool suspend = !(R_REG(pi->sh->osh, D11_MACCONTROL(pi)) & MCTL_EN_MAC);
			if (!suspend) {
				wlapi_bmac_suspend_mac_and_wait(pi->sh->physhim,
					MAC_SUSPEND_RSN_PHY_PADROOP_CONFIG);
			}
			padroop->last_temp_idx = curr_temp_idx;
			phy_ac_padroop_setup(pi);
			if (!suspend) {
				wlapi_enable_mac(pi->sh->physhim);
			}
		}
	}

	return;
}

bool
phy_ac_padroop_wrapper(phy_info_t *pi, bool mphase, uint8 searchmode)
{
	phy_ac_padroop_update_coeff_by_temp(pi);
	return TRUE;
}

uint8 phy_ac_padroop_get_curr_temp_idx(phy_info_t *pi, phy_ac_padroop_band_t *padroop)
{
	/* get current temperature */
	int16 curr_temp = phy_temp_sense_get(pi);
	if (curr_temp == 255) {
		/* perform tempsense */
		curr_temp = wlc_phy_tempsense_acphy(pi);
	}
	uint8 curr_temp_idx = PADROOP_ROOM_TEMPERATURE;
	if (curr_temp > padroop->high_temp_thrd) {
		curr_temp_idx = PADROOP_HIGH_TEMPERATURE;
	} else if (curr_temp < padroop->low_temp_thrd) {
		curr_temp_idx = PADROOP_LOW_TEMPERATURE;
	}

	return curr_temp_idx;
}
