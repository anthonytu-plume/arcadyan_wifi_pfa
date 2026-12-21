/*
 * Public H/W info of
 * Broadcom 802.11bang Networking Device Driver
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
 * $Id: wlc_hw.c 876773 2026-08-03 02:58:14Z $
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <sbhnddma.h>
#include <hnddma.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_bsscfg.h>
#include <wlc.h>
#include <wlc_hw.h>
#include <wlc_hw_priv.h>
#include <wlc_bmac.h>
#include <wlc_dump.h>
#include <phy_dbg_api.h>
#include <pcicfg.h>

#if defined(WL_FIS_DUMP) && !defined(DONGLEBUILD)
#include <wlc_fis.h>
#endif /* WL_FIS_DUMP && !DONGLEBUILD */

/* local functions */
#if defined(BCMDBG)
static int wlc_hw_dump(void *ctx, struct bcmstrbuf *b);
#endif

wlc_hw_info_t *
BCMATTACHFN(wlc_hw_attach)(wlc_info_t *wlc, osl_t *osh, uint unit, uint *err)
{
	wlc_hw_info_t *wlc_hw;
	int i;

	if ((wlc_hw = (wlc_hw_info_t *)
	     MALLOCZ(osh, sizeof(wlc_hw_info_t))) == NULL) {
		*err = 1010;
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes for wlc_hw\n",
				unit, __FUNCTION__, MALLOCED(osh)));
		goto fail;
	}
	wlc_hw->wlc = wlc;
	wlc_hw->osh = osh;
	wlc_hw->vars_table_accessor[0] = 0;
	wlc_hw->unit = unit;
	wlc_hw->macx_state = WLC_HW_MACX_STATE_HALT;

	if ((wlc_hw->btc = (wlc_hw_btc_info_t*)
	     MALLOCZ(osh, sizeof(wlc_hw_btc_info_t))) == NULL) {
		*err = 1011;
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes for btc\n",
				unit, __FUNCTION__, MALLOCED(osh)));
		goto fail;
	}

	if ((wlc_hw->bandstate[0] = (wlc_hwband_t*)
	     MALLOCZ(osh, sizeof(wlc_hwband_t) * MAXBANDS)) == NULL) {
		*err = 1012;
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes for bandstate\n",
				unit, __FUNCTION__, MALLOCED(osh)));
		goto fail;
	}

	for (i = 1; i < MAXBANDS; i++) {
		wlc_hw->bandstate[i] = (wlc_hwband_t *)
		        ((uintptr)wlc_hw->bandstate[0] + sizeof(wlc_hwband_t) * i);
	}

	for (i = 0; i < MAXBANDS; i++) {
		if ((wlc_hw->bandstate[i]->mhfs = (uint16 *)
			MALLOCZ(osh, sizeof(uint16)*(NUM_HOST_FLAGS))) == NULL) {
			*err = 1016;
			goto fail;
		}
	}
	if ((wlc_hw->pub = MALLOCZ(osh, sizeof(wlc_hw_t))) == NULL) {
		*err = 1013;
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes for pub\n",
				unit, __FUNCTION__, MALLOCED(osh)));
		goto fail;
	}

#ifdef PKTENG_TXREQ_CACHE
	if ((wlc_hw->pkteng_cache = MALLOCZ(osh,
		sizeof(struct wl_pkteng_cache))) == NULL) {
		*err = 1014;
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes for pub\n",
				unit, __FUNCTION__, MALLOCED(osh)));
		goto fail;
	}
#endif /* PKTENG_TXREQ_CACHE */

	if ((wlc_hw->pkteng_async = MALLOCZ(osh,
		sizeof(struct wl_pkteng_async))) == NULL) {
		*err = 1014;
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes for pub\n",
				unit, __FUNCTION__, MALLOCED(osh)));
		goto fail;
	}

#if defined(BCMDBG)
	if (wlc_dump_add_fns(wlc, "hw", wlc_hw_dump, NULL, wlc_hw) != BCME_OK) {
		*err = 1014;
		goto fail;
	}
#endif

	if ((wlc_hw->txavail = MALLOCZ(osh, (NFIFO_TX_MAX * sizeof(*wlc_hw->txavail)))) == NULL) {
		*err = 1015;
		goto fail;
	}

#ifdef WL_SAMPLE_COLLECT_BMC_ALLOC
	if ((wlc_hw->sc_buf_info = MALLOCZ(wlc_hw->osh, sizeof(*wlc_hw->sc_buf_info))) == NULL) {
		WL_ERROR(("wl%d: %s: sc_buf_info allocation failed\n", unit,
			__FUNCTION__));
		goto fail;
	}
#endif /* WL_SAMPLE_COLLECT_BMC_ALLOC */

	*err = 0;

	wlc->hw_pub = wlc_hw->pub;
	return wlc_hw;

fail:
	MODULE_DETACH(wlc_hw, wlc_hw_detach);
	return NULL;
}

void
BCMATTACHFN(wlc_hw_detach)(wlc_hw_info_t *wlc_hw)
{
	osl_t *osh;
	wlc_info_t *wlc;
	int i;

	if (wlc_hw == NULL)
		return;

	osh = wlc_hw->osh;
	wlc = wlc_hw->wlc;

	wlc->hw_pub = NULL;

	if (wlc_hw->btc != NULL) {
		MFREE(osh, wlc_hw->btc, sizeof(wlc_hw_btc_info_t));
	}

	if (wlc_hw->bandstate[0] != NULL) {
		for (i = 0; i < MAXBANDS; i++) {
			if (wlc_hw->bandstate[i]->mhfs != NULL)
				MFREE(osh, wlc_hw->bandstate[i]->mhfs,
					sizeof(uint16)*(NUM_HOST_FLAGS));
		}
		MFREE(osh, wlc_hw->bandstate[0], sizeof(wlc_hwband_t) * MAXBANDS);
	}

	if (wlc_hw->txavail != NULL)
		MFREE(osh, wlc_hw->txavail, NFIFO_TX_MAX * sizeof(*wlc_hw->txavail));

#ifdef WL_SAMPLE_COLLECT_BMC_ALLOC
	if (wlc_hw->sc_buf_info != NULL) {
		MFREE(osh, wlc_hw->sc_buf_info, sizeof(*wlc_hw->sc_buf_info));
	}
#endif /* WL_SAMPLE_COLLECT_BMC_ALLOC */

	if (wlc_hw->pkteng_async != NULL)
		MFREE(osh, wlc_hw->pkteng_async, sizeof(struct wl_pkteng_async));

	/* free hw struct */
	if (wlc_hw->pub != NULL)
		MFREE(osh, wlc_hw->pub, sizeof(wlc_hw_t));

	/* free hw struct */
	MFREE(osh, wlc_hw, sizeof(wlc_hw_info_t));
}

void
wlc_hw_update_nfifo(wlc_hw_info_t *wlc_hw)
{
	ASSERT(wlc_hw->corerev != 0);

#if defined(ATE_BUILD)
	/* ATE only uses legacy TX FIFOs, so the number of TX FIFOs can be limited
	 * as 6 legacy TX FIFOs for releasing more the free memory
	 */
	wlc_hw->pub->nfifo_tx_hw = NFIFO_LEGACY;
#else
	/* Determine the number of TX FIFOs supported by the hardware */
	wlc_hw->pub->nfifo_tx_hw = NFIFO_PUQ;
#endif /* ATE_BUILD */
	ASSERT(wlc_hw->pub->nfifo_tx_hw <= NFIFO_TX_MAX);

	/* Determine the number of TX FIFOs to use, depending on settings */
	wlc_hw->pub->nfifo_tx_inuse = wlc_hw->pub->nfifo_tx_hw;

#if defined(ATE_BUILD)
	/* ATE only uses legacy TxFIFOs, so setting other number of TxFIFOs to zero */
	wlc_hw->pub->nfifo_mlo		= 0;
#else
	/* Calculate TxFIFO range for MU, MU-VIP, MLO */
	wlc_hw->pub->nfifo_mlo		= 0;

#if defined(WL_MLO)
	if (is_mlo_capable(wlc_hw->wlc->pub->unit)) {
		wlc_hw->pub->nfifo_mlo = NFIFO_MLO_PUQ;
		wlc_hw->pub->tx_fifo_mlo_start	= TX_FIFO_MLO_PUQ_START;
	}
#endif /* WL_MLO */

	wlc_hw->pub->nfifo_tx_inuse = wlc_hw->pub->nfifo_tx_hw;
#endif /* ATE_BUILD */

	WL_INFORM(("wl%d: d11 rev %u, using %u of %u TX FIFOs, nfifo_mlo %d\n",
		wlc_hw->wlc->pub->unit, wlc_hw->corerev,
		wlc_hw->pub->nfifo_tx_inuse, wlc_hw->pub->nfifo_tx_hw,
		wlc_hw->pub->nfifo_mlo));

	ASSERT(wlc_hw->pub->nfifo_tx_inuse <= wlc_hw->pub->nfifo_tx_hw);

	wlc_hw->pub->rx_fifos_non_mlo = RX_FIFOS_LEGACY_MAX;
}

void
wlc_hw_set_dmacommon(wlc_hw_info_t *wlc_hw, dma_common_t *dmacommon)
{
	wlc_hw->dmacommon = dmacommon;
	wlc_hw->pub->dmacommon = dmacommon;
}

/* GCC Value Range Propagation issue */
/* Can't use push/pop as it is not supported on older compilers */
#pragma GCC diagnostic ignored "-Warray-bounds"

void
wlc_hw_set_di(wlc_hw_info_t *wlc_hw, uint fifo, hnddma_t *di)
{
	ASSERT(fifo < ARRAYSIZE(wlc_hw->di));
	wlc_hw->di[fifo] = di;

	ASSERT(fifo < ARRAYSIZE(wlc_hw->pub->di));
	wlc_hw->pub->di[fifo] = di;

	if (di != NULL) {
		dma_param_set(di, HNDDMA_DI_FIFO, fifo);
#ifdef BCM_HWALITE
		dma_set_mlo_param(di, wlc_hw->wlc->mlc_dev, FALSE);
#endif /* BCM_HWALITE */
	}
}

void
wlc_hw_set_aqm_di(wlc_hw_info_t *wlc_hw, uint fifo, hnddma_t *di)
{
	ASSERT(fifo < ARRAYSIZE(wlc_hw->aqm_di));
	wlc_hw->aqm_di[fifo] = di;

	ASSERT(fifo < ARRAYSIZE(wlc_hw->pub->aqm_di));
	wlc_hw->pub->aqm_di[fifo] = di;

	if (di != NULL) {
		dma_param_set(di, HNDDMA_DI_FIFO, fifo);
#ifdef BCM_HWALITE
		dma_set_mlo_param(di, wlc_hw->wlc->mlc_dev, TRUE);
#endif /* BCM_HWALITE */
	}
}

#ifdef WL_MLO
void
wlc_hw_set_mlo_rx_di(wlc_hw_info_t *wlc_hw, uint fifo, hnddma_t *di)
{
	uint32 mlo_rx_di_dx;

	ASSERT(fifo >= RX_MLO_FIFO_BASE);
	mlo_rx_di_dx = fifo - RX_MLO_FIFO_BASE;

	ASSERT(mlo_rx_di_dx < ARRAYSIZE(wlc_hw->pub->mlo_rx_di));

	wlc_hw->pub->mlo_rx_di[mlo_rx_di_dx] = di;
	if (di != NULL) {
		dma_param_set(di, HNDDMA_DI_FIFO, fifo);
#ifdef BCM_HWALITE
		dma_set_mlo_param(di, wlc_hw->wlc->mlc_dev, FALSE);
#endif /* BCM_HWALITE */
	}
}
#endif /* WL_MLO */

/* GCC Value Range Propagation issue */
#pragma GCC diagnostic warning "-Warray-bounds"

bool
wlc_hw_deviceremoved(wlc_hw_info_t *wlc_hw)
{

#if defined(WL_FIS_DUMP) && !defined(DONGLEBUILD)
	/*
	 * If fis is triggered, mac (ucode) is in floating state (not normal state).
	 * So sometimes driver can misunderstand chip is currently dead.
	 * We need to avoid the situation.
	 */
	if (wlc_fis_is_triggered(wlc_hw)) {
		return FALSE;
	}
#endif /* WL_FIS_DUMP && !DONGLEBUILD */

#ifndef DONGLEBUILD
#define COREREV138_D11MAC_OFFSET	0x28001000
	if (D11REV_IS(wlc_hw->corerev, 138)) {
		uint32 addr;

		if (si_deviceremoved(wlc_hw->wlc->pub->sih)) {
			WL_ERROR(("%s: DEVICE removed\n", __FUNCTION__));
			ASSERT(0);
		}

		addr = pcie_bar_window_get(wlc_hw->osh, PCIE_BAR(0), PCIE_BAR_WINDOW(0));
		if (addr != COREREV138_D11MAC_OFFSET) {
			WL_ERROR(("%s: BAR0 addr 0x%08x is not d11 address\n", __FUNCTION__, addr));
			ASSERT(0);
		}
	}
#endif /* DONGLEBUILD */

	return wlc_hw->clk ?
	        (R_REG(wlc_hw->osh, D11_MACCONTROL(wlc_hw)) &
	         (MCTL_PSM_JMP_0 | MCTL_IHR_EN)) != MCTL_IHR_EN :
	        si_deviceremoved(wlc_hw->sih);
}

uint32
wlc_hw_get_wake_override(wlc_hw_info_t *wlc_hw)
{
	return wlc_hw->wake_override;
}

/* MHF2_SKIP_ADJTSF muxing, clear the flag when no one requests to skip the ucode
 * TSF adjustment.
 */
void
wlc_skip_adjtsf(wlc_info_t *wlc, bool skip, wlc_bsscfg_t *cfg, uint32 user, int bands)
{
	wlc_hw_info_t *wlc_hw = wlc->hw;
	uint global_start = NBITS(wlc_hw->skip_adjtsf_bmp) - WLC_SKIP_ADJTSF_USER_MAX;
	int b;

	ASSERT(cfg != NULL || user < WLC_SKIP_ADJTSF_USER_MAX);
	ASSERT(cfg == NULL || (uint32)WLC_BSSCFG_IDX(cfg) < global_start);

	b = (cfg == NULL) ? user + global_start : (uint32)WLC_BSSCFG_IDX(cfg);
	if (skip)
		setbit(&wlc_hw->skip_adjtsf_bmp, b);
	else
		clrbit(&wlc_hw->skip_adjtsf_bmp, b);

#ifdef BCMDBG
	if (cfg != NULL)
		WL_NONE(("wl%d.%d: wlc->skip_adjtsf_bmp 0x%x (skip %d)\n",
		         wlc->pub->unit, WLC_BSSCFG_IDX(cfg), wlc_hw->skip_adjtsf_bmp, skip));
	else
		WL_NONE(("wl%d: wlc->skip_adjtsf_bmp 0x%x (user %d skip %d)\n",
		         wlc->pub->unit, wlc_hw->skip_adjtsf_bmp, user, skip));
#endif

	if (!AP_ACTIVE(wlc) || skip) {
		wlc_bmac_mhf(wlc_hw, MHF2, MHF2_SKIP_ADJTSF,
			wlc_hw->skip_adjtsf_bmp ? MHF2_SKIP_ADJTSF : 0, bands);
	}
}

/* MCTL_AP muxing, set the bit when no one requests to stop the AP functions (beacon, prbrsp) */
void
wlc_ap_ctrl(wlc_info_t *wlc, bool on, wlc_bsscfg_t *cfg, uint32 user)
{
	wlc_hw_info_t *wlc_hw = wlc->hw;

	BCM_REFERENCE(cfg);
	BCM_REFERENCE(user);

	if (on && wlc_hw->mute_ap_bmp != 0) {
		WL_INFORM(("wl%d: ignore %s %d request %d mute_ap_bmp 0x%08x\n",
		           wlc->pub->unit, cfg != NULL ? "bsscfg" : "user",
		           cfg != NULL ? WLC_BSSCFG_IDX(cfg) : user, on, wlc_hw->mute_ap_bmp));
		return;
	}

	wlc_hw->mute_ap_bmp = 0;

	WL_INFORM(("wl%d: %s %d MCTL_AP %d\n",
	           wlc->pub->unit, cfg != NULL ? "bsscfg" : "user",
	           cfg != NULL ? WLC_BSSCFG_IDX(cfg) : user, on));

	wlc_bmac_mctrl(wlc_hw, MCTL_AP, on ? MCTL_AP : 0);
}

#ifdef AP
void
wlc_ap_mute(wlc_info_t *wlc, bool mute, wlc_bsscfg_t *cfg, uint32 user)
{
	wlc_hw_info_t *wlc_hw = wlc->hw;
	uint global_start = NBITS(wlc_hw->mute_ap_bmp) - WLC_AP_MUTE_USER_MAX;
	int b;
	bool ap;

	ASSERT(cfg != NULL || user < WLC_AP_MUTE_USER_MAX);
	ASSERT(cfg == NULL || (uint32)WLC_BSSCFG_IDX(cfg) < global_start);

	b = (cfg == NULL) ? user + global_start : (uint32)WLC_BSSCFG_IDX(cfg);
	if (mute)
		setbit(&wlc_hw->mute_ap_bmp, b);
	else
		clrbit(&wlc_hw->mute_ap_bmp, b);

	/* Need to enable beacon TX only if an active AP or IBSS connection is present on this
	 * core
	 */
	ap = (AP_ACTIVE(wlc) ||
#ifdef STA
		wlc_ibss_active(wlc) ||
#endif /* STA */
		FALSE) && (wlc_hw->mute_ap_bmp == 0);

	WL_INFORM(("wl%d: %s %d mute %d mute_ap_bmp 0x%x AP_ACTIVE() %d MCTL_AP %d\n",
	           wlc->pub->unit, cfg != NULL ? "bsscfg" : "user",
	           cfg != NULL ? WLC_BSSCFG_IDX(cfg) : user,
	           mute, wlc_hw->mute_ap_bmp, AP_ACTIVE(wlc), ap));

	wlc_bmac_mctrl(wlc_hw, MCTL_AP, ap ? MCTL_AP : 0);
}
#endif /* AP */

#if defined(BCMDBG)
static int
BCMPAGEABLEFN(wlc_hw_dump)(void *ctx, struct bcmstrbuf *b)
{
	wlc_hw_info_t *wlc_hw = (wlc_hw_info_t *)ctx;

	bcm_bprintf(b, "forcefastclk %d wake_override 0x%x\n",
	            wlc_hw->forcefastclk, wlc_hw->wake_override);
	bcm_bprintf(b, "fastpwrup_dly %d\n", wlc_hw->fastpwrup_dly_us);

	bcm_bprintf(b, "skipadjtsf 0x%08x muteap 0x%08x\n", wlc_hw->skip_adjtsf_bmp,
	            wlc_hw->mute_ap_bmp);

	return BCME_OK;
}
#endif

#ifdef EVENT_LOG_COMPILE
int
BCMRAMFN(wlc_hw_phy_log_counters_stats)(wlc_hw_info_t *wlc_hw, void *phy_peri_log)
{
	int ret = BCME_OK;
	phy_periodic_log_t *peri_log = (phy_periodic_log_t *)phy_peri_log;
	phy_periodic_counters_vx_t *peri_counters_log = &(peri_log->counters_peri_log);
	phy_periodic_log_cmn_vx_t *phy_perilog_cmn = &(peri_log->phy_perilog_cmn);

	wl_cnt_ge40mcst_v1_t *mac_cnt = wlc_hw->wlc->pub->_mcst_cnt;
	wlc_info_t *wlc = wlc_hw->wlc;

	if (phy_dbg_perilog_bitmap_isset_api(wlc_hw->band->pi, PHYLOG_COUNTERS)) {
		/* Update stats before phy watchdog */
		if (WLC_UPDATE_STATS(wlc)) {
			wlc_statsupd(wlc);
		}

		peri_counters_log->txallfrm = mac_cnt->txallfrm;
		peri_counters_log->txbcnfrm = mac_cnt->txbcnfrm;
		peri_counters_log->rxrsptmout = mac_cnt->rxrsptmout;
		peri_counters_log->rxstrt = mac_cnt->rxstrt;
		peri_counters_log->rxbadplcp = mac_cnt->rxbadplcp;
		peri_counters_log->rxcrsglitch = mac_cnt->rxcrsglitch;
		peri_counters_log->rxnodelim = mac_cnt->rxnodelim;
		peri_counters_log->bphy_badplcp = mac_cnt->bphy_badplcp;
		peri_counters_log->bphy_rxcrsglitch = mac_cnt->bphy_rxcrsglitch;
		peri_counters_log->rxbadfcs = mac_cnt->rxbadfcs;
		peri_counters_log->rxanyerr = mac_cnt->rxanyerr;
		peri_counters_log->rxbeaconmbss = mac_cnt->rxbeaconmbss;
		peri_counters_log->rxdtucastmbss = mac_cnt->rxdtucastmbss;
		peri_counters_log->rxdtucastobss = mac_cnt->rxdtucastobss;
		peri_counters_log->rxdtocast = mac_cnt->rxdtocast;
		peri_counters_log->rxtoolate = mac_cnt->rxtoolate;
		peri_counters_log->rxf0ovfl = mac_cnt->rxf0ovfl;
		peri_counters_log->rxf1ovfl = mac_cnt->rxf1ovfl;
		peri_counters_log->rxhlovfl = mac_cnt->rxhlovfl;

		peri_counters_log->rxdropped = wlc->pub->_cnt->rxdropped;
		peri_counters_log->rxnobuf = wlc->pub->_cnt->rxnobuf;
		peri_counters_log->rxrunt = wlc->pub->_cnt->rxrunt;
		peri_counters_log->rxctl = wlc->pub->_cnt->rxctl;
		peri_counters_log->rxaction = wlc->pub->_cnt->rxaction;
		peri_counters_log->rxback = wlc->pub->_cnt->rxback;
		peri_counters_log->txphyerr = wlc->pub->_cnt->txphyerr;
		peri_counters_log->rxframe = wlc->pub->_cnt->rxframe;
		peri_counters_log->txrts = wlc->pub->_cnt->txrts;
		peri_counters_log->rxbar = wlc->pub->_cnt->rxbar;
		peri_counters_log->txbar = wlc->pub->_cnt->txbar;
		peri_counters_log->txctl = wlc->pub->_cnt->txctl;

		peri_counters_log->txmpdu = mac_cnt->txmpdu;
		peri_counters_log->txampdu = mac_cnt->txampdu;
		peri_counters_log->txrtsfail = mac_cnt->txrtsfail;
		peri_counters_log->txucast = mac_cnt->txucast;
		peri_counters_log->txackfrm = mac_cnt->txackfrm;
		peri_counters_log->txrtsfrm = mac_cnt->txrtsfrm;
		peri_counters_log->txctsfrm = mac_cnt->txctsfrm;
		peri_counters_log->txback = mac_cnt->txback;

		peri_counters_log->rxdrop20s = mac_cnt->rxdrop20s;
		peri_counters_log->rxnodelim = mac_cnt->rxnodelim;
		peri_counters_log->rxfrmtoolong = mac_cnt->rxfrmtoolong;
		peri_counters_log->rxctlucast = mac_cnt->rxctlucast;

		peri_counters_log->rxbeaconobss = mac_cnt->rxbeaconobss;
		peri_counters_log->rxackucast = mac_cnt->rxackucast;
		peri_counters_log->rxctsucast = mac_cnt->rxctsucast;
		peri_counters_log->rxrtsucast = mac_cnt->rxrtsucast;
		peri_counters_log->rxfrmtooshrt = mac_cnt->rxfrmtooshrt;
	}

	if (phy_dbg_perilog_bitmap_isset_api(wlc_hw->band->pi, PHYLOG_UCODE)) {
		/* Noting down MAC Suspend count and duration */
		phy_perilog_cmn->macsusp_cnt = wlc_hw->macsusp_cnt;
		phy_perilog_cmn->macsusp_dur = (((
			(uint32)wlc_bmac_read_shm(wlc_hw, M_CCA_SUSP_H(wlc_hw))) << 16u)
			| wlc_bmac_read_shm(wlc_hw, M_CCA_SUSP_L(wlc_hw)));
	}

	return ret;
}
#endif /* EVENT_LOG_COMPILE */

#ifdef BCM_PCAP
/* Attach PCAP to DMA */
void
BCMATTACHFN(wlc_hw_pcap_attach)(wlc_hw_info_t *wlc_hw, void *pcap_hdl)
{
	dma_pcap_attach(wlc_hw->dmacommon, pcap_hdl);
}
#endif /* BCM_PCAP */
