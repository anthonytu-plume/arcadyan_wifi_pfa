/*
 * Health check module.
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
 * $Id: phy_hc.c 877904 2026-08-25 03:17:44Z $
 */

#include <phy_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <bcmutils.h>
#include <bcmendian.h>
#include <phy_dbg.h>
#include <phy_mem.h>
#include <phy_init.h>
#include "phy_type_hc.h"
#include <phy_hc.h>
#include <phy_utils_var.h>
#include <phy_rstr.h>
#include <phy_hc_api.h>
#include "phy_radio_api.h"
#include <phy_temp_api.h>
#include <phy_ac_info.h>
#include <wlc_phy_int.h>
#include <wlc_phyreg_ac.h>
#include <phy_ac.h>
#include <phy_utils_reg.h>

#if defined(BCM_ROUTER) && defined(BCMDRIVER) && !defined(DONGLEBUILD) && \
	!defined(CMWIFI)
#include <board_dt.h>
#endif /* defined(BCM_ROUTER) && defined(BCMDRIVER) && !defined(DONGLEBUILD) && !defined(CMWIFI) */

/* module private states */
struct phy_hc_info {
	phy_info_t *pi;
	uint8 hc_tempfail_count;

	/* -1: Auto, 0: Disabled, 1: Trigger immediate
	 * from bit1, it becomes bitmap for enabling each check
	 * bit 1: Trigger VCOCAL check
	 */
	int8	hc_mode;
	uint16 rhc_tempthresh;
	uint16 rhc_temp_fail_time;
	bool _health_check;
	phy_type_hc_fns_t *fns;
	uint8 lo_check_mode;
};

/* module private states memory layout */
typedef struct {
	phy_hc_info_t info;
	phy_type_hc_fns_t fns;
/* add other variable size variables here at the end */
} phy_hc_mem_t;

/* Health check Support */
#if (defined(RADIO_HEALTH_CHECK) || defined(RADIO_HEALTH_CHECK_P1))
#if defined(ROM_ENAB_RUNTIME_CHECK)
	#define HEALTH_CHECK_ENAB(hci)   (hci->_health_check)
#elif defined(RADIO_HEALTH_CHECK_DISABLED)
	#define HEALTH_CHECK_ENAB(hci)   0
#else
	#define HEALTH_CHECK_ENAB(hci)   (hci->_health_check)
#endif
#else
	#define HEALTH_CHECK_ENAB(hci)   0
#endif	/* RADIO_HEALTH_CHECK || RADIO_HEALTH_CHECK_P1 */

#if (defined(RADIO_HEALTH_CHECK) || defined(RADIO_HEALTH_CHECK_P1))

/* local function declaration */
static void BCMATTACHFN(phy_hc_read_rhc_tempthresh)(phy_hc_info_t *info);
static bool phy_hc_wd(phy_wd_ctx_t *ctx);
static int  phy_hc_raise_avs(phy_info_t *pi);

static const char BCMATTACHDATA(rstr_lo_check_mode)[] = "lo_check_mode";

/* attach/detach */
phy_hc_info_t *
BCMATTACHFN(phy_hc_attach)(phy_info_t *pi)
{
	phy_hc_info_t *info;

	PHY_TRACE(("%s\n", __FUNCTION__));

	/* allocate attach info storage */
	if ((info = phy_malloc(pi, sizeof(phy_hc_mem_t))) == NULL) {
		PHY_ERROR(("%s: phy_malloc failed\n", __FUNCTION__));
		goto fail;
	}
	info->pi = pi;
	info->fns = &((phy_hc_mem_t *)info)->fns;

	/* Initialize health check params */

	/* Initiailize the consecutive health check temperature failures */
	info->hc_tempfail_count = 0;
	/* Set the default health check mode */
	info->hc_mode = 3;
	info->_health_check = TRUE;
	phy_hc_read_rhc_tempthresh(info);
	info->lo_check_mode = (uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_lo_check_mode,
		((ACMAJORREV_134_135_136_138(pi->pubpi->phy_rev) || IS_WIFI8(pi->pubpi->phy_rev)) &&
		!ACMAJORREV_139(pi->pubpi->phy_rev)) ?
		PHY_HC_LOCHECK_DETECT_WRREG_REBOOT : PHY_HC_LOCHECK_DETECT);

	/* register watchdog fn */
	if (phy_wd_add_fn(pi->wdi, phy_hc_wd, info,
	                  PHY_WD_PRD_1TICK, PHY_WD_1TICK_HEALTH_CHECK,
	                  PHY_WD_FLAG_NONE) != BCME_OK) {
		PHY_ERROR(("%s: phy_wd_add_fn failed\n", __FUNCTION__));
		goto fail;
	}
	return info;

	/* error */
fail:
	phy_hc_detach(info);
	return NULL;
}

void
BCMATTACHFN(phy_hc_detach)(phy_hc_info_t *info)
{
	phy_info_t *pi;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (info == NULL) {
		PHY_INFORM(("%s: null health check module\n", __FUNCTION__));
		return;
	}

	pi = info->pi;

	phy_mfree(pi, info, sizeof(phy_hc_mem_t));
}

static void
BCMATTACHFN(phy_hc_read_rhc_tempthresh)(phy_hc_info_t *hci)
{
	phy_info_t *pi = hci->pi;
	hci->rhc_tempthresh = (uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_rhc_tempthresh,
		PHY_HC_TEMP_THRESHOLD);
	hci->rhc_temp_fail_time = (uint8)PHY_GETINTVAR_DEFAULT_SLICE(pi, rstr_rhc_temp_fail_time,
		PHY_HC_TEMP_FAIL_THRESHOLD);
}

/* Watchdog call back */
static bool
phy_hc_wd(phy_wd_ctx_t *ctx)
{
	phy_hc_info_t *hci = (phy_hc_info_t *)ctx;

	PHY_TRACE(("%s\n", __FUNCTION__));

	if (HEALTH_CHECK_ENAB(hci)) {
		if (hci->hc_mode == -1) { // Trigger ALL radio health checks in WD
			phy_hc_healthcheck(hci, PHY_HC_ALL);
		} else {
			if ((hci->hc_mode & 0x2) == 0x2) { // Trigger VCOCAL check only in WD
				phy_hc_healthcheck(hci, PHY_HC_VCOCAL);
			}
		}
	}

	return TRUE;
}

/*
 * Register/unregister PHY type implementation to the Health check module.
 * It returns BCME_XXXX.
 */
int
phy_hc_register_impl(phy_hc_info_t *hci, phy_type_hc_fns_t *fns)
{
	*(hci->fns) = *fns;

	return BCME_OK;
}

void
phy_hc_unregister_impl(phy_hc_info_t *hci)
{
	BCM_REFERENCE(hci);
	/* nothing to do at this moment */
}

/* Radio/PHY Health check support functions */
int
phy_hc_debugcrash_forcefail(phy_info_t *pi, phy_crash_reason_t dctype)
{
	phy_hc_info_t *hci = pi->hci;
	phy_type_hc_fns_t *fns = hci->fns;

	PHY_TRACE(("%s: Debug Crash type : %d \n", __FUNCTION__, dctype));

	if (HEALTH_CHECK_ENAB(hci)) {
		if (fns->force_fail)
			return (fns->force_fail)(fns->ctx, dctype);
	}
	return BCME_UNSUPPORTED;
}

int
phy_hc_debugcrash_health_check(phy_info_t *pi, phy_healthcheck_type_t hc)
{
	phy_hc_info_t *hci = pi->hci;
	if (HEALTH_CHECK_ENAB(hci)) {
		return phy_hc_healthcheck(hci, hc);
	} else {
		return PHY_RC_NONE;
	}
}

int
phy_hc_healthcheck(phy_hc_info_t *hci, phy_healthcheck_type_t hc)
{
	phy_crash_reason_t rc = PHY_RC_NONE;
	phy_info_t *pi = hci->pi;
	PHY_TRACE(("%s: Health check type : %d \n", __FUNCTION__, hc));

	/* Tempsense check */
	if ((hc == PHY_HC_ALL) || (hc == PHY_HC_TEMPSENSE)) {
		int16 temperature;
		if (phy_temp_current_temperature_check(pi->tempi) == BCME_RANGE) {
			temperature = phy_temp_sense_read(pi);
			if (temperature != PHY_TEMP_MIN) {
				PHY_INFORM(("\n %s : current temperature : %d \n", __FUNCTION__,
						temperature));
				if (phy_temp_current_temperature_check(pi->tempi) == BCME_RANGE)
					hci->hc_tempfail_count++;
				else
					hci->hc_tempfail_count = 0;
				if (hci->hc_tempfail_count > hci->rhc_temp_fail_time) {
					phy_radio_switch(pi, OFF);
					rc = PHY_RC_TEMPSENSE_LIMITS;
					PHY_FATAL_ERROR_MESG(("\n %s : Temperature exceeds the "
						"limits: %d\n", __FUNCTION__, rc));
					goto end;
				}
			}
		} else {
			hci->hc_tempfail_count = 0;
		}
	}
	/* VCO check */
	if ((hc == PHY_HC_ALL) || (hc == PHY_HC_VCOCAL)) {
		if (phy_radio_pll_lock(pi->radioi) == FALSE) {
			bool pll_lock_status;
			/* if PLL is unlocked, try to get it locked again */
			phy_vcocal_singlephase(pi);
			pll_lock_status = phy_radio_pll_lock(pi->radioi);
			if (pll_lock_status == FALSE) {
				rc = PHY_RC_PLL_NOTLOCKED;
				PHY_FATAL_ERROR_MESG(("\n %s : PLL not locked: %d \n",
						__FUNCTION__, rc));
				goto end;
			}
		}
	}

#ifdef RADIO_HEALTH_CHECK
	/* Rx chain */
	/* Desense check */
	if ((hc == PHY_HC_ALL) || (hc == PHY_HC_RX)) {
		if ((rc = phy_noise_healthcheck_desense(pi->noisei)) != PHY_RC_NONE) {
			goto end;
		}
	}

	/* Tx chain */
	if ((hc == PHY_HC_ALL) || (hc == PHY_HC_TX)) {
		uint8 rxchain, txchain;
		phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);

		if ((rc = phy_radio_health_check_baseindex(pi)) != PHY_RC_NONE) {
			goto end;
		}
		/* Monitor Tx chain */
		rxchain = stf_shdata->phyrxchain;
		txchain = stf_shdata->phytxchain;
		if ((txchain & rxchain) != txchain) {
			rc = PHY_RC_TXCHAIN_INVALID;
			PHY_FATAL_ERROR_MESG(("\n %s : Tx chain (0x%x) is not a subset of Rx chain"
				" (0x%x) \n", __FUNCTION__, txchain, rxchain));
			goto end;
		}
	}
#endif /* RADIO_HEALTH_CHECK */
	return BCME_OK;
end:
	/* Fatal error */
	PHY_FATAL_ERROR_MESG(("\n %s: HC ERROR : %d \n", __FUNCTION__, rc));
	PHY_FATAL_ERROR(pi, rc);
	return BCME_ERROR;
}

int
phy_hc_iovar_hc_mode(phy_hc_info_t *hci, bool get, int int_val)
{
	if (!HEALTH_CHECK_ENAB(hci)) {
		return BCME_UNSUPPORTED;
	} else if (get) {
		return hci->hc_mode;
	} else {
		int err = BCME_OK;

		if (int_val == -1) { // Auto
			hci->hc_mode = -1;
		} else if (int_val == 0) { // Disabled
			hci->hc_mode = 0;
		} else if (int_val == 1) { // Trigger all radio health checks immediately
			err = phy_hc_healthcheck(hci, PHY_HC_ALL);
		} else if (int_val == 2) {
			hci->hc_mode = 0;
			// Trigger vcocal check immediate and enable it in WD
			if ((int_val & 0x2) == 0x2) {
				hci->hc_mode |= 0x2;
				err = phy_hc_healthcheck(hci, PHY_HC_VCOCAL);
			}
			if (err != BCME_OK) return err;
		} else
			err = BCME_UNSUPPORTED;
		return err;
	}
}

int
phy_hc_iovar_plllock_check(phy_info_t *pi)
{
	if (RADIOID_IS(pi->pubpi->radioid, BCM20712_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM20713_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM20714_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM20715_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM20718_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM20719_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM20734_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM30719_ID) ||
		RADIOID_IS(pi->pubpi->radioid, BCM30730_ID) ) {
		return (!phy_radio_pll_lock(pi->radioi));
	} else {
		return BCME_UNSUPPORTED;
	}
}

uint16
phy_hc_get_rhc_tempthresh(phy_hc_info_t *hci)
{
	return hci->rhc_tempthresh;
}

/* Check if LO is still present */
int
phy_hc_lo_check(phy_info_t *pi)
{
	phy_stf_data_t *stf_shdata = phy_stf_get_data(pi->stfi);
	phy_hc_info_t *hci = pi->hci;
	unsigned int core, tx_stall[PHY_CORE_MAX] = {0}, i;
	unsigned int ret = BCME_OK;
	/* Thresholds have been determined on the bench by running various channels across chips */
	const unsigned int lo_stall_thresh_hi[PHY_HC_LO_MAXTHRESH] = {300, 500, 1000};
	const unsigned int lo_stall_thresh_lo[PHY_HC_LO_MAXTHRESH] = {30,  50,  200};
	/* See BCAWLAN-275155 for details */
	const uint8 idx = ACMAJORREV_133_137_139(pi->pubpi->phy_rev) ? 1 :
		ACMAJORREV_134_135_136_138(pi->pubpi->phy_rev) ? 2 : 1;

	ASSERT(idx < PHY_HC_LO_MAXTHRESH);
	ASSERT(lo_stall_thresh_hi[idx] < PHY_HC_LO_STALL_ITERATIONS);
	ASSERT(lo_stall_thresh_lo[idx] < lo_stall_thresh_hi[idx]);

#ifdef FAKECHAN
	/* Skip LO health check if in fake register low power mode */
	if (phy_fake_reg_is_lowpower_active(pi)) {
		PHY_INFORM(("wl%d: %s: Skipping LO HC - in fake_reg lowpower mode\n",
			pi->sh->unit, __FUNCTION__));
		return BCME_OK;
	}
#endif /* FAKECHAN */

	if (!IS_16NM_RADIO(pi)) {
		/* All 16nm chips are vunerable (11ax, 11be, 11bn) */
		return BCME_UNSUPPORTED;
	}
	if (!pi->sh->up) {
		return BCME_NOTUP;
	}
	if (hci->lo_check_mode == PHY_HC_LOCHECK_DISABLED) {
		return BCME_DISABLED;
	}

	/* Collect the stall stats */
	for (i = 0; i < PHY_HC_LO_STALL_ITERATIONS; i++) {
		FOREACH_ACTV_CORE(pi, stf_shdata->phytxchain, core) {
			if (READ_PHYREGFLDCE(pi, TxFIFOStatus, core, tx_fifo_stall)) {
				tx_stall[core]++;
			}
			OSL_DELAY(PHY_HC_LO_STALL_DELAY);
		}
	}
	/* Print and evaluate the stats */
	FOREACH_ACTV_CORE(pi, stf_shdata->phytxchain, core) {
		PHY_TMP(("wl%d: Core%d: number of stalls: %d\n",
			pi->sh->unit, core, tx_stall[core]));
		if ((tx_stall[core] > lo_stall_thresh_hi[idx]) ||
			(tx_stall[core] < lo_stall_thresh_lo[idx])) {
			PHY_FATAL_ERROR_MESG(("wl%d: Core%d tx_fifo_stall count %d indicates"
				" LO is not running! (valid [%d, %d])\n", pi->sh->unit, core,
				tx_stall[core], lo_stall_thresh_lo[idx], lo_stall_thresh_hi[idx]));
			ret = BCME_NOCLK;
		}
	}
	/* Raise AVS if needed */
	if ((ret == BCME_NOCLK) && (hci->lo_check_mode > PHY_HC_LOCHECK_DETECT)) {
		if (phy_hc_raise_avs(pi) != BCME_OK) {
			PHY_FATAL_ERROR_MESG(("wl%d: Unable to raise AVS!\n", pi->sh->unit));
		}
	}
	return ret;
}

/* Raise AVS by notifying the system that the LO failure has been detected */
static int
phy_hc_raise_avs(phy_info_t *pi)
{
#if defined(BCM_ROUTER) && defined(BCMDRIVER) && !defined(DONGLEBUILD) && \
	!defined(CMWIFI)
	char *envp[] = {"HOME=/", "PWD=/bin", NULL};
	char *argv[] = {"/bin/bcm_restoredefault", "-r", "-s \"LO healthcheck\"", NULL};
	phy_hc_info_t *hci = pi->hci;
	uint32_t *reg;
	unsigned int ret = BCME_OK;
	bool reboot_requested = FALSE;

	if (!ACMAJORREV_134_135_136_138(pi->pubpi->phy_rev)) {
		/* Non-SoC chips need to implement a different mechanism of raising AVS */
		return BCME_UNSUPPORTED;
	}

	reg = (uint32_t*)bcm_get_ioreg("brcm,misc-io", "misc-periph-sw-nw2");
	if (IS_ERR_OR_NULL(reg)) {
		PHY_FATAL_ERROR_MESG(("wl%d: misc-periph-sw-nw2 not found in device tree. "
			"Can't raise AVS.\n",
			pi->sh->unit));
		return BCME_NOTFOUND;
	}

	PHY_TMP(("wl%d: Existing state: misc-periph-sw-nw2 = 0x%08X\n", pi->sh->unit, *reg));
	if (*reg & PHY_HC_LO_FAILURE_REGVAL) {
		PHY_FATAL_ERROR_MESG(("wl%d: Raising AVS has already been requested. "
			"Not rebooting.\n", pi->sh->unit));
	} else {
		*reg |= PHY_HC_LO_FAILURE_REGVAL;
		reboot_requested = TRUE;
		PHY_TMP(("wl%d: New state: misc-periph-sw-nw2 = 0x%08X\n", pi->sh->unit, *reg));
	}
	bcm_unmap_ioreg(reg);

	if (reboot_requested && (hci->lo_check_mode == PHY_HC_LOCHECK_DETECT_WRREG_REBOOT)) {
		PHY_FATAL_ERROR_MESG(("wl%d: Reboot requested in order to raise AVS.\n",
			pi->sh->unit));
		call_usermodehelper(argv[0], argv, envp, UMH_WAIT_PROC);
	}
	return ret;
#else
	return BCME_UNSUPPORTED;
#endif /* defined(BCM_ROUTER) && defined(BCMDRIVER) && !defined(DONGLEBUILD) && !defined(CMWIFI) */
}
#endif	/* RADIO_HEALTH_CHECK || RADIO_HEALTH_CHECK_P1 */
