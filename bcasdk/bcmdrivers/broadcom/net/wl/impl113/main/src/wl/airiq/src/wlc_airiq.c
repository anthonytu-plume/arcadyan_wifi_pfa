/*
 * @file
 * @brief
 *
 *  Air-IQ general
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
 * $Id: wlc_airiq.c 877811 2026-08-23 21:37:16Z $
 *
 */

#include <wlc_cfg.h>
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmutils.h>
#include <siutils.h>
#include <bcmendian.h>
#include <wlioctl.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_key.h>
#include <wlc_bsscfg.h>
#include <wlc_channel.h>
#include <wlc_scandb.h>
#include <wlc.h>
#include <phy_ac.h>
#include <phy_utils_reg.h>
#include <wlc_phyreg_ac.h>
#include <wlc_bmac.h>
#include <wl_export.h>
#include <wlc_scan.h>
#include <wlc_types.h>
#include <wlc_modesw.h>
#include <wlc_dfs.h>
#include <wlc_event_utils.h>
#include <wlc_event.h>
#include <wlc_vasip.h>
#include <wlc_dump.h>
#include <wlc_airiq.h>
#include <wlc_vasip.h>
#include <phy_intr.h>

#include <wlc_hw_priv.h>
#include <wlc_phy_hal.h>
#include <wlc_phyreg_ac.h>
#include <phy_ac.h>
#include <phy_ac_info.h>
#include <phy_utils_reg.h>
#ifdef WLPHYDSP
#include <d11phydsp_code.h>
#include <wlc_phydsp.h>
#endif
#include <sbtopcie.h>

#ifdef WLPHYDSP
/*Values in TSF_CLK_FRAC_L register, configured as  2^26/freq(MHz) */
#define TSF_CLK_FRAC_L_365	0xce34
#define TSF_CLK_FRAC_L_365_2	0xce33
#define TSF_CLK_FRAC_L_486	0x1aa7
#define TSF_CLK_FRAC_L_388	0xa2a2
#define TSF_CLK_FRAC_L_240	0x4412
#endif

#define IDM_RESETCTRL 0x140

void wlc_airiq_scantimer(bcm_timer_t *timer);

static void wlc_airiq_updown_cb(void *ctx, bsscfg_up_down_event_data_t *updown_data);
extern void wlc_disable_hw_beacons(wlc_info_t *wlc);

int airiq_doiovar(void *hdl, uint32 actionid, void *p, uint plen,
	void *arg, uint alen, uint vsize, struct wlc_if *wlcif);

#if defined(BCMDBG) || defined(WLTEST)
static void wlc_airiq_reset_fft_counters(airiq_info_t *airiqh);
#if defined(FFT_LATENCY_DBG)
static void wlc_airiq_dump_fft_counters(airiq_info_t *airiqh, struct bcmstrbuf *b);
#endif
static int wlc_airiq_dump(void *ctx, struct bcmstrbuf *b);
static int wlc_airiq_dump_blanking_stats(void *ctx, struct bcmstrbuf *b);
#endif
void wlc_airiq_default_scan_channels(airiq_info_t *airiqh);
#ifdef DONGLEBUILD
static bool wlc_airiq_nvram_enable(void);
#else
#ifdef WLPHYDSP
static bool BCMATTACHFN(wlc_airiq_nvram_cap_single)(void);
#endif
#endif /* DONGLEBUILD */

int wlc_airiq_reset_phy_axi_interface(airiq_info_t * airiqh);
static uint32 phy_handler_airiq_done(uint32 intstatus, void *cbdata);
static uint32 phy_handler_airiq_full(uint32 intstatus, void *cbdata);
#ifdef WLPHYDSP
static void wlc_airiq_set_ticks_per_usec(airiq_info_t *airiqh);
#endif

#define dot11acphy_airIQ_done_interrupt_MASK  0x1
#define dot11acphy_airIQ_full_interrupt_MASK  0x2

static const uint16 airiq_fft_latency_bins[AIRIQ_HISTOGRAM_BINCNT] =
{ 10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 200, 300, 400, 500, 600, 700 };
/*  */
/* phy macros */
/*  */

static const char BCMATTACHDATA(rstr_airiq_coex_gpio_2g)[] = "airiq_coex_gpio_2g";
static const char BCMATTACHDATA(rstr_airiq_coex_gpio_5g)[] = "airiq_coex_gpio_5g";
static const char BCMATTACHDATA(rstr_airiq_coex_gpio_6g)[] = "airiq_coex_gpio_6g";

static bool
wlc_airiq_use_m2m(wlc_info_t *wlc)
{
	bool useM2M = FALSE;

#ifdef DONGLEBUILD
	useM2M = TRUE;
#endif
	return useM2M;
}

/*
 * Initialize airiq private context. It returns a pointer to the
 * airiq private context if succeeded. Otherwise it returns NULL.
 */
airiq_info_t *
BCMATTACHFN(wlc_airiq_attach) (wlc_info_t * wlc)
{
	airiq_info_t *airiqh;
	extern const bcm_iovar_t airiq_iovars[];
	uint32               align_bits = 9;	/* 512-Byte alignment */
	uint32               alloced;
	uint32               offset;
	void                *va;
	uint32              total_buf_size;
	int32               dmabuf_size;

	WL_AIRIQ(("wl%d: %s: attaching airiq\n", WLCWLUNIT(wlc), __FUNCTION__));

	/* allocate airiq private info struct */
	airiqh = MALLOCZ(wlc->osh, sizeof(airiq_info_t));
	if (!airiqh) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			WLCWLUNIT(wlc), __FUNCTION__, MALLOCED(wlc->osh)));
		return NULL;
	}
	airiqh->wlc = wlc;

	/* register module */
	if (wlc_module_register(wlc->pub, /* pub */
			    airiq_iovars, /* iovars */
			    "airiq", /* name */
			    airiqh, /* handle */
			    airiq_doiovar, /* iovar fcn */
			    NULL, /* watchdog fcn */
			    NULL, /* up fcn */
			    NULL)){ /* down fcn */
		WL_ERROR(("wl%d: AIRIQ wlc_module_register() failed\n", wlc->pub->unit));
		goto fail;
	}
#if defined(BCMDBG) || defined(WLTEST)
	wlc_dump_add_fns(wlc, "airiq", wlc_airiq_dump, NULL, airiqh);
	wlc_dump_add_fns(wlc, "airiq_blnk_info", wlc_airiq_dump_blanking_stats, NULL, airiqh);
#endif
	/* This code is for platforms where the WL driver scanning is used */
	airiqh->scan.channel_idx = airiqh->scan.channel_cnt - 1;
	airiqh->timer = timer_create(wlc->osh, wlc_airiq_scantimer, airiqh);

	wlc_airiq_default_scan_channels(airiqh);

	airiqh->scan_cpu = 1; /* by default, the first core */
	airiqh->measure_cpu = 1;
	airiqh->idle_thr = 15;
	airiqh->sirq_thr = 70;
	airiqh->ffts_cap_limit = MAX_FFTS_DONGLE_MODE;
	airiqh->scan_scale = 3;
	airiqh->cts2self = 0; /* enable cts-to-self when scanning */
	airiqh->scanmute = 0; /* mute radio during home scans */
	airiqh->core     = 0; /* the MIMO chain (0 to PHY_CORE_MAX) used by AIRIQ */
	airiqh->pkt_up_counter = 0;
	/* Initialize scan params to default values */
	airiqh->airiq_sampSize = AIRIQ_SAMPSIZE_DEFAULT;   /* Default: 16-bit samples */
	airiqh->airiq_blkSize = AIRIQ_BLKSIZE_DEFAULT;     /* Default: 512 samples per block */
	airiqh->airiq_blkNum = AIRIQ_BLKNUM_DEFAULT;       /* Default: 1 block */
	airiqh->airiq_capture_stride = AIRIQ_NEXTDMA_STRIDE;  /* Default stride for backward compatibility */

	/* Read DMA buffer size from nvram, use default if not specified */
	dmabuf_size = getintvar(wlc->pub->vars, "airiq_dmabuf_size");
	if (dmabuf_size > 0) {
		airiqh->airiq_dmabuf_size = (uint32)dmabuf_size;
	} else {
		airiqh->airiq_dmabuf_size = AIRIQ_DMABUF_DEFAULT_SIZE;
	}

	airiqh->coex_gpio_mask_2g   = getintvar(wlc->pub->vars, rstr_airiq_coex_gpio_2g);
	airiqh->coex_gpio_mask_5g   = getintvar(wlc->pub->vars, rstr_airiq_coex_gpio_5g);
	airiqh->coex_gpio_mask_6g   = getintvar(wlc->pub->vars, rstr_airiq_coex_gpio_6g);
	airiqh->fft_count = 0;
	airiqh->fft_dma_count = 0;
	airiqh->dma_drop_count = 0;
	airiqh->iqdata_capture_state = AIRIQ_STATE_IQDATA_CAPTURE_IDLE;

#ifdef WLPHYDSP
#if defined(DONGLEBUILD)
	airiqh->phyiq_capture_single = FALSE;
	total_buf_size = 0;
#else
	/* NIC mode: Use multiple capture mode like DONGLE mode by default.
	 * IQ data is read from DMA buffer by wl_process_airiq_header_only().
	 * Single capture can be forced via nvram airiq_cap_multiple=0.
	 */
	if (wlc_airiq_nvram_cap_single()) {
		airiqh->phyiq_capture_single = TRUE;
		total_buf_size = AIRIQ_SINGLE_CAP_BUF_SIZE;
	} else {
		airiqh->phyiq_capture_single = FALSE;
		total_buf_size = airiqh->airiq_dmabuf_size;
	}
#endif /* #if defined(DONGLEBUILD) */
#else
	WL_ERROR(("unexpected configuration WLPHYDSP should be defined for 11BE\n"));
	goto fail;
#endif /* #ifdef WLPHYDSP  */

	/* get 64-bit aligned pointer */
	airiqh->fft_buffer = (uint8*)(((uintptr)airiqh->__fft_buffer + 7) & (uintptr)(~7));
	ASSERT(ISALIGNED(airiqh->fft_buffer, 8));

	/* coverity[dead_error_line] */
	if(total_buf_size != 0) {
		va = DMA_ALLOC_CONSISTENT(wlc->osh, total_buf_size, align_bits, &alloced,
			                          &airiqh->pa_orig, NULL);
		if (va == NULL) {
			WL_ERROR(("wl%d: %s: DMA buffer alloc failed\n",
				WLCWLUNIT(wlc), __FUNCTION__));
			goto fail;
		}
		offset = ROUNDUP(PHYSADDRLO(airiqh->pa_orig), (1 << align_bits)) -
			PHYSADDRLO(airiqh->pa_orig);
		/* make sure we don't cross our boundaries */
		ASSERT(total_buf_size + offset <= alloced);
		airiqh->m2m_buffer_orig = va;
		airiqh->m2m_buffer = (void*)((uintptr) va + offset);
		airiqh->m2m_alloced = alloced;
	}

	airiqh->m2m_dma_inprogress = FALSE;
	airiqh->vasip_4x4mode = TRUE;
	wlc_airiq_msg_reset(airiqh);

	/* 3+1 scanning */
#ifdef WL_MODESW
	/* Register mode switch callback */
	if (WLC_MODESW_ENAB(wlc->pub)) {
		ASSERT(wlc->modesw != NULL);
		if (wlc_modesw_notif_cb_register(wlc->modesw,
				wlc_airiq_opmode_change_cb, wlc) == BCME_OK) {
			airiqh->modesw_cb_regd = TRUE;
		}
	}
#endif /* WL_MODESW */

	wlc_airiq_phy_init(airiqh);

	/* register up/down callback: needed to upgrade phy */
	if (wlc_bsscfg_updown_register(wlc, wlc_airiq_updown_cb, wlc) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_bsscfg_updown_register() failed\n",
			WLCWLUNIT(wlc), __FUNCTION__));
		goto fail;
	}

	if (wlc_airiq_use_m2m(wlc)){
		/* register  callback: m2m DMA */
		airiqh->m2m_dd_airiq = m2m_dd_usr_register(wlc->osh, M2M_DD_AIQ,
			M2M_DD_CH0, airiqh, wlc_airiq_m2m_dd_done_cb,
			NULL, 0); // No wake cb, threshold
	}

	airiqh->updown_cb_regd = TRUE;
	wlc->pub->_airiq = TRUE;
	if(airiqh->phyiq_capture_single == TRUE) {
		/* Register handler for PHY dot11acphy_airIQ_done_interrupt
		 * (@see phy_handler_airIQ_done)
		 */
		if (AIRIQ_11BE(wlc->pub->corerev) || AIRIQ_11BN(wlc->pub->corerev)) {
			phy_intr_register_and_enable(wlc->osh,
				dot11acphy_airIQ_done_interrupt_MASK,	// Interrupt mask
				NULL, NULL,				// Callback
				phy_handler_airiq_done, airiqh);	// Handler and cbdata
		}
		/* Register handler for PHY dot11acphy_airIQ_full_interrupt
		 * (@see phy_handler_airIQ_full)
		 */
		if (AIRIQ_11BE(wlc->pub->corerev) || AIRIQ_11BN(wlc->pub->corerev)) {
			phy_intr_register_and_enable(wlc->osh,
				dot11acphy_airIQ_full_interrupt_MASK,	// Interrupt mask
				NULL, NULL,				// Callback
				phy_handler_airiq_full, airiqh);	// Handler and cbdata
		}
	}

	return airiqh;

fail:
	MODULE_DETACH(airiqh, wlc_airiq_detach);
	return NULL;
}

/* Cleanup airiq private context */
void
BCMATTACHFN(wlc_airiq_detach) (airiq_info_t * airiqh)
{

	if (!airiqh) {
		return;
	}

	if (airiqh->m2m_buffer_orig != NULL) {
		DMA_FREE_CONSISTENT(airiqh->wlc->osh, (void *)airiqh->m2m_buffer_orig,
			airiqh->m2m_alloced, airiqh->pa_orig, NULL);
	}

#if defined(WL_MODESW)
	if (WLC_MODESW_ENAB(airiqh->wlc->pub)) {
		wlc_modesw_notif_cb_unregister(airiqh->wlc->modesw,
			wlc_airiq_opmode_change_cb, airiqh->wlc);
		airiqh->modesw_cb_regd = FALSE;
	}
#endif /* WL_MODESW */

	if (airiqh->timer) {
		timer_destroy(airiqh->timer);
		airiqh->timer = NULL;
	}
	wlc_module_unregister(airiqh->wlc->pub, "airiq", airiqh);

	airiqh->wlc->pub->_airiq = FALSE;
	MFREE(airiqh->wlc->osh, airiqh, sizeof(airiq_info_t));
}

/*
 * Initialize airiq relevant data at init time.
 */
void
BCMINITFN(wlc_airiq_init) (wlc_info_t * wlc)
{
#if defined(WLPHYDSP) || defined(DONGLEBUILD)
	airiq_info_t *airiqh = wlc->airiq;
#endif /* WLPHYDSP || DONGLEBUILD */

#ifdef WLPHYDSP
	wlc_airiq_reset_phy_axi_interface(airiqh);

	/* Initialize airiq_capture_ticks_per_microsec for PHY DSP timing */
	if (AIRIQ_11BE(wlc->pub->corerev) || AIRIQ_11BN(wlc->pub->corerev)) {
		wlc_airiq_set_ticks_per_usec(airiqh);
	}
#endif /* WLPHYDSP */

#ifdef DONGLEBUILD
	/* Fetch the HME host address from the HME service for AIRIQ user */
	airiqh->hme_haddr64    = hme_haddr64(HME_USER_AIR_IQ);
#endif
}

#ifdef WLPHYDSP
/* This reset of the PHY AXI interface is required for the AirIQ DMA to function */
int
wlc_airiq_reset_phy_axi_interface(airiq_info_t * airiqh)
{
	si_t *sih = airiqh->wlc->pub->sih;
	uint32 core_idx;
	uint32	reset_offset;
#ifdef DONGLEBUILD
	uintptr wrap_regs;
	uint value =1;

		// Dongle mode
		/* Save current core idx */
		core_idx = si_coreidx(sih);
		si_setcore(sih, ACPHY_CORE_ID, 0);
		wrap_regs = (uintptr) si_wrapperregs(sih);
		if ( AIRIQ_11BN(airiqh->wlc->pub->corerev) ) {
			reset_offset = IDM_RESETCTRL;
		} else {
			reset_offset = AI_RESETCTRL;
		}

		si_backplane_access(sih, (uint32)(wrap_regs) + reset_offset,
			sizeof(uint32), &value, FALSE);
		OSL_DELAY(100);
		value = 0;
		si_backplane_access(sih, (uint32)(wrap_regs) + reset_offset,
			sizeof(uint32), &value, FALSE);

		/* Restore back the core idx */
		si_setcoreidx(sih, core_idx);
#else
		core_idx = si_findcoreidx(sih, ACPHY_CORE_ID, 0);
		WL_INFORM(("%s: Embedded WLAN core pseudo-PCI. core_idx=%d"
			"BAR0 enum_base=0x%x / pa=0x%x / va=0x%p\n",
			__FUNCTION__, core_idx, sih->enum_base, sih->enum_base_pa,
			(void*)SI_ENUM_BASE_VA(sih)));
		/* The 11bn ACPHY core (e.g. 6718) uses an IDM-style wrapper whose reset
		 * control is at IDM_RESETCTRL; the older AI wrapper (11be, e.g. 4772EAP)
		 * has it at AI_RESETCTRL. Select per family, matching the dongle path above.
		 * SOC (non-PCIE) 11bn chips (e.g. 6776) still use the AI wrapper reset.
		 */
		reset_offset = (AIRIQ_11BN(airiqh->wlc->pub->corerev) &&
			BUSTYPE(sih->bustype) != SI_BUS) ?
			IDM_RESETCTRL : AI_RESETCTRL;
		si_core_wrapperreg(sih, core_idx, reset_offset, ~0, 1);
		OSL_DELAY(100);
		si_core_wrapperreg(sih, core_idx, reset_offset, ~0, 0);

#endif /* DONGLEBUILD */

	return BCME_OK;
}
#endif /* WLPHYDSP */

#if defined(BCMDBG) || defined(WLTEST)
#if defined(FFT_LATENCY_DBG)
static void
BCMPAGEABLEFN(wlc_airiq_dump_fft_counters)(airiq_info_t *airiqh, struct bcmstrbuf *b)
{
	uint16 k, j;
	char buf[CHANSPEC_STR_LEN];

	bcm_bprintf(b, "Air-IQ FFT latencies\nChan    Tot    Avg  ");
	for (k = 0; k < AIRIQ_HISTOGRAM_BINCNT; k++) {
		bcm_bprintf(b, "%5d ", airiq_fft_latency_bins[k]);
	}
	bcm_bprintf(b, "\n============");
	for (k = 0; k < AIRIQ_HISTOGRAM_BINCNT; k++) {
		bcm_bprintf(b, "======");
	}
	bcm_bprintf(b, "\n");
	for (k = 0; k < MAX_CHANSPECS; k++) {
		if (airiqh->fft_log_count[k] > 0) {
			wf_chspec_ntoa(airiq_index2chanspec(k), buf);
			airiqh->fft_latency[k].avg =
				airiqh->fft_latency[k].sum / airiqh->fft_log_count[k];

			bcm_bprintf(b, "%s %9d %4d ", buf, airiqh->fft_log_count[k],
				airiqh->fft_latency[k].avg);
			for (j = 0; j < AIRIQ_HISTOGRAM_BINCNT; j++) {
				bcm_bprintf(b, "%5d ", airiqh->fft_latency[k].bin[j]);
			}
			bcm_bprintf(b, "\n");
		}
	}
}
#endif /* #if defined(FFT_LATENCY_DBG) */
static void
wlc_airiq_reset_fft_counters(airiq_info_t *airiqh)
{
#if defined(FFT_LATENCY_DBG)
	bzero(airiqh->fft_latency, sizeof(airiqh->fft_latency));
#endif
	bzero(airiqh->fft_log_count, sizeof(airiqh->fft_log_count));
}

static void
BCMPAGEABLEFN(wlc_airiq_dump_scan_stats)(airiq_info_t *airiqh, struct bcmstrbuf *b)
{
	uint16 k;

	bcm_bprintf(b, "Air-IQ last scan  Stats\n"
		"Chan\tRequested_FFTs\tCaptured_FFTs\tTime(us)\n");
	for (k = 0; k < airiqh->last_scan_stats.channel_cnt; k++) {
		bcm_bprintf(b, "%5d\t\t%5d\t\t%5d\t%5d\n",
			CHSPEC_CHANNEL(airiqh->last_scan_stats.chanspec_list[k]),
			airiqh->last_scan_stats.capture_count[k],
			airiqh->last_scan_stats.real_fft_count[k],
			airiqh->last_scan_stats.real_capture_time[k]);
	}
	bcm_bprintf(b, "M2M dma drop count = %d\n", airiqh->dma_drop_count);
}

void
wlc_airiq_log_fft(airiq_info_t *airiqh, chanspec_t chanspec, uint16 latency)
{
#if defined(FFT_LATENCY_DBG)
	uint16 k;
#endif
	uint chanindex = airiq_chanspec2index(chanspec);
	airiqh->fft_log_count[chanindex]++;
#if defined(FFT_LATENCY_DBG)
	for (k = 0; k < AIRIQ_HISTOGRAM_BINCNT - 1; k++) {
		if (airiq_fft_latency_bins[k] > latency) {
			airiqh->fft_latency[chanindex].bin[k]++;
			airiqh->fft_latency[chanindex].sum += latency;
			return;
		}
	}
	airiqh->fft_latency[chanindex].bin[AIRIQ_HISTOGRAM_BINCNT - 1]++;
#endif
}

static int
BCMPAGEABLEFN(wlc_airiq_dump_blanking_stats)(void *ctx, struct bcmstrbuf *b)
{
	airiq_info_t *airiqh = (airiq_info_t *)ctx;
	uint32 p1c_blanking_cnt;
	uint32 external_blanking_cnt;
	uint32 total_capture_cnt;

	wlc_airiq_update_blanking_cnts(airiqh);
	external_blanking_cnt = airiqh->external_blanking_cnt;
	total_capture_cnt = airiqh->total_capture_cnt;
	p1c_blanking_cnt = airiqh->p1c_blanking_cnt;

	bcm_bprintf(b, "Total Capture count = %d\n", total_capture_cnt);
	bcm_bprintf(b, "External  blanking count = %d\n", external_blanking_cnt) ;
	bcm_bprintf(b, "Plus1 blanking count = %d\n", p1c_blanking_cnt);

	bcm_bprintf(b, "Captures: ### Blanked Main: %3d%% Plus1: %3d%%\n",
			((external_blanking_cnt * 100) / total_capture_cnt),
			((p1c_blanking_cnt * 100) / total_capture_cnt));
	return BCME_OK;
}

static int
BCMPAGEABLEFN(wlc_airiq_dump)(void *ctx, struct bcmstrbuf *b)
{

	wlc_airiq_phy_dump_gain(ctx, b);
#if defined(FFT_LATENCY_DBG)
	wlc_airiq_dump_fft_counters(ctx, b);
#endif
	wlc_airiq_reset_fft_counters(ctx);
	wlc_airiq_dump_scan_stats(ctx, b);
	return BCME_OK;
}
#endif

#ifdef WLPHYDSP
/*
 * Set airiq_capture_ticks_per_microsec in PHY DSP memory.
 * This value is used by the PHY DSP to calculate capture intervals.
 * Must be called during init when the interface is up.
 */
static void
wlc_airiq_set_ticks_per_usec(airiq_info_t *airiqh)
{
	uint16 tsf_clk_frac_l_val;
	uint16 phydsp_ticks_per_usec;
	wlc_info_t *wlc = airiqh->wlc;

	/* TSF timer is configured as 2^26/freq(MHz) */
	tsf_clk_frac_l_val = R_REG(wlc->osh, D11_TSF_CLK_FRAC_L(wlc->hw));

	if (tsf_clk_frac_l_val == TSF_CLK_FRAC_L_365) {
		phydsp_ticks_per_usec = 365;
	} else if (tsf_clk_frac_l_val == TSF_CLK_FRAC_L_486) {
		phydsp_ticks_per_usec = 486;
	} else if (tsf_clk_frac_l_val == TSF_CLK_FRAC_L_365_2) {
		phydsp_ticks_per_usec = 365;
	} else if (tsf_clk_frac_l_val == TSF_CLK_FRAC_L_388) {
		phydsp_ticks_per_usec = 388;
	} else if (tsf_clk_frac_l_val == TSF_CLK_FRAC_L_240) {
		phydsp_ticks_per_usec = 240;
	} else {
		phydsp_ticks_per_usec = 365;
	}

	AIRIQ_PHYDSP_WRITE(wlc->hw, airiq_capture_ticks_per_microsec, phydsp_ticks_per_usec);
	WL_AIRIQ(("wl%d: %s: Setting airiq_capture_ticks_per_microsec=%d "
		"(tsf_clk_frac_l=0x%x)\n",
		WLCWLUNIT(wlc), __FUNCTION__, phydsp_ticks_per_usec, tsf_clk_frac_l_val));
}
#endif /* WLPHYDSP */

static void
wlc_airiq_updown_cb(void *ctx, bsscfg_up_down_event_data_t *updown_data)
{
	wlc_info_t *wlc = (wlc_info_t*)ctx;
	airiq_info_t *airiqh;

#ifdef WLOFFLD
	airiq_message_header_t *hdr;
	uint8 *buffer;
	uint32 msg_size;
#endif
	ASSERT(wlc);
	ASSERT(updown_data);
	if (wlc->airiq == NULL) {
		return;
	}
	airiqh = wlc->airiq;

	WL_AIRIQ(("wl%d: %s:got callback from updown. interface %s\n",
		WLCWLUNIT(wlc), __FUNCTION__, (updown_data->up ? "up" : "down")));

	if (airiqh->phy_mode == PHYMODE_3x3_1x1) {
		WL_AIRIQ(("wl%d: %s: Aborting Air-IQ scan\n", WLCWLUNIT(wlc),
			__FUNCTION__));
		wlc_airiq_scan_abort(airiqh, TRUE);
	}

	if (updown_data->up == TRUE) {
#ifdef WLOFFLD
		// Send Offload core Reboot message up to user-space SWSA
		airiqh->ol_seq_last = 0;

		// Critical section
		spin_lock_bh(&airiq.lock);

		msg_size = sizeof(airiq_message_header_t);
		buffer = MALLOCZ(airiqh->wlc->osh, msg_size);

		if (buffer) {
			hdr = (airiq_message_header_t*)buffer;

			/* Setup the data hdr */
			hdr->message_type = MESSAGE_TYPE_OL_REBOOT;
			hdr->corerev = airiqh->wlc->pub->corerev;
			hdr->unit = airiqh->wlc->pub->unit;
			hdr->size_bytes = sizeof(airiq_message_header_t);

			wl_airiq_sendup_data(airiqh, buffer,  msg_size, AIRIQ_EVENT_DATA);
			MFREE(airiqh->wlc->osh, buffer, msg_size);
		} else {
			WL_AIRIQ(("wl%d: %s: Could not get bytes: queue full\n",
				WLCWLUNIT(wlc), __FUNCTION__));
		}

		spin_unlock_bh(&airiq.lock);
		// end critical section
#endif /* WLOFFLD */
		airiqh->modeswitch_state = AIRIQ_MODESW_IDLE;
		airiqh->phy_mode = PHYMODE(airiqh->wlc);
		return;
	}
}

/* only set in 4x4 mode */
void
wlc_airiq_set_scan_in_progress(airiq_info_t *airiqh, bool in_progress)
{
	// need to marked scan in progress only in 4x4 mode
	if (airiqh->phy_mode == PHYMODE_3x3_1x1)
		return;

	airiqh->wlc->scan->in_progress = in_progress;

	if (in_progress) {
		ASSERT(STAY_AWAKE(airiqh->wlc));
	} else {
		/* note: no assert needed in this path since there could be other conditions
		 * causing wake state to be set
		 */
	}
	wlc_set_wake_ctrl(airiqh->wlc);
}

void
wlc_airiq_set_enable(airiq_info_t *airiqh, bool enable)
{
	airiqh->scan_enable = enable;
	if (airiqh->phy_mode != PHYMODE_3x3_1x1) {
		wlc_phy_hold_upd(WLC_PI(airiqh->wlc), PHY_HOLD_FOR_SCAN, enable);
	}
	wlc_set_wake_ctrl(airiqh->wlc);
}

int wl_airiq_sendup_data(airiq_info_t *airiqh, uint8 *data, unsigned long size, uint8 event_type)
{
	airiq_event_t *airiq_event;

	airiq_event = MALLOCZ(airiqh->wlc->osh, sizeof(airiq_event_t) + size);
	if (!airiq_event) {
		WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__, MALLOCED(airiqh->wlc->osh)));
		return BCME_NOMEM;
	}
	airiq_event->airiq_event_type = event_type;
	airiq_event->data_len = sizeof(airiq_event_t) + size;

	memcpy(airiq_event->data, data, size);

	airiq_event->pkt_counter = airiqh->pkt_up_counter++;
	wlc_mac_event(airiqh->wlc, WLC_E_AIRIQ_EVENT, NULL, WLC_E_STATUS_SUCCESS,
		0, 0, (void*)(airiq_event), airiq_event->data_len);

	MFREE(airiqh->wlc->osh, airiq_event, sizeof(airiq_event_t) + size);

	return TRUE;
}

void wl_airiq_sendup_scan_complete_alternate(airiq_info_t *airiqh, uint16 status)
{
	airiq_event_t *airiq_event;
	uint16 radio;
	airiq_scan_complete_t airiq_scan_complete_msg;

	radio = airiqh->wlc->pub->unit;

	/* counter increments to indicate an alternate scan-complete event */
	if (radio < SCAN_COMPLETE_RADIOS) {
		/* handle special  case for RSDB  radio 47452 */

		/* now send it up */
		airiq_event = MALLOCZ(airiqh->wlc->osh,
			sizeof(airiq_event_t) + sizeof(airiq_scan_complete_t));
		if (!airiq_event) {
			WL_ERROR(("wl%d: %s: MALLOC failed, malloced %d bytes\n",
				WLCWLUNIT(airiqh->wlc), __FUNCTION__, MALLOCED(airiqh->wlc->osh)));
			return;
		}

		airiq_event->airiq_event_type = AIRIQ_EVENT_SCAN_COMPLETE_V2;
		airiq_event->data_len = sizeof(airiq_event_t) + sizeof(airiq_scan_complete_t);
		airiq_event->scan_status[radio] = status;
		airiq_event->pkt_counter = airiqh->pkt_up_counter++;
		memset(&airiq_scan_complete_msg, 0, sizeof(airiq_scan_complete_msg));
		airiq_scan_complete_msg.message_type = MESSAGE_TYPE_SCAN_COMPLETE;
		airiq_scan_complete_msg.unit = radio;
		airiq_scan_complete_msg.size_bytes = sizeof(airiq_scan_complete_t);
		airiq_scan_complete_msg.corerev = airiqh->wlc->pub->corerev;
		memcpy(airiq_event->data, &airiq_scan_complete_msg, sizeof(airiq_scan_complete_t));

		wlc_mac_event(airiqh->wlc, WLC_E_AIRIQ_EVENT, NULL, WLC_E_STATUS_SUCCESS,
			0, 0, (void*)(airiq_event), airiq_event->data_len);
		MFREE(airiqh->wlc->osh, airiq_event,
			sizeof(airiq_event_t) + sizeof(airiq_scan_complete_t));
		return;

	} else {
		WL_ERROR(("wl%d: %s: invalid radio number %d > %d\n", WLCWLUNIT(airiqh->wlc),
			__FUNCTION__, radio, SCAN_COMPLETE_RADIOS - 1));
	}
}

#ifdef DONGLEBUILD
static bool
BCMATTACHFN(wlc_airiq_nvram_enable)(void)
{
	const char *var   = getvar(NULL, "airiq_enable");
	if (var == NULL)
		return FALSE;
	int airiq_enable  = bcm_strtoul(var, NULL, 0);
	if (airiq_enable  == 1) {
		return TRUE;
	} else {
		return FALSE;
	}
}
#endif

#ifndef DONGLEBUILD
#ifdef WLPHYDSP
/*
 * Check if single capture mode is requested via nvram.
 * Returns TRUE only if airiq_cap_multiple=0 is explicitly set.
 * Default (no nvram var or any other value) returns FALSE,
 * meaning multiple capture mode is used by default.
 */
static bool
BCMATTACHFN(wlc_airiq_nvram_cap_single)(void)
{
	const char *var = getvar(NULL, "airiq_cap_multiple");
	int airiq_cap_multiple;

	if (var == NULL)
		return FALSE;  /* Default: use multiple capture */
	airiq_cap_multiple = bcm_strtoul(var, NULL, 0);
	if (airiq_cap_multiple == 0) {
		return TRUE;   /* Explicitly set to 0: use single capture */
	} else {
		return FALSE;  /* Any other value: use multiple capture */
	}
}
#endif /* #ifdef WLPHYDSP */
#endif /* #ifndef DONGLEBUILD */

bool
BCMATTACHFN(wlc_airiq_valid)(wlc_info_t *wlc)
{
	if (AIRIQ_11BE(wlc->pub->corerev) || AIRIQ_11BN(wlc->pub->corerev)) {
#ifdef DONGLEBUILD
		return wlc_airiq_nvram_enable();
#else
		return TRUE;
#endif
	} else {
		return FALSE;
	}
}

static void _wlc_airiq_msg_sendup(airiq_info_t *airiqh)
{
	airiq_message_header_t *msg;

	/* configure header */
	msg = (airiq_message_header_t *)airiqh->fft_buffer;
	msg->message_type = MESSAGE_TYPE_BUNDLE;
	msg->size_bytes = airiqh->bundle_size;
	msg->corerev = airiqh->wlc->pub->corerev;
	msg->unit = airiqh->wlc->pub->unit;

	WL_AIRIQ_MSGTEST(("wl%d: %s: SENDING %d msgs %d bytes freespace=%d\n",
		WLCWLUNIT(airiqh->wlc), __FUNCTION__,
		airiqh->bundle_msg_cnt, msg->size_bytes,
		airiqh->bundle_capacity - airiqh->bundle_size));

	wl_airiq_sendup_data(airiqh, airiqh->fft_buffer, airiqh->bundle_size, AIRIQ_EVENT_DATA);
	wlc_airiq_msg_reset(airiqh);
}

/* Message bundling code */
int wlc_airiq_msg_sendup(airiq_info_t *airiqh, int32 length, bool force_sendup)
{
	int32 total = length + airiqh->bundle_size;
	int32 free_space;
	bool sendup;

	if (total > airiqh->bundle_capacity) {
		WL_ERROR(("wl%d: %s: too big: (%d+%d) %d > %d\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__,
			length, airiqh->bundle_size, total, airiqh->bundle_capacity));
		return -1;
	}

	airiqh->bundle_size += length;
	airiqh->bundle_write_ptr += length;
	airiqh->bundle_msg_cnt++;

	free_space = airiqh->bundle_capacity - airiqh->bundle_size;

	/* Cannot fit one more -> sendup */
	sendup = force_sendup || (free_space < length);

	if (sendup) {
		_wlc_airiq_msg_sendup(airiqh);
	} else {
		WL_AIRIQ_MSGTEST(("wl%d: %s: [QUEUE-%d byte] %d msgs %d bytes freespace=%d\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__, length,
			airiqh->bundle_msg_cnt, airiqh->bundle_size, free_space));
	}

	return BCME_OK;
}

void wlc_airiq_msg_reset(airiq_info_t *airiqh)
{
	airiqh->bundle_capacity = FFT_BUF_SIZE;
	airiqh->bundle_msg_cnt = 0;
	airiqh->bundle_size = sizeof(airiq_bundle_header_t);
	airiqh->bundle_write_ptr = airiqh->fft_buffer + sizeof(airiq_bundle_header_t);
	/* bundle message header is implemented in wlc_airiq_msg_sendup */
}

/* Returns buffer pointer for writing a message to the bundle.
 * If there is insufficient free space, sendup the buffer and reset.
 */
uint8 *wlc_airiq_msg_get_buffer(airiq_info_t *airiqh, int32 length)
{
	int freebytes;

	/* bundles multiple FFT's into one event */
	/* sufficient space? */
	freebytes = airiqh->bundle_capacity - airiqh->bundle_size;

	ASSERT(freebytes >= 0);

	if (freebytes <= length) {
		WL_AIRIQ_MSGTEST(("wl%d: %s: [SEND] %d msgs queued/total %d/%d (%d free)\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__,
			airiqh->bundle_msg_cnt, airiqh->bundle_size,
			airiqh->bundle_capacity, freebytes));
		/* send bundle and reset */
		_wlc_airiq_msg_sendup(airiqh);
	} else {
		WL_AIRIQ_MSGTEST(("wl%d: %s: %d msgs queued/total %d/%d (%d free)\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__,
			airiqh->bundle_msg_cnt, airiqh->bundle_size,
			airiqh->bundle_capacity, freebytes));
	}

	if (length >= airiqh->bundle_capacity) {
		WL_ERROR(("wl%d: %s: requested length %d exceeds buffer capacity %d\n",
			WLCWLUNIT(airiqh->wlc), __FUNCTION__, length, airiqh->bundle_capacity));
		return NULL;
	}
	return airiqh->bundle_write_ptr;
}

/**
 * Interrupt handler for processing airIQ_done.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */

static uint32
phy_handler_airiq_done(uint32 intstatus, void *cbdata)
{
#ifdef WLPHYDSP
	phy_info_t *pi;
	airiq_info_t *airiq = (airiq_info_t *)cbdata;

	if (!airiq->wlc->pub->up) {
		/* Interface down */
		return 0;
	}
	/* revert to reset state */
	pi = WLC_PI(airiq->wlc);
	MOD_PHYREG(pi, airIqCtrl0, airIqEn, 0);
	MOD_PHYREG(pi, airIqCtrl0, airIqSWReset, 1);

	if (!airiq->iq_capture_enable) {
		// IQ capture disabled - toss the IQ sample
		return 0;
	}

	wlc_airiq_phyiqcapture(airiq);
#endif /* WLPHYDSP */
	return 0;
}

/**
 * Interrupt handler for processing airIQ_full.
 *
 * @param intstatus	Interrupt status.
 * @param cbdata	Context as specified during registration.
 * @return		Interrupts for which to reschedule the interrupt handler.
 */
static uint32
phy_handler_airiq_full(uint32 intstatus, void *cbdata)
{
#ifdef WLPHYDSP
	phy_info_t *pi;
	airiq_info_t *airiq = (airiq_info_t *)cbdata;

	if (!airiq->wlc->pub->up) {
		/* Interface down */
		return 0;
	}
	/* revert to reset state */
	pi = WLC_PI(airiq->wlc);
	MOD_PHYREG(pi, airIqCtrl0, airIqEn, 0);
	MOD_PHYREG(pi, airIqCtrl0, airIqSWReset, 1);
#endif /* WLPHYDSP */
	return 0;
}

void wlc_airiq_read_hme_hdr(airiq_info_t *airiqh)
{
#if defined(DONGLEBUILD)
	airiq_hme_hdr_t *airiq_hme_hdr;
	haddr64_t haddr64;

	HADDR64_HI_SET(haddr64, HADDR64_HI(airiqh->hme_haddr64));
	HADDR64_LO_SET(haddr64, HADDR64_LO(airiqh->hme_haddr64));
	airiq_hme_hdr = &(airiqh->airiq_hme_hdr);
	if (hme_h2d_xfer(&haddr64, (void *) airiq_hme_hdr, sizeof(airiq_hme_hdr_t),
				TRUE, HME_USER_NOOP) < 0) {
		WL_ERROR(("hme_h2d_xfer failed\n"));
		ASSERT(0);
	}
#endif
	return;
}

void wlc_airiq_write_hme_hdr(airiq_info_t *airiqh)
{
#if defined(DONGLEBUILD)
	airiq_hme_hdr_t *airiq_hme_hdr;
	haddr64_t haddr64;

	HADDR64_HI_SET(haddr64, HADDR64_HI(airiqh->hme_haddr64));
	HADDR64_LO_SET(haddr64, HADDR64_LO(airiqh->hme_haddr64));
	airiq_hme_hdr = &(airiqh->airiq_hme_hdr);
	if (hme_d2h_xfer((void *) airiq_hme_hdr, &haddr64, sizeof(airiq_hme_hdr_t),
				TRUE, HME_USER_NOOP) < 0) {
		WL_ERROR(("hme_h2d_xfer failed\n"));
		ASSERT(0);
	}
#endif
	return;
}
void wlc_airiq_reset_hme_hdr(airiq_info_t *airiqh)
{
#if defined(DONGLEBUILD)
	airiqh->airiq_hme_hdr.external_blanking_cnt = 0;
	airiqh->airiq_hme_hdr.p1c_blanking_cnt = 0;
	airiqh->airiq_hme_hdr.total_capture_cnt = 0;
	airiqh->airiq_hme_hdr.state = AIRIQ_HME_COPY_TODO;
	airiqh->airiq_hme_hdr.copy_cnt = 0;
	wlc_airiq_write_hme_hdr(airiqh);
#endif
	return;
}

/* Read blanking counters from HME header and update */
void wlc_airiq_update_blanking_cnts(airiq_info_t *airiqh)
{
#if defined(DONGLEBUILD)
	wlc_airiq_read_hme_hdr(airiqh);
	airiqh->external_blanking_cnt += airiqh->airiq_hme_hdr.external_blanking_cnt;
	airiqh->p1c_blanking_cnt += airiqh->airiq_hme_hdr.p1c_blanking_cnt;
	airiqh->total_capture_cnt += airiqh->airiq_hme_hdr.total_capture_cnt;
#endif
	return;
}

/* reset  blanking counters  */
void wlc_airiq_reset_blanking_cnts(airiq_info_t *airiqh)
{
#if defined(DONGLEBUILD)
	airiqh->airiq_hme_hdr.external_blanking_cnt = 0;
	airiqh->airiq_hme_hdr.p1c_blanking_cnt = 0;
	airiqh->airiq_hme_hdr.total_capture_cnt = 0;
	airiqh->airiq_hme_hdr.state = AIRIQ_HME_COPY_TODO;
	airiqh->airiq_hme_hdr.copy_cnt = 0;
	wlc_airiq_write_hme_hdr(airiqh);
#endif
	airiqh->external_blanking_cnt = 0;
	airiqh->p1c_blanking_cnt = 0;
	airiqh->total_capture_cnt = 0;

	return;
}
