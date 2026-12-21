/*
 * Wi-Fi Blanking functionality implementation for
 * Broadcom 802.11 Networking Device Driver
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
 * $Id: wlc_blanking.c 879561 2026-09-24 20:13:51Z $
 */
/**
 * @file
 * @brief
 *
 * WiFi Blanking is a functional mechanism used to mute chip-internal signals,
 * thereby reducing or eliminating specific unwanted behavior(s) common to WIFI
 * systems including Access Points (APs).
 * Blanking is not a new concept, existing in part for all Broadcom 802.11n
 * devices.  However, recent advancements such as WiFi6E (6GHz), and advanced
 * spectrum capture (AIR-IQ), have expanded the role of blanking beyond its
 * initial scope.
 *
 *  This file defines the API for WiFi Blanking wireless driver
 *  feature.  The WiFi Blanking feature allows management/userspace software
 *  to configure and test the blanking signaling available on
 *  some Access Point hardware designs.
 */

#include <osl.h>
#include <bcmutils.h>
#include <wlc_pub.h>
#include <wlc.h>
#include <wlc_types.h>
#include <bcmstdlib_s.h>
#include <bcmendian.h>
#include <wlc_blanking.h>
#include <bcmdevs.h>
#include <wlc_iocv.h>
#include <sbchipc.h>
#include <hndpmu.h>
#include <wlc_11h.h>
#include <wlc_bmac.h>
#if defined(DONGLEBUILD)
#include <bcmhme.h>
#include <sbtopcie.h>
#include <bcm_ring.h>
#include <wlc_he.h>
#endif /* DONGLEBUILD */

/* Local tracing (stubbed with NONE) - requires recompile  */
/* Basic Tracing within this file */
#define WL_BLANK	WL_NONE
/* CCA Blanking Tracing (spin off due to heavy verbosity) */
#define WL_BLANKCCA	WL_NONE
/* Extra CCA Blanking Tracing (reduces heavy verbosity by trimming out esoteric stats)  */
#define WL_BLANKCCA_EXT	WL_NONE

/* Default for CCA Stats polling periodic timer */
#define CCA_POLL_DUR_MAX 100  /* 100 msec */
#define CCA_POLL_DUR_MIN  10    /* 10 msecs */
#define CCA_POLL_DUR_DEF  10    /* Default 10 msecs */

/* iovar table */
enum {
	IOV_WIFIBLANK = 1,
	IOV_WIFIBLANK_FAKE_CCA = 2,
	IOV_WIFIBLANK_CCA_POLL_TIMER = 3,
	IOV_WIFIBLANK_CCA_COUNT = 4,
	IOV_WIFIBLANK_LAST
};

static const bcm_iovar_t blanking_iovars[] = {
	{"wifiblank", IOV_WIFIBLANK, IOVF_SET_UP, 0, IOVT_INT32, 0},
	{"blankfakecca", IOV_WIFIBLANK_FAKE_CCA, IOVF_SET_UP, 0, IOVT_INT32, 0}, /* debug */
	{"blankccatimer", IOV_WIFIBLANK_CCA_POLL_TIMER, IOVF_SET_UP, 0, IOVT_INT32, 0}, /* debug */
	{"blankccablanks", IOV_WIFIBLANK_CCA_COUNT, 0, 0, IOVT_INT32, 0}, /* debug */
	{NULL, 0, 0, 0, 0, 0}
};

/* module specific data */
typedef uint16 blanking_flags_t;

/* Rx CCA Blanking specific data */
typedef struct blanking_cca_stats {
	bcm_timer_t *cca_timer;
	uint32 poll_dur_ms;
	cca_ucode_counts_t prev;
	cca_ucode_counts_t mirror;
	bool counts_lock;
	bool read_bmac;
	int32 fake_cca;
	uint32 blanked_count;
} blanking_cca_stats_t;

/* Per-port WiFi Blanking data */
typedef struct wlc_blanking_info {
	blanking_flags_t flags;
	bool radar_warn_msg;
	int32 last_iov_blanked;
	blanking_cca_stats_t cca;
	wlc_info_t *wlc;	/* pointer to main wlc structure */
} wlc_blanking_info_t;

/* local prototypes */
void wlc_blanking_down(void *ctx);
int wlc_blanking_up(wlc_info_t *wlc);
static int _wlc_blanking_up(wlc_blanking_info_t *bi);
static int wlc_blanking_doiovar(void *hdl, uint32 actionid, void *p, uint plen,
	void *a, uint alen, uint vsize, struct wlc_if *wlcif);
static int wlc_blanking_47722(wlc_blanking_info_t *bi, uint32 val);
static int wlc_blanking_437X0(wlc_blanking_info_t *bi, uint32 val);
static int wlc_blanking_438X0(wlc_blanking_info_t *bi, uint32 val);
static int wlc_blanking_phy(wlc_info_t *wlc, blanking_flags_t flags);
static int set_blanking_select_regs(wlc_blanking_info_t *bi, blanking_flags_t flags);
static void wlc_blanking_reset(wlc_blanking_info_t *bi);
static void wlc_blanking_start_cca_timer(wlc_info_t *wlc, uint32 dur_ms, bool periodic);
static void wlc_blanking_stop_cca_timer(wlc_info_t *wlc);
static void wlc_blanking_prime_cca_counts(wlc_blanking_info_t *bi);
static void wlc_blanking_cca_timer(bcm_timer_t *timer);
static void _wlc_blanking_cca_timer(wlc_blanking_info_t *blanking_info);

/* attach/detach */
wlc_blanking_info_t *
BCMATTACHFN(wlc_blanking_attach)(wlc_info_t *wlc)
{
	wlc_blanking_info_t *blanking_info = NULL;

	if (!(blanking_info = (wlc_blanking_info_t *)MALLOCZ(wlc->osh,
		sizeof(wlc_blanking_info_t)))) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			WLCWLUNIT(wlc), __FUNCTION__, MALLOCED(wlc->osh)));
		return NULL;
	}

	/* Save big handle */
	blanking_info->wlc = wlc;

	/* Initialize module variables */
	blanking_info->cca.poll_dur_ms = CCA_POLL_DUR_DEF;
	wlc_blanking_reset(blanking_info);

	/* Create periodic polling timer for cca stats blanking (in ms) */
	if (!(blanking_info->cca.cca_timer = timer_create(wlc->osh, wlc_blanking_cca_timer,
		blanking_info))) {
		WL_ERROR(("blanking_cca_timer init failed\n"));
		goto fail;
	}

	/* register module */
	if (wlc_module_register(wlc->pub, blanking_iovars, "blanking", blanking_info,
		wlc_blanking_doiovar, NULL, NULL, wlc_blanking_down)) {
		WL_ERROR(("wl%d: %s wlc_module_register() failed\n", WLCWLUNIT(wlc), __FUNCTION__));
		goto fail;
	}

	return blanking_info;
fail:
	MODULE_DETACH(blanking_info, wlc_blanking_detach);
	return NULL;
} /* wlc_blanking_attach */

void
BCMATTACHFN(wlc_blanking_detach)(wlc_blanking_info_t *blanking_info)
{
	if (blanking_info == NULL) {
		WL_ERROR(("wl??: Error %s called with NULL blanking pointer!\n", __func__));
	    return;
	}

	if (blanking_info->cca.cca_timer) {
		timer_destroy(blanking_info->cca.cca_timer);
	}

	wlc_module_unregister(blanking_info->wlc->pub, "blanking", blanking_info);
	WL_BLANK(("wl%d: %s wlc_module_unregister()\n",
		WLCWLUNIT(blanking_info->wlc), __FUNCTION__));

	MFREE(blanking_info->wlc->osh, blanking_info, sizeof(wlc_blanking_info_t));
}

/* wlc module hooks */
void
wlc_blanking_down(void *ctx)
{
	wlc_blanking_info_t *bi = (wlc_blanking_info_t *)ctx;
	wlc_info_t *wlc = bi->wlc;
	int rc = BCME_OK;
	/* Turn off timer (chip agnostic) */
	wlc_blanking_stop_cca_timer(wlc);
	WL_BLANK(("wl%d:%s: pub-up %d, clk %d, flags 0x%x\n", WLCWLUNIT(wlc), __FUNCTION__,
		wlc->pub->up, wlc->clk, bi->flags));
	/* Disable Blanking Select register(s) while down (chip-top specific) */
	if (bi->flags) {
		rc = set_blanking_select_regs(bi, WLC_TXBLANK_RESET);
		if (rc != BCME_OK) {
			WL_ERROR(("wl%d:%s Error resetting Blanking Regs %d - Ignored\n",
				WLCWLUNIT(wlc), __FUNCTION__, rc));
		}
	}
}

int wlc_blanking_up(wlc_info_t *wlc)
{
	wlc_blanking_info_t *bi = wlc->blanking_info;
	int rc = BCME_OK;
	WL_BLANK(("wl%d:%s: pub-up %d, clk %d, flags 0x%x\n", WLCWLUNIT(wlc), __FUNCTION__,
		wlc->pub->up, wlc->clk, bi->flags));
	/* Restore phy configuration, if any, upon "up" */
	if (bi->flags) {
		/* Restore user config after down */
		rc = _wlc_blanking_up(bi);
	}
	return rc;
}

static int _wlc_blanking_up(wlc_blanking_info_t *bi)
{
	wlc_info_t * wlc;
	int rc;
	ASSERT(bi != NULL);
	wlc = bi->wlc;
	ASSERT(wlc != NULL);
	ASSERT(wlc->pub->up);
	/* Restore Blanking Select configuration */
	rc = set_blanking_select_regs(bi, bi->flags);
	if (rc != BCME_OK) {
		WL_ERROR(("wl%d:%s Error resetting Blanking Regs %d - Ignored\n",
			WLCWLUNIT(wlc), __FUNCTION__, rc));
	}
	/* Restore phy configuration */
	rc = wlc_blanking_phy(wlc, bi->flags);
	WL_BLANK(("wl%d:%s  Set PHY rc:%d (pub-up %d, clk %d, flags 0x%x)\n",
		WLCWLUNIT(wlc), __FUNCTION__, rc, wlc->pub->up, wlc->clk, bi->flags));
	return rc;
}

static int
wlc_blanking_doiovar(void *hdl, uint32 actionid,
	void *p, uint plen, void *a, uint alen, uint vsize, struct wlc_if *wlcif)
{
	wlc_blanking_info_t *blanking_info = hdl;
	wlc_info_t * wlc = blanking_info->wlc;
	int32 int_val = 0;
	uint32 *ret = (uint32 *)a;
	int err = BCME_OK;
	UNUSED_PARAMETER(wlc); /* unused if tracing is disabled */

	if (plen >= (int)sizeof(int_val)) {
		(void)memcpy_s(&int_val, sizeof(int_val), p, sizeof(int_val));
	}

	switch (actionid) {
	case IOV_SVAL(IOV_WIFIBLANK):
	{
		WL_BLANK(("\nSet WIFIBLANK: %d/0x%x\n", int_val, (uint32)int_val));
		if (EMBEDDED_2x2BE_320MHZ_CORE(wlc->pub->sih->chip))  {
			err = wlc_blanking_47722(blanking_info, (uint32)int_val);
		} else if (BCM6726_CHIP(wlc->pub->sih->chip)) {
			err = wlc_blanking_437X0(blanking_info, (uint32)int_val);
		} else if (BCM6718_CHIP(wlc->pub->sih->chip)) {
			err = wlc_blanking_438X0(blanking_info, (uint32)int_val);
		} else {
			err = BCME_UNSUPPORTED;
		}
		break;
	}

	case IOV_GVAL(IOV_WIFIBLANK):
	{
		*ret = blanking_info->flags;
		break;
	}

	case IOV_SVAL(IOV_WIFIBLANK_FAKE_CCA):
	{
#if defined(BCMDBG)
		if (int_val >= 0 && int_val <= 250) {
			blanking_info->cca.fake_cca = int_val;
		} else {
			err = BCME_RANGE;
		}
#else
		err = BCME_UNSUPPORTED;
#endif /* BCMDBG */
		break;
	}

	case IOV_GVAL(IOV_WIFIBLANK_CCA_POLL_TIMER):
		*ret = (uint32)blanking_info->cca.poll_dur_ms;
		break;
	case IOV_SVAL(IOV_WIFIBLANK_CCA_POLL_TIMER):
		if ((int_val >= CCA_POLL_DUR_MIN) && (int_val <= CCA_POLL_DUR_MAX)) {
			blanking_info->cca.poll_dur_ms = int_val;
		} else {
			err = BCME_RANGE;
		}
		break;

	case IOV_GVAL(IOV_WIFIBLANK_CCA_COUNT):
		*ret = (uint32)blanking_info->cca.blanked_count;
		break;
	case IOV_SVAL(IOV_WIFIBLANK_CCA_COUNT):
		blanking_info->cca.blanked_count = 0;
		break;

	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
} /* wlc_blanking_doiovar */

/*  wlc_blanking_reset - reset all s/w related counters, etc.
 */
static void
wlc_blanking_reset(wlc_blanking_info_t *bi)
{
	ASSERT(bi);
#if defined(BCMDBG)
	bi->cca.fake_cca = 0;
#endif /* BCMDBG */
	bi->radar_warn_msg = TRUE;
	bi->last_iov_blanked = 0;
	if ((bi->cca.poll_dur_ms > CCA_POLL_DUR_MAX) ||
		(bi->cca.poll_dur_ms < CCA_POLL_DUR_MIN)) {
		bi->cca.poll_dur_ms = CCA_POLL_DUR_DEF; /* 10 msecs */
	}
	bi->cca.counts_lock = FALSE;
	bi->cca.read_bmac = FALSE;
	bi->cca.blanked_count = 0;
}

static int
wlc_blanking_phy(wlc_info_t *wlc, blanking_flags_t flags)
{
	int32 iov_val, ret;
	wlc_blanking_info_t *bi = wlc->blanking_info;
	ASSERT(bi);

	/* Enable blanking freezes radar detection.
	*/
	iov_val =  (flags & WLC_TXBLANK_RADAR) ? 1 : 0;
	ret = wlc_iovar_op(wlc, "phy_radar_txblanking_en", NULL, 0, &iov_val,
		sizeof(iov_val), IOV_SET, NULL);
	WL_BLANK(("wl%d: IOV(phy_radar_txblanking_en %d) returned %d/%s\n",
		WLCWLUNIT(wlc), (int)iov_val, ret, (ret == BCME_OK) ? "OK" : "FAILED"));
	/* Show warning message upon activation of radar blanking in DFS mode */
	if (wlc_11h_get_spect(wlc->m11h) != SPECT_MNGMT_OFF) {
		if ((flags & WLC_TXBLANK_RADAR)) {
			if ((bi ->radar_warn_msg == TRUE) && (ret == BCME_OK)) {
				WL_ERROR(("wl%d: Warning: Radar blanking may affect DFS testing.\n",
					WLCWLUNIT(wlc)));
				bi->radar_warn_msg = FALSE;
			}
		} else {
			/* Warn next time radar blanking is enabled */
			bi->radar_warn_msg = TRUE;
		}
	}

	/* Enable blanking discards noise measurements.
	*/
	iov_val =  (flags & WLC_TXBLANK_NOISE) ? 1 : 0;
	ret = wlc_iovar_op(wlc, "phy_knoise_blanking_en", NULL, 0, &iov_val,
		sizeof(iov_val), IOV_SET, NULL);
	WL_BLANK(("wl%d: IOV(phy_knoise_blanking_en %d) returns %d/%s\n",
		WLCWLUNIT(wlc), (int)iov_val, ret, (ret == BCME_OK) ? "OK" : "FAILED"));

	/* Enable blanking spectrum/FFT captures as contaminated.
	*/
	/* Spectrum blanking is fixed-on by default */

	/* Enable blanking counters/statistics (managed by the PHY's radar block)
	 *  when any blanking input is enabled.
	*/
	iov_val =  (flags &  (WLC_TXBLANK_EXTBLANKIN_2G  | WLC_TXBLANK_EXTBLANKIN_5G  |
		WLC_TXBLANK_EXTBLANKIN_6G  | WLC_TXBLANK_INTBLANKIN)) ? 1 : 0;
	ret = wlc_iovar_op(wlc, "phy_radar_txblanking_counter_en", NULL, 0, &iov_val,
		sizeof(iov_val), IOV_SET, NULL);
	WL_BLANK(("wl%d: IOV(phy_radar_txblanking_counter_en %d) returned %d/%s\n",
		WLCWLUNIT(wlc), (int)iov_val, ret, (ret == BCME_OK) ? "OK" : "FAILED"));

	return BCME_OK;
} /* wlc_blanking_phy */

/* set_blanking_select_regs
* Configure BLANKING SLECT Register(s)  chip-internal  -external paths
*/
static int
set_blanking_select_regs(wlc_blanking_info_t *bi, blanking_flags_t flags)
{
	wlc_info_t *wlc = bi->wlc;
	uint32 pmu_mask, pmu_val;
	uint32  ret = BCME_UNSUPPORTED;
	uint16 chipId;
	ASSERT(wlc);
	chipId = wlc->pub->sih->chip;
	WL_BLANK(("wl%d:%s chipId 0x%04x/%d\n",
		WLCWLUNIT(wlc), __func__, chipId, chipId));

	switch (chipId) {
	CASE_BCM6726_CHIP: /* 6726/43720/43740 */
		/* 43740(6726)-family use WLAN GPIO Pins for Blanking I/O
		* GPIO 14 = tx_active (output) TxActive [2G, 5G or 6G]bcm943720_mclx/bcm943740x
		* GPIO 15 = radardet external blanking 0 (input) BlankIn.Ext[5G] bcm943720/40_mclx
		* bsc_scl = radardet external blanking 1 (input) BlankIn.Ext[2G] bcm943720/40_mclx
		* bsc_sda = radardet external blanking 2 (input) BlankIn.Ext[6G] bcm943720/40_mclx
		*/
		pmu_mask = PMU_6726_CC1_BLNK_ALL;
		pmu_val = 0;
		if (flags & WLC_TXBLANK_TXACTIVE_EXT) {
			/* On the BCM943720MCLX/BCM943740[X] board, tx_active external output
			* is switched, via a D-Flip-Flop, based on GPIO5's "band select" to
			* be 2G or 5G+6G.
			* 2G_TX_ACTIVE_OUT appears on the PCIE M2 connnector pin[44]
			* 5G_6G_TX_ACTIVE_OUT appears on the PCIE M2 connnector pin[48]
			*/
			pmu_val |= PMU_6726_CC1_TXACTV_EXT_MODE_MASK;
		}
		if (flags & WLC_TXBLANK_TXACTIVE_INT) {
			// N/A
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_2G) {
			// GPIO BSC_SCL
			pmu_val |= PMU_6726_CC1_RADARDET_BLNK_EXT_MODE_1 |
				PMU_6726_CC1_RADARDET_BLNK_EXT_MASK_1;
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_5G) {
			// GPIO 15
			pmu_val |= PMU_6726_CC1_RADARDET_BLNK_EXT_MODE_0 |
				PMU_6726_CC1_RADARDET_BLNK_EXT_MASK_0;
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_6G) {
			// GPIO BSC_SDA
			pmu_val |= PMU_6726_CC1_RADARDET_BLNK_EXT_MODE_2 |
				PMU_6726_CC1_RADARDET_BLNK_EXT_MASK_2;
		}
		if (flags & WLC_TXBLANK_INTBLANKIN) {
			// N/A
		}
		WL_BLANK(("wl%d: BLANKING SLECT pmu in mask/val 0x%08x/0x%08x\n",
			WLCWLUNIT(wlc), pmu_mask, pmu_val));
		ret  = si_pmu_chipcontrol(wlc->pub->sih, PMU_CHIPCTL1, pmu_mask, pmu_val);
		WL_BLANK(("wl%d: BLANKING SLECT pmu out 0x%08x\n", WLCWLUNIT(wlc), ret));
		ret = BCME_OK;
		break;

	CASE_EMBEDDED_2x2BE_320MHZ_CORE: /* 6765 */
		/* GPIO PINS/PINMUX - PinMux setup in devcie tree (947722EAP.dts) */
		pmu_mask = PMU_6765_CC5_BLNK_ALL;
		pmu_val = 0;
		if (flags & WLC_TXBLANK_TXACTIVE_EXT) {
			pmu_val |= PMU_6765_CC5_TXACTV_EXT_MODE_SEL;
		}
		if (flags & WLC_TXBLANK_TXACTIVE_INT) {  // 2G Slice to slice
			pmu_val |= PMU_6765_CC5_TXACTV_INT_MODE_SEL;
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_2G) {
			/* 47722  usage convention: 2G is internal, slice to slice */
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_5G) {
			pmu_val |= PMU_6765_CC5_RADARDET_BLNK_BUS_MASK_0;
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_6G) {
			pmu_val |= PMU_6765_CC5_RADARDET_BLNK_BUS_MASK_1;
		}
		if (flags & WLC_TXBLANK_INTBLANKIN) {  // 2G Slice to slice
			pmu_val |= PMU_6765_CC5_RADARDET_BLNK_BUS_MASK_2;
		}
		WL_BLANK(("wl%d: BLANKING SLECT pmu in 0x%08x, 0x%08x\n",
			WLCWLUNIT(wlc), pmu_mask, pmu_val));
		ret  = si_pmu_chipcontrol(wlc->pub->sih, PMU_CHIPCTL5, pmu_mask, pmu_val);
		WL_BLANK(("wl%d: BLANKING SLECT pmu out 0x%08x\n", WLCWLUNIT(wlc), ret));
		ret = BCME_OK;
		break;

	CASE_BCM6718_CHIP: /* 6718/438x0 */
		/* 6718/438x0-family use WLAN GPIO Pins for Blanking I/O
		* GPIO 14 = tx_active (output) TxActive [2G, 5G or 6G]
		* GPIO 15 = radardet external blanking 0 (input) BlankIn.Ext
		* On multi-band designs with multiple external blanking inputs,
		* e.g., BCM43840, the following paradigm applies:
		*		GPIO 15 = radardet ext blanking 0 (input) BlankIn.Ext[5G]
		*		bsc_scl = radardet ext blanking 1 (input) BlankIn.Ext[2G]
		*		bsc_sda = radardet ext blanking 2 (input) BlankIn.Ext[6G]
		*/
		pmu_mask = PMU_6718_CC1_BLNK_ALL;
		pmu_val = 0;
		if (flags & WLC_TXBLANK_TXACTIVE_EXT) {
			// GPIO 14
			pmu_val |= PMU_6718_CC1_TXACTV_EXT_MODE_MASK;
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_2G) {
			// GPIO BSC_SCL
			pmu_val |= PMU_6718_CC1_RADARDET_BLNK_EXT_MODE_1 |
				PMU_6718_CC1_RADARDET_BLNK_EXT_MASK_1;
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_5G) {
			// GPIO 15
			pmu_val |= PMU_6718_CC1_RADARDET_BLNK_EXT_MODE_0 |
				PMU_6718_CC1_RADARDET_BLNK_EXT_MASK_0;
		}
		if (flags & WLC_TXBLANK_EXTBLANKIN_6G) {
			// GPIO BSC_SDA
			pmu_val |= PMU_6718_CC1_RADARDET_BLNK_EXT_MODE_2 |
				PMU_6718_CC1_RADARDET_BLNK_EXT_MASK_2;
		}
		WL_BLANK(("wl%d: BLANKING SLECT pmu in mask/val 0x%08x/0x%08x\n",
			WLCWLUNIT(wlc), pmu_mask, pmu_val));
		ret  = si_pmu_chipcontrol(wlc->pub->sih, PMU_CHIPCTL1, pmu_mask, pmu_val);
		WL_BLANK(("wl%d: BLANKING SLECT pmu out 0x%08x\n", WLCWLUNIT(wlc), ret));
		ret = BCME_OK;
		break;

	CASE_BCM6711_CHIP: /* 43730/6711, fallthrough */
		/* The 43730/6711 only supports Blanking on the Aux scan core */
	default:
		WL_ERROR(("wl%d:%s Error - bad chipId %d/0x%04x\n",
			WLCWLUNIT(wlc), __FUNCTION__, chipId, chipId));
		break;
	} // switch
	return ret;
} /* set_blanking_select_regs */

static int
wlc_blanking_47722(wlc_blanking_info_t *bi, uint32 val)
{
	wlc_info_t *wlc = bi->wlc;
	uint32  ret;

	if (!EMBEDDED_2x2BE_320MHZ_CORE(wlc->pub->sih->chip)) {
		WL_BLANK(("%s: unsupported on core %d\n", __FUNCTION__, wlc->pub->corerev));
		return BCME_UNSUPPORTED;
	}

	/* All checks passed, save new options for this chip */
	WL_BLANK(("wl%d:%s wlc_blanking was 0x%08x now 0x%08x\n",
		WLCWLUNIT(wlc), __FUNCTION__, bi->flags, val));
	bi->flags = (blanking_flags_t)val;

	/* RESET - Nothing special for 47722  */
	if (val == WLC_TXBLANK_RESET) {
		wlc_blanking_reset(bi);
		wlc_blanking_stop_cca_timer(wlc);
	}

	/* Configure Blanking Select register for GPIO, etc.
	*   47722/6765 has internal and external blanking paths.
	*   External.Blanking.In GPIOs also require PinMux config via device tree (947722EAP.dts)
	*/
	ret = set_blanking_select_regs(bi, bi->flags);
	if (ret != BCME_OK) {
		/* Proforma error, keep going */
		WL_ERROR(("%d:%s Error set_blanking_select_regs ret %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
	}

	/* TX BLANKING OPTIONS - Enable chip-internal  features
	 *	Radar TxBlanking
	 *	Noise Measurement TxBlanking
	 *	Spectrum Capture TxBlanking
	 *	Scan TxBlanking
	 */
	// if (val & WLC_TXBLANK_RADAR) { }
	// if (val & WLC_TXBLANK_NOISE) { }
	// if (val & WLC_TXBLANK_SPECTRUM) { }
	/* Pass RADAR NOISE & SPECTRUM external blanking to phy driver */
	ret = wlc_blanking_phy(wlc, bi->flags);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d:%s Blanking error setting phy %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
	}

	if (val & WLC_TXBLANK_SCAN) {
		// N/A
	}

	/* RX BLANKING OPTIONS - Enable chip-internal features
	 *     Blank Bad Rx Frames
	 *     Blank CCA Measurements
	 */
	if (val & WLC_RXBLANK_FCS) {
		// tbd
	}
	if (val & WLC_RXBLANK_CCA) {
		/* periodic timer every poll_dur_ms ms */
	    wlc_blanking_start_cca_timer(wlc, bi->cca.poll_dur_ms, TRUE);
	}
	return BCME_OK;
} /* wlc_blanking_47722 */

static int
wlc_blanking_437X0(wlc_blanking_info_t *bi, uint32 val)
{
	wlc_info_t *wlc = bi->wlc;
	uint32  ret;

	if (!BCM6726_CHIP(wlc->pub->sih->chip)) {
		WL_BLANK(("%s: unsupported on core %d\n", __FUNCTION__, wlc->pub->corerev));
		return BCME_UNSUPPORTED;
	}

	/* All checks passed, save new options for this chip */
	WL_BLANK(("wl%d:%s wlc_blanking was 0x%08x now 0x%08x\n",
		WLCWLUNIT(wlc), __FUNCTION__, bi->flags, val));
	bi->flags = (blanking_flags_t)val;

	/* RESET - Nothing special for 437X0 radio chips */
	if (val == WLC_TXBLANK_RESET) {
		wlc_blanking_reset(bi);
		wlc_blanking_stop_cca_timer(wlc);
	}

	/* Configure Blanking Select register for GPIO, etc.
	 * 43740(6726)-family use WLAN GPIO Pins for Blanking I/O
	 */
	ret = set_blanking_select_regs(bi, bi->flags);
	if (ret != BCME_OK) {
		/* Proforma error, keep going */
		WL_ERROR(("%d:%s Error set_blanking_select_regs ret %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
	}

	/* TX BLANKING OPTIONS - Enable chip-internal  features
	 *	Radar TxBlanking
	 *	Noise Measurement TxBlanking
	 *	Spectrum Capture TxBlanking
	 *	Scan TxBlanking
	 */
	// if (val & WLC_TXBLANK_RADAR) { }
	// if (val & WLC_TXBLANK_NOISE) { }
	// if (val & WLC_TXBLANK_SPECTRUM) { }
	/* Pass RADAR NOISE & SPECTRUM external blanking to phy driver */
	ret = wlc_blanking_phy(wlc, bi->flags);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d:%s Blanking error setting phy %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
	}

	if (val & WLC_TXBLANK_SCAN) {
		// N/A
	}

	/* RX BLANKING OPTIONS - Enable chip-internal  features
	 *     Blank Bad Rx Frames
	 *     Blank CCA Measurements
	 */
	if (val & WLC_RXBLANK_FCS) {
		// TBD
	}
	if (val & WLC_RXBLANK_CCA) {
		/* periodic timer every poll_dur_ms ms */
		wlc_blanking_start_cca_timer(wlc, bi->cca.poll_dur_ms, TRUE);
	}
	return BCME_OK;
} /* wlc_blanking_437X0 */

static int
wlc_blanking_438X0(wlc_blanking_info_t *bi, uint32 val)
{
	wlc_info_t *wlc = bi->wlc;
	uint32  ret;

    /* 6718/438x0 are the Retail/Enterprise variants */
	if (!BCM6718_CHIP(wlc->pub->sih->chip)) {
		WL_BLANK(("%s: unsupported on core %d\n", __FUNCTION__, wlc->pub->corerev));
		return BCME_UNSUPPORTED;
	}

	/* All checks passed, save new options for this chip */
	WL_BLANK(("wl%d:%s wlc_blanking was 0x%08x now 0x%08x\n",
		WLCWLUNIT(wlc), __FUNCTION__, bi->flags, val));
	bi->flags = (blanking_flags_t)val;

	/* RESET - Nothing unique to reset on 438x0/6718 radio chips */
	if (val == WLC_TXBLANK_RESET) {
		wlc_blanking_reset(bi);
		wlc_blanking_stop_cca_timer(wlc);
	}

	/* Configure Blanking Select register for GPIO, etc.
	 * 6718-family use WLAN GPIO Pins for Blanking I/O
	 */
	ret = set_blanking_select_regs(bi, bi->flags);
	if (ret != BCME_OK) {
		/* Proforma error, keep going */
		WL_ERROR(("%d:%s Error set_blanking_select_regs ret %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
	}

	/* TX BLANKING OPTIONS - Enable chip-internal  features
	 *	Radar TxBlanking
	 *	Noise Measurement TxBlanking
	 *	Spectrum Capture TxBlanking
	 *	Scan TxBlanking
	 */
	// if (val & WLC_TXBLANK_RADAR) { }
	// if (val & WLC_TXBLANK_NOISE) { }
	// if (val & WLC_TXBLANK_SPECTRUM) { }
	/* Pass RADAR NOISE & SPECTRUM external blanking to phy driver */
	ret = wlc_blanking_phy(wlc, bi->flags);
	if (ret != BCME_OK) {
		WL_ERROR(("wl%d:%s Blanking error setting phy %d\n",
			WLCWLUNIT(wlc), __FUNCTION__, ret));
	}

	if (val & WLC_TXBLANK_SCAN) {
		// N/A
	}

	/* RX BLANKING OPTIONS - Enable chip-internal  features
	 *     Blank Bad Rx Frames
	 *     Blank CCA Measurements
	 */
	if (val & WLC_RXBLANK_FCS) {
		// N/A - Handled by MAC's CSMA/CD protocol
	}
	if (val & WLC_RXBLANK_CCA) {
		/* periodic timer every poll_dur_ms ms */
		wlc_blanking_start_cca_timer(wlc, bi->cca.poll_dur_ms, TRUE);
	}
	return BCME_OK;
} /* wlc_blanking_438X0 */

bool
wlc_blanking_is_cca_blanked(wlc_info_t *wlc, cca_ucode_counts_t *cca_stats)
{
	wlc_blanking_info_t *bi;
	ASSERT(wlc);
	bi = wlc->blanking_info;
	ASSERT(bi);

	/* Want fresh stats for blanking cca timer calls */
	if (bi->cca.read_bmac) {
		bi->cca.read_bmac = FALSE;
		return FALSE;
	}

	/* If malfunction or option is off, or not initialized, don't use blanked stats */
	if (!(bi->flags & WLC_RXBLANK_CCA)) {
		return FALSE;
	}

	if (bi->cca.counts_lock) {
		WL_ERROR(("wl%d:%s ERROR cca_counts lock %d - Ignore\n ",
			WLCWLUNIT(wlc), __func__, bi->cca.counts_lock));
	}

	/* Report blanked stats (MAC stats less any samples that were taken while blanked */
	ASSERT(cca_stats);
	*cca_stats = bi->cca.mirror;

	return TRUE;
} /* wlc_blanking_isblanked */

static void
wlc_blanking_cca_timer(bcm_timer_t *timer)
{
	wlc_blanking_info_t *blanking_info = (wlc_blanking_info_t*)timer_get_context(timer);
	_wlc_blanking_cca_timer(blanking_info);
}

static void
wlc_blanking_start_cca_timer(wlc_info_t *wlc, uint32 dur_ms, bool periodic)
{
	wlc_blanking_info_t *bi = wlc->blanking_info;
	ASSERT(bi);

	if (timer_start_ms_if_inactive(bi->cca.cca_timer, dur_ms, periodic) == TRUE) {
		WL_BLANK(("wl%d:%s Starting CCA timer\n", WLCWLUNIT(wlc), __func__));
		wlc_blanking_prime_cca_counts(bi);
	}
}

static void wlc_blanking_prime_cca_counts(wlc_blanking_info_t *bi)
{
	WL_BLANK(("wl%d:%s priming CCA\n", WLCWLUNIT(bi->wlc), __func__));
	/* Want fresh stats for the first blanking cca timer calls */
	/* read current cca stats from ucode/shmem */
	bi->cca.read_bmac = TRUE;
	wlc_bmac_cca_stats_read(bi->wlc->hw, &bi->cca.mirror);
	/* Previous starts in sync with the mirror for delta detection */
	bi->cca.prev = bi->cca.mirror;
	bi->cca.read_bmac = FALSE;
}

static void wlc_blanking_stop_cca_timer(wlc_info_t *wlc)
{
	wlc_blanking_info_t *bi = wlc->blanking_info;
	ASSERT(bi);
	timer_stop(bi->cca.cca_timer);
	WL_BLANK(("wl%d:%s Stopped CCA timer\n", WLCWLUNIT(wlc), __func__));
}

static void
_wlc_blanking_cca_timer(wlc_blanking_info_t *bi)
{
	int32 iov_val, iov_ret;
	wlc_info_t *wlc = bi->wlc;
	cca_ucode_counts_t latest, delta;

	iov_ret = wlc_iovar_op(wlc, "phy_radar_txblanked", NULL, 0, &iov_val,
		sizeof(iov_val), IOV_GET, NULL);
	WL_BLANKCCA(("wl%d:%s phy_radar_txblanked = %d,  iov_ret = %s\n",
		WLCWLUNIT(wlc), __func__, (int)iov_val,
		(iov_ret == BCME_OK) ? "OK" : "FAILED"));

	if (iov_ret != BCME_OK) {
		WL_ERROR(("wl%d:%s():%d IOV_PHY_RADAR_BLANK returned ERROR %d (%d)\n",
			WLCWLUNIT(wlc), __FUNCTION__, __LINE__, iov_ret, iov_val));
		return;
	}

	/* Want fresh stats for blanking cca timer calls */
	bi->cca.read_bmac = TRUE;
	/* read cca stats from ucode/shmem */
	wlc_bmac_cca_stats_read(wlc->hw, &latest);
	bi->cca.read_bmac = FALSE;

#if defined(BCMDBG)
		if (bi->cca.fake_cca) {
			bi->cca.fake_cca--;
			WL_BLANKCCA(("wl%d:%s():Fake BLANK (%d remain)\n",
				WLCWLUNIT(wlc), __func__, bi->cca.fake_cca));
			iov_val = 10 + bi->last_iov_blanked;
		}
#endif /* BCMDBG */

	// update current with latest updates
	bi->cca.counts_lock = TRUE;

	/* If Blanking is active */
	if (iov_ret == BCME_OK && (iov_val != 0) && (iov_val != bi->last_iov_blanked)) {
		/* Blanking event - update "current" mirror, without the latest MAC updates
				current = current;
				 previous = latest (done below)
		  */
#if defined(BCMDBG)
		if (bi->cca.fake_cca) {
			WL_BLANKCCA(("wl%d:%s FAKE BLANK! (%d remain)\n",
				WLCWLUNIT(wlc), __func__, bi->cca.fake_cca));
		}
#endif /* BCMDBG */
		WL_BLANKCCA(("wl%d:%s  BLANKED (%d/%d) Update CCA mac/previous/mirror:\n"
			"\t usecs %d/%d/%d\n", WLCWLUNIT(wlc), __func__,
			iov_val, bi->last_iov_blanked,
			latest.usecs, bi->cca.prev.usecs, bi->cca.mirror.usecs));

		bi->cca.blanked_count += 1;
		bi->cca.mirror.usecs = latest.usecs;
		// previous = latest, is done below
	}  else  {  /* Else Blanking NOT active */
		/* update "current" stats mirror with latest MAC updates:
				delta = lastest - prev;
				current += delta;
				 previous = latest (done below)
		  */
		// Keep timer up to date
		bi->cca.mirror.usecs = latest.usecs;

		// Calculate deltas -- updates since last poll -- with no rollover
		delta.txdur = latest.txdur - bi->cca.prev.txdur;
		delta.ibss = latest.ibss - bi->cca.prev.ibss;
		delta.obss = latest.obss - bi->cca.prev.obss;
		delta.noctg = latest.noctg - bi->cca.prev.noctg;
		delta.nopkt = latest.nopkt - bi->cca.prev.nopkt;
		delta.PM = latest.PM - bi->cca.prev.PM;
		delta.wifi = latest.wifi - bi->cca.prev.wifi;
		WL_BLANKCCA(("wl%d:%s update Not Blanked mac/previous/delta/mirror:\n"
			"\t usecs \t%d/%d/%d/%d\n"
			"\t txdur \t%d/%d/%d/%d\n"
			"\t ibss \t%d/%d/%d/%d\n"
			"\t obss \t%d/%d/%d/%d\n"
			"\t noctg \t%d/%d/%d/%d\n"
			"\t nopkt \t%d/%d/%d/%d\n"
			"\t PM  \t%d/%d/%d/%d\n "
			"\t wifi \t%d/%d/%d/%d\n ",
			WLCWLUNIT(wlc), __func__,
			latest.usecs, bi->cca.prev.usecs, 0, bi->cca.mirror.usecs,
			latest.txdur, bi->cca.prev.txdur, delta.txdur, bi->cca.mirror.txdur,
			latest.ibss, bi->cca.prev.ibss, delta.ibss, bi->cca.mirror.ibss,
			latest.obss, bi->cca.prev.obss, delta.obss, bi->cca.mirror.obss,
			latest.noctg, bi->cca.prev.noctg, delta.noctg, bi->cca.mirror.noctg,
			latest.nopkt, bi->cca.prev.nopkt, delta.nopkt, bi->cca.mirror.nopkt,
			latest.wifi, bi->cca.prev.PM, delta.PM, bi->cca.mirror.PM,
			latest.wifi, bi->cca.prev.wifi, delta.wifi, bi->cca.mirror.wifi));

		// Freshen up the current mirror
		bi->cca.mirror.txdur += delta.txdur;
		bi->cca.mirror.ibss += delta.ibss;
		bi->cca.mirror.obss += delta.obss;
		bi->cca.mirror.noctg += delta.noctg;
		bi->cca.mirror.nopkt += delta.nopkt;
		bi->cca.mirror.PM += delta.PM;
		bi->cca.mirror.wifi += delta.wifi;
		WL_BLANKCCA(("wl%d:%s mirror now:\n"
			"\t usecs %d  txdur %d ibss %d obss %d\n"
			"\t noctg %d nopkt %d PM  %d  wifi %d\n",
			WLCWLUNIT(wlc), __func__,
			bi->cca.mirror.usecs, bi->cca.mirror.txdur,
			bi->cca.mirror.ibss, bi->cca.mirror.obss,
			bi->cca.mirror.noctg, bi->cca.mirror.nopkt,
			bi->cca.mirror.PM, bi->cca.mirror.wifi));

#if defined(WL_SCAN_MEASUREMENT) || defined(WL_RXTX_UTILIZATION)
		bi->cca.mirror.txop += (latest.txop - bi->cca.prev.txop);
		bi->cca.mirror.gdtxdur += (latest.gdtxdur - bi->cca.prev.gdtxdur);
		bi->cca.mirror.bdtxdur += (latest.bdtxdur - bi->cca.prev.bdtxdur);
		bi->cca.mirror.slot_time_txop = latest.slot_time_txop;
		WL_BLANKCCA_EXT(("current txrx utils mac/mirror\n"
			"\t txop %d/%d gdtxdur %d/%d bdtxdur %d/%d  slot_time %d/%d\n",
			latest.txop, bi->cca.mirror.txop,
			latest.gdtxdur, bi->cca.mirror.gdtxdur,
			latest.bdtxdur, bi->cca.mirror.bdtxdur,
			latest.slot_time_txop, bi->cca.mirror.slot_time_txop));
#endif /* WL_SCAN_MEASUREMENT || WL_RXTX_UTILIZATION */
#if defined(ISID_STATS) || defined(WL_SCAN_MEASUREMENT) || defined(WL_RXTX_UTILIZATION)
		bi->cca.mirror.crsglitch += (latest.crsglitch - bi->cca.prev.crsglitch);
		bi->cca.mirror.badplcp += (latest.badplcp - bi->cca.prev.badplcp);
		bi->cca.mirror.bphy_crsglitch += (latest.bphy_crsglitch -
			bi->cca.prev.bphy_crsglitch);
		bi->cca.mirror.bphy_badplcp += (latest.bphy_badplcp -
			bi->cca.prev.bphy_badplcp);
		WL_BLANKCCA_EXT(("current ISID: mac/mirror:\n"
			"\t crsglitch %d/%d badplcp %d/%d\n"
			"\tbphy_crsglitch %d/%d bphy_badplcp %d/%d\n",
			latest.crsglitch, bi->cca.mirror.crsglitch,
			latest.badplcp, bi->cca.mirror.badplcp,
			latest.bphy_crsglitch, bi->cca.mirror.bphy_crsglitch,
			latest.bphy_badplcp, bi->cca.mirror.bphy_badplcp));
#endif /* ISID_STATS || WL_SCAN_MEASUREMENT || WL_RXTX_UTILIZATION */
#if (defined(WL_PROT_OBSS) || defined(WL_RXTX_UTILIZATION))
		bi->cca.mirror.rxdrop20s += (latest.rxdrop20s - bi->cca.prev.rxdrop20s);
		bi->cca.mirror.rx20s += (latest.rx20s - bi->cca.prev.rx20s);
		bi->cca.mirror.sec_rssi_hist_hi += (latest.sec_rssi_hist_hi -
			bi->cca.prev.sec_rssi_hist_hi);
		bi->cca.mirror.sec_rssi_hist_med += (latest.sec_rssi_hist_med -
			bi->cca.prev.sec_rssi_hist_med);
		bi->cca.mirror.sec_rssi_hist_low += (latest.sec_rssi_hist_low -
			bi->cca.prev.sec_rssi_hist_low);
		bi->cca.mirror.rxcrs_pri += (latest.rxcrs_pri - bi->cca.prev.rxcrs_pri);
		bi->cca.mirror.rxcrs_sec20 += (latest.rxcrs_sec20 - bi->cca.prev.rxcrs_sec20);
		bi->cca.mirror.rxcrs_sec40 += (latest.rxcrs_sec40 - bi->cca.prev.rxcrs_sec40);
		WL_BLANKCCA_EXT(("current Prot OBSS: mac/mirror:\n"
			"\t rxdrop20s %d/%d rx20s %d/%d\n"
			"\t sec_rssi_hist_hi %d/%d  sec_rssi_hist_med %d/%d "
			"sec_rssi_hist_low %d/%d\n"
			"\t rxcrs_pri %d/%d rxcrs_sec20 %d/%d rxcrs_sec40 %d/%d\n",
			latest.rxdrop20s, bi->cca.mirror.rxdrop20s,
			latest.rx20s, bi->cca.mirror.rx20s,
			latest.sec_rssi_hist_hi, bi->cca.mirror.sec_rssi_hist_hi,
			latest.sec_rssi_hist_med, bi->cca.mirror.sec_rssi_hist_med,
			latest.sec_rssi_hist_low, bi->cca.mirror.sec_rssi_hist_low,
			latest.rxcrs_pri, bi->cca.mirror.rxcrs_pri,
			latest.rxcrs_sec20, bi->cca.mirror.rxcrs_sec20,
			latest.rxcrs_sec40, bi->cca.mirror.rxcrs_sec40));
#endif /* defined(WL_PROT_OBSS) || defined(WL_RXTX_UTILIZATION) */
	} /* Blanking NOT active */

	/* Latest stats are the new previous */
	bi->cca.prev = latest;
	bi->cca.counts_lock = FALSE;

	/* Save last read blanking count from the phy - -needs to be dbounced out if
	   this timer is faster that the phy timer
	*/
	bi->last_iov_blanked = iov_val;
}
