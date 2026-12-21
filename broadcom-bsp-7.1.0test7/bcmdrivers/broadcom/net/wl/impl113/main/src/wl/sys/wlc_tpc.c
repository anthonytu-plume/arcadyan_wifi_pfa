/*
 * 802.11h TPC and wl power control module source file
 * Broadcom 802.11abg Networking Device Driver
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
 * $Id: wlc_tpc.c 879695 2026-09-29 01:46:48Z $
 */

#include <wlc_cfg.h>

#ifdef WLTPC
#include <typedefs.h>
#include <bcmdefs.h>
#include <osl.h>
#include <bcmendian.h>
#include <bcmutils.h>
#include <siutils.h>
#include <wlioctl.h>
#include <d11.h>
#include <wlc_rate.h>
#include <wlc_pub.h>
#include <wlc_bsscfg.h>
#include <wlc_channel.h>
#include <wlc.h>
#include <wlc_mbss.h>
#include <wlc_scb.h>
#include <wlc_11h.h>
#include <wlc_tpc.h>
#include <wlc_channel.h>
#include <wlc_clm.h>
#include <wlc_stf.h>
#include <wlc_ie_mgmt.h>
#include <wlc_ie_mgmt_ft.h>
#include <wlc_ie_mgmt_vs.h>
#include <wlc_rspec.h>
#include <wlc_dump.h>
#include <wlc_iocv.h>
#include <phy_tpc_api.h>
#include <phy_tssical_api.h>
#include <phy_utils_api.h>
#include <wlc_event_utils.h>
#include <wlc_ap.h>
#include <bcmstdlib_s.h>
#ifdef WL11BN
#include <wlc_uhr.h>
#include <wlc_uhr_priv.h>
#include <wlc_scb.h>
#include <wlc_uhr_npca.h>
#endif /* WL11BN */
#if BAND6G && defined(WL_ANTGAIN6G)
#include <wlc_antgain6g.h>
#endif /* BAND6G && WL_ANTGAIN6G */

#define TPC_REPORT_ELEMENT_LEN	7

/*
 * Use wlc->home_chanspec instead of the active PHY chanspec to ensure curpower
 * always reports limits for the configured BSS channel. This prevents features
 * like trim_wifi (which temporarily reduces physical BW) from truncating the output.
 */
#define WLC_CURPOWER_CHANSPEC(wlc) (wlc)->home_chanspec

/* IOVar table */
/* No ordering is imposed */
enum {
	IOV_TPC_RPT_OVERRIDE,
	IOV_AP_TPC_MODE,	/* ap tpc mode */
	IOV_AP_TPC_PERIOD,	/* ap tpc periodicity */
	IOV_AP_TPC_LM,		/* ap tpc link margins */
	IOV_CONSTRAINT,
	IOV_CURPOWER,
	IOV_CURTXCTRL,
	IOV_TARGETPOWER_MAX,
	IOV_CHANSPEC_TXPWR_MAX,
	IOV_CHANSPEC_REG_TXPWR,
	IOV_ADJ_EST_POWER,
	IOV_LAST
};

static const bcm_iovar_t wlc_tpc_iovars[] = {
#if (defined(WLTEST) && !defined(WLTEST_DISABLED))
	{"tpc_rpt_override", IOV_TPC_RPT_OVERRIDE, (0), 0, IOVT_UINT16, 0},
#endif
#ifdef WL_AP_TPC
	{"tpc_mode", IOV_AP_TPC_MODE, (0), 0, IOVT_UINT8, 0},
	{"tpc_period", IOV_AP_TPC_PERIOD, (0), 0, IOVT_UINT8, 0},
	{"tpc_lm", IOV_AP_TPC_LM, (0), 0, IOVT_UINT16, 0},
#endif
	{"constraint", IOV_CONSTRAINT, (0), 0, IOVT_UINT8, 0},
#if defined(WL_EXPORT_CURPOWER)
	{"curpower", IOV_CURPOWER, (IOVF_GET_UP), 0, IOVT_UINT8, 0},
	{"curtxctrl", IOV_CURTXCTRL, (IOVF_GET_UP), 0, IOVT_UINT8, 0},
#endif
	{"txpwr_target_max", IOV_TARGETPOWER_MAX, (IOVF_GET_UP), 0, IOVT_BUFFER, 0},
#ifdef WL_CHANSPEC_TXPWR_MAX
	{"chanspec_txpwr_max", IOV_CHANSPEC_TXPWR_MAX, (0), 0, IOVT_BUFFER,
	WL_CHANSPEC_TXPWR_MAX_LEN},
	{"chanspec_reg_txpwr", IOV_CHANSPEC_REG_TXPWR, (0), 0, IOVT_BUFFER,
	WL_CHANSPEC_REG_TXPWR_LEN},
#endif /* WL_CHANSPEC_TXPWR_MAX */
	{"txpwr_adj_est", IOV_ADJ_EST_POWER, (IOVF_GET_UP), 0, IOVT_BUFFER, 0},
	{NULL, 0, 0, 0, 0, 0}
};

/* ioctl table */
static const wlc_ioctl_cmd_t wlc_tpc_ioctls[] = {
	{WLC_SEND_PWR_CONSTRAINT, 0, sizeof(int)}
};

/* TPC module info */
struct wlc_tpc_info {
	wlc_info_t *wlc;
	uint16 tpc_rpt_override;	/* overrides for tpc report. */
	uint8 ap_tpc;
	uint8 ap_tpc_interval;
	uint16 scbh;			/* scb cubby handle */
	uint16 sec_cfgh;		/* bsscfg secondary cubby handle */
	int8 txpwr_local_max;		/* regulatory local txpwr max */
	uint8 txpwr_local_constraint;	/* local power contraint in dB */
	uint8 pwr_constraint;
	int8 txpwr_cap_min;		/* Min Txpower advertised in the 11h power cap IE */
};

/* local functions */
static int wlc_tpc_doiovar(void *ctx, uint32 actionid,
	void *params, uint p_len, void *arg, uint len, uint val_size, struct wlc_if *wlcif);
#if defined(BCMDBG)
static int wlc_tpc_dump(void *ctx, struct bcmstrbuf *b);
#endif
static int wlc_tpc_doioctl(void *ctx, uint cmd, void *arg, uint len, struct wlc_if *wlcif);

#ifdef WL_AP_TPC
static watchdog_result_t wlc_tpc_watchdog(void *ctx);
static int wlc_ap_tpc_scb_init(void *ctx, struct scb *scb);
static void wlc_ap_tpc_req(wlc_tpc_info_t *tpc);
static int wlc_ap_bss_tpc_get(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg);
#ifdef BCMDBG
static void wlc_ap_tpc_scb_dump(void *ctx, struct scb *scb, struct bcmstrbuf *b);
static void wlc_ap_tpc_bsscfg_dump(void *ctx, wlc_bsscfg_t *cfg, struct bcmstrbuf *b);
#else
#define wlc_ap_tpc_scb_dump NULL
#define wlc_ap_tpc_bsscfg_dump NULL
#endif
#endif /* WL_AP_TPC */

#ifdef WL_AP_TPC
static int wlc_ap_tpc_setup(wlc_tpc_info_t *tpc, uint8 mode);
static void wlc_ap_tpc_rpt_upd(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg,
	struct dot11_management_header *hdr,
	dot11_tpc_rep_t *rpt, int8 rssi, ratespec_t rspec);
#else
#define wlc_ap_tpc_setup(tpc, mode) BCME_OK
#define wlc_ap_tpc_rpt_upd(tpc, cfg, hdr, rpt, rssi, rspec) do {} while (0)
#endif /* !WL_AP_TPC */

#if (defined(WLTEST) && !defined(WLTEST_DISABLED))
static void wlc_tpc_rpt_ovrd(wlc_tpc_info_t *tpc, dot11_tpc_rep_t *rpt);
#else
#define wlc_tpc_rpt_ovrd(tpc, rpt) do {} while (0)
#endif

#if defined(WL_EXPORT_CURPOWER)
static int wlc_tpc_get_current(wlc_tpc_info_t *tpc, tx_pwr_rpt_t *pwr_to_wl, uint len,
				wlc_bsscfg_t *bsscfg);
static int wlc_tpc_get_current_txctrl(wlc_tpc_info_t *tpc, tx_ctrl_rpt_t *txctrl_to_wl, uint len);
#else
#define wlc_tpc_get_current(tpc, pwr, len) BCME_ERROR
#define wlc_tpc_get_current_txctrl(tpc, pwr, len) BCME_ERROR
#endif

static int wlc_tpc_get_txpwr_target_max(wlc_tpc_info_t *tpc, void *pwr, uint len);
static int wlc_tpc_get_txpwr_adj_est(wlc_tpc_info_t *tpc, void *pwr, uint len);
#ifdef WL_CHANSPEC_TXPWR_MAX
static int wlc_tpc_get_txpwr_max(wlc_info_t *wlc,
	wl_chanspec_txpwr_max_t *arg, wl_chanspec_txpwr_max_t *params);
#endif /* WL_CHANSPEC_TXPWR_MAX */

/* IE mgmt */
#ifdef AP
static uint wlc_tpc_calc_pwr_const_ie_len(void *ctx, wlc_iem_calc_data_t *data);
static int wlc_tpc_write_pwr_const_ie(void *ctx, wlc_iem_build_data_t *data);
static uint wlc_tpc_calc_rpt_ie_len(void *ctx, wlc_iem_calc_data_t *data);
static int wlc_tpc_write_rpt_ie(void *ctx, wlc_iem_build_data_t *data);
#endif
static uint wlc_tpc_calc_brcm_ie_len(void *ctx, wlc_iem_calc_data_t *data);
static int wlc_tpc_write_brcm_ie(void *ctx, wlc_iem_build_data_t *data);
#ifdef STA
static int wlc_tpc_bcn_parse_pwr_const_ie(void *ctx, wlc_iem_parse_data_t *data);
#ifdef BCMDBG
static int wlc_tpc_bcn_parse_rpt_ie(void *ctx, wlc_iem_parse_data_t *data);
#endif
#endif /* STA */

#if defined(WL_EXPORT_CURPOWER)
#if BAND6G && defined(WL_ANTGAIN6G)
static int wlc_tpc_get_6g_dirgain(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl);
#endif
static uint8 wlc_tpc_chanspec_to_curpwrbw(wlc_info_t *wlc, chanspec_t chanspec);
#endif /* WL_EXPORT_CURPOWER */

#ifdef WL_AP_TPC
typedef struct {
	int8 sta_link_margin;	/* STAs present link margin */
	int8 ap_link_margin;	/* APs present link margin */
} ap_tpc_scb_cubby_t;

#define AP_TPC_SCB_CUBBY(tpc, scb) ((ap_tpc_scb_cubby_t *)SCB_CUBBY(scb, (tpc)->scbh))

typedef struct {
	int8 sta_link_margin;	/* STAs present link margin */
	int8 ap_link_margin;	/* APs present link margin */
} ap_tpc_bsscfg_cubby_t;

#define AP_TPC_BSSCFG_CUBBY(tpc, cfg) \
	((ap_tpc_bsscfg_cubby_t *)BSSCFG_SECCUBBY(cfg, (tpc)->sec_cfgh))

#endif /* WL_AP_TPC */

/* This includes the auto generated ROM IOCTL/IOVAR patch handler C source file (if auto patching is
 * enabled). It must be included after the prototypes and declarations above (since the generated
 * source file may reference private constants, types, variables, and functions).
 */
#include <wlc_patch.h>

wlc_tpc_info_t *
BCMATTACHFN(wlc_tpc_attach)(wlc_info_t *wlc)
{
	wlc_tpc_info_t *tpc;
#ifdef AP
	uint16 bcnfstbmp = FT2BMP(FC_BEACON) | FT2BMP(FC_PROBE_RESP);
#endif

	if ((tpc = MALLOCZ(wlc->osh, sizeof(wlc_tpc_info_t))) == NULL) {
		WL_ERROR(("wl%d: %s: out of mem, malloced %d bytes\n",
			wlc->pub->unit, __FUNCTION__, MALLOCED(wlc->osh)));
		goto fail;
	}
	tpc->wlc = wlc;

#ifdef WL_AP_TPC
	/* reserve cubby in the scb container for per-scb private data */
	if (wlc_scb_cubby_reserve(wlc, sizeof(ap_tpc_scb_cubby_t), 0, &tpc->scbh, NULL,
		wlc_ap_tpc_scb_init, NULL, wlc_ap_tpc_scb_dump, (void *)tpc)) {
		WL_ERROR(("wl%d: %s: wlc_scb_cubby_reserve failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	/* reserve cubby in the bsscfg container for per-bsscfg private data */
	if (wlc_bsscfg_cubby_reserve(wlc, 0, sizeof(ap_tpc_bsscfg_cubby_t), NULL, &tpc->sec_cfgh,
		NULL, NULL, wlc_ap_tpc_bsscfg_dump, (void *)tpc)) {
		WL_ERROR(("wl%d: %s: wlc_bsscfg_cubby_reserve failed\n",
			wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
#endif /* WL_AP_TPC */

	/* register IE mgmt callback */
	/* calc/build */
#ifdef AP
	/* bcn/prbrsp */
	if (wlc_iem_add_build_fn_mft(wlc->iemi, bcnfstbmp, DOT11_MNG_PWR_CONSTRAINT_ID,
	            wlc_tpc_calc_pwr_const_ie_len, wlc_tpc_write_pwr_const_ie, tpc) != BCME_OK) {
		WL_ERROR(("wl%d: %s wlc_iem_add_build_fn failed, pwr const in bcn\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	if (wlc_iem_add_build_fn_mft(wlc->iemi, bcnfstbmp, DOT11_MNG_TPC_REPORT_ID,
	            wlc_tpc_calc_rpt_ie_len, wlc_tpc_write_rpt_ie, tpc) != BCME_OK) {
		WL_ERROR(("wl%d: %s wlc_iem_add_build_fn failed, tpc rpt in bcn\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
#endif /* AP */
	/* prbreq */
	if (wlc_iem_vs_add_build_fn(wlc->iemi, FC_PROBE_REQ, WLC_IEM_VS_IE_PRIO_BRCM_TPC,
	            wlc_tpc_calc_brcm_ie_len, wlc_tpc_write_brcm_ie, tpc) != BCME_OK) {
		WL_ERROR(("wl%d: %s wlc_iem_add_build_fn() failed, tpc rpt in bcn\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
	/* parse */
#ifdef STA
	/* bcn */
	if (wlc_iem_add_parse_fn(wlc->iemi, FC_BEACON, DOT11_MNG_PWR_CONSTRAINT_ID,
	                         wlc_tpc_bcn_parse_pwr_const_ie, tpc) != BCME_OK) {
		WL_ERROR(("wl%d: %s wlc_iem_add_parse_fn failed, pwr const in bcn\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
#ifdef BCMDBG
	if (wlc_iem_add_parse_fn(wlc->iemi, FC_BEACON, DOT11_MNG_TPC_REPORT_ID,
	                         wlc_tpc_bcn_parse_rpt_ie, tpc) != BCME_OK) {
		WL_ERROR(("wl%d: %s wlc_iem_add_parse_fn failed, tpc rpt in bcn\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}
#endif
#endif /* STA */

#if defined(BCMDBG)
	if (wlc_dump_add_fns(wlc, "tpc", wlc_tpc_dump, NULL, tpc) != BCME_OK) {
		goto fail;
	}
#endif

	if (wlc_module_register(wlc->pub, wlc_tpc_iovars, "tpc", tpc, wlc_tpc_doiovar,
	                        NULL, NULL, NULL) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_module_register() failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

#ifdef WL_AP_TPC
	wlc_watchdog_add(wlc, wlc_tpc_watchdog, tpc);
#endif /* WL_AP_TPC */

	if (wlc_module_add_ioctl_fn(wlc->pub, tpc, wlc_tpc_doioctl,
	                            ARRAYSIZE(wlc_tpc_ioctls), wlc_tpc_ioctls) != BCME_OK) {
		WL_ERROR(("wl%d: %s: wlc_module_add_ioctl_fn() failed\n",
		          wlc->pub->unit, __FUNCTION__));
		goto fail;
	}

	tpc->txpwr_cap_min = WL_RATE_DISABLED;

	return tpc;

	/* error handling */
fail:
	MODULE_DETACH(tpc, wlc_tpc_detach);
	return NULL;
}

void
BCMATTACHFN(wlc_tpc_detach)(wlc_tpc_info_t *tpc)
{
	wlc_info_t *wlc;

	if (tpc == NULL)
		return;

	wlc = tpc->wlc;

	(void)wlc_module_remove_ioctl_fn(wlc->pub, tpc);
	wlc_module_unregister(wlc->pub, "tpc", tpc);

	MFREE(wlc->osh, tpc, sizeof(wlc_tpc_info_t));
}

#ifdef WL_CHANSPEC_TXPWR_MAX
static int
wlc_tpc_get_txpwr_max(wlc_info_t *wlc,
	wl_chanspec_txpwr_max_t *arg, wl_chanspec_txpwr_max_t *params)
{
	char abbrev[WLC_CNTRY_BUF_SZ] = {0};
	wl_uint32_list_t *list = NULL;
	uint16 alloc_len, cnt;
	chanspec_t chanspec;
	enum wlc_bandunit bandunit;
	int err = 0;
	ppr_t *ppr_txpwr = NULL, *srommax = NULL;
	int8 min_srom;
	bool txpwr_chspec_bw_rate = FALSE;

	alloc_len = ((1 + WL_NUMCHANSPECS) * sizeof(uint32));

	list = (wl_uint32_list_t *)MALLOCZ(wlc->osh, alloc_len);
	if (list == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	chanspec = params->txpwr[0].chanspec;
	WL_INFORM(("input: chanspec: %x\n", chanspec));
	if (chanspec == 0) {
		uint8 bw_mask;

		FOREACH_WLC_BAND(wlc, bandunit) {
			switch (bandunit) {
			case BAND_2G_INDEX:
				bw_mask = WLC_BW_CAP_40MHZ;
				break;
			case BAND_6G_INDEX:
#ifdef WL11BE
				bw_mask = WLC_BW_CAP_320MHZ;
#else
				bw_mask = WLC_BW_CAP_160MHZ;
#endif /* WL11BE */
				break;
			default:
				ASSERT(0);
				/* fall through */
			case BAND_5G_INDEX:
				bw_mask = WLC_BW_CAP_160MHZ;
				break;
			}

			wlc_get_valid_chanspecs(wlc->cmi, list, bandunit, bw_mask, abbrev);
		}
	} else {
		wlc_get_valid_chanspecs(wlc->cmi, list, CHSPEC_BANDUNIT(chanspec),
			wlc_chspec_bw2bwcap_bit(CHSPEC_BW(chanspec)), abbrev);
	}

	if (params->txpwr[0].txpwr_max & WL_CHANSPEC_TXPWR_MAX_CHSPEC_BW) {
		txpwr_chspec_bw_rate = TRUE;
	}

	arg->count = list->count;
	arg->len = WL_CHANSPEC_TXPWR_MAX_LEN;
	arg->ver = WL_CHANSPEC_TXPWR_MAX_VER;

	if ((ppr_txpwr = ppr_create(wlc->osh, ppr_get_max_bw())) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	if ((srommax = ppr_create(wlc->osh, ppr_get_max_bw())) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	for (cnt = 0; cnt < list->count; cnt++) {
		chanspec = (chanspec_t)(list->element[cnt]);

		ppr_clear(ppr_txpwr);
		ppr_clear(srommax);
		/* use the control channel to get the regulatory limits and srom max/min */
#if BAND6G
		if (wlc_ap_afc_info_exist(wlc)) {
			/* fill ppr with RL incorporating AFC/LP/SP limits */
			wlc_channel_afc_regulatory_limits(wlc->cmi, chanspec, ppr_txpwr, TRUE,
				FALSE, NULL);
		} else
#endif /* BAND6G */
		{
			wlc_channel_reg_limits(wlc->cmi, chanspec, ppr_txpwr, NULL, NULL);
		}
		/* Fix core (last) argument */
		wlc_phy_txpower_sromlimit(WLC_PI(wlc), chanspec, (uint8*)&min_srom, srommax, 0);

		/* bound the regulatory limit by srom min/max */
		ppr_apply_vector_ceiling(ppr_txpwr, srommax);
		ppr_apply_min(ppr_txpwr, min_srom);

		arg->txpwr[cnt].chanspec = chanspec;
		arg->txpwr[cnt].txpwr_max = txpwr_chspec_bw_rate ?
			ppr_get_max_for_bw(ppr_txpwr, PPR_CHSPEC_BW(chanspec)) :
				ppr_get_max(ppr_txpwr);
		WL_INFORM(("chspec:%x max: %d\n", chanspec, arg->txpwr[cnt].txpwr_max));
	}

done:
	if (ppr_txpwr)
		ppr_delete(wlc->osh, ppr_txpwr);
	if (srommax)
		ppr_delete(wlc->osh, srommax);
	if (list)
		MFREE(wlc->osh, list, alloc_len);

	return err;
}

static int
wlc_tpc_get_reg_txpwr(wlc_info_t *wlc,
	wl_chanspec_reg_txpwr_t *arg, wl_chanspec_reg_txpwr_t *reg_params)
{
	char abbrev[WLC_CNTRY_BUF_SZ] = {0};
	wl_uint32_list_t *list = NULL;
	uint16 alloc_len, cnt;
	chanspec_t chanspec;
	enum wlc_bandunit bandunit;
	int err = 0;

	alloc_len = ((1 + WL_NUMCHANSPECS) * sizeof(uint32));

	list = (wl_uint32_list_t *)MALLOCZ(wlc->osh, alloc_len);
	if (list == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	chanspec = reg_params->reg_txpwr[0].chanspec;
	WL_INFORM(("input: chanspec: %x\n", chanspec));
	if (chanspec == 0) {
		FOREACH_WLC_BAND(wlc, bandunit) {
			if (bandunit == BAND_2G_INDEX)
				wlc_get_valid_chanspecs(wlc->cmi, list, bandunit,
					WLC_BW_CAP_40MHZ, abbrev);
			else
				wlc_get_valid_chanspecs(wlc->cmi, list, bandunit,
					WLC_BW_CAP_20MHZ, abbrev);
		}
	} else {
		wlc_get_valid_chanspecs(wlc->cmi, list, CHSPEC_BANDUNIT(chanspec),
			wlc_chspec_bw2bwcap_bit(CHSPEC_BW(chanspec)), abbrev);
	}

	arg->count = list->count;
	arg->len = WL_CHANSPEC_REG_TXPWR_LEN;
	arg->ver = WL_CHANSPEC_REG_TXPWR_VER;

	for (cnt = 0; cnt < list->count; cnt++) {
		chanspec = (chanspec_t)(list->element[cnt]);

		arg->reg_txpwr[cnt].chanspec = chanspec;
		if (CHSPEC_BANDUNIT(chanspec) == BAND_6G_INDEX) {
			clm_tpe_regulatory_limits_t limits;
			clm_country_locales_t locales;
			clm_country_t country;
			wlc_cm_info_t *wlc_cmi = wlc->cmi;
			clm_result_t ret;
			country = wlc_channel_country(wlc_cmi);
			if (country == CLM_ITER_NULL) {
				ret = wlc_country_lookup_direct(wlc_channel_ccode(wlc_cmi),
						wlc_channel_regrev(wlc_cmi), &country);
				if (ret != CLM_RESULT_OK) {
					wlc_channel_setcountry(wlc_cmi, CLM_ITER_NULL);
					err = BCME_ERROR;
					goto done;
				} else {
					wlc_channel_setcountry(wlc_cmi, country);
				}
			}

			ret = wlc_get_locale(country, &locales);
			if (ret != CLM_RESULT_OK) {
				err = BCME_ERROR;
				goto done;
			}

			wlc_get_6g_tpe_reg_max_power(wlc_cmi, &locales, &limits,
				CLM_REGULATORY_LIMIT_DEST_CLIENT,
				CLM_DEVICE_CATEGORY_LP, chanspec);
			/* 6dbm is added to client power level to convert it to AP power level */
			arg->reg_txpwr[cnt].reg_txpwr = limits.limit[0][0] + 6;

		} else {
			arg->reg_txpwr[cnt].reg_txpwr =
				wlc_get_reg_max_power_for_channel(wlc->cmi, chanspec, TRUE);
		}
		WL_INFORM(("chspec:%x max: %d\n", chanspec, arg->reg_txpwr[cnt].reg_txpwr));
	}

done:
	if (list) {
		MFREE(wlc->osh, list, alloc_len);
	}
	return err;
}
#endif /* WL_CHANSPEC_TXPWR_MAX */

/**
 * @params[in]  - Incoming parameters from user space
 * @params[out] - User space provided buffer that will be written by this function
 */
static int
wlc_tpc_doiovar(void *ctx, uint32 actionid,
	void *params, uint p_len, void *arg, uint len, uint val_size, struct wlc_if *wlcif)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_info_t *wlc = tpc->wlc;
	int err = 0;
	int32 int_val = 0;
	int32 int_val2 = 0;
	int32 *ret_int_ptr = (int32 *)arg;	/* convenience int ptr for 4-byte gets
						 * (requires int aligned arg).
						 */
	bool bool_val;
	bool bool_val2;
	wlc_bsscfg_t *bsscfg = wlc_bsscfg_find_by_wlcif(wlc, wlcif);

	BCM_REFERENCE(val_size);
	BCM_REFERENCE(bsscfg);
	ASSERT(bsscfg != NULL);

	/* convenience int and bool vals for first 8 bytes of buffer */
	if (p_len >= (int)sizeof(int_val))
		bcopy(params, &int_val, sizeof(int_val));

	if (p_len >= (int)sizeof(int_val) * 2)
		bcopy((void*)((uintptr)params + sizeof(int_val)), &int_val2, sizeof(int_val));

	bool_val = (int_val != 0) ? TRUE : FALSE;
	bool_val2 = (int_val2 != 0) ? TRUE : FALSE;
	BCM_REFERENCE(bool_val);
	BCM_REFERENCE(bool_val2);
	BCM_REFERENCE(ret_int_ptr);

	/* Do the actual parameter implementation */
	switch (actionid) {
#if (defined(WLTEST) && !defined(WLTEST_DISABLED))
	case IOV_GVAL(IOV_TPC_RPT_OVERRIDE):
		*ret_int_ptr = (int32)tpc->tpc_rpt_override;
		break;
	case IOV_SVAL(IOV_TPC_RPT_OVERRIDE):
		tpc->tpc_rpt_override = (uint16)int_val;
		break;
#endif
#ifdef WL_AP_TPC
	case IOV_GVAL(IOV_AP_TPC_MODE):
		*ret_int_ptr = tpc->ap_tpc;
		break;
	case IOV_SVAL(IOV_AP_TPC_MODE):
		err = wlc_ap_tpc_setup(tpc, (uint8)int_val);
		break;
	case IOV_GVAL(IOV_AP_TPC_PERIOD):
		*ret_int_ptr = tpc->ap_tpc_interval;
		break;
	case IOV_SVAL(IOV_AP_TPC_PERIOD):
		if (!WL11H_ENAB(wlc)) {
			err = BCME_UNSUPPORTED;
			break;
		}
		tpc->ap_tpc_interval = (uint8)int_val;
		break;
	case IOV_GVAL(IOV_AP_TPC_LM):
		if (!tpc->ap_tpc) {
			err = BCME_EPERM;
			break;
		}

		*ret_int_ptr = wlc_ap_bss_tpc_get(tpc, bsscfg);
		break;
#endif /* WL_AP_TPC */
	case IOV_SVAL(IOV_CONSTRAINT):
		tpc->pwr_constraint = (uint8)int_val;
		if (wlc->pub->associated) {
			WL_APSTA_BCN(("wl%d: WLC_SEND_PWR_CONSTRAINT ->"
				" wlc_mbss_update_beacon_all()\n", wlc->pub->unit));
			wlc_mbss_update_beacon_all(wlc);
		}
		break;
#if defined(WL_EXPORT_CURPOWER)
	case IOV_GVAL(IOV_CURPOWER):
		err = wlc_tpc_get_current(tpc, (tx_pwr_rpt_t*)arg, len, bsscfg);
		break;
	case IOV_GVAL(IOV_CURTXCTRL):
		err = wlc_tpc_get_current_txctrl(tpc, (tx_ctrl_rpt_t*)arg, len);
		break;
#endif
	case IOV_GVAL(IOV_TARGETPOWER_MAX):
		err = wlc_tpc_get_txpwr_target_max(tpc, arg, len);
		break;
	case IOV_GVAL(IOV_ADJ_EST_POWER):
		err = wlc_tpc_get_txpwr_adj_est(tpc, arg, len);
		break;
#ifdef WL_CHANSPEC_TXPWR_MAX
	case IOV_GVAL(IOV_CHANSPEC_TXPWR_MAX):
	{
		uint8 txpwr_params_buf[OFFSETOF(wl_chanspec_txpwr_max_t, txpwr) +
			sizeof(chanspec_txpwr_max_t)] = {0};
		wl_chanspec_txpwr_max_t *txpwr_params = (wl_chanspec_txpwr_max_t *)txpwr_params_buf;
		wl_chanspec_txpwr_max_t *txpwr_arg;
		uint16 max_len;

		/* to avoid unalign, copy input arguments (header + first element) */
		memcpy(txpwr_params, params, sizeof(txpwr_params_buf));

		if ((txpwr_params->ver != WL_CHANSPEC_TXPWR_MAX_VER) ||
			(txpwr_params->len != WL_CHANSPEC_TXPWR_MAX_LEN)) {
			WL_ERROR(("ver:%d (%d) len:%d(%d)\n",
				txpwr_params->ver, WL_CHANSPEC_TXPWR_MAX_VER,
			          txpwr_params->len, (uint)WL_CHANSPEC_TXPWR_MAX_LEN));
			err = BCME_VERSION;
			break;
		}

		/* check to make sure enough space for report */
		max_len = OFFSETOF(wl_chanspec_txpwr_max_t, txpwr);
		max_len += (sizeof(chanspec_txpwr_max_t) * WL_NUMCHANSPECS);
		if (len < max_len) {
			err = BCME_BUFTOOSHORT;
			break;
		}

		txpwr_arg = (wl_chanspec_txpwr_max_t *)MALLOCZ(wlc->osh, max_len);
		if (txpwr_arg == NULL) {
			err = BCME_NOMEM;
			break;
		}

		err = wlc_tpc_get_txpwr_max(wlc, txpwr_arg, txpwr_params);
		memcpy(arg, txpwr_arg, max_len);
		MFREE(wlc->osh, txpwr_arg, max_len);
		break;
	}
	case IOV_GVAL(IOV_CHANSPEC_REG_TXPWR):
	{
		uint8 reg_txpwr_params_buf[OFFSETOF(wl_chanspec_reg_txpwr_t, reg_txpwr) +
			sizeof(chanspec_reg_txpwr_t)] = {0};
		wl_chanspec_reg_txpwr_t *reg_txpwr_params = (wl_chanspec_reg_txpwr_t *)
								reg_txpwr_params_buf;
		wl_chanspec_reg_txpwr_t *reg_txpwr_arg;
		uint16 max_len;

		/* to avoid unalign, copy input arguments (header + first element) */
		memcpy(reg_txpwr_params, params, sizeof(reg_txpwr_params_buf));

		/* check to make sure enough space for report */
		max_len = OFFSETOF(wl_chanspec_reg_txpwr_t, reg_txpwr);
		max_len += (sizeof(chanspec_reg_txpwr_t) * WL_NUMCHANSPECS);
		if (len < max_len) {
			err = BCME_BUFTOOSHORT;
			break;
		}

		reg_txpwr_arg = (wl_chanspec_reg_txpwr_t *)MALLOCZ(wlc->osh, max_len);
		if (reg_txpwr_arg == NULL) {
			err = BCME_NOMEM;
			break;
		}

		err = wlc_tpc_get_reg_txpwr(wlc, reg_txpwr_arg, reg_txpwr_params);
		memcpy(arg, reg_txpwr_arg, max_len);
		MFREE(wlc->osh, reg_txpwr_arg, max_len);
		break;
	}
#endif /* WL_CHANSPEC_TXPWR_MAX */
	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
}

static int
wlc_tpc_doioctl(void *ctx, uint cmd, void *arg, uint len, struct wlc_if *wlcif)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_info_t *wlc = tpc->wlc;
	int err = BCME_OK;

	switch (cmd) {
	case WLC_SEND_PWR_CONSTRAINT:
		err = wlc_iovar_op(wlc, "constraint", NULL, 0, arg, len, IOV_SET, wlcif);
		break;

	default:
		err = BCME_UNSUPPORTED;
		break;
	}

	return err;
}

#ifdef WL_AP_TPC

static watchdog_result_t
wlc_tpc_watchdog(void *ctx)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_info_t *wlc = tpc->wlc;

	if (tpc->ap_tpc_interval > 0 &&
	    (wlc->pub->now % tpc->ap_tpc_interval) == 0)
		wlc_ap_tpc_req(tpc);

	return WATCHDOG_RESULT_OK;
}

#endif /* WL_AP_TPC */

#if defined(BCMDBG)
static int
BCMPAGEABLEFN(wlc_tpc_dump)(void *ctx, struct bcmstrbuf *b)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;

#if (defined(WLTEST) && !defined(WLTEST_DISABLED))
	bcm_bprintf(b, "tpc_rpt_override: %d\n", tpc->tpc_rpt_override);
#endif

#ifdef WL_AP_TPC
	bcm_bprintf(b, "ap_tpc: %d ap_tpc_interval: %d\n", tpc->ap_tpc, tpc->ap_tpc_interval);
#endif

	bcm_bprintf(b, "pwr_constraint %u txpwr_local_max %d txpwr_local_constraint %u\n",
	            tpc->pwr_constraint, tpc->txpwr_local_max, tpc->txpwr_local_constraint);

	return BCME_OK;
}
#endif

static const struct {
	int8 rate;
	int8 pwr;
} nominal_req_pwr_table[] = {
	{WLC_RATE_1M, -80},
	{WLC_RATE_2M, -80},
	{WLC_RATE_5M5, -76},
	{WLC_RATE_11M, -76},
	{WLC_RATE_6M, -82},
	{WLC_RATE_9M, -81},
	{WLC_RATE_12M, -79},
	{WLC_RATE_18M, -77},
	{WLC_RATE_24M, -74},
	{WLC_RATE_36M, -70},
	{WLC_RATE_48M, -66},
	{WLC_RATE_54M, -65},
	{0, -100}
};

static int
wlc_find_nominal_req_pwr(ratespec_t rspec)
{
	int i;
	int rate;
	int nominal_req_pwr;

	if (RSPEC_ISLEGACY(rspec)) {
		rate = RSPEC_IS_LEGACY2RATE(rspec);
	} else {
		rate = WLC_RATE_6M;
	}

	/* Find the nominal required power for the request packet's rate */
	i = 0;
	nominal_req_pwr = 0;
	while (nominal_req_pwr_table[i].rate != 0) {
		if (nominal_req_pwr_table[i].rate == rate) {
			nominal_req_pwr = nominal_req_pwr_table[i].pwr;
			break;
		}
		i++;
	}

	return nominal_req_pwr;
}

#ifdef WL_AP_TPC
/* scb cubby */
static int
wlc_ap_tpc_scb_init(void *ctx, struct scb *scb)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;

	wlc_ap_tpc_assoc_reset(tpc, scb);

	return BCME_OK;
}

#ifdef BCMDBG
static void
wlc_ap_tpc_scb_dump(void *ctx, struct scb *scb, struct bcmstrbuf *b)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	ap_tpc_scb_cubby_t *tpc_scb = AP_TPC_SCB_CUBBY(tpc, scb);

	ASSERT(tpc_scb != NULL);

	bcm_bprintf(b, "     ap_link_margin: %d sta_link_margin: %d\n",
	            tpc_scb->ap_link_margin, tpc_scb->sta_link_margin);
}
#endif

#ifdef BCMDBG
static void
wlc_ap_tpc_bsscfg_dump(void *ctx, wlc_bsscfg_t *cfg, struct bcmstrbuf *b)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	ap_tpc_bsscfg_cubby_t *tpc_cfg = AP_TPC_BSSCFG_CUBBY(tpc, cfg);

	ASSERT(tpc_cfg != NULL);

	bcm_bprintf(b, "\tap_link_margin: %d sta_link_margin: %d\n",
	            tpc_cfg->ap_link_margin, tpc_cfg->sta_link_margin);
}
#endif

void
wlc_ap_tpc_assoc_reset(wlc_tpc_info_t *tpc, struct scb *scb)
{
	ap_tpc_scb_cubby_t *tpc_scb = AP_TPC_SCB_CUBBY(tpc, scb);

	ASSERT(tpc_scb != NULL);

	/* set to max */
	tpc_scb->sta_link_margin = AP_TPC_MAX_LINK_MARGIN;
	tpc_scb->ap_link_margin = AP_TPC_MAX_LINK_MARGIN;
}

static int
wlc_ap_bss_tpc_get(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg)
{
	ap_tpc_bsscfg_cubby_t *tpc_cfg = AP_TPC_BSSCFG_CUBBY(tpc, cfg);
	int tpc_val;

	ASSERT(tpc_cfg != NULL);

	tpc_val = (((uint16)tpc_cfg->ap_link_margin << 8) & 0xff00) |
		(tpc_cfg->sta_link_margin & 0x00ff);

	return tpc_val;
}

void
wlc_ap_bss_tpc_setup(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg)
{
	ap_tpc_bsscfg_cubby_t *tpc_cfg = AP_TPC_BSSCFG_CUBBY(tpc, cfg);

	ASSERT(tpc_cfg != NULL);

	/* reset BSS pwr and AP pwr before enabling new mode. */
	tpc_cfg->sta_link_margin = AP_TPC_MAX_LINK_MARGIN;
	tpc_cfg->ap_link_margin = AP_TPC_MAX_LINK_MARGIN;

}

static int
wlc_ap_tpc_setup(wlc_tpc_info_t *tpc, uint8 mode)
{
	wlc_info_t *wlc = tpc->wlc;
	int idx;
	wlc_bsscfg_t *cfg;

	if (!WL11H_ENAB(wlc))
		return BCME_UNSUPPORTED;

	if (mode > 3)
		return BCME_RANGE;

	if (!tpc->ap_tpc_interval)
		tpc->ap_tpc_interval = 3;

	tpc->ap_tpc = mode;

	tpc->pwr_constraint = 0;

	FOREACH_BSS(wlc, idx, cfg) {
		wlc_ap_bss_tpc_setup(tpc, cfg);
	}
	wlc_mbss_update_beacon_all(wlc);

	tpc->txpwr_local_constraint = 0;
	if (wlc->pub->up && wlc->pub->associated &&
	    (wlc->chanspec == wlc->home_chanspec)) {
		uint8 qdbm = wlc_tpc_get_local_constraint_qdbm(tpc);
		if (wlc_channel_locale_flags(wlc->cmi) & WLC_EIRP)
			qdbm -= wlc->band->antgain;
		wlc_channel_set_txpower_limit(wlc->cmi, qdbm);
	}

	return BCME_OK;
}

static void
wlc_ap_bss_tpc_req(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc = tpc->wlc;
	struct scb_iter scbiter;
	struct scb *scb;

	if (BSSCFG_AP(cfg) && cfg->up) {

		FOREACH_BSS_SCB(wlc->scbstate, &scbiter, cfg, scb) {
			if (SCB_ASSOCIATED(scb) &&
			    (scb->cap & DOT11_CAP_SPECTRUM)) {
				/* send TPC request to all assoc STAs.
				 */
				if (!ETHER_ISMULTI(&scb->ea))
					wlc_send_tpc_request(tpc, cfg, &scb->ea);

				/* reset the margins when channel switch is
				 * pending.
				 */
				if (wlc_11h_get_spect_state(wlc->m11h, cfg) &
				    NEED_TO_SWITCH_CHANNEL) {
					ap_tpc_scb_cubby_t *tpc_scb = AP_TPC_SCB_CUBBY(tpc, scb);

					tpc_scb->sta_link_margin = AP_TPC_MAX_LINK_MARGIN;
					tpc_scb->ap_link_margin = AP_TPC_MAX_LINK_MARGIN;
				}
			}
		}
	}
}

static void
wlc_ap_tpc_req(wlc_tpc_info_t *tpc)
{
	wlc_info_t *wlc = tpc->wlc;
	int idx;
	wlc_bsscfg_t *cfg;

	if (WL11H_ENAB(wlc) && tpc->ap_tpc) {

		FOREACH_BSS(wlc, idx, cfg) {
			wlc_ap_bss_tpc_req(tpc, cfg);
		}
	}
}

static void
wlc_ap_bss_tpc_upd(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg)
{
	wlc_info_t *wlc = tpc->wlc;
	struct scb_iter scbiter;
	struct scb *scb;
	int8 sta_least_link_margin, ap_least_link_margin;

	if (BSSCFG_AP(cfg) && cfg->up) {
		ap_tpc_bsscfg_cubby_t *tpc_cfg = AP_TPC_BSSCFG_CUBBY(tpc, cfg);

		ASSERT(tpc_cfg != NULL);

		sta_least_link_margin = AP_TPC_MAX_LINK_MARGIN;
		ap_least_link_margin = AP_TPC_MAX_LINK_MARGIN;

		FOREACH_BSS_SCB(wlc->scbstate, &scbiter, cfg, scb) {
			if (SCB_ASSOCIATED(scb) &&
			    (scb->cap & DOT11_CAP_SPECTRUM)) {
				ap_tpc_scb_cubby_t *tpc_scb = AP_TPC_SCB_CUBBY(tpc, scb);

				/* now record the least link margin
				 * from previous reports.
				 */
				if (sta_least_link_margin >= tpc_scb->sta_link_margin)
					sta_least_link_margin = tpc_scb->sta_link_margin;

				/* find the least link margin AP has
				 * with respect to all the associated
				 * STAs.
				 */
				if (ap_least_link_margin >= tpc_scb->ap_link_margin)
					ap_least_link_margin = tpc_scb->ap_link_margin;
			}
		}

		/* record the link margin info for record keeping. */
		tpc_cfg->sta_link_margin = sta_least_link_margin;
		tpc_cfg->ap_link_margin = ap_least_link_margin;
	}
}

static void
wlc_ap_tpc_upd(wlc_tpc_info_t *tpc)
{
	wlc_info_t *wlc = tpc->wlc;
	int idx;
	wlc_bsscfg_t *cfg;
	int8 sta_least_link_margin, ap_least_link_margin;

	if (WL11H_ENAB(wlc) && tpc->ap_tpc) {

		sta_least_link_margin = AP_TPC_MAX_LINK_MARGIN;
		ap_least_link_margin = AP_TPC_MAX_LINK_MARGIN;

		FOREACH_BSS(wlc, idx, cfg) {
			ap_tpc_bsscfg_cubby_t *tpc_cfg = AP_TPC_BSSCFG_CUBBY(tpc, cfg);

			ASSERT(tpc_cfg != NULL);

			wlc_ap_bss_tpc_upd(tpc, cfg);

			/* find the least link margin */
			if (sta_least_link_margin >= tpc_cfg->sta_link_margin)
				sta_least_link_margin = tpc_cfg->sta_link_margin;

			/* find the least link margin AP has
			 * with respect to all the associated
			 * STAs.
			 */
			if (ap_least_link_margin >= tpc_cfg->ap_link_margin)
				ap_least_link_margin = tpc_cfg->ap_link_margin;
		}

		/* reduce the AP power if stas have better link
		 * margin.
		 */
		if (tpc->ap_tpc == AP_TPC_AP_PWR || tpc->ap_tpc == AP_TPC_AP_BSS_PWR) {
			uint8 txpwr_local_constraint;

			/* now update the bcn and probe responses with new pwr
			 * constriant.
			 */
			if (sta_least_link_margin == AP_TPC_MAX_LINK_MARGIN) {
				txpwr_local_constraint = 0;
			} else if (sta_least_link_margin >= 9) {
				txpwr_local_constraint = 6;
			} else if (sta_least_link_margin >= 6) {
				txpwr_local_constraint = 3;
			} else {
				txpwr_local_constraint = 0;
			}

			WL_REGULATORY(("wl%d:%s STAs least link margin:%d "
				"txpwr_local_constraint:%d\n", wlc->pub->unit, __FUNCTION__,
				sta_least_link_margin, txpwr_local_constraint));

			if (txpwr_local_constraint != tpc->txpwr_local_constraint) {
				tpc->txpwr_local_constraint = txpwr_local_constraint;

				/* only update power targets if we are up and on the BSS
				 * home channel.
				 */
				if (wlc->chanspec == wlc->home_chanspec) {
					uint8 qdbm = wlc_tpc_get_local_constraint_qdbm(tpc);
					if (wlc_channel_locale_flags(wlc->cmi) & WLC_EIRP)
						qdbm -= wlc->band->antgain;
					wlc_channel_set_txpower_limit(wlc->cmi, qdbm);
				}
			}
		}

		/* reduce the BS pwr based on how best link margin AP
		 * has.
		 */
		if (tpc->ap_tpc == AP_TPC_BSS_PWR || tpc->ap_tpc == AP_TPC_AP_BSS_PWR) {
			uint8 pwr_constraint;

			if ((ap_least_link_margin == AP_TPC_MAX_LINK_MARGIN))
				pwr_constraint = 0;
			else if (ap_least_link_margin >= 9)
				pwr_constraint = 6;
			else if (ap_least_link_margin >= 6)
				pwr_constraint = 3;
			else
				pwr_constraint = 0;

			WL_REGULATORY(("wl%d:%s APs least link margin:%d pwr_constraint:%d\n",
				wlc->pub->unit, __FUNCTION__,
				ap_least_link_margin, pwr_constraint));

			if (pwr_constraint != tpc->pwr_constraint) {
				tpc->pwr_constraint = pwr_constraint;

				wlc_mbss_update_beacon_all(wlc);
			}
		}
	}
}

static void
wlc_ap_tpc_rpt_upd(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg, struct dot11_management_header *hdr,
	dot11_tpc_rep_t *ie, int8 rssi, ratespec_t rspec)
{
	wlc_info_t *wlc = tpc->wlc;
	struct scb *scb;
	int nominal_req_pwr;
	uint8 reg_chan_pwr, txpwr_max;
	uint8 target_pwr;
	ap_tpc_scb_cubby_t *tpc_scb;

	nominal_req_pwr = wlc_find_nominal_req_pwr(rspec);

	reg_chan_pwr = wlc_get_reg_max_power_for_channel(wlc->cmi, wlc->home_chanspec, TRUE);

	target_pwr = phy_tpc_get_target_max(WLC_PI(wlc));

	if (wlc_channel_locale_flags(wlc->cmi) & WLC_EIRP)
		txpwr_max = (target_pwr + wlc->band->antgain) / WLC_TXPWR_DB_FACTOR;
	else
		txpwr_max = target_pwr / WLC_TXPWR_DB_FACTOR;

	WL_REGULATORY(("wl%d: wlc_ap_tpc_rpt_upd: Nominal req pwr: %d "
	               "RSSI of packet:%d current channel:%d "
	               "regulatory pwr for channel:%d max tx pwr:%d\n",
	               wlc->pub->unit, nominal_req_pwr,
	               rssi, wf_chspec_ctlchan(wlc->home_chanspec),
	               reg_chan_pwr, txpwr_max));

	/* Record the STA link margin now */
	if ((scb = wlc_scbfind(wlc, cfg, &hdr->sa)) == NULL) {
		WL_INFORM(("did not find scb\n"));
		return;
	}

	tpc_scb = AP_TPC_SCB_CUBBY(tpc, scb);
	ASSERT(tpc_scb != NULL);

	/* record sta's link margin */
	tpc_scb->sta_link_margin = (int8)ie->margin + (reg_chan_pwr - txpwr_max);

	/* record ap's link margin */
	tpc_scb->ap_link_margin = rssi - nominal_req_pwr + (reg_chan_pwr - ie->tx_pwr);

	WL_REGULATORY(("wl%d:%s STAs link margin:%d APs link margin:%d\n", wlc->pub->unit,
	               __FUNCTION__, tpc_scb->sta_link_margin, tpc_scb->ap_link_margin));

	wlc_ap_tpc_upd(tpc);
}
#endif /* WL_AP_TPC */

#if (defined(WLTEST) && !defined(WLTEST_DISABLED))
static void
wlc_tpc_rpt_ovrd(wlc_tpc_info_t *tpc, dot11_tpc_rep_t *rpt)
{
	if (tpc->tpc_rpt_override != 0) {
		rpt->tx_pwr = (int8)((tpc->tpc_rpt_override >> 8) & 0xff);
		rpt->margin = (int8)(tpc->tpc_rpt_override & 0xff);
	}
}
#endif

void
wlc_recv_tpc_request(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg, struct dot11_management_header *hdr,
	uint8 *body, int body_len, int8 rssi, ratespec_t rspec)
{
	wlc_info_t *wlc = tpc->wlc;
	struct dot11_action_measure * action_hdr;
	struct ether_addr *ea = &hdr->sa;
	BCM_REFERENCE(wlc);

	if (body_len < 3) {
		WL_ERROR(("wl%d: %s: got TPC Request from "MACF", but frame body len"
			" was %d, expected 3\n",
			wlc->pub->unit, __FUNCTION__, ETHERP_TO_MACF(ea), body_len));
		return;
	}

	action_hdr = (struct dot11_action_measure *)body;

	WL_INFORM(("wl%d: wlc_recv_tpc_request: got TPC Request (token %d) from "MACF"\n",
		wlc->pub->unit, action_hdr->token, ETHERP_TO_MACF(ea)));

	wlc_send_tpc_report(tpc, cfg, ea, action_hdr->token, rssi, rspec);
}

void
wlc_recv_tpc_report(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg, struct dot11_management_header *hdr,
	uint8 *body, int body_len, int8 rssi, ratespec_t rspec)
{
	wlc_info_t *wlc = tpc->wlc;
	struct dot11_action_measure * action_hdr;
	int len;
	dot11_tpc_rep_t* rep_ie;
	DBGONLY(char da[ETHER_ADDR_STR_LEN]; )
	DBGONLY(char sa[ETHER_ADDR_STR_LEN]; )
	DBGONLY(char bssid[ETHER_ADDR_STR_LEN]; )

	(void)wlc;

	BCM_REFERENCE(cfg);
	BCM_REFERENCE(rssi);
	BCM_REFERENCE(rspec);
	BCM_REFERENCE(hdr);

	WL_REGULATORY(("Action Frame: DA %s SA %s BSSID %s\n",
	       bcm_ether_ntoa(&hdr->da, da), bcm_ether_ntoa(&hdr->sa, sa),
	       bcm_ether_ntoa(&hdr->bssid, bssid)));

	if (body_len < 3) {
		WL_INFORM(("Action frame body len was %d, expected > 3\n", body_len));
		return;
	}

	/* re-using action measure struct here also */
	action_hdr = (struct dot11_action_measure *)body;
	rep_ie = (dot11_tpc_rep_t*)action_hdr->data;
	len = body_len - DOT11_ACTION_MEASURE_LEN;

	WL_REGULATORY(("Action Frame: category %d action %d dialog token %d\n",
	       action_hdr->category, action_hdr->action, action_hdr->token));

	if (action_hdr->category != DOT11_ACTION_CAT_SPECT_MNG) {
		WL_INFORM(("Unexpected category, expected Spectrum Management %d\n",
			DOT11_ACTION_CAT_SPECT_MNG));
		return;
	}

	if (action_hdr->action != DOT11_SM_ACTION_TPC_REP) {
		WL_INFORM(("Unexpected action type (%d)\n", action_hdr->action));
		return;
	}

	if (len < 4) {
		WL_INFORM(("Malformed Action frame, less that an IE header length (4 bytes)"
			" remaining in buffer\n"));
		return;
	}

	if (rep_ie->id != DOT11_MNG_TPC_REPORT_ID) {
		WL_INFORM(("Unexpected IE (id %d len %d):\n", rep_ie->id, rep_ie->len));
		prhex(NULL, (uint8*)rep_ie + TLV_HDR_LEN,
			MIN((uint)rep_ie->len, (uint)len - TLV_HDR_LEN));
		return;
	}

	if (rep_ie->len != 2) {
		WL_INFORM(("Unexpected TPC report IE len != 2\n"));
		return;
	}

	WL_REGULATORY(("%s (id %d len %d): tx_pwr:%d margin:%d\n", "TPC Report", rep_ie->id,
		rep_ie->len, (int8)rep_ie->tx_pwr, (int8)rep_ie->margin));

	wlc_ap_tpc_rpt_upd(tpc, cfg, hdr, rep_ie, rssi, rspec);
}

void
wlc_send_tpc_request(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg, struct ether_addr *da)
{
	wlc_info_t *wlc = tpc->wlc;
	void *p;
	uint8* pbody;
	uint8* end;
	uint body_len;
	struct dot11_action_measure * action_hdr;
	struct scb *scb = NULL;
#if defined(BCMDBG) || defined(WLMSG_INFORM)
	char eabuf[ETHER_ADDR_STR_LEN];
#endif /* BCMDBG || WLMSG_INFORM */

	WL_INFORM(("wl%d: %s: sending TPC Request to %s\n",
	           wlc->pub->unit, __FUNCTION__, bcm_ether_ntoa(da, eabuf)));

	ASSERT(cfg != NULL);

	/* TPC Request frame is
	 * 3 bytes Action Measure Req frame
	 * 2 bytes empty TPC Request IE
	 */
	body_len = DOT11_ACTION_MEASURE_LEN + TLV_HDR_LEN;

	p = wlc_frame_get_action(wlc, da, &cfg->cur_etheraddr, &cfg->BSSID,
	                       body_len, &pbody, DOT11_ACTION_CAT_SPECT_MNG);
	if (p == NULL) {
		WL_INFORM(("wl%d: %s: no memory for TPC Request\n",
		           wlc->pub->unit, __FUNCTION__));
		return;
	}

	action_hdr = (struct dot11_action_measure *)pbody;
	action_hdr->category = DOT11_ACTION_CAT_SPECT_MNG;
	action_hdr->action = DOT11_SM_ACTION_TPC_REQ;

	/* Token needs to be non-zero, so burn the high bit */
	action_hdr->token = (uint8)(OSL_SYSUPTIME() | 0x80);
	end = bcm_write_tlv(DOT11_MNG_TPC_REQUEST_ID, NULL, 0, action_hdr->data);

	ASSERT((end - pbody) == (int)body_len);
	BCM_REFERENCE(end);

	if (!ETHER_ISMULTI(da)) {
		scb = wlc_scbfindband(wlc, cfg, da,
			CHSPEC_BANDUNIT(wlc_get_current_bss_chanspec(cfg)));
	}

	if (!wlc_sendmgmt(wlc, p, scb)) {
		WL_ERROR(("wl%d: %s:wlc_sendmgmt() failed\n",
			WLCWLUNIT(wlc), __FUNCTION__));
	}
}

void
wlc_send_tpc_report(wlc_tpc_info_t *tpc, wlc_bsscfg_t *cfg, struct ether_addr *da,
	uint8 token, int8 rssi, ratespec_t rspec)
{
	wlc_info_t *wlc = tpc->wlc;
	void *p;
	uint8* pbody;
	uint body_len;
	struct dot11_action_measure * action_hdr;
#if defined(BCMDBG) || defined(WLMSG_INFORM)
	char eabuf[ETHER_ADDR_STR_LEN];
#endif /* BCMDBG || WLMSG_INFORM */

	WL_INFORM(("wl%d: %s: sending TPC Report to %s\n",
	           wlc->pub->unit, __FUNCTION__, bcm_ether_ntoa(da, eabuf)));

	ASSERT(cfg != NULL);

	/* TPC Report frame is
	 * 3 bytes Action Measure Req frame
	 * 4 bytes TPC Report IE
	 */
	body_len = DOT11_ACTION_MEASURE_LEN + TLV_HDR_LEN + DOT11_MNG_IE_TPC_REPORT_LEN;

	p = wlc_frame_get_action(wlc, da, &cfg->cur_etheraddr, &cfg->BSSID,
	                       body_len, &pbody, DOT11_ACTION_CAT_SPECT_MNG);
	if (p == NULL) {
		WL_INFORM(("wl%d: %s: no memory for TPC Report\n",
		           wlc->pub->unit, __FUNCTION__));
		return;
	}

	action_hdr = (struct dot11_action_measure *)pbody;
	action_hdr->category = DOT11_ACTION_CAT_SPECT_MNG;
	action_hdr->action = DOT11_SM_ACTION_TPC_REP;
	action_hdr->token = token;

	wlc_tpc_rep_build(wlc, rssi, rspec, (dot11_tpc_rep_t *)&action_hdr->data[0]);

	if (!wlc_sendmgmt(wlc, p, NULL)) {
		WL_ERROR(("wl%d: %s:wlc_sendmgmt() failed\n",
			WLCWLUNIT(wlc), __FUNCTION__));
	}
}

void
wlc_tpc_rep_build(wlc_info_t *wlc, int8 rssi, ratespec_t rspec, dot11_tpc_rep_t *tpc_rep)
{
	int txpwr, link_margin;
	int nominal_req_pwr;
	uint8 target_pwr;

	target_pwr = phy_tpc_get_su_target_max(WLC_PI(wlc));

	/* tx power for the outgoing frame will be our current txpwr setting
	 * include the antenna gain value to get radiated power only for EIRP locales.
	 * Adjust from internal units to dbm.
	 */
	if (wlc_channel_locale_flags(wlc->cmi) & WLC_EIRP) {
		txpwr = (target_pwr + wlc->band->antgain) /
			WLC_TXPWR_DB_FACTOR;
	} else
		txpwr = target_pwr / WLC_TXPWR_DB_FACTOR;

	nominal_req_pwr = wlc_find_nominal_req_pwr(rspec);

	link_margin = rssi;
	link_margin -= nominal_req_pwr;
	link_margin -= 3; /* TPC Report Safety Margin, 3 dB */
	/* clamp link_margin value if we overflow an int8 */
	link_margin = MIN(link_margin, 127);
	link_margin = MAX(link_margin, -128);

	tpc_rep->id = DOT11_MNG_TPC_REPORT_ID;
	tpc_rep->len = DOT11_MNG_IE_TPC_REPORT_LEN;
	tpc_rep->tx_pwr = (int8)txpwr;
	tpc_rep->margin = (int8)link_margin;

	wlc_tpc_rpt_ovrd(wlc->tpc, tpc_rep);

	WL_INFORM(("wl%d: wlc_build_tpc_report: TPC Report: txpwr %d, link margin %d\n",
		wlc->pub->unit, txpwr, link_margin));
}

void
wlc_tpc_set_pwr_cap_min(wlc_tpc_info_t *tpc, int8 min)
{
	tpc->txpwr_cap_min = min;
}

int8
wlc_tpc_get_pwr_cap_min(wlc_tpc_info_t *tpc)
{
	return tpc->txpwr_cap_min;
}

#ifdef STA
#ifdef BCMDBG
static void
wlc_tpc_report(wlc_tpc_info_t *tpc, dot11_tpc_rep_t *ie)
{
	wlc_info_t *wlc = tpc->wlc;

	(void)wlc;

	if (ie->len < 2) {
		WL_ERROR(("wl%d: wlc_tpc_report: TPC Report IE len %d too short, expected 2.\n",
			wlc->pub->unit, ie->len));
		return;
	}

	WL_NONE(("wl%d: wlc_tpc_report: TPC Report TX Pwr %d dBm, Link Margin %d dB.\n",
		wlc->pub->unit, (int)ie->tx_pwr, (int)ie->margin));
}
#endif /* BCMDBG */

/* STA: Handle Power Constraint IE */
static void
wlc_tpc_set_local_constraint(wlc_tpc_info_t *tpc, dot11_power_cnst_t *pwr)
{
	wlc_info_t *wlc = tpc->wlc;
	uint8 local, old_constraint;

	if (pwr->len < 1)
		return;

	local = pwr->power;

	if (local == tpc->txpwr_local_constraint)
		return;

	/* only update power targets if we are up and on the BSS home channel */
	if (wlc->pub->up && wlc->pub->associated &&
		(wlc->chanspec == wlc->home_chanspec)) {
		uint8 constraint;
		old_constraint = tpc->txpwr_local_constraint;

		WL_REGULATORY(("wl%d: adjusting local power constraint from %d to %d dBm\n",
				wlc->pub->unit, tpc->txpwr_local_constraint, local));

		tpc->txpwr_local_constraint = local;

		/* Set the power limits for this locale after computing
		 * any 11h local tx power constraints.
		 */
		constraint = wlc_tpc_get_local_constraint_qdbm(tpc);
		if (wlc_channel_set_txpower_limit(wlc->cmi, constraint) == BCME_RANGE) {
			/* Send WLC_E_INVALID_IE event */
			struct invalid_pwer_ie_event {
				wl_invalid_ie_event_hdr_t event;
				dot11_power_cnst_t value;
			} wrong_ie_event;

			tpc->txpwr_local_constraint = old_constraint;

			bzero(&wrong_ie_event, sizeof(wrong_ie_event));
			wrong_ie_event.event.version = WL_INVALID_IE_EVENT_VERSION;
			/* Set event type to FC_BEACON because the constraint can only come
			 * from beacon after associated.
			 */
			wrong_ie_event.event.type = FC_BEACON;
			wrong_ie_event.event.error = IE_ERROR_OUT_OF_RANGE;
			wrong_ie_event.event.len = sizeof(dot11_power_cnst_t);
			wrong_ie_event.value = *pwr;

			WL_ERROR(("wl%d: %s: invalid power constrain %x\n", wlc->pub->unit,
					__FUNCTION__, pwr->power));
			wlc_mac_event(wlc, WLC_E_INVALID_IE, NULL, 0, WLC_E_STATUS_ERROR, 0,
				&wrong_ie_event, sizeof(wrong_ie_event));
		}
		/* wlc_phy_cal_txpower_recalc_sw(WLC_PI(wlc)); */
	}
}
#endif /* STA */

void
wlc_tpc_reset_all(wlc_tpc_info_t *tpc)
{
	wlc_info_t *wlc = tpc->wlc;

	(void)wlc;

	/* reset BSS local power limits */
	tpc->txpwr_local_max = (uint8)(WLC_TXPWR_MAX) / WLC_TXPWR_DB_FACTOR;

	/* Need to set the txpwr_local_max to external reg max for
	 * this channel as per the locale selected for AP.
	 */
#ifdef AP
	if (AP_ONLY(wlc->pub)) {
		tpc->txpwr_local_max =
		        wlc_get_reg_max_power_for_channel(wlc->cmi, wlc->chanspec, TRUE);
	}
#endif

	tpc->txpwr_local_constraint = 0;
}

uint8
wlc_tpc_get_local_constraint_qdbm(wlc_tpc_info_t *tpc)
{
	wlc_info_t *wlc = tpc->wlc;
	uint8 local;
	int16 local_max;
	int8 tx_min_cap;

	local = WLC_TXPWR_MAX;
	if ((tpc->txpwr_local_max != WL_RATE_DISABLED) && wlc->pub->associated &&
		CHSPEC_PRIM20_EQUAL(wlc->chanspec, wlc->home_chanspec)) {
		/* get the local power constraint if we are on the AP's
		 * channel [802.11h, 7.3.2.13]
		 */
		/* Clamp the value between txpwr_cap_min and WLC_TXPWR_MAX w/o overflowing
		 * the target.
		 */
		tx_min_cap = (tpc->txpwr_cap_min == WL_RATE_DISABLED ?
			wlc_phy_maxtxpwr_lowlimit(WLC_PI(wlc)) : tpc->txpwr_cap_min);
		local_max = tpc->txpwr_local_max * WLC_TXPWR_DB_FACTOR;
		local_max -= tpc->txpwr_local_constraint * WLC_TXPWR_DB_FACTOR;
		if (local_max >= tx_min_cap && local_max < WLC_TXPWR_MAX)
			return (uint8)local_max;
		if (local_max < tx_min_cap)
			return tx_min_cap;
	}

	return local;
}

#ifdef AP
/* 802.11h Power Constraint */
static uint
wlc_tpc_calc_pwr_const_ie_len(void *ctx, wlc_iem_calc_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_bsscfg_t *cfg = data->cfg;

	if (BSS_WL11H_ENAB(tpc->wlc, cfg) && BSSCFG_AP(cfg))
		return TLV_HDR_LEN + sizeof(uint8);

	return 0;
}

static int
wlc_tpc_write_pwr_const_ie(void *ctx, wlc_iem_build_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_bsscfg_t *cfg = data->cfg;

	if (BSS_WL11H_ENAB(tpc->wlc, cfg) && BSSCFG_AP(cfg)) {
		uint8 pwr = tpc->pwr_constraint;

		bcm_write_tlv(DOT11_MNG_PWR_CONSTRAINT_ID, &pwr, sizeof(pwr), data->buf);
	}

	return BCME_OK;
}
#endif /* AP */

#ifdef STA
static int
wlc_tpc_bcn_parse_pwr_const_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	/* too short ies are possible: guarded against here */
	if (data->ie != NULL && data->ie_len >= sizeof(dot11_power_cnst_t)) {
		wlc_tpc_set_local_constraint(tpc, (dot11_power_cnst_t *)data->ie);
	}

	return BCME_OK;
}
#endif /* STA */

#ifdef AP
/* 802.11h TPC report */
static uint
wlc_tpc_calc_rpt_ie_len(void *ctx, wlc_iem_calc_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_bsscfg_t *cfg = data->cfg;

	BCM_REFERENCE(tpc);
	BCM_REFERENCE(cfg);

	if (BSSCFG_AP(cfg)) {
		return TLV_HDR_LEN + DOT11_MNG_IE_TPC_REPORT_LEN;
	}

	return 0;
}

static int
wlc_tpc_write_rpt_ie(void *ctx, wlc_iem_build_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_info_t *wlc = tpc->wlc;
	wlc_bsscfg_t *cfg = data->cfg;

	BCM_REFERENCE(cfg);

	if (BSSCFG_AP(cfg)) {
		int8 tpc_report[DOT11_MNG_IE_TPC_REPORT_LEN];
		uint8 target_pwr;

		target_pwr = phy_tpc_get_su_target_max(WLC_PI(wlc));

		/* 802.11H Sec 7.3.2.18 */
		/* Current target + ant_gain converted to dbm */
		if (wlc_channel_locale_flags(wlc->cmi) & WLC_EIRP)
			tpc_report[0] = (target_pwr + wlc->band->antgain) /
				WLC_TXPWR_DB_FACTOR;
		else
			tpc_report[0] = target_pwr / WLC_TXPWR_DB_FACTOR;

		tpc_report[1] = 0;  /* Link Margin set to 0 */

		bcm_write_tlv(DOT11_MNG_TPC_REPORT_ID, tpc_report,
			DOT11_MNG_IE_TPC_REPORT_LEN, data->buf);
	}

	return BCME_OK;
}
#endif /* AP */

#ifdef STA
#ifdef BCMDBG
static int
wlc_tpc_bcn_parse_rpt_ie(void *ctx, wlc_iem_parse_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;

	if (data->ie != NULL)
		wlc_tpc_report(tpc, (dot11_tpc_rep_t *)data->ie);

	return BCME_OK;
}
#endif
#endif /* STA */

static uint
wlc_tpc_calc_brcm_ie_len(void *ctx, wlc_iem_calc_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_info_t *wlc = tpc->wlc;

	BCM_REFERENCE(data);

	if (WL11K_ENAB(wlc->pub))
		return TLV_HDR_LEN + TPC_REPORT_ELEMENT_LEN;
	return 0;
}

static int
wlc_tpc_write_brcm_ie(void *ctx, wlc_iem_build_data_t *data)
{
	wlc_tpc_info_t *tpc = (wlc_tpc_info_t *)ctx;
	wlc_info_t *wlc = tpc->wlc;

	if (WL11K_ENAB(wlc->pub)) {
		uint8 target_pwr = phy_tpc_get_target_max(WLC_PI(wlc));
		uint8 *cp = data->buf;

		*cp++ = DOT11_MNG_VS_ID;
		*cp++ = TPC_REPORT_ELEMENT_LEN;
		bcopy(WPA_OUI, cp, WPA_OUI_LEN);
		cp += WPA_OUI_LEN;
		*cp++ = WFA_OUI_TYPE_TPC;
		*cp++ = 0; /* subtype = 0 */
		if (wlc_channel_locale_flags(wlc->cmi) & WLC_EIRP)
			*cp++ = (target_pwr + wlc->band->antgain) / WLC_TXPWR_DB_FACTOR;
		else
			*cp++ = target_pwr / WLC_TXPWR_DB_FACTOR;
		*cp++ = 0; /* link margin = 0 */
	}
	return BCME_OK;
}

static int
wlc_tpc_alloc_txpower_data(wlc_tpc_info_t *tpc, phy_tx_power_t **power, ppr_t **reg_limits,
	ppr_ru_t **ru_reg_limits)
{
	int err = BCME_OK;
	wlc_info_t *wlc = tpc->wlc;
	wl_tx_bw_t ppr_bw;
	phy_tx_power_t *phy_txpwr;

	if (!(phy_txpwr = (phy_tx_power_t*)MALLOCZ(wlc->osh, sizeof(phy_tx_power_t)))) {
		err = BCME_NOMEM;
		goto done;
	}

	ppr_bw = ppr_get_max_bw();
	if ((phy_txpwr->ppr_target_powers = ppr_create(wlc->osh, ppr_bw)) == NULL) {
		err = BCME_NOMEM;
		goto done;
	}

	if (PHYTYPE_HT_CAP(wlc->band)) {
		phy_txpwr->flags |= WL_TX_POWER_F_HT;
	}

	phy_txpwr->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	if (wlc->pub->associated)
		phy_txpwr->local_chanspec = wlc->home_chanspec;

	if ((*reg_limits = ppr_create(wlc->osh, PPR_CHSPEC_BW(phy_txpwr->chanspec))) == NULL) {
		err = BCME_ERROR;
		goto done;
	}

	if (ru_reg_limits) {
		if ((*ru_reg_limits = ppr_ru_create(wlc->osh)) == NULL) {
			err = BCME_ERROR;
			goto done;
		}
	}

done:
	*power = phy_txpwr;

	return err;
}

static void
wlc_tpc_free_txpower_data(wlc_tpc_info_t *tpc, phy_tx_power_t *power, ppr_t *reg_limits,
	ppr_ru_t *ru_reg_limits)
{
	wlc_info_t *wlc = tpc->wlc;

	if (power) {
		if (power->ppr_target_powers)
			ppr_delete(wlc->osh, power->ppr_target_powers);
		MFREE(wlc->osh, power, sizeof(phy_tx_power_t));
	}
	if (reg_limits)
		ppr_delete(wlc->osh, reg_limits);
	if (ru_reg_limits)
		ppr_ru_delete(wlc->osh, ru_reg_limits);
}

static int
wlc_tpc_get_txpwr_target_max(wlc_tpc_info_t *tpc, void *pwr, uint len)
{
	wlc_info_t *wlc = tpc->wlc;
	phy_tx_power_t *power = NULL;
	ppr_t *reg_limits = NULL;
	txpwr_target_max_t *target_pwr = (txpwr_target_max_t *)pwr;
	int err = 0;
	phy_tx_targets_per_core_t su_max_per_core;

	if (len < sizeof(txpwr_target_max_t))
		return BCME_BUFTOOSHORT;

	if (!pwr)
		return BCME_BADARG;

	err = wlc_tpc_alloc_txpower_data(tpc, &power, &reg_limits, NULL);

	if (err)
		goto done;

#if BAND6G
	if (CHSPEC_IS6G(power->chanspec) && wlc_is_clm_6g_sp_device(wlc) &&
		wlc_ap_afc_info_exist(wlc)) {
		wlc_channel_afc_regulatory_limits(wlc->cmi, power->chanspec, reg_limits, FALSE,
			FALSE, NULL);
	} else
#endif /* BAND6G */
	{
		wlc_channel_reg_limits(wlc->cmi, power->chanspec, reg_limits, NULL, NULL);
	}

	if ((err = wlc_phy_txpower_get_current(WLC_PI(wlc),
		reg_limits, power)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: PHY func fail Return value = %d\n",
			wlc->pub->unit,
			__FUNCTION__,
			err));
		goto done;
	}

	target_pwr->rf_cores = power->rf_cores;
	target_pwr->version = TXPWR_TARGET_VERSION;
	target_pwr->chanspec = power->chanspec;

	bzero(&su_max_per_core.pwr, sizeof(su_max_per_core.pwr));
	phy_tpc_get_su_target_max_per_core(WLC_PI(wlc), &su_max_per_core);
	(void)memcpy_s(target_pwr->txpwr, sizeof(target_pwr->txpwr),
		&su_max_per_core.pwr, sizeof(su_max_per_core.pwr));

done:
	wlc_tpc_free_txpower_data(tpc, power, reg_limits, NULL);

	return err;
}

int
wlc_tpc_get_txpwrs(wlc_info_t *wlc, chanspec_t chanspec, ratespec_t rspec, bw_txpwr_t *pwrs)
{
	int ret = BCME_OK;
	wl_tx_chains_t txbf_chains = 0;

	if (RSPEC_ISTXBF(rspec)) {
		txbf_chains = wlc_ratespec_nss(rspec) +
			((rspec & WL_RSPEC_TXEXP_MASK) >>
			 WL_RSPEC_TXEXP_SHIFT);
	} else {
		uint txexp, nsts;
		wl_tx_chains_t chains;

		chains = wlc_stf_txchain_cnt_get(wlc, rspec);

		/* check if for 3p1 ZWDFS one core is used for scanning only */
		if ((phy_get_phymode(WLC_PI(wlc)) == PHYMODE_BGDFS) && chains == 4) {
			/* PHY mode is downgraded to 3 Tx chains and 1 scan core */
			chains--;
		}

		/* For non-TxBF rates, need to check if the ratespec has
		 * correct expansion set, if not, work it out by current
		 * chains and nsts.
		 */
		nsts = wlc_ratespec_nsts(rspec);
		txexp = RSPEC_TXEXP(rspec);
		if ((txexp + nsts) != chains) {
			if (nsts > chains) {
				return BCME_BADRATESET;
			}
			txexp = chains - nsts;
			rspec &= ~WL_RSPEC_TXEXP_MASK;
			rspec |= (txexp << WL_RSPEC_TXEXP_SHIFT);
		}
	}

	ret = wlc_stf_get_rspec_bw_pwrs(wlc, chanspec, rspec, pwrs, txbf_chains);

	return ret;
}

int
wlc_tpc_get_tx_target_per_core(wlc_info_t *wlc, chanspec_t chanspec, ratespec_t rspec,
	phy_tx_targets_per_core_t *target_per_core)
{
	phy_tx_targets_per_core_t max_per_core;
	uint8 offset = 0;
	int ret = BCME_OK;
	uint8 idx;

	memset(&max_per_core, 0, sizeof(max_per_core));
	memset(target_per_core, 0, sizeof(*target_per_core));
	phy_tpc_get_target_max_per_core(WLC_PI(wlc), &max_per_core);

	if ((ret = wlc_tpc_get_target_offset(wlc, chanspec, rspec, &offset)) == BCME_OK) {
		for (idx = 0; (uint)idx < WLC_BITSCNT(wlc->stf->hw_txchain_bmp); idx++) {
			target_per_core->pwr[idx] = max_per_core.pwr[idx] - offset;
		}
	}

	return ret;
}

int
wlc_tpc_get_target_offset(wlc_info_t *wlc, chanspec_t chanspec, ratespec_t rspec, uint8 *offset)
{
	int ret = BCME_OK;
	bw_txpwr_t txpwrs;
	ret = wlc_tpc_get_txpwrs(wlc, chanspec, rspec, &txpwrs);
	if (ret == BCME_OK) {
	*offset = txpwrs.pbw[((rspec & WL_RSPEC_BW_MASK) >>
		WL_RSPEC_BW_SHIFT) - BW_20MHZ][RSPEC_ISTXBF(rspec)]*2;
	}
	return ret;
}

static int
wlc_tpc_get_txpwr_adj_est(wlc_tpc_info_t *tpc, void *pwr, uint len)
{
	wlc_info_t *wlc = tpc->wlc;
	phy_tx_power_t *power = NULL;
	ppr_t *reg_limits = NULL;
	txpwr_adj_est_t *adj_est_pwr = (txpwr_adj_est_t *)pwr;
	int err = 0;

	if (len < sizeof(txpwr_adj_est_t)) {
		return BCME_BUFTOOSHORT;
	}

	if (!pwr) {
		return BCME_BADARG;
	}

	err = wlc_tpc_alloc_txpower_data(tpc, &power, &reg_limits, NULL);

	if (err) {
		goto done;
	}

	wlc_channel_reg_limits(wlc->cmi, power->chanspec, reg_limits, NULL, NULL);

	if ((err = wlc_phy_txpower_get_current(WLC_PI(wlc), reg_limits, power)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: PHY func fail Return value = %d\n",
			wlc->pub->unit, __FUNCTION__, err));
		goto done;
	}

	adj_est_pwr->rf_cores = power->rf_cores;
	adj_est_pwr->version = TXPWR_ADJ_EST_VERSION;
	adj_est_pwr->chanspec = power->chanspec;
	memcpy(adj_est_pwr->estpwr, &power->est_Pout_act, 4);

done:
	wlc_tpc_free_txpower_data(tpc, power, reg_limits, NULL);

	return err;
}

#if defined(WL_EXPORT_CURPOWER)
static int
wlc_tpc_get_current_txctrl(wlc_tpc_info_t *tpc, tx_ctrl_rpt_t *txctrl_to_wl, uint len)
{
	phy_tx_power_t *power = NULL;
	ppr_t *reg_limits = NULL;
	int err;
#ifdef WL11AX
	wlc_info_t *wlc = tpc->wlc;
	uint8 idx;
#endif /* WL11AX */

#ifdef WL11AX
	txctrl_to_wl->txctrlwd_version = TX_CTRLWD_T_VERSION;
#else
	err = BCME_UNSUPPORTED;
	goto done;
#endif /* WL11AX */
	err = wlc_tpc_alloc_txpower_data(tpc, &power, &reg_limits, NULL);

	if (err)
		goto done;

	if (len < sizeof(*txctrl_to_wl)) {
		err = BCME_BUFTOOSHORT;
		goto done;
	}
#ifdef WL11AX
	if ((err = wlc_phy_txpower_get_txctrl(WLC_PI(wlc),
		power)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: PHY func fail Return value = %d\n",
			wlc->pub->unit, __FUNCTION__, err));
		goto done;
	}

	txctrl_to_wl->frame_type = power->txctrl_info.frame_type;
	txctrl_to_wl->he_format = power->txctrl_info.he_format;
	txctrl_to_wl->not_sounding = power->txctrl_info.not_sounding;
	txctrl_to_wl->mcs_nss = power->txctrl_info.mcs_nss;
	txctrl_to_wl->pktbw = power->txctrl_info.pktbw;
	txctrl_to_wl->subband = power->txctrl_info.subband;
	txctrl_to_wl->mu = power->txctrl_info.mu;
	txctrl_to_wl->preamble = power->txctrl_info.preamble;
	txctrl_to_wl->stbc = power->txctrl_info.stbc;
	txctrl_to_wl->dynBW_present = power->txctrl_info.dynBW_present;
	txctrl_to_wl->dynBW_mode = power->txctrl_info.dynBW_mode;
	txctrl_to_wl->ant_cfg = power->txctrl_info.ant_cfg;
	// delayedStartEn
	txctrl_to_wl->partial_ofdma_subband = power->txctrl_info.partial_ofdma_subband;
	txctrl_to_wl->core_mask = power->txctrl_info.core_mask;
	txctrl_to_wl->service_field_value = power->txctrl_info.service_field_value;
	// extendedCrsEn
	txctrl_to_wl->scrambler = power->txctrl_info.scrambler;
	txctrl_to_wl->service_field_en = power->txctrl_info.service_field_en;
	txctrl_to_wl->triggered_fb_data = power->txctrl_info.triggered_fb_data;
	txctrl_to_wl->has_trigger_info = power->txctrl_info.has_trigger_info;
	txctrl_to_wl->scrambler_en = power->txctrl_info.scrambler_en;
	txctrl_to_wl->cfo_comp_en = power->txctrl_info.cfo_comp_en;
	txctrl_to_wl->cfo_comp_val = power->txctrl_info.cfo_comp_val;
	txctrl_to_wl->pamode = power->txctrl_info.pamode;

	txctrl_to_wl->n_user = power->txctrl_info.n_user;
	txctrl_to_wl->n_pwr = power->txctrl_info.n_pwr;

	txctrl_to_wl->delayed_start_en = power->txctrl_info.delayed_start_en;
	txctrl_to_wl->extended_crs_en = power->txctrl_info.extended_crs_en;
	txctrl_to_wl->multi_ap_index = power->txctrl_info.multi_ap_index;

	txctrl_to_wl->cp_ltf_size = power->txctrl_info.cp_ltf_size;
	txctrl_to_wl->heltf_mask = power->txctrl_info.heltf_mask;
	txctrl_to_wl->num_heltf = power->txctrl_info.num_heltf;
	txctrl_to_wl->ldpc_extra = power->txctrl_info.ldpc_extra;
	txctrl_to_wl->afactor = power->txctrl_info.afactor;
	txctrl_to_wl->disamb = power->txctrl_info.disamb;
	txctrl_to_wl->doppler = power->txctrl_info.doppler;
	txctrl_to_wl->ldpc = power->txctrl_info.ldpc;
	txctrl_to_wl->mcs = power->txctrl_info.mcs;
	txctrl_to_wl->ldpc2x = power->txctrl_info.ldpc2x;
	txctrl_to_wl->dcm = power->txctrl_info.dcm;
	txctrl_to_wl->nss_start_pos = power->txctrl_info.nss_start_pos;
	txctrl_to_wl->nss = power->txctrl_info.nss;

	for (idx = 0; (uint) idx < WLC_BITSCNT(wlc->stf->hw_txchain_bmp); idx++) {
		txctrl_to_wl->pwr_offset[idx] = power->txctrl_info.pwr_offset[idx];
	}
	for (idx = 0; (uint) idx < power->txctrl_info.n_user; idx++) {
		txctrl_to_wl->bfm_mu[idx] = power->txctrl_info.bfm_mu[idx];
		txctrl_to_wl->usridx_mu[idx] = power->txctrl_info.usridx_mu[idx];
		txctrl_to_wl->ruidx_mu[idx] = power->txctrl_info.ruidx_mu[idx];

		txctrl_to_wl->dru_mu[idx] = power->txctrl_info.dru_mu[idx];
		txctrl_to_wl->multi_ap_ru_mu[idx] = power->txctrl_info.multi_ap_ru_mu[idx];
		txctrl_to_wl->multi_ap_ru_nss_mu[idx] = power->txctrl_info.multi_ap_ru_nss_mu[idx];
		txctrl_to_wl->dru_en_mu[idx] = power->txctrl_info.dru_en_mu[idx];

		txctrl_to_wl->mcs_nss_mu[idx] = power->txctrl_info.mcs_nss_mu[idx];
		txctrl_to_wl->ldpc_mu[idx] = power->txctrl_info.ldpc_mu[idx];
		txctrl_to_wl->ldpc_ueqmidx0_mu[idx] = power->txctrl_info.ldpc_ueqmidx0_mu[idx];

		txctrl_to_wl->dcm_ueqmidx1_mu[idx] = power->txctrl_info.dcm_ueqmidx1_mu[idx];
		txctrl_to_wl->ldpc_length_mu[idx] = power->txctrl_info.ldpc_length_mu[idx];
		txctrl_to_wl->ueqm_mu[idx] = power->txctrl_info.ueqm_mu[idx];

		txctrl_to_wl->aid_mu[idx] = power->txctrl_info.aid_mu[idx];
	}
	txctrl_to_wl->rl_backoff = power->txctrl_info.rl_backoff;

	for (idx = 0; idx < 3; idx++) {
		txctrl_to_wl->lsig[idx] = power->txctrl_info.lsig[idx];
	}

	for (idx = 0; idx < 24; idx++) {
		txctrl_to_wl->hesiga_usig[idx] = power->txctrl_info.hesiga_usig[idx];
	}

#endif /* WL11AX */
done:
	wlc_tpc_free_txpower_data(tpc, power, reg_limits, NULL);
	return err;
}

/*
 * Copy the per-core PHY power estimate/target fields out of a phy_tx_power_t into the curpower
 * report, and set the target_offsets baseline (wlc_tpc_fill_target_offset() fills the active
 * cores afterwards). Shared by the primary/PSU target path (wlc_tpc_fill_tx_pwr_rpt) and the
 * NPCA target path (wlc_tpc_fill_npca_rpt) so the two can't drift. The memset_s/memcpy_s calls
 * can only fail on a size mismatch, which is impossible here (fixed, equal-size struct arrays), so
 * this is void and just logs via WL_ERROR on the can't-happen path.
 */
static void
wlc_tpc_copy_percore_pwr(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl, phy_tx_power_t *power)
{
	pwr_to_wl->display_core = power->display_core;
	pwr_to_wl->rf_cores = power->rf_cores;
	pwr_to_wl->est_Pout_cck = power->est_Pout_cck;
	pwr_to_wl->pamode = power->pamode;
	/* target_offsets: baseline of WL_RATE_DISABLED; wlc_tpc_fill_target_offset() fills the
	 * active cores afterwards. Use sizeof rather than a literal length: tx_power_max_rate_ind
	 * is uint32[4] (16 bytes), so a hardcoded 4 would copy only the first core.
	 */
	if (memset_s(pwr_to_wl->target_offsets, sizeof(pwr_to_wl->target_offsets),
			(unsigned char)WL_RATE_DISABLED,
			sizeof(pwr_to_wl->target_offsets)) != 0 ||
	    memcpy_s(&pwr_to_wl->est_Pout_act, sizeof(pwr_to_wl->est_Pout_act),
			&power->est_Pout_act, sizeof(power->est_Pout_act)) != 0 ||
	    memcpy_s(&pwr_to_wl->tx_power_max, sizeof(pwr_to_wl->tx_power_max),
			&power->tx_power_max, sizeof(power->tx_power_max)) != 0 ||
	    memcpy_s(&pwr_to_wl->tx_power_max_rate_ind,
			sizeof(pwr_to_wl->tx_power_max_rate_ind),
			&power->tx_power_max_rate_ind,
			sizeof(power->tx_power_max_rate_ind)) != 0 ||
	    memcpy_s(&pwr_to_wl->est_Pout, sizeof(pwr_to_wl->est_Pout),
			&power->est_Pout, sizeof(power->est_Pout)) != 0) {
		WL_ERROR(("wl%d: %s: memset_s/memcpy_s failed for TX pwr rpt fields\n",
			wlc->pub->unit, __FUNCTION__));
	}
}

#ifdef WL11BN
/*
 * Fill the curpower report for NPCA. Fills the NPCA-specific header/context fields from wlc/tpc
 * state (chanspec, bandwidths, antgain, local limits, tx_backoff, rspec, user_target). When a
 * phy_tx_power_t is supplied (NPCA target-power path), it also copies the per-core PHY power
 * estimate and target data (rf_cores, est_Pout, tx_power_max, ...) out of that struct so the wl
 * tool's per-core print loop ("Last est. power" etc.) has data; without it rf_cores stays 0 and
 * nothing prints. The NPCA reglimits path has no phy_tx_power_t and passes NULL, keeping just the
 * header. This function itself never calls a phy function - the caller fetches phy_tx_power_t via
 * wlc_phy_txpower_get_current() and passes it in.
 */
static void
wlc_tpc_fill_npca_rpt(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl, wlc_bsscfg_t *bsscfg,
	phy_tx_power_t *power)
{
	int8 user_target;
	pwr_to_wl->version = TX_POWER_T_VERSION;
	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	pwr_to_wl->channel_bandwidth = wlc_tpc_chanspec_to_curpwrbw(wlc, pwr_to_wl->chanspec);
	if (pwr_to_wl->npca_chanspec != INVCHANSPEC && wf_chspec_valid(pwr_to_wl->npca_chanspec)) {
		pwr_to_wl->npca_channel_bandwidth =
					wlc_tpc_chanspec_to_curpwrbw(wlc, pwr_to_wl->npca_chanspec);
	}
	pwr_to_wl->local_max = wlc->tpc->txpwr_local_max * WLC_TXPWR_DB_FACTOR;
	pwr_to_wl->local_constraint = wlc->tpc->txpwr_local_constraint * WLC_TXPWR_DB_FACTOR;

	pwr_to_wl->antgain[0] = wlc->bandstate[BAND_2G_INDEX]->antgain;
	pwr_to_wl->antgain[1] = wlc->bandstate[BAND_5G_INDEX]->antgain;
	pwr_to_wl->antgain[2] = wlc->bandstate[BAND_6G_INDEX]->antgain;

	/* Copy the tx_ppr_t struct to the return buffer. */
	pwr_to_wl->local_chanspec = pwr_to_wl->chanspec;
	pwr_to_wl->last_tx_ratespec = wlc_get_rspec_history(bsscfg);

	pwr_to_wl->tx_backoff = phy_tpc_get_power_backoff(WLC_PI(wlc));
	wlc_phy_txpower_get(WLC_PI(wlc), &user_target, NULL);
	pwr_to_wl->user_target = (uint)user_target;

	if (power != NULL) {
		/* NPCA target-power path: bring in the per-core PHY data. NPCA always
		 * reports HW power control, so force WL_TX_POWER_F_HW on top of the phy
		 * flags (this also drops the pprtype value the wl tool left in flags).
		 */
		pwr_to_wl->flags = power->flags | WL_TX_POWER_F_HW;
		wlc_tpc_copy_percore_pwr(wlc, pwr_to_wl, power);
	} else {
		/* NPCA reglimits path: header only, no per-core phy data available. */
		pwr_to_wl->flags |= WL_TX_POWER_F_HW;
	}

#if BAND6G && defined(WL_ANTGAIN6G)
	/* Computed last: dir_gain reads last_tx_ratespec and flags, both set above. */
	pwr_to_wl->dir_gain = wlc_tpc_get_6g_dirgain(wlc, pwr_to_wl);
#endif /* BAND6G && WL_ANTGAIN6G */
}
#endif /* WL11BN */

static int
wlc_tpc_get_reglimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl, bool is_npca, wlc_bsscfg_t *bsscfg)
{
	ppr_t *reg_limits;
	uint8 local_constraint;
	uint8 *pserbuf = pwr_to_wl->pprdata;
	bool read_rl = TRUE;
	chanspec_t reg_chan;

	/*
	 * Sized off the max bw, not the primary chanspec, since the NPCA branch below fills
	 * reg_chan with the (wider) NPCA chanspec instead -- same as wlc_tpc_get_boardlimits().
	 */
	if ((reg_limits = ppr_create(wlc->osh, ppr_get_max_bw())) == NULL) {
		WL_ERROR(("wl%d: %s: reglimit create failed\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_NOMEM;
	}
	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	pwr_to_wl->channel_bandwidth = wlc_tpc_chanspec_to_curpwrbw(wlc, pwr_to_wl->chanspec);
	reg_chan = pwr_to_wl->chanspec;
#ifdef WL11BN
	if (UHR_ENAB(wlc->pub) && is_npca) {
		pwr_to_wl->npca_chanspec =
			wlc_uhr_npca_get_chanspec(wlc, pwr_to_wl->chanspec);
		if ((pwr_to_wl->npca_chanspec != INVCHANSPEC) &&
			(wf_chspec_valid(pwr_to_wl->npca_chanspec))) {
			reg_chan = pwr_to_wl->npca_chanspec;
			pwr_to_wl->npca_channel_bandwidth =
				wlc_tpc_chanspec_to_curpwrbw(wlc, pwr_to_wl->npca_chanspec);
		} else {
			pwr_to_wl->npca_chanspec = INVCHANSPEC;
			read_rl = FALSE;
		}
	}
#else
	/* User request NPCA but 11BN is disabled, return WL_RATE_DISABLED */
	if (is_npca) {
		read_rl = FALSE;
	}
#endif /* WL11BN */

	if (read_rl) {
#if BAND6G
		if (CHSPEC_IS6G(pwr_to_wl->chanspec) && wlc_is_clm_6g_sp_device(wlc) &&
			wlc_ap_afc_info_exist(wlc)) {
			/* fill ppr with RL incorporating AFC/LP/SP limits */
			wlc_channel_afc_regulatory_limits(wlc->cmi, reg_chan, reg_limits, FALSE,
				FALSE, NULL);
		} else
#endif /* BAND6G */
		{
			/* fill ppr with CLM power limits */
			wlc_channel_reg_limits(wlc->cmi, reg_chan, reg_limits, NULL, NULL);
			if (STA_ONLY(wlc->pub)) {
				local_constraint = wlc_tpc_get_local_constraint_qdbm(wlc->tpc);
				ppr_apply_constraint_total_tx(reg_limits, local_constraint);
			}
		}
	}

	/* convert ppr CLM power limits to TLV format */
	ppr_convert_to_tlv(reg_limits, PPR_CHSPEC_BW(reg_chan), pserbuf,
		pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));

#ifdef WL11BN
	if (is_npca) {
		/* Only read NPCA reg limit, need to fill the cupower header (usually done in the
		 * target power). No phy_tx_power_t here, so pass NULL (header only).
		 */
		wlc_tpc_fill_npca_rpt(wlc, pwr_to_wl, bsscfg, NULL);
	}
#endif /* WL11BN */

	ppr_delete(wlc->osh, reg_limits);

	return BCME_OK;
} /* wlc_tpc_get_reglimits */

static int
wlc_tpc_get_boardlimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl, bool is_npca)
{
	ppr_t *ppr_board_limits;
	uint8 *pserbuf = pwr_to_wl->pprdata;
	bool read_bl = TRUE;
	chanspec_t board_chan;
	uint8 min_srom = 0;

	if ((ppr_board_limits = ppr_create(wlc->osh, ppr_get_max_bw())) == NULL) {
		WL_ERROR(("wl%d: %s: boardlimit create failed\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_NOMEM;
	}

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	pwr_to_wl->channel_bandwidth = wlc_tpc_chanspec_to_curpwrbw(wlc, pwr_to_wl->chanspec);
	board_chan = pwr_to_wl->chanspec;

#ifdef WL11BN
	if (UHR_ENAB(wlc->pub) && is_npca) {
		pwr_to_wl->npca_chanspec = wlc_uhr_npca_get_chanspec(wlc, pwr_to_wl->chanspec);
		if (pwr_to_wl->npca_chanspec == INVCHANSPEC ||
		    !wf_chspec_valid(pwr_to_wl->npca_chanspec)) {
			/* No need to read the board limits if user wants NPCA but no valid NPCA
			 * channel, WL_RATE_DISABLED will be returned.
			 */
			pwr_to_wl->npca_chanspec = INVCHANSPEC;
			read_bl = FALSE;
		} else {
			board_chan = pwr_to_wl->npca_chanspec;
			pwr_to_wl->npca_channel_bandwidth =
				wlc_tpc_chanspec_to_curpwrbw(wlc, pwr_to_wl->npca_chanspec);
		}
	}
#else
	if (is_npca) {
		read_bl = FALSE;
	}
#endif /* WL11BN */

	if (read_bl) {
		wlc_phy_txpower_sromlimit(WLC_PI(wlc), board_chan, &min_srom, ppr_board_limits, 0);
	}

	ppr_convert_to_tlv(ppr_board_limits, PPR_CHSPEC_BW(board_chan),
		pserbuf, pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));

	ppr_delete(wlc->osh, ppr_board_limits);
	return BCME_OK;
}

#ifdef WL11AX
static int
wlc_tpc_get_ru_reglimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_ru_t *clm_txpwr_limit;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);

	if ((clm_txpwr_limit = ppr_ru_create(wlc->osh)) == NULL) {
		WL_ERROR(("wl%d: %s: reglimit create failed\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_NOMEM;
	}

	/*
	 * This used to call phy_tpc_get_he_tb_clm_limits(WLC_PI(wlc),
	 * &clm_txpwr_limit), which just hands back pi->tpci->data->clm_ru_txpwr_limit.
	 * That same buffer is also mutated in place by wlc_phy_set_hwppr_rl_tbl()
	 * (ruppr_apply_max(), clamped to the board max) for HW PPR table
	 * programming, so by the time curpower read it, it no longer held the true
	 * regulatory limit.
	 *
	 * Per the PHY team: years ago the HW/FW could not handle a
	 * regulatory limit higher than the board limit, so that clamp was added as
	 * a defensive measure. In the current TOB code, offset_calc() in
	 * wlc_phy_set_hwppr_rl_tbl() already floors max_pwr - pwr at 0 for every
	 * rate it writes, so a value above max_pwr just saturates to a 0 offset
	 * instead of overflowing -- his read is that the clamp is no longer
	 * needed. It has not been removed there; this function just stops
	 * depending on its result.
	 *
	 * Fill with fresh CLM RU power limits instead, the same way
	 * wlc_tpc_get_reglimits() does for SU.
	 *
	 * If RU power for a country should genuinely be lower than its SU power,
	 * that has to be authored into that country's CLM data (the RU rate rows
	 * in the per-bandwidth tabs of its country-code sheet), not derived or
	 * clamped here.
	 */
	wlc_channel_reg_limits(wlc->cmi, pwr_to_wl->chanspec, NULL, clm_txpwr_limit, NULL);

	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_ru_convert_to_tlv(clm_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else if (EHT_ENAB(wlc->pub)) {
		ppr_eht_ru_convert_to_tlv(clm_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_he_ru_convert_to_tlv(clm_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}

	ppr_ru_delete(wlc->osh, clm_txpwr_limit);
	return BCME_OK;
}

static int
wlc_tpc_get_ru_board_limits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_ru_t *board_txpwr_limit = NULL;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	/* TODO: WL11BE: get EHT board limits */
	phy_tpc_get_he_tb_board_limits(WLC_PI(wlc), &board_txpwr_limit);
	ASSERT(board_txpwr_limit != NULL);

	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_ru_convert_to_tlv(board_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else if (EHT_ENAB(wlc->pub)) {
		ppr_eht_ru_convert_to_tlv(board_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_he_ru_convert_to_tlv(board_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}
	return BCME_OK;
}

static int
wlc_tpc_get_ru_target_limits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_ru_t *target_txpwr_limit;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	/* TODO: WL11BE: get EHT target limits */
	phy_tpc_get_he_tb_tgt_limits(WLC_PI(wlc), &target_txpwr_limit);
	ASSERT(target_txpwr_limit != NULL);

	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_ru_convert_to_tlv(target_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else if (EHT_ENAB(wlc->pub)) {
		ppr_eht_ru_convert_to_tlv(target_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_he_ru_convert_to_tlv(target_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}
	return BCME_OK;
}

static int
wlc_tpc_get_6g_sp_reglimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_t *sp_reg_limits = NULL;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);

	wlc_channel_get_clm_sp_regulatory_limits(wlc, &sp_reg_limits);
	ASSERT(sp_reg_limits != NULL);

	/* convert ppr CLM power limits to TLV format */
	ppr_convert_to_tlv(sp_reg_limits, PPR_CHSPEC_BW(pwr_to_wl->chanspec),
		pserbuf, pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));

	return BCME_OK;
}

static int
wlc_tpc_get_lp_reglimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_t *lp_reg_limits = NULL;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	if ((lp_reg_limits = ppr_create(wlc->osh,
		PPR_CHSPEC_BW(WLC_CURPOWER_CHANSPEC(wlc)))) == NULL) {
		WL_ERROR(("wl%d: %s: reglimit create failed\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_NOMEM;
	}
	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);

	wlc_channel_reg_limits(wlc->cmi, pwr_to_wl->chanspec, lp_reg_limits, NULL, NULL);

	/* convert ppr CLM power limits to TLV format */
	ppr_convert_to_tlv(lp_reg_limits, PPR_CHSPEC_BW(pwr_to_wl->chanspec), pserbuf,
		pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));

	ppr_delete(wlc->osh, lp_reg_limits);
	return BCME_OK;
}

#if BAND6G
static int
wlc_tpc_get_6g_afc_reglimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	wl_afc_info_t *ai = NULL;
	ppr_t *afc_txpwr_limit = NULL;
	uint8 *pserbuf = pwr_to_wl->pprdata;
	int err;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	if ((afc_txpwr_limit = ppr_create(wlc->osh, PPR_CHSPEC_BW(pwr_to_wl->chanspec))) == NULL) {
		WL_ERROR(("wl%d: %s: afc_txpwr_limit create failed\n",
			wlc->pub->unit, __FUNCTION__));
		err = BCME_NOMEM;
		goto exit;
	}
	if (!(ai = (wl_afc_info_t *) MALLOCZ(wlc->osh, WL_AFC_INFO_MAX_SZ))) {
		WL_ERROR(("wl%d: %s: out of memory", wlc->pub->unit, __FUNCTION__));
		err = BCME_NOMEM;
		goto exit;
	}

	err = wlc_ap_get_afc_info_for_chanspec(wlc, pwr_to_wl->chanspec, ai,
		WL_AFC_INFO_PART_SZ_320MHZ);
	if (err != BCME_OK) {
		goto exit;
	}

	wlc_afc_txpwr_limit(wlc, pwr_to_wl->chanspec, ai, afc_txpwr_limit);

	ppr_convert_to_tlv(afc_txpwr_limit, PPR_CHSPEC_BW(pwr_to_wl->chanspec), pserbuf,
		pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));

exit:
	if (afc_txpwr_limit) {
		ppr_delete(wlc->osh, afc_txpwr_limit);
	}
	if (ai) {
		MFREE(wlc->osh, ai, WL_AFC_INFO_MAX_SZ);
	}
	return err;
}
#endif /* BAND6G */
#endif /* WL11AX */

#ifdef WL11BE
static int
wlc_tpc_get_mru_reglimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_ru_t *clm_txpwr_limit;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);

	if ((clm_txpwr_limit = ppr_ru_create(wlc->osh)) == NULL) {
		WL_ERROR(("wl%d: %s: reglimit create failed\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_NOMEM;
	}

	/*
	 * This used to call phy_tpc_get_he_tb_clm_limits(WLC_PI(wlc),
	 * &clm_txpwr_limit), which just hands back pi->tpci->data->clm_ru_txpwr_limit.
	 * That same buffer is also mutated in place by wlc_phy_set_hwppr_rl_tbl()
	 * (ruppr_apply_max(), clamped to the board max) for HW PPR table
	 * programming, so by the time curpower read it, it no longer held the true
	 * regulatory limit.
	 *
	 * Per the PHY team: years ago the HW/FW could not handle a
	 * regulatory limit higher than the board limit, so that clamp was added as
	 * a defensive measure. In the current TOB code, offset_calc() in
	 * wlc_phy_set_hwppr_rl_tbl() already floors max_pwr - pwr at 0 for every
	 * rate it writes, so a value above max_pwr just saturates to a 0 offset
	 * instead of overflowing -- his read is that the clamp is no longer
	 * needed. It has not been removed there; this function just stops
	 * depending on its result.
	 *
	 * Fill with fresh CLM MRU power limits instead, the same way
	 * wlc_tpc_get_reglimits() does for SU and wlc_tpc_get_ru_reglimits() does
	 * for RU.
	 *
	 * If MRU power for a country should genuinely be lower than its SU power,
	 * that has to be authored into that country's CLM data (the MRU rate rows
	 * in the per-bandwidth tabs of its country-code sheet), not derived or
	 * clamped here.
	 */
	wlc_channel_reg_limits(wlc->cmi, pwr_to_wl->chanspec, NULL, clm_txpwr_limit, NULL);

	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_mru_convert_to_tlv(clm_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_eht_mru_convert_to_tlv(clm_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}

	ppr_ru_delete(wlc->osh, clm_txpwr_limit);
	return BCME_OK;
}

static int
wlc_tpc_get_mru_board_limits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_ru_t *board_txpwr_limit = NULL;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	/* TODO:WL11BE: get EHT MRU board limits */
	phy_tpc_get_he_tb_board_limits(WLC_PI(wlc), &board_txpwr_limit);
	ASSERT(board_txpwr_limit != NULL);

	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_mru_convert_to_tlv(board_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_eht_mru_convert_to_tlv(board_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}

	return BCME_OK;
}

static int
wlc_tpc_get_mru_target_limits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_ru_t *target_txpwr_limit;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	/* TODO:WL11BE: get EHT MRU target limits */
	phy_tpc_get_he_tb_tgt_limits(WLC_PI(wlc), &target_txpwr_limit);
	ASSERT(target_txpwr_limit != NULL);

	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_mru_convert_to_tlv(target_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_eht_mru_convert_to_tlv(target_txpwr_limit, pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}

	return BCME_OK;
}

static int
wlc_tpc_get_psu_reglimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_t *psu_reg_limits;
	uint8 local_constraint;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	if ((psu_reg_limits = ppr_create(wlc->osh,
		PPR_CHSPEC_BW(WLC_CURPOWER_CHANSPEC(wlc)))) == NULL) {
		WL_ERROR(("wl%d: %s: PSU reglimit create failed\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_NOMEM;
	}

	/* for WL util to check if the chanspec has changed while fetching curpower values */
	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);

	/* fill ppr with CLM power limits, apply constraints and convert PSU values to TLV format */
	wlc_channel_reg_limits(wlc->cmi, pwr_to_wl->chanspec, psu_reg_limits, NULL, NULL);
	if (STA_ONLY(wlc->pub)) {
		local_constraint = wlc_tpc_get_local_constraint_qdbm(wlc->tpc);
		ppr_apply_constraint_total_tx(psu_reg_limits, local_constraint);
	}

	/*
	 * We only support 11BE and 11BN chips.
	 * Meaning, if UHR isn't active it can only be EHT.
	 */
	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_psu_convert_to_tlv(psu_reg_limits, PPR_CHSPEC_BW(pwr_to_wl->chanspec),
			pserbuf, pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_eht_psu_convert_to_tlv(psu_reg_limits, PPR_CHSPEC_BW(pwr_to_wl->chanspec),
			pserbuf, pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}

	ppr_delete(wlc->osh, psu_reg_limits);
	return BCME_OK;
}

static int
wlc_tpc_get_psu_boardlimits(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	ppr_t *psu_board_limits;
	uint8 *pserbuf = pwr_to_wl->pprdata;
	uint8 min_srom = 0;

	if ((psu_board_limits = ppr_create(wlc->osh, ppr_get_max_bw())) == NULL) {
		WL_ERROR(("wl%d: %s: PSU boardlimit create failed\n", wlc->pub->unit,
			__FUNCTION__));
		return BCME_NOMEM;
	}

	/* for WL util to check if the chanspec has changed while fetching curpower values */
	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);

	/* fill ppr with board power limits and convert PSU values to TLV format */
	wlc_phy_txpower_sromlimit(WLC_PI(wlc), pwr_to_wl->chanspec, &min_srom, psu_board_limits, 0);
	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_psu_convert_to_tlv(psu_board_limits, PPR_CHSPEC_BW(pwr_to_wl->chanspec),
			pserbuf, pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_eht_psu_convert_to_tlv(psu_board_limits, PPR_CHSPEC_BW(pwr_to_wl->chanspec),
			pserbuf, pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}

	ppr_delete(wlc->osh, psu_board_limits);
	return BCME_OK;
}
#endif /* WL11BE */

/* Convert chanspec into bandwidth for curpower */
static uint8
wlc_tpc_chanspec_to_curpwrbw(wlc_info_t *wlc, chanspec_t chanspec)
{
	uint8 ret = WL_BW_20MHZ;

	if (CHSPEC_IS20(chanspec)) {
		ret = WL_BW_20MHZ;
	} else if (CHSPEC_IS40(chanspec)) {
		ret = WL_BW_40MHZ;
	} else if (CHSPEC_IS80(chanspec)) {
		ret = WL_BW_80MHZ;
	} else if (CHSPEC_IS160(chanspec)) {
		ret = WL_BW_160MHZ;
#ifdef WL11BE
	} else if (CHSPEC_IS320(chanspec)) {
		ret = WL_BW_320MHZ;
#endif /* WL11BE */
	} else {
		WL_ERROR(("wl%d: %s: Invalid chanspec 0X%x\n",
			wlc->pub->unit, __FUNCTION__, chanspec));
		ASSERT(0);
	}
	return ret;
}

#if BAND6G && defined(WL_ANTGAIN6G)
static int
wlc_tpc_get_6g_dirgain(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl)
{
	bool correlated = FALSE;
	ratespec_t rspec = pwr_to_wl->last_tx_ratespec;
	enum wl_tx_nss nss = wlc_ratespec_nss(rspec);
	enum wl_tx_chains chains = wlc_stf_txchain_cnt_get(wlc, rspec);

	if (pwr_to_wl->flags & (WL_TX_POWER_F_HE_RU | WL_TX_POWER_F_EHT_RU)) {
		/* check cdd or txbf for mu */
		if (RSPEC_ISTXBF(rspec) ||
			((int)chains > (int)nss && (nss == 1))) {
				correlated = TRUE;
		}
	} else {
		/* su */
		correlated = RSPEC_ISTXBF(rspec) ||
			(wlc_ratespec_nss(rspec) == 1u && RSPEC_TXEXP(rspec));
	}

	return wlc_antgain6g_get_dir_gain_qdb_for_txchain(wlc, pwr_to_wl->chanspec, correlated,
			chains);
}
#endif /* BAND6G && WL_ANTGAIN6G */

static void
wlc_tpc_fill_tx_pwr_rpt(wlc_info_t *wlc, tx_pwr_rpt_t *pwr_to_wl, phy_tx_power_t *power)
{
	int8 user_target;

	pwr_to_wl->version = TX_POWER_T_VERSION;
	pwr_to_wl->channel_bandwidth = wlc_tpc_chanspec_to_curpwrbw(wlc, power->chanspec);

	/* Return the user target tx power limits for the various rates. */
	wlc_phy_txpower_get(WLC_PI(wlc), &user_target, NULL);
	pwr_to_wl->user_target = (uint)user_target;

	pwr_to_wl->local_max = wlc->tpc->txpwr_local_max * WLC_TXPWR_DB_FACTOR;
	pwr_to_wl->local_constraint = wlc->tpc->txpwr_local_constraint * WLC_TXPWR_DB_FACTOR;

	pwr_to_wl->antgain[0] = wlc->bandstate[BAND_2G_INDEX]->antgain;
	pwr_to_wl->antgain[1] = wlc->bandstate[BAND_5G_INDEX]->antgain;
	pwr_to_wl->antgain[2] = wlc->bandstate[BAND_6G_INDEX]->antgain;

	/* Copy the tx_ppr_t struct to the return buffer. */
	pwr_to_wl->flags = power->flags;
	pwr_to_wl->chanspec = power->chanspec;
	pwr_to_wl->local_chanspec = power->local_chanspec;
#if BAND6G && defined(WL_ANTGAIN6G)
	pwr_to_wl->dir_gain = wlc_tpc_get_6g_dirgain(wlc, pwr_to_wl);
#endif /* BAND6G && WL_ANTGAIN6G */
	wlc_tpc_copy_percore_pwr(wlc, pwr_to_wl, power);
}

static int
wlc_tpc_fill_target_offset(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, tx_pwr_rpt_t *pwr_to_wl,
	phy_tx_power_t *power)
{
	int err = BCME_OK;
	uint8 idx;
	uint8 txcore;
	uint8 phy_offset = 0; /* This offset is from pi->tx_power_offset */
	uint8 stf_offset = 0; /* This offset is from wlc->stf->txpwr_ctl */
	bw_txpwr_t txpwrs;
	ratespec_t rspec = pwr_to_wl->last_tx_ratespec;
	wl_tx_chains_t txbf_chains = 0;
	int8 tssisen_min[PHY_MAX_CORES];

	txcore = wlc_stf_txcore_bmp_get(wlc, pwr_to_wl->last_tx_ratespec);

	memset(tssisen_min, (unsigned char)WL_RATE_DISABLED, sizeof(tssisen_min));
	wlc_phy_get_tssi_sens_min(WLC_PI(wlc), tssisen_min);
	if (RSPEC_ISTXBF(rspec)) {
		txbf_chains = wlc_ratespec_nss(rspec) +
			((rspec & WL_RSPEC_TXEXP_MASK) >>
			WL_RSPEC_TXEXP_SHIFT);
	}

	if ((err = wlc_stf_get_rspec_bw_pwrs(wlc, power->chanspec,
		pwr_to_wl->last_tx_ratespec, &txpwrs, txbf_chains)) !=
		BCME_OK) {
		return err;
	}
	stf_offset = txpwrs.pbw[((rspec & WL_RSPEC_BW_MASK) >>
		WL_RSPEC_BW_SHIFT) - BW_20MHZ][RSPEC_ISTXBF(rspec)]*2;
	if ((err = wlc_stf_get_power_offset_per_ratespec(wlc,
		pwr_to_wl->last_tx_ratespec, &phy_offset, txbf_chains)) !=
		BCME_OK) {
		return err;
	}
	for (idx = 0; (uint) idx < WL_STA_ANT_MAX;
		idx++) {
		if (((txcore & wlc->stf->hw_txchain_bmp) >> idx) & 0x1) {
			int8 stf_current_target =
				pwr_to_wl->tx_power_max[idx] - stf_offset;
			pwr_to_wl->target_offsets[idx] = phy_offset;
			/* If open loop Tx power ctrl is on, we should
			 * ignore the est. Power
			 */
			if (tssisen_min[idx] != (int8)WL_RATE_DISABLED &&
				stf_current_target < tssisen_min[idx]) {
				pwr_to_wl->est_Pout[idx] =
					stf_current_target;
				pwr_to_wl->flags |= WL_TX_POWER_F_OPENLOOP;
			}
		}
	}
	return err;
}

#ifdef WL11BN
static int
wlc_tpc_get_npca_rpt(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, tx_pwr_rpt_t *pwr_to_wl)
{
	phy_tx_power_t *power = NULL;
	ppr_t *reg_limits = NULL;
	uint8 local_constraint;
	int err = BCME_OK;

	pwr_to_wl->chanspec = WLC_CURPOWER_CHANSPEC(wlc);
	pwr_to_wl->npca_chanspec = INVCHANSPEC;

	if (UHR_ENAB(wlc->pub)) {
		pwr_to_wl->npca_chanspec =
			wlc_uhr_npca_get_chanspec(wlc, pwr_to_wl->chanspec);
		if (!((pwr_to_wl->npca_chanspec != INVCHANSPEC) &&
			(wf_chspec_valid(pwr_to_wl->npca_chanspec)))) {
			pwr_to_wl->npca_chanspec = INVCHANSPEC;
		}
	}

	/* Unlike wlc_tpc_get_reglimits()/wlc_tpc_get_boardlimits(), this is the only
	 * NPCA driver call the wl tool makes for target power, so it must also fill
	 * the actual current tx power estimate (est_Pout, tx_power_max, rf_cores,
	 * target_offsets, ...). We fetch the phy_tx_power_t here and hand it to
	 * wlc_tpc_fill_npca_rpt(), which copies the per-core data into the report.
	 * Without this, 'wl curpower -npca' never gets "Last est. power" etc: rf_cores
	 * stays 0 and the wl tool's print loop over rf_cores never runs.
	 */
	if ((err = wlc_tpc_alloc_txpower_data(wlc->tpc, &power, &reg_limits, NULL)) != BCME_OK) {
		goto free_power;
	}

	wlc_channel_reg_limits(wlc->cmi, power->chanspec, reg_limits, NULL, NULL);
	if (STA_ONLY(wlc->pub)) {
		local_constraint = wlc_tpc_get_local_constraint_qdbm(wlc->tpc);
		ppr_apply_constraint_total_tx(reg_limits, local_constraint);
	}

	if ((err = wlc_phy_txpower_get_current(WLC_PI(wlc), reg_limits, power)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: PHY func fail Return value = %d\n",
			wlc->pub->unit, __FUNCTION__, err));
		goto free_power;
	}

	wlc_tpc_fill_npca_rpt(wlc, pwr_to_wl, bsscfg, power);
	err = wlc_tpc_fill_target_offset(wlc, bsscfg, pwr_to_wl, power);

free_power:
	wlc_tpc_free_txpower_data(wlc->tpc, power, reg_limits, NULL);
	return err;
}
#endif /* WL11BN */

static int
wlc_tpc_fill_target_power_rpt(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, tx_pwr_rpt_t *pwr_to_wl)
{
	phy_tx_power_t *power = NULL;
	ppr_t *reg_limits = NULL;
	ppr_ru_t *ru_reg_limits = NULL;
	int err = BCME_OK;
	uint8 local_constraint;
	uint8 tmp_pamode;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	err = wlc_tpc_alloc_txpower_data(wlc->tpc, &power, &reg_limits, &ru_reg_limits);
	if (err != BCME_OK) {
		goto free_power;
	}

#if BAND6G
	if (CHSPEC_IS6G(power->chanspec) && wlc_is_clm_6g_sp_device(wlc) &&
		wlc_ap_afc_info_exist(wlc)) {
		wlc_channel_afc_regulatory_limits(wlc->cmi, power->chanspec, reg_limits, FALSE,
			FALSE, NULL);
	} else
#endif /* BAND6G */
	{
		wlc_channel_reg_limits(wlc->cmi, power->chanspec, reg_limits, ru_reg_limits, NULL);
		if (STA_ONLY(wlc->pub)) {
			local_constraint = wlc_tpc_get_local_constraint_qdbm(wlc->tpc);
			ppr_apply_constraint_total_tx(reg_limits, local_constraint);
		}

	}
#ifdef WL11AX
	wlc_phy_set_ru_power_limits(WLC_PI(wlc), ru_reg_limits);
#endif /* WL11AX */
	if ((err = wlc_phy_txpower_get_current(WLC_PI(wlc), reg_limits, power)) != BCME_OK) {
		WL_ERROR(("wl%d: %s: PHY func fail Return value = %d\n",
			wlc->pub->unit, __FUNCTION__, err));
		goto free_power;
	}

	wlc_tpc_fill_tx_pwr_rpt(wlc, pwr_to_wl, power);

	tmp_pamode = pwr_to_wl->pamode;
	pwr_to_wl->last_tx_ratespec = wlc_get_rspec_history(bsscfg);

	if ((err = wlc_tpc_fill_target_offset(wlc, bsscfg, pwr_to_wl, power)) != BCME_OK) {
		goto free_power;
	}

	ppr_convert_to_tlv(power->ppr_target_powers, PPR_CHSPEC_BW(pwr_to_wl->chanspec),
		pserbuf, pwr_to_wl->ppr_len, WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	pwr_to_wl->pamode = tmp_pamode;
free_power:
	wlc_tpc_free_txpower_data(wlc->tpc, power, reg_limits, ru_reg_limits);
	return err;
}

#ifdef WL11BE
static int
wlc_tpc_get_psu_targetlimits(wlc_info_t *wlc, wlc_bsscfg_t *bsscfg, tx_pwr_rpt_t *pwr_to_wl)
{
	phy_tx_power_t *psu_power = NULL;
	ppr_t *psu_reg_limits = NULL;
	int err = BCME_OK;
	uint8 local_constraint;
	uint8 *pserbuf = pwr_to_wl->pprdata;

	/* TODO:WL11BE:PPR: verify if EHT PSU target limits are set correctly */
	if ((err = wlc_tpc_alloc_txpower_data(wlc->tpc, &psu_power, &psu_reg_limits, NULL)) !=
			BCME_OK) {
		goto free_power;
	}

	/* fill ppr with CLM power limits and apply constraints */
	wlc_channel_reg_limits(wlc->cmi, psu_power->chanspec, psu_reg_limits, NULL, NULL);
	if (STA_ONLY(wlc->pub)) {
		local_constraint = wlc_tpc_get_local_constraint_qdbm(wlc->tpc);
		ppr_apply_constraint_total_tx(psu_reg_limits, local_constraint);
	}

	if ((err = wlc_phy_txpower_get_current(WLC_PI(wlc), psu_reg_limits, psu_power)) !=
			BCME_OK) {
		WL_ERROR(("wl%d: %s: PHY func fail Return value = %d\n",
			wlc->pub->unit, __FUNCTION__, err));
		goto free_power;
	}

	wlc_tpc_fill_tx_pwr_rpt(wlc, pwr_to_wl, psu_power);

	pwr_to_wl->last_tx_ratespec = wlc_get_rspec_history(bsscfg);

	if ((err = wlc_tpc_fill_target_offset(wlc, bsscfg, pwr_to_wl, psu_power)) != BCME_OK) {
		goto free_power;
	}

	/* convert PSU ppr values to TLV format */
	if (UHR_ENAB(wlc->pub)) {
		ppr_uhr_psu_convert_to_tlv(psu_power->ppr_target_powers,
			PPR_CHSPEC_BW(pwr_to_wl->chanspec), pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	} else {
		ppr_eht_psu_convert_to_tlv(psu_power->ppr_target_powers,
			PPR_CHSPEC_BW(pwr_to_wl->chanspec), pserbuf, pwr_to_wl->ppr_len,
			WLC_BITSCNT(wlc->stf->hw_txchain_bmp));
	}

free_power:
	wlc_tpc_free_txpower_data(wlc->tpc, psu_power, psu_reg_limits, NULL);
	return err;
}
#endif /* WL11BE */

static int
wlc_tpc_get_current(wlc_tpc_info_t *tpc, tx_pwr_rpt_t *pwr_to_wl, uint len, wlc_bsscfg_t *bsscfg)
{
	wlc_info_t *wlc = tpc->wlc;
	uint32 ppr_type;
	int err = BCME_OK;

	/* pprdata[1] must be the last element in the tx_pwr_rpt_t */
	STATIC_ASSERT(sizeof(tx_pwr_rpt_t) ==
		(OFFSETOF(tx_pwr_rpt_t, pprdata) + sizeof(pwr_to_wl->pprdata)));

	ASSERT(len != 0 && pwr_to_wl != NULL);

	if (len < sizeof(*pwr_to_wl)) {
		return BCME_BUFTOOSHORT;
	}

	if (pwr_to_wl->version != TX_POWER_T_VERSION) {
		WL_ERROR(("%s: version mismatch - wl executable %d, driver was expecting %d\n",
			__FUNCTION__, pwr_to_wl->version, TX_POWER_T_VERSION));
		return BCME_VERSION;
	}

	/* Ensure ppr_len doesn't cause integer overflow when added to sizeof(*pwr_to_wl) */
	if (pwr_to_wl->ppr_len > (0xFFFFFFFFu - sizeof(*pwr_to_wl))) {
		return BCME_BADLEN;
	}

	if (len < (sizeof(*pwr_to_wl) + pwr_to_wl->ppr_len)) {
		/* Buffer size should be at least structure size + ppr serialization blocks */
		return BCME_BUFTOOSHORT;
	}

	/* wl utility will submit the power per rate type to fetch */
	ppr_type = pwr_to_wl->flags;

	/*
	 * Clear the pprdata buffer to prevent parsing of uninitialized memory
	 *  by user space utilities.
	 */
	if (pwr_to_wl->ppr_len > 0) {
		/*
		 * 'len' is the total allocated buffer size; subtract the header
		 * to get actual remaining space.
		 */
		size_t actual_destsz = len - OFFSETOF(tx_pwr_rpt_t, pprdata);
		if (memset_s(pwr_to_wl->pprdata, actual_destsz, WL_RATE_DISABLED,
			pwr_to_wl->ppr_len) != 0) {
			WL_ERROR(("%s: memset_s failed\n", __FUNCTION__));
			return BCME_ERROR;
		}
	}

	/* the ioc output buffer is first written with a tx_pwr_rpt_t header, followed by a byte
	 * stream consisting of multiple TLVS, containing the requested power.
	 */
	switch (ppr_type) {
		case PPRTYPE_REGLIMITS:
			err = wlc_tpc_get_reglimits(wlc, pwr_to_wl, FALSE, bsscfg);
			break;
		case PPRTYPE_BOARDLIMITS:
			err = wlc_tpc_get_boardlimits(wlc, pwr_to_wl, FALSE);
			break;
#ifdef WL11AX
		case PPRTYPE_RU_REGLIMITS:
			err = wlc_tpc_get_ru_reglimits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_RU_BOARDLIMITS:
			err = wlc_tpc_get_ru_board_limits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_RU_TARGETPOWER:
			err = wlc_tpc_get_ru_target_limits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_6G_SP_REGLIMITS:
			err = wlc_tpc_get_6g_sp_reglimits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_LP_REGLIMITS:
			err = wlc_tpc_get_lp_reglimits(wlc, pwr_to_wl);
			break;
#if BAND6G
		case PPRTYPE_6G_AFC_REGLIMITS:
			err = wlc_tpc_get_6g_afc_reglimits(wlc, pwr_to_wl);
			break;
#endif /* BAND6G */
#endif /* WL11AX */
#ifdef WL11BE
		case PPRTYPE_MRU_REGLIMITS:
			err = wlc_tpc_get_mru_reglimits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_MRU_BOARDLIMITS:
			err = wlc_tpc_get_mru_board_limits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_MRU_TARGETPOWER:
			err = wlc_tpc_get_mru_target_limits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_PSU_REGLIMITS:
			err = wlc_tpc_get_psu_reglimits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_PSU_BOARDLIMITS:
			err = wlc_tpc_get_psu_boardlimits(wlc, pwr_to_wl);
			break;
		case PPRTYPE_PSU_TARGETPOWER:
			err = wlc_tpc_get_psu_targetlimits(wlc, bsscfg, pwr_to_wl);
			break;
#endif /* WL11BE */
		case PPRTYPE_TARGETPOWER:
			err = wlc_tpc_fill_target_power_rpt(wlc, bsscfg, pwr_to_wl);
			break;
#ifdef WL11BN
		case PPRTYPE_NPCA_REGLIMITS:
			err = wlc_tpc_get_reglimits(wlc, pwr_to_wl, TRUE, bsscfg);
			break;
		case PPRTYPE_NPCA_BOARDLIMITS:
			err = wlc_tpc_get_boardlimits(wlc, pwr_to_wl, TRUE);
			break;

		case PPRTYPE_NPCA_TARGETPOWER:
			err = wlc_tpc_get_npca_rpt(wlc, bsscfg, pwr_to_wl);
			break;
#endif
		default:
			err = BCME_UNSUPPORTED;
	}

	return err;
}
#endif /* WL_EXPORT_CURPOWER */

/* accessors */
void
wlc_tpc_set_local_max(wlc_tpc_info_t *tpc, uint8 pwr)
{
	tpc->txpwr_local_max = pwr;
}
#endif /* WLTPC */
